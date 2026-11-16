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

#include "BotTimeline.h"
#include "BotEventLog.h"
#include "Config.h"
#include "GameTime.h"
#include "Log.h"
#include "StringFormat.h"
#include <algorithm>

namespace
{
    // A fight ends when the list has held no entry for this long.
    constexpr uint32 FIGHT_QUIET_MS = 3000;
    // `Combat.timeline.deadly` repeats at this period while a member stays deadly.
    constexpr uint32 DEADLY_REPEAT_MS = 2000;

    using Entry = BotTimeline::Entry;

    std::string EntryKey(Entry const& entry)
    {
        return Trinity::StringFormat("{}:{}:{}:{}", entry.Caster.GetCounter(), entry.SpellId, entry.Source, entry.EventId);
    }
}

BotTimeline* BotTimeline::instance()
{
    static BotTimeline instance;
    return &instance;
}

char const* BotTimeline::ShapeName(Shape shape)
{
    switch (shape)
    {
        case Shape::Single: return "single";
        case Shape::MultiHit: return "multi_hit";
        case Shape::Periodic: return "periodic";
        case Shape::Area: return "area";
    }
    return "single";
}

void BotTimeline::Load()
{
    _enable = sConfigMgr->GetBoolDefault("Bot.Timeline.Enable", true);
    _periodic = sConfigMgr->GetBoolDefault("Bot.Timeline.PeriodicCounting", true);
    _refreshMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Timeline.RefreshMs", 200)));
    _horizonMs = uint32(std::max(1000, sConfigMgr->GetIntDefault("Bot.Timeline.HorizonMs", 6000)));
    _healWindowMs = uint32(std::max(1000, sConfigMgr->GetIntDefault("Bot.Timeline.HealWindowMs", 5000)));
    _deadlyFloorPct = uint32(std::clamp(sConfigMgr->GetIntDefault("Bot.Timeline.DeadlyFloorPct", 10), 0, 100));
    _kickAssign = sConfigMgr->GetBoolDefault("Bot.Timeline.KickAssign", true);
    _kickStepInYards = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Timeline.KickStepInYards", 10.0f));
    BotEvent("Debug", "startup", "timeline").By("framework").Bool("on", _enable).Bool("periodic_counting", _periodic)
        .UInt("refresh_ms", _refreshMs).UInt("horizon_ms", _horizonMs).UInt("heal_window_ms", _healWindowMs)
        .UInt("deadly_floor_pct", _deadlyFloorPct).Bool("kick_assign", _kickAssign).Real("kick_step_in_yards", _kickStepInYards).Emit();
}

BotTimeline::ListPtr BotTimeline::Fresh(ObjectGuid key, uint64 mapKey, uint32 nowMs) const
{
    std::lock_guard<std::mutex> lock(_lock);
    auto const itr = _fights.find(CacheKey(key, mapKey));
    if (itr == _fights.end() || !itr->second.Last)
        return nullptr;
    return nowMs - itr->second.Last->BuiltMs < _refreshMs ? itr->second.Last : nullptr;
}

std::string BotTimeline::EntryText(Entry const& entry)
{
    std::string targets;
    for (Target const& target : entry.Targets)
        targets += Trinity::StringFormat("{}{} share {:.2f}{} impact {} ms hit {:.0f} total {:.0f} hits {:.1f} over {} ms{}{}{}{}",
            targets.empty() ? "" : "; ", target.Name, target.Share,
            target.SplitOver > 1 ? Trinity::StringFormat(" split {}", target.SplitOver) : std::string(), target.ImpactMs,
            target.HitDamage, target.Total, target.Hits, target.DurationMs, target.Halved ? " halved" : "",
            target.Learned ? " learned_hit" : "", target.LearnedCast ? " learned_cast" : "", target.Deadly ? " DEADLY" : "");
    return Trinity::StringFormat("{} '{}'({}) spell {} '{}' source {} event {} due {} ms land {} ms shape {} interruptible {} channeled {} "
        "period {} ms interval {} ms in_range {} chance {} deadly {} targets [{}]",
        entry.SpellId ? "cast" : "melee", entry.CasterName, entry.CasterEntry, entry.SpellId, entry.SpellName, entry.Source, entry.EventId,
        entry.DueMs, entry.LandMs, ShapeName(entry.Shape), entry.Interruptible ? 1 : 0, entry.Channeled ? 1 : 0, entry.PeriodMs,
        entry.IntervalMs, entry.InRange ? 1 : 0, entry.Chance, entry.Deadly ? 1 : 0, targets);
}

namespace
{
    void EmitEntryEvent(char const* state, BotTimeline::List const& list, Entry const& entry, uint32 nowMs)
    {
        std::string targets;
        for (BotTimeline::Target const& target : entry.Targets)
            targets += Trinity::StringFormat("{}{} share {:.2f} impact_ms {} hit {:.0f} total {:.0f} hits {:.1f} duration_ms {}{}{}{}{}",
                targets.empty() ? "" : "; ", target.Name, target.Share, target.ImpactMs, target.HitDamage, target.Total, target.Hits,
                target.DurationMs, target.Halved ? " halved" : "", target.Learned ? " learned_hit" : "",
                target.LearnedCast ? " learned_cast" : "", target.Deadly ? " deadly" : "");
        BotEvent("Combat", "timeline", "entry").By("framework").Str("state", state).UInt("party", list.Key.GetCounter()).UInt("map", list.MapId)
            .Str("caster", entry.CasterName).UInt("caster_entry", entry.CasterEntry).UInt("caster_guid", entry.Caster.GetCounter())
            .UInt("spell", entry.SpellId).Str("spell_name", entry.SpellName).Str("source", entry.Source).UInt("event", entry.EventId)
            .UInt("due_ms", entry.DueMs).UInt("land_ms", entry.LandMs).Str("shape", BotTimeline::ShapeName(entry.Shape))
            .Bool("interruptible", entry.Interruptible).Bool("channeled", entry.Channeled).Bool("deadly", entry.Deadly)
            .UInt("period_ms", entry.PeriodMs).UInt("interval_ms", entry.IntervalMs).Bool("in_range", entry.InRange)
            .UInt("chance", entry.Chance).UInt("target_count", entry.Targets.size()).Str("targets", targets).Emit();
        (void)nowMs;
    }
}

void BotTimeline::Publish(ListPtr list)
{
    uint32 const now = list->BuiltMs;
    CacheKey const key(list->Key, list->MapKey);
    ListPtr previous;
    std::vector<uint32> emitDeadly;
    {
        std::lock_guard<std::mutex> lock(_lock);
        Fight& fight = _fights[key];
        previous = fight.Last;
        if (fight.Active && list->Entries.empty() && now - fight.LastLiveMs > FIGHT_QUIET_MS)
        {
            EmitSummary(key, fight);
            fight = Fight();
            previous = nullptr;
        }
        if (!list->Entries.empty())
        {
            if (!fight.Active)
            {
                fight = Fight();
                fight.Active = true;
                fight.StartMs = now;
                previous = nullptr;
            }
            fight.LastLiveMs = now;
        }
        if (fight.Active && !list->Entries.empty())
            ++fight.Rebuilds;
        fight.MaxEntries = std::max<uint32>(fight.MaxEntries, uint32(list->Entries.size()));
        fight.Last = list;

        for (uint32 i = 0; i < list->Members.size(); ++i)
        {
            Member const& member = list->Members[i];
            if (!member.Deadly)
            {
                fight.DeadlyEmitMs.erase(member.Guid);
                continue;
            }
            uint32& last = fight.DeadlyEmitMs[member.Guid];
            if (!last || now - last >= DEADLY_REPEAT_MS)
            {
                last = now ? now : 1;
                ++fight.DeadlyEvents;
                emitDeadly.push_back(i);
            }
        }
    }

    // The diff of the entries, by (caster, spell, source, event).
    std::unordered_map<std::string, Entry const*> before, after;
    if (previous)
        for (Entry const& entry : previous->Entries)
            before[EntryKey(entry)] = &entry;
    for (Entry const& entry : list->Entries)
        after[EntryKey(entry)] = &entry;
    uint32 added = 0;
    for (Entry const& entry : list->Entries)
        if (!before.count(EntryKey(entry)))
        {
            EmitEntryEvent("added", *list, entry, now);
            ++added;
        }
    if (previous)
        for (Entry const& entry : previous->Entries)
            if (!after.count(EntryKey(entry)))
                EmitEntryEvent("removed", *previous, entry, now);
    if (added)
    {
        std::lock_guard<std::mutex> lock(_lock);
        auto const itr = _fights.find(key);
        if (itr != _fights.end())
            itr->second.Entries += added;
    }

    // The projection against what happened: each member's projected health at the horizon and its lowest point,
    // with its actual health now (a reader pairs a sample with the one nearest `horizon_ms` later).
    if (!list->Entries.empty() && sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false))
        for (Member const& member : list->Members)
            BotEvent("Debug", "timeline", "sample").By("framework").UInt("party", list->Key.GetCounter()).Str("member", member.Name)
                    .UInt("built_ms", list->BuiltMs).UInt("horizon_ms", _horizonMs).Real("projected_pct", member.ProjectionPct)
                    .Real("lowest_pct", member.LowestPct).Real("hp_pct", double(member.Health) * 100.0 / double(std::max<uint64>(1, member.MaxHealth)))
                    .Bool("deadly", member.Deadly).Str("healing_source", member.HealSource).Real("healing", member.Healing)
                    .Str("heal_parts", PartsText(member)).Emit();

    for (uint32 index : emitDeadly)
    {
        Member const& member = list->Members[index];
        std::string drivers;
        for (uint32 driver : member.Drivers)
            if (driver < list->Entries.size())
                drivers += Trinity::StringFormat("{}{} '{}' spell {} ({})", drivers.empty() ? "" : "; ", list->Entries[driver].SpellId ? "cast" : "melee",
                    list->Entries[driver].CasterName, list->Entries[driver].SpellId, list->Entries[driver].Source);
        BotEvent("Combat", "timeline", "deadly").By("framework").UInt("party", list->Key.GetCounter()).Str("member", member.Name)
            .Real("projection_pct", member.ProjectionPct).Real("lowest_pct", member.LowestPct)
            .Real("hp_pct", double(member.Health) * 100.0 / double(std::max<uint64>(1, member.MaxHealth)))
            .Real("damage", member.DamageWithinHorizon).Real("deliverable_healing", member.Healing).Str("healing_source", member.HealSource)
            .Str("heal_parts", PartsText(member)).UInt("healers", member.Healers).UInt("horizon_ms", list->HorizonMs).Str("drivers", drivers).Emit();
    }
}

void BotTimeline::EmitSummary(CacheKey const& key, Fight const& fight)
{
    // Under _lock.
    uint32 const duration = fight.LastLiveMs - fight.StartMs;
    BotEvent("Combat", "timeline", "summary").By("framework").UInt("party", key.first.GetCounter())
        .UInt("fight_ms", duration).UInt("rebuilds", fight.Rebuilds).UInt("refresh_ms", _refreshMs)
        .UInt("entries_added", fight.Entries).UInt("max_entries", fight.MaxEntries).UInt("deadly_events", fight.DeadlyEvents)
        .Bool("within_cadence", fight.Rebuilds <= duration / std::max<uint32>(1, _refreshMs) + 1).Emit();
}

void BotTimeline::Sweep(uint32 nowMs)
{
    {
        std::lock_guard<std::mutex> lock(_lock);
        for (auto& [key, fight] : _fights)
            if (fight.Active && nowMs - fight.LastLiveMs > FIGHT_QUIET_MS)
            {
                EmitSummary(key, fight);
                fight = Fight();
            }
        // Drop the lists of parties that left (a list nobody read for a minute).
        std::erase_if(_fights, [nowMs](auto const& e) { return !e.second.Active && (!e.second.Last || nowMs - e.second.Last->BuiltMs > 60000); });
        for (auto it = _heals.begin(); it != _heals.end();)
        {
            auto& events = it->second;
            std::erase_if(events, [&](HealEvent const& e) { return nowMs - e.Ms > _healWindowMs; });
            it = events.empty() ? _heals.erase(it) : std::next(it);
        }
    }
}

std::vector<BotTimeline::ListPtr> BotTimeline::ListsFor(ObjectGuid key) const
{
    std::vector<ListPtr> lists;
    std::lock_guard<std::mutex> lock(_lock);
    for (auto const& [cacheKey, fight] : _fights)
        if (cacheKey.first == key && fight.Last)
            lists.push_back(fight.Last);
    return lists;
}

std::string BotTimeline::Describe(std::vector<ListPtr> const& lists, uint32 nowMs) const
{
    std::string text = Trinity::StringFormat("timeline: {} list(s), refresh {} ms, horizon {} ms, floor {}%, periodic counting {}",
        lists.size(), _refreshMs, _horizonMs, _deadlyFloorPct, _periodic ? 1 : 0);
    for (ListPtr const& list : lists)
    {
        text += Trinity::StringFormat(" || list map {} age {} ms entries {}:", list->MapId, nowMs - list->BuiltMs, list->Entries.size());
        uint32 index = 0;
        for (Entry const& entry : list->Entries)
            text += Trinity::StringFormat(" [#{} {}]", index++, EntryText(entry));
        for (Member const& member : list->Members)
        {
            std::string drivers;
            for (uint32 driver : member.Drivers)
                drivers += Trinity::StringFormat("{}#{}", drivers.empty() ? "" : ",", driver);
            text += Trinity::StringFormat(" {{member {} hp {}/{} damage {:.0f} healing {:.0f} ({}, {} healers) projection {:.1f}% lowest {:.1f}% deadly {} drivers [{}] parts [{}]}}",
                member.Name, member.Health, member.MaxHealth, member.DamageWithinHorizon, member.Healing, member.HealSource, member.Healers,
                member.ProjectionPct, member.LowestPct, member.Deadly ? 1 : 0, drivers, PartsText(member));
        }
    }
    return text;
}

std::string BotTimeline::PartsText(Member const& member)
{
    std::string text;
    for (HealPart const& part : member.Parts)
        text += Trinity::StringFormat("{}{} {} {} '{}' {:.0f} at {} ms{}", text.empty() ? "" : "; ", part.Kind, part.Healer, part.SpellId,
            part.SpellName, part.Amount, part.AtMs, part.Ticks > 1 ? Trinity::StringFormat(" ({} ticks)", part.Ticks) : std::string());
    return text;
}

void BotTimeline::OnHealDone(ObjectGuid healer, ObjectGuid target, uint64 amount, uint32 spellId)
{
    if (!amount)
        return;
    uint32 const now = GameTime::GetGameTimeMS();
    // Every direct heal any player lands on a player passes here: the event is a debug trace only.
    if (sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false))
        BotEvent("Debug", "timeline", "heal_done").By("framework").UInt("healer_guid", healer.GetCounter()).UInt("target_guid", target.GetCounter())
            .UInt("spell", spellId).UInt("amount", uint32(amount)).Emit();
    std::lock_guard<std::mutex> lock(_lock);
    auto& events = _heals[{ healer, target }];
    events.push_back({ now, amount });
    if (events.size() > 128)
        std::erase_if(events, [&](HealEvent const& e) { return now - e.Ms > _healWindowMs; });
}

bool BotTimeline::MeasuredHealing(ObjectGuid healer, ObjectGuid target, uint32 nowMs, uint32 windowMs, uint64& amount) const
{
    std::lock_guard<std::mutex> lock(_lock);
    auto const itr = _heals.find({ healer, target });
    if (itr == _heals.end())
        return false;
    amount = 0;
    for (HealEvent const& event : itr->second)
        if (nowMs - event.Ms <= windowMs)
            amount += event.Amount;
    return amount > 0;
}
