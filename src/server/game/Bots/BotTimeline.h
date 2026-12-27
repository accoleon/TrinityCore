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

#include "BotHealProjectMath.h"
#include "BotTakenCurve.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

template <class Board>
class BotBoardRef;

/// The party enemy ability timeline - one list per party (a solo bot is its own party) and map,
/// built at most every `Bot.Timeline.RefreshMs` by the first reader and shared by every gate, projection and
/// log line until it is stale. Each entry is one enemy ability the party will take: a cast bar in progress, a
/// cast a SmartAI timer or a boss script will start, or a melee swing stream. The list also carries each
/// member's survival projection over `Bot.Timeline.HorizonMs`.
///
/// A list is built on the thread of the map its members stand on (it reads that map's units only), so a party
/// that spans maps has one list per map. A built list is immutable and shared through a `shared_ptr`; the
/// cache and the claims are a `Board`: the instance controller's copy for an instance map that has one, the
/// process-wide copy (guarded by `_lock`) for every other map (`BotInstanceController` states the rule and the lock
/// order). The heal log, the follow-up watches and the throttles stay process-wide under `_lock`, a leaf taken after a
/// controller.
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
    /// One key per consumer of the projection (0 = the consumer's gates read false).
    bool ExternalReserve() const { return _enable && _externalReserve; }
    bool PredictedDefensive() const { return _enable && _predictedDefensive; }
    bool GroupCooldown() const { return _enable && _groupCooldown; }
    uint32 GroupCooldownMembers() const { return _groupCooldownMembers; }

    enum class Shape : uint8 { Single, MultiHit, Periodic, Area };
    static char const* ShapeName(Shape shape);

    /// The source of the strikes a creature makes on the whole party for as long as it lives.
    static constexpr char const* BURN_SOURCE = "burn";
    /// The source of an entry that is a spell on its way to a member: its cast is over.
    static constexpr char const* FLYING_SOURCE = "flying";

    /// One entry's damage on one member.
    struct Target
    {
        ObjectGuid Member;
        std::string Name;
        float Share = 0.0f;             // the victim classifier's share (1 = the member is hit in full)
        uint32 SplitOver = 1;           // a random pick: the members the damage is split over
        uint32 ImpactMs = 0;            // ms from the list's build to the first hit on the member
        uint32 TickStartMs = 0;         // ms from the build to the first periodic tick (the impact plus a periodic-only cast's first period)
        uint32 LaunchMs = 0;            // ms from the build to the cast's end, when its hit takes the member's reductions (a swing: to it)
        float HitDamage = 0.0f;         // the direct hit, share/chance/halving applied (term), with the member's reductions at LaunchMs
        float HitUnreduced = 0.0f;      // the same before the member's passing damage taken auras (`BotTakenRule`)
        float Total = 0.0f;             // the cast's whole damage on the member (periodic ticks and triggered hits included)
        float TotalUnreduced = 0.0f;    // the same before the member's passing damage taken auras
        BotTakenCurve Taken;            // the share those auras leave of the cast's hits, from the build on
        float StrikeUnreduced = 0.0f;   // the first hit of several when the cast strikes before it ticks (0: every hit is the same)
        float Hits = 1.0f;              // hits per cast
        uint32 DurationMs = 0;          // from the first hit to the end of the last tick's period
        float LandedShare = 1.0f;       // a melee stream: the share of its swings that land on the member, counted in HitUnreduced ...
        uint32 HelplessFromMs = 0;      // ... and the time from the build on in which the member can avoid none of them: from
        uint32 HelplessMs = 0;          // ... until (0: it can)
        bool Halved = false;            // a party interrupt is ready for it
        bool Learned = false;           // HitDamage is the learned per-hit average
        bool LearnedCast = false;       // Total is the learned per-cast average
        bool Deadly = false;            // this entry's damage takes the member's projection below the floor
        bool DeadlyIfUnkicked = false;  // the same walked with the entry's full, unhalved damage
        bool OnAura = false;            // a channel in progress whose ticks are already the member's aura (counted from the aura)
        uint32 LeaveMs = 0;             // ms the member needs to walk out of the cast's cone; 0: no cone, or it cannot walk

        /// A melee stream's swing \a ms after the build.
        float SwingAt(uint32 ms) const { return HitUnreduced * BotHealProjectMath::SwingShare(LandedShare, HelplessFromMs, HelplessMs, ms) * Taken.At(ms); }
        /// The mean of \a count swings, the first \a firstMs after the build and one each \a intervalMs; a broken count weighs its last by the part.
        float SwingMean(uint32 firstMs, uint32 intervalMs, float count) const
        {
            if (!HelplessMs || count <= 1.0f)
                return HelplessMs ? SwingAt(firstMs) : HitUnreduced * Taken.Mean(firstMs, intervalMs, count);
            float sum = 0.0f, left = count;
            for (uint32 at = firstMs; left > 0.0f; at += intervalMs, left -= 1.0f)
                sum += SwingAt(at) * std::min(1.0f, left);
            return sum / count;
        }
        uint32 HitCount() const { return Hits < 1.5f ? 1 : uint32(std::lround(Hits)); }
        uint32 HitIntervalMs() const { return DurationMs / HitCount(); }
        /// The \a k-th hit of the cast (`Total` is their sum), with the reductions that stand as it is taken.
        float HitAt(uint32 k) const
        {
            uint32 const hits = HitCount();
            return BotHealProjectMath::HitOfCast(TotalUnreduced, StrikeUnreduced, hits, k) * Taken.At(hits == 1 ? LaunchMs : TickStartMs + k * HitIntervalMs());
        }
        void SumHits()
        {
            Total = 0.0f;
            for (uint32 k = 0; k < HitCount(); ++k)
                Total += HitAt(k);
        }
    };

    struct Entry
    {
        ObjectGuid Caster;
        uint32 CasterEntry = 0;
        std::string CasterName;
        uint32 SpellId = 0;             // 0 = a melee swing stream
        std::string SpellName;
        char const* Source = "";        // cast_bar | update_ic | health_pct | boss_event | carried | stuck | burn | flying | melee
        uint32 EventId = 0;
        int32 TargetKind = 4;           // PredictTarget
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
        uint32 ArriveMs = 0;            // a melee stream out of reach: ms from the build until the attacker reaches its victim
                                        // (`BotHealProjectMath::ArrivalMs`, the victim's walk to a gather's stand included)
        bool Boss = false;              // the caster is a dungeon or world boss (its abilities are timeline abilities)
        uint8 KickRank = 0;             // the kick danger rank (1 deadly .. 5 the rest) of an interruptible entry, 0 = not ranked
        std::string KickReason;         // why that rank
        uint32 PeriodMs = 0;            // a periodic effect's tick period
        uint32 IntervalMs = 0;          // a melee stream, a creature that burns the party: the time between two strikes
        uint32 EndMs = UINT32_MAX;      // ... when its creature is projected dead, ms from the build
        uint32 SchoolMask = 127;        // the schools of its hits (a periodic trigger's: the triggered hit's)
        bool Pierces = false;           // its hits ignore immunities (SPELL_ATTR0_NO_IMMUNITIES)
        bool AreaHit = false;           // its hits are lowered by area damage avoidance (Feint); a leech cast at each member is not
        ObjectGuid Bearer;              // a circle a member carries: who
        std::vector<Target> Targets;

        bool Burns() const { return std::string_view(Source) == BURN_SOURCE; }
        bool Flies() const { return std::string_view(Source) == FLYING_SOURCE; }
        /// Of \a windowMs from \a ageMs after the build on, the part before a melee stream's creature is dead.
        uint32 SwingWindowMs(uint32 ageMs, uint32 windowMs) const { return EndMs == UINT32_MAX ? windowMs : std::min(windowMs, EndMs > ageMs ? EndMs - ageMs : 0u); }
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

    /// One damage (0), heal (1) or shield (2) landing on a member, \a Ms after the list's build; damage names its
    /// entry and target so a reader can walk the path again with a live kick assignment or party claim.
    /// \a Schools: those of an aura's tick, which has no entry (0: not known).
    struct PathEvent { uint32 Ms; int32 Kind; float Amount; int32 Entry; uint32 TargetIndex; uint32 Schools = 0; };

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
        std::vector<PathEvent> Events;  // the path in time order
        uint32 HelplessFromMs = 0;      // a stun under way or about to land for sure holds the member from here
        uint32 HelplessMs = 0;          // ... until here (0: none)
        std::vector<uint32> Passing;    // the spells of the damage taken auras the path's amounts count already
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

    /// A party external (Pain Suppression, Ironbark, Life Cocoon, ...) claimed for one predicted hit,
    /// keyed by (caster guid, spell, target). The effect is read from the external's SpellInfo when it is cast.
    struct ExternalClaim
    {
        uint64 Id = 0;
        ObjectGuid Party;
        uint64 MapKey = 0;
        ObjectGuid Caster;              // the driver entry's caster
        uint32 CasterEntry = 0;
        uint32 Spell = 0;               // the driver entry's spell
        std::string DriverText;
        ObjectGuid Target;
        std::string TargetName;
        ObjectGuid Healer;
        std::string HealerName;
        uint32 ExternalSpell = 0;
        std::string ExternalName;
        uint32 TakenMs = 0;
        uint32 ReleaseMs = 0;           // the hit's landing plus a margin
        uint32 EffectEndMs = 0;         // absolute: the external's aura ends
        float ReducePct = 0.0f;         // damage taken of every school reduced by (0..1)
        float ReducePhysicalPct = 0.0f; // of physical damage only
        float ReduceMagicPct = 0.0f;    // of the magic schools only
        float ResistMagicPct = 0.0f;    // of the magic schools, by a chance to resist
        float ReduceAreaPct = 0.0f;     // of an area hit
        float AvoidMeleePct = 0.0f;     // of the melee swings avoided (a dodge or parry chance)
        float SplitPct = 0.0f;          // damage redirected to the caster (0..1)
        float Absorb = 0.0f;            // absorb amount
        bool Immunity = false;          // the reductions of its schools come from an immunity: a hit that ignores immunities passes
        bool FullHeal = false;          // the cast heals the member to full (weighed before the cast only, never a claim that stands)
        float RescuePct = 0.0f;         // a death is turned into this share of the maximum health (0..1)

        std::vector<uint32> Auras;      // the spells whose auras reduce the damage taken

        /// Whether the protection's auras stood on the member as the list was built: its amounts count their reductions.
        bool CountedIn(Member const& member) const;
        /// The share (0..1) of a hit of \a entry the protection takes away; a null entry (an aura's tick with no entry)
        /// counts the reduction of every school and that of the tick's \a schools (0: not known). \a counted: the hit's amount has the damage taken auras off already, so
        /// only the resisted, avoided and redirected parts are left. A hit that flies has taken its reductions as it left: of those begun
        /// after that an immunity alone counts.
        float ReductionOf(Entry const* entry, bool counted = false, uint32 schools = 0) const;
    };
    /// One group cooldown claimed for a window.
    struct GroupClaim
    {
        ObjectGuid Party;
        uint64 MapKey = 0;
        ObjectGuid Healer;
        std::string HealerName;
        uint32 Spell = 0;
        uint32 TakenMs = 0;
        uint32 ExpireMs = 0;
    };

    /// A member's survival projection as a consumer of externals and defensives reads it: a kickable cast counts 0 while it
    /// holds an open kick assignment (\a kicked), full damage otherwise; the claimed externals' effects are walked in.
    struct View
    {
        bool Present = false;
        bool Deadly = false;            // deadly with no external claim counted
        bool DeadlyClaimed = false;     // deadly after the claimed externals
        bool DeadlyStaying = false;     // the same without the cones the member still has the time to walk out of
        float StayingLowestPct = 0.0f;  // ... with its lowest health, the entry that crosses the floor then and whether that is by ability
        int32 StayingDriver = -1;
        bool StayingByAbility = false;
        uint32 StayingCrossMs = 0;      // ... and when that is, ms after the list's build
        float LowestPct = 0.0f;
        float ClaimedLowestPct = 0.0f;
        int32 Driver = -1;              // the entry that crosses the floor (no claims counted)
        bool ByAbility = false;         // the driver is a boss ability or a hit that alone crosses the floor
        bool Claimed = false;           // some external claim stands on the member
        uint32 ClaimCount = 0;
        float DriverAlonePct = 0.0f;    // the driver's whole damage on the member, % of max health
        bool DeadlyIfNoKick = false;    // deadly when no open kick assignment counts (every cast at its full damage)
        uint32 KickedEntries = 0;       // entries counted 0 for an open kick assignment whose kicker is ready and in range
    };
    View Evaluate(List const& list, uint32 memberIndex, uint32 nowMs, std::function<bool(uint32)> const& kicked,
        std::vector<ExternalClaim> const& claims) const;

    /// Milliseconds from \a nowMs to the first damage of the next ability in \a list that takes at least \a pct percent of
    /// the maximum health of two or more members other than \a tanks over its whole cast, before their passing reductions; 0 while
    /// its ticks run, -1 with none on the list (`HorizonMs` bounds how far ahead a cast is seen). Melee swings and a random
    /// pick split over the members do not count.
    static int32 PartyHitMs(List const& list, float pct, std::vector<ObjectGuid> const& tanks, uint32 nowMs);

    /// One ability of \a list that hits the party as `PartyHitMs` counts it: its first damage and the end of its last hit, ms from now.
    struct PartyHit
    {
        ObjectGuid Caster;
        uint32 SpellId = 0;
        uint32 InMs = 0;
        uint32 EndInMs = 0;
        bool Casting = false;           // its cast bar or its ticks run: it lands when it says, a cast still to begin may slide
    };
    static std::vector<PartyHit> PartyHits(List const& list, float pct, std::vector<ObjectGuid> const& tanks, uint32 nowMs);

    /// The share of the damage \a list has for the members other than \a tanks within \a withinMs that is not physical; 1 when it has none.
    static float MagicShare(List const& list, std::vector<ObjectGuid> const& tanks, uint32 withinMs, uint32 nowMs);

    /// Claims on \a member (all of the party's when empty), stale ones dropped.
    std::vector<ExternalClaim> ClaimsFor(ObjectGuid party, uint64 mapKey, ObjectGuid member, uint32 nowMs) const;
    /// False when a claim of that (caster, spell, target) already stands; a member's own defensives stand beside each other.
    bool TakeExternal(ExternalClaim claim);
    bool TakeGroup(GroupClaim claim);
    bool GroupClaimed(ObjectGuid party, uint64 mapKey, uint32 nowMs) const;
    /// First time (ms) the party has had \a count >= \a members deadly members in a row; 0 when it does not.
    uint32 NoteGroupDeadly(ObjectGuid party, uint64 mapKey, bool reached, uint32 nowMs);
    /// The time (ms) a condition named \a key has held since, 0 when it does not hold (it lapses 1.5 s after it was last on).
    uint32 NoteSince(std::string const& key, bool on, uint32 nowMs);
    /// A cast follow-up: whether the member(s) really fell below the floor or died within the horizon.
    void AddWatch(char const* kind, std::vector<std::pair<ObjectGuid, std::string>> members, std::string const& by, uint32 spell, uint32 nowMs,
        std::string const& note);
    void Observe(ObjectGuid member, float hpPct, bool alive, uint32 nowMs);
    /// Throttle for an event keyed by \a key (true when it may be emitted now).
    bool Throttle(std::string const& key, uint32 nowMs, uint32 periodMs);

    /// The fight of one (party, map): its last list and its counters for the summary.
    struct Fight
    {
        bool Active = false;
        uint32 StartMs = 0;
        uint32 LastLiveMs = 0;
        uint32 Rebuilds = 0;
        uint32 Entries = 0;             // entries added over the fight
        uint32 MaxEntries = 0;
        uint32 DeadlyEvents = 0;
        std::unordered_map<ObjectGuid, uint32> DeadlyEmitMs;   // bot-state: owner Fight
        ListPtr Last;
    };
    using CacheKey = std::pair<ObjectGuid, uint64>;

    /// The lists and claims of the parties of one instance map (a `BotInstanceController`'s copy), or of every map no
    /// controller holds (the process-wide copy, under `_lock`). `BoardOf` picks the copy by the map key's instance id.
    struct Board
    {
        std::map<CacheKey, Fight> Fights;                                // bot-state: owner Board
        std::vector<ExternalClaim> ExternalClaims;
        std::vector<GroupClaim> GroupClaims;
        std::map<std::pair<ObjectGuid, uint64>, uint32> GroupDeadlySince;   // bot-state: owner Board
        std::map<std::pair<ObjectGuid, uint64>, uint32> GroupDeadlyLastMs;  // bot-state: owner Board
    };
    /// Take the fights of a controller's board that is being dropped, so `Sweep` still closes and summarises them.
    void AdoptFights(Board& board);

private:
    BotTimeline() = default;

    /// The board of \a mapKey's instance, locked (`BotBoardRef`).
    BotBoardRef<Board> BoardOf(uint64 mapKey) const;
    /// The quiet fights of \a board summarised and reset, stale claims and idle lists dropped (`Sweep`).
    void SweepBoard(Board& board, uint32 nowMs) const;

    void EmitSummary(CacheKey const& key, Fight const& fight) const;

    bool _enable = true;
    bool _periodic = true;
    uint32 _refreshMs = 200;
    uint32 _horizonMs = 6000;
    uint32 _healWindowMs = 5000;
    uint32 _deadlyFloorPct = 10;
    bool _kickAssign = true;
    bool _externalReserve = true;
    bool _predictedDefensive = true;
    bool _groupCooldown = true;
    uint32 _groupCooldownMembers = 3;
    float _kickStepInYards = 10.0f;

    struct Watch
    {
        std::string Kind;
        std::vector<std::pair<ObjectGuid, std::string>> Members;
        std::string By;
        uint32 Spell = 0;
        uint32 StartMs = 0;
        uint32 EndMs = 0;
        float MinPct = 100.0f;
        bool Died = false;
        std::string Note;
    };
    void FinishWatches(uint32 nowMs, bool flush);

    std::atomic<uint64> _nextClaimId = 1;
    std::vector<Watch> _watches;
    std::map<std::string, uint32> _throttle;
    std::map<std::string, std::pair<uint32, uint32>> _since;   // key -> (first on, last on)
    mutable std::mutex _lock;
    /// The process-wide board (maps with no controller), under _lock.
    mutable Board _board;
    struct HealEvent { uint32 Ms; uint64 Amount; };
    std::map<std::pair<ObjectGuid, ObjectGuid>, std::vector<HealEvent>> _heals;   // bot-state: lock _lock
};

#define sBotTimeline BotTimeline::instance()

#endif
