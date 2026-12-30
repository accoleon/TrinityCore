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
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "BotEventLog.h"
#include "BotConfig.h"
#include "BotCombatMetrics.h"
#include "BotInstanceController.h"
#include "BotMgr.h"
#include "BotRotationMgr.h"
#include "Creature.h"
#include "Group.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "ThreatManager.h"
#include "Timer.h"
#include "Unit.h"
#include <algorithm>
#include <utility>
#include <vector>

namespace
{
    /// One threat block every this many milliseconds of a live run. The assist's
    /// ceiling lines are transitions (a bot stops or resumes swinging); this is
    /// the *total* the whole party holds on every enemy, on a clock, which is
    /// what makes two arms' numbers comparable without waiting for a transition.
    constexpr uint32 BOT_METRICS_THREAT_INTERVAL_MS = 15000;

    /// How many per-counterpart split lines one bot prints at the run's end
    /// before the rest is rolled up into a count: a run fights more creatures
    /// than a summary may spend lines on.
    constexpr size_t BOT_METRICS_SPLIT_LINES = 8;

    /// The strategy \a unit is playing, for the lines that carry one; "none" for
    /// anything that is not a bot (a creature hitting the party, a pet).
    std::string StrategyOf(Unit* unit)
    {
        Player* const player = unit ? unit->ToPlayer() : nullptr;
        return player ? sBotRotationMgr->GetStrategyName(player) : std::string("none");
    }
}

BotCombatMetrics* BotCombatMetrics::instance()
{
    static BotCombatMetrics instance;
    return &instance;
}

void BotCombatMetrics::Load()
{
    _enabled = sBotConfig->Debug.CombatMetrics;
    _empowerDebug = sBotConfig->Debug.Empower;
    _spellHitsDebug = sBotConfig->Debug.SpellHits;

    // One line at load, and only while the key is on: the boot then says whether
    // the run's numbers will be there at all, and with the key off nothing this
    // manager owns is ever written - not even this.
    if (_enabled)
    {
        BotEvent("Debug", "startup", "combat_metrics").By("framework").UInt("threat_interval_s", BOT_METRICS_THREAT_INTERVAL_MS / 1000).Emit();
    }
}

void BotCombatMetrics::OnSpellHit(Unit* caster, Unit* victim, uint32 spellId, uint32 amount, uint32 absorbed,
    uint32 resisted, uint32 blocked, bool crit, char const* type)
{
    // A player's hit (its own or its summon's), or a hit on a player (an enemy cast's applied amount on a party member).
    if (!_spellHitsDebug || !caster || !victim)
        return;
    Player* const casterSide = caster->IsPlayer() ? caster->ToPlayer()
        : (caster->IsSummon() && caster->GetOwnerGUID().IsPlayer() ? caster->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr);
    if (!casterSide && victim->GetTypeId() != TYPEID_PLAYER)
        return;

    int32 sp = (type[0] == 'h')
        ? caster->SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_HOLY)
        : caster->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_HOLY);
    // The row is about the player side of the hit: the caster when it is a player or its summon's owner (its
    // caster_entry is the summon's entry), else the victim (an enemy's hit on a party member), so the guid column never
    // holds a creature's counter.
    BotEvent ev("Combat", "metrics", "spellhit");
    ev.Bot(casterSide ? casterSide : victim->ToPlayer());
    ev.Str("caster", caster->GetName()).UInt("caster_entry", caster->GetEntry()).UInt("caster_guid", caster->GetGUID().GetCounter()).UInt("spell", spellId)
        .Str("victim", victim->GetName()).UInt("amount", amount).UInt("absorbed", absorbed).UInt("resisted", resisted)
        .UInt("blocked", blocked).Bool("crit", crit).Int("sp", sp).Str("kind", type);
    // A player's own damage hit: the caster's percent damage done (versatility, school and target auras) and the spell
    // modifiers its damage takes, so a per-hit gap reads as the modifier that is missing.
    if (type[0] != 'h' && caster->IsPlayer())
        if (SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE))
        {
            Player const* player = caster->ToPlayer();
            ev.Int("pct_done_x1000", int64(caster->SpellDamagePctDone(victim, spellInfo, SPELL_DIRECT_DAMAGE, spellInfo->GetEffect(EFFECT_0)) * 1000.0f))
                .Str("mods", player->DescribeSpellMods(spellInfo, type[0] == 'p' ? SpellModOp::PeriodicHealingAndDamage : SpellModOp::HealingAndDamage))
                .Str("crit_mods", player->DescribeSpellMods(spellInfo, SpellModOp::CritDamageAndHealing))
                .Str("coef_mods", player->DescribeSpellMods(spellInfo, SpellModOp::BonusCoefficient))
                .Str("points_mods", player->DescribeSpellMods(spellInfo, SpellModOp::Points))
                .Str("points0_mods", player->DescribeSpellMods(spellInfo, SpellModOp::PointsIndex0));
        }
    ev.Emit();
}

void BotCombatMetrics::OnPowerChange(Unit* caster, Unit* victim, uint32 spellId, int32 powerType, int32 amount, int32 change, char const* kind)
{
    if (!victim || !victim->IsPlayer() || !sBotMgr->IsBotLoggedIn(victim->GetGUID()))
        return;
    // What a healer's mana comes from in a dungeon is always written.
    if (!_spellHitsDebug && (powerType != POWER_MANA || !victim->GetMap()->IsDungeon() || !sBotRotationMgr->IsPartyHealer(victim->ToPlayer())))
        return;
    BotEvent ev("Combat", "metrics", kind);
    ev.Bot(victim->ToPlayer());
    ev.Str("caster", caster ? caster->GetName() : "").UInt("spell", spellId).Int("power", powerType).Int("amount", amount)
        .Int("change", change).Int("after", victim->GetPower(Powers(powerType))).Emit();
}

ObjectGuid BotCombatMetrics::TrackedBot(Unit* unit)
{
    if (!unit || !unit->IsPlayer())
        return ObjectGuid::Empty;

    ObjectGuid const guid = unit->GetGUID();
    {
        std::lock_guard<std::recursive_mutex> metricsLock(_mutex);
        if (_botRun.find(guid) != _botRun.end())
            return guid;
    }

    // Not registered yet: a bot whose run began on this very tick (the run's own
    // tick registers it, and the tick can produce its first hit first - a pull's
    // opening blow is exactly the hit an undercount would hide).
    Player* const player = unit->ToPlayer();
    if (!sBotMgr->IsBotLoggedIn(guid) || !BotInstanceController::IsDrivingRun(player))
        return ObjectGuid::Empty;

    Group* const group = player->GetGroup();
    if (!group)
        return ObjectGuid::Empty;

    Register(player, group->GetGUID());
    return guid;
}

void BotCombatMetrics::Register(Player* bot, ObjectGuid group)
{
    std::lock_guard<std::recursive_mutex> metricsLock(_mutex);
    ObjectGuid const guid = bot->GetGUID();

    _botRun[guid] = group;

    BotTotals& totals = _runs[group].Bots[guid];
    totals.Name = bot->GetName();
    totals.Strategy = sBotRotationMgr->GetStrategyName(bot);
}

BotCombatMetrics::RunMetrics* BotCombatMetrics::RunOf(ObjectGuid botGuid)
{
    std::map<ObjectGuid, ObjectGuid>::iterator known = _botRun.find(botGuid);
    if (known == _botRun.end())
        return nullptr;

    std::map<ObjectGuid, RunMetrics>::iterator run = _runs.find(known->second);
    return run == _runs.end() ? nullptr : &run->second;
}

void BotCombatMetrics::OnDamage(Unit* attacker, Unit* victim, uint32 damage, DamageEffectType /*damagetype*/, SpellInfo const* /*spell*/)
{
    // The gate lives here as well as at the call site (`Unit.cpp` checks it before
    // the call, so the off cost there is one bool read and no call): a public
    // entry point of this manager may never write anything while the key is off.
    if (!_enabled)
        return;

    // A pet, guardian or totem's damage is its owning bot's dealt damage, as in the encounter report.
    ObjectGuid const attackerGuid = TrackedBot(attacker ? attacker->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr);
    ObjectGuid const victimGuid = TrackedBot(victim);

    if (attackerGuid.IsEmpty() && victimGuid.IsEmpty())
        return;

    std::lock_guard<std::recursive_mutex> metricsLock(_mutex);

    // Both directions are recorded where they apply: a bot's own hit is dealt
    // damage for it and taken damage for whatever it hit, and a hit *on* a bot
    // needs no attacker to be a bot at all. The counterpart is keyed - and its
    // name kept - by its own guid: a creature is not a tracked bot, but its guid
    // is what makes the split a split rather than one bucket.
    if (RunMetrics* const run = RunOf(attackerGuid))
    {
        ObjectGuid const victimKey = victim ? victim->GetGUID() : ObjectGuid::Empty;
        UnitName(*run, victimKey, victim);

        BotTotals& totals = run->Bots[attackerGuid];
        totals.Dealt.Damage += damage;
        ++totals.Dealt.Hits;

        Counter& split = totals.DealtTo[victimKey];
        split.Damage += damage;
        ++split.Hits;
    }

    if (RunMetrics* const run = RunOf(victimGuid))
    {
        ObjectGuid const attackerKey = attacker ? attacker->GetGUID() : ObjectGuid::Empty;
        UnitName(*run, attackerKey, attacker);

        BotTotals& totals = run->Bots[victimGuid];
        totals.Taken.Damage += damage;
        ++totals.Taken.Hits;

        Counter& split = totals.TakenFrom[attackerKey];
        split.Damage += damage;
        ++split.Hits;
    }
}

void BotCombatMetrics::StopBot(ObjectGuid guid)
{
    std::lock_guard<std::recursive_mutex> metricsLock(_mutex);
    _botRun.erase(guid);
}

std::size_t BotCombatMetrics::CountBotState(ObjectGuid guid, std::size_t& kept) const
{
    kept = 0;
    std::lock_guard<std::recursive_mutex> metricsLock(_mutex);
    return _botRun.count(guid);
}

void BotCombatMetrics::UpdateRun(Player* bot)
{
    // Gated here, not only at the call site: this is the tick that registers the
    // run's members *and* emits the threat block, so an ungated call would keep
    // writing threat lines (with zero dealt/taken behind them, because
    // `OnDamage` is gated) while the key is off - the
    // reason every entry point of this manager checks the gate itself.
    if (!_enabled)
        return;

    if (!bot || !bot->IsInWorld())
        return;

    Group* const group = bot->GetGroup();
    if (!group || !BotInstanceController::IsDrivingRun(bot))
        return;

    ObjectGuid const guid = bot->GetGUID();
    ObjectGuid const groupGuid = group->GetGUID();

    std::lock_guard<std::recursive_mutex> metricsLock(_mutex);

    _botRun[guid] = groupGuid;

    RunMetrics& run = _runs[groupGuid];
    run.MapId = bot->GetMapId();

    BotTotals& totals = run.Bots[guid];
    totals.Name = bot->GetName();
    totals.Strategy = sBotRotationMgr->GetStrategyName(bot);

    // Deaths are transitions, observed from whoever is still alive: a bot down
    // for a whole tick was down, and its corpse recovery standing it back up is
    // the other half of the transition.
    if (bot->IsAlive())
        totals.Alive = true;
    else if (totals.Alive)
    {
        totals.Alive = false;
        ++totals.Deaths;
    }

    uint32 const now = getMSTime();
    if (!run.NextThreatMs || now >= run.NextThreatMs)
    {
        run.NextThreatMs = now + BOT_METRICS_THREAT_INTERVAL_MS;
        EmitThreat(group, run);
    }

    TrackTaunts(bot, run);
}

void BotCombatMetrics::TrackTaunts(Player* bot, RunMetrics& run)
{
    ObjectGuid const guid = bot->GetGUID();
    auto dealtTo = [&](ObjectGuid enemy) -> uint32
    {
        BotTotals const& totals = run.Bots[guid];
        auto it = totals.DealtTo.find(enemy);
        return it == totals.DealtTo.end() ? 0u : it->second.Damage;
    };

    // The enemies whose threat list holds this bot and that carry its taunt aura now.
    std::map<ObjectGuid, std::pair<Unit*, int32>> taunting;
    for (auto const& entry : bot->GetThreatManager().GetThreatenedByMeList())
    {
        Unit* const enemy = entry.second->GetOwner();
        if (!enemy || !enemy->IsAlive())
            continue;
        int32 pct = 0;
        bool mine = false;
        for (AuraEffect const* taunt : enemy->GetAuraEffectsByType(SPELL_AURA_MOD_TAUNT))
            if (taunt->GetCasterGUID() == guid)
            {
                mine = true;
                pct += taunt->GetAmount();
            }
        if (mine)
            taunting[enemy->GetGUID()] = { enemy, pct };
    }

    uint32 const now = getMSTime();
    for (auto const& entry : taunting)
    {
        std::pair<ObjectGuid, ObjectGuid> const key(guid, entry.first);
        run.Taunted.insert(key);
        if (run.TauntWindows.count(key))
            continue;
        Unit* const enemy = entry.second.first;
        RunMetrics::TauntWindow& window = run.TauntWindows[key];
        window.StartMs = now;
        window.StartThreat = enemy->GetThreatManager().GetThreat(bot);
        window.StartDealt = dealtTo(entry.first);
        window.Pct = entry.second.second;
        UnitName(run, entry.first, enemy);
    }

    for (auto it = run.TauntWindows.begin(); it != run.TauntWindows.end();)
    {
        if (it->first.first != guid || taunting.count(it->first.second))
        {
            ++it;
            continue;
        }

        RunMetrics::TauntWindow const& window = it->second;
        Unit* const enemy = ObjectAccessor::GetUnit(*bot, it->first.second);
        NamedUnit const& named = Named(run, it->first.second);
        uint32 const dealt = dealtTo(it->first.second) - window.StartDealt;
        if (enemy && enemy->IsAlive() && ThreatManager::CanHaveThreatList(enemy))
        {
            float const threat = enemy->GetThreatManager().GetThreat(bot);
            float const gained = threat - window.StartThreat;
            TC_LOG_INFO("bots", "combatmetrics taunt: '{}' on '{}' (entry {}, guid {}) aura {}% over {} ms: threat {:.1f} -> {:.1f} (+{:.1f}), dealt +{}, threat per damage {:.2f}",
                bot->GetName(), named.Name, named.Entry, it->first.second.GetCounter(), window.Pct,
                getMSTimeDiff(window.StartMs, now), window.StartThreat, threat, gained, dealt,
                dealt ? gained / float(dealt) : 0.0f);
        }
        else
            TC_LOG_INFO("bots", "combatmetrics taunt: '{}' on '{}' (entry {}, guid {}) aura {}% over {} ms: the enemy died or left (threat {:.1f} at the start, dealt +{})",
                bot->GetName(), named.Name, named.Entry, it->first.second.GetCounter(), window.Pct,
                getMSTimeDiff(window.StartMs, now), window.StartThreat, dealt);
        it = run.TauntWindows.erase(it);
    }
}

BotCombatMetrics::NamedUnit const& BotCombatMetrics::UnitName(RunMetrics& run, ObjectGuid guid, Unit* unit)
{
    std::map<ObjectGuid, NamedUnit>::iterator known = run.Units.find(guid);
    if (known != run.Units.end())
        return known->second;

    NamedUnit& named = run.Units[guid];
    named.Name = unit ? unit->GetName() : std::string("?");
    named.Entry = unit ? unit->GetEntry() : 0;
    return named;
}

BotCombatMetrics::NamedUnit const& BotCombatMetrics::Named(RunMetrics& run, ObjectGuid guid)
{
    static NamedUnit const unknown;

    std::map<ObjectGuid, NamedUnit>::iterator known = run.Units.find(guid);
    return known == run.Units.end() ? unknown : known->second;
}

void BotCombatMetrics::EmitThreat(Group* group, RunMetrics& run)
{
    // The enemies of the party's fight, collected from the threat *refs* every
    // member holds on other units' threat lists - the same source the assist's
    // own threat read uses - so the block lists exactly what the party engaged
    // and nothing else on the map.
    std::map<ObjectGuid, Unit*> enemies;
    std::vector<Player*> members;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || !member->IsAlive())
            continue;

        members.push_back(member);

        for (auto const& entry : member->GetThreatManager().GetThreatenedByMeList())
            if (Unit* const enemy = entry.second->GetOwner())
                if (enemy->IsAlive())
                    enemies[enemy->GetGUID()] = enemy;
    }

    for (auto const& entry : enemies)
    {
        Unit* const enemy = entry.second;
        ThreatManager& threat = enemy->GetThreatManager();
        Unit* const holder = threat.GetCurrentVictim();
        NamedUnit const& named = UnitName(run, entry.first, enemy);
        bool const readable = ThreatManager::CanHaveThreatList(enemy);

        std::vector<std::pair<float, Player*>> totals;
        for (Player* const member : members)
        {
            float const amount = readable ? threat.GetThreat(member) : 0.0f;
            if (amount > 0.0f)
                totals.emplace_back(amount, member);
        }

        std::sort(totals.begin(), totals.end(),
            [](std::pair<float, Player*> const& left, std::pair<float, Player*> const& right)
            {
                return left.first > right.first;
            });

        std::string list;
        for (std::pair<float, Player*> const& total : totals)
        {
            Player* const member = total.second;
            if (!list.empty())
                list += ", ";
            list += Trinity::StringFormat("'{}' (guid {}) [{}] {:.1f}", member->GetName(),
                member->GetGUID().GetCounter(), sBotRotationMgr->GetStrategyName(member), total.first);

            // The member's own damage to this enemy so far, and whether its taunt was ever
            // on it - threat per point of damage is the threat multiplier the core applied.
            auto const totals = run.Bots.find(member->GetGUID());
            uint32 dealt = 0;
            if (totals != run.Bots.end())
                if (auto const to = totals->second.DealtTo.find(entry.first); to != totals->second.DealtTo.end())
                    dealt = to->second.Damage;
            bool const taunted = run.Taunted.count({ member->GetGUID(), entry.first }) != 0;
            list += Trinity::StringFormat(" dealt {}{}", dealt, taunted ? " taunted" : "");
        }

        if (list.empty())
            list = "nobody has threat on it";

        BotEvent ev("Combat", "metrics", "threat");
        if (holder)
            ev.Bot(holder->ToPlayer());
        ev.Str("enemy", named.Name).UInt("entry", named.Entry).UInt("enemy_guid", entry.first.GetCounter())
            .Str("holder", holder ? holder->GetName() : "nobody").UInt("holder_guid", holder ? holder->GetGUID().GetCounter() : 0)
            .Str("strategy", StrategyOf(holder)).Str("totals", list).Emit();
    }
}

void BotCombatMetrics::PrintSplit(RunMetrics& run, char const* direction, std::string const& bot,
    std::string const& strategy, std::map<ObjectGuid, Counter> const& split)
{
    std::vector<std::pair<uint32, ObjectGuid>> order;
    order.reserve(split.size());
    for (std::pair<ObjectGuid const, Counter> const& entry : split)
        order.emplace_back(entry.second.Damage, entry.first);

    std::sort(order.begin(), order.end(),
        [](std::pair<uint32, ObjectGuid> const& left, std::pair<uint32, ObjectGuid> const& right)
        {
            return left.first > right.first;
        });

    size_t const shown = std::min(order.size(), BOT_METRICS_SPLIT_LINES);

    for (size_t i = 0; i < shown; ++i)
    {
        NamedUnit const& named = Named(run, order[i].second);
        Counter const& counter = split.find(order[i].second)->second;

        BotEvent("Combat", "metrics", "split").Str("bot", bot).Str("strategy", strategy).Str("direction", direction)
            .Str("counterpart", named.Name).UInt("entry", named.Entry).UInt("damage", counter.Damage).UInt("hits", counter.Hits).Emit();
    }

    if (order.size() > shown)
        BotEvent("Combat", "metrics", "split").Str("bot", bot).Str("strategy", strategy).Str("direction", direction)
            .UInt("more_counterparts", order.size() - shown).Emit();
}

void BotCombatMetrics::EndRun(ObjectGuid group, uint32 mapId, uint32 dungeonId, uint32 pulls,
    uint32 kills, uint32 deaths, uint32 seconds, std::string const& why)
{
    if (!_enabled)
        return;

    std::lock_guard<std::recursive_mutex> metricsLock(_mutex);

    std::map<ObjectGuid, RunMetrics>::iterator it = _runs.find(group);
    if (it == _runs.end())
        return;

    RunMetrics& run = it->second;

    // The run's own numbers (its counters, its pulls, its clock) and then each
    // member's - `Bots` is a map keyed by guid, so the lines come out in the
    // roster's own order.
    BotEvent("Combat", "metrics", "run").Str("group", group.ToString()).UInt("map", mapId).UInt("dungeon_id", dungeonId)
        .UInt("pulls", pulls).UInt("kills", kills).UInt("deaths", deaths).UInt("seconds", seconds).Str("why", why).Emit();

    for (std::pair<ObjectGuid const, BotTotals> const& entry : run.Bots)
    {
        BotTotals const& totals = entry.second;

        BotEvent("Combat", "metrics", "bot").Guid(entry.first).Str("name", totals.Name).Str("strategy", totals.Strategy)
            .UInt("dealt", totals.Dealt.Damage).UInt("dealt_hits", totals.Dealt.Hits).UInt("victims", totals.DealtTo.size())
            .UInt("taken", totals.Taken.Damage).UInt("taken_hits", totals.Taken.Hits).UInt("attackers", totals.TakenFrom.size())
            .UInt("deaths", totals.Deaths).Emit();

        PrintSplit(run, "dealt to", totals.Name, totals.Strategy, totals.DealtTo);
        PrintSplit(run, "took from", totals.Name, totals.Strategy, totals.TakenFrom);
    }

    // The run is closed: the book and the members' run membership go with it, so
    // the next run of the same group starts from zero.
    for (std::pair<ObjectGuid const, BotTotals> const& entry : run.Bots)
        _botRun.erase(entry.first);

    _runs.erase(it);
}
