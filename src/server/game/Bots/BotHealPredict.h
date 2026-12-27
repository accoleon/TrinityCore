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

#ifndef TRINITYCORE_BOT_HEAL_PREDICT_H
#define TRINITYCORE_BOT_HEAL_PREDICT_H

#include "BotLearnedDamage.h"
#include "BotTankRules.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <array>
#include <map>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>

class Player;
class Spell;
class SpellInfo;
class Unit;

/// The rolling damage/heal window a healer bot's projected-health pick reads
/// (`Bot.Heal.PredictMs`). Always on while the key is above 0, independent of
/// `Bot.Debug.CombatMetrics`: every hit through `Unit::DealDamage` and every heal
/// through `Unit::DealHeal` on a player is added to that player's window - ten
/// 500 ms buckets of damage taken, healing received and hit count. With the key
/// at 0 the two call sites return on one bool read and nothing is stored.
///
/// `DealDamage`/`DealHeal` run on the map worker threads, and a player's window
/// is read by the healer's rotation tick on its own map's thread, so every access
/// goes through one mutex (a write is a few integer adds).
class TC_GAME_API BotHealPredict
{
public:
    static constexpr uint32 BUCKET_MS = 500;
    static constexpr uint32 BUCKETS = 10;
    static constexpr uint32 WINDOW_MS = BUCKET_MS * BUCKETS;
    /// The period of the creature-window prune.
    static constexpr uint32 PRUNE_MS = 10000;

    static BotHealPredict* instance();

    BotHealPredict(BotHealPredict const&) = delete;
    BotHealPredict& operator=(BotHealPredict const&) = delete;

    /// Resolve `Bot.Heal.PredictMs` (called once from `BotMgr::Initialize`).
    void Load();

    /// The gate both call sites read first.
    bool IsEnabled() const { return _predictMs > 0; }
    uint32 GetPredictMs() const { return _predictMs; }

    /// Damage \a victim really took (the applied amount) and the part of the hit its absorbs took (\a absorbed: shields and
    /// a Brewmaster's Stagger). A player's window feeds the projection; a creature's (hit by a player or a player's pet) is
    /// the drain rate a SMART_EVENT_HEALTH_PCT prediction reads. \a selfTick: the victim's own periodic damage (Stagger's
    /// ticks), counted in the damage rate and left out of the health share (it is the deferred part of earlier hits).
    /// \a physical: a physical hit (melee, a physical spell); the share is kept per school kind (physical, other), since a
    /// Brewmaster's Stagger takes more of a physical hit than of a magic one.
    void OnDamage(Unit const* victim, uint64 damage, uint64 absorbed = 0, bool selfTick = false, bool physical = true);
    /// Healing \a target really received (the effective gain, overheal excluded).
    /// \a record: a heal from the damage the target took, which uses that record up (`BotTankTools::RECORD_HEAL`).
    void OnHeal(Unit const* target, uint64 heal, bool own = false, bool record = false);
    /// A heal of \a player on itself, overheal included: it belongs to the cast it began within (`BotTankRules::OwnHeals`),
    /// a later one of the cast's own \a spell (a heal over time) to the last cast of it.
    void OnOwnHeal(Player const* player, uint64 amount, uint32 spell);
    /// The heals \a guid's casts gave it.
    std::vector<BotTankRules::OwnHeals::Row> OwnHealsOf(ObjectGuid guid);
    /// Drop \a guid's window (logout: the HealPredict entry of BotMgr::LogoutBot's teardown list).
    void Forget(ObjectGuid guid);
    /// How many teardown-tagged members still hold \a guid (`_entries`); \a kept receives the
    /// kept-tagged ones (none). Under `_lock`.
    std::size_t CountBotState(ObjectGuid guid, std::size_t& kept) const;

    /// One player's window now: the sums over the buckets still inside the last
    /// 5 s, and the time the window actually covers (from its first event, at most
    /// 5 s). All zero when the player has had no event for 5 s.
    struct Window
    {
        uint64 Damage = 0;
        uint64 Heal = 0;
        uint64 OwnHeal = 0;         // the part of Heal the player gave itself
        uint64 RecordHeal = 0;      // the part of OwnHeal that came from a record of damage taken
        uint32 Hits = 0;
        uint32 CoveredMs = 0;
        /// The window starts at its first event (it is younger than 5 s), and that
        /// event's own amounts. A rate over the covered time excludes them: the first hit opens
        /// the window, so one hit a moment ago is no rate at all.
        bool FromFirstEvent = false;
        uint64 FirstDamage = 0;
        uint64 FirstHeal = 0;
        uint64 FirstOwnHeal = 0;
        uint64 FirstRecordHeal = 0;
        /// The health share's two sums (`BotHealProjectMath::HealthShare`): the damage applied from hits other than the
        /// member's own periodic damage, and the absorbed part of those hits; per school kind (`SHARE_PHYSICAL`,
        /// `SHARE_OTHER`) over the window, and over the member's longer history (`ShareLong*`: sums decayed with a
        /// `SHARE_LONG_MS` time constant, kept when the window starts over), read when the window holds too little.
        std::array<uint64, 2> ShareApplied = { };
        std::array<uint64, 2> Absorbed = { };
        std::array<double, 2> ShareLongApplied = { };
        std::array<double, 2> ShareLongAbsorbed = { };
    };
    static constexpr uint8 SHARE_PHYSICAL = 0;
    static constexpr uint8 SHARE_OTHER = 1;
    static constexpr uint32 SHARE_LONG_MS = 20000;
    static constexpr uint32 FORECAST_SCORE_MS = 20000;
    static constexpr uint32 SCORED_KEEP_MS = 25000;
    /// The window of the player \a guid.
    Window Read(ObjectGuid guid) const;
    /// The window of \a unit. Copies of an instance hold creatures of the same guid: a creature's window is its own copy's.
    Window Read(Unit const* unit) const;

    // --- predicted enemy casts -------------------------------------------------------

    /// `Bot.Heal.IncomingPredict`: the projection's predicted-cast term (SmartAI timers), the
    /// learned damage store and the `target_incoming_pct` gate. 0 = the base projection.
    bool IsIncomingEnabled() const { return IsEnabled() && _incoming; }
    /// The lead time (ms) of one heal action type (`Bot.Heal.LeadMs.Absorb|External|Heal`).
    enum class Lead : uint8 { Absorb = 0, External = 1, Heal = 2 };
    uint32 GetLeadMs(Lead lead) const { return _leadMs[uint8(lead)]; }

    /// A spell whose script draws its target anew: a member other than the caster's victim while one stands within \a rangeYd. Its AI names the
    /// victim, so the projection reads the draw here. Noted as the scripts load, read-only afterwards.
    void NoteDrawsOther(uint32 spellId, float rangeYd) { _drawsOther[spellId] = rangeYd; }
    float const* DrawsOther(uint32 spellId) const
    {
        auto const itr = _drawsOther.find(spellId);
        return itr != _drawsOther.end() ? &itr->second : nullptr;
    }

    /// One direct spell hit of a creature on a player through `Unit::DealDamage`: \a amount is the
    /// damage after armor/resist and before absorbs (what a shield has to soak), keyed by the
    /// creature's entry, the spell and the map difficulty. Every learned amount is kept without the keystone's damage factor
    /// (`BotLearnedDamage`), and a reader names the factor of the caster it asks for (`ChallengeModeRun::GetDamageFactor`). A
    /// dead creature's hit in a keystone is not learned: death took its Challenger's Might, so the hit's factor is unknown.
    /// It is kept too as it is before the victim's passing damage taken auras (`BotTakenRule`): a reader multiplies it by the
    /// share its member's auras leave when the hit is taken. Armor, block, Versatility and what the victim always has stay in
    /// it. A direct hit absorbed whole does not come here and an immune one is no hit: neither is learned; a tick absorbed
    /// whole is, with its amount before the absorb.
    void OnEnemySpellHit(Unit const* attacker, Unit const* victim, SpellInfo const* spell, uint64 amount);
    /// The learned average per hit and the hit count; false while the key was never seen.
    bool Learned(uint32 entry, uint32 spellId, uint8 difficulty, double factor, float& average, uint32& hits) const;
    /// What a hit of \a entry's \a spellId deals \a member over the learned average, which mixes every specialization it struck
    /// (`BotHealProjectMath::MemberMean`): 1 while it has not struck the member.
    float MemberHitShare(ObjectGuid member, uint32 entry, uint32 spellId, uint8 difficulty) const;
    /// The hardest hit of \a entry's \a spellId expected on \a member over the one it expects (`BotHealProjectMath::HardestRoll` over
    /// `MemberMean`): a factor on any reading of that.
    float HardestRollShare(ObjectGuid member, uint32 entry, uint32 spellId, uint8 difficulty) const;

    /// A creature's spell on its way to a player.
    struct Thrown
    {
        ObjectGuid Caster;
        uint32 Spell = 0;
        uint32 LandMs = 0;              // game time
        float Share = 1.0f;             // what the member's passing damage taken auras left of it: they count as it is launched
    };
    /// \a spell of \a caster left for \a member and lands in \a flightMs.
    void NoteThrown(Unit const* caster, Unit const* member, SpellInfo const* spell, uint32 flightMs);
    /// What flies at \a member now.
    std::vector<Thrown> ThrownAt(ObjectGuid member) const;
    /// A creature's damage on a player, with the aura on the player that dealt it (0: none did).
    struct Struck
    {
        uint32 Ms = 0;                  // game time
        ObjectGuid Attacker;
        uint32 Aura = 0;
        uint64 Amount = 0;
        bool Cast = false;              // a cast's own hit, neither a swing nor a tick
        uint32 Spell = 0;               // the spell that dealt it (0: a swing)
    };
    /// What struck \a member within the last \a windowMs (`STRUCK_KEEP_MS` at most).
    std::vector<Struck> StruckOf(ObjectGuid member, uint32 windowMs) const;
    static constexpr uint32 STRUCK_KEEP_MS = 5000;
    /// Every damage an engaged creature does a player through `Unit::DealDamage` (direct,
    /// periodic tick, melee), credited to its cast instance: a periodic tick to the aura's spell, a
    /// triggered spell's hit to the cast that triggered it, a melee swing to spell id 0. A cast instance
    /// (caster, spell, victim) closes when it has been idle for longer than its period and then updates
    /// the (entry, spell, difficulty) row's per-cast averages. The per-hit average of `OnEnemySpellHit`
    /// is unchanged.
    void OnEnemyDamage(Unit const* attacker, Unit const* victim, SpellInfo const* spell, int32 damageType, uint64 amount);
    /// A direct hit or a swing of a creature that the shields of a player took whole (\a absorbed): no cast instance learns it, a gather's
    /// rows of what a creature deals before the absorbs count it (`BotGatherCapacity::NoteIncoming`).
    void OnEnemyHitAbsorbed(Unit const* attacker, Unit const* victim, SpellInfo const* spell, int32 damageType, uint64 absorbed) const;
    /// The learned per-cast average for one (entry, spell, difficulty): the total damage on one victim,
    /// the hits and the duration (ms) of one cast; false while no cast instance closed.
    /// Who takes a swing: a creature's blow on one specialization is another's by armor, block and dodge, so each has a row of its own; the
    /// role's row answers until that one holds enough.
    struct SwingVictim
    {
        bool Tank = false;
        uint32 Spec = 0;
        static SwingVictim Of(Player const* player);
        uint32 RoleKey() const { return Tank ? 1 : 0; }
        uint32 SpecKey() const { return Spec > 1 ? Spec : RoleKey(); }
    };
    /// One creature melee swing's outcome on a player (`Unit::AttackerStateUpdate`): landed = hit,
    /// crit, glancing, crushing, block; not landed = miss, dodge, parry, evade, immune. Counted per (creature
    /// entry, difficulty, victim), in memory.
    void OnEnemySwing(Unit const* attacker, Unit const* victim, int32 hitOutcome);
    /// The average landed swing for the key as the victim took it (`OnEnemyDamage`'s melee hits: after armor, block and crit,
    /// before the victim's passing damage taken auras and absorbs); false until 10 such hits.
    bool LandedSwingDamage(uint32 entry, uint8 difficulty, SwingVictim victim, double factor, float& average) const;
    /// What a forecast scores: the member's own periodic damage (a Brewmaster's Stagger ticks), or the hits it takes
    /// (the health applied by every other damage).
    enum class Scored : uint8 { Own = 0, Hits = 1 };
    /// A projection of \a guid's \a kind of damage over \a lookAheadMs from now (\a amount, health points), kept to be scored
    /// against the damage that lands (one per 250 ms at most).
    void NoteForecast(ObjectGuid guid, Scored kind, uint32 lookAheadMs, float amount);
    /// The damage of \a kind that landed over the forecasts' look-aheads, over the forecasts' amounts, for the forecasts that
    /// ended in the last `FORECAST_SCORE_MS`; false with fewer than 4 scored forecasts. For the Stagger ticks: Purifying Brew
    /// whenever a charge is back, brew cooldown reduction and Quick Sip shrink the pool, new hits grow it; for the hits: the
    /// creatures that turn away, die, are stopped or do not arrive.
    bool ForecastScale(ObjectGuid guid, Scored kind, float& scale) const;
    /// The learned share of swings that land for the key; 1.0 until >= 10 swings were seen.
    float LandedShare(uint32 entry, uint8 difficulty, SwingVictim victim) const;
    bool LearnedCast(uint32 entry, uint32 spellId, uint8 difficulty, double factor, float& total, float& hits, float& durationMs,
        uint32& casts) const;
    /// The spell a tick of the periodic dummy aura \a aura strikes its bearer with: its script casts it, so no data names it. Known
    /// from the first tick that struck a bearer since the server started, else 0.
    uint32 DummyTickSpell(uint32 aura) const;
    /// The spell whose hits deal the most damage of the learned cast, and whether they are periodic ticks; false when no cast
    /// closed since the server started (the spell is not stored).
    bool LearnedCastHit(uint32 entry, uint32 spellId, uint8 difficulty, uint32& hitSpell, bool& periodic) const;
    /// A creature's cast starting (`Spell::cast`): remembers the cast's root spell so a spell it triggers
    /// is credited to it, and when the creature last cast that spell.
    void NoteCast(Spell const* spell);
    /// A dungeon creature began a cast with a cast bar (`enemy_cast_begin`): with `enemy_cast` (went off) and the kicks and stops,
    /// the casts cut by the caster's death or another hold.
    void NoteCastBegin(Spell const* spell);
    /// ... and that cast ended before it went off (`enemy_cast_end`): how much of it was left, who interrupted it, and whether its caster
    /// was held or dead.
    static void NoteCastCut(Spell const* spell, ObjectGuid by);
    /// A creature's heal (`Unit::HealBySpell`) in a dungeon: one `Combat|timeline|enemy_heal` event.
    static void NoteEnemyHeal(Unit const* healer, Unit const* target, SpellInfo const* spell, uint32 heal, uint32 gain);
    /// Game time (ms) of \a caster's last `Spell::cast` of \a spellId within the last 10 minutes; 0 when none. Keyed by the
    /// caster's instance too: a creature's guid repeats in every copy of its instance.
    uint32 LastCastMs(WorldObject const* caster, uint32 spellId) const;
    /// The spell whose hit is being dealt on this thread (`Spell::DoDamageAndTriggers`), null outside it.
    static void SetHitSpell(Spell const* spell);
    /// Close the cast instances that have been idle (world thread, once a second).
    void SweepCasts();
    /// Read `characters.bot_enemy_spell_damage` (boot).
    void LoadLearned();
    /// Write every changed row (periodic from `BotMgr::Update`, and at shutdown with \a direct).
    void FlushLearned(bool direct);
    /// `characters.bot_boss_event_cast`, the spells a BossAI/WorldBossAI script casts at one of its
    /// EventMap event ids. `TargetKind` is the table's enum in its order.
    enum class BossTarget : uint8 { Victim = 0, Random, Aoe, Self, SpellInfo, Other };
    /// One row: the spell, its cast call (\a Site, numbered in source order within the event; the alternative
    /// spells of one call - a ternary, a difficulty or random pick - share it and only one of them is cast)
    /// and how that call picks its target.
    struct BossCast
    {
        uint32 SpellId;
        uint8 Site;
        BossTarget Target;
    };
    /// Read the table (boot); logs the row count.
    void LoadBossEvents();
    /// The casts of \a scriptName's event \a eventId; null when the script or the event has none.
    std::vector<BossCast> const* BossEventCasts(std::string const& scriptName, uint32 eventId) const;
    /// How \a scriptName's event casts pick the target of \a spellId (its first row); false when no row has it.
    bool BossSpellTarget(std::string const& scriptName, uint32 spellId, BossTarget& target) const;
    /// The periodic flush clock (`BotMgr::Update`, world thread).
    void Update(uint32 diff);

private:
    BotHealPredict() = default;

    struct Entry
    {
        std::array<uint32, BUCKETS> Slot = { };
        std::array<uint64, BUCKETS> Damage = { };
        std::array<uint64, BUCKETS> Heal = { };
        std::array<uint64, BUCKETS> OwnHeal = { };
        std::array<uint64, BUCKETS> RecordHeal = { };
        std::array<uint32, BUCKETS> Hits = { };
        std::array<std::array<uint64, 2>, BUCKETS> ShareApplied = { };
        std::array<std::array<uint64, 2>, BUCKETS> Absorbed = { };
        std::array<double, 2> ShareLongApplied = { };
        std::array<double, 2> ShareLongAbsorbed = { };
        uint32 ShareLongMs = 0;
        struct Forecast
        {
            uint32 AtMs;
            uint32 LookAheadMs;
            float Amount;
        };
        // per `Scored` kind: the damage that landed (ms, amount) and the forecasts, `SCORED_KEEP_MS`
        std::array<std::vector<std::pair<uint32, uint64>>, 2> Landed;
        std::array<std::vector<Forecast>, 2> Forecasts;
        uint32 FirstMs = 0;
        uint32 LastMs = 0;
        uint64 FirstDamage = 0;
        uint64 FirstHeal = 0;
        uint64 FirstOwnHeal = 0;
        uint64 FirstRecordHeal = 0;
        BotTankRules::OwnHeals OwnCasts;
    };

    void Add(Unit const* unit, uint64 damage, uint64 heal, uint64 shareApplied = 0, uint64 absorbed = 0, uint8 shareKind = SHARE_PHYSICAL,
        bool ownHeal = false, bool recordHeal = false);

    static Window ReadEntry(Entry const& entry);

    uint32 _predictMs = 0;
    mutable std::mutex _lock;
    std::unordered_map<ObjectGuid, Entry> _entries;   // the players' windows; bot-state: teardown BotHealPredict::Forget
    std::map<std::pair<uint32, ObjectGuid>, Entry> _creatureEntries;   // (instance id, creature); idle ones erased by Update; under _lock
    // Both under `_lock`. What each player was last dealt per creature entry and spell, at a damage factor of 1 and before its passing damage taken auras.
    std::unordered_map<ObjectGuid, std::map<std::pair<uint32, uint32>, std::vector<float>>> _ownHits;   // bot-state: teardown BotHealPredict::Forget
    std::unordered_map<ObjectGuid, std::vector<Thrown>> _thrown;    // bot-state: teardown BotHealPredict::Forget
    std::unordered_map<ObjectGuid, std::vector<Struck>> _struck;    // bot-state: teardown BotHealPredict::Forget

    // The learned store. Written from the map threads (`DealDamage`), read by every
    // healer's rotation tick and flushed from the world thread: one shared_mutex, a write holds
    // it for a few arithmetic operations, a read for one map lookup.
    struct LearnedRow
    {
        BotLearnedDamage Average;
        uint32 Hits = 0;
        bool Dirty = false;
        // The per-cast averages (moving average over the last 20 casts).
        BotLearnedDamage CastDamage;
        double CastHits = 0.0;
        double CastMs = 0.0;
        uint32 Casts = 0;
        // The last cast's hardest hit.
        uint32 HitSpell = 0;
        bool HitPeriodic = false;
    };
    struct CastInstance
    {
        uint32 Entry = 0;
        uint64 CasterGuid = 0;
        uint64 VictimGuid = 0;
        uint32 SpellId = 0;
        uint8 Difficulty = 0;
        uint32 FirstMs = 0;
        uint32 LastMs = 0;
        uint32 PeriodMs = 0;
        uint32 IdleMs = 0;
        uint32 Hits = 0;
        uint64 Damage = 0;              // as dealt
        double Unreduced = 0.0;         // before the victim's passing damage taken auras
        BotLearnedDamage Learned;
        uint32 HitSpell = 0;            // the hardest hit's
        bool HitPeriodic = false;
        double HardestHit = 0.0;
    };
    using InstanceKey = std::tuple<ObjectGuid, uint32, ObjectGuid>;
    void CloseInstance(CastInstance const& instance);
    uint32 RootOf(Spell const* spell) const;
    void NoteGatherIncoming(Unit const* attacker, Unit const* victim, SpellInfo const* spell, int32 damageType, uint64 amount) const;
    mutable std::mutex _rootLock;
    // bot-state: lock _rootLock
    std::unordered_map<ObjectGuid, std::pair<uint32, uint32>> _roots;   // cast id -> (root spell, ms)
    // bot-state: lock _rootLock
    std::map<std::tuple<ObjectGuid, uint32, uint32>, uint32> _lastCasts; // (caster, instance id, spell) -> ms of its last cast
    // bot-state: lock _learnedLock
    std::map<InstanceKey, CastInstance> _instances;                     // under _learnedLock
    using LearnedKey = std::tuple<uint32, uint32, uint8>;
    bool _incoming = true;
    std::array<uint32, 3> _leadMs = { 2500, 4000, 2000 };
    uint32 _flushTimer = 0;
    uint32 _pruneTimer = 0;
    uint32 _sweepTimer = 0;
    mutable std::shared_mutex _learnedLock;
    mutable std::mutex _swingLock;
    struct SwingRow
    {
        uint32 Landed = 0;
        uint32 Total = 0;
        uint32 DamageHits = 0;
        double Damage = 0.0;            // at a damage factor of 1, before the victim's passing damage taken auras
    };
    void NoteSwingDamage(Unit const* attacker, Unit const* victim, double damage) const;
    /// The row of \a victim's specialization that holds enough of \a count, else its role's; null with neither. Under _swingLock.
    SwingRow const* SwingRowOf(uint32 entry, uint8 difficulty, SwingVictim victim, uint32 SwingRow::* count) const;
    mutable std::map<std::tuple<uint32, uint8, uint32>, SwingRow> _swings;     // by `SwingVictim` key; under _swingLock
    std::map<LearnedKey, LearnedRow> _learned;
    void NoteDummyTick(Unit const* attacker, Unit const* victim, SpellInfo const* hit);
    void NoteStruck(Unit const* attacker, Unit const* victim, SpellInfo const* spell, int32 damageType, uint64 amount);
    std::unordered_map<uint32, uint32> _dummyTicks;                // aura -> the spell its ticks strike with; under _learnedLock

    // Written at boot, read by the rotation ticks.
    mutable std::shared_mutex _bossLock;
    std::unordered_map<std::string, std::unordered_map<uint32, std::vector<BossCast>>> _bossEvents;
    std::unordered_map<std::string, std::unordered_map<uint32, BossTarget>> _bossSpells;  // script -> spell -> target
    std::unordered_map<uint32, float> _drawsOther;
};

#define sBotHealPredict BotHealPredict::instance()

#endif
