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

#ifndef TRINITYCORE_BOT_TIMELINE_H
#define TRINITYCORE_BOT_TIMELINE_H

#include "Define.h"
#include "ObjectGuid.h"
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

/// Item 1033: the party enemy ability timeline - one list per party (a solo bot is its own party) and map,
/// built at most every `Bot.Timeline.RefreshMs` by the first reader and shared by every gate, projection and
/// log line until it is stale. Each entry is one enemy ability the party will take: a cast bar in progress, a
/// cast a SmartAI timer or a boss script will start, or a melee swing stream. The list also carries each
/// member's survival projection over `Bot.Timeline.HorizonMs`.
///
/// A list is built on the thread of the map its members stand on (it reads that map's units only), so a party
/// that spans maps has one list per map. A built list is immutable and shared through a `shared_ptr`; the
/// cache itself is guarded by one mutex, which is all a reader on another map's thread (or the GM command)
/// ever takes.
class TC_GAME_API BotTimeline
{
public:
    static BotTimeline* instance();

    BotTimeline(BotTimeline const&) = delete;
    BotTimeline& operator=(BotTimeline const&) = delete;

    /// Read the `Bot.Timeline.*` keys (boot).
    void Load();
    bool IsEnabled() const { return _enable; }
    bool PeriodicCounting() const { return _periodic; }
    uint32 RefreshMs() const { return _refreshMs; }
    uint32 HorizonMs() const { return _horizonMs; }
    uint32 HealWindowMs() const { return _healWindowMs; }
    uint32 DeadlyFloorPct() const { return _deadlyFloorPct; }
    bool KickAssign() const { return _enable && _kickAssign; }
    float KickStepInYards() const { return _kickStepInYards; }

    enum class Shape : uint8 { Single, MultiHit, Periodic, Area };
    static char const* ShapeName(Shape shape);

    /// One entry's damage on one member.
    struct Target
    {
        ObjectGuid Member;
        std::string Name;
        float Share = 0.0f;             // the victim classifier's share (1 = the member is hit in full)
        uint32 SplitOver = 1;           // a random pick: the members the damage is split over
        uint32 ImpactMs = 0;            // ms from the list's build to the first hit on the member
        uint32 TickStartMs = 0;         // ms from the build to the first periodic tick (the impact plus a periodic-only cast's first period)
        float HitDamage = 0.0f;         // the direct hit, share/chance/halving applied (item 995's term)
        float Total = 0.0f;             // the cast's whole damage on the member (periodic ticks and triggered hits included)
        float Hits = 1.0f;              // hits per cast
        uint32 DurationMs = 0;          // from the first hit to the end of the last tick's period
        bool Halved = false;            // a party interrupt is ready for it
        bool Learned = false;           // HitDamage is the learned per-hit average
        bool LearnedCast = false;       // Total is the learned per-cast average
        bool Deadly = false;            // this entry's damage takes the member's projection below the floor
        bool DeadlyIfUnkicked = false;  // the same walked with the entry's full, unhalved damage
    };

    struct Entry
    {
        ObjectGuid Caster;
        uint32 CasterEntry = 0;
        std::string CasterName;
        uint32 SpellId = 0;             // 0 = a melee swing stream
        std::string SpellName;
        char const* Source = "";        // cast_bar | update_ic | health_pct | boss_event | melee
        uint32 EventId = 0;
        int32 TargetKind = 4;           // item 995's PredictTarget
        float MaxDist = 0.0f;
        float HpPct = 0.0f;             // HEALTH_PCT: the caster's health
        uint32 BandPct = 0;
        float DrainPctPerSec = 0.0f;
        uint32 Chance = 100;
        uint32 DueMs = 0;               // to the cast's start (a swing: to the next swing)
        uint32 LandMs = 0;              // to the cast's end (a cast bar: its remaining time)
        Shape Shape = Shape::Single;
        bool Interruptible = false;
        bool Channeled = false;
        bool Deadly = false;
        bool DeadlyIfUnkicked = false;  // some member is deadly when this cast is not kicked (its damage unhalved)
        bool InRange = true;            // a melee stream: the victim is inside the attacker's reach
        uint32 PeriodMs = 0;            // a periodic effect's tick period
        uint32 IntervalMs = 0;          // a melee stream: the attack time
        std::vector<Target> Targets;
    };

    /// One piece of the healing a member is projected to receive.
    struct HealPart
    {
        char const* Kind = "";          // cast | hot | shield | measured
        std::string Healer;
        uint32 SpellId = 0;             // 0 for measured
        std::string SpellName;
        float Amount = 0.0f;            // the whole amount of the part (a hot: every tick inside the horizon; measured: the window's total)
        uint32 AtMs = 0;                // when it lands (a hot: the first tick; measured: the window length)
        uint32 Ticks = 1;
    };

    struct Member
    {
        ObjectGuid Guid;
        std::string Name;
        uint64 Health = 0;
        uint64 MaxHealth = 1;
        float DamageWithinHorizon = 0.0f;
        float Healing = 0.0f;           // the healing (and shield) amounts the parts add up to
        float ProjectionPct = 0.0f;     // % of max health: now - damage + healing, below 0 shown as is
        float LowestPct = 0.0f;         // the lowest point of the path
        std::string HealSource;           // the kinds present: cast, hot, shield, measured, or none
        std::vector<HealPart> Parts;
        uint32 Healers = 0;             // healers that count (cast or measured)
        bool Deadly = false;
        std::vector<uint32> Drivers;    // the entry indexes that cross the floor
    };

    struct List
    {
        ObjectGuid Key;                 // the group, or the solo player
        uint32 MapId = 0;
        uint64 MapKey = 0;
        uint32 InstanceId = 0;
        uint32 BuiltMs = 0;
        uint32 HorizonMs = 0;           // the farthest hit the list holds
        std::vector<Entry> Entries;
        std::vector<Member> Members;
    };
    using ListPtr = std::shared_ptr<List const>;

    /// The fresh list of (\a key, \a map), or null when there is none or it is older than the refresh period.
    ListPtr Fresh(ObjectGuid key, uint64 mapKey, uint32 nowMs) const;
    /// Store a built list; emits the entry added/removed and deadly events and counts the rebuild.
    void Publish(ListPtr list);
    /// Every list cached for \a key (the GM command).
    std::vector<ListPtr> ListsFor(ObjectGuid key) const;
    /// One Server.log line for \a lists.
    std::string Describe(std::vector<ListPtr> const& lists, uint32 nowMs) const;
    /// End the fights that have gone quiet and emit their summary (world thread, once a second).
    void Sweep(uint32 nowMs);

    /// A healer's effective heal on a target (overheal excluded).
    void OnHealDone(ObjectGuid healer, ObjectGuid target, uint64 amount, uint32 spellId);
    /// The healing \a healer did \a target within the last \a windowMs.
    bool MeasuredHealing(ObjectGuid healer, ObjectGuid target, uint32 nowMs, uint32 windowMs, uint64& amount) const;
    /// The parts text of a member (healer, spell, amount, time of each).
    static std::string PartsText(Member const& member);

    /// The rebuild count of every fight, for `Combat.timeline.summary` (test reads).
    static std::string EntryText(Entry const& entry);

private:
    BotTimeline() = default;

    struct Fight
    {
        bool Active = false;
        uint32 StartMs = 0;
        uint32 LastLiveMs = 0;
        uint32 Rebuilds = 0;
        uint32 Entries = 0;             // entries added over the fight
        uint32 MaxEntries = 0;
        uint32 DeadlyEvents = 0;
        std::unordered_map<ObjectGuid, uint32> DeadlyEmitMs;
        ListPtr Last;
    };
    using CacheKey = std::pair<ObjectGuid, uint64>;

    void EmitSummary(CacheKey const& key, Fight const& fight);

    bool _enable = true;
    bool _periodic = true;
    uint32 _refreshMs = 200;
    uint32 _horizonMs = 6000;
    uint32 _healWindowMs = 5000;
    uint32 _deadlyFloorPct = 10;
    bool _kickAssign = true;
    float _kickStepInYards = 10.0f;

    mutable std::mutex _lock;
    std::map<CacheKey, Fight> _fights;
    struct HealEvent { uint32 Ms; uint64 Amount; };
    std::map<std::pair<ObjectGuid, ObjectGuid>, std::vector<HealEvent>> _heals;
};

#define sBotTimeline BotTimeline::instance()

#endif
