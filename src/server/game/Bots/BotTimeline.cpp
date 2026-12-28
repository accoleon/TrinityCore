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
#include "BotConfig.h"
#include "BotEventLog.h"
#include "BotInstanceController.h"
#include "BotMgr.h"
#include "GameTime.h"
#include "Log.h"
#include "StringFormat.h"
#include <algorithm>
#include <limits>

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
    _enable = sBotConfig->Timeline.Enable;
    _periodic = sBotConfig->Timeline.PeriodicCounting;
    _refreshMs = uint32(std::max(0, sBotConfig->Timeline.RefreshMs));
    _horizonMs = uint32(std::max(1000, sBotConfig->Timeline.HorizonMs));
    _healWindowMs = uint32(std::max(1000, sBotConfig->Timeline.HealWindowMs));
    _deadlyFloorPct = uint32(std::clamp(sBotConfig->Timeline.DeadlyFloorPct, 0, 100));
    _kickAssign = sBotConfig->Timeline.KickAssign;
    _kickStepInYards = std::max(0.0f, sBotConfig->Timeline.KickStepInYards);
    _externalReserve = sBotConfig->Timeline.ExternalReserve;
    _predictedDefensive = sBotConfig->Timeline.PredictedDefensive;
    _groupCooldown = sBotConfig->Timeline.GroupCooldown;
    _groupCooldownMembers = uint32(std::clamp(sBotConfig->Timeline.GroupCooldownMembers, 1, 40));
    BotEvent("Debug", "startup", "timeline").By("framework").Bool("on", _enable).Bool("periodic_counting", _periodic)
        .UInt("refresh_ms", _refreshMs).UInt("horizon_ms", _horizonMs).UInt("heal_window_ms", _healWindowMs)
        .UInt("deadly_floor_pct", _deadlyFloorPct).Bool("kick_assign", _kickAssign).Real("kick_step_in_yards", _kickStepInYards)
        .Bool("external_reserve", _externalReserve).Bool("predicted_defensive", _predictedDefensive).Bool("group_cooldown", _groupCooldown)
        .UInt("group_cooldown_members", _groupCooldownMembers).Emit();
}

BotBoardRef<BotTimeline::Board> BotTimeline::BoardOf(uint64 mapKey) const
{
    return BotBoardRef<Board>(BotControllerRef::OfInstance(uint32(mapKey >> 32)), &BotInstanceController::TimelineBoard, _lock, _board);
}

BotTimeline::ListPtr BotTimeline::Fresh(ObjectGuid key, uint64 mapKey, uint32 nowMs) const
{
    // A list gives way to a newer one only once it is older than the refresh period, so the one this thread read last answers until then.
    thread_local ListPtr last;
    if (last && last->Key == key && last->MapKey == mapKey && nowMs - last->BuiltMs < _refreshMs)
        return last;
    BotBoardRef<Board> const board = BoardOf(mapKey);
    auto const itr = board->Fights.find(CacheKey(key, mapKey));
    if (itr == board->Fights.end() || !itr->second.Last || nowMs - itr->second.Last->BuiltMs >= _refreshMs)
        return nullptr;
    last = itr->second.Last;
    return last;
}

std::string BotTimeline::EntryText(Entry const& entry)
{
    std::string targets;
    for (Target const& target : entry.Targets)
        targets += Trinity::StringFormat("{}{} share {:.2f}{} impact {} ms hit {:.0f} total {:.0f} hits {:.1f} over {} ms{}{}{}{}{}",
            targets.empty() ? "" : "; ", target.Name, target.Share,
            target.SplitOver > 1 ? Trinity::StringFormat(" split {}", target.SplitOver) : std::string(), target.ImpactMs,
            target.HitDamage, target.Total, target.Hits, target.DurationMs, target.Halved ? " halved" : "",
            target.Learned ? " learned_hit" : "", target.LearnedCast ? " learned_cast" : "", target.Deadly ? " DEADLY" : "",
            target.OnAura ? " on_aura" : "");
    return Trinity::StringFormat("{} '{}'({}) spell {} '{}' source {} event {} due {} ms land {} ms shape {} interruptible {} channeled {} "
        "period {} ms interval {} ms in_range {} chance {} deadly {} deadly_if_unkicked {} kick_rank {} ({}) boss {} targets [{}]",
        entry.SpellId ? "cast" : "melee", entry.CasterName, entry.CasterEntry, entry.SpellId, entry.SpellName, entry.Source, entry.EventId,
        entry.DueMs, entry.LandMs, ShapeName(entry.Shape), entry.Interruptible ? 1 : 0, entry.Channeled ? 1 : 0, entry.PeriodMs,
        entry.IntervalMs, entry.InRange ? 1 : 0, entry.Chance, entry.Deadly ? 1 : 0, entry.DeadlyIfUnkicked ? 1 : 0,
        entry.KickRank, entry.KickReason.empty() ? "-" : entry.KickReason, entry.Boss ? 1 : 0, targets);
}

namespace
{
    void EmitEntryEvent(char const* state, BotTimeline::List const& list, Entry const& entry, uint32 nowMs)
    {
        std::string targets;
        for (BotTimeline::Target const& target : entry.Targets)
            targets += Trinity::StringFormat("{}{} share {:.2f} impact_ms {} hit {:.0f} total {:.0f} hits {:.1f} duration_ms {}{}{}{}{}{}",
                targets.empty() ? "" : "; ", target.Name, target.Share, target.ImpactMs, target.HitDamage, target.Total, target.Hits,
                target.DurationMs, target.Halved ? " halved" : "", target.Learned ? " learned_hit" : "",
                target.LearnedCast ? " learned_cast" : "", target.Deadly ? " deadly" : "", target.OnAura ? " on_aura" : "");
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
        BotBoardRef<Board> const board = BoardOf(list->MapKey);
        Fight& fight = board->Fights[key];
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

    // An external claim is released when its hit has landed or its entry left the list; a group
    // claim lapses with its window; the follow-ups of the casts that read the projection finish when their window ends.
    {
        BotBoardRef<Board> const board = BoardOf(list->MapKey);
        std::vector<ExternalClaim>& externalClaims = board->ExternalClaims;
        for (auto it = externalClaims.begin(); it != externalClaims.end();)
        {
            ExternalClaim const& claim = *it;
            if (claim.Party != list->Key || claim.MapKey != list->MapKey)
            {
                ++it;
                continue;
            }
            char const* reason = nullptr;
            if (now > claim.ReleaseMs)
                reason = "hit_landed";
            else if (now - claim.TakenMs > 800)
            {
                bool listed = false;
                for (Entry const& entry : list->Entries)
                    if (entry.Caster == claim.Caster && entry.SpellId == claim.Spell)
                        for (Target const& target : entry.Targets)
                            listed = listed || target.Member == claim.Target;
                if (!listed)
                    reason = "entry_left";
            }
            if (reason)
            {
                BotEvent("Combat", "timeline", "external_release").By("framework").UInt("claim", claim.Id).Str("healer", claim.HealerName)
                    .UInt("external_spell", claim.ExternalSpell).Str("target", claim.TargetName).UInt("driver_spell", claim.Spell)
                    .UInt("driver_caster_guid", claim.Caster.GetCounter()).Str("reason", reason).UInt("held_ms", now - claim.TakenMs).Emit();
                it = externalClaims.erase(it);
            }
            else
                ++it;
        }
        std::erase_if(board->GroupClaims, [now](GroupClaim const& claim) { return now > claim.ExpireMs + 5000; });
    }
    {
        std::lock_guard<std::mutex> lock(_lock);
        FinishWatches(now, false);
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
        BotBoardRef<Board> const board = BoardOf(list->MapKey);
        auto const itr = board->Fights.find(key);
        if (itr != board->Fights.end())
            itr->second.Entries += added;
    }

    // The projection against what happened: each member's projected health at the horizon and its lowest point,
    // with its actual health now (a reader pairs a sample with the one nearest `horizon_ms` later).
    if (!list->Entries.empty() && sBotConfig->Rotation.Debug)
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


// ---- the consumers' view of the projection, the party claims and the follow-ups. ----

bool BotTimeline::ExternalClaim::CountedIn(Member const& member) const
{
    return std::any_of(Auras.begin(), Auras.end(), [&](uint32 aura)
    {
        return std::find(member.Passing.begin(), member.Passing.end(), aura) != member.Passing.end();
    });
}

float BotTimeline::ExternalClaim::ReductionOf(Entry const* entry, bool counted /*= false*/, uint32 schools /*= 0*/) const
{
    if (Immunity && entry && entry->Pierces)
        return std::clamp(SplitPct, 0.0f, 1.0f);
    counted = counted || (entry && entry->Flies() && !Immunity);
    float kept = counted ? 1.0f : 1.0f - ReducePct;
    if (entry)
    {
        bool const physical = !entry->SpellId || entry->SchoolMask == SPELL_SCHOOL_MASK_NORMAL;
        if (!counted)
            kept *= 1.0f - (physical ? ReducePhysicalPct : ReduceMagicPct);
        if (!physical)
            kept *= 1.0f - ResistMagicPct;
        if (!entry->SpellId)
            kept *= 1.0f - AvoidMeleePct;
        if (entry->AreaHit && !counted)
            kept *= 1.0f - ReduceAreaPct;
    }
    else if (schools)
    {
        bool const physical = schools == SPELL_SCHOOL_MASK_NORMAL;
        if (!counted)
            kept *= 1.0f - (physical ? ReducePhysicalPct : ReduceMagicPct);
        if (!physical)
            kept *= 1.0f - ResistMagicPct;
    }
    return std::clamp(1.0f - kept + SplitPct, 0.0f, 1.0f);
}

std::vector<BotTimeline::PartyHit> BotTimeline::PartyHits(List const& list, float pct, std::vector<ObjectGuid> const& tanks, uint32 nowMs)
{
    int32 const age = int32(nowMs - list.BuiltMs);
    std::vector<PartyHit> hits;
    for (Entry const& entry : list.Entries)
    {
        if (!entry.SpellId)
            continue;
        uint32 members = 0;
        int32 first = std::numeric_limits<int32>::max();
        int32 end = 0;
        bool ticking = false;
        for (Target const& target : entry.Targets)
        {
            if (target.SplitOver > 1 || std::find(tanks.begin(), tanks.end(), target.Member) != tanks.end())
                continue;
            auto const member = std::find_if(list.Members.begin(), list.Members.end(), [&](Member const& of) { return of.Guid == target.Member; });
            if (member == list.Members.end() || target.TotalUnreduced * 100.0f < pct * float(std::max<uint64>(1, member->MaxHealth)))
                continue;
            ++members;
            int32 const landMs = int32(target.HitDamage > 0.0f ? target.ImpactMs : target.TickStartMs) - age;
            first = std::min(first, target.OnAura ? 0 : std::max(0, landMs));
            end = std::max(end, std::max(0, landMs + int32(target.DurationMs)));
            ticking = ticking || target.OnAura;
        }
        if (members >= 2)
            hits.push_back({ entry.Caster, entry.SpellId, uint32(first), uint32(std::max(first, end)),
                ticking || entry.Source == std::string_view("cast_bar") });
    }
    return hits;
}

float BotTimeline::MagicShare(List const& list, std::vector<ObjectGuid> const& tanks, uint32 withinMs, uint32 nowMs)
{
    int32 const age = int32(nowMs - list.BuiltMs);
    float all = 0.0f, magic = 0.0f;
    for (Entry const& entry : list.Entries)
        for (Target const& target : entry.Targets)
        {
            if (std::find(tanks.begin(), tanks.end(), target.Member) != tanks.end())
                continue;
            int32 const landMs = target.OnAura ? 0 : int32(target.HitDamage > 0.0f ? target.ImpactMs : target.TickStartMs) - age;
            if (landMs > int32(withinMs) || (!target.OnAura && landMs + int32(target.DurationMs) < 0))
                continue;
            float const damage = target.TotalUnreduced / float(std::max<uint32>(1, target.SplitOver));
            all += damage;
            if (entry.SpellId && entry.SchoolMask != SPELL_SCHOOL_MASK_NORMAL)
                magic += damage;
        }
    return all > 0.0f ? magic / all : 1.0f;
}

int32 BotTimeline::PartyHitMs(List const& list, float pct, std::vector<ObjectGuid> const& tanks, uint32 nowMs)
{
    int32 next = -1;
    for (PartyHit const& hit : PartyHits(list, pct, tanks, nowMs))
        if (next < 0 || int32(hit.InMs) < next)
            next = int32(hit.InMs);
    return next;
}

BotTimeline::View BotTimeline::Evaluate(List const& list, uint32 memberIndex, uint32 nowMs, std::function<bool(uint32)> const& kicked,
    std::vector<ExternalClaim> const& claims) const
{
    View view;
    if (memberIndex >= list.Members.size())
        return view;
    Member const& member = list.Members[memberIndex];
    if (member.Health == 0)
        return view;
    view.Present = true;
    float const maxHealth = float(std::max<uint64>(1, member.MaxHealth));
    float const floorAbs = maxHealth * float(_deadlyFloorPct) / 100.0f;
    uint32 const ageMs = nowMs - list.BuiltMs;
    std::vector<int8> kickedCache(list.Entries.size(), -1);
    auto const isKicked = [&](int32 index) -> bool
    {
        if (index < 0)
            return false;
        int8& cached = kickedCache[uint32(index)];
        if (cached < 0)
            cached = kicked && kicked(uint32(index)) ? 1 : 0;
        return cached == 1;
    };
    // A cone the member still has the time to walk out of; before the cast begins nobody walks, so its whole length counts.
    auto const leaves = [&](PathEvent const& ev)
    {
        if (ev.Entry < 0)
            return false;
        Entry const& entry = list.Entries[uint32(ev.Entry)];
        uint32 const leaveMs = entry.Targets[ev.TargetIndex].LeaveMs;
        return leaveMs && entry.LandMs >= std::max(entry.DueMs, ageMs) + leaveMs;
    };
    uint32 crossMs = 0;     // when the last walk crossed the floor
    auto const walk = [&](bool useClaims, int32& crossing, bool honourKicks = true, bool leaving = false)
    {
        float health = float(member.Health);
        float lowest = health;
        float shield = 0.0f;
        bool rescued = false;
        bool crossed = false;
        crossing = -1;
        crossMs = 0;
        if (useClaims)
            for (ExternalClaim const& claim : claims)
            {
                shield += claim.Absorb;
                if (claim.FullHeal)
                    health = lowest = maxHealth;
            }
        for (PathEvent const& ev : member.Events)
        {
            if (ev.Kind == 2)
                shield += ev.Amount;
            else if (ev.Kind == 1)
                health = std::min(maxHealth, health + ev.Amount);
            else
            {
                float amount = ev.Amount;
                // A damage event with no entry (an enemy aura's tick already on the member) is never halved or kicked.
                if (ev.Entry >= 0)
                {
                    Entry const& entry = list.Entries[uint32(ev.Entry)];
                    if (entry.Targets[ev.TargetIndex].Halved)
                        amount *= 2.0f;
                    if ((honourKicks && isKicked(ev.Entry)) || (leaving && leaves(ev)))
                        amount = 0.0f;
                }
                if (useClaims)
                    for (ExternalClaim const& claim : claims)
                        if (claim.EffectEndMs + 0u >= list.BuiltMs + ev.Ms)
                            amount *= 1.0f - claim.ReductionOf(ev.Entry >= 0 ? &list.Entries[uint32(ev.Entry)] : nullptr, claim.CountedIn(member), ev.Schools);
                float const absorbed = std::min(shield, amount);
                shield -= absorbed;
                health -= amount - absorbed;
                if (health <= 0.0f && useClaims)
                    for (ExternalClaim const& claim : claims)
                        if (!rescued && claim.RescuePct > 0.0f && claim.EffectEndMs >= list.BuiltMs + ev.Ms)
                        {
                            rescued = true;
                            health = claim.RescuePct * maxHealth;
                        }
                lowest = std::min(lowest, health);
                if (!crossed && amount > 0.0f && health < floorAbs)
                {
                    crossed = true;
                    crossMs = ev.Ms;
                }
                if (crossing < 0 && amount > 0.0f && health < floorAbs)
                    crossing = ev.Entry;
                if (health <= 0.0f)
                    break;
            }
        }
        return lowest;
    };
    int32 crossing = -1, crossingClaimed = -1;
    float const lowest = walk(false, crossing);
    uint32 stayingCrossMs = crossMs;
    view.LowestPct = lowest * 100.0f / maxHealth;
    view.Deadly = lowest < floorAbs;
    view.Driver = view.Deadly ? crossing : -1;
    view.ClaimCount = uint32(claims.size());
    view.Claimed = !claims.empty();
    {
        for (uint32 i = 0; i < kickedCache.size(); ++i)
            view.KickedEntries += kickedCache[i] == 1 ? 1 : 0;
        // With no cast kicked on it the walk above is the walk without kicks.
        int32 ignored = -1;
        view.DeadlyIfNoKick = (view.KickedEntries ? walk(false, ignored, false) : lowest) < floorAbs;
    }
    if (claims.empty())
    {
        view.ClaimedLowestPct = view.LowestPct;
        view.DeadlyClaimed = view.Deadly;
    }
    else
    {
        float const claimedLowest = walk(true, crossingClaimed);
        stayingCrossMs = crossMs;
        view.ClaimedLowestPct = claimedLowest * 100.0f / maxHealth;
        view.DeadlyClaimed = claimedLowest < floorAbs;
    }
    view.DeadlyStaying = view.DeadlyClaimed;
    view.StayingLowestPct = view.ClaimedLowestPct;
    int32 crossingStaying = claims.empty() ? crossing : crossingClaimed;
    if (view.DeadlyClaimed && std::any_of(member.Events.begin(), member.Events.end(), [&](PathEvent const& ev) { return ev.Kind == 0 && leaves(ev); }))
    {
        float const stayingLowest = walk(true, crossingStaying, true, true);
        stayingCrossMs = crossMs;
        view.StayingLowestPct = stayingLowest * 100.0f / maxHealth;
        view.DeadlyStaying = stayingLowest < floorAbs;
    }
    view.StayingDriver = view.DeadlyStaying ? crossingStaying : -1;
    view.StayingCrossMs = view.DeadlyStaying ? stayingCrossMs : 0;
    auto const aloneOf = [&](int32 index)
    {
        Entry const& driver = list.Entries[uint32(index)];
        float alone = 0.0f;
        for (PathEvent const& ev : member.Events)
            if (ev.Kind == 0 && ev.Entry == index)
            {
                float amount = ev.Amount;
                if (driver.Targets[ev.TargetIndex].Halved)
                    amount *= 2.0f;
                alone += isKicked(ev.Entry) ? 0.0f : amount;
            }
        return alone;
    };
    auto const byAbility = [&](int32 index)
    {
        Entry const& driver = list.Entries[uint32(index)];
        return driver.SpellId != 0 && (driver.Boss || float(member.Health) - aloneOf(index) < floorAbs);
    };
    if (view.Driver >= 0)
    {
        view.DriverAlonePct = aloneOf(view.Driver) * 100.0f / maxHealth;
        view.ByAbility = byAbility(view.Driver);
    }
    // What the enemy auras on the member take is no cast's: where that alone kills, it is as sure as one.
    auto const byAuras = [&]
    {
        float alone = 0.0f;
        for (PathEvent const& ev : member.Events)
            if (ev.Kind == 0 && ev.Entry < 0 && ev.Schools)
                alone += ev.Amount;
        return alone > 0.0f && float(member.Health) - alone < floorAbs;
    };
    if (view.StayingDriver >= 0)
        view.StayingByAbility = byAbility(view.StayingDriver);
    else if (view.DeadlyStaying)
        view.StayingByAbility = byAuras();
    return view;
}

std::vector<BotTimeline::ExternalClaim> BotTimeline::ClaimsFor(ObjectGuid party, uint64 mapKey, ObjectGuid member, uint32 nowMs) const
{
    std::vector<ExternalClaim> out;
    BotBoardRef<Board> const board = BoardOf(mapKey);
    for (ExternalClaim const& claim : board->ExternalClaims)
        if (claim.Party == party && claim.MapKey == mapKey && (member.IsEmpty() || claim.Target == member) && nowMs <= claim.ReleaseMs)
            out.push_back(claim);
    return out;
}

bool BotTimeline::TakeExternal(ExternalClaim claim)
{
    BotBoardRef<Board> const board = BoardOf(claim.MapKey);
    for (ExternalClaim const& other : board->ExternalClaims)
        if (other.Party == claim.Party && other.MapKey == claim.MapKey && other.Caster == claim.Caster && other.Spell == claim.Spell
            && other.Target == claim.Target && (claim.Healer != claim.Target || other.ExternalSpell == claim.ExternalSpell))
            return false;
    claim.Id = _nextClaimId++;
    board->ExternalClaims.push_back(std::move(claim));
    return true;
}

bool BotTimeline::TakeGroup(GroupClaim claim)
{
    BotBoardRef<Board> const board = BoardOf(claim.MapKey);
    for (GroupClaim const& other : board->GroupClaims)
        if (other.Party == claim.Party && other.MapKey == claim.MapKey && claim.TakenMs <= other.ExpireMs)
            return false;
    std::erase_if(board->GroupClaims, [&](GroupClaim const& other) { return other.Party == claim.Party && other.MapKey == claim.MapKey; });
    board->GroupClaims.push_back(std::move(claim));
    return true;
}

bool BotTimeline::GroupClaimed(ObjectGuid party, uint64 mapKey, uint32 nowMs) const
{
    BotBoardRef<Board> const board = BoardOf(mapKey);
    for (GroupClaim const& claim : board->GroupClaims)
        if (claim.Party == party && claim.MapKey == mapKey && nowMs <= claim.ExpireMs)
            return true;
    return false;
}

uint32 BotTimeline::NoteGroupDeadly(ObjectGuid party, uint64 mapKey, bool reached, uint32 nowMs)
{
    BotBoardRef<Board> const board = BoardOf(mapKey);
    std::map<CacheKey, uint32>& groupDeadlySince = board->GroupDeadlySince;
    std::map<CacheKey, uint32>& groupDeadlyLastMs = board->GroupDeadlyLastMs;
    CacheKey const key(party, mapKey);
    if (reached)
    {
        groupDeadlyLastMs[key] = nowMs;
        auto const itr = groupDeadlySince.find(key);
        if (itr == groupDeadlySince.end())
            groupDeadlySince[key] = nowMs ? nowMs : 1;
        return groupDeadlySince[key];
    }
    auto const last = groupDeadlyLastMs.find(key);
    if (last != groupDeadlyLastMs.end() && nowMs - last->second < 1500)
        return groupDeadlySince.count(key) ? groupDeadlySince[key] : 0;
    groupDeadlySince.erase(key);
    return 0;
}

uint32 BotTimeline::NoteSince(std::string const& key, bool on, uint32 nowMs)
{
    std::lock_guard<std::mutex> lock(_lock);
    auto itr = _since.find(key);
    if (on)
    {
        if (itr == _since.end() || nowMs - itr->second.second >= 1500)
            itr = _since.insert_or_assign(key, std::make_pair(nowMs ? nowMs : 1, nowMs)).first;
        itr->second.second = nowMs;
        if (_since.size() > 4000)
            _since.clear();
        return itr->second.first;
    }
    if (itr != _since.end() && nowMs - itr->second.second < 1500)
        return itr->second.first;
    if (itr != _since.end())
        _since.erase(itr);
    return 0;
}

bool BotTimeline::Throttle(std::string const& key, uint32 nowMs, uint32 periodMs)
{
    std::lock_guard<std::mutex> lock(_lock);
    uint32& last = _throttle[key];
    if (last && nowMs - last < periodMs)
        return false;
    last = nowMs ? nowMs : 1;
    if (_throttle.size() > 4000)
        _throttle.clear();
    return true;
}

void BotTimeline::AddWatch(char const* kind, std::vector<std::pair<ObjectGuid, std::string>> members, std::string const& by, uint32 spell,
    uint32 nowMs, std::string const& note)
{
    std::lock_guard<std::mutex> lock(_lock);
    Watch watch;
    watch.Kind = kind;
    watch.Members = std::move(members);
    watch.By = by;
    watch.Spell = spell;
    watch.StartMs = nowMs;
    watch.EndMs = nowMs + _horizonMs;
    watch.Note = note;
    _watches.push_back(std::move(watch));
}

void BotTimeline::Observe(ObjectGuid member, float hpPct, bool alive, uint32 nowMs)
{
    std::lock_guard<std::mutex> lock(_lock);
    for (Watch& watch : _watches)
    {
        if (nowMs < watch.StartMs || nowMs > watch.EndMs)
            continue;
        for (auto const& [guid, name] : watch.Members)
            if (guid == member)
            {
                watch.MinPct = std::min(watch.MinPct, alive ? hpPct : 0.0f);
                watch.Died = watch.Died || !alive;
            }
    }
}

void BotTimeline::FinishWatches(uint32 nowMs, bool flush)
{
    // Under _lock.
    for (auto it = _watches.begin(); it != _watches.end();)
    {
        if (nowMs < it->EndMs && !flush)
        {
            ++it;
            continue;
        }
        Watch const& watch = *it;
        bool const below = watch.MinPct < float(_deadlyFloorPct);
        std::string names;
        for (auto const& [guid, name] : watch.Members)
            names += (names.empty() ? "" : ",") + name;
        BotEvent("Combat", "timeline", "followup").By("framework").Str("kind", watch.Kind).Str("by", watch.By).UInt("spell", watch.Spell)
            .Str("members", names).Real("min_pct", watch.MinPct).Bool("below_floor", below).Bool("died", watch.Died)
            .Bool("false_alarm", !below && !watch.Died).UInt("floor_pct", _deadlyFloorPct).UInt("horizon_ms", _horizonMs)
            .UInt("window_ms", std::min(nowMs, watch.EndMs) - watch.StartMs).Str("note", watch.Note).Emit();
        it = _watches.erase(it);
    }
}

void BotTimeline::EmitSummary(CacheKey const& key, Fight const& fight) const
{
    // Under the lock of the board that holds the fight.
    uint32 const duration = fight.LastLiveMs - fight.StartMs;
    BotEvent("Combat", "timeline", "summary").By("framework").UInt("party", key.first.GetCounter())
        .UInt("fight_ms", duration).UInt("rebuilds", fight.Rebuilds).UInt("refresh_ms", _refreshMs)
        .UInt("entries_added", fight.Entries).UInt("max_entries", fight.MaxEntries).UInt("deadly_events", fight.DeadlyEvents)
        .Bool("within_cadence", fight.Rebuilds <= duration / std::max<uint32>(1, _refreshMs) + 1).Emit();
}

void BotTimeline::SweepBoard(Board& board, uint32 nowMs) const
{
    for (auto& [key, fight] : board.Fights)
        if (fight.Active && nowMs - fight.LastLiveMs > FIGHT_QUIET_MS)
        {
            EmitSummary(key, fight);
            fight = Fight();
        }
    std::erase_if(board.ExternalClaims, [nowMs](ExternalClaim const& claim) { return nowMs > claim.ReleaseMs + 2000; });
    // Drop the lists of parties that left (a list nobody read for a minute).
    std::erase_if(board.Fights, [nowMs](auto const& e) { return !e.second.Active && (!e.second.Last || nowMs - e.second.Last->BuiltMs > 60000); });
}

void BotTimeline::Sweep(uint32 nowMs)
{
    {
        std::lock_guard<std::mutex> lock(_lock);
        SweepBoard(_board, nowMs);
        FinishWatches(nowMs, false);
        for (auto it = _heals.begin(); it != _heals.end();)
        {
            auto& events = it->second;
            std::erase_if(events, [&](HealEvent const& e) { return nowMs - e.Ms > _healWindowMs; });
            it = events.empty() ? _heals.erase(it) : std::next(it);
        }
    }
    // The controllers' boards (world thread: no controller is held, each is waited for).
    for (std::shared_ptr<BotInstanceController> const& controller : sBotMgr->GetInstanceRegistry().All())
    {
        BotInstanceController::Lock lock(*controller);
        if (lock.Owns())
            SweepBoard(controller->TimelineBoard(), nowMs);
    }
}

void BotTimeline::AdoptFights(Board& board)
{
    std::lock_guard<std::mutex> lock(_lock);
    for (auto& [key, fight] : board.Fights)
        if (fight.Active)
            _board.Fights.try_emplace(key, std::move(fight));
    board.Fights.clear();
}

std::vector<BotTimeline::ListPtr> BotTimeline::ListsFor(ObjectGuid key) const
{
    std::vector<ListPtr> lists;
    {
        std::lock_guard<std::mutex> lock(_lock);
        for (auto const& [cacheKey, fight] : _board.Fights)
            if (cacheKey.first == key && fight.Last)
                lists.push_back(fight.Last);
    }
    for (std::shared_ptr<BotInstanceController> const& controller : sBotMgr->GetInstanceRegistry().All())
    {
        BotInstanceController::Lock lock(*controller);
        if (!lock.Owns())
            continue;
        for (auto const& [cacheKey, fight] : controller->TimelineBoard().Fights)
            if (cacheKey.first == key && fight.Last)
                lists.push_back(fight.Last);
    }
    return lists;
}

std::string BotTimeline::Describe(std::vector<ListPtr> const& lists, uint32 nowMs) const
{
    std::string text = Trinity::StringFormat("timeline: {} list(s), refresh {} ms, horizon {} ms, floor {}%, periodic counting {}",
        lists.size(), _refreshMs, _horizonMs, _deadlyFloorPct, _periodic ? 1 : 0);
    for (ListPtr const& list : lists)
    {
        std::vector<ExternalClaim> const claims = ClaimsFor(list->Key, list->MapKey, ObjectGuid::Empty, nowMs);
        for (ExternalClaim const& claim : claims)
            text += Trinity::StringFormat(" <claim #{} {} {} on {} for {} '{}' spell {}>", claim.Id, claim.HealerName, claim.ExternalName,
                claim.TargetName, claim.Spell, claim.DriverText, claim.ExternalSpell);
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
    if (sBotConfig->Rotation.Debug)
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
