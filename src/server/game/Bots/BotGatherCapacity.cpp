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
#include "BotCarryOrders.h"
#include "BotConfig.h"
#include "BotEncounterBoss.h"
#include "BotFinishRules.h"
#include "BotTankTools.h"
#include "BotGatherProjection.h"
#include "BotGatherSet.h"
#include "BotGatherSpare.h"
#include "BotPatrolOrders.h"
#include "BotDungeonPrepRules.h"
#include "BotDungeonMgrInternal.h"
#include "BotHealPredict.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotLustOrders.h"
#include "BotOutputModel.h"
#include "BotPerf.h"
#include "BotPrepOrders.h"
#include "BotPullApproachOrders.h"
#include "BotRotationMgr.h"
#include "BotShelterOrders.h"
#include "BotWayRules.h"
#include "ChallengeModeRun.h"
#include "CharacterDatabase.h"
#include "Creature.h"
#include "CreatureGroups.h"
#include "DB2Stores.h"
#include "DatabaseEnv.h"
#include "Group.h"
#include "InstanceScenario.h"
#include "InstanceScript.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SmartScriptMgr.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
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

using namespace BotGatherProjection;

namespace
{
    using Model = BotGatherCapacity::Model;
    using Party = BotGatherCapacity::Party;
    using MemberProj = BotGatherCapacity::MemberProj;
    constexpr uint32 CURVE_MAX = BotGatherCapacity::CURVE_MAX;

    constexpr uint32 TRACK_MS = 1000;
    // The party's damage on n creatures stacked: seed × M × n^a (area spells full up to a few targets, capped past them,
    // single-target spells on one), FOCUS_SHARE of it on the creature the damage dealers strike (`StruckBefore`). The seed curve (M = SEED_DAMAGE_MULT, a =
    // SEED_AOE_EXP) is the prior of the fit; a and M stay inside their bounds.
    constexpr double SEED_AOE_EXP = 0.45;
    constexpr double MIN_AOE_EXP = 0.2;
    constexpr double MAX_AOE_EXP = 1.0;
    constexpr double MIN_DAMAGE_MULT = 0.2;
    constexpr double MAX_DAMAGE_MULT = 3.0;
    // The samples count toward the curve from the first with STACK_SHARE of the creatures fighting within STACK_YD (plus their reach) of
    // the tank until another creature joins (`ShowsStand`); the draw ends at the first such sample with STACK_SHARE of the decision's living creatures fighting.
    constexpr float STACK_YD = 8.0f;
    constexpr double STACK_SHARE = 0.8;
    constexpr double SEED_DRAW_SEC = 13.0;
    // Seeds: each member's `BotOutputModel` single-target rate (boss pulls) times SEED_DAMAGE_FACTOR, and M (the stacked damage
    // over that rate) as the curve's prior; the share of the rows' raw incoming that reaches a member's health (the tank's
    // Stagger and absorbs; the other members take more than the reference rows a seed row carries); the healing capacity, the
    // healer's model rate (what its boss pulls asked for) times SEED_HEAL_FACTOR, the ratio of what healers give in windows
    // that fall short of the need, SEED_HEALER_PCT of the tank's maximum health a second without a model row; the share of its
    // health lost a member heals back itself.
    constexpr double SEED_DAMAGE_FACTOR = 2.5;
    constexpr double SEED_DAMAGE_MULT = 2.0;
    // A healer without a row: what the members beside the tank lose over the rows and its scatter, as the measured healers' parties do.
    constexpr double SEED_OTHER_REACH = 0.7;
    constexpr double SEED_OTHER_SPREAD = 1.5;
    // The seconds of fighting the seeded reach shares stand for, and the most the learned ones do: a segment's share scatters, a party's
    // hardly differs from another's.
    constexpr double SEED_REACH_SEC = 300.0;
    constexpr double MAX_REACH_SEC = 600.0;
    constexpr double SEED_HEAL_FACTOR = 4.8;
    constexpr double SEED_HEALER_PCT = 0.1;
    constexpr double SEED_TANK_SELF = 0.65;
    constexpr double SEED_OTHER_SELF = 0.45;
    constexpr double MAX_SELF_COVER = 0.9;
    // The raw incoming on the tank a creature-second at +24 when no creature of the chain has a row (scaled by the level).
    constexpr double SEED_INFLOW_PER_CREATURE = 110000.0;
    constexpr double SEED_OTHER_PER_TANK = 0.5;
    constexpr uint32 SEED_INFLOW_KEY = 24;
    constexpr double SEED_WEIGHT_SEC = 20.0;
    constexpr double MAX_WEIGHT_SEC = 120.0;
    constexpr double MAX_ENTRY_WEIGHT_SEC = 600.0;
    constexpr double MIN_ENTRY_CREATURE_SEC = 3.0;
    // The most seconds of fighting a specialization's row stands for.
    constexpr double MAX_KIT_WEIGHT_SEC = 3600.0;
    // An entry without a measured spike counts SPIKE_RATE_SEC of its mean damage on the other members.
    constexpr double SPIKE_RATE_SEC = 10.0;
    // An area cast with this radius reaches every member of the party wherever it fights.
    constexpr float PARTY_CAST_YD = 40.0f;
    // A fight is one observation of an entry's spike, however many creatures or seconds it held: it moves the row by 1/(n + 1) of
    // the difference, n the fights behind the row, at most SPIKE_FIGHTS_MAX. A row taken over from another key stands for at most
    // SPIKE_FIGHTS_PRIOR of them, and one with fewer than SPIKE_FIGHTS_MIN counts as not measured. The rows are every
    // party's, so one lost pull must not set what all of them project.
    constexpr double SPIKE_FIGHTS_MAX = 60.0;
    constexpr double SPIKE_FIGHTS_PRIOR = 10.0;
    constexpr double SPIKE_FIGHTS_MIN = 3.0;
    constexpr double MIN_OWN = 0.3;
    constexpr double MAX_OWN = 2.0;
    // The tank brings a gather's packs at this pace; the last one stands on it STACK_SEC after its creatures fight.
    constexpr double GATHER_YD_PER_SEC = 8.0;
    constexpr double STACK_SEC = 4.0;
    // An errand is open while the controller stamps it each tick; a stamp older than this is of a closed one.
    constexpr uint32 AWAY_OPEN_MS = 1500;
    // Without a learned mana spend the healer spends its maximum mana over this many seconds of healing.
    constexpr double SEED_MANA_SEC = 90.0;
    // Bloodlust and its kind: counted while a member can cast one and the tank is not sated.
    constexpr uint32 LUST_SPELLS[] = { 2825, 32182, 80353, 390386, 264667 };
    // The damage dealers' major cooldowns: Berserk, Incarnation: Avatar of Ashamane, Avatar, Adrenaline Rush, Shadow Blades, Deathmark,
    // Ascendance (Elemental, Enhancement), Recklessness, Avenging Wrath (`BurstPlan`).
    constexpr uint32 BURST_SPELLS[] = { 106951, 102543, 107574, 13750, 121471, 360194, 114050, 114051, 1719, 31884 };
    // The cooldowns that carry a party through a loss: Healing Tide Totem, Spirit Link Totem, Rallying Cry,
    // Tranquility, Divine Hymn, Aura Mastery, Revival, Restoral, Rewind, Dream Flight.
    constexpr uint32 GROUP_SPELLS[] = { 108280, 98008, 97462, 740, 64843, 31821, 115310, 388615, 363534, 359816 };
    constexpr uint32 SATED_AURAS[] = { 57724, 57723, 80354, 264689, 390435 };
    // The share of the chance of a death the party lives with, after a wipe on a chosen gather and after a kill no member died in.
    constexpr double WIPE_SCALE = 0.7;
    constexpr double MIN_SCALE = 0.2;
    constexpr double CLEAN_GROW = 1.15;
    // A segment shorter than this teaches nothing.
    constexpr uint32 MIN_SEGMENT_SAMPLES = 4;
    constexpr uint32 END_EMPTY_SAMPLES = 2;
    // The least distance two route pulls' creatures count as drawn together at (the creature assistance radius when larger).
    constexpr float LINK_MIN_YD = 10.0f;
    // The forecast of the forced route pulls ahead: made every FORECAST_MS, read while younger than FORECAST_STALE_MS.
    constexpr uint32 FORECAST_MS = 5000;
    constexpr uint32 FORECAST_STALE_MS = 15000;
    // Packs per route pull a candidate tells apart, and the key of the spawns off the route.
    constexpr uint32 UNIT_SLOTS = 16;
    // `Target::Pack` of the creatures that fight the party already.
    constexpr uint32 FIGHTING_PACK = 0xFFFFFFFFu;
    constexpr uint32 MAX_ROUTE_PULL = 0xFFFFFFFFu / UNIT_SLOTS - 1;

    // ---- the entry rows (every party's) and the per-victim tally of the damage taken by source entry ----

    struct IncomingRow { double Tank = 0.0; double Other = 0.0; double Scatter = 1.0; double Spike = 0.0; double SpikeFights = 0.0; double Weight = 0.0; bool Learned = false; };
    std::mutex incomingLock;
    std::map<std::pair<uint32, uint32>, IncomingRow> incomingRows;   // (entry, key level)
    // The amount of the shields whose spell gives none, by spell: a share of the caster's maximum health (`bot_creature_shield`), moved by
    // sightings that pass it by more than the step.
    std::map<uint32, double> shieldShares;
    constexpr double SHIELD_SHARE_STEP = 0.005;

    // ---- the rows of who fights: the tank's kit, the healer's party ----

    struct TankRow { TankKit Kit; double Weight = 0.0; std::string Source; };
    struct HealerRow { double HealHealth = 0.0; double Reach = 0.0; double Spread = 0.0; double Weight = 0.0; std::string Source; };
    std::map<std::pair<uint32, uint32>, TankRow> tankRows;       // (specialization, key level)
    std::map<std::pair<uint32, uint32>, HealerRow> healerRows;

    /// The row of \a spec at the key level nearest to \a key. The rows hold shares, which no level changes: nothing is scaled.
    template <class Row>
    std::optional<Row> NearestRow(std::map<std::pair<uint32, uint32>, Row> const& rows, uint32 spec, uint32 key)
    {
        std::lock_guard<std::mutex> lock(incomingLock);
        Row const* best = nullptr;
        uint32 bestGap = std::numeric_limits<uint32>::max();
        for (auto it = rows.lower_bound({ spec, 0 }); it != rows.end() && it->first.first == spec; ++it)
            if (uint32 const gap = it->first.second > key ? it->first.second - key : key - it->first.second; gap < bestGap)
            {
                bestGap = gap;
                best = &it->second;
            }
        return best ? std::optional<Row>(*best) : std::nullopt;
    }

    struct Tally { double Damage = 0.0; double Casts = 0.0; std::map<ObjectGuid, double> Sources; };   // Sources: creature -> its part of both
    std::mutex tallyLock;
    std::map<ObjectGuid, std::pair<uint32, std::map<uint32, Tally>>> tallies;   // victim -> (last note ms, entry -> tally)
    std::map<ObjectGuid, std::pair<uint32, double>> selfHeals;   // player -> (last note ms, its effective healing on itself)
    std::map<ObjectGuid, std::pair<uint32, double>> ownHeals;    // the same with overhealing

    void Drain(std::map<ObjectGuid, std::pair<uint32, double>>& notes, std::vector<Player*> const& members, std::map<ObjectGuid, double>& drained, uint32 now)
    {
        for (Player* const member : members)
            if (auto const it = notes.find(member->GetGUID()); it != notes.end())
            {
                drained[member->GetGUID()] = it->second.second;
                notes.erase(it);
            }
        for (auto it = notes.begin(); it != notes.end();)
            it = getMSTimeDiff(it->second.first, now) > 10 * TRACK_MS ? notes.erase(it) : std::next(it);
    }

    /// The entry's row at \a key: its own, else the nearest key's scaled by the level multipliers. False when none.
    bool FindIncoming(uint32 entry, uint32 key, IncomingRow& row)
    {
        std::lock_guard<std::mutex> lock(incomingLock);
        auto best = incomingRows.end();
        uint32 bestGap = std::numeric_limits<uint32>::max();
        for (auto it = incomingRows.lower_bound({ entry, 0 }); it != incomingRows.end() && it->first.first == entry; ++it)
            if (uint32 const gap = it->first.second > key ? it->first.second - key : key - it->first.second; gap < bestGap)
            {
                bestGap = gap;
                best = it;
            }
        if (best == incomingRows.end())
            return false;
        row = best->second;
        if (!bestGap)
            return true;
        double const scale = ChallengeModeRun::GetLevelMultiplier(std::max<uint32>(key, 2)) / ChallengeModeRun::GetLevelMultiplier(std::max<uint32>(best->first.second, 2));
        row.Tank *= scale;
        row.Other *= scale;
        row.Spike *= scale;
        return true;
    }

    /// An entry's row at \a key as \a target's rates and spike: a spike of fewer than SPIKE_FIGHTS_MIN fights is SPIKE_RATE_SEC
    /// of the mean damage. False when no row.
    bool SetIncoming(Target& target, uint32 key)
    {
        IncomingRow row;
        if (!FindIncoming(target.Entry, key, row))
            return false;
        bool const measured = row.SpikeFights >= SPIKE_FIGHTS_MIN;
        target.Tank = row.Tank;
        target.Other = row.Other;
        target.Scatter = row.Scatter;
        target.Spike = measured && row.Spike > 0.0 ? row.Spike : row.Other * SPIKE_RATE_SEC;
        return true;
    }

    /// A \a target without a row: its damage on the others stands for its spike too.
    void GuessIncoming(Target& target, double tank, double other)
    {
        target.Tank = tank;
        target.Other = other;
        target.Spike = other * SPIKE_RATE_SEC;
    }

    /// `FindIncoming`'s rates, and its spike (0: not measured, or in fewer than SPIKE_FIGHTS_MIN fights). False when no row.
    bool LookupIncoming(uint32 entry, uint32 key, double& tank, double& other, double* spike = nullptr)
    {
        IncomingRow row;
        if (!FindIncoming(entry, key, row))
            return false;
        tank = row.Tank;
        other = row.Other;
        if (spike)
            *spike = row.SpikeFights >= SPIKE_FIGHTS_MIN ? row.Spike : 0.0;
        return true;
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

    /// Notes in \a fit the damage dealers out for a boon or a gate's spawn (`Gates.Away`) and the second they strike with \a tank's party again.
    template <typename Run>
    void NoteAway(BotGatherCapacity::Model& fit, std::vector<Player*> const& members, Player const* tank, Run const& run)
    {
        fit.Away = 0;
        fit.AwaySec = 0.0;
        for (Player* const member : members)
        {
            auto const it = run.Gates.Away.find(member->GetGUID());
            if (member == tank || !member->IsAlive() || sBotRotationMgr->IsPartyHealer(member) || it == run.Gates.Away.end())
                continue;
            ++fit.Away;
            fit.AwaySec = std::max(fit.AwaySec, BotGatherProjection::ReturnSec(member->GetExactDist2d(tank), GetMSTimeDiffToNow(it->second) < AWAY_OPEN_MS,
                BotDungeonPrepRules::FETCH_MAX_YARDS, BotDungeonPrepRules::FETCH_RETURN_MS / 1000.0));
        }
    }

    Player* HealerOf(std::vector<Player*> const& members, Player* tank)
    {
        for (Player* const member : members)
            if (member != tank && member->IsAlive() && sBotRotationMgr->IsPartyHealer(member))
                return member;
        return nullptr;
    }

    /// The healing capacity of a healer without a row: its model rate (what its boss pulls asked for) times SEED_HEAL_FACTOR.
    double HealerSeed(Player* healer, Player* tank)
    {
        double const rate = healer ? std::max(0.0, sBotOutputModel->Healing(healer).Rate) : 0.0;
        return rate > 0.0 ? rate * SEED_HEAL_FACTOR : SEED_HEALER_PCT * double(tank->GetMaxHealth());
    }

    uint32 SpecOf(Player const* member) { return member ? uint32(member->GetPrimarySpecialization()) : 0; }

    /// Starts \a fit: the party's part once, the tank's and the healer's part from their specializations' rows whenever another one stands there.
    void SeedModel(Model& fit, Player* tank, uint32 key)
    {
        fit.Away = 0;       // who is out is noted anew by each question (`NoteAway`)
        if (!fit.Seeded)
        {
            fit.Seeded = true;
            fit.DamageMult = SEED_DAMAGE_MULT;
            fit.AoeExp = SEED_AOE_EXP;
            fit.DrawSec = SEED_DRAW_SEC;
            fit.DrawWeight = SEED_WEIGHT_SEC;
            fit.TankSelf = SEED_TANK_SELF;
            fit.TankSelfWeight = SEED_WEIGHT_SEC;
            fit.OtherSelf = SEED_OTHER_SELF;
            fit.OtherSelfWeight = SEED_WEIGHT_SEC;
            fit.OtherOwnWeight = SEED_WEIGHT_SEC;
        }
        if (uint32 const spec = SpecOf(tank); fit.TankSpec != spec)
        {
            fit.TankSpec = spec;
            // A tank without a row takes everything its rows give, answered by nothing of its own.
            fit.Tank = { 1.0, 1.0, 0.0, 0.0, 0.0, 1.0 };
            if (std::optional<TankRow> const row = NearestRow(tankRows, spec, key))
                fit.Tank = row->Kit;
            fit.TankReachWeight = SEED_REACH_SEC;
            fit.TankOwnWeight = SEED_REACH_SEC;
        }
        fit.Tank.DrawShare = BotTankTools::DefersDamage(tank) ? DRAW_DEFERRED_SHARE : DRAW_TANK_SHARE;
        Player* const healer = HealerOf(Members(tank), tank);
        // A dead healer keeps its place: only another one changes the rows.
        if (uint32 const spec = SpecOf(healer); !fit.PartyHealWeight || (healer && fit.HealerSpec != spec))
        {
            fit.HealerSpec = spec;
            std::optional<HealerRow> const row = NearestRow(healerRows, spec, key);
            fit.PartyHeal = row && row->HealHealth > 0.0 ? row->HealHealth * double(healer->GetMaxHealth()) : HealerSeed(healer, tank);
            fit.PartyHealWeight = SEED_WEIGHT_SEC;
            fit.OtherReach = row ? row->Reach : SEED_OTHER_REACH;
            fit.OtherSpread = row ? row->Spread : SEED_OTHER_SPREAD;
            fit.OtherReachWeight = SEED_REACH_SEC;
        }
    }

    /// Moves the row of (\a spec, \a key) in \a rows by \a change(row) and returns it; a key's first row starts as the nearest key's with the weight of
    /// SEED_REACH_SEC. None for a specialization without a row.
    template <class Row, class Change>
    std::optional<Row> MoveRow(std::map<std::pair<uint32, uint32>, Row>& rows, uint32 spec, uint32 key, Change&& change)
    {
        std::optional<Row> row = NearestRow(rows, spec, key);
        if (!row)
            return row;
        std::lock_guard<std::mutex> lock(incomingLock);
        if (auto const it = rows.find({ spec, key }); it != rows.end())
            row = it->second;
        else
            row->Weight = std::min(row->Weight, SEED_REACH_SEC);
        change(*row);
        row->Source = "learned";
        rows[{ spec, key }] = *row;
        return row;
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

    /// The maximum health a creature of \a entry has beside \a like: that one's, by the two entries' base health and modifiers.
    double HealthLike(uint32 entry, Creature const* like);

    /// What \a creature summons in a fight that the guide has killed first (`BotInstanceController::IsKillFirst`), at its SmartAI
    /// timer and the spell's cast time. A cast that imprisons its targets summons one on each of the \a members (0: it is left out).
    std::vector<Summon> SummonsOf(Creature const* creature, uint32 members)
    {
        std::vector<Summon> out;
        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE))
        {
            if (holder.event.type != SMART_EVENT_UPDATE_IC || holder.action.type != SMART_ACTION_CAST)
                continue;
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(holder.action.cast.spell, DIFFICULTY_NONE);
            if (!info)
                continue;
            auto const add = [&](uint32 entry, uint32 count)
            {
                if (!entry || !count || !BotInstanceController::IsKillFirst(creature->GetMapId(), entry))
                    return;
                auto const& timer = holder.event.minMaxRepeat;
                Summon summon;
                summon.Entry = entry;
                summon.FirstSec = (timer.min + timer.max) / 2000.0 + info->CalcCastTime() / 1000.0;
                summon.RepeatSec = (timer.repeatMin + timer.repeatMax) / 2000.0;
                summon.Health = HealthLike(summon.Entry, creature);
                summon.Count = count;
                out.push_back(summon);
            };
            for (SpellEffectInfo const& effect : info->GetEffects())
                if (effect.IsEffect(SPELL_EFFECT_SUMMON) && effect.MiscValue > 0)
                    add(uint32(effect.MiscValue), 1);
            add(BotPullApproachOrders::PrisonEntry(info), members);
        }
        return out;
    }

    /// Whether \a creature repeats a cast (SmartAI) that damages every enemy within PARTY_CAST_YD of it, itself or by its aura's ticks: no
    /// member of the party stands outside it.
    bool StrikesWholeParty(Creature const* creature)
    {
        auto const damages = [](SpellInfo const* info)
        {
            return info && (info->HasEffect(SPELL_EFFECT_SCHOOL_DAMAGE) || info->HasEffect(SPELL_EFFECT_HEALTH_LEECH));
        };
        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE))
        {
            if (holder.event.type != SMART_EVENT_UPDATE_IC || holder.action.type != SMART_ACTION_CAST)
                continue;
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(holder.action.cast.spell, DIFFICULTY_NONE);
            if (!info)
                continue;
            for (SpellEffectInfo const& effect : info->GetEffects())
            {
                if (effect.TargetB.GetTarget() != TARGET_UNIT_SRC_AREA_ENEMY || effect.CalcRadius(nullptr, SpellTargetIndex::TargetB).Max < PARTY_CAST_YD)
                    continue;
                if (effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE) || effect.IsEffect(SPELL_EFFECT_HEALTH_LEECH) || effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE)
                    || effect.IsAura(SPELL_AURA_PERIODIC_LEECH)
                    || (effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL) && damages(sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE))))
                    return true;
            }
        }
        return false;
    }

    /// What the enrages on \a creature that a dispel takes off make of its damage (1: none).
    double Enraged(Creature const* creature)
    {
        double out = 1.0;
        if (creature)
            for (AuraEffect const* const effect : creature->GetAuraEffectsByType(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE))
                if (effect->GetSpellInfo()->Dispel == DISPEL_ENRAGE && effect->GetAmount() > 0)
                    out *= 1.0 + effect->GetAmount() / 100.0;
        return out;
    }

    /// A target the party fights already: its next cast, summon and shield at most half a repeat.
    void MarkFighting(Target& target)
    {
        for (EnemyCast& cast : target.Casts)
            cast.FirstSec = std::min(cast.FirstSec, cast.RepeatSec / 2.0);
        for (Summon& summon : target.Summons)
            if (summon.RepeatSec > 0.0)
                summon.FirstSec = std::min(summon.FirstSec, summon.RepeatSec / 2.0);
        for (Shield& shield : target.Shields)
            if (shield.RepeatSec > 0.0)
                shield.FirstSec = std::min(shield.FirstSec, shield.RepeatSec / 2.0);
    }

    /// `MarkFighting` of \a creature's target: a cast it has begun is on its way now.
    void MarkFighting(Target& target, Creature const* creature)
    {
        MarkFighting(target);
        Spell const* const spell = creature->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        if (!spell || target.Casts.empty() || !BotRotationMgr::IsInterruptibleCast(creature, spell->GetSpellInfo()->Id))
            return;
        double const castSec = spell->GetSpellInfo()->CalcCastTime() / 1000.0;
        std::min_element(target.Casts.begin(), target.Casts.end(), [&](EnemyCast const& a, EnemyCast const& b) { return std::fabs(a.CastSec - castSec) < std::fabs(b.CastSec - castSec); })->FirstSec = 0.0;
    }

    /// The shields \a creature puts on itself again and again (SmartAI), at the difficulty it fights at. A shield the party interrupts is none; one
    /// whose amount neither the spell nor `bot_creature_shield` gives is left out until it was seen once (`LearnShields`).
    std::vector<Shield> ShieldsOf(Creature const* creature)
    {
        std::vector<Shield> out;
        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE))
        {
            if (holder.event.type != SMART_EVENT_UPDATE_IC || holder.action.type != SMART_ACTION_CAST)
                continue;
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(holder.action.cast.spell, creature->GetMap()->GetDifficultyID());
            if (!info || (info->CalcCastTime() > 0 && info->CanBeInterrupted(nullptr, creature)))
                continue;
            for (SpellEffectInfo const& effect : info->GetEffects())
            {
                if (!effect.IsAura(SPELL_AURA_SCHOOL_ABSORB) || effect.TargetA.GetTarget() != TARGET_UNIT_CASTER)
                    continue;
                Shield shield;
                shield.Amount = std::max(0.0, double(effect.CalcBaseValue(creature, nullptr, 0, -1)));
                if (shield.Amount <= 0.0)
                {
                    std::lock_guard<std::mutex> lock(incomingLock);
                    if (auto const it = shieldShares.find(info->Id); it != shieldShares.end())
                        shield.Amount = it->second * double(creature->GetMaxHealth());
                }
                if (shield.Amount <= 0.0)
                    continue;
                auto const& timer = holder.event.minMaxRepeat;
                shield.FirstSec = (timer.min + timer.max) / 2000.0 + info->CalcCastTime() / 1000.0;
                shield.RepeatSec = holder.event.event_flags & SMART_EVENT_FLAG_NOT_REPEATABLE ? 0.0 : (timer.repeatMin + timer.repeatMax) / 2000.0;
                shield.HoldSec = info->GetMaxDuration() > 0 ? info->GetMaxDuration() / 1000.0 : SIM_HORIZON_SEC;
                out.push_back(shield);
            }
        }
        return out;
    }

    /// What the shields on \a creature still absorb.
    double AbsorbOf(Creature const* creature)
    {
        double out = 0.0;
        for (AuraEffect const* const effect : creature->GetAuraEffectsByType(SPELL_AURA_SCHOOL_ABSORB))
            out += std::max(0.0, double(effect->GetAmount()));
        return out;
    }

    /// Keeps the largest amount seen of each shield \a creature put on itself whose spell gives none, as a share of its maximum health.
    void LearnShields(Creature const* creature)
    {
        for (AuraEffect const* const effect : creature->GetAuraEffectsByType(SPELL_AURA_SCHOOL_ABSORB))
        {
            if (effect->GetCasterGUID() != creature->GetGUID() || effect->GetSpellEffectInfo().CalcBaseValue(creature, nullptr, 0, -1) > 0)
                continue;
            double const share = double(effect->GetAmount()) / double(std::max<uint64>(1, creature->GetMaxHealth()));
            {
                std::lock_guard<std::mutex> lock(incomingLock);
                double& known = shieldShares[effect->GetId()];
                if (share <= known + SHIELD_SHARE_STEP)
                    continue;
                known = share;
            }
            if (sBotConfig->Dungeon.GatherLearn)
                CharacterDatabase.Execute(Trinity::StringFormat("INSERT INTO bot_creature_shield (spell, health_share) VALUES ({}, {:.4f}) AS n "
                    "ON DUPLICATE KEY UPDATE health_share = n.health_share", effect->GetId(), share).c_str());
        }
    }

    /// \a creature as a target of the projection: its entry's row at \a key, else the party's rate per maximum health (else
    /// \a seedPerHealth) with \a otherPerTank of it on the other members.
    Target MakeTarget(Creature const* creature, Player const* tank, std::vector<Player*> const& members, uint32 key, Model const& fit, double otherPerTank, double seedPerHealth)
    {
        Target target;
        target.Health = double(creature->GetHealth());
        target.MaxHealth = double(creature->GetMaxHealth());
        target.Casts = sBotRotationMgr->InterruptibleCasts(creature, members, tank);
        target.Entry = creature->GetEntry();
        target.Summons = SummonsOf(creature, uint32(members.size()));
        target.Enrages = sBotRotationMgr->DeathEnrages(creature->GetEntry());
        target.Shields = ShieldsOf(creature);
        target.Absorb = AbsorbOf(creature);
        if (double const enraged = Enraged(creature); enraged > 1.0)
        {
            target.Stacks = 1.0;
            target.StackBonus = enraged - 1.0;
        }
        if (!SetIncoming(target, key))
        {
            double const tankRate = (fit.InflowPerHealth > 0.0 ? fit.InflowPerHealth : seedPerHealth) * double(creature->GetMaxHealth());
            GuessIncoming(target, tankRate, tankRate * otherPerTank);
        }
        target.Boss = IsEncounterBoss(creature);
        if (StrikesWholeParty(creature))
            target.PartySpike = target.Spike;
        return target;
    }

    double HealthLike(uint32 entry, Creature const* like)
    {
        CreatureTemplate const* const info = sObjectMgr->GetCreatureTemplate(entry);
        CreatureDifficulty const* const likeDifficulty = like->GetCreatureDifficulty();
        if (!info || !likeDifficulty)
            return 0.0;
        CreatureDifficulty const* const difficulty = info->GetDifficulty(like->GetMap()->GetDifficultyID());
        auto const base = [&](CreatureTemplate const* of, CreatureDifficulty const* at)
        {
            return double(sDB2Manager.EvaluateExpectedStat(ExpectedStatType::CreatureHealth, like->GetLevel(), at->GetHealthScalingExpansion(), like->m_unitData->ContentTuningID,
                Classes(of->unit_class), sDB2Manager.GetActiveMythicPlusMilestoneSeason())) * at->HealthModifier;
        };
        double const own = base(like->GetCreatureTemplate(), likeDifficulty);
        return difficulty && own > 0.0 ? double(like->GetMaxHealth()) * base(info, difficulty) / own : 0.0;
    }

    /// What of the living members' major cooldowns is ready at a stand \a drawSec from now, and what runs already.
    BurstPlan PlanBurst(std::vector<Player*> const& members, Player const* tank, double drawSec)
    {
        uint32 known = 0, ready = 0;
        std::vector<double> runs;
        for (Player* const member : members)
        {
            if (!member->IsAlive() || member == tank || sBotRotationMgr->IsPartyHealer(member))
                continue;
            for (uint32 const spell : BURST_SPELLS)
            {
                SpellInfo const* const info = member->HasSpell(spell) ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr;
                if (!info)
                    continue;
                ++known;
                if (std::chrono::duration<double>(member->GetSpellHistory()->GetRemainingCooldown(info)).count() <= drawSec)
                    ++ready;
                if (Aura const* const running = member->GetAura(spell); running && running->GetDuration() > 0)
                    runs.push_back(running->GetDuration() / 1000.0);
                break;
            }
        }
        BurstPlan plan;
        if (known)
        {
            plan.Gain = BURST_GAIN * double(known) / 3.0;
            plan.Ready = double(ready) / double(known);
            plan.Known = known;
            plan.RunsSec = std::move(runs);
        }
        return plan;
    }

    /// The seconds a raid haste on the living \a members still runs.
    double LustLeftSec(std::vector<Player*> const& members)
    {
        double left = 0.0;
        for (Player const* const member : members)
            if (member->IsAlive())
                for (uint32 const spell : LUST_SPELLS)
                    if (Aura const* const haste = member->GetAura(spell))
                        left = std::max(left, haste->GetDuration() / 1000.0);
        return left;
    }

    /// What auras that end give \a member of its maximum health now, each until its end (`BotGatherProjection::HealthRaise`).
    std::vector<BotGatherProjection::HealthRaise> HealthRaisesOf(Player const* member)
    {
        std::vector<BotGatherProjection::HealthRaise> out;
        double const now = double(member->GetMaxHealth());
        double scale = 1.0;
        for (AuraEffect const* const effect : member->GetAuraEffectsByType(SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT))
            if (effect->GetBase()->GetDuration() > 0 && effect->GetAmount() > 0)
            {
                double const factor = 1.0 + double(effect->GetAmount()) / 100.0;
                out.push_back({ effect->GetBase()->GetDuration() / 1000.0, now / scale * (1.0 - 1.0 / factor), true });
                scale *= factor;
            }
        double const percent = std::max(0.01, double(member->GetPctModifierValue(UNIT_MOD_HEALTH, TOTAL_PCT)));
        for (AuraType const type : { SPELL_AURA_MOD_INCREASE_HEALTH, SPELL_AURA_MOD_MAX_HEALTH, SPELL_AURA_MOD_INCREASE_HEALTH_2 })
            for (AuraEffect const* const effect : member->GetAuraEffectsByType(type))
                if (effect->GetBase()->GetDuration() > 0 && effect->GetAmount() > 0)
                    out.push_back({ effect->GetBase()->GetDuration() / 1000.0, double(effect->GetAmount()) * percent / scale, false });
        return out;
    }

    /// \a member's maximum health without what auras that end give it.
    double LastingMaxHealth(Player const* member)
    {
        double health = double(member->GetMaxHealth());
        for (BotGatherProjection::HealthRaise const& raise : HealthRaisesOf(member))
            health -= raise.Health;
        return std::max(1.0, health);
    }

    /// Of the group cooldowns the living \a members know, the share ready at a stand \a drawSec from now (none known: 0).
    double GroupCooldownsReady(std::vector<Player*> const& members, double drawSec)
    {
        uint32 known = 0, ready = 0;
        for (Player* const member : members)
            if (member->IsAlive())
                for (uint32 const spell : GROUP_SPELLS)
                    if (SpellInfo const* const info = member->HasSpell(spell) ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr)
                    {
                        ++known;
                        ready += std::chrono::duration<double>(member->GetSpellHistory()->GetRemainingCooldown(info)).count() <= drawSec;
                    }
        return known ? double(ready) / double(known) : 0.0;
    }

    /// The damage of this second over the fitted curve's: the haste and the major cooldowns the living \a members have on.
    double RunningOverCurve(std::vector<Player*> const& members, Player const* tank)
    {
        uint32 living = 0, hasted = 0, known = 0, running = 0;
        auto const has = [](Player const* member, auto const& spells) { return std::any_of(std::begin(spells), std::end(spells), [&](uint32 spell) { return member->HasAura(spell); }); };
        for (Player* const member : members)
        {
            if (!member->IsAlive())
                continue;
            ++living;
            hasted += has(member, LUST_SPELLS);
            if (member == tank || sBotRotationMgr->IsPartyHealer(member) || std::none_of(std::begin(BURST_SPELLS), std::end(BURST_SPELLS), [&](uint32 spell) { return member->HasSpell(spell); }))
                continue;
            ++known;
            running += has(member, BURST_SPELLS);
        }
        BurstPlan plan;
        plan.Gain = BURST_GAIN * double(known) / 3.0;
        return OverCurve(plan, living ? double(hasted) / living : 0.0, known ? double(running) / known : 0.0);
    }

    /// How many packs \a creatures make: those of one stand within LINK_MIN_YD of each other or share a formation.
    std::size_t PacksOf(std::vector<Creature*> const& creatures)
    {
        std::vector<BotDungeonPrepRules::Waiting> spots;
        for (Creature* const creature : creatures)
            spots.push_back({ creature->GetPositionX(), creature->GetPositionY(), reinterpret_cast<std::uintptr_t>(creature->GetFormation()) });
        std::vector<bool> in(spots.size());
        std::size_t packs = 0;
        for (std::size_t i = 0; i < spots.size(); ++i)
            if (!in[i])
            {
                ++packs;
                for (std::size_t const k : BotDungeonPrepRules::ComesWith(spots, i, LINK_MIN_YD))
                    in[k] = true;
            }
        return packs;
    }

    /// The projected fight against a set of creatures.
    struct FightProj
    {
        bool Killed = false;
        double KillSec = -1.0;          // draw and kill at the party's projected damage
        double DamageStart = 0.0;
        std::vector<MemberProj> Members;
        double Min = -1.0;              // the second the chance of a death passes what the party lives with; -1: it does not
        double Chance = 1.0;            // the chance of a death to the kill
        double Deaths = 0.0;            // the chances a second added up (`DeathChance` of it is `Chance`), and the tank's part
        double TankDeaths = 0.0;
        std::size_t Weakest = 0;
        double Inflow = 0.0;            // Σ members' health loss a second with every creature alive
        double Need = 0.0;              // the healing from other members that loss asks for a second
        double Heal = 0.0;              // the healing capacity
        double OomSec = -1.0;
        bool PartySpikes = false;       // two creatures whose casts strike every member meet in it (`PartySpikesMeet`)
        std::size_t Summoned = 0;       // the creatures those of the set summon before it is killed
        double Absorbed = 0.0;          // the damage their shields take before that
        double StaysDamage = 0.0;       // the party's damage on a boss fought on after them (`SimResult::StaysDamage`)
        CastCount Casts;                // what becomes of the interruptible casts to the projected kill
        double FoughtSec = 0.0;         // the second by which the creatures the party fights already are dead (`BotDungeonPrepRules::FoughtSec`)
        double ArriveSec = 0.0;         // the second the tank is at the first pack it brings to them
    };

    /// The projected fight of the living \a members against \a targets with the party's model: `BotGatherProjection::Step`.
    /// \a poolsNow: the fight runs already or begins now: the members start at the health they have, not at their maximum, and the haste and the major
    /// cooldowns that run count until they end, and so does the maximum health an aura gives a member. In a fight that begins later neither counts.
    /// \a untilSec: `Fight::UntilSec`. \a burstHeldSec: the major cooldowns are kept that long, for the boss that joins then, and count when
    /// they are ready by then.
    /// \a tankSeconds: the fight second by second at the tank, also when the party does not live through it.
    FightProj ProjectFight(Model const& fit, Player* tank, std::vector<Player*> const& members, std::vector<Target> targets, double d1, bool lust,
        bool poolsNow = false, double untilSec = 0.0, double burstHeldSec = 0.0, std::vector<BotGatherProjection::TankSecond>* tankSeconds = nullptr)
    {
        FightProj out;
        Fight fight;
        fight.UntilSec = untilSec;
        // Beside a fight that runs the tank walks to the first pack it brings, and the party with it.
        if (poolsNow && std::any_of(targets.begin(), targets.end(), [](Target const& target) { return target.Pack == FIGHTING_PACK; }))
        {
            double walkSec = std::numeric_limits<double>::infinity(), lastSec = 0.0;
            for (Target const& target : targets)
                if (target.Drawn && target.Pack && target.Pack != FIGHTING_PACK)
                {
                    walkSec = std::min(walkSec, target.ArriveSec);
                    lastSec = std::max(lastSec, target.ArriveSec);
                }
            out.ArriveSec = std::isfinite(walkSec) ? walkSec : 0.0;
            // What stands near is fetched to the fight, and the party stays at it.
            fight.Follows = lastSec > WalkSec(BotDungeonPrepRules::OVERLAP_NEAR_YD, BotTankTools::GatherTag(tank).RangeYd, GATHER_YD_PER_SEC);
            fight.WalkSec = fight.Follows ? out.ArriveSec : 0.0;
        }
        fight.DrawSec = fit.DrawSec;
        fight.D1 = d1;
        fight.Away = fit.Away;
        fight.AwaySec = fit.AwaySec;
        fight.AoeExp = fit.AoeExp;
        fight.Lust = lust;
        fight.Burst = PlanBurst(members, tank, fit.DrawSec + burstHeldSec);
        fight.Burst.HeldSec = burstHeldSec;
        if (poolsNow)
            fight.LustLeftSec = LustLeftSec(members);
        else
            fight.Burst.RunsSec.clear();
        if (std::any_of(targets.begin(), targets.end(), [](Target const& target) { return !target.Casts.empty(); }))
            fight.Answer = sBotRotationMgr->PartyCastAnswer(members, tank);
        if (std::any_of(targets.begin(), targets.end(), [](Target const& target) { return !target.Enrages.empty(); }))
            fight.Removers = sBotRotationMgr->EnrageRemovers(members);

        std::vector<Body> bodies;
        std::vector<double> pool, share, maxPool;
        std::vector<Player const*> living;
        std::size_t others = 0;
        for (Player* const member : members)
            if (member != tank && member->IsAlive())
                ++others;
        double shareSum = 0.0;
        for (Player* const member : members)
        {
            if (!member->IsAlive())
                continue;
            MemberProj p;
            p.Guid = member->GetGUID();
            p.Name = member->GetName();
            p.Role = IsTank(member, tank) ? 't' : sBotRotationMgr->IsPartyHealer(member) ? 'h' : 'd';
            p.Pool = poolsNow ? double(member->GetMaxHealth()) : LastingMaxHealth(member);
            auto const it = fit.Share.find(member->GetGUID());
            share.push_back(p.Role == 't' ? 0.0 : it != fit.Share.end() ? it->second : 1.0 / double(others));
            shareSum += share.back();
            pool.push_back(poolsNow ? double(member->GetHealth()) : p.Pool);
            maxPool.push_back(p.Pool);
            out.Members.push_back(p);
            living.push_back(member);
        }
        double rawTank = 0.0, rawOther = 0.0;
        for (Target const& target : targets)
        {
            rawTank += target.Tank;
            rawOther += target.Other;
        }
        for (std::size_t i = 0; i < out.Members.size(); ++i)
        {
            MemberProj& p = out.Members[i];
            share[i] /= std::max(shareSum, 1e-9);
            p.Incoming = p.Role == 't' ? rawTank * fit.Tank.Reach * fit.Tank.ReachAt(rawTank, p.Pool) : rawOther * fit.OtherReach * share[i];
            out.Inflow += p.Incoming;
            TankKit kit = p.Role == 't' ? fit.Tank : TankKit();
            if (p.Role != 't')
                kit.Spread = fit.OtherSpread;
            bodies.push_back({ p.Role == 't', pool[i], maxPool[i], p.Role == 't' ? fit.Tank.Reach : fit.OtherReach * share[i], p.Role == 't' ? 1.0 : fit.OtherOwn, kit });
            if (poolsNow)
                bodies.back().Raises = HealthRaisesOf(living[i]);
        }
        SimResult const kill = Simulate(fight, targets, LethalSpike(bodies));
        std::vector<BotDungeonPrepRules::Fought> fought;
        for (std::size_t i = 0; i < targets.size(); ++i)
            if (targets[i].Pack == FIGHTING_PACK)
                fought.push_back({ kill.DeadSec[i], targets[i].Tank + targets[i].Other });
        out.FoughtSec = BotDungeonPrepRules::FoughtSec(std::move(fought));
        out.Killed = kill.Killed;
        out.KillSec = kill.Killed ? kill.KillSec : -1.0;
        out.DamageStart = kill.DamageStart;
        out.Casts = kill.Casts;
        out.Summoned = kill.Summoned;
        out.Absorbed = kill.Absorbed;
        out.StaysDamage = kill.StaysDamage;
        for (std::size_t i = 0; i < out.Members.size(); ++i)
        {
            bool const isTank = bodies[i].Tank;
            double const own = isTank ? bodies[i].Kit.Healing(rawTank, kill.DamageStart, bodies[i].MaxPool)
                : OwnHealing(kill.DamageStart, d1) * bodies[i].Own / double(std::max<std::size_t>(others, 1));
            out.Need += std::max(0.0, out.Members[i].Incoming - own);
        }

        // The healer's throughput holds while its mana lasts, then falls to its regeneration's share.
        out.Heal = fit.PartyHeal;
        double afterOom = out.Heal;
        if (Player* const healer = HealerOf(members, tank))
        {
            BotOutputModel::Projection const projection = sBotOutputModel->Healing(healer);
            double const maxMana = double(healer->GetMaxPower(POWER_MANA));
            double const spend = projection.HasRow && projection.Fit.ManaSpentPerSec > 0.0 ? projection.Fit.ManaSpentPerSec : maxMana / SEED_MANA_SEC;
            double const regen = projection.HasRow && projection.Fit.ManaRegenPerSec > 0.0 ? projection.Fit.ManaRegenPerSec : 0.0;
            if (spend > regen && maxMana > 0.0)
            {
                out.OomSec = double(BotPrepOrders::StandMana(healer)) / (spend - regen);
                afterOom = out.Heal * regen / spend;
            }
        }
        out.PartySpikes = PartySpikesMeet(targets, LethalSpike(bodies), d1);
        bool const fails = !kill.Killed || out.PartySpikes;
        if (fails && !tankSeconds)
        {
            out.Min = 0.0;
            return out;
        }

        fight.Heal = out.Heal;
        fight.OomSec = out.OomSec;
        fight.AfterOom = afterOom;
        fight.MaxChance = fit.MaxChance * fit.Scale;
        int const first = Step(fight, std::move(targets), bodies, nullptr, tankSeconds);
        if (fails)
        {
            out.Min = 0.0;
            return out;
        }
        double deaths = 0.0;
        for (std::size_t i = 0; i < out.Members.size(); ++i)
        {
            out.Members[i].Survival = bodies[i].Survival;
            out.Members[i].Chance = DeathChance(bodies[i].Deaths);
            deaths += bodies[i].Deaths;
            out.TankDeaths += bodies[i].Tank ? bodies[i].Deaths : 0.0;
        }
        out.Deaths = deaths;
        out.Chance = DeathChance(deaths);
        if (first >= 0)
        {
            out.Min = bodies[first].Survival;
            out.Weakest = std::size_t(first);
        }
        return out;
    }

    /// The projection of \a targets with the creatures of \a joined (their targets \a extra) that come or do not: its chance is the mean over who
    /// comes, each with its own chance; its kill and its deaths are those of the fight with the likely ones. \a alone: the projection without them.
    FightProj ProjectExpected(Model const& fit, Player* tank, std::vector<Player*> const& members, std::vector<Target> const& targets, std::vector<PatrolJoin> const& joined,
        std::vector<Target> const& extra, FightProj const& alone, double d1, bool lust, bool poolsNow)
    {
        std::vector<BotGatherProjection::Joining> groups;
        std::vector<uint32> numbers;
        for (PatrolJoin const& join : joined)
            if (std::find(numbers.begin(), numbers.end(), join.Together) == numbers.end())
            {
                numbers.push_back(join.Together);
                groups.push_back({ double(join.Chance), numbers.size() - 1 });
            }
        auto const with = [&](std::vector<bool> const& comes)
        {
            std::vector<Target> all(targets);
            for (std::size_t i = 0; i < joined.size(); ++i)
                if (comes[std::size_t(std::find(numbers.begin(), numbers.end(), joined[i].Together) - numbers.begin())])
                    all.push_back(extra[i]);
            return all.size() == targets.size() ? alone : ProjectFight(fit, tank, members, std::move(all), d1, lust, poolsNow);
        };
        // The fight itself, its deaths and its length, is the one with those that come rather than not; the others are in the chance of a death.
        std::vector<bool> likely;
        for (BotGatherProjection::Joining const& group : groups)
            likely.push_back(BotPatrolRules::LikelyJoins(float(group.Chance)));
        FightProj out = with(likely);
        out.Chance = BotGatherProjection::ExpectedChance(groups, [&](std::vector<bool> const& comes)
        {
            FightProj const proj = with(comes);
            return proj.Killed ? proj.Chance : 1.0;
        });
        if (!out.Killed)
        {
            out.Killed = alone.Killed;
            out.KillSec = alone.KillSec;
        }
        if (out.Chance <= fit.MaxChance * fit.Scale)
        {
            out.Min = -1.0;
            out.PartySpikes = false;
        }
        else if (out.Min < 0.0)
            out.Min = out.KillSec;
        return out;
    }

    /// `ProjectFight` with the creatures that may join the fight before the projected kill (`BotPatrolOrders::Joiners`), each a target from the
    /// second it arrives with its chance to come. \a walks: the tank walks to this fight now.
    FightProj ProjectWithPatrols(Model const& fit, Player* tank, BotInstanceController::Run const& run, std::vector<Player*> const& members, std::vector<Target>& targets, std::vector<Creature*> const& pack,
        Position const* stand, uint32 key, double otherPerTank, double seedPerHealth, double d1, bool lust, std::vector<PatrolJoin>& joined,
        bool poolsNow = false, bool walks = true)
    {
        FightProj const alone = ProjectFight(fit, tank, members, targets, d1, lust, poolsNow);
        joined = BotPatrolOrders::Joiners(tank, run, pack, stand, alone.KillSec, walks);
        if (joined.empty() || !alone.Killed)
            return alone;
        std::vector<Target> extra;
        for (PatrolJoin const& join : joined)
        {
            extra.push_back(MakeTarget(join.Patrol, tank, members, key, fit, otherPerTank, seedPerHealth));
            extra.back().ArriveSec = join.ReturnMs / 1000.0;
        }
        return ProjectExpected(fit, tank, members, targets, joined, extra, alone, d1, lust, poolsNow);
    }

    /// The creatures of \a joined that come rather than not.
    std::size_t LikelyJoiners(std::vector<PatrolJoin> const& joined)
    {
        return std::size_t(std::count_if(joined.begin(), joined.end(), [](PatrolJoin const& join) { return BotPatrolRules::LikelyJoins(join.Chance); }));
    }

    /// Whether a gather cut before the pack \a before of \a order (keys of \a packs) has a creature of the packs left join its first part all the same, at the
    /// place that part is fought at (\a stand: the whole gather's). Such a cut only leaves out what the party fights.
    bool LeftJoins(Player* tank, BotInstanceController::Run const& run, std::map<uint32, std::vector<Creature*>>& packs, std::vector<uint32> const& order,
        std::size_t before, Position const* stand)
    {
        std::vector<Creature*> taken;
        std::vector<ObjectGuid> own;
        for (std::size_t i = 0; i < before; ++i)
            for (Creature* const creature : packs[order[i]])
            {
                taken.push_back(creature);
                own.push_back(creature->GetGUID());
            }
        Position place;
        if (stand)
        {
            bool found = false;
            uint32 tested = 0;
            Creature* blocker = nullptr;
            float blockerMargin = 0.0f;
            place = BotPullApproachOrders::TrimmedStand(tank, run, *stand, taken, &own, found, tested, blocker, blockerMargin);
        }
        std::vector<PatrolJoin> const joined = BotPatrolOrders::Joiners(tank, run, taken, stand ? &place : nullptr, 0.0, true);
        return std::any_of(joined.begin(), joined.end(), [&](PatrolJoin const& join)
        {
            return BotPatrolRules::LikelyJoins(join.Chance) && std::any_of(order.begin() + std::ptrdiff_t(before), order.end(), [&](uint32 key)
                { return std::find(packs[key].begin(), packs[key].end(), join.Patrol) != packs[key].end(); });
        });
    }

    /// `ProjectWithPatrols` of the \a targets of \a pack brought to the creatures the party is \a fighting. These are in reach
    /// from the start at the health they have and at their full rates; the brought ones keep
    /// their arrival on the tank's walk and stand at \a drawn's draw time. The members start at the health they have. With
    /// nothing fighting it is the gather's own projection from that health.
    FightProj ProjectBeside(Model const& drawn, Player* tank, BotInstanceController::Run const& run, std::vector<Player*> const& members, std::vector<Creature*> const& fighting,
        std::vector<Target>& targets, std::vector<Creature*> const& pack, Position const* stand, uint32 key, double otherPerTank, double seedPerHealth,
        double d1, bool lust, std::vector<PatrolJoin>& joined)
    {
        for (Creature const* const creature : fighting)
        {
            targets.push_back(MakeTarget(creature, tank, members, key, drawn, otherPerTank, seedPerHealth));
            targets.back().Drawn = false;
            targets.back().Pack = FIGHTING_PACK;
            MarkFighting(targets.back(), creature);
        }
        // The plan of a gather brought to a fight may take it where that fight is, so the patrols are asked for with the fight's creatures first.
        std::vector<Creature*> const all = BotGatherProjection::PlanOrder(fighting, pack);
        return ProjectWithPatrols(drawn, tank, run, members, targets, all, stand, key, otherPerTank, seedPerHealth, d1, lust, joined, true);
    }

    struct Alone { double Deaths = 0.0; double TankDeaths = 0.0; double Sec = 0.0; };

    /// The chances of a death added up over the fight of \a targets on their own, the tank's part of them and its seconds to the kill: \a fights, they fight already, in reach and with the members at the
    /// health they have; else one pack, drawn to the tank, that finds the members at their full health.
    Alone FoughtAlone(Model fit, Player* tank, std::vector<Player*> const& members, std::vector<Target> targets, double d1, bool lust, bool fights)
    {
        fit.DrawSec = fights ? 0.0 : STACK_SEC;
        for (Target& target : targets)
            target.ArriveSec = 0.0;
        FightProj const proj = ProjectFight(fit, tank, members, std::move(targets), d1, lust, fights);
        return { DeathsOf(proj.Killed ? proj.Chance : 1.0), proj.TankDeaths, proj.Killed ? proj.KillSec : BotGatherProjection::SIM_HORIZON_SEC };
    }

    /// The creature \a attacker's damage counts for: itself, a summon its summoner; null for a player's.
    Creature const* SourceOf(Unit const* attacker)
    {
        Creature const* const source = attacker->ToCreature();
        if (!source || source->IsControlledByPlayer())
            return nullptr;
        if (TempSummon const* const summon = source->ToTempSummon())
            if (Unit const* const summoner = summon->GetSummonerUnit())
                if (Creature const* const owner = summoner->ToCreature(); owner && !owner->IsControlledByPlayer())
                    return owner;
        return source;
    }

    // `spawn:entry:seconds until it comes:chance in percent` per creature that may join, comma separated.
    std::string JoinersText(std::vector<PatrolJoin> const& joined)
    {
        std::ostringstream text;
        for (PatrolJoin const& join : joined)
            text << (text.tellp() > 0 ? "," : "") << join.Patrol->GetSpawnId() << ':' << join.Patrol->GetEntry() << ':'
                 << join.ReturnMs / 1000 << ':' << std::lround(join.Chance * 100.0f);
        return text.str();
    }
}

void BotGatherCapacity::NoteIncoming(Unit const* attacker, Unit const* victim, uint64 amount, uint32 spell)
{
    if (!attacker || !victim || !amount || !victim->IsPlayer() || !victim->GetMap() || !victim->GetMap()->IsDungeon())
        return;
    Creature const* const source = SourceOf(attacker);
    if (!source)
        return;
    bool const cast = BotRotationMgr::IsInterruptibleCast(attacker->ToCreature(), spell);
    std::lock_guard<std::mutex> lock(tallyLock);
    auto& [lastMs, entries] = tallies[victim->GetGUID()];
    lastMs = getMSTime();
    Tally& tally = entries[source->GetEntry()];
    (cast ? tally.Casts : tally.Damage) += double(amount);
    tally.Sources[source->GetGUID()] += double(amount);
}

void BotGatherCapacity::NoteSelfHeal(Unit const* healer, Unit const* target, uint64 gain)
{
    if (!healer || healer != target || !gain || !target->IsPlayer() || !target->GetMap() || !target->GetMap()->IsDungeon())
        return;
    std::lock_guard<std::mutex> lock(tallyLock);
    auto& [lastMs, amount] = selfHeals[target->GetGUID()];
    lastMs = getMSTime();
    amount += double(gain);
}

void BotGatherCapacity::NoteOwnHealing(Unit const* player, uint64 amount)
{
    if (!player || !amount || !player->IsPlayer() || !player->GetMap() || !player->GetMap()->IsDungeon())
        return;
    std::lock_guard<std::mutex> lock(tallyLock);
    auto& [lastMs, sum] = ownHeals[player->GetGUID()];
    lastMs = getMSTime();
    sum += double(amount);
}

bool BotGatherCapacity::TakesWholePool(Unit const* creature, Group const* group)
{
    if (!creature || !group || !creature->GetMap() || !creature->GetMap()->IsDungeon())
        return false;
    InstanceMap const* const instance = creature->GetMap()->ToInstanceMap();
    ChallengeModeRun const* const challenge = instance ? instance->GetChallengeModeRun() : nullptr;
    double tank = 0.0, other = 0.0, spike = 0.0;
    if (!LookupIncoming(creature->GetEntry(), challenge ? std::max<uint32>(challenge->GetLevel(), 2) : 2, tank, other, &spike) || spike <= 0.0)
        return false;
    for (GroupReference const& reference : group->GetMembers())
        if (Player const* const member = reference.GetSource(); member && member->IsAlive() && member->GetMap() == creature->GetMap()
            && !sBotLfgMgr->IsPartyTank(member) && double(member->GetMaxHealth()) <= spike)
            return true;
    return false;
}

double BotGatherCapacity::PullCost(BotInstanceController& controller, Player* tank, BotDungeonMgr::Run const& run, Creature const* creature)
{
    Party& party = controller.GatherCapacity().Parties[run.Group];
    SeedModel(party.Fit, tank, run.PullRoute.KeyLevel ? run.PullRoute.KeyLevel : 2);
    std::vector<Player*> const members = Members(tank);
    double partyHealth = 0.0;
    for (Player const* const member : members)
        partyHealth += double(member->GetMaxHealth());
    double const d1 = SeedDamage(members, nullptr) * party.Fit.DamageMult;
    if (d1 <= 0.0 || partyHealth <= 0.0)
        return 0.0;
    Target const target = MakeTarget(creature, tank, members, run.PullRoute.KeyLevel ? run.PullRoute.KeyLevel : 2, party.Fit, SEED_OTHER_PER_TANK, 0.0);
    return target.Health / d1 * (target.Tank * party.Fit.Tank.Reach + target.Other * party.Fit.OtherReach) / partyHealth;
}

namespace
{
    /// `bot_dungeon_pace` by map and route.
    std::mutex paceLock;
    std::map<std::pair<uint32, uint32>, BotGatherSpare::Way> paceWays;
    /// `bot_dungeon_draw` by map and route: the pull a gather begins with and the second of the log's first blow, in the order of the seconds.
    std::map<std::pair<uint32, uint32>, std::vector<std::pair<uint32, double>>> paceDraws;

    /// Whether a creature of the route's pull \a number is dead or fights. One whose place no player has come near yet does neither.
    bool PullBegun(Map* map, BotDungeonRoute::Route const& route, uint32 number)
    {
        auto const pull = std::ranges::find_if(route.Pulls, [number](BotDungeonRoute::Pull const& of) { return !of.Added && of.Number == number; });
        return pull != route.Pulls.end() && std::ranges::any_of(pull->Spawns, [map](uint64 spawn)
        {
            auto const range = map->GetCreatureBySpawnIdStore().equal_range(spawn);
            if (range.first == range.second)
            {
                CreatureData const* const data = sObjectMgr->GetCreatureData(spawn);
                return !data || map->IsGridLoaded(data->spawnPoint) || map->GetCreatureRespawnTime(spawn);
            }
            return std::none_of(range.first, range.second, [](auto const& of) { return of.second->IsAlive() && !of.second->IsInCombat(); });
        });
    }
}

BotGatherCapacity::Spare BotGatherCapacity::SpareOf(Player const* tank, BotDungeonMgr::Run const& run)
{
    Spare out;
    InstanceMap* const instance = tank->GetMap()->ToInstanceMap();
    ChallengeModeRun const* const challenge = instance ? instance->GetChallengeModeRun() : nullptr;
    InstanceScenario* const scenario = instance ? instance->GetInstanceScenario() : nullptr;
    InstanceScript const* const script = instance ? instance->GetInstanceScript() : nullptr;
    if (!run.PullRoute.KeyLevel || !challenge || !scenario || !script)
        return out;
    BotGatherSpare::Way way;
    std::vector<std::pair<uint32, double>> pulls;
    {
        std::lock_guard<std::mutex> lock(paceLock);
        auto const it = paceWays.find({ run.MapId, run.PullRoute.RouteId });
        if (it == paceWays.end() || it->second.Places.empty())
            return out;
        way = it->second;
        if (auto const of = paceDraws.find(it->first); of != paceDraws.end())
            pulls = of->second;
    }
    std::vector<BotGatherSpare::Draw> draws;
    if (BotDungeonRoute::Route const* const route = run.PullRoute.Route.get())
        for (auto const& [number, sec] : pulls)
            draws.push_back({ sec, PullBegun(instance, *route, number) });
    way.Pace = BotGatherSpare::PaceAt(way.Pace, run.PullRoute.KeyLevel);
    uint64 forces = 0, needed = 0;
    if (!scenario->GetProgressBar(forces, needed) || !needed)
        return out;
    uint32 bosses = 0;
    for (uint32 id = 0; id < script->GetEncounterCount(); ++id)
        bosses += script->GetBossState(id) == DONE ? 1 : 0;
    uint32 const enough = uint32(std::min(forces, needed));
    double const elapsedSec = challenge->GetElapsedMs() / 1000.0, logSec = BotGatherSpare::BeforeNextDraw(BotGatherSpare::AtSec(way, enough, bosses), draws);
    double const playedSec = elapsedSec - challenge->GetPenaltyMs() / 1000.0;
    out.Known = true;
    out.LeftSec = way.Places.back().Sec - logSec;
    out.Pace = BotGatherSpare::PaceOf(way, playedSec, logSec);
    out.RouteLeft = way.Places.back().Sec > 0.0 ? out.LeftSec / way.Places.back().Sec : 0.0;
    out.Sec = BotGatherSpare::SpareSec(challenge->GetTimeLimitMs() / 1000.0, elapsedSec, out.LeftSec, out.Pace, out.RouteLeft);
    return out;
}

bool BotGatherCapacity::FitsBeside(BotInstanceController& controller, Player* tank, BotDungeonMgr::Run const& run,
    std::vector<Creature*> const& fighting, std::vector<Creature*> const& next, double& killSec, Position const* place, double* survSec, bool* partySpikes, EitherWay* either)
{
    Party& party = controller.GatherCapacity().Parties[run.Group];
    SeedModel(party.Fit, tank, run.PullRoute.KeyLevel ? run.PullRoute.KeyLevel : 2);
    std::vector<Player*> const members = Members(tank);
    double const d1 = SeedDamage(members, nullptr) * party.Fit.DamageMult;
    NoteAway(party.Fit, members, tank, run);
    std::optional<Position> const at = BotGatherProjection::FightPlace(fighting, next, place);
    if (d1 <= 0.0 || !at)
        return false;
    uint32 const key = run.PullRoute.KeyLevel ? run.PullRoute.KeyLevel : 2;
    // A pack brought to a fight is reached after the tank's walk and stands at the fight once it is drawn there.
    Model drawn = party.Fit;
    double const walkSec = fighting.empty() ? 0.0 : WalkSec(tank->GetExactDist2d(next.front()), BotTankTools::GatherTag(tank).RangeYd, GATHER_YD_PER_SEC);
    if (!fighting.empty())
    {
        drawn.DrawSec = DrawSecOf(PacksOf(next), walkSec, STACK_SEC, drawn.DrawSec);
        drawn.MaxChance = OVERLAP_MAX_DEATH_CHANCE;
    }
    std::vector<Target> targets;
    for (Creature const* const creature : next)
    {
        targets.push_back(MakeTarget(creature, tank, members, key, party.Fit, SEED_OTHER_PER_TANK, 0.0));
        targets.back().ArriveSec = walkSec;
        targets.back().Pack = 1;
    }
    // The haste is not counted: the gather's own choice decides about it.
    std::vector<PatrolJoin> joined;
    std::vector<Target> const brought(targets);
    FightProj proj = ProjectBeside(drawn, tank, run, members, fighting, targets, next, &*at, key, SEED_OTHER_PER_TANK, 0.0, d1, false, joined);
    if (either)
    {
        either->Chance = proj.Chance;
        either->Passes = proj.Killed && proj.Min < 0.0;
        either->FoughtSec = proj.FoughtSec;
        either->ArriveSec = proj.ArriveSec;
        Spare const spare = fighting.empty() ? Spare() : SpareOf(tank, run);
        either->SpareSec = spare.Sec;
        if (!fighting.empty() && proj.Killed && proj.Deaths > 0.0 && (proj.Min >= 0.0 || spare.Known) && !proj.PartySpikes)
        {
            Alone const fought = FoughtAlone(party.Fit, tank, members, { targets.begin() + std::ptrdiff_t(brought.size()), targets.end() }, d1, false, true);
            Alone const later = FoughtAlone(party.Fit, tank, members, brought, d1, false, false);
            double const with = DeathsOf(proj.Chance), apart = fought.Deaths + later.Deaths, limit = drawn.MaxChance * drawn.Scale;
            either->Added = AddedChance(with, apart);
            either->SavedSec = fought.Sec + walkSec + later.Sec - proj.KillSec;
            double const expected = BotGatherSpare::Expected(with, true);
            double const after = BotGatherSpare::Expected(fought.Deaths, true) + BotGatherSpare::Expected(later.Deaths, false);
            either->ShareSec = BotGatherSpare::WorthSec(spare.Sec, expected - after, spare.RouteLeft);
            either->Waits = BotGatherSpare::Waits(expected, after, either->SavedSec + BotGatherSpare::BETWEEN_SEC, spare.Sec, spare.RouteLeft);
            if (TakesTogether(with, proj.TankDeaths, apart, std::max(fought.Deaths, later.Deaths), limit, drawn.Scale)
                || WorthTogether(with, proj.TankDeaths, apart, fought.TankDeaths + later.TankDeaths, proj.KillSec, fought.Sec + walkSec + later.Sec + BotGatherSpare::BETWEEN_SEC, drawn.Scale))
                proj.Min = -1.0;
        }
    }
    killSec = proj.KillSec;
    if (survSec)
        *survSec = proj.Min;
    if (partySpikes)
        *partySpikes = proj.PartySpikes;
    return proj.Killed && proj.Min < 0.0;
}

std::size_t BotGatherCapacity::LivingAtArrival(BotInstanceController& controller, Player* tank, BotDungeonMgr::Run const& run,
    std::vector<Creature*> const& fighting, Creature const* next)
{
    Party& party = controller.GatherCapacity().Parties[run.Group];
    SeedModel(party.Fit, tank, run.PullRoute.KeyLevel ? run.PullRoute.KeyLevel : 2);
    std::vector<double> health;
    for (Creature const* const creature : fighting)
        health.push_back(double(creature->GetHealth()) + AbsorbOf(creature));
    return BotGatherProjection::LivingAt(std::move(health), SeedDamage(Members(tank), nullptr) * party.Fit.DamageMult, party.Fit.AoeExp,
        BotGatherProjection::WalkSec(tank->GetExactDist2d(next), BotTankTools::GatherTag(tank).RangeYd, GATHER_YD_PER_SEC));
}

BotGatherCapacity::BossFit BotGatherCapacity::FitsBoss(BotInstanceController& controller, Player* tank, BotDungeonMgr::Run const& run,
    std::vector<Creature*> const& pack, Creature const* boss, double arriveSec, bool ahead)
{
    BossFit out;
    Party& party = controller.GatherCapacity().Parties[run.Group];
    uint32 const key = run.PullRoute.KeyLevel ? run.PullRoute.KeyLevel : 2;
    SeedModel(party.Fit, tank, key);
    std::vector<Player*> const members = Members(tank);
    double const d1 = SeedDamage(members, nullptr) * party.Fit.DamageMult;
    double tankRate = 0.0, otherRate = 0.0;
    if (d1 <= 0.0 || pack.empty() || !LookupIncoming(boss->GetEntry(), key, tankRate, otherRate))
        return out;
    Model fit = party.Fit;
    fit.DrawSec = 0.0;
    std::vector<Target> targets;
    for (Creature const* const creature : pack)
    {
        targets.push_back(MakeTarget(creature, tank, members, key, party.Fit, SEED_OTHER_PER_TANK, 0.0));
        targets.back().Drawn = false;
        targets.back().Pack = FIGHTING_PACK;
        if (!ahead)
            MarkFighting(targets.back(), creature);
    }
    Target comes = MakeTarget(boss, tank, members, key, party.Fit, SEED_OTHER_PER_TANK, 0.0);
    comes.Drawn = false;
    comes.Stays = true;
    comes.ArriveSec = arriveSec;
    std::vector<Target> alone = { comes };
    alone.front().Stays = false;
    std::vector<Target> const own(targets);
    targets.push_back(std::move(comes));
    // The major cooldowns wait for the boss (`BotLustOrders`).
    double const burstHeldSec = std::max(0.0, arriveSec);
    FightProj const with = ProjectFight(fit, tank, members, std::move(targets), d1, false, !ahead, 0.0, burstHeldSec);
    if (!with.Killed || with.PartySpikes || with.KillSec <= 0.0)
        return out;
    FightProj const without = ProjectFight(fit, tank, members, std::move(alone), d1, false, !ahead, with.KillSec, burstHeldSec);
    out.KillSec = with.KillSec;
    out.Chance = with.Chance;
    out.TankChance = BotGatherProjection::DeathChance(with.TankDeaths);
    out.Added = BotGatherProjection::AddedChance(with.Deaths, without.Deaths);
    // The boss loses health meanwhile, which the party would take from it alone later.
    out.SavedSec = FoughtAlone(party.Fit, tank, members, own, d1, false, !ahead).Sec + with.StaysDamage / d1 - with.KillSec;
    out.Fits = BotGatherProjection::BossTakesPack(with.Deaths, with.TankDeaths, without.Deaths, OVERLAP_MAX_DEATH_CHANCE)
        || BotGatherProjection::WorthBesideBoss(with.Deaths, with.TankDeaths, without.Deaths, without.TankDeaths, out.SavedSec);
    // What the pack holds beside the boss over what it holds alone, against the seconds the key can spare.
    if (Spare const spare = SpareOf(tank, run); out.Fits && spare.Known && std::isfinite(with.Deaths) && std::isfinite(without.Deaths))
    {
        double const apart = BotGatherSpare::Expected(without.Deaths, true) + BotGatherSpare::Expected(FoughtAlone(party.Fit, tank, members, own, d1, false, !ahead).Deaths, !ahead);
        double const expected = BotGatherSpare::Expected(with.Deaths, true);
        out.SpareSec = spare.Sec;
        out.Waits = BotGatherSpare::Waits(expected, apart, out.SavedSec + BotGatherSpare::BETWEEN_SEC, spare.Sec, spare.RouteLeft);
        out.Fits = !out.Waits;
    }
    return out;
}

BotDungeonPrepRules::BossDemand BotGatherCapacity::DemandOf(BotInstanceController& controller, Player* tank, BotDungeonMgr::Run const& run,
    Creature const* boss, std::vector<Creature*> const& pack)
{
    /// The least share of the projected damage on one creature a party keeps up over a whole boss: its cooldowns run out, it moves and it breaks off.
    static constexpr double BOSS_DAMAGE_SHARE = 0.7;
    BotDungeonPrepRules::BossDemand demand;
    Party& party = controller.GatherCapacity().Parties[run.Group];
    uint32 const key = run.PullRoute.KeyLevel ? run.PullRoute.KeyLevel : 2;
    SeedModel(party.Fit, tank, key);
    std::vector<Player*> const members = Members(tank);
    double const d1 = SeedDamage(members, nullptr) * party.Fit.DamageMult;
    double pool = 0.0, onTank = 0.0, onOthers = 0.0;
    for (Player const* const member : members)
        pool += double(member->GetMaxHealth());
    if (d1 <= 0.0 || pool <= 0.0 || !LookupIncoming(boss->GetEntry(), key, onTank, onOthers))
        return demand;
    demand.LoadPctS = 100.0 * (onTank + onOthers) / pool;
    demand.Sec = double(boss->GetHealth()) / (d1 * BOSS_DAMAGE_SHARE);
    double health = 0.0;
    std::size_t living = 0;
    for (Creature const* const creature : pack)
        if (creature && creature->IsAlive() && BotCarryOrders::IntoOf(run, creature) != boss->GetEntry())
        {
            health += double(creature->GetHealth()) + AbsorbOf(creature);
            ++living;
        }
    if (living)
        demand.PackSec = health / (d1 * std::pow(double(living), party.Fit.AoeExp));
    return demand;
}

bool BotGatherCapacity::FitsCalled(BotInstanceController& controller, Player* tank, BotDungeonMgr::Run const& run, uint32 entry, double arriveSec,
    uint32 now, double& killSec, double& survSec)
{
    Party& party = controller.GatherCapacity().Parties[run.Group];
    SeedModel(party.Fit, tank, run.PullRoute.KeyLevel ? run.PullRoute.KeyLevel : 2);
    std::vector<Player*> const members = Members(tank);
    double const d1 = SeedDamage(members, nullptr) * party.Fit.DamageMult;
    if (d1 <= 0.0)
        return false;
    uint32 const key = run.PullRoute.KeyLevel ? run.PullRoute.KeyLevel : 2;
    Group* const group = tank->GetGroup();
    Model drawn = party.Fit;
    drawn.DrawSec = 0.0;

    std::set<ObjectGuid> guids(run.Pack.begin(), run.Pack.end());
    for (ObjectGuid const& guid : run.Pull.Leftover)
        if (IsFightableHostile(tank, tank->GetMap()->GetCreature(guid)))
            guids.insert(guid);
    if (Decision const& d = party.Open; d.Open)
    {
        guids.insert(d.Creatures.begin(), d.Creatures.end());
        guids.insert(d.Beside.begin(), d.Beside.end());
        if (run.Chain.ChainGathering)
            drawn.DrawSec = std::max(0.0, d.ProjDrawSec - getMSTimeDiff(d.FirstFightMs ? d.FirstFightMs : d.MadeMs, now) / 1000.0);
    }
    std::vector<Target> targets;
    Creature const* like = nullptr;
    for (ObjectGuid const& guid : guids)
    {
        Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid);
        if (!creature || !creature->IsAlive())
            continue;
        like = creature;
        bool const fights = BotDungeonMgr::FightsParty(creature, group);
        if (!fights && !run.Chain.ChainGathering)
            continue;
        targets.push_back(MakeTarget(creature, tank, members, key, party.Fit, SEED_OTHER_PER_TANK, 0.0));
        if (fights)
            MarkFighting(targets.back(), creature);
        else
            targets.back().ArriveSec = drawn.DrawSec * 0.5;
    }
    if (!like)
        for (auto const& [spawnId, creature] : tank->GetMap()->GetCreatureBySpawnIdStore())
            if (creature && creature->IsAlive() && creature->IsInWorld() && run.PullRoute.Route && run.PullRoute.Route->Holds(spawnId))
            {
                like = creature;
                break;
            }
    double const health = like ? HealthLike(entry, like) : 0.0;
    if (health <= 0.0)
        return true;    // nothing to measure it by: the guide's timing holds
    Target called;
    called.Entry = entry;
    called.Health = health;
    called.MaxHealth = health;
    called.Drawn = false;
    // It fights its caller until the party meets at the stand: the drawing tank does not have it before.
    called.ArriveSec = std::max(arriveSec, drawn.DrawSec);
    if (!SetIncoming(called, key))
        GuessIncoming(called, party.Fit.InflowPerHealth * health, party.Fit.InflowPerHealth * health * SEED_OTHER_PER_TANK);
    targets.push_back(called);
    // The creatures the gather's choice expects and that are not here yet come to this fight too.
    std::vector<PatrolJoin> joined;
    std::vector<Target> extra;
    if (Decision const& d = party.Open; d.Open)
        for (Decision::Expected const& expected : d.Joins)
            if (Creature* const creature = ObjectAccessor::GetCreature(*tank, expected.Guid); creature && creature->IsAlive() && !BotDungeonMgr::FightsParty(creature, group))
            {
                double const at = d.FirstFightMs ? expected.Sec - getMSTimeDiff(d.FirstFightMs, now) / 1000.0 : double(expected.Sec);
                if (at < 0.0)
                    continue;    // it had its time to come
                joined.push_back({ creature, uint32(at * 1000.0), 0.0f, expected.Chance, expected.Together });
                extra.push_back(MakeTarget(creature, tank, members, key, party.Fit, SEED_OTHER_PER_TANK, 0.0));
                extra.back().ArriveSec = at;
            }
    FightProj const alone = ProjectFight(drawn, tank, members, targets, d1, false, true);
    FightProj const proj = joined.empty() || !alone.Killed ? alone : ProjectExpected(drawn, tank, members, targets, joined, extra, alone, d1, false, true);
    killSec = proj.KillSec;
    survSec = proj.Min;
    return proj.Killed && proj.Min < 0.0;
}

std::vector<BotGatherProjection::Summon> BotGatherCapacity::Summons(Creature const* creature)
{
    return SummonsOf(creature, 0);
}

namespace
{
    /// The factor on the model's damage and the exponent over the creature count, as the fights of \a bot's party measured them.
    std::pair<double, double> MeasuredDamage(Player* bot)
    {
        if (Group const* const group = bot->GetGroup())
            if (BotControllerRef const controller = BotControllerRef::OfObject(bot))
                if (auto const it = controller->GatherCapacity().Parties.find(group->GetGUID()); it != controller->GatherCapacity().Parties.end() && it->second.Fit.Seeded)
                    return { it->second.Fit.DamageMult, it->second.Fit.AoeExp };
        return { 1.0, BotGatherCapacity::Model().AoeExp };
    }
}

double BotGatherCapacity::DamagePerCreature(Player* bot, std::vector<Player*> const& members, std::size_t creatures)
{
    auto const [mult, exponent] = MeasuredDamage(bot);
    double const n = double(std::max<std::size_t>(1, creatures));
    return SeedDamage(members, nullptr) * mult * std::pow(n, exponent) / n;
}

double BotGatherCapacity::StrikeDamage(Player* bot, Player* member)
{
    return SeedDamage({ member }, nullptr) * MeasuredDamage(bot).first;
}

double BotGatherCapacity::HealthLeft(Creature const* creature)
{
    return double(creature->GetHealth()) + AbsorbOf(creature);
}

double BotGatherCapacity::EndSec(Player* tank, std::vector<Creature*> const& creatures, bool butOne)
{
    std::vector<Player*> dealers;
    for (Player* const member : Members(tank))
        if (member != tank && !sBotRotationMgr->IsPartyHealer(member))
            dealers.push_back(member);
    std::vector<double> healths;
    for (Creature const* const creature : creatures)
        if (creature->IsAlive())
            healths.push_back(HealthLeft(creature));
    if (butOne && !healths.empty())
        healths.erase(std::max_element(healths.begin(), healths.end()));
    auto const [mult, exponent] = MeasuredDamage(tank);
    return BotFinish::EndSec(std::move(healths), SeedDamage(dealers, nullptr) * mult, exponent);
}

std::vector<BotGatherProjection::TankSecond> BotGatherCapacity::TankAhead(BotInstanceController& controller, Player* tank, BotDungeonMgr::Run const& run,
    std::map<ObjectGuid, float> const& joins, double standSec, uint32 now, std::vector<ObjectGuid>* bodies /*= nullptr*/)
{
    std::vector<BotGatherProjection::TankSecond> out;
    auto const it = controller.GatherCapacity().Parties.find(run.Group);
    if (it == controller.GatherCapacity().Parties.end() || !it->second.Open.Open)
        return out;
    Party& party = it->second;
    uint32 const key = run.PullRoute.KeyLevel ? run.PullRoute.KeyLevel : 2;
    SeedModel(party.Fit, tank, key);
    std::vector<Player*> const members = Members(tank);
    double const d1 = SeedDamage(members, nullptr) * party.Fit.DamageMult;
    if (d1 <= 0.0)
        return out;
    Group* const group = tank->GetGroup();
    Decision const& d = party.Open;
    Model drawn = party.Fit;
    drawn.DrawSec = standSec;
    std::vector<Target> targets;
    std::set<ObjectGuid> guids(d.Creatures.begin(), d.Creatures.end());
    guids.insert(d.Beside.begin(), d.Beside.end());
    for (ObjectGuid const& guid : guids)
    {
        Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid);
        if (!creature || !creature->IsAlive())
            continue;
        targets.push_back(MakeTarget(creature, tank, members, key, party.Fit, SEED_OTHER_PER_TANK, 0.0));
        if (BotDungeonMgr::FightsParty(creature, group))
            MarkFighting(targets.back(), creature);
        else if (auto const join = joins.find(guid); join != joins.end())
            targets.back().ArriveSec = join->second;
        else
            targets.back().ArriveSec = standSec;
    }
    // What the choice expects to come beside them, where it is likely to.
    for (Decision::Expected const& expected : d.Joins)
    {
        Creature const* const creature = expected.Chance >= 0.5f && !guids.count(expected.Guid) ? ObjectAccessor::GetCreature(*tank, expected.Guid) : nullptr;
        double const at = d.FirstFightMs ? expected.Sec - getMSTimeDiff(d.FirstFightMs, now) / 1000.0 : double(expected.Sec);
        if (!creature || !creature->IsAlive() || at < 0.0)
            continue;
        targets.push_back(MakeTarget(creature, tank, members, key, party.Fit, SEED_OTHER_PER_TANK, 0.0));
        targets.back().ArriveSec = at;
    }
    if (!targets.empty())
        ProjectFight(drawn, tank, members, std::move(targets), d1, false, true, 0.0, 0.0, &out);
    if (bodies)
    {
        bodies->clear();
        for (Player const* const member : members)
            if (member->IsAlive())
                bodies->push_back(member->GetGUID());
    }
    return out;
}

bool BotGatherCapacity::TankIncoming(uint32 entry, uint32 key, double& perSec, double* others)
{
    double other = 0.0;
    bool const found = LookupIncoming(entry, key, perSec, other);
    if (others)
        *others = other;
    return found;
}

void BotGatherCapacity::LoadIncoming()
{
    uint32 seeds = 0, learned = 0;
    {
        std::lock_guard<std::mutex> lock(incomingLock);
        incomingRows.clear();
        if (QueryResult result = CharacterDatabase.Query("SELECT entry, key_level, source, tank_dps, other_dps, weight_s, other_spike, spike_fights, other_scatter FROM bot_gather_incoming"))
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
                row.Spike = fields[6].GetDouble();
                row.SpikeFights = fields[7].GetDouble();
                row.Scatter = fields[8].GetDouble();
                row.Learned = isLearned;
                ++(isLearned ? learned : seeds);
            } while (result->NextRow());
        }
    }
    std::size_t ways = 0;
    {
        std::lock_guard<std::mutex> lock(paceLock);
        paceWays.clear();
        if (QueryResult result = CharacterDatabase.Query("SELECT map_id, route, log_sec, forces, bosses, pace FROM bot_dungeon_pace ORDER BY map_id, route, log_sec"))
            do
            {
                Field* const f = result->Fetch();
                BotGatherSpare::Way& way = paceWays[{ f[0].GetUInt32(), f[1].GetUInt32() }];
                way.Places.push_back({ double(f[2].GetUInt32()), f[3].GetUInt32(), f[4].GetUInt32() });
                way.Pace = f[5].GetFloat();
            } while (result->NextRow());
        ways = paceWays.size();
        paceDraws.clear();
        if (QueryResult result = CharacterDatabase.Query("SELECT map_id, route, pull, log_sec FROM bot_dungeon_draw ORDER BY map_id, route, log_sec"))
            do
            {
                Field* const f = result->Fetch();
                paceDraws[{ f[0].GetUInt32(), f[1].GetUInt32() }].emplace_back(f[2].GetUInt32(), f[3].GetFloat());
            } while (result->NextRow());
    }
    std::size_t tanks = 0, healers = 0, shields = 0;
    {
        std::lock_guard<std::mutex> lock(incomingLock);
        shieldShares.clear();
        if (QueryResult result = CharacterDatabase.Query("SELECT spell, health_share FROM bot_creature_shield"))
            do
            {
                Field* const f = result->Fetch();
                shieldShares[f[0].GetUInt32()] = f[1].GetDouble();
            } while (result->NextRow());
        shields = shieldShares.size();
        tankRows.clear();
        healerRows.clear();
        if (QueryResult result = CharacterDatabase.Query("SELECT spec, key_level, source, raw_share, reach, heal_taken, heal_dealt, heal_health, spread, reach_slope, weight_s FROM bot_gather_tank"))
            do
            {
                Field* const f = result->Fetch();
                tankRows[{ f[0].GetUInt32(), f[1].GetUInt32() }] = { { f[3].GetDouble(), f[4].GetDouble(), f[5].GetDouble(), f[6].GetDouble(), f[7].GetDouble(), f[8].GetDouble(), f[9].GetDouble() },
                    f[10].GetDouble(), f[2].GetString() };
            } while (result->NextRow());
        if (QueryResult result = CharacterDatabase.Query("SELECT spec, key_level, source, heal_health, others_reach, others_spread, weight_s FROM bot_gather_healer"))
            do
            {
                Field* const f = result->Fetch();
                healerRows[{ f[0].GetUInt32(), f[1].GetUInt32() }] = { f[3].GetDouble(), f[4].GetDouble(), f[5].GetDouble(), f[6].GetDouble(), f[2].GetString() };
            } while (result->NextRow());
        tanks = tankRows.size();
        healers = healerRows.size();
    }
    BotEvent("Debug", "startup", "gather_incoming_load").By("framework").UInt("seed_rows", seeds).UInt("learned_rows", learned)
        .UInt("tank_rows", tanks).UInt("healer_rows", healers).UInt("shield_rows", shields).UInt("pace_routes", ways).Emit();
}

bool BotGatherCapacity::Choose(BotInstanceController& controller, Player* tank, BotDungeonMgr::Run& run, uint32 chain, std::vector<uint64>& spawns,
    BotDungeonRoute::Route const* route, uint32 now, Asked* asked)
{
    if (!route || spawns.empty())
        return false;
    BotPerf::Scope const perfScope(BotPerf::Id::GatherChoose);
    Map* const map = tank->GetMap();
    Group* const group = tank->GetGroup();

    float const linkYd = std::max(LINK_MIN_YD, sWorld->getFloatConfig(CONFIG_CREATURE_FAMILY_ASSISTANCE_RADIUS));
    // The chain's living creatures grouped by route pull (spawns off the route last), each route pull split into its packs:
    // creatures of one formation, or within the assistance radius of each other, are one pack. A unit's key is its route
    // pull times UNIT_SLOTS plus its pack's rank on the walk from the pull before, so the keys run in the order they are drawn.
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
    BotGatherSet::Place walkedTo(tank->GetPositionX(), tank->GetPositionY());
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
        std::vector<std::vector<Creature*>> packed;
        std::vector<std::vector<BotGatherSet::Place>> places;
        for (auto& [r, pack] : packs)
        {
            places.emplace_back();
            for (Creature const* const creature : pack)
                places.back().emplace_back(creature->GetPositionX(), creature->GetPositionY());
            packed.push_back(std::move(pack));
        }
        std::vector<std::size_t> const ranked = BotGatherSet::InWalkOrder(places, walkedTo);
        for (std::size_t k = 0; k < ranked.size() && k < UNIT_SLOTS; ++k)
        {
            uint32 const key = number * UNIT_SLOTS + uint32(k);
            for (Creature* const creature : packed[ranked[k]])
            {
                byPull[key].push_back(creature);
                pullOfSpawn[creature->GetSpawnId()] = key;
            }
        }
    }
    if (byPull.size() < (asked ? 1 : 2))
        return false;
    std::vector<uint32> order;
    for (auto const& [key, creatures] : byPull)
        order.push_back(key);
    // An added pull stands among the route's where it is fought, not where its number puts it.
    auto const place = [&](uint32 key)
    {
        for (std::size_t i = 0; i < route->Pulls.size(); ++i)
            if (route->Pulls[i].Number == key / UNIT_SLOTS)
                return i;
        return route->Pulls.size();
    };
    std::stable_sort(order.begin(), order.end(), [&](uint32 a, uint32 b) { return place(a) < place(b); });

    // What the party still fights is part of every candidate's fight.
    std::vector<Creature*> beside;
    float besideHealth = 0.0f;
    if (asked)
        beside = asked->Fighting;
    else
        for (ObjectGuid const& guid : run.Pull.Leftover)
            if (Creature* const creature = map->GetCreature(guid); creature && IsFightableHostile(tank, creature))
                beside.push_back(creature);
    for (Creature const* const creature : beside)
        besideHealth += creature->GetHealthPct() / 100.0f;

    // The pack of the pull's head is always taken (else the committed pack's units). A head that fights already is in no unit: beside a fight
    // nothing is taken then that the projection or the bounds refuse.
    std::set<uint32> base;
    for (uint32 const key : order)
        for (Creature* const creature : byPull[key])
            if (asked ? creature == asked->Head : creature->GetGUID() == run.Pull.WalkHead)
                base.insert(key);
    if (base.empty() && !asked)
        for (uint32 const key : order)
            for (Creature* const creature : byPull[key])
                if (std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end())
                    base.insert(key);
    if (base.empty() && beside.empty())
        base.insert(order.front());
    // A question may be answered with nothing.
    bool const takesFirst = !base.empty() && !asked;

    BotGatherCapacity::Board& board = controller.GatherCapacity();
    Party& party = board.Parties[run.Group];
    Model& fit = party.Fit;
    uint32 const keyLevel = run.PullRoute.KeyLevel ? run.PullRoute.KeyLevel : 2;
    SeedModel(fit, tank, keyLevel);
    std::vector<Player*> const members = Members(tank);
    std::string perMember;
    double const seedDamage = SeedDamage(members, &perMember);
    double const d1 = seedDamage * fit.DamageMult;
    NoteAway(fit, members, tank, run);
    // A haste the schedule keeps for a later fight is not one this gather is projected with.
    bool const lust = LustReady(tank, members) && !BotLustOrders::Holds(controller, run.Group);

    // Each creature's rates from its entry's row; a creature without one takes the chain's rows' rate per maximum health (else
    // the seed's per-creature rate).
    double knownTank = 0.0, knownOther = 0.0, knownMax = 0.0, maxSum = 0.0;
    uint32 known = 0, unknown = 0;
    for (auto const& [key, creatures] : byPull)
        for (Creature* const creature : creatures)
        {
            double t = 0.0, o = 0.0;
            maxSum += double(creature->GetMaxHealth());
            if (LookupIncoming(creature->GetEntry(), keyLevel, t, o))
            {
                knownTank += t;
                knownOther += o;
                knownMax += double(creature->GetMaxHealth());
                ++known;
            }
            else
                ++unknown;
        }
    if (fit.InflowPerHealth <= 0.0 && knownMax > 0.0)
        fit.InflowPerHealth = knownTank / knownMax;
    double const otherPerTank = knownTank > 0.0 ? knownOther / knownTank : SEED_OTHER_PER_TANK;
    double const seedPerHealth = maxSum > 0.0 ? SEED_INFLOW_PER_CREATURE * ChallengeModeRun::GetLevelMultiplier(keyLevel)
        / ChallengeModeRun::GetLevelMultiplier(SEED_INFLOW_KEY) * (known + unknown) / maxSum : 0.0;
    BotDungeonMgr::ChainStand const stand = sBotDungeonMgr->ChainStandOf(run.MapId, chain);
    Position const* const standPos = stand.Place();

    // A candidate is the head's pack and a prefix of the route pulls, closed over the creature assistance radius: another route
    // pull with a creature that close to one of the candidate's is drawn with it (it assists, or stands where the fight is), so it
    // counts in the candidate's projection and is taken with it.
    auto const linked = [&](uint32 a, uint32 b)
    {
        for (Creature const* const x : byPull[a])
            for (Creature const* const y : byPull[b])
                if (x->GetExactDist2d(y) <= linkYd)
                    return true;
        return false;
    };
    auto const closed = [&](std::set<uint32> taken)
    {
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
    auto const closure = [&](std::size_t p)
    {
        std::set<uint32> taken(base);
        taken.insert(order.begin(), order.begin() + p);
        return closed(std::move(taken));
    };

    uint32 ceiling = 0;
    for (auto const& [number, creatures] : byPull)
        ceiling += uint32(creatures.size());
    std::ostringstream candidates;
    std::set<uint32> chosenSet;
    std::set<uint32> lastSet;
    FightProj chosenProj;
    char const* reason = "forced";
    bool chosenPass = false;
    double chosenDraw = fit.DrawSec;
    uint32 creaturesAt = 0;
    std::string chosenJoined;
    std::vector<Decision::Expected> chosenExpected;
    uint32 const gatherMax = !run.PullRoute.KeyLevel ? 0 : run.GatherMax ? *run.GatherMax : sBotConfig->Dungeon.GatherMaxCreatures;
    float const tagYd = BotTankTools::GatherTag(tank).RangeYd;
    // Why the last candidate was not taken, and what was projected for it.
    std::string refusal;
    FightProj refusedProj;
    bool bounded = false;
    // What the keystone can spare: a pack is not added to a fight that runs when it can pay for a fight of its own.
    Spare const spare = SpareOf(tank, run);
    // Whether the party takes the packs \a taken: the largest candidate it takes so far is the chosen one, \a first in any case.
    std::size_t const present = std::size_t(std::count_if(members.begin(), members.end(), [](Player const* member) { return member->IsAlive(); }));
    using BotDungeonPrepRules::GatherTake;
    GatherTake const take = BotDungeonPrepRules::GatherTakeOf(BotDungeonPrepRules::GivenGatherWhole(!BotInstanceController::RouteGivenTo(run.Group).empty(),
        group ? group->GetMembersCount() : members.size(), present), !beside.empty(), takesFirst);
    auto const ask = [&](std::set<uint32> const& taken, bool first, bool subset)
    {
        std::vector<Target> targets;
        std::vector<Creature*> takenCreatures;
        for (uint32 const number : taken)
            for (Creature* const creature : byPull[number])
            {
                targets.push_back(MakeTarget(creature, tank, members, keyLevel, fit, otherPerTank, seedPerHealth));
                targets.back().Pack = number + 1;
                takenCreatures.push_back(creature);
            }
        // The bound is for the creatures that stand together: one that dies while the tank is still on its way to the first pack is none of them.
        if (!beside.empty() && !first && !BotDungeonPrepRules::OverlapSizeHolds(takenCreatures.empty() ? beside.size() : LivingAtArrival(controller, tank, run, beside, takenCreatures.front()), takenCreatures.size()))
        {
            refusal = "overlap_size";
            return false;
        }
        if (!first && !BotDungeonPrepRules::GatherSizeHolds(besideHealth, takenCreatures.size(), gatherMax))
        {
            bounded = true;
            refusal = "gather_max";
            return false;
        }
        // The tank walks from pack to pack in route order and draws each from its ability's range: the pack fights from that second.
        Model drawn = fit;
        if (!beside.empty())
            drawn.MaxChance = OVERLAP_MAX_DEATH_CHANCE;
        // Beside a fight the clock runs already while the tank walks to the first one.
        double walked = 0.0;
        Creature const* from = nullptr;
        std::size_t index = 0;
        for (uint32 const number : taken)
        {
            std::vector<Creature*> const& pack = byPull[number];
            if (from || !beside.empty())
                walked += WalkSec(from ? from->GetExactDist2d(pack.front()) : tank->GetExactDist2d(pack.front()), tagYd, GATHER_YD_PER_SEC);
            from = pack.front();
            for (std::size_t i = 0; i < pack.size(); ++i)
                targets[index++].ArriveSec = walked;
        }
        drawn.DrawSec = DrawSecOf(taken.size(), walked, STACK_SEC, fit.DrawSec);
        // The place of the fight is the one the plan of this gather takes.
        Position place = stand.Pos;
        if (standPos && taken.size() < order.size())
        {
            std::vector<ObjectGuid> own;
            for (Creature const* const creature : takenCreatures)
                own.push_back(creature->GetGUID());
            bool found = false;
            uint32 tested = 0;
            Creature* blocker = nullptr;
            float blockerMargin = 0.0f;
            place = BotPullApproachOrders::TrimmedStand(tank, run, stand.Pos, takenCreatures, &own, found, tested, blocker, blockerMargin);
        }
        Position const* const fightAt = standPos ? &place : nullptr;
        std::vector<PatrolJoin> joined;
        std::vector<Target> const packs = targets;
        FightProj const proj = beside.empty() ? ProjectWithPatrols(drawn, tank, run, members, targets, takenCreatures, fightAt, keyLevel, otherPerTank,
            seedPerHealth, d1, lust, joined) : ProjectBeside(drawn, tank, run, members, beside, targets, takenCreatures, fightAt, keyLevel, otherPerTank,
            seedPerHealth, d1, lust, joined);
        std::size_t const likely = LikelyJoiners(joined);
        refusedProj = proj;
        float const awayYd = takenCreatures.empty() ? 0.0f : tank->GetExactDist2d(takenCreatures.front());
        bool const nearlyDead = beside.empty() || BotDungeonPrepRules::NearlyDead(proj.FoughtSec, proj.ArriveSec, awayYd);
        if (!first && !beside.empty() && !BotDungeonPrepRules::FoughtHolds(proj.FoughtSec, beside.size(), proj.ArriveSec, awayYd))
        {
            bounded = true;
            refusal = "fought";
            return false;
        }
        if (!joined.empty() && !first
            && !BotDungeonPrepRules::GatherSizeHolds(besideHealth, takenCreatures.size() + likely, gatherMax))
        {
            bounded = true;
            refusal = "gather_max";
            return false;
        }
        bool const pass = proj.Killed && proj.Min < 0.0;
        double const limit = drawn.MaxChance * drawn.Scale;
        // A gather past the limit because of a pack that passes it alone, which the party fights either way, or one that saves more than its danger costs. A fight that is lost with the likely
        // joiners has no part of the tank's to judge (`Deaths` 0), so it is no such gather. Beside a fight that runs, that fight is one of the parts.
        bool together = false, worth = false;
        // The last few creatures, and nearly dead ones beside which the gather passes, are no fight to end: they come along.
        bool const mayWait = !first && !beside.empty() && spare.Known && BotDungeonPrepRules::MayEndFirst(beside.size(), nearlyDead, pass);
        bool const mayPass = !pass && !first && !subset && (beside.empty() ? nearlyDead : BotDungeonPrepRules::WeighsPastLimit(beside.size(), nearlyDead));
        if ((mayWait || mayPass) && proj.Killed && proj.Deaths > 0.0 && !proj.PartySpikes)
        {
            double apart = 0.0, tankApart = 0.0, worst = 0.0, apartSec = walked, after = 0.0;
            // The gather's packs one after the other, or all of it at once when none of it is taken without the rest.
            std::size_t const fights = take == GatherTake::Steps ? taken.size() : 1;
            for (std::size_t i = 0; i < fights; ++i)
            {
                std::vector<Target> pack;
                std::copy_if(packs.begin(), packs.end(), std::back_inserter(pack),
                    [&](Target const& target) { return fights == 1 || target.Pack == *std::next(taken.begin(), std::ptrdiff_t(i)) + 1; });
                Alone const alone = FoughtAlone(fit, tank, members, std::move(pack), d1, lust, false);
                apart += alone.Deaths;
                after += BotGatherSpare::Expected(alone.Deaths, false);
                tankApart += alone.TankDeaths;
                worst = std::max(worst, alone.Deaths);
                apartSec += alone.Sec;
            }
            if (!beside.empty())
            {
                Alone const fought = FoughtAlone(fit, tank, members, { targets.begin() + std::ptrdiff_t(packs.size()), targets.end() }, d1, lust, true);
                apart += fought.Deaths;
                tankApart += fought.TankDeaths;
                worst = std::max(worst, fought.Deaths);
                apartSec += fought.Sec;
                after += BotGatherSpare::Expected(fought.Deaths, true);
            }
            if (mayWait && BotGatherSpare::Waits(BotGatherSpare::Expected(DeathsOf(proj.Chance), true), after,
                apartSec - proj.KillSec + BotGatherSpare::BETWEEN_SEC * double(fights), spare.Sec, spare.RouteLeft))
            {
                refusal = "spare";
                return false;
            }
            // Fought after the fight that runs, each pack waits for the party to gather and recover first.
            double const between = beside.empty() ? 0.0 : BotGatherSpare::BETWEEN_SEC * double(fights);
            worth = mayPass && WorthTogether(DeathsOf(proj.Chance), proj.TankDeaths, apart, tankApart, proj.KillSec, apartSec + between, drawn.Scale);
            together = worth || (mayPass && GathersPastLimit(DeathsOf(proj.Chance), proj.TankDeaths, apart, worst, limit, drawn.Scale));
        }
        char a[16], b[16];
        candidates << targets.size() + likely << (joined.empty() ? "" : "p") << ':' << Fmt(proj.KillSec, a, sizeof(a)) << '/' << Fmt(proj.Min, b, sizeof(b))
            << (proj.Min >= 0.0 && !proj.Members.empty() ? std::string(1, proj.Members[proj.Weakest].Role) : std::string())
            << '/' << uint32(std::lround(proj.Chance * 100.0)) << '%' << (proj.PartySpikes ? "spikes" : "") << (pass ? "+" : together ? "=" : "-") << ' ';
        if (first || pass || together)
        {
            chosenSet = taken;
            chosenProj = proj;
            chosenPass = pass;
            chosenDraw = drawn.DrawSec;
            chosenJoined = JoinersText(joined);
            chosenExpected.clear();
            for (PatrolJoin const& join : joined)
                chosenExpected.push_back({ join.Patrol->GetGUID(), join.Chance, join.ReturnMs / 1000.0f, join.Together });
            creaturesAt = uint32(takenCreatures.size() + likely);
            reason = worth ? "worth" : together ? "together" : first && !pass ? "forced" : taken.size() == order.size() ? "full" : subset ? "subset" : "capacity";
        }
        if (!pass && !first && !together)
        {
            char const role = proj.Members.empty() ? '-' : std::max_element(proj.Members.begin(), proj.Members.end(), [](MemberProj const& x, MemberProj const& y) { return x.Chance < y.Chance; })->Role;
            refusal = proj.Killed ? Trinity::StringFormat("chance_{}%_over_{}%_{}", std::lround(proj.Chance * 100.0), std::lround(limit * 100.0),
                role == 't' ? "tank" : role == 'h' ? "healer" : "damage") : std::string("not_killed");
            return false;
        }
        return pass || together;
    };
    // A given gather is taken whole, or in the parts the key's spare seconds pay for (`BotGatherSpare`). Asked for beside a fight that runs it comes
    // whole or not at all: what is left of the last gather splits none, it dies first. The pull that begins there was asked for whole.
    double shareSec = 0.0;
    BotGatherSpare::Plan parts;
    char const* spareWhy = beside.empty() ? "" : "beside";
    if (take == GatherTake::Whole)
    {
        std::vector<std::vector<Target>> packTargets;
        std::size_t head = 0;       // the packs up to the last one that is always taken come first
        for (std::size_t i = 0; i < order.size(); ++i)
        {
            packTargets.emplace_back();
            for (Creature* const creature : byPull[order[i]])
            {
                packTargets.back().push_back(MakeTarget(creature, tank, members, keyLevel, fit, otherPerTank, seedPerHealth));
                packTargets.back().back().Pack = order[i] + 1;
            }
            if (base.count(order[i]))
                head = i;
        }
        // The packs before the creature whose death ends the zone's hazard, when the gather holds it.
        ObjectGuid const ender = BotShelterOrders::EnderOf(map);
        std::size_t beforeEnder = 0;
        for (std::size_t i = 0; i < order.size() && !ender.IsEmpty(); ++i)
            if (std::ranges::any_of(byPull[order[i]], [&](Creature const* creature) { return creature->GetGUID() == ender; }))
                beforeEnder = i;
        auto const part = [&](std::size_t from, std::size_t to) -> BotGatherSpare::Part
        {
            std::vector<Target> targets;
            double walked = 0.0;
            for (std::size_t i = from; i < to; ++i)
            {
                if (i > from)
                    walked += WalkSec(byPull[order[i - 1]].front()->GetExactDist2d(byPull[order[i]].front()), tagYd, GATHER_YD_PER_SEC);
                for (Target target : packTargets[i])
                {
                    target.ArriveSec = walked;
                    targets.push_back(std::move(target));
                }
            }
            Model drawn = fit;
            if (from)
                drawn.Away = 0;     // they are back before the first part ends
            drawn.DrawSec = DrawSecOf(to - from, walked, STACK_SEC, fit.DrawSec);
            // The haste and the major cooldowns go to the first part.
            FightProj const proj = ProjectFight(drawn, tank, members, std::move(targets), d1, lust && !from, false, 0.0, from ? BotGatherProjection::SIM_HORIZON_SEC : 0.0);
            double const walkSec = from ? WalkSec(byPull[order[from - 1]].front()->GetExactDist2d(byPull[order[from]].front()), tagYd, GATHER_YD_PER_SEC) : 0.0;
            return { BotGatherSpare::Expected(DeathsOf(proj.Killed ? std::min(proj.Chance, 0.99) : 0.99), false), walkSec + (proj.Killed ? proj.KillSec : BotGatherProjection::SIM_HORIZON_SEC)
                    + (to <= beforeEnder ? BotGatherSpare::HAZARD_DRAW_SEC : 0.0),
                BotGatherSpare::Expected(std::min(proj.TankDeaths, DeathsOf(0.99)), false) };
        };
        bool parted = false;
        std::map<std::size_t, bool> leaves;     // a cut -> whether no pack behind it comes to the fight before it anyway
        auto const cuts = [&](std::size_t before)
        {
            bool const apart = before > head && closure(before).size() == before;
            parted = parted || apart;
            if (!apart)
                return false;
            auto const [leave, asked] = leaves.try_emplace(before, true);
            if (asked)
                leave->second = !LeftJoins(tank, run, byPull, order, before, standPos);
            return leave->second;
        };
        parts = BotGatherSpare::Best(order.size(), spare.Sec, spare.RouteLeft, part, [&](std::size_t before) { return spare.Known && beside.empty() && cuts(before); });
        shareSec = BotGatherSpare::WorthSec(spare.Sec, parts.WholeDeaths - parts.Deaths, spare.RouteLeft, parts.WholeTankDeaths - parts.TankDeaths);
        spareWhy = !beside.empty() ? "beside" : !spare.Known ? "no_pace" : parts.Cuts() ? "cut" : !parted ? "linked" : "whole";
        ask(closure(parts.Ends.front()), true, false);
        reason = parts.Cuts() ? "spare" : "given";
        if (parts.Cuts())
            refusal = "spare";
    }
    else if (take == GatherTake::WholeOrNone)
    {
        lastSet = closure(order.size());
        ask(lastSet, false, false);
    }
    for (std::size_t p = 0; take == GatherTake::Steps && p <= order.size(); ++p)
    {
        std::set<uint32> const taken = closure(p);
        if (taken == lastSet)
            continue;
        lastSet = taken;
        bool const first = takesFirst && chosenSet.empty();
        if (!ask(taken, first, false) && !first)
            break;
    }
    // A larger set may fit without one pack of the refused candidate: that pack is left for its own pull. The bound of the run holds for any set.
    if (take == GatherTake::Steps && !refusal.empty() && !bounded && (chosenPass || chosenSet.empty()))
    {
        std::string const refusedFor = refusal;
        auto const keysOf = [&](BotGatherSet::Packs const& packs)
        {
            std::set<uint32> keys;
            for (std::size_t const i : packs)
                keys.insert(order[i]);
            return keys;
        };
        auto const packsOf = [&](std::set<uint32> const& keys)
        {
            BotGatherSet::Packs packs;
            for (std::size_t i = 0; i < order.size(); ++i)
                if (keys.count(order[i]))
                    packs.insert(i);
            return packs;
        };
        BotGatherSet::Question question;
        for (uint32 const key : order)
        {
            double worth = 0.0;
            for (Creature const* const creature : byPull[key])
                worth += double(creature->GetHealth());
            question.Worth.push_back(worth);
            // There and on again, at the damage the party deals to the whole gather meanwhile.
            Creature const* const at = byPull[key].front();
            double const yd = standPos ? at->GetExactDist2d(standPos) : at->GetExactDist2d(byPull[order.back()].front());
            question.WalkBack.push_back(2.0 * yd / GATHER_YD_PER_SEC * d1 * AoeFactor(double(std::max<uint32>(1, creaturesAt)), fit.AoeExp));
        }
        question.Close = [&](BotGatherSet::Packs const& packs) { return packsOf(closed(keysOf(packs))); };
        question.Walkable = [&](BotGatherSet::Packs const& packs)
        {
            std::vector<BotDungeonRoute::Threat> threats;
            for (std::size_t i = 0; i < order.size(); ++i)
                if (!packs.count(i))
                    for (Creature const* const creature : byPull[order[i]])
                        threats.push_back({ creature->GetPositionX(), creature->GetPositionY(), AggroRadius(creature, tank) + BotWayRules::MARGIN_YD });
            WorldObject const* from = tank;
            for (std::size_t const i : packs)
            {
                Creature const* const to = byPull[order[i]].front();
                if (BotDungeonRoute::ApproachCost(from->GetPositionX(), from->GetPositionY(), to->GetPositionX(), to->GetPositionY(), threats))
                    return false;
                from = to;
            }
            return true;
        };
        question.Fits = [&](BotGatherSet::Packs const& packs) { return ask(keysOf(packs), false, true); };
        BotGatherSet::Best(question, packsOf(base), packsOf(chosenSet), packsOf(lastSet));
        refusal = refusedFor;
        bounded = false;
    }
    // The packs left: those of the candidate that failed with its reason, the ones behind it in the route's order as such.
    std::ostringstream refused;
    for (uint32 const key : order)
        if (!chosenSet.count(key))
        {
            refused << (refused.tellp() > 0 ? " " : "") << key / UNIT_SLOTS << '.' << key % UNIT_SLOTS << ':';
            for (std::size_t i = 0; i < byPull[key].size(); ++i)
                refused << (i ? "," : "") << byPull[key][i]->GetEntry();
            refused << ':' << (lastSet.count(key) && !refusal.empty() ? refusal : std::string("behind"));
        }
    if (asked)
    {
        FightProj const& proj = chosenSet.empty() ? refusedProj : chosenProj;
        for (uint32 const key : chosenSet)
            asked->Taken.insert(asked->Taken.end(), byPull[key].begin(), byPull[key].end());
        asked->Why = chosenSet.empty() ? refusal : std::string();
        asked->KillSec = proj.KillSec;
        asked->SurvSec = proj.Min;
        asked->Chance = proj.Chance;
        asked->FoughtSec = proj.FoughtSec;
        asked->ArriveSec = proj.ArriveSec;
        return false;
    }
    if (bounded && chosenPass)
        reason = refusal == "fought" ? "fought" : "gather_max";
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

    // Nothing of the chain goes with the fight: the head that fights already is the pull, and the open decision stays the fight's.
    if (chosenSet.empty())
    {
        RunRow("pull", "capacity", tank, run.Group, run.InstanceId).Str("result", "none_beside").Str("refused", refused.str()).UInt("chain", chain).UInt("key_level", keyLevel)
            .Str("candidates", candidates.str()).UInt("beside", beside.size()).UInt("ceiling", ceiling)
            .UInt("gather_max", gatherMax).Emit();
        spawns.clear();
        return true;
    }

    Decision& d = party.Open;
    if (d.Open && d.FirstFightMs && !beside.empty())
        RunRow("pull", "capacity", tank, run.Group, run.InstanceId).Str("result", "outcome").UInt("chain", d.Chain).UInt("seq", d.Seq)
            .Str("outcome", "overlapped").UInt("chosen", d.Chosen).UInt("ceiling", d.Ceiling).UInt("alive", beside.size())
            .Real("fight_s", getMSTimeDiff(d.FirstFightMs, now) / 1000.0).Real("proj_kill_s", d.ProjKillSec).Real("tank_min_pct", d.TankMinPct).Emit();
    d = Decision();
    d.Open = true;
    d.Chain = chain;
    d.Seq = ++party.Decisions;
    d.MadeMs = now ? now : 1;
    d.Chosen = creaturesAt;
    d.Ceiling = ceiling;
    d.Packs = uint32(chosenSet.size());
    d.ProjKillSec = chosenProj.KillSec;
    d.ProjDrawSec = chosenDraw;
    d.ProjSurvSec = chosenProj.Min;
    d.ProjChance = chosenProj.Chance;
    d.ProjInflow = chosenProj.Inflow;
    d.ProjDamage = chosenProj.DamageStart;
    d.Proj = chosenProj.Members;
    d.Forced = !chosenPass;
    d.Joins = std::move(chosenExpected);
    for (uint32 const number : chosenSet)
        for (Creature* const creature : byPull[number])
        {
            d.Creatures.insert(creature->GetGUID());
            d.ProjMean += d.ProjKillSec > 0.0 ? double(creature->GetHealth()) / d.ProjKillSec : 0.0;
        }
    for (Creature const* const creature : beside)
        d.Beside.insert(creature->GetGUID());
    std::ostringstream pulls;
    for (uint32 const key : chosenSet)
        pulls << (pulls.tellp() > 0 ? "," : "") << key / UNIT_SLOTS << '.' << key % UNIT_SLOTS;
    std::ostringstream projected;
    for (MemberProj const& p : chosenProj.Members)
    {
        char a[16];
        projected << p.Name << ':' << p.Role << ':' << uint32(p.Incoming / 1000.0) << "k:" << Fmt(p.Survival, a, sizeof(a))
            << ':' << uint32(std::lround(p.Chance * 100.0)) << "% ";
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

    BurstPlan const burst = PlanBurst(members, tank, chosenDraw);
    RunRow("pull", "capacity", tank, run.Group, run.InstanceId).Str("result", "decide").UInt("chain", chain).UInt("seq", d.Seq)
        .UInt("key_level", run.PullRoute.KeyLevel).Str("candidates", candidates.str()).UInt("chosen", creaturesAt)
        .UInt("beside", beside.size()).Real("fought_s", std::isfinite(chosenProj.FoughtSec) ? chosenProj.FoughtSec : -1.0).Real("arrive_s", chosenProj.ArriveSec).UInt("ceiling", ceiling).UInt("gather_max", gatherMax)
        .UInt("pulls_taken", uint32(chosen)).UInt("pulls_total", uint32(order.size())).Str("route_pulls", pulls.str()).Str("reason", reason).Str("spare_why", spareWhy)
        .Real("spare_s", spare.Sec).Real("spare_share_s", shareSec).Real("spare_pace", spare.Pace).Real("route_left_s", spare.LeftSec)
        .UInt("parts", parts.Ends.size()).Real("parts_extra_s", parts.Ends.empty() ? 0.0 : parts.ExtraSec()).Real("whole_kill_s", parts.WholeSec)
        .Real("whole_deaths", parts.WholeDeaths).Real("parts_deaths", parts.Deaths)
        .Bool("forced", !chosenPass).Real("proj_kill_s", d.ProjKillSec).UInt("proj_summoned", chosenProj.Summoned).Real("proj_absorbed", chosenProj.Absorbed).Real("proj_draw_s", chosenDraw).Real("proj_survival_s", chosenProj.Min)
        .Real("proj_death_chance", chosenProj.Chance).Real("max_death_chance", parts.Cuts() ? BotGatherProjection::DeathChance(parts.WorstDeaths / BotGatherSpare::FRESH_SEEN) : (beside.empty() ? MAX_DEATH_CHANCE : OVERLAP_MAX_DEATH_CHANCE) * fit.Scale)
        .Str("weakest", chosenProj.Min >= 0.0 && !chosenProj.Members.empty() ? chosenProj.Members[chosenProj.Weakest].Name : std::string())
        .Str("members", projected.str()).Real("proj_inflow", d.ProjInflow).Real("proj_damage", d.ProjDamage).Real("d1", d1)
        .Real("damage_mult", fit.DamageMult).UInt("away", fit.Away).Real("away_s", fit.AwaySec).Real("aoe_exp", fit.AoeExp).Real("tank_reach", fit.Tank.Reach).Real("other_reach", fit.OtherReach)
        .Real("party_heal", chosenProj.Heal).Real("heal_need", chosenProj.Need)
        .Real("tank_self", fit.TankSelf).Real("other_self", fit.OtherSelf).Real("tank_heal_taken", fit.Tank.HealTaken).Real("tank_heal_dealt", fit.Tank.HealDealt).Real("tank_heal_health", fit.Tank.HealHealth).Real("tank_raw", fit.Tank.Raw).Real("tank_spread", fit.Tank.Spread).Real("tank_reach_slope", fit.Tank.ReachSlope)
        .Real("other_spread", fit.OtherSpread).UInt("tank_spec", fit.TankSpec).UInt("healer_spec", fit.HealerSpec).Str("refused", refused.str()).Real("other_own", fit.OtherOwn).Real("oom_s", chosenProj.OomSec).Real("scale", fit.Scale).UInt("rows_known", known)
        .UInt("rows_unknown", unknown).Bool("lust", lust)
        .Real("burst_ready", burst.Ready).Real("burst_runs", beside.empty() ? 0.0 : burst.Runs(0.0)).Real("lust_left_s", beside.empty() ? 0.0 : LustLeftSec(members)).Real("group_ready", GroupCooldownsReady(members, chosenDraw)).Str("seed_damage", perMember)
        .Str("plan", plan.str()).Str("patrols", chosenJoined).Real("casts_begun", chosenProj.Casts.Begun)
        .Real("casts_finished", chosenProj.Casts.Finished).Real("casts_healed", chosenProj.Casts.Healed).Emit();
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

        // The curve: the measured damage of the stands at each count over the seed.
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
        double tankLost = 0.0, tankProj = 0.0, otherLost = 0.0, otherProj = 0.0, otherRaw = 0.0;
        // The rows hold no damage of the interruptible casts, so what those took is no part of the reach.
        for (auto const& [guid, m] : s.Members)
        {
            if (guid == tank->GetGUID())
                tankLost += std::max(0.0, m.Lost - m.Casts);
            else
            {
                otherLost += std::max(0.0, m.Lost - m.Casts);
                otherRaw += m.Raw;
            }
        }
        for (auto const& [entry, e] : s.Entries)
        {
            double t = 0.0, o = 0.0;
            if (LookupIncoming(entry, keyLevel, t, o))
            {
                tankProj += t * e.TankSec;
                otherProj += o * e.EnragedSec;
            }
        }
        // The reach is that of the mean fight: what a heavy or a light one makes of it is taken out.
        double const tankReach = tankProj > 0.0 ? tankLost / (tankProj * fit.Tank.ReachAt(tankProj / seconds, LastingMaxHealth(tank))) : 0.0;
        if (tankProj > 0.0 && tankLost > 0.0)
            fit.Tank.Reach = Blend(fit.Tank.Reach, fit.TankReachWeight, std::clamp(tankReach, 0.02, 3.0), seconds, MAX_REACH_SEC);
        // A boss's blows on the members beside the tank are known and answered one by one: what of them reaches a member says nothing of a pack's.
        if (!s.Boss && otherProj > 0.0 && otherLost > 0.0)
            fit.OtherReach = Blend(fit.OtherReach, fit.OtherReachWeight, std::clamp(otherLost / otherProj, 0.02, 3.0), seconds, MAX_REACH_SEC);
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
        // The healing: the share of its loss a member heals back itself (the tank, the others), and the capacity of the rest.
        double tankSelf = 0.0, otherSelf = 0.0;
        bool died = s.TankDied;
        for (auto const& [guid, m] : s.Members)
        {
            (guid == tank->GetGUID() ? tankSelf : otherSelf) += m.SelfHeal;
            died = died || m.Died;
        }
        if (tankLost > 0.0)
            fit.TankSelf = Blend(fit.TankSelf, fit.TankSelfWeight, std::clamp(tankSelf / tankLost, 0.0, MAX_SELF_COVER), seconds);
        if (otherLost > 0.0)
            fit.OtherSelf = Blend(fit.OtherSelf, fit.OtherSelfWeight, std::clamp(otherSelf / otherLost, 0.0, MAX_SELF_COVER), seconds);
        // The members' own healing over what the damage they dealt lets expect of it.
        double tankOwn = 0.0, otherOwn = 0.0;
        for (auto const& [guid, m] : s.Members)
            (guid == tank->GetGUID() ? tankOwn : otherOwn) += m.OwnHeal;
        double const d1 = SeedDamage(Members(tank), nullptr) * fit.DamageMult;
        // The tank's: what of it neither the party's damage nor its health accounts for follows the damage its rows give.
        double const tankTaken = std::max(0.0, tankOwn - fit.Tank.HealDealt * s.Removed - fit.Tank.HealHealth * LastingMaxHealth(tank) * seconds);
        if (tankProj > 0.0 && tankOwn > 0.0)
            fit.Tank.HealTaken = Blend(fit.Tank.HealTaken, fit.TankOwnWeight, std::min(tankTaken / tankProj, MAX_OWN), seconds, MAX_REACH_SEC);
        if (double const expected = OwnHealing(damage, d1); expected > 0.0 && otherOwn > 0.0)
            fit.OtherOwn = Blend(fit.OtherOwn, fit.OtherOwnWeight, std::clamp(otherOwn / seconds / expected, MIN_OWN, MAX_OWN), seconds);
        // The capacity: a fight that asked for less than the healer can give shows no limit (`HealingSeen`).
        double const heal = s.Healing.Teaches(fit.PartyHeal);
        if (heal > 0.0)
            fit.PartyHeal = Blend(fit.PartyHeal, fit.PartyHealWeight, heal, double(HealingSeen::HEAL_WINDOW));

        // The rows of who fought: this tank's specialization and this healer's, at this key level.
        if (sBotConfig->Dungeon.GatherLearn)
        {
            Player* const healer = HealerOf(Members(tank), tank);
            if (tankProj > 0.0 && tankLost > 0.0)
                if (std::optional<TankRow> const row = MoveRow(tankRows, fit.TankSpec, keyLevel, [&](TankRow& stored)
                {
                    double weight = stored.Weight;
                    stored.Kit.Reach = Blend(stored.Kit.Reach, weight, std::clamp(tankReach, 0.02, 3.0), seconds, MAX_KIT_WEIGHT_SEC);
                    if (tankOwn > 0.0)
                        stored.Kit.HealTaken = Blend(stored.Kit.HealTaken, stored.Weight, std::min(tankTaken / tankProj, MAX_OWN), seconds, MAX_KIT_WEIGHT_SEC);
                    stored.Weight = weight;
                }))
                    CharacterDatabase.Execute(Trinity::StringFormat(
                        "INSERT INTO bot_gather_tank (spec, key_level, source, raw_share, reach, heal_taken, heal_dealt, heal_health, spread, reach_slope, weight_s) VALUES ({}, {}, 'learned', {:.4f}, {:.4f}, {:.4f}, {:.4f}, {:.4f}, {:.4f}, {:.4f}, {:.1f}) AS n "
                        "ON DUPLICATE KEY UPDATE source = n.source, reach = n.reach, heal_taken = n.heal_taken, weight_s = n.weight_s",
                        fit.TankSpec, keyLevel, row->Kit.Raw, row->Kit.Reach, row->Kit.HealTaken, row->Kit.HealDealt, row->Kit.HealHealth, row->Kit.Spread, row->Kit.ReachSlope, row->Weight).c_str());
            if (healer && SpecOf(healer) == fit.HealerSpec && !s.Boss && otherProj > 0.0 && otherLost > 0.0)
                if (std::optional<HealerRow> const row = MoveRow(healerRows, fit.HealerSpec, keyLevel, [&](HealerRow& stored)
                {
                    double weight = stored.Weight;
                    stored.Reach = Blend(stored.Reach, weight, std::clamp(otherLost / otherProj, 0.02, 3.0), seconds, MAX_KIT_WEIGHT_SEC);
                    if (double const seen = s.Healing.Teaches(stored.HealHealth * double(healer->GetMaxHealth())); seen > 0.0)
                    {
                        double healed = stored.Weight;
                        stored.HealHealth = Blend(stored.HealHealth, healed, seen / double(healer->GetMaxHealth()), double(HealingSeen::HEAL_WINDOW), MAX_KIT_WEIGHT_SEC);
                    }
                    stored.Weight = weight;
                }))
                    CharacterDatabase.Execute(Trinity::StringFormat(
                        "INSERT INTO bot_gather_healer (spec, key_level, source, heal_health, others_reach, others_spread, weight_s) VALUES ({}, {}, 'learned', {:.4f}, {:.4f}, {:.4f}, {:.1f}) AS n "
                        "ON DUPLICATE KEY UPDATE source = n.source, heal_health = n.heal_health, others_reach = n.others_reach, weight_s = n.weight_s",
                        fit.HealerSpec, keyLevel, row->HealHealth, row->Reach, row->Spread, row->Weight).c_str());
        }

        // The entry rows every party reads, written back as learned (`Bot.Dungeon.GatherLearn`).
        for (auto const& [entry, e] : s.Entries)
        {
            if (e.CreatureSec < MIN_ENTRY_CREATURE_SEC)
                continue;
            // Of the damage on the tank the row holds what every tank's armor and avoidance leaves alike.
            double const tankRate = e.Tank / e.EnragedSec / std::max(fit.Tank.Raw, 0.05), otherRate = e.Other / e.EnragedSec;
            // A key's first learned row starts from its seed row, else from the nearest key's (scaled) as its prior.
            IncomingRow prior;
            bool const hasPrior = FindIncoming(entry, keyLevel, prior);
            IncomingRow row;
            {
                std::lock_guard<std::mutex> lock(incomingLock);
                auto const it = incomingRows.find({ entry, keyLevel });
                IncomingRow stored = it != incomingRows.end() ? it->second : IncomingRow();
                if (stored.Weight <= 0.0 && hasPrior)
                {
                    stored = prior;
                    stored.SpikeFights = std::min(prior.SpikeFights, SPIKE_FIGHTS_PRIOR);
                    stored.Weight = SEED_WEIGHT_SEC;
                }
                double const w = stored.Weight;
                stored.Tank = w > 0.0 ? LearnRate(stored.Tank, w, tankRate, e.CreatureSec) : tankRate;
                stored.Other = w > 0.0 ? LearnRate(stored.Other, w, otherRate, e.CreatureSec) : otherRate;
                double const step = 1.0 / (std::min(stored.SpikeFights, SPIKE_FIGHTS_MAX) + 1.0);
                stored.Spike += (e.Spike - stored.Spike) * step;
                stored.SpikeFights = std::min(stored.SpikeFights + 1.0, SPIKE_FIGHTS_MAX);
                stored.Weight = std::min(MAX_ENTRY_WEIGHT_SEC, w + e.CreatureSec);
                stored.Learned = true;
                row = stored;
                if (sBotConfig->Dungeon.GatherLearn)
                    incomingRows[{ entry, keyLevel }] = stored;
            }
            if (sBotConfig->Dungeon.GatherLearn)
                CharacterDatabase.Execute(Trinity::StringFormat(
                    "INSERT INTO bot_gather_incoming (entry, key_level, source, tank_dps, other_dps, other_scatter, other_spike, spike_fights, weight_s) VALUES ({}, {}, 'learned', {:.0f}, {:.0f}, {:.2f}, {:.0f}, {:.0f}, {:.1f}) AS n "
                    "ON DUPLICATE KEY UPDATE source = n.source, tank_dps = n.tank_dps, other_dps = n.other_dps, other_spike = n.other_spike, spike_fights = n.spike_fights, weight_s = n.weight_s",
                    entry, keyLevel, row.Tank, row.Other, row.Scatter, row.Spike, row.SpikeFights, row.Weight).c_str());
            RunRow("pull", "capacity", tank, run.Group, run.InstanceId).Str("result", "incoming").UInt("entry", entry).UInt("key_level", keyLevel)
                .Real("creature_s", e.CreatureSec).Real("enraged_s", e.EnragedSec).Real("tank_dps", tankRate).Real("other_dps", otherRate)
                .Real("row_tank_dps", row.Tank).Real("row_other_dps", row.Other).Real("other_spike", e.Spike).Real("row_other_spike", row.Spike).Real("row_spike_fights", row.SpikeFights)
                .Real("row_weight_s", row.Weight).Emit();
        }

        ++fit.Segments;
        std::ostringstream curve;
        for (uint32 k = 1; k <= CURVE_MAX; ++k)
            if (fit.CurveSec[k] > 0.0)
                curve << k << ':' << Trinity::StringFormat("{:.2f}", fit.CurveDamage[k] / fit.CurveSec[k]) << '/' << uint32(fit.CurveSec[k]) << ' ';
        RunRow("pull", "capacity", tank, run.Group, run.InstanceId).Str("result", "learn").UInt("segment", fit.Segments)
            .Real("seconds", seconds).Real("creatures_mean", n).Real("damage", damage).Real("party_heal_seen", s.HealSum / seconds)
            .Real("party_heal_peak", s.Healing.Peak()).Real("party_heal_limit", s.Healing.Limit()).Real("tank_heal_taken", fit.Tank.HealTaken).Real("other_own", fit.OtherOwn)
            .Bool("member_died", died).Real("tank_self", fit.TankSelf).Real("other_self", fit.OtherSelf)
            .Real("tank_lost", tankLost / seconds).Real("tank_proj_raw", tankProj / seconds).Real("other_lost", otherLost / seconds)
            .Real("other_proj_raw", otherProj / seconds).Real("party_mean_pct", partyPct).Real("member_min_pct", s.MemberMinPct)
            .Real("tank_min_pct", s.TankMinPct).Bool("tank_died", s.TankDied).Str("curve", curve.str())
            .Real("damage_mult", fit.DamageMult).Real("aoe_exp", fit.AoeExp).Real("draw_s", fit.DrawSec).Real("tank_reach", fit.Tank.Reach)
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
            .Real("proj_death_chance", d.ProjChance).Str("members", seen.str())
            .Real("inflow", d.Samples ? d.InflowSum / d.Samples : 0.0).Real("proj_inflow", d.ProjInflow)
            .Real("damage", seconds > 0.0 ? d.Removed / seconds : 0.0).Real("proj_damage", d.ProjDamage).Real("proj_damage_mean", d.ProjMean)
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
    std::map<ObjectGuid, double> drainedSelf, drainedOwn;
    {
        std::lock_guard<std::mutex> lock(tallyLock);
        for (Player* const member : members)
            if (auto const it = tallies.find(member->GetGUID()); it != tallies.end())
            {
                drained[member->GetGUID()] = std::move(it->second.second);
                tallies.erase(it);
            }
        Drain(selfHeals, members, drainedSelf, now);
        Drain(ownHeals, members, drainedOwn, now);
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

    // Health and shields lost since the last sample: a creature gone or dead counts its last health.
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
        uint64 const left = creature->GetHealth() + uint64(AbsorbOf(creature));
        if (left < it->second)
        {
            removed += double(it->second - left);
            if (d.Creatures.count(it->first))
                removedDecision += double(it->second - left);
        }
        it->second = left;
        ++it;
    }
    double maxSum = 0.0;
    uint32 decisionFighting = 0, near = 0;
    std::map<uint32, std::set<ObjectGuid>> entryCreatures;
    for (Creature* const creature : fighting)
    {
        s.LastHealth.emplace(creature->GetGUID(), creature->GetHealth() + uint64(AbsorbOf(creature)));
        LearnShields(creature);
        maxSum += double(creature->GetMaxHealth());
        s.Boss = s.Boss || IsEncounterBoss(creature);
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
            s.Members[victim].Casts += tally.Casts;
            for (auto const& [source, damage] : tally.Sources)
                if (Creature const* const creature = map->GetCreature(source); creature && creature->IsAlive())
                    entryCreatures[entry].insert(source);
        }
    // The most a member other than the tank lost to one creature within SPIKE_SEC samples.
    ++s.Tick;
    for (auto const& [victim, entries] : drained)
        if (victim != tank->GetGUID())
            for (auto const& [entry, tally] : entries)
            {
                EntryAcc& e = s.Entries[entry];
                for (auto const& [source, amount] : tally.Sources)
                {
                    auto& window = s.Spikes[{ victim, source }];
                    window.push_back({ s.Tick, amount });
                    while (s.Tick - window.front().first >= SPIKE_SEC)
                        window.pop_front();
                    double sum = 0.0;
                    for (auto const& [tick, damage] : window)
                        sum += damage;
                    e.Spike = std::max(e.Spike, sum);
                }
            }
    if (!fighting.empty())
        for (auto const& [entry, guids] : entryCreatures)
        {
            double const creatureSec = double(guids.size()) * TRACK_MS / 1000.0;
            s.Entries[entry].CreatureSec += creatureSec;
            // As in the projection: what the tank draws reaches it at its kit's `DrawShare` until the stand, the fight beside it in full.
            bool const draws = d.Open && d.FirstFightMs && !d.StackedMs;
            for (ObjectGuid const& guid : guids)
            {
                double const sec = Enraged(tank->GetMap()->GetCreature(guid)) * TRACK_MS / 1000.0;
                s.Entries[entry].EnragedSec += sec;
                s.Entries[entry].TankSec += draws && !d.Beside.count(guid) ? sec * party.Fit.Tank.DrawShare : sec;
            }
        }

    // Each member's health lost and healing received (`BotHealPredict` windows), its lowest health and its death.
    double partyPct = 0.0;
    double external = 0.0, need = 0.0;
    bool dead = false;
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
            auto const self = drainedSelf.find(member->GetGUID());
            double const own = self != drainedSelf.end() ? self->second * 1000.0 / TRACK_MS : 0.0;
            m.SelfHeal += own;
            if (auto const raw = drainedOwn.find(member->GetGUID()); raw != drainedOwn.end())
                m.OwnHeal += raw->second * 1000.0 / TRACK_MS;
            external += heal - own;
            need += lost - own;
            m.MinPct = std::min(m.MinPct, pct);
            partyPct += pct;
            ++counted;
            s.MemberMinPct = std::min(s.MemberMinPct, pct);
        }
        if (member == tank)
            inflowTank = lost;
        if (!member->IsAlive())
            m.Died = dead = true;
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
        s.HealSum += external;
        // A dead member needs no healing, and a dead healer gives none: neither second shows what the party can do.
        if (!dead)
            s.Healing.Add(external, need, counted ? partyPct / counted : 100.0);
        s.CountSum += double(fighting.size());
        s.HealthSum += maxSum;
        s.PartyPctSum += counted ? partyPct / counted : 0.0;
        s.TankPctSum += tankPct;
        s.TankMinPct = std::min(s.TankMinPct, tankPct);
        // A second of the stand counts toward the curve at its creature count.
        s.Stands = !tankDead && ShowsStand(s.Stands, double(near) >= STACK_SHARE * double(fighting.size()), fighting.size(), s.Fighting);
        s.Fighting = fighting.size();
        if (s.Stands)
        {
            uint32 const k = std::min<uint32>(uint32(fighting.size()), CURVE_MAX);
            double const seed = SeedDamage(members, nullptr) * RunningOverCurve(members, tank);
            if (seed > 0.0)
            {
                s.StackRemoved[k] += removed;
                s.StackSeed[k] += seed;
                s.StackSec[k] += TRACK_MS / 1000.0;
            }
        }
    }
    else
    {
        ++s.Empty;
        s.Stands = false;
        s.Fighting = 0;
    }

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
                if (d.Packs > 1)
                    party.Fit.DrawSec = Blend(party.Fit.DrawSec, party.Fit.DrawWeight, getMSTimeDiff(d.FirstFightMs, now) / 1000.0, 1.0 * SEED_WEIGHT_SEC / 2.0);
            }
            if (!alive)
            {
                double const seconds = getMSTimeDiff(d.FirstFightMs, now) / 1000.0;
                double const standSec = run.Chain.StandAtMs && run.Chain.GuideChain == d.Chain ? getMSTimeDiff(run.Chain.StandAtMs, now) / 1000.0 : -1.0;
                bool clean = true;
                std::ostringstream seen;
                for (MemberProj const& p : d.Proj)
                {
                    auto const it = d.Seen.find(p.Guid);
                    float const minPct = it != d.Seen.end() ? it->second.MinPct : 100.0f;
                    double const death = it != d.Seen.end() ? it->second.DeathSec : -1.0;
                    if (death >= 0.0)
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
                    .Real("proj_survival_s", d.ProjSurvSec).Real("proj_death_chance", d.ProjChance).Str("members", seen.str()).Real("inflow", d.InflowSum / d.Samples).Real("proj_inflow", d.ProjInflow)
                    .Real("damage", seconds > 0.0 ? d.Removed / seconds : 0.0).Real("proj_damage", d.ProjDamage).Real("proj_damage_mean", d.ProjMean)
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
        SeedModel(party.Fit, tank, run->PullRoute.KeyLevel ? run->PullRoute.KeyLevel : 2);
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

double BotGatherCapacity::BegunAt(BotInstanceController& controller, ObjectGuid group, uint32 chain)
{
    auto const it = controller.GatherCapacity().Parties.find(group);
    return chain && it != controller.GatherCapacity().Parties.end() && it->second.Open.Open && it->second.Open.Chain == chain ? it->second.Open.ProjChance : 0.0;
}

double BotGatherCapacity::KillLeftSec(BotInstanceController& controller, ObjectGuid group, uint32 now)
{
    auto const it = controller.GatherCapacity().Parties.find(group);
    if (it == controller.GatherCapacity().Parties.end() || !it->second.Open.Open || it->second.Open.ProjKillSec <= 0.0)
        return -1.0;
    Decision const& d = it->second.Open;
    uint32 const from = d.FirstFightMs ? d.FirstFightMs : d.MadeMs;
    double const elapsed = from ? getMSTimeDiff(from, now) / 1000.0 : 0.0;
    return std::max(1.0, d.ProjKillSec - elapsed);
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

double BotGatherCapacity::PartyDamage(BotInstanceController& controller, ObjectGuid group, std::vector<Player*> const& members)
{
    auto const it = controller.GatherCapacity().Parties.find(group);
    return SeedDamage(members, nullptr) * (it == controller.GatherCapacity().Parties.end() ? 1.0 : it->second.Fit.DamageMult);
}

double BotGatherCapacity::OthersOwnHealing(BotInstanceController& controller, ObjectGuid group, std::vector<Player*> const& members)
{
    auto const it = controller.GatherCapacity().Parties.find(group);
    if (it == controller.GatherCapacity().Parties.end())
        return 0.0;
    double const d1 = SeedDamage(members, nullptr) * it->second.Fit.DamageMult;
    return OwnHealing(d1, d1) * it->second.Fit.OtherOwn;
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
                    run.PullRoute.LastPull = std::max(run.PullRoute.LastPull, pull->Place());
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
    Model single = fit;
    single.DrawSec = DrawSecOf(1, 0.0, STACK_SEC, fit.DrawSec);
    double const d1 = SeedDamage(members, nullptr) * fit.DamageMult;
    if (d1 <= 0.0)
        return;
    float const linkYd = std::max(LINK_MIN_YD, sWorld->getFloatConfig(CONFIG_CREATURE_FAMILY_ASSISTANCE_RADIUS));
    auto const leader = [](Creature const* creature) -> uint64
    {
        FormationInfo const* const formation = sFormationMgr->GetFormationInfo(creature->GetSpawnId());
        return formation ? formation->LeaderSpawnId : 0;
    };
    std::ostringstream detail;
    // Each route pull after the last one picked, up to the next boss (the pulls of the first one's boss section): its living
    // creatures (not fighting) split into packs as the gate splits them; a pack whose projected
    // fight ends a member's pool fails alone.
    bool sectionSet = false;
    uint32 section = 0;
    for (BotDungeonRoute::Pull const& pull : route->Pulls)
    {
        if (pull.Place() <= run.PullRoute.LastPull)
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
            float x = 0.0f, y = 0.0f;
            for (Creature* const creature : pack)
            {
                targets.push_back(MakeTarget(creature, tank, members, keyLevel, fit, SEED_OTHER_PER_TANK, 0.0));
                targets.back().Pack = 1;
                x += creature->GetPositionX() / float(pack.size());
                y += creature->GetPositionY() / float(pack.size());
            }
            std::vector<PatrolJoin> joined;
            FightProj const proj = ProjectWithPatrols(single, tank, run, members, targets, pack, nullptr, keyLevel, SEED_OTHER_PER_TANK, 0.0, d1, false, joined, false, false);
            bool const pass = proj.Killed && proj.Min < 0.0;
            if (pass)
                continue;
            if (ahead.Pulls.empty())
            {
                ahead.X = x;
                ahead.Y = y;
                ahead.KillSec = proj.KillSec;
                ahead.SurvSec = proj.Min;
            }
            if (ahead.Pulls.empty() || ahead.Pulls.back() != pull.Number)
            {
                ahead.Pulls.push_back(pull.Number);
                char a[16], b[16];
                detail << pull.Number << ':' << pack.size() << ':' << Fmt(proj.KillSec, a, sizeof(a)) << '/' << Fmt(proj.Min, b, sizeof(b));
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
