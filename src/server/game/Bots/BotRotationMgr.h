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

#ifndef TRINITYCORE_BOT_ROTATION_MGR_H
#define TRINITYCORE_BOT_ROTATION_MGR_H

#include "BotCastTiming.h"
#include "BotRaidBuffs.h"
#include "BotRotationDsl.h"
#include "BotTimeline.h"
#include "Define.h"
#include "ObjectGuid.h"
#include "Optional.h"
#include "SharedDefines.h"
#include "Timer.h"
#include <atomic>
#include "QueryCallback.h"
#include <map>
#include <optional>
#include <memory>
#include <deque>
#include <set>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <string_view>
#include <limits>
#include <unordered_map>
#include <tuple>
#include <vector>

namespace BotBattleResPlan { struct Held; struct Snapshot; }
namespace BotBattleResRules { struct Death; }
namespace BotBurstPlan { enum class Action : uint8; }
namespace BotDefensivePlan { struct DeclaredHit; struct ThrowRisk; }
namespace BotDispelPlan { struct Attempt; }
namespace BotEnrageRules { struct DeathEnrage; struct Remover; }
namespace BotExternalPlan { struct Agent; struct Member; }
namespace BotGatherProjection { struct CastAnswer; struct EnemyCast; }
namespace BotKickPlan { struct Keep; struct Need; struct Snapshot; }
namespace BotPickUpRules { struct Loose; }
namespace BotSoakPlan { struct PartyHit; }
template <class Board> class BotBoardRef;
class BotInstanceController;
struct BotKickBoard;
class Aura;
class Creature;
class Group;
class Player;
class Spell;
class SpellInfo;

/// The core path cancelling a cast, tagged by a `BotCastCancelScope` at the two
/// paths that are not an explicit interrupt (the caster moved, a new generic cast replaced it),
/// so `BotRotationMgr::NoteSpellCancel` can name the cause. Thread-local: the tag lives only
/// for the duration of the call that cancels.
enum class BotCastCancelSite : uint8
{
    Interrupt = 0,   // Unit::InterruptSpell / InterruptNonMeleeSpells or any untagged path
    Moving    = 1,   // Spell::update: the caster moved during a cast that movement breaks
    Replaced  = 2,   // Unit::SetCurrentCastSpell: a new generic cast replaced the running one
    CastEnd   = 3,   // Spell::_cast: the cast-end CheckCast (or a later cast-end check) failed
    TargetDied = 4,  // BotRotationMgr::UpdateBot: the unit the cast is aimed at died before the cast ended
};

struct TC_GAME_API BotCastCancelScope
{
    BotCastCancelScope(BotCastCancelSite site, uint32 bySpell = 0);
    ~BotCastCancelScope();
    BotCastCancelScope(BotCastCancelScope const&) = delete;
    BotCastCancelScope& operator=(BotCastCancelScope const&) = delete;

    static BotCastCancelSite CurrentSite();
    static uint32 CurrentBySpell();

private:
    BotCastCancelSite _prevSite;
    uint32 _prevBySpell;
};

/// One spell of a spec's rotation. The rotation itself is DSL text
/// (`bot_rotation_strategies.rotation`, parsed into a `BotRotationDsl::Program`);
/// this is the *spell list* derived from it at load - the coverage every consumer asks
/// (`BotStrategy::HasSpec`) - so a per-tick path never has to walk the rules.
struct BotRotationStep
{
    uint32 SpellId = 0;
    /// Character level at which the spell becomes available (the DSL carries no
    /// per-rule level, so every rotation spell reads level 1).
    uint32 MinLevel = 1;
};

/// The **combat-policy** half of a strategy: the rules a bot
/// plays by that are not a spell in the rotation. `bot_rotation_strategies` stores
/// one row per (strategy, spec); every column but the three flags is NULL-able, and
/// NULL means "this strategy does not overrule it, take the `Bot.Assist.*` config key".
///
/// The policy is what makes the two strategies A/B-able without a second code
/// path: the rotation decides *what* to cast, this decides how the bot treats the
/// party's threat and how it behaves while it cannot reach its victim.
struct BotStrategyPolicy
{
    /// `Bot.Assist.ThreatCeiling` - the share of the threat reference's threat a
    /// damage dealer may reach on one enemy before it stops swinging.
    Optional<float> ThreatCeiling;
    /// `Bot.Assist.ThreatCeilingAoe` - the same share when several enemies of the
    /// party's fight are engaged at once.
    Optional<float> ThreatCeilingAoe;
    /// `Bot.Assist.WaitForAttack` - the grace before a follower opens on an enemy
    /// the party's reference has no threat on (the pull).
    Optional<int32> WaitForAttackMs;
    /// Whether the threat ceiling also holds the **reference itself** (the tank).
    /// Today's answer is no - the tank is the last member that may stand still -
    /// and a strategy that wanted a symmetric discipline says so here.
    bool HoldTankSwing = false;
    /// Whether the rotation is evaluated while the bot is **out of melee range** of
    /// its victim. Off is today's rule for a tank - its whole rotation is skipped
    /// out of reach, so the ranged/gap-closing steps of a rotation never run.
    bool OutOfMeleeRotation = false;
};

/// One **strategy**: a named rotation per specialization plus
/// the combat-policy rules it plays by. Both halves come from SQL and are cached
/// here at startup (`BotRotationMgr::Load`); a bot is resolved to one strategy by
/// the `Bot.Rotation.Strategy` config default, overridden per bot by
/// `.bots strategy` (`character_bot_rotation.strategy`).
///
/// This is the one interface over the rotation *and* the combat policy:
/// every consumer (the per-tick rotation, the party assist's threat discipline,
/// the tank's peel) asks the manager for the bot's strategy instead of reading a
/// constant or a table of its own.
struct BotStrategy
{
    std::string Name;
    BotStrategyPolicy Policy;
    /// spec id -> the spells of its rotation under this strategy (see `BotRotationStep`), in the
    /// order the rules first cast them.
    std::map<uint32, std::vector<BotRotationStep>> StepsBySpec;
    /// The spec's rotation as **text** (`bot_rotation_strategies.rotation`), parsed
    /// once at load. It is the rotation: `StepsBySpec` is the same rotation's spell list, so a spec
    /// either appears in both or in neither (the two policy-only rows - `(name, 0)` and the empty
    /// baseline - carry a policy and no rotation, and appear in neither).
    std::map<uint32, BotRotationDsl::Program> DslBySpec;
    /// spec id -> the row's `posture` column (true = fights at range, false = in melee); a spec
    /// without the directive has no entry (the engine's class/spec posture,
    /// `BotAI::ResolveCombatPosture`).
    std::map<uint32, bool> RangedPostureBySpec;
    /// Spec id -> the spec row's `out_of_melee_rotation` column (the spec file's `out_of_melee_rotation`
    /// directive). It is the spec's answer; the policy row's `Policy.OutOfMeleeRotation` is the answer for a spec without
    /// a row (`BotRotationMgr::RunsOutOfMeleeRotation`).
    std::map<uint32, bool> OutOfMeleeRotationBySpec;
    /// Spec id -> the row's `posture_from` column, the spell the row's `posture` waits for: until the
    /// bot knows it, the row has no posture (`StrategyRangedPosture` answers none, so the bot takes its role /
    /// class posture - the party healer's spot). A spec without the directive has no entry.
    std::map<uint32, uint32> PostureFromBySpec;
    /// Spec id -> the row's `melee_while_aura` column: while the bot carries that aura it fights in the melee posture,
    /// whatever the row's `posture` (`StrategyRangedPosture`). A spec without the directive has no entry.
    std::map<uint32, uint32> MeleeWhileAuraBySpec;
    /// Spec id -> the row's `boss_melee_from` column: a healer whose row says `posture melee` keeps that posture in a boss
    /// encounter while it knows the spell (`BotAI::IsMeleeHealer`). A spec without the directive has no entry.
    std::map<uint32, uint32> BossMeleeFromBySpec;
    /// Spec id -> the row's `ready` column parsed as one rule (`when <ready> -> noop`),
    /// the `ready_for_combat` gate's condition. Every row carries one (spec 0 included).
    std::map<uint32, BotRotationDsl::Program> ReadyBySpec;

    bool HasSpec(uint32 specId) const { return StepsBySpec.find(specId) != StepsBySpec.end(); }

    /// The parsed DSL rotation for \a specId, or null when this strategy compiles none for it (a
    /// strategy's policy row, or a spec the strategy does not cover).
    BotRotationDsl::Program const* DslFor(uint32 specId) const
    {
        auto const itr = DslBySpec.find(specId);
        return itr == DslBySpec.end() ? nullptr : &itr->second;
    }
};

/// Out-of-melee accounting of one bot's current fight (at
/// namespace scope, because `Optional<>` of a nested struct with default member initializers
/// is not constructible inside the enclosing class under clang).
struct BotMeleePosture
{
    ObjectGuid Enemy;      // the victim this reading belongs to
    std::string EnemyName; // ... and its name, for the book's closing line
    uint32 LastMs = 0;     // the last tick that contributed
    uint32 CombatMs = 0;   // time spent in combat with it
    uint32 OutMs = 0;      // ... of which out of melee reach
    uint32 Closes = 0;     // times it came back into reach
    uint32 LastLogMs = 0;  // the out-of-melee relog throttle
    bool WasOut = false;   // whether the last tick was out of reach
};

/// One bot's rotation state, owned by that bot's `BotAI`
/// (`BotAI::RotationState()`), so only the map-update thread that ticks the bot
/// touches it and no lock is needed (a guid-keyed map on the `BotRotationMgr` singleton
/// would be written from every map-update thread at once). The state dies with the `BotAI` (logout), and
/// `BotRotationMgr::StopBot` resets it for a bot that is stopped while still
/// in the world - the same lifetime as the bot's AI.
///
/// The one member a *foreign* path writes is `ObservedMisses`: `NoteSpellMiss`
/// runs from the core's spell hit processing of the caster. That is the
/// caster's own map thread in every path traced (the caster's `Spell::update`
/// or its map's delayed-hit events), but the core gives no hard guarantee, so it
/// keeps a narrow, uncontended per-bot mutex.
struct BotRotationState
{
    /// One queued post-cast ground-truth check (see
    /// `BotRotationMgr::QueueCastVerification`).
    struct PendingCast
    {
        ObjectGuid Target;
        uint32 SpellId = 0;
        uint64 HealthBefore = 0;
        bool Positive = false;
        uint32 EnqueueMs = 0;         // getMSTime at the cast; the delay below is compared with
        uint32 DelayMs = 0;           // getMSTimeDiff, so the 49-day wrap cannot strand a check
        char const* Site = nullptr;   // the file:line the cast was issued from
        float CastDistance = 0.0f;    // the bot's distance to the target when it cast
        ObjectGuid CastId;            // the core's cast id of a cast-time spell (empty for an instant)
        uint32 CastMs = 0;            // the cast time the check was first scheduled with
        uint32 Deferrals = 0;         // re-reads deferred while the cast was still running
        char const* DeferredBy = nullptr; // what the last deferral waited for (cast end, missile, charge)
        int32 PowerBefore = -1;       // the bot's primary power before the cast (Runic Power x10 for a Death Knight)
        int32 SecondPowerBefore = -1; // `SecondPower` before the cast
        int64 PoolBefore = -1;        // the bot's Stagger pool before a Purifying Brew (-1: the check reads health and aura)
        /// A cast whose only effects are scripted dummies / triggers aimed at an ally (Renewing Mist 115151) is read
        /// from the aura its triggered spell applies to the target - matched by this cast id, never by health.
        ObjectGuid TriggerCastId;
        bool TriggeredAuraOnly = false;
        char const* OrderedBy = nullptr;  // the order the cast carried out (null: the rotation's own)
    };

    /// An aura a triggered spell of the bot applied (`Spell::DoSpellEffectHit` ->
    /// `BotRotationMgr::NoteTriggeredAura`), keyed by the cast id of the spell that triggered it.
    struct ObservedTriggeredAura
    {
        ObjectGuid OriginalCastId;
        ObjectGuid Target;
        uint32 AuraSpellId = 0;
        uint32 Ms = 0;
    };

    /// The core cancelled one of the bot's casts before it finished
    /// (`Spell::cancel` -> `BotRotationMgr::NoteSpellCancel`): a cast that never completed
    /// applied nothing because it never ran, which is not the silent no-op the check is for.
    struct ObservedCancel
    {
        ObjectGuid CastId;
        uint32 SpellId = 0;
        SpellCastResult Result = SPELL_CAST_OK;
        int32 LeftMs = 0;             // cast time left when the core cancelled it
        int32 CastMs = 0;             // the cast's full (possibly hasted) cast time
        uint8 Site = 0;               // BotCastCancelSite: the core path that cancelled it
        uint32 BySpell = 0;           // Replaced: the spell whose cast replaced it
        bool Moving = false;          // the caster's isMoving() at the cancel
        uint32 Ms = 0;
        bool CasterDead = false;      // the caster was already dead at the cancel (setDeathState precedes InterruptNonMeleeSpells)
    };

    /// The core's own outcome for a cast it decided to miss on
    /// one unit (`Spell::TargetInfo::PreprocessTarget` -> `BotRotationMgr::NoteSpellMiss`).
    struct ObservedMiss
    {
        ObjectGuid Target;
        uint32 SpellId = 0;
        SpellMissInfo Miss = SPELL_MISS_NONE;
        uint32 Ms = 0;                // getMSTime at the record; the window is compared with getMSTimeDiff
    };

    /// What the last heal decision the bot logged was, so the decision is logged
    /// when it *changes* rather than once per rotation tick.
    struct HealLogState
    {
        uint32 SpellId = 0;
        ObjectGuid Target;
        std::string_view Reason;    // empty while a cast was the last thing logged
    };

    /// The bot's resolved **derived** DSL spells
    /// (`BotRotationMgr::ResolveDerivedSpellId`), and the level they were computed at.
    struct DerivedSpells
    {
        uint32 Id[uint8(BotRotationDsl::DerivedSpell::Count)] = { };
        uint8 Level = 0;
        bool Scanned = false;
    };

    using MeleePosture = BotMeleePosture;

    HealLogState HealLog;                      // was `_healLog`
    std::deque<PendingCast> PendingCasts;      // was `_pendingCasts`
    DerivedSpells Derived;                     // was `_derivedSpells`
    Optional<MeleePosture> Melee;              // was `_meleePosture` (absent = no fight on the book)
    uint32 NextActionMs = 0;                   // was `_nextActionMs`
    ObjectGuid LastSwapCastId;                 // was `_lastSwapCastId`
    uint32 NextSwapMs = 0;                     // was `_nextSwapMs`
    uint8 SkipLogLevel = 0;                    // was `_skipLogLevel`
    std::set<uint32> SkipLogged;               // was `_skipLogged`
    /// The last raid-buff cast per spell (`BotRaidBuffs::RepeatWaitMs`).
    std::unordered_map<uint32, BotRaidBuffs::Repeat> RaidBuffCasts;
    /// A refused cast (bot, spell, gate) logs once per REFUSAL_LOG_BUCKET_MS bucket: a gate that holds a spell for
    /// most of a fight stays visible in the log without a line per tick. One bucket per key (bounded).
    struct RefusalLogLimiter
    {
        static constexpr uint32 REFUSAL_LOG_BUCKET_MS = 5000;
        std::unordered_map<uint64, uint32> Bucket;
        bool Due(uint64 key)
        {
            uint32 const bucket = getMSTime() / REFUSAL_LOG_BUCKET_MS + 1;
            uint32& stored = Bucket[key];
            if (stored == bucket)
                return false;
            stored = bucket;
            return true;
        }
        void clear() { Bucket.clear(); }
    };
    RefusalLogLimiter RefusalLogged;
    /// The last look at the strikes on the party ahead (`BotRotationMgr::PartyStrikeInMs`), game time.
    uint32 StrikeLookMs = 0;
    uint32 StrikeWithinMs = 0;
    uint32 StrikeAtMs = 0;
    bool StrikeAhead = false;
    std::string StrikeHeals;            // the healer's heals with a cooldown at that look, `spell:charges:ms until the next`
    /// NO_POWER logs once per 5 s bucket per spell; one bucket per spell (bounded), not a set key per bucket.
    std::unordered_map<uint32, uint32> NoPowerLogBucket;
    /// `ready_ms`: getMSTime at which the rotation first saw each spell ready in the current combat.
    std::unordered_map<uint32, uint32> ReadySinceMs;
    /// The open `Combat.rotation.pool` span - a `cast ... pool` rule whose gates pass and whose
    /// spell costs more power than the bot has ends the tick and waits here (one span per wait).
    struct PoolWait
    {
        bool Open = false;
        bool SeenThisTick = false;   // the pooled rule held (or cast) on this rotation walk
        uint32 SpellId = 0;
        uint32 CastId = 0;
        uint32 Line = 0;
        uint32 StartMs = 0;
    };
    PoolWait Pool;
    /// The bot's heal reach (`BotRotationMgr::HealRange`), the rotation spec and level it was derived at, and when it
    /// is derived again (a talent change alters which heals the bot knows and their range modifiers).
    struct HealReach
    {
        float Range = 0.0f;
        uint32 SpellId = 0;
        uint64 Key = 0;
        uint32 NextMs = 0;
    };
    HealReach Heal;
    /// Why the last in-combat rotation walk cast nothing - the first rule that wanted to cast
    /// and the gate or core result that stopped it (empty: no rule matched) - and the throttle of the
    /// `Combat.rotation.idle` event that reports it (Bot.Rotation.Debug).
    std::string IdleWhy;
    /// The spell a kick or stop order casts in this walk (0: none), and whether the enemy cast it answers costs a member's health:
    /// the opening rule, and for a grave cast the gates that spare the bot a hit, let it through.
    uint32 OrderedCast = 0;
    bool OrderedGrave = false;
    /// This walk presses a step of the party's burst plan (`BotRotationMgr::RunBurstOrders`).
    bool BurstStep = false;
    uint32 IdleSpell = 0;
    uint32 IdleLine = 0;
    std::string IdleEmittedWhy;
    uint32 IdleEmittedMs = 0;

    /// getMSTime of the last Auto Shot start (`KeepAutoShot`), which bounds a start the core refuses
    /// to one per second.
    uint32 AutoShotStartMs = 0;

    /// The bot's rotation spec, strategy and program (`BotRotationMgr::ResolveRotationCached`), resolved again when the
    /// manager's stored rotation/strategy generation, the bot's class, level or primary specialization differ from the
    /// ones they were resolved at. Generation 0 = never resolved.
    struct ResolvedRotation
    {
        uint32 Generation = 0;
        uint8 Class = 0;
        uint8 Level = 0;
        uint32 PrimarySpec = 0;
        uint32 Spec = 0;
        BotStrategy const* Strategy = nullptr;
        BotStrategy const* Owner = nullptr;
        BotRotationDsl::Program const* Program = nullptr;
        /// `Owner`'s posture rows for `Spec` (`StrategyRangedPosture`): no value without one; the spells 0 for none.
        std::optional<bool> Ranged;
        uint32 PostureFrom = 0;
        uint32 MeleeWhileAura = 0;

        /// Whether it holds for \a bot while the strategies are of \a generation.
        bool IsOf(Player const* bot, uint32 generation) const;
    };
    ResolvedRotation Resolved;

    /// The bot may hold an interrupt rank entry (it was in a group since its entry was last erased): only a group
    /// member's `RefreshInterruptRanks` writes one, so an ungrouped bot with the flag clear has none to erase.
    bool InterruptRankMayHold = true;

    /// Was `_observedMisses`; guarded by `ObservedMissLock` (see the struct comment).
    std::deque<ObservedMiss> ObservedMisses;
    /// The core's cancels of the bot's casts; guarded by `ObservedMissLock` too.
    std::deque<ObservedCancel> ObservedCancels;
    /// Auras applied by the bot's triggered spells; guarded by `ObservedMissLock` too.
    std::deque<ObservedTriggeredAura> ObservedTriggeredAuras;
    /// Direct heals the bot's own spells landed (spell id, target, time); guarded by `ObservedMissLock` too.
    struct ObservedHeal
    {
        uint32 SpellId = 0;
        ObjectGuid Target;
        uint32 Ms = 0;
    };
    std::deque<ObservedHeal> ObservedHeals;
    std::mutex ObservedMissLock;

    /// Forget everything (what `BotRotationMgr::StopBot` did to the per-bot maps).
    void Reset()
    {
        HealLog = HealLogState{};
        PendingCasts.clear();
        Derived = DerivedSpells{};
        Melee.reset();
        NextActionMs = 0;
        LastSwapCastId.Clear();
        NextSwapMs = 0;
        SkipLogLevel = 0;
        SkipLogged.clear();
        RaidBuffCasts.clear();
        RefusalLogged.clear();
        NoPowerLogBucket.clear();
        ReadySinceMs.clear();
        Pool = PoolWait{};
        Heal = HealReach{};
        IdleWhy.clear();
        IdleSpell = 0;
        IdleLine = 0;
        IdleEmittedWhy.clear();
        IdleEmittedMs = 0;
        AutoShotStartMs = 0;
        Resolved = ResolvedRotation{};
        InterruptRankMayHold = true;
        std::lock_guard<std::mutex> lock(ObservedMissLock);
        ObservedMisses.clear();
        ObservedCancels.clear();
        ObservedTriggeredAuras.clear();
        ObservedHeals.clear();
    }
};

/// Server-side ability rotation for bots (M4).
///
/// Blizzard's Single Button Assistant is a client feature: the client reads the
/// `AssistedCombat*` DB2 files (an ordered, condition-gated spell priority list
/// per specialization) and casts whatever the client-side rule engine selects.
/// Bots have no client, so the same priority lists are compiled offline into a
/// `characters.bot_rotation_strategies` row - the strategy's policy plus a
/// **rotation** of DSL text, one rule per line (see `contrib/bots/rotations/`, whose
/// `contrib/bots/rotation-dsl/compile_dsl.py` turns it into those rows) - and replayed
/// here with TrinityCore's own spell APIs by `BotRotationDsl`::`Program`. Because
/// the rotation runs server-side there is no SBA throttling and no client
/// round-trip, and because the rotation is data there is one evaluator, not one
/// per strategy: `bot_rotation`/`bot_rotation_condition` have no reader left.
///
/// The engine is ticked from `BotAI::UpdateAI` (the normal
/// `Player::Update()` -> `Unit::AIUpdateTick()` path) for every bot, whatever
/// its goal, so any bot that ends up in combat fights with its abilities.
class TC_GAME_API BotRotationMgr : private BotRotationDsl::TargetSource
{
public:
    /// The getMSTime from which the bot's rotation walks its rules again.
    static uint32 NextActionMs(Player const* bot);

    /// Synthetic `bot_rotation_strategies.spec_id` base for the pre-specialization class
    /// baseline rotation (one per class: `BASELINE_SPEC_BASE + class`). Real
    /// ChrSpecialization ids are in the low thousands, so the range cannot
    /// collide with a real spec.
    static constexpr uint32 BASELINE_SPEC_BASE = 100000;

    /// Character levels below this use the class baseline rotation instead of a
    /// specialization rotation: specializations unlock at level 10.
    static constexpr uint8 BASELINE_MAX_LEVEL = 10;

    static BotRotationMgr* instance();

    BotRotationMgr(BotRotationMgr const&) = delete;
    BotRotationMgr(BotRotationMgr&&) = delete;
    BotRotationMgr& operator=(BotRotationMgr const&) = delete;
    BotRotationMgr& operator=(BotRotationMgr&&) = delete;

    /// Load `bot_rotation_strategies` (the strategies, their policies and their
    /// DSL rotations) and `bot_rotation_spec` (the class -> default spec map).
    /// Called once from BotMgr::Initialize (idempotent).
    void Load();

    /// Advance the bot's rotation by one tick. No-op when the bot is dead,
    /// off-world, or has no rotation for its class/spec.
    void UpdateBot(Player* bot, uint32 diff);

    /// Drop per-bot state (called from BotMgr::LogoutBot).
    void StopBot(ObjectGuid guid);
    /// How many teardown-tagged members still hold \a guid (`_resurrectSpells`, the kick boards' ranks, step-in walks
    /// and engage clocks, `_predictLogged`); \a kept receives the kept-tagged ones (`_storedRotation`,
    /// `_storedStrategy`). Each under its own lock.
    std::size_t CountBotState(ObjectGuid guid, std::size_t& kept) const;

    /// Record the core's own hit result for \a caster's cast on \a target. Called from the core's hit path (`Spell::TargetInfo::PreprocessTarget`,
    /// `Spell.cpp`), only when the core decided the target was missed and only for a bot session;
    /// `VerifyPendingCasts` reads the record back so its FAILED line can name
    /// `SPELL_MISS_MISS`/`SPELL_MISS_RESIST`/`SPELL_MISS_IMMUNE` instead of guessing. Nothing is
    /// stored on a hit, so the normal path pays only two cheap tests.
    void NoteSpellMiss(WorldObject* caster, ObjectGuid target, uint32 spellId, SpellMissInfo miss);
    /// Called from `Spell::cancel` for a cast cancelled while preparing or launched,
    /// and from `Spell::_cast` when the cast-end check fails (`BotCastCancelSite::CastEnd`).
    void NoteSpellCancel(Spell const* spell, SpellCastResult result);
    /// Called from `Spell::DoSpellEffectHit` when a triggered spell (one with an original cast id) applies or
    /// refreshes an aura on \a target; for a bot caster the record lets `VerifyPendingCasts` read a scripted cast
    /// (Renewing Mist 115151 -> 119611) by the aura its triggered spell applied.
    void NoteTriggeredAura(WorldObject* caster, ObjectGuid originalCastId, Unit const* target, uint32 auraSpellId);
    /// The same-named periodic damage aura a script's triggered cast applied with \a castSpellId's cast as its original cast (Thrash
    /// 106830 -> 405233), as `NoteTriggeredAura` saw it on any bot; 0 when none was seen. The spell data walk of
    /// `dot_still_running` falls back to it.
    uint32 LearnedDotAura(uint32 castSpellId) const;
    /// Called from `BotAI::NoteHealDone` for a direct heal a bot's own spell landed on any unit; the record lets
    /// `VerifyPendingCasts` verify an area heal cast on the bot itself (Restoral 388615) when the bot is at full health.
    void NoteHealLanded(Player* bot, uint32 spellId, Unit const* target);
    /// Called from `Unit::DealDamage` (through `BotAI::NoteDamageDone`) for every hit a grouped player or its pet
    /// lands on a hostile unit: the player's recent damage, a sum that halves every `RECENT_DAMAGE_HALF_LIFE_MS`.
    void NoteDamageDealt(Unit* attacker, Unit const* victim, uint32 amount);
    /// The player's recent damage (`NoteDamageDealt`) decayed to now; 0 for a player with none.
    double RecentDamage(ObjectGuid player) const;
    /// Whether \a creature dies at the health it loses now before a cast begun now lands on it in \a landsMs (`BotCastTiming`).
    bool DiesBeforeCast(Unit const* creature, uint32 landsMs) const;
    /// The creature \a bot casts \a info at in the place of \a target, which dies before the cast lands: the one nearest to it that fights the
    /// bot, stands in reach and in sight and lives longer. Null when \a target lives, the spell is instant or no other is there.
    Unit* OutlivesCast(Player* bot, Unit* target, SpellInfo const* info) const;
    static constexpr uint32 RECENT_DAMAGE_HALF_LIFE_MS = 15000;

    /// Load (or derive) the persisted rotation override for a client's character that becomes a self-bot.
    void LoadBotRotation(ObjectGuid guid);
    /// The same without waiting: the returned read takes the row into memory when its owner finds it ready (world thread).
    QueryCallback ReadBotRotation(ObjectGuid guid);
    void ApplyStoredRotation(ObjectGuid guid, PreparedQueryResult result);

    /// Delete the persisted per-bot rotation override (used by tests/cleanup).
    void ClearBotRotation(ObjectGuid guid);

    /// Resolve the rotation spec the bot should use. Below the specialization
    /// unlock level (`BASELINE_MAX_LEVEL`) this is the class baseline rotation
    /// (`BASELINE_SPEC_BASE + class`); at/above it, the persisted override, else
    /// the real specialization when the compiled data covers it, else the class
    /// default from `bot_rotation_spec`. Returns 0 when no rotation is
    /// configured for the bot.
    uint32 GetRotationSpec(Player* bot) const;
    /// The bot's rotation spec, strategy and program as `GetRotationSpec`, `ResolveStrategy` and
    /// `ResolveRotationProgram` answer them, kept in \a state until a stored rotation or strategy changes
    /// (`_resolveGeneration`) or the bot's class, level or primary specialization does.
    BotRotationState::ResolvedRotation const& ResolveRotationCached(Player* bot, BotRotationState& state) const;

    /// Why `SelectRotationSpec` chose a spec.
    enum class RotationReason : uint8
    {
        None,           ///< no rotation is configured for the class
        Baseline,       ///< below the specialization unlock level
        Pinned,         ///< the operator pin (`.bots rotation <bot> <spec>`)
        Specialization, ///< the bot's own specialization has a compiled rotation
        ClassDefault,   ///< the class default: the bot's specialization has no compiled rotation
    };

    /// The one spec-selection rule, live and offline: baseline below level 10, else the operator
    /// pin, else \a primarySpec when compiled, else the class default. \a reason says which.
    uint32 SelectRotationSpec(ObjectGuid guid, uint8 charClass, uint8 level, uint32 primarySpec, RotationReason* reason = nullptr) const;

    /// The strategy a bot follows (its stored override, else the default) by guid, live or not.
    BotStrategy const* ResolveStrategyForGuid(ObjectGuid guid) const;

    /// The strategy whose rotation row \a specId resolves to for \a guid, without a live Player
    /// (the same choice `ResolveRotationProgram` makes).
    BotStrategy const* ResolveRotationOwner(ObjectGuid guid, uint32 specId) const;

    /// `.bots rotation <bot>` line: spec name, id, reason and owning strategy.
    std::string DescribeRotation(std::string const& botName, ObjectGuid guid, uint8 charClass, uint8 level, uint32 primarySpec) const;

    /// The baseline rotation spec id for a class (`BASELINE_SPEC_BASE + class`).
    static uint32 GetBaselineSpec(uint8 charClass) { return BASELINE_SPEC_BASE + charClass; }

    // --- strategies ------------------------------------
    //
    // One interface over the rotation *and* the combat-policy rules. Both
    // come from `bot_rotation_strategies`: a strategy is one `spec_id = 0` policy
    // row plus one rotation per spec (`rotation`, DSL text). Both are cached here at
    // startup, and every consumer asks this manager for the bot's strategy instead
    // of owning a rule of its own.

    /// The strategy a bot plays: the per-bot override
    /// (`character_bot_rotation.strategy`, `.bots strategy`), else the
    /// `Bot.Rotation.Strategy` config default, else the first loaded strategy.
    /// Never null once `Load` has run and `bot_strategy` has a row.
    BotStrategy const* ResolveStrategy(Player* bot) const;

    /// The name of the strategy a bot plays, or "none" when nothing is loaded.
    std::string GetStrategyName(Player* bot) const;

    /// The strategy the config default asks for (the `.bots strategy` read path
    /// uses it for an offline bot; every online bot resolves the same way).
    std::string const& GetDefaultStrategyName() const { return _defaultStrategy; }

    /// Every strategy name loaded from `bot_strategy` (in load order).
    std::vector<std::string> GetStrategyNames() const;

    /// The spell list of the rotation a bot plays for one spec: its own strategy's
    /// rotation, else the config-default strategy's, else any strategy's (a
    /// strategy that covers only some specs never empties a bot's rotation). Null when nothing
    /// compiles the spec at all. The rotation itself is `ResolveRotationProgram`.
    std::vector<BotRotationStep> const* ResolveRotation(Player* bot, uint32 specId) const;

    /// The **parsed rotation** a bot plays for \a specId, resolved exactly the way
    /// `ResolveRotation` resolves the spell list. When \a owner is given it receives
    /// the strategy the rotation came from (so a caller can name it in a log line).
    /// Null when no strategy compiles a rotation for the spec.
    BotRotationDsl::Program const* ResolveRotationProgram(Player* bot, uint32 specId, BotStrategy const** owner = nullptr) const;

    /// The strategy whose rotation a bot with no per-bot override plays for \a
    /// specId: the config default's when it compiles the spec, else any loaded
    /// strategy's. Null when no strategy compiles it. `ResolveRotation` and the
    /// load-time heal guard share it.
    BotStrategy const* FindRotationStrategy(uint32 specId) const;

    /// The `ready_for_combat` gate - the bot's own row's `ready` condition holds
    /// (the strategy that owns its rotation, that spec's row, else the strategy's spec 0 row, else the
    /// compiled default `self_hp_pct >= 80 and self_mana_pct >= 95`). \a source answers the gates the
    /// condition reads; the overload without one uses this manager (the rotation's own source).
    bool IsReadyForCombat(Player* bot, BotRotationDsl::TargetSource const& source) const;
    bool IsReadyForCombat(Player* bot) const;

    /// `cancel_channel` - interrupts the bot's current channel (Recuperate's heal
    /// channel) and, for a food / drink aura, removes it and stands the bot up. False when there was
    /// nothing to cancel. One INFO line per cancel.
    bool CancelChannel(Player* bot);

    /// The persisted per-bot strategy override (`""` when the bot has none, i.e.
    /// it follows the config default).
    std::string GetStoredBotStrategy(ObjectGuid guid) const;

    /// Parse a `.bots strategy` argument: a loaded strategy's name, or
    /// "auto"/"default"/"none" for "follow the config default" (`""`).
    Optional<std::string> ParseStrategyName(std::string_view text, std::string& error) const;

    /// Change/reset a bot's persisted strategy by character name. \a strategy is
    /// `""` for the config default. The next tick plays it; a strategy with no
    /// rotation for the bot's spec is refused (it would trade a working rotation
    /// for a bot that auto-attacks).
    bool SetBotStrategyByName(std::string const& name, std::string const& strategy, std::string& error);

    /// The policy of the bot's strategy, resolved against the `Bot.Assist.*`
    /// config keys (the party assist's threat discipline reads it). Never null.
    BotStrategyPolicy const* ResolvePolicy(Player* bot) const;

    /// One line describing a strategy's policy, for the load line and
    /// `.bots strategy`: "ceiling 80%/50%, wait 3000 ms, tank held no, peel taunt
    /// yes, out-of-melee rotation no".
    static std::string DescribeStrategyPolicy(BotStrategyPolicy const& policy);

    /// The specialization that performs one Dungeon Finder role for a class:
    /// tank -> the class's tank spec (warrior Protection),
    /// healer -> its heal spec, damage -> its dps spec.
    ///
    /// The map is **derived**, never tabulated a second time. The same
    /// `ChrSpecialization.db2` rows `BotLfgMgr::AllowedLfgRoles` reads for the
    /// capability half carry each spec's role, so the spec that fills a role is
    /// the class's spec whose role bit is the role asked for - literally the same
    /// expression that built the capability mask. A class with no spec of that
    /// role therefore has no answer here by construction, which is exactly the
    /// class the finder already refuses (`LFGMgr::FilterClassRoles` masks the
    /// declaration against that same capability table), and a value that could
    /// drift from the capability table cannot exist.
    ///
    /// Ties (priest Discipline/Holy, warrior Arms/Fury, mage Arcane/Fire/Frost)
    /// resolve to the class's `bot_rotation_spec` default when it is one of the
    /// candidates - the existing "which dps spec does this class use" decision,
    /// which is also what keeps the class default's rotation in place for a
    /// damage bot - and to the first candidate in `OrderIndex` order otherwise.
    /// A candidate with no compiled rotation is skipped (`HasRotationForSpec`):
    /// taking a spec whose rotation is missing would trade a working rotation for a
    /// bot that only auto-attacks.
    ///
    /// @param lfgRole one `lfg::PLAYER_ROLE_*` bit (tank/healer/damage).
    /// @return the `ChrSpecialization` id, or 0 when the class cannot fill the
    ///         role or nothing is compiled for the spec that would.
    uint32 GetRoleSpec(uint8 charClass, uint8 lfgRole) const;

    /// Take the specialization an LFG role needs, the way a real character takes
    /// it.
    ///
    /// `Player::ActivateTalentGroup` is this branch's spec-change entry point -
    /// the same call the `SPELL_EFFECT_TALENT_ACTIVATE_SPEC` effect reaches
    /// (`SpellEffects.cpp`); there is no `Player::SetSpecialization`. It sets the
    /// primary specialization *and* learns the spec kit
    /// (`LearnSpecializationSpells()` -> the spec's abilities, passives, stances
    /// and mastery), which is what makes the role load-bearing rather than
    /// cosmetic. A rotation rule for a spell the bot does not know is skipped.
    ///
    /// Idempotent, and deliberately conservative:
    ///   * a bot below `BASELINE_MAX_LEVEL` keeps the pre-spec class baseline;
    ///   * a bot whose rotation is pinned by `character_bot_rotation`
    ///     (`.bots rotation <bot> <spec>`) is left in its own spec - the override
    ///     stays authoritative and the specialization is not moved out from under
    ///     it;
    ///   * an in-combat bot is not respecced (the next tick retries), the same
    ///     gate `Player::LearnTalent` applies to a talent change.
    ///
    /// @return the spec the bot is in for that role, 0 when the role has no spec
    ///         for its class, or when the bot is pinned/too low level.
    ///
    /// The DPS role does not respec a bot already in a damage
    /// specialization with a rotation (it keeps it); \a previousSpec, when given,
    /// receives the specialization the bot left when this call took a new one
    /// (0 when it moved nothing) so the caller can put it back.
    uint32 ApplyRoleSpec(Player* bot, uint8 lfgRole, uint32* previousSpec = nullptr);

    /// Human-readable rotation description for `state rotation` / `.bots list`
    /// (e.g. "fury"), or "none".
    std::string GetRotationName(Player* bot) const;

    /// Change/reset a bot's persisted rotation spec by character name.
    /// @param specId 0 = auto (clear the override).
    /// @return true on success; on failure \a error receives a user-facing reason.
    bool SetBotRotationByName(std::string const& name, uint32 specId, std::string& error);

    /// The persisted override spec for a bot (0 when none).
    uint32 GetStoredBotRotation(ObjectGuid guid) const;

    /// Whether the bot plays the party's healer: the finder
    /// assigned it `lfg::PLAYER_ROLE_HEALER`, or it is specced into a healer
    /// specialization (`ChrSpecializationRole::Healer`). Either way its class
    /// must be able to fill the role at all (`BotLfgMgr::ClassCanFillHealer`, the
    /// mirror of the finder's own `FilterClassRoles`), so a class with no heal
    /// specialization is never the party's healer whatever a stale role record
    /// says.
    bool IsPartyHealer(Player const* bot) const;

    /// Whether \a bot, the healer of a party out of combat, has a living member in reach to heal before anything else (`BotRecoveryRules::HealsFirst`).
    bool HealsFirst(Player const* bot) const;

    /// Resolve the rotation spec without a live Player (persisted override, else
    /// class default). When \a level is non-zero and below the specialization
    /// unlock level, the class baseline is reported instead. Used by the
    /// `.bots rotation` read path for offline bots.
    uint32 GetRotationSpecForClass(ObjectGuid guid, uint8 charClass, uint8 level = 0, uint32 primarySpec = 0) const;

    /// Parse a rotation spec argument: a class spec name ("fury", "arms",
    /// "protection", ...), a numeric ChrSpecialization id, or "auto"/"default"/
    /// "none" for 0. Validates that the spec is usable by \a bot's class when
    /// \a bot is given.
    Optional<uint32> ParseRotationSpec(std::string_view text, Player const* bot, std::string& error) const;

    /// Display name of a ChrSpecialization id ("fury", "arms", ...), the class
    /// baseline ("baseline") or "none".
    static std::string GetSpecName(uint32 specId);

    /// Why `TakeSpecialization` did or did not change the bot's specialization.
    enum class BotSpecTake : uint8
    {
        Unavailable, ///< no bot / no such spec / below `BASELINE_MAX_LEVEL`
        Pinned,      ///< the rotation override (`character_bot_rotation`) is authoritative
        Already,     ///< the bot already has that specialization (the rotation spells are refreshed)
        InCombat,    ///< deferred: a respec is not done mid-fight
        Took         ///< `Player::ActivateTalentGroup` ran: the primary specialization changed
    };

    /// Take \a specId as the bot's primary specialization the way a real
    /// character takes one: `Player::ActivateTalentGroup` sets the primary
    /// specialization, the active talent group and the spec kit
    /// (`LearnSpecializationSpells`). This is the one place a specialist is *chosen*, so
    /// `ApplyRoleSpec` (the LFG role path) and the damage-spec policy
    /// (`BotSpecMgr`) cannot drift; it is **not** a policy, only the mechanics.
    ///
    /// Refuses - and leaves the bot alone - when:
    ///   * it is below `BASELINE_MAX_LEVEL` (specializations unlock at level 10) or
    ///     \a specId is not a specialization of the bot's class;
    ///   * its rotation is pinned by the operator
    ///     (`.bots rotation <bot> <spec>`): the override is authoritative and the
    ///     specialization is not moved out from under it;
    ///   * it is in combat (`Player::ActivateTalentGroup` interrupts casts, drops
    ///     pets and re-sends the action bars): the caller retries on a later tick.
    ///
    /// Idempotent: the current specialization returns `Already`, and `ActivateTalentGroup`'s own early
    /// return (`ActiveTalentGroup == OrderIndex`) is reported as `Unavailable`
    /// rather than a spec change that did not happen.
    BotSpecTake TakeSpecialization(Player* bot, uint32 specId);

    /// Whether a rotation covers \a specId **under the strategy the bot would play**
    /// (the config default / the first loaded strategy), or - when that strategy
    /// compiles nothing for the spec - under any strategy. A spec without a rotation
    /// would trade a working rotation for a bot that only auto-attacks, which is
    /// why the role map and the spec policy ask here.
    bool HasRotationForSpec(uint32 specId) const;

    /// Whether any loaded strategy compiles a rotation for \a specId.
    bool AnyStrategyHasSpec(uint32 specId) const;

    /// Whether the bot's strategy evaluates its rotation while the bot is out of
    /// melee range of its victim (the `OutOfMeleeRotation` policy column).
    /// `UpdateBot` reads it: a tank's whole rotation is skipped out of reach under a
    /// strategy that does not ask for the out-of-melee rows - that skip *is* the
    /// native out-of-melee behaviour, now a policy instead of a call-site test.
    bool RunsOutOfMeleeRotation(Player* bot) const;

    /// The bot's strategy row posture (`posture` column): true = ranged, false = melee, unset = none.
    Optional<bool> StrategyRangedPosture(Player* bot) const;
    /// True when the bot's row carries `boss_melee_from <spell>` and the bot knows that spell: its melee posture holds in a
    /// boss encounter too.
    bool KeepsMeleeInBossEncounter(Player* bot) const;

    /// The out-of-melee book one bot's fight is kept in: the
    /// counter the two strategies are A/B'd on. `UpdateBot` calls it on every
    /// tick, whatever stops the rotation below.
    void TrackOutOfMelee(Player* bot, Unit* victim, uint32 now);

    /// The class's default rotation spec from `bot_rotation_spec` (0 when the
    /// class has no row). The diversity policy's tie-break, and the same value
    /// `GetRotationSpec` falls back to.
    uint32 GetClassDefaultSpec(uint8 charClass) const;

    /// The resurrection spell \a player carries, or 0 when it
    /// carries none at all - its class's out-of-combat resurrection, else its battle
    /// res (the spellbook-by-effect scan of the resurrection assistant, see
    /// `ResurrectSpells`). The assistant's own query, in the shape the dungeon death
    /// rule's release-vs-wait decision asks it of every *alive* party member: the id
    /// is the carrier the decision's log names, and whether it is non-zero is the
    /// whole capability test ("a corpse waits only while a resurrection is actually
    /// possible").
    uint32 ResurrectSpellOf(Player* player);
    /// The battle res \a player carries (a resurrection the game allows in combat, `ResurrectSpells`), or 0.
    uint32 BattleResSpellOf(Player* player);
    /// Whether \a player stays in a form that refuses its battle res while creatures attack it (`BotBattleResRules::KeepsForm`).
    bool KeepsFormFromRaising(Player* player);

    /// The spell id a **derived** DSL token stands for on \a bot right now - `taunt` is the one
    /// name in the vocabulary (`BotRotationDsl::DerivedSpell`, whose table `DERIVED_SPELLS[]` the
    /// root-repo `dslcheck.py --check-engine` reads). 0 when the bot has no such spell (a class
    /// with no taunt at all, or nothing at or below its level), which is the same "not a match"
    /// the evaluator gives an unknown literal id.
    ///
    /// `taunt` is *discovered*, not tabulated: the bot's class abilities (`SkillLineAbility`
    /// ClassMask, plus the class's own skill lines for mask-0 rows - the derivation
    /// `GetResurrectSpells` makes) at or below the bot's level whose `SpellInfo` reports
    /// `SPELL_EFFECT_ATTACK_ME`, lowest id first so the pick is stable. `CLASS_MONK` is the one
    /// documented exception, for the measured reason in the implementation.
    ///
    /// The answer is cached per bot and recomputed when its level changes (the ability-level gate
    /// is part of the answer); a resolution also logs once per bot under `Bot.Rotation.Debug`
    /// (`bot <name> resolves derived spell taunt -> <id>`), which is what makes the per-class
    /// matrix provable without combat.
    uint32 ResolveDerivedSpellId(Player* bot, BotRotationDsl::DerivedSpell spell);

    /// The longest `SpellInfo::GetMaxRange(false, bot)` among the hostile spells
    /// \a bot's rotation (`GetRotationSpec` -> `ResolveRotationProgram`) casts at an enemy
    /// (`cast`/`cast_at` on the victim, an attacker, a nearby enemy, the kick or focus target) and
    /// the bot knows (`HasSpell`, a derived spell through `ResolveDerivedSpellId`), counting only
    /// ranges in (\a minRange, \a maxRange]. 0 with \a spellId 0 when none qualifies.
    float LongestRotationSpellRange(Player* bot, float minRange, float maxRange, uint32& spellId);

    /// How far \a bot heals from: among the rules of its rotation that cast a known heal (`IsHealSpell`) at a party
    /// member (`party_member`, the lowest ally, the tank, a pointer gate), the range more than half of those rules
    /// reach (`SpellInfo::GetMaxRange(true, bot)`, so after the bot's range modifiers). The rule-weighted majority
    /// keeps one long or short outlier from setting the reach of the heals the bot casts most. Damage, absorb-only and
    /// dispel spells do not count. Derived again on a level or spec change and every `BOT_HEAL_REACH_REFRESH_MS`
    /// (talents); `Bot.Heal.Range` for a bot with no such heal. \a spellId is a heal the answer comes from.
    float HealRange(Player* bot, uint32* spellId = nullptr) const;

    /// How far \a bot resurrects from: the longest range after modifiers of the resurrections it would cast now
    /// (\a inCombat: the battle res; out of combat: the class resurrection and the battle res);
    /// `Bot.Resurrect.Range` when it knows none.
    float ResurrectRange(Player* bot, bool inCombat);

    /// (re)assign the interrupt ranks of \a bot's party when it
    /// is inside a `BotDungeonMgr`-driven run, and clear them when it is not.
    /// Called at the top of `UpdateBot`, so every member's rank is known before
    /// any member's rotation asks `IsCastingInterruptible`. The rank list is the
    /// party's interrupt-capable members (a rule whose action target is
    /// `interruptible`/`kick`/`kick_target`) sorted by guid, ranks 0..N-1; every
    /// other member gets 0xFF (the family's off-rotation rank). Deterministic, so
    /// the schedule is stable from the first tick to the last.
    void RefreshInterruptRanks(Player* bot);

    /// Whether \a bot's resolved rotation carries an interrupt rule - an action
    /// whose target is `interruptible`/`kick`, or the pointer gate
    /// `interruptible_caster`/`kick_target`.
    bool RotationHasInterrupt(Player* bot) const;
    /// Whether a rule of \a program kicks: an interrupt target, or `interruptible_caster` / `kick_target` in its target or
    /// (`interruptible_caster`) its guard. Asked once per rotation at load (`Program::HasInterruptRule`).
    static bool ProgramHasInterruptRule(BotRotationDsl::Program const& program);

    /// An interrupt rule of \a bot's rotation has a known, ready kick spell.
    bool InterruptKickReady(Player* bot) const;

    bool IsLoaded() const { return _loaded; }

    /// The rank this bot was
    /// assigned in the dungeon run it is in, or 0xFF (`255`) when it has none -
    /// not in a driven run, off the interrupt rotation, or before the first
    /// tick assigned one. The ranks are the party's interrupt-capable members in
    /// a stable guid order, assigned by `RefreshInterruptRanks` at the top of
    /// `UpdateBot` whenever the bot is inside a `BotDungeonMgr`-driven run.
    uint8 GetInterruptRank(Player const* bot) const;

    /// Whether \a cast - the enemy cast instance
    /// \a victim is in - is already claimed by a bot other than \a asker. A claimed
    /// cast is not this bot's to interrupt (the holder has its kick committed), and
    /// one `interrupt-claim-skip` line is logged per (claim, bot). A claim whose cast
    /// instance changed, whose holder is gone, or which outlived the cast is released
    /// first, so a backup can still kick.
    bool InterruptCastIsClaimed(Unit* victim, Spell* cast, Unit* asker);

    /// Record that \a bot has committed its kick to the enemy cast
    /// instance \a cast on \a victim. Keyed by the victim's guid and the cast's own
    /// `Spell::m_castId`, so only one bot can hold a given cast; \a remainingMs is
    /// the cast's remaining time, from which the claim's expiry is derived.
    void ClaimInterruptCast(Player* bot, Unit* victim, Spell* cast, int64 remainingMs);

    /// Drop the claim on \a victim's current cast, naming \a reason
    /// (the holder's kick failed to start, the cast ended, the holder died, ...).
    void ReleaseInterruptClaim(Unit* victim, char const* reason);

    /// Drop every claim whose cast outlived its own remaining time,
    /// so the map stays bounded even when nothing asks about a victim again: the kick board of \a bot's map, and the
    /// process-wide one.
    void ReleaseStaleInterruptClaims(Player* bot);

    /// Record that the holder's kick on the claimed cast was actually issued
    /// (the cast was accepted), so a kick that did not stop the cast is released as `kick-missed`
    /// after `BOT_INTERRUPT_CLAIM_MISS_GRACE_MS` and a backup may take over.
    void MarkInterruptClaimKicked(Unit* victim);

    /// Fault injection (`Bot.Debug.InterruptClaimMiss`): true the first time
    /// this cast instance is seen by the injector, so exactly one holder simulates a missed kick
    /// and a backup then really casts on the same cast instance.
    bool InterruptInjectMiss(ObjectGuid castId, int64 remainingMs);

    /// Per-cast kick assignment. Called from `UpdateBot` while the party is in combat with the
    /// party's fresh timeline \a list: assigns each interruptible cast bar to exactly one bot (once per list), moves a
    /// stepping-in melee bot to its caster and back, and reports the kick outcomes. No-op with Bot.Timeline.KickAssign = 0.
    void UpdateKickAssignments(Player* bot, BotTimeline::ListPtr const& list);
    /// The party's part of the kick assignment, run by the first member to read a new \a list: ranks the kickers and
    /// the interruptible casts and assigns each cast bar to one kicker, on the kick board of \a bot's instance (the
    /// instance controller's when it has one).
    void PartyKickPass(Player* bot, BotTimeline::ListPtr const& list, uint32 nowMs);

    /// The fighting enemy within \a range yd and sight of \a bot round which an area strike of \a radius yd reaches the most fighting enemies
    /// (\a there), and those it reaches from where the bot stands (\a here); null with none.
    Unit* ThickOfPack(Player* bot, float radius, float range, int64& here, int64& there) const;
    /// The enemy cast \a bot is assigned to kick and has not kicked yet, or null.
    Unit* AssignedKickCaster(Player* bot) const;
    /// What the dearest cast \a caster makes now or is expected to make costs the party of \a bot (`BotKickPlan::CastCost`); 0: none is known.
    float CasterCost(Player* bot, ObjectGuid caster) const;
    /// Ms until the next grave damage cast of \a caster begins, 0 while one runs or is overdue; -1: none is expected.
    int32 GraveCastDueMs(Player* bot, ObjectGuid caster) const;
    /// The enemies of \a bot's party cast about as fast as its interrupts come back (`BotKickBoard::InterruptsShort`).
    bool InterruptsShort(Player* bot) const;
    /// \a creature is one of the casters that start more casts than \a bot's party can interrupt and stop (`BotKickBoard::Overrun`): the
    /// damage dealers strike it before the creatures that do not cast.
    bool OverrunCaster(Player* bot, Unit const* creature) const;
    /// What the living \a members answer casts with: their interrupts and their known stuns, incapacitates and fears, each with its
    /// cooldown, what is left of it and its hold. \a tank uses its stops from a gather's stand on.
    BotGatherProjection::CastAnswer PartyCastAnswer(std::vector<Player*> const& members, Player const* tank) const;
    /// The interruptible casts \a creature's SmartAI timers repeat, with what a finished one is expected to do to \a members: its damage
    /// (learned, else from the spell data), the maximum health it gives back to each ally, the control it takes.
    std::vector<BotGatherProjection::EnemyCast> InterruptibleCasts(Creature const* creature, std::vector<Player*> const& members, Player const* tank) const;
    /// Whether \a spell is one of `InterruptibleCasts` of \a creature: its damage is no part of the creature's rates (`BotGatherCapacity::NoteIncoming`).
    static bool IsInterruptibleCast(Creature const* creature, uint32 spell);
    /// During a Mythic Keystone's countdown: \a bot uses a damage potion when a `use_item damage_potion` rule of its
    /// rotation holds (the rotations that drink before the key gate one on `keystone_start_ms`). `true` when it drank.
    bool UsePreStartPotion(Player* bot);

    /// How the kick assignment treats \a asker for \a cast on \a victim: 0 = not governed (legacy own-victim path),
    /// 1 = \a asker is the assigned kicker, 2 = another bot's cast to kick or no assignment yet.
    int KickAssignVerdict(Unit* victim, Spell* cast, Unit* asker);

    /// The ready interrupt spell of \a bot's rotation, or null.
    SpellInfo const* ReadyKickSpell(Player* bot) const;
    /// The interrupt spell of \a bot's rotation it knows, ready or not (the one back soonest), its cooldown left and its
    /// full cooldown, or null.
    SpellInfo const* KickSpellOf(Player* bot, uint32& cooldownLeftMs, uint32& cooldownMs) const;

    // ---- Kick orders (an instance with a controller; the orders are the kick records of `BotInstanceController::OrderBoard()`) ----------------------

    /// \a object's map has a controller and the kick assignment is on: the order board governs its kicks.
    bool KickOrdersControlled(WorldObject const* object) const;
    /// The controller's tick: reads the snapshot of every run's party on \a map, sweeps the board, plans the kicks no
    /// open order covers and logs every state change (`Group.controller.order`). Requires the controller's lock.
    void PlanKickOrders(BotInstanceController& controller, Map* map);
    /// The executor: \a bot acknowledges its open orders (Accepted or Refused{reason}, the checks it would make to
    /// carry them out), walks in to an accepted step-in order's caster and back.
    void ExecuteKickOrders(Player* bot, uint32 nowMs);
    /// Records, on every change, whose interrupt the plan keeps for a grave cast that is expected (`BotKickPlan::Keep`).
    void NoteKickKeeps(BotInstanceController& controller, Map* map, std::vector<BotKickPlan::Keep> const& keeps,
        std::vector<BotKickPlan::Need const*> const& unheld, uint32 nowMs) const;
    /// The keystone affix casts the party stops (`AFFIX_CASTS`: caster entry and spell) that \a anchor's map holds open near
    /// it, as kick needs of \a group; their casters are added to \a casters (the kick reach is read for them).
    void AddAffixKickNeeds(Map* map, ObjectGuid group, Player* anchor, std::vector<BotKickPlan::Need>& needs, std::vector<Unit*>& casters) const;
    static bool IsAffixCast(uint32 casterEntry, uint32 spell);
    /// The interruptible casts and channels open on the creatures in combat with \a members that no timeline entry or affix
    /// need named: kick needs of \a group ranked by the spell data (`OpenCastKickDanger`); their casters are added to \a casters.
    void AddOpenCastKickNeeds(BotInstanceController& controller, Map* map, ObjectGuid group, std::vector<Player*> const& members, Player* anchor,
        std::vector<BotKickPlan::Need>& needs, std::vector<Unit*>& casters) const;
    /// \a entry casts a keystone affix cast the party stops (`AFFIX_CASTS`).
    static bool IsAffixCaster(uint32 entry);
    /// The damage of one blow of \a mob on \a on, before absorbs: its swing, or for a creature that never swings the shot it repeats at its
    /// victim; \a reachYd: how far apart their centres stand when it lands. 0 for a creature with neither.
    static float BlowOf(Unit* mob, Player* on, float& reachYd);
    /// The casts of \a creature (its SmartAI casts and creature spells) with a cast bar that heal, crowd-control or
    /// hurt as a channel (`OpenCastKickDanger` 2 or 3): the casters a melee kicker stands on (`BotTargetPlan::UnitKind::Guard`). Read once per entry.
    static std::vector<uint32> GuardCasts(Creature const* creature);
    /// The controller's tick after the kick plan: the open casts of \a needs no kick order covers are given to a member's
    /// stun, incapacitate or fear (`BotKickBoard::StopOrder`): a single-target stop for one cast, an area stop for two or
    /// more (walking to the spot for affix casts). A cast whose ordered kicker will not kick in time counts as open. A stop waits for
    /// the last window of a cast no kick takes; the kick orders on the casts it takes stay until it is cast. Requires the controller's lock.
    /// \a unheld: the predicted casts no interrupt is kept for; the last ready stops wait for them (`BotKickPlan::StopSpared`).
    void PlanStopOrders(BotInstanceController& controller, Map* map, BotKickPlan::Snapshot const& snapshot,
        std::vector<BotKickPlan::Need const*> const& unheld);
    /// Whether \a creature's timers cast a heal an interrupt stops.
    bool RepeatsHeal(Creature const* creature) const;
    /// The heal over time on an enemy that \a bot takes off with its offensive dispel now, cast here. True while it is cast.
    bool PressPurge(Player* bot, uint32 nowMs);
    /// The executor of \a bot's stop order: walks to its spot, casts it, or drops it. True while it holds the bot.
    bool ExecuteStopOrder(Player* bot, uint32 nowMs);
    /// Orders a stop for the creatures that come at a member and that the tank does not answer (`BotPickUpRules::NeedsStop`), and, while
    /// no tank stands, the area stops one after the other: one new stop a party and look, never two for a creature, never one it is immune to.
    void PlanLooseStops(BotInstanceController& controller, Map* map);
    /// Relieves the tank of a pack whose projected loss is more than its health and healing cover (`BotTankRelief`): a member's area stun that
    /// takes half the pack, else a run of the tank (`BotPullApproachOrders::ReliefRun`).
    void PlanTankRelief(BotInstanceController& controller, Map* map);
    /// Whether \a bot holds a stop order it casts from where it stands: its rotation starts nothing until then, whose global
    /// cooldown would outlast the enemy cast.
    bool StopHoldsRotation(Player* bot) const;
    /// Presses \a bot's ordered interrupt \a kick at \a caster's open cast once the cast is past its hold (its own cast is stopped
    /// for it). False with \a blocked set when a gate or the core refused it.
    bool PressOrderedKick(Player* bot, Unit* caster, SpellInfo const* kick, float cost, std::string& blocked);
    /// The cast site: \a bot's kick at \a caster's cast \a castId was accepted by the core (SPELL_CAST_OK).
    void FireKickOrder(Player* bot, Unit* caster, ObjectGuid castId, uint32 spellId, uint32 kickSpellId);
    // ---- Tactic orders (an instance with a controller; the orders are the tactic records of `BotInstanceController::OrderBoard()`) ----------

    /// The controller's tick: reads the walking adds of the policy engaged by a run's party on \a map, the members' control
    /// abilities and their reach, sweeps the board, plans the next links (`BotTacticPlan::PlanTactics`) and logs every
    /// state change (`Group.controller.order`, kind tactic). Requires the controller's lock.
    void PlanTacticOrders(BotInstanceController& controller, Map* map);
    /// `Spell::EffectInterruptCast`: \a kicker's interrupt \a kickSpellId resolved on \a victim's cast \a castId
    /// (\a result: interrupted, not-casting, not-interruptible).
    void NoteKickOutcome(Unit* kicker, Unit* victim, ObjectGuid castId, uint32 spellId, uint32 kickSpellId, char const* result);

    /// \a member's survival projection as the externals, personal defensives and group cooldowns read it:
    /// a kickable cast counts 0 while it holds an open kick assignment whose kicker is ready and in range, full damage
    /// otherwise; the party's claimed externals are walked in. `Present` false when there is no list.
    BotTimeline::View TimelineViewOf(Unit* member, BotTimeline::ExternalClaim const* extra = nullptr, BotTimeline::ListPtr* listOut = nullptr, BotTimeline::View* afterOut = nullptr) const;
    /// Members of \a anchor's party projected deadly (after the claimed externals).
    uint32 TimelineDeadlyCount(Unit* anchor) const;
    /// Milliseconds until the next hit on \a bot's party that takes \a pct percent or more of the maximum health of two or
    /// more members other than its tanks (`BotTimeline::PartyHitMs`), -1 with none on the party's timeline.
    int32 PartyHitMs(Player* bot, float pct) const;
    /// The abilities on the bot's party's timeline that hit two or more members other than its tanks for \a pct percent of their
    /// maximum health (`BotTimeline::PartyHits`).
    std::vector<BotTimeline::PartyHit> PartyHits(Player* bot, float pct) const;
    /// The share of the damage on the bot's party's timeline within \a withinMs, its tanks' left out, that is not physical
    /// (`BotTimeline::MagicShare`); 1 with none.
    float PartyMagicShare(Player* bot, uint32 withinMs) const;
    /// A party healer other than \a bot is alive on its map and online.
    bool HasOtherPartyHealer(Player* bot) const;
    /// A group cooldown is claimed for this window, or a party healer still has the first call at it. \a spell is the
    /// row's cooldown (0: any of the bot's group cooldowns).
    bool GroupCooldownBlocked(Player* bot, uint32 spell = 0) const;
    /// \a bot's own defensive \a spell is kept for its party's next raid damage window (the controller's upcoming windows):
    /// the window starts more than the plan's lead from now and before the defensive's cooldown would end if cast now, the
    /// bot is no tank, and it is above 35 percent health, its projected health too, and not projected deadly.
    bool DefensiveHeldForWindow(Player* bot, uint32 spell) const;
    /// Whether \a spell is \a bot's own cure (`BotDispelPlan::SelfCures`) of a heavy aura more members carry than the healers cure at
    /// once (`BotDispelPlan::SelfCureFirst`): no damage window keeps it.
    bool SelfCureDue(Player* bot, Group const* group, uint32 spell) const;
    /// What the enemy periodic damage on \a bot of \a dispelType (0: any) takes until each aura ends or the dispel plan expects it
    /// gone, % of its maximum health, and the lowest health % it is left with, the party's healing counted. \a schoolMask: only the ticks
    /// that hold no other school.
    struct AuraLoss { float LossPct = 0.0f; float LowestPct = 100.0f; };
    /// The milliseconds until the dispel plan expects \a aura off \a bearer; 0: nobody takes it off, 1 while the plan has not looked at it yet.
    int64 DispelDueMs(Player* bearer, uint32 aura) const;
    AuraLoss AuraLossOf(Player* bot, uint32 dispelType = 0, uint32 schoolMask = SPELL_SCHOOL_MASK_ALL) const;
    /// Whether a known hit, or the periodic damage already on \a member, takes health from it: low health alone kills nobody.
    bool LossAhead(Player* member) const;
    /// What one hit of \a spellId by \a caster takes from \a member now, in percent of its maximum health: after its standing
    /// reductions, and the share its shields and Stagger have lately left to its health.
    float HitHealthPct(Unit* caster, uint32 spellId, Player* member) const;
    /// The share of its maximum health \a member has left after one hit of \a caster's \a spellId now, its absorbs counted (below 0: it dies). A learned hit is the
    /// mean of all it struck: a member whose armor takes more off it than the others of its party have takes that much less.
    float HealthLeftPct(Unit* caster, uint32 spellId, Player* member) const;
    /// Milliseconds until the next raid damage window of a boss \a bot's party fights lands (the pending boss events the
    /// raid cooldown plan reads; the event is gone once its cast began), -1 with none pending. A window that lands in the
    /// pull's opening reads -1: the party meets it at full health with its personal defensives ready.
    int32 RaidDamageMs(Player* bot) const;
    /// The gate `trinket_held`: the trinket of \a bot that shields every member is planned for a later raid damage window, which it would
    /// not be back for (`BotCooldownBoard::PartyShields`).
    bool TrinketHeld(Player* bot) const;
    /// Milliseconds until the next boss cast at \a bot as its victim lands with \a pct percent of its maximum health or more, before its
    /// absorbs, Stagger and passing reductions; -1 with none known.
    int32 TankHitMs(Player* bot, float pct, bool magic = false) const;
    /// The bot \a cast is left to: the cast bar of an enemy's spell of the guide's `reflect` lines aimed at a bot that turns it back with
    /// Spell Reflection (up past the cast's end, or ready). Null for any other cast. No kick is ordered for such a cast.
    static Player* ReflectorOf(Spell const* cast);

    /// The gate `reflectable`: whether a spell that a Spell Reflection turns back (the dungeon guide's `reflect` lines) ends within \a withinMs
    /// and is aimed at \a bot, or is drawn among several members and more likely than not hits it while the reflection stands.
    bool Reflectable(Player* bot, uint32 withinMs) const;

    /// The hits the bosses that fight \a bot declare (`ScriptedCastTimeline`) on several players picked at random: those already aimed at
    /// \a bot, and the next casts whose targets are not known yet.
    std::vector<BotDefensivePlan::DeclaredHit> DeclaredRandomHits(Player* bot) const;
    /// The cast hooks: a successful cast of a row that reads the new gates takes the claim and emits the event.
    void OnTimelineExternalCast(Player* healer, Unit* target, SpellInfo const* info, bool reservationRow);
    void OnTimelineDefensiveCast(Player* bot, SpellInfo const* info);
    void OnTimelineGroupCooldownCast(Player* bot, SpellInfo const* info);

    // ---- Group cooldown orders (an instance with a controller; the orders are the group cooldown records of `BotInstanceController::OrderBoard()`) ------------------

    /// The controller's tick: reads each run party's open raid cooldown windows and its group-deadly window, the members'
    /// group cooldowns (the rotation rows gated by `group_cooldown_claimed`) and their readiness, sweeps the board, plans
    /// one order per window (`BotCooldownPlan::PlanCooldowns`) and logs every state change (`Group.controller.order`,
    /// kind group_cooldown). Requires the controller's lock.
    void PlanCooldownOrders(BotInstanceController& controller, Map* map);
    /// The hits still to come on \a member's party as \a member will take them, by their time: the bursts of throws at random members up
    /// to the next raid damage window (its mean share of them) and that window. Each counts the member's standing reductions, its own
    /// defensive the whole-fight plan gives it and the share its shields and Stagger leave its health, the window the raid cooldown
    /// planned for it. \a healPctPerSec: the healing it receives a second while the whole party is hurt, % of its maximum health. With no
    /// window known the bursts alone, empty with neither. Requires the controller's lock.
    std::vector<BotSoakPlan::PartyHit> ComingHits(BotInstanceController& controller, Player* member, float& healPctPerSec) const;
    /// Whether a cure of one member after another (`BotDispelPlan::GroupCures`) that takes auras of dispel type \a type stands among
    /// \a members, or is ready. Requires the controller's lock.
    bool GroupCureUp(BotInstanceController& controller, std::vector<Player*> const& members, uint8 type) const;
    /// Milliseconds until \a bot steps on a touch circle whose aura its immunity \a spell keeps off it (`BotSoakPlan::Lane::NextTouchMs`), or
    /// until its party's boss makes the next ones, -1 with none known.
    int32 TouchShellMs(Player* bot, uint32 spell) const;
    /// Milliseconds until the last throw of the burst of throws under way at \a party has landed, 0 with none. Requires the controller's lock.
    uint32 BurstLeftMs(BotInstanceController& controller, ObjectGuid party) const;
    /// The executor, every engaged tick: \a bot accepts its issued group cooldown order or refuses it with the reason,
    /// and refuses an accepted one it can no longer cast or its row has not cast in time.
    void RunCooldownOrders(Player* bot);
    /// `group_cooldown_claimed` on a map with a controller: blocked unless \a bot holds the accepted order of its party's
    /// open window. No answer (the timeline's claim decides) where the planner does not cover the party, where every
    /// window it has open found no candidate, and outside a window (a window the planner has yet to open blocks).
    /// \a spell is the row's cooldown: the bot's own planned row of that spell holds it (0: a planned row of any spell).
    std::optional<bool> CooldownOrderGate(Player* bot, uint32 spell = 0) const;
    /// The aura and heal hooks: \a bot's ordered group cooldown landed on \a target.
    void NoteGroupCooldownOutcome(Player* bot, Unit const* target);
    /// The cast site: \a bot's group cooldown row cast \a info (SPELL_CAST_OK). Fires its order, or records an own cast.
    /// Returns the order id (0: no controller).
    uint64 FireCooldownOrder(Player* bot, SpellInfo const* info);

    // ---- External orders (an instance with a controller; the orders are the external records of `BotInstanceController::OrderBoard()`) ---------------------

    /// The controller's tick: reads each run party's members (deadly by ability on the timeline, projected health, the
    /// externals and tank walls standing on them, the external rows' asks) and its healers' externals (the spells of
    /// their reservation rows, `first(party_members, deadly and deadly_by_ability ...)`, and of the rows that cast its orders), their readiness and reach,
    /// sweeps the board, plans one order per need (`BotExternalPlan::PlanExternals`) and logs every state change
    /// (`Group.controller.order`, kind external). Requires the controller's lock.
    void PlanExternalOrders(BotInstanceController& controller, Map* map);
    /// The externals \a member's rotation casts (the spells of its reservation rows it knows), each with its recovery and
    /// the time until it is ready, for the pull plan (`BotPullPlan`). Empty for a member with no rotation.
    void ExternalsOf(Player* member, std::vector<std::tuple<uint32, uint32, uint32>>& out) const;
    /// What could have answered a hit on \a member, as JSON for its rows: `own` its defensives (the spells of its `self_deadly`
    /// and `tank_hit_ms` rows it knows) as [spell, ms until ready, ms it still stands], `externals` those of its party's living
    /// members on its map as [caster's guid counter, spell, ms until ready]. "null" for a member with no rotation.
    std::string DefensivesReadyJson(Player* member) const;
    /// The raid cooldowns \a member's rotation casts for a raid damage window (its `group_cooldown_claimed` rows gated by
    /// `raid_cooldown_window` it knows), each with its recovery and the time until it is ready, for the pull plan.
    void RaidCooldownsOf(Player* member, std::vector<std::tuple<uint32, uint32, uint32>>& out) const;
    /// The executor, every engaged tick: \a bot accepts its issued external order or refuses it with the reason, and
    /// refuses an accepted one it can no longer cast or its row has not cast in time.
    void RunExternalOrders(Player* bot);
    /// Casts the accepted external order of \a bot at once when it is an instant, whatever row the rotation is at. Its own cast ends first
    /// unless the member is dead by then (`BotBlowHeal::ExternalBreaksCast`).
    void PressExternalOrder(Player* bot);
    /// `external_claimed` / `target_external_claimed` on a map with a controller, for \a bot's external row on \a target:
    /// blocked while an external's aura or the tank's own wall stands on \a target, while an order on it belongs to
    /// another bot or an external fired at it is in flight, and for a short grace while the planner has not ordered
    /// the need yet (the ask is recorded as a need). Not blocked for the bot holding the order. No answer (the
    /// timeline's claim decides) where the planner does not cover \a bot's party. A row whose \a spell hands the bot damage that fells it is
    /// blocked too (`RedirectFells`).
    std::optional<bool> ExternalOrderGate(Player* bot, Unit* target, uint32 spell);
    /// Whether \a info, a redirect that saves \a member \a savedPct of its health, hands \a caster more than it outlives (`BotExternalPlan::CasterFalls`).
    bool RedirectFells(Player* caster, Player const* member, SpellInfo const* info, float savedPct, std::optional<float> floorPct = {}) const;
    /// Whether \a caster falls when it presses the redirect \a info at \a member now (`BotExternalPlan::PressFells`): asked at the cast, whoever
    /// ordered it.
    bool RedirectPressFells(Player* caster, Player* member, SpellInfo const* info) const;
    /// The accepted, unfired external order \a bot holds: its spell and the member (0 and null: none).
    std::pair<uint32, Unit*> AssignedExternal(Player* bot) const;
    /// The spell of the group cooldown order \a bot holds, accepted and not fired (0: none): `assigned_group_cooldown_spell`.
    uint32 AssignedGroupCooldown(Player* bot) const;
    /// The cast site: \a bot's external row cast \a info at \a target (SPELL_CAST_OK). Fires its order, or records an
    /// own cast. Returns the order id (0: no controller).
    uint64 FireExternalOrder(Player* bot, Unit* target, SpellInfo const* info);
    /// The aura hook: \a bot's ordered external \a spellId landed on \a target.
    void NoteExternalOutcome(Player* bot, uint32 spellId, Unit const* target);
    /// Whether the external planner covers \a bot's party: a defensive of its own that answers the hit goes before an external, with no hold.
    bool ExternalAfterOwn(Player* bot) const;
    /// Fills \a member's answers to the hit of \a view (\a player's projection): its own defensives, a heal, and what each external of \a agents does.
    void WeighAnswers(Player* player, BotTimeline::View const& view, uint32 nowMs, std::vector<BotExternalPlan::Agent>& agents, BotExternalPlan::Member& member) const;
    /// Whether a defensive of \a player's own is ready that keeps it above the floor.
    bool OwnAnswerReady(Player* player, BotRotationDsl::Program const& program, uint32 nowMs) const;

    // ---- Dispel orders (an instance with a controller; the orders are the dispel records of `BotInstanceController::OrderBoard()`) ---------------------------

    /// The controller's tick: reads each run party's members' dispellable debuff applications (Magic, Curse, Poison,
    /// Disease; a `bot_dispel_skip` aura or an encounter's carried aura still held keeps its application out) and the
    /// bots with an `assigned_dispel_target` row (their dispel spells, readiness and reach), sweeps the board, plans one
    /// order per application (`BotDispelPlan::PlanDispels`) and logs every state change (`Group.controller.order`, kind
    /// dispel). Requires the controller's lock.
    void PlanDispelOrders(BotInstanceController& controller, Map* map);
    /// The executor, every engaged tick: \a bot accepts its issued dispel order or refuses it with the reason, and
    /// refuses an accepted one it can no longer cast or its row has not cast in time.
    void RunDispelOrders(Player* bot);
    // ---- Battle res and personal defensive orders (an instance with a controller; the orders are the battle_res and
    // defensive records of `BotInstanceController::OrderBoard()`) ----------------------------------------------------------

    /// The controller's tick: plans the battle res orders (`BotBattleResPlan`: the dead members, the raisers with a battle
    /// res and their reach, the encounter's charges) and the defensive orders (`BotDefensivePlan`: each member's predicted
    /// hit from the timeline, its `self_deadly` defensives, the externals covering it), and logs every state change
    /// (`Group.controller.order`), the held battle res needs (`Group.controller.battle_res_hold`) and each predicted hit's
    /// result (`Group.controller.defensive_hit`). Requires the controller's lock.
    void PlanResourceOrders(BotInstanceController& controller, Map* map);
    /// The executor, every engaged tick: \a bot accepts its issued battle res order or refuses it with the reason, and
    /// refuses an accepted one it can no longer cast or has not cast in time.
    void RunBattleResOrders(Player* bot);
    /// The battle res \a bot may cast in combat: no answer where the lane does not plan its party (the assistant picks),
    /// an empty guid while it holds no accepted order, else the order's dead member.
    std::optional<ObjectGuid> BattleResOrderTarget(Player* bot) const;
    /// The cast site: \a bot's battle res \a spell was cast at \a target (SPELL_CAST_OK). Returns the order id.
    uint64 FireBattleResOrder(Player* bot, Unit* target, uint32 spell);
    /// \a bot cannot cast the battle res it has accepted (its reach, or its \a lineOfSight): the plan asks another raiser.
    void RefuseBattleResOrder(Player* bot, bool lineOfSight);
    /// The resurrect answer: \a target accepted (or declined) \a raiser's battle res request.
    void NoteBattleResOutcome(ObjectGuid raiser, Player* target, bool accepted);
    /// Whether \a dead leaves its resurrection request open for now (`BotBattleResRules::Accepts`). Called with no controller held.
    bool HoldsResurrection(Player* dead) const;
    /// The executor, every engaged tick: \a bot acknowledges its defensive orders and casts the accepted one whose fire
    /// time has come.
    void RunDefensiveOrders(Player* bot);
    /// The executor, every engaged tick, casting or not: \a bot casts the defensive that returns its health, and takes the health back, as the
    /// controller ordered (`BotDefensiveOrders::KeptCastOf`).
    void RunHealthReturn(Player* bot);
    /// Every engaged tick, casting or not, in a party: \a bot answers a hit at random members that would kill it at the health it has left
    /// (`BotDefensivePlan::AnswerThrow`). A tank's own orders answer its hits.
    void AnswerThrows(Player* bot);
    /// Whether \a bot's `self_deadly` rows wait for its defensive order (`BotDefensivePlan::Lane::Holds`).
    bool DefensiveOrderHolds(Player* bot) const;
    /// The defensive the bot is ordered to fire that \a cast would leave it without the resource for (`BotDefensivePlan::LeavesCost`); 0: none.
    uint32 DefensiveLeftShort(Player* bot, SpellInfo const* cast) const;
    /// The cast site: \a bot's defensive \a info was cast (an order's or a `self_deadly` row's). Returns the order id.
    uint64 FireDefensiveOrder(Player* bot, SpellInfo const* info);
    /// The executor, every engaged tick: \a bot acknowledges its lust order (or refuses it with the reason) and casts it
    /// once the pull plan's moment has come.
    void RunLustOrders(Player* bot);
    /// The executor of \a bot's burst orders, before its rotation's rows: the due step of its party's burst plan. True when it pressed one.
    bool RunBurstOrders(Player* bot);
    /// The healer \a bot uses its trinket that shields every member ahead of any other cast, near an enemy or not, once a raid damage window is so close
    /// that all the barriers just stand in time (`BotDefensivePlan::PartyShieldGoesFirst`): the window the trinket is planned for, or one its
    /// burst step comes before. True when it used it.
    bool RunPartyShield(Player* bot);
    /// The executor of \a bot's guard orders (`bot_dungeon_guard`), every engaged tick, casting or not: each due defensive, external, healing
    /// cooldown, health potion or healthstone, over the rotation. It breaks a cast of its own as `BotBurstPlan::BreaksCast` allows.
    void RunGuardOrders(Player* bot);
    /// Every engaged tick, casting or not: \a bot's heal to full (Lay on Hands) on the member of its party that dies without it
    /// (`BotBlowHeal::FullHealOn`), over a cast of its own.
    void RunFullHeal(Player* bot);
    /// Every engaged tick, casting or not: the last answer of a \a bot that dies at half its health or less, the ready defensive of its own that
    /// takes the most off what is expected (`BotDefensiveValue::LastAnswer`), whatever plan keeps it, over a cast of its own. Above half its health
    /// an immunity alone (`BotDefensiveValue::AnswersAt`).
    void RunLastAnswer(Player* bot);
    /// Out of combat: a healer heals the member of its party under a harmful periodic effect (`BotAftercare`). It stands up from its drink and
    /// stops its walk for a cast. True when it cast or waits for its global cooldown.
    bool RunAftercare(Player* bot);
    /// The member \a bot has to heal so; nullptr: none.
    Player* AftercarePatient(Player* bot) const;
    /// Whether \a bot's \a spell is kept for its next use in the guard plan: not while \a saved (the bot itself when null; any member of the
    /// party for a cooldown that covers it) dies by its projection. Called with the instance's controller held or not.
    bool GuardSpellHeld(Player* bot, uint32 spell, Player* saved) const;
    bool GuardItemHeld(Player* bot, BotBurstPlan::Action what) const;
    /// The healer's order for a timed blow (`BotBlowHeal`): each member that a hit the timeline knows would find with less than it takes.
    void PlanBlowOrders(BotInstanceController& controller, Map* map);
    /// Its executor, before the healer's rows: the heal that brings the members over in time. \a casting: while the healer casts, whether the
    /// cast is dropped for it.
    bool RunBlowOrders(Player* bot, bool casting);
    /// Whether \a bot has an open order to bring a member above what is about to kill it, and reaches it from where it stands.
    bool HealsForLife(Player const* bot) const;
    /// Whether a healer keeps its place to cast: `HealsForLife`, or it reaches a member that stands low while the auras on it go on taking its health.
    bool HealsFromPlace(Player* bot) const;
    /// The time until the next strike on two or more members of \a bot's party other than its tanks that the enemies' scripts and casts announce
    /// within \a withinMs; 0 with none.
    uint32 PartyStrikeInMs(Player* bot, uint32 withinMs);
    /// Whether \a bot's heal \a info, one with a cooldown, is kept for after such a strike (`BotBlowHeal::KeepsForStrike`). Every cast of a heal
    /// asks here, the blow orders' and the rows'. \a on: the member a row heals, which gets it all the same when it dies.
    bool HealKept(Player* bot, SpellInfo const* info, Player* on = nullptr);
    /// Whether a beacon of \a healer stands on \a member: a share of its heals on others reaches that member.
    static bool BeaconOn(Player const* healer, Unit const* member);
    /// Whether \a member dies within seconds, the healing under way counted, or falls.
    static bool DiesUnhealed(Player* member);
    /// Whether the creatures on \a member, no tank, take all its health in one instant (`BotPickUpRules::Instant`).
    bool FallsAtOnce(Player* member) const;
    /// Whether the rotation's own lust rows wait for \a bot's party's lust order (`lust_caster` reads false): the party's
    /// pull plan holds a lust entry not yet spent whose window is open, or a lust order of the party is open.
    bool LustOrderHolds(Player* bot) const;

    /// Whether the dispel rows' own walk (`dispel_target`, `dispel_candidate` ...) leaves \a member to the planner for
    /// \a bot: its party is planned and \a member has an open dispel order or a need the planner has yet to order, or only needs that
    /// are no work for a bot that is not a healer.
    bool DispelClaimed(Player* bot, Unit const* member);
    /// The accepted, unfired dispel order \a bot holds: its spell and the bearer (0 and null: none).
    std::pair<uint32, Unit*> AssignedDispel(Player* bot) const;
    /// What the ticks of that order's aura still take from the bearer until it ends, % of its maximum health (0: no order).
    double AssignedDispelLossPct(Player* bot) const;
    /// That order's aura and its caster (0: no order).
    std::pair<uint32, ObjectGuid> AssignedDispelAura(Player* bot) const;
    /// Whether \a bot's next global cooldown belongs to its ordered dispel: the aura takes all the health its bearer has left, and the spell
    /// is ready and reaches it.
    bool DeadlyDispelWaits(Player* bot) const;
    /// Casts that dispel ahead of the burst plan, the rows and the trinkets, or waits for the global cooldown before it; with \a casting it
    /// breaks a cast in progress that keeps nobody alive (`BotBlowHeal::DispelBreaksCast`). True when the tick is spent.
    bool RunDeadlyDispel(Player* bot, bool casting);
    /// The enrage a creature of \a entry gives the creatures round it when it dies (its SmartAI's cast on death).
    std::vector<BotEnrageRules::DeathEnrage> DeathEnrages(uint32 entry) const;
    /// The share of its damage that the enrages a dispel takes off add to each of \a creatures: those it carries and those the deaths of the
    /// others will give it (\a carried: the first alone).
    std::vector<double> DeathRages(std::vector<Creature*> const& creatures, bool carried = false) const;
    /// What the living \a members take an enrage off with (`enrage_target` rows).
    std::vector<BotEnrageRules::Remover> EnrageRemovers(std::vector<Player*> const& members) const;
    /// The enemy \a bot's \a spell takes the enrage off now, as the party's removals are shared out (`BotEnrageRules::Assign`); null: none is
    /// its own, or the deaths near an enraged enemy are worth the wait.
    Unit* EnrageTarget(Player* bot, uint32 spell) const;
    /// Milliseconds until the enrages of the enemies on \a bot add \a pct percent of one creature's damage or more together
    /// (`BotEnrageRules::SurgeSec`): 0 while they do, -1 when no death to come brings it.
    int32 EnrageSurgeMs(Player* bot, float pct) const;
    /// \a spell takes enrages off and the fight needs it for one: no stop order spends it.
    bool KeptForEnrage(Player* bot, uint32 spell) const;
    /// The cast site: \a bot's dispel cast \a info at \a target (SPELL_CAST_OK). Fires its order, or records an own
    /// cast. Returns the order id (0: no controller).
    uint64 FireDispelOrder(Player* bot, Unit* target, SpellInfo const* info);
    /// Casts the bot's ordered dispel, or waits for the global cooldown before it; false when it is on cooldown or the cast fails.
    bool CastAssignedDispel(Player* bot, uint32 spell, Unit* bearer, char const* before);
    /// The dispel effect (`Spell::EffectDispel`): \a dispeller's \a spellId tried \a attempts on \a target. Returns the
    /// order id of the cast's record (0: none).
    uint64 NoteDispelOutcome(Unit* dispeller, uint32 spellId, Unit* target, std::vector<BotDispelPlan::Attempt> const& attempts, bool triggered = false);
    /// \a aura ended on \a bearer (`Unit::_UnapplyAura`): its open dispel orders close.
    void NoteDispelAuraEnd(Player* bearer, Aura const* aura, uint8 removeMode);

    /// The `skipped_for_external` trace of the `self_deadly` gate.
    void NoteDefensiveSkippedForExternal(Player* bot, BotTimeline::View const& view);
    /// Whether the self defensive \a spell lowers the hit that makes \a bot's projection deadly: false when its effects are
    /// all read and none works on that hit's school and kind (a dodge chance against a magic leech).
    bool DefensiveAnswers(Player* bot, uint32 spell) const;
    /// \a target's projection with \a caster's \a info cast on it now (standing until \a endMs, 0: its whole length): false when it protects from nothing.
    bool ProtectionEffect(Player* caster, Player* target, SpellInfo const* info, uint32 endMs, BotTimeline::View& after) const;
    /// \a member's projection with the protection \a coverSpell that stands on it until \a coverEndMs taken off where the list does not count it.
    BotTimeline::View ViewUnderCover(Player* member, uint32 coverSpell, uint32 coverEndMs) const;

    /// Whether a loose creature in the taunt's reach comes before the tank's own \a victim, loose on \a on: the taunt is the other's.
    bool TauntsAnotherFirst(Player* bot, Unit* victim, Player* on) const;

private:
    void PlanBattleResOrders(BotInstanceController& controller, Map* map);
    /// The raisers that walk to a corpse no raiser reaches (\a held: out of reach), one for each.
    void PlanRaiseWalks(BotInstanceController& controller, Map* map, BotBattleResPlan::Snapshot const& snapshot,
        std::vector<BotBattleResPlan::Held> const& held, std::map<ObjectGuid, BotBattleResRules::Death> const& deaths);
    void PlanDefensiveOrders(BotInstanceController& controller, Map* map);
    void PlanLustOrders(BotInstanceController& controller, Map* map);

    // `UpdateBot` runs on all
    // `MapUpdate.Threads` at once, so no tick-path write may land in a container shared by two
    // bots without a lock. The per-bot state lives on the bot's own `BotAI`
    // (`BotRotationState`, reached through `StateFor`); what is left here is either loaded once
    // (`_strategies`, `_classDefaultSpec`, ...), cross-bot under its own narrow lock
    // (`_interruptMutex`), per-player but asked about *other* players (`_resurrectMutex`), or
    // written by operator/login paths and read on every tick (`_storedMutex`).
    /// Guards the process-wide `_kickBoard` and `_interruptInjected` (cross-bot by design: one bot's tick writes its
    /// party members' ranks and claims an enemy cast for the party). A leaf: taken after an instance controller.
    mutable std::mutex _interruptMutex;
    /// GameTime ms of the last sweep of the process-wide claims (`ReleaseStaleInterruptClaims`): once per world tick.
    std::atomic<uint32> _globalClaimsSweptMs{0};
    /// Bumped after every write to `_storedRotation` / `_storedStrategy`: a bot's `BotRotationState::Resolved` taken at
    /// another generation is resolved again.
    std::atomic<uint32> _resolveGeneration{1};
    /// The predicted casts each healer has already logged (healer guid -> caster guid,
    /// event id and due second), so one prediction is one `Combat.heal.enemy_timer` event. Every healer's map
    /// thread writes it.
    mutable std::mutex _predictLogMutex;
    mutable std::unordered_map<ObjectGuid, std::unordered_map<uint64, uint32>> _predictLogged;   // bot-state: teardown BotRotationMgr::StopBot
    /// Guards `_resurrectSpells`: `ResurrectSpellOf` asks it of *other* party members, humans
    /// included, so it is not the asking bot's own state.
    mutable std::mutex _resurrectMutex;
    /// Guards `_storedRotation`/`_storedStrategy`: read on every tick (shared), written by the GM
    /// commands and the login load (unique).
    mutable std::shared_mutex _storedMutex;
    /// Guards `_recentDamage`: every grouped player's hits write it from its map thread, and a bot asks it about the
    /// other members of its group (`top_damage_ally`).
    mutable std::mutex _recentDamageMutex;
    struct RecentDamageSum { double Amount = 0.0; uint32 AtMs = 0; };
    std::unordered_map<ObjectGuid, BotCastTiming::Loss> _lossOf;    // keyed by the struck creature, stale entries expire by time; bot-state: lock _recentDamageMutex
    std::unordered_map<ObjectGuid, RecentDamageSum> _recentDamage;   // keyed by the damaging grouped player, stale entries expire by time; bot-state: lock _recentDamageMutex

    /// The ticking bot's own state (its `BotAI`'s `BotRotationState`), or null when \a bot is
    /// not driven by a `BotAI` (a human, or a bot under a charm AI).
    static BotRotationState* FindState(Player const* bot);
    /// `FindState`, or a per-thread scratch state reset on every call when there is none, so a
    /// tick-path call site never needs a branch (the scratch behaves like a freshly logged-in bot).
    static BotRotationState& StateFor(Player const* bot);
    /// The once-per-(bot, key) log throttle every `_skipLogged[guid].insert(key).second` was.
    static bool SkipLogOnce(Player const* bot, uint32 key) { return StateFor(bot).SkipLogged.insert(key).second; }

    BotRotationMgr();
    ~BotRotationMgr();

    // --- the DSL's engine facts (`BotRotationDsl::TargetSource`) -----------
    //
    // One resolver for both rotation kinds: a pointer-shaped DSL gate asks here, and so does the
    // row-based walker's `switch (targetType)`, so a `lowest_ally` rule and a `lowest_ally` row
    // cannot pick different members.
    Unit* UnitFor(Player* bot, Unit* victim, BotRotationDsl::TargetKind kind, uint8 healBandPct = 100, uint32 healSpellId = 0) const override;
    uint32 EnemiesWithin(Player* bot, WorldObject* center, float range) const override;
    void CollectSet(Player* bot, Unit* victim, BotRotationDsl::Set set, std::vector<BotRotationDsl::Element>& out) const override;
    Unit* LowestHpOnMapFiltered(Player* bot, uint8 role, float range, uint32 mapId) const override;
    Unit* PeelTargetFiltered(Player* bot, float range) const override;
    /// A rotation reads `leaving` from the quest controller's target layer (the target block's
    /// own source answers it from the same state); `caught` and `reach` are the target block's only.
    int64 BotFactOf(Player* bot, BotRotationDsl::BotFact fact) const override;
    /// An enemy's `distance` from the bot; `pack` and `is_objective` are the target block's only.
    int64 ElementFactOf(Player* bot, Unit* unit, BotRotationDsl::ElementFact fact) const override;

public:
    /// The DSL's engine facts, for the target layer's own source to delegate to.
    BotRotationDsl::TargetSource const& DslSource() const { return *this; }

    /// How a member's projected health was reached - the words of the heal line.
    struct HealProjection
    {
        float NowPct = 0.0f;
        float ProjectedPct = 0.0f;
        float NetPctPerSec = 0.0f;          // healing received minus damage taken, % of max health per second
        float WindowDamagePct = 0.0f;       // the window's damage taken, % of max health
        float WindowHealPct = 0.0f;
        float WindowSeconds = 0.0f;         // the time the window actually covers (the rate's divisor, >= 1 s)
        uint32 WindowHits = 0;
        struct Cast
        {
            uint32 SpellId = 0;
            std::string Caster;
            float Pct = 0.0f;
            float InSeconds = 0.0f;         // a cast bar: to its end; a predicted cast: to its start
            // A predicted cast (a SmartAI timer of an engaged enemy), not a cast bar.
            char const* Source = nullptr;   // "update_ic" / "health_pct"; null = a cast bar
            float LandsInSeconds = 0.0f;    // a cast bar or predicted cast: its end plus the missile flight to the member
            uint32 SplitOver = 1;           // a random-hostile pick: the members the damage is split over
            bool Learned = false;           // the amount is the learned store's, not the SpellInfo estimate
            bool Halved = false;            // a party interrupt is ready for it
        };
        std::vector<Cast> Casts;            // the enemy casts landing on the member within the look-ahead
        float SwingPct = 0.0f;              // the melee swings due within the look-ahead, after armor
        float Swings = 0.0f;                // fractional with the predicted casts on (the swing rate)
        // / 997: the loss term, `max(rate x look-ahead, due casts + predicted casts + swings)`.
        bool IncomingPredict = false;       // Bot.Heal.IncomingPredict: the terms below are the projection's
        float DamageRatePctPerSec = 0.0f;   // the window's damage rate, the window's first hit excluded
        float HealRatePctPerSec = 0.0f;
        float RateLossPct = 0.0f;           // damage rate x look-ahead
        float EventsLossPct = 0.0f;         // the events on the health scale: (casts + swings + arriving swings + periodic) x
                                            // the health share + the member's own Stagger ticks
        float LossPct = 0.0f;
        float RandomHitPct = 0.0f;          // the hardest hit within the look-ahead at random members, in full if it falls on this one
                                            // (health scale): one that kills it projects 0
        float CastPct = 0.0f;               // cast bars + predicted casts within the look-ahead (before absorbs)
        float ArrivingPct = 0.0f;           // the swings of the attackers still walking in, from their arrival (before absorbs)
        float ArrivingSwings = 0.0f;
        uint32 Arriving = 0;                // attackers on the member out of reach that arrive within the look-ahead
        float PeriodicPct = 0.0f;           // the ticks of the enemy periodic damage auras already on the member (before absorbs)
        float PeriodicPhysicalPct = 0.0f;   // the physical part of PeriodicPct (bleeds)
        float StaggerPct = 0.0f;            // the member's own periodic damage ticks (a Brewmaster's Stagger pool)
        float OwnShieldPct = 0.0f;          // a tank's live absorbs on itself (`BotTankTools::LiveShield`)
        float OwnHealPct = 0.0f;            // the heal a tank can give itself now (`BotTankTools::ReadyHeal`), its spell below
        uint32 OwnHealSpell = 0;
        float HealthShare = 1.0f;           // applied / (applied + absorbed) of the member's physical hits (`BotHealProjectMath::FirstShare`)
        float HealthShareOther = 1.0f;      // the same of its other hits (magic): the casts and the non-physical periodic damage
        float StaggerLeft = 1.0f;           // the Stagger ticks' scale: the member's scored forecasts, else the Purifying Brew it has coming
        float HitsScale = 1.0f;             // the hits' scale: how the member's forecasts of them scored (`BotHealPredict::ForecastScale`)
        float SurePct = 0.0f;             // the part of the hits certain to land, on the health scale: `HitsScale` is not applied to it
        uint32 LookAheadMs = 0;
        std::string PeriodicText;           // each periodic aura counted: spell, caster entry, amount x ticks, next tick
    };

    /// \a member's health percent `Bot.Heal.PredictMs` ahead, as \a bot's party-heal
    /// pick ranks it: the health now, minus the net loss rate of the member's rolling 5 s window
    /// (`BotHealPredict`) over the look-ahead, minus every enemy cast in progress that lands on
    /// the member within the look-ahead, minus the melee swings due on it within the look-ahead.
    /// Clamped to 0..100. With the key at 0 it is the health now. \a out, when given, receives
    /// the terms (the log path; the pick itself passes null and allocates nothing).
    /// \a lookAheadMs: the look-ahead (0 = `Bot.Heal.PredictMs`); \a listCasts: \a out receives each cast (the heal line).
    float ProjectedHealthPct(Player const* bot, Unit* member, HealProjection* out = nullptr, uint32 lookAheadMs = 0,
        bool listCasts = true) const;
    /// The hits at random members that land on \a member within \a horizonMs if it is drawn (the timeline's predicted casts split over the
    /// members), and what already flies at it, as one hit.
    std::vector<BotDefensivePlan::ThrowRisk> ThrowRisksOf(Unit* member, uint32 horizonMs) const;
    /// The hardest of them, % of the member's maximum health after the absorbs that stand; 0 with none.
    float RandomHitPct(Unit* member, uint32 horizonMs) const;
    /// The party gate `party_incoming_pct(ms)`: the sum over \a bot's alive party members on its map of each one's projected
    /// health loss within \a lookAheadMs (`HealProjection::LossPct`, % of that member's maximum health).
    float PartyIncomingPct(Player const* bot, uint32 lookAheadMs) const;
    /// The party gate `party_taken_pct(ms)`: the sum over \a bot's alive party members within 40 yards of the damage each one took
    /// in the last \a windowMs, the absorbed part included (`DamageTakenHistory`, % of that member's maximum health).
    float PartyTakenPct(Player const* bot, uint32 windowMs) const;
    /// The health \a member really lost in the last 5 s (`BotHealPredict::Window`; absorbs and Stagger left out), percent of its maximum.
    static float LostPct(Player const* member);
    /// The party gate `party_lost_pct`: the sum of `LostPct` over \a bot's living party members on its map.
    float PartyLostPct(Player const* bot) const;
    /// The party gate `pack_arrivals(ms)`: the creatures attacking a member of \a bot's party from out of their reach that
    /// arrive within \a withinMs (the timeline's melee streams, `BotTimeline::Entry::ArriveMs`).
    uint32 PackArrivals(Player const* bot, uint32 withinMs) const;
    /// One `Combat.heal.projection` event per party member, at most once a second per healer, while \a bot is in combat.
    void LogPartyProjection(Player* bot) const;

    /// The enemy damage landing on \a member within \a horizonMs, % of its max health:
    /// every cast bar of an engaged enemy and, with `Bot.Heal.IncomingPredict`, every cast its
    /// SmartAI timers predict (SMART_EVENT_UPDATE_IC, SMART_EVENT_HEALTH_PCT). One victim
    /// classifier for both (single target, area, random-hostile split). \a out receives each cast.
    /// The `target_incoming_pct(ms)` gate and the projection's cast terms.
    /// \a out lists every cast landing within \a horizonMs; the sum counts only those landing within
    /// \a sumWithinMs (default: the horizon) - the heal line lists the predicted casts of the longest
    /// lead time while the projection counts its own look-ahead.
    float IncomingCastPct(Player const* bot, Unit* member, uint32 horizonMs, std::vector<HealProjection::Cast>* out = nullptr,
        uint32 sumWithinMs = std::numeric_limits<uint32>::max()) const;

    /// The part of `IncomingCastPct` that is certain to land on \a member: the casts of a boss that hit it whatever the party does (no
    /// kick, no draw among several members, no cone it walks out of, no chance below 100) and the strikes of a creature that burns the party, before absorbs.
    float SureCastPct(Unit* member, uint32 horizonMs) const;

private:
    /// The per-call computation (the enemy set and `CollectPredictedCasts` per reader),
    /// the path `Bot.Timeline.Enable = 0` keeps.
    float IncomingCastPctLegacy(Player const* bot, Unit* member, uint32 horizonMs, std::vector<HealProjection::Cast>* out,
        uint32 sumWithinMs) const;

    /// One `Combat.heal.enemy_timer` event per predicted cast and healer - the caster, its SmartAI
    /// event, the time to the cast and to its hit, and each party member it lands on with its share.
    void LogPredictedCast(Player const* bot, Unit* caster, uint32 spellId, char const* source, uint32 eventId,
        int32 smartTarget, uint32 dueMs, uint32 landMs, float hpPct, uint32 bandPct, float drainPctPerSec,
        Group const* group, float maxDist) const;

public:

private:
    /// Play one DSL rotation: the first rule whose guard is true and whose action resolves acts, and
    /// the tick ends with it. `false` when no rule acted.
    bool RunDslRotation(Player* bot, BotRotationDsl::Program const& program, bool debug);
    /// The encounter tactic step: for the tactic rules of the policy engaged near the bot that ask for its role, the
    /// first ability of its class and spec for the verb that has a target needing it is cast through `RunDslRotation`
    /// (one rule, `cast <id> tactic_target` or `self` for an area round the bot), so it meets the rotation's gates.
    /// `true` when one was cast.
    bool RunEncounterTactics(Player* bot, bool debug);
    /// The tactic executor on a map with a controller: \a bot acknowledges its tactic orders and fires the accepted one
    /// whose time has come (`cast`: it cast). With \a ackOnly (every tick, before the casting check) it only acknowledges
    /// and stops its own cast or channel for a link that is due. `false` when the map has no controller (the bot picks
    /// its own targets).
    bool RunTacticOrders(Player* bot, Creature* boss, bool debug, bool& cast, bool ackOnly = false);
    /// The `Combat.rotation.idle` event of an in-combat tick that cast nothing.
    void NoteRotationIdle(Player* bot, uint32 now);

    /// **post-cast verification**. `Unit::CastSpell` returning
    /// `SPELL_CAST_OK` means the *cast* was accepted, not that the effect landed: an immune
    /// target, a heal on a full-health member or an effect the core swallows all return `OK` and
    /// change nothing, which from the log looks exactly like a working rotation. One check is
    /// queued per successful cast and resolved a few hundred ms later against the same ground
    /// truth MidnightBotAI's `ND DAMAGE` probe read - a health delta or an aura - so "the cast
    /// landed" and "the cast silently did nothing" stop looking identical. Cheap and off the hot
    /// path: one small record per pending cast, one `ObjectAccessor::GetUnit` when it comes due,
    /// no DB and no packet work.
    using PendingCast = BotRotationState::PendingCast;

    /// (the per-bot queue is `BotRotationState::PendingCasts`.)
    /// **the core's own outcome for a cast it decided to miss on
    /// one unit**. `Spell::TargetInfo::PreprocessTarget` (`Spell.cpp`) has the answer already
    /// computed: the roll `AddUnitTarget` made (`MissCondition`, `Spell.h`) as refined by
    /// `PreprocessSpellHit`'s immunity/evade. It hands that one value here, so the verification
    /// line above can name `SPELL_MISS_MISS`/`SPELL_MISS_RESIST`/`SPELL_MISS_IMMUNE` instead of
    /// lumping a legitimate miss in with "the core applied nothing measurable". One small record
    /// per *missed* target, nothing at all on a hit, and no work at all for a non-bot caster.
    using ObservedMiss = BotRotationState::ObservedMiss;

    /// Queue the ground-truth check for one accepted rotation cast. \a site is
    /// the emitting `__FILE_NAME__ ":" __LINE__` literal captured at the cast call.
        /// What finishers spend beside the primary power: a Death Knight's ready runes, combo points, Holy Power, Chi, soul shards, essence; -1 without one.
        static int32 SecondPower(Player const* bot);
    void QueueCastVerification(Player* bot, Unit* target, uint32 spellId, SpellInfo const* spellInfo, char const* site, uint64 healthBefore,
        int32 powerBefore = -1, int32 secondPowerBefore = -1, int64 poolBefore = -1, char const* orderedBy = nullptr);

public:
    /// Casts \a info at \a target for an order and queues the same check as a rotation cast's: its row names the order (\a orderedBy, a literal). A
    /// cast whose own row already counts as one (a heal ahead of a blow, the lust) does not come through here.
    SpellCastResult CastOrdered(Player* bot, Unit* target, SpellInfo const* info, char const* orderedBy);
private:

    /// Resolve the checks that came due for \a bot and log each one: the effect landed (a health
    /// delta, or the aura), or it did not - naming the spell, the target and the `file:line` that
    /// issued the cast. The landing case logs at debug (it reaches `Bots.log`), the silent no-op
    /// at info.
    void VerifyPendingCasts(Player* bot);

    /// Persist a bot's rotation override (spec + strategy; the row is the one
    /// override interface).
    void SaveBotRotation(ObjectGuid guid, uint32 specId, std::string const& strategy);

    /// One `PartyMember` step's answer: the member to heal and the words for the
    /// log - why it was that one, or, when there is none, why there was none.
    /// Plain data: the per-tick path must not allocate.
    struct HealPick
    {
        Unit* Target = nullptr;
        std::string_view Why;      // "it is the party's tank" / "it is a player" / "it is a healer" / "it has the highest urgency score"
        std::string_view Reason;   // set when Target is null: what ruled everyone out
        uint32 Candidates = 0;     // how many members passed every gate
        // The pick's own health now and projected, and the member the health now alone
        // would have picked (the same filters, banded and scored on the health now) - the
        // `heal predict:` line's "the projection changed the pick".
        float TargetNowPct = 0.0f;
        float TargetProjectedPct = 0.0f;
        Unit* NowPick = nullptr;
        float NowPickNowPct = 0.0f;
        float NowPickProjectedPct = 0.0f;
    };

    /// The party member a `party_member`-targeted rule should be cast on (the DSL target `BotRotationDsl::TargetKind::PartyMember`,
    /// the reference's native `target_type = 3` rows). Skips dead and other-map members, anyone
    /// at or above the rule's band (\a healBandPct, taken from the rule's own
    /// `target_hp_pct <= N` gate - a heal on a unit that is not hurt is the
    /// overheal the band exists to prevent), anyone already the target of a heal
    /// in flight (the reference's anti-overheal gate), and anyone out of
    /// the bot's heal reach (`HealRange`). Among what is left the highest urgency score wins
    /// (`BotHealProjectMath::HealUrgency`: the projected missing health, a share of what is missing now, and a few points for the tank, a
    /// real player and the healer); ties keep the first member the group walk reached. The bot itself is a party member like any other.
    /// A \a healSpellId that heals some members for more (`HealsForMore`) prefers them while nobody else is in danger (`BotHealProjectMath::TakesBonusMember`).
    /// A \a healSpellId that only restores health at once skips a member it finds no missing health on when it lands
    /// (`BotHealProjectMath::HealLandsWithRoom`): the projection ranks the hurt, it does not call for a heal at full health.
    HealPick ResolvePartyHealTarget(Player* bot, uint8 healBandPct, uint32 healSpellId = 0) const;
    /// Whether a talent of \a bot makes its heal \a spellId larger on \a member: Moment of Compassion 387786, Flash of Light on a bearer of the
    /// paladin's beacons.
    static bool HealsForMore(Player const* bot, uint32 spellId, Unit const* member);

    /// The enemy a `untaunted`-targeted rule is cast on: an
    /// enemy attacking a party member that this bot neither holds (no threat on
    /// it) nor is the victim of - Voidspark's `untaunted_enemy(range)`. Healer
    /// attackers first, then the other members', then the bot's own, nearest
    /// first within each group, and never one outside `range`. Null when every enemy of the fight is already held by this bot.
    Unit* ResolvePeelTarget(Player* bot, float range) const;
    /// How urgent \a mob, whose victim is the member \a on, is for the tank \a bot (null: no tank lives).
    BotPickUpRules::Loose LooseFactsOf(Player* bot, Unit* mob, Player* on) const;

    /// Whether someone else in the bot's party is already casting a heal at
    ///  target: the "a heal is in flight on them" half of the anti-overheal
    /// gate, for the heals that leave no aura to test (a direct heal). The same
    /// test `mod-playerbots`' `IsTargetOfSpellCast` makes; a real player's cast
    /// counts, so a bot healer does not double-heal what the human is healing.
    bool IsHealInFlightOn(Player* bot, Unit* target) const;

    /// What the swap's rotation walk refused the member it asked about (the clock half):
    /// the first rule the *global* cooldown alone held back, and
    /// how much of that cooldown was still running. A rule held back by its own
    /// cooldown, a band, an aura or a power gate is not recorded - none of those is
    /// a clock a swap can beat - so a non-zero `SpellId` here means exactly "the
    /// rotation did have a rule for it, and the clock is what refused it", which is
    /// what the decline line prints instead of the bare `spell 0` that read as "no
    /// rule of the rotation at all" (`docs/evidence/232-heal-swap-verify-b`).
    struct RotationHealRefusal
    {
        uint32 SpellId = 0;
        uint32 GcdLeftMs = 0;
    };

    /// Heal swap policy: the healer's in-flight cast-time heal
    /// is cancelled when a party member has fallen at least
    /// `Bot.Heal.SwapDeltaPct` percentage points below the member that cast is
    /// aimed at and the rotation's next heal for it is an instant one - the healer
    /// re-aims in the same tick instead of finishing a heal the party no longer
    /// needs. An instant whose *own* global cooldown is still running counts as
    /// available while that cooldown ends before the in-flight cast would have
    /// landed: every instant heal shares the cast's cooldown category, so the
    /// "off the global cooldown" test alone refuses all of them until the cast is
    /// nearly in, while a 2000 ms cast leaves 500 ms of room. Returns true when a
    /// cast was cancelled. Gated by
    /// `Bot.Heal.SwapEnabled` (default 0), and bounded by `Bot.Heal.SwapFloorMs`
    /// (how much of the cast must be left), `Bot.Heal.SwapDeltaPct` and
    /// `Bot.Heal.SwapIntervalMs` (the minimum gap between two cancels).
    ///
    /// `NextRotationHeal` is its instant-only half and its clock half: the rule
    /// \a program would put on \a target next - the first rule whose action is a
    /// heal that can land on another party member and whose own guard (band, aura,
    /// power, combat) is true with that member as its target, in range and in line
    /// of sight, and ready: off the spell's own cooldown, and off the *global*
    /// cooldown or - for a swap (\a gcdBeforeMs > 0, the in-flight cast's remaining
    /// time) - within it, i.e. an instant whose cooldown ends before that cast would
    /// have landed still puts its heal in earlier. 0 keeps the per-tick loop's own
    /// rule (a running global cooldown is "not next"). Null when no rule of the
    /// rotation can; \a refusal then names the rule the clock alone held back, if that
    /// is what it came to.
    SpellInfo const* NextRotationHeal(Player* bot, BotRotationDsl::Program const& program, Unit* target,
        uint32 gcdBeforeMs = 0, RotationHealRefusal* refusal = nullptr) const;

    bool TryHealSwap(Player* bot, uint32 now);

    /// The party member a resurrection is cast on.
    ///
    /// A new target *kind* was the wrong shape for this one: every rotation target
    /// kind is a unit the rotation then casts at (`Enemy`, `PartyMember`,
    /// `LowAlly`, ...) and the rotation's vocabulary is the compiled Single Button
    /// Assistant data, which carries no resurrection - and which class can raise
    /// whom is not per-spec data to author per class either. What *is* per-bot data
    /// is the bot's own spellbook, so the two halves the feature needs are read off
    /// it instead: the spells the bot has learned whose effects are the core's two
    /// answerable resurrect effects (`SPELL_EFFECT_RESURRECT` -
    /// `Spell::EffectResurrect`, `SpellEffects.cpp:3675`; `SPELL_EFFECT_RESURRECT_WITH_AURA`
    /// - `Spell::EffectResurrectWithAura`, `:5394`; `EffectResurrectNew` has no
    /// entry in the effect table in this revision, so it cannot be reached), split
    /// by the spell's own `SPELL_ATTR0_NOT_IN_COMBAT_ONLY_PEACEFUL` flag
    /// (`SpellInfo::CanBeUsedInCombat`): the flagged one is the class's
    /// out-of-combat resurrection, the unflagged one its battle res (druid
    /// Rebirth, death knight Raise Ally, ...). No spell id is written down
    /// anywhere, so a class's rank, spec variant and future spells come for free.
    struct ResurrectSpells
    {
        uint32 OutOfCombat = 0;    // the class's out-of-combat resurrection (the game refuses it in combat)
        uint32 BattleRes = 0;      // a resurrection the game allows in combat
        bool Scanned = false;
        uint32 LastScanMs = 0;     // throttle for the rescan of a bot that knows none
    };

    /// The resurrection spells a player carries (see `ResurrectSpells`), scanned
    /// from its spellbook on first use and rescanned when a cached one is no longer
    /// known (a level-up, a spec change, or a `.bots` grant) - or, for one that
    /// knows none, at most once a minute.
    ///
    /// Two callers ask, for two different reasons: the assistant casts from it, and
    /// the dungeon death rule's release-vs-wait decision asks it of every alive
    /// party member - a human member exactly as a bot, since a
    /// party may hold both and the corpse must wait for whichever of them can
    /// actually raise it. It reads the spellbook only: a bot knows its class
    /// resurrection the way a player does, from the core's skill-line grants.
    ResurrectSpells GetResurrectSpells(Player* bot);   // by value, under `_resurrectMutex`

    /// Raise a dead party member with a resurrection the bot
    /// itself knows, at most one cast per tick - "the rotation cannot reach a
    /// corpse" was the whole defect (every friendly target kind of the rotation skips
    /// the dead), and a battle res mid-fight is the same gap on the other side of
    /// combat.
    ///
    /// Only inside an instance party, like the healer and peel kinds : outside one, a dead groupmate is the corpse recovery's business.
    /// The bot is alive by construction (`UpdateBot` returns for a dead one), never
    /// its own target, and the member picked is on the bot's map, inside
    /// its resurrect reach (`ResurrectRange`) and not already carrying a request the core would
    /// refuse (`Player::IsResurrectRequested` - one pending request at a time).
    /// \a inCombat is the bot's own combat state: in combat only a spell the game
    /// allows there is considered (the battle res), while out of combat the class's
    /// out-of-combat resurrection comes first and a battle res is the fallback for
    /// a class that has nothing else (a druid's Rebirth works out of combat too).
    /// The encounter's battle-res allowance is deliberately *not* re-implemented
    /// here: the core's own `SPELL_ATTR8_ENFORCE_IN_COMBAT_RESSURECTION_LIMIT`
    /// check refuses the cast once the instance's charge is spent, and
    /// `BotMgr::AcceptResurrectRequest` spends it - "one battle res per encounter"
    /// is the game's rule, not a second one beside it.
    ///
    /// @return true when a resurrection was cast this tick.
    bool TryResurrectPartyMember(Player* bot, bool inCombat);

    /// What the last heal decision each bot logged was, so the decision is logged
    /// when it *changes* (a new target, a new reason) rather than once per
    /// rotation tick - and so both halves of the anti-overheal gate ("nobody is
    /// below the band", "they already carry it / a heal is in flight") are
    /// visible in the log without turning a debug switch on.
    /// (per bot, `BotRotationState::HealLog`.)
    using HealLogState = BotRotationState::HealLogState;

    /// The core's recorded hit result for one queued cast, if it named one (see `ObservedMiss`).
    /// Erases the record it returns so a later check cannot read it twice; entries older than the
    /// window are dropped here, so the queue cannot grow without the casts that feed it.
    /// Takes `BotRotationState::ObservedMissLock` itself.
    static SpellMissInfo TakeObservedMiss(BotRotationState& state, ObjectGuid target, uint32 spellId);

    /// Each player's resurrect spell cache, from its own spellbook
    /// (`GetResurrectSpells`), keyed by guid and dropped on logout. Not on `BotAI`: it is asked
    /// of *other* party members, humans included - guarded by `_resurrectMutex`.
    std::map<ObjectGuid, ResurrectSpells> _resurrectSpells;   // bot-state: teardown BotRotationMgr::StopBot

    using DerivedSpells = BotRotationState::DerivedSpells;   // per bot, on `BotAI`

    /// Out-of-melee accounting: what one bot's current fight
    /// spent out of melee reach of its victim. The number the A/B compares (the
    /// native tank's rotation is skipped out of reach; a strategy whose rows close
    /// the gap spends less of the fight there), so it is kept per bot and logged
    /// on the transitions - into reach, and out of the fight - plus a periodic
    /// re-statement while the bot stays out.
    using MeleePosture = BotRotationState::MeleePosture;   // per bot, on `BotAI`

    /// The rotations, one per strategy: the SQL rows are cached
    /// here at startup, keyed by `bot_strategy.name`.
    std::map<std::string, BotStrategy> _strategies;
    /// Load order, so the loader line and the first-strategy fallback are stable.
    std::vector<std::string> _strategyOrder;
    /// The config default (`Bot.Rotation.Strategy`), resolved against what is
    /// loaded: a name the table does not carry falls back to the first strategy.
    std::string _defaultStrategy;

    std::map<uint8, uint32> _classDefaultSpec;
    std::map<ObjectGuid, uint32> _storedRotation;   // bot-state: kept _storedMutex the persisted rotation override (character_bot_rotation), also set offline by the GM command
    /// Per-bot strategy override (`""` = the config default), `character_bot_rotation.strategy`.
    std::map<ObjectGuid, std::string> _storedStrategy;   // bot-state: kept _storedMutex the persisted strategy override (character_bot_rotation), also set offline by the GM command
    // (the per-bot throttle `_nextActionMs` is `BotRotationState::NextActionMs`.)

    /// The kick board (interrupt ranks, interrupt claims by victim, step-in walks, the kick engage clock, the list
    /// each party's kick assignment last ran for) is per instance: the instance controller's copy on an instance map
    /// that has one, this process-wide copy under `_interruptMutex` otherwise (`KickBoardOf`; the rule is in
    /// `BotInstanceController`). `StopBot` drops a bot's rank, step-in and engage clock from both.
    std::unique_ptr<BotKickBoard> const _kickBoard;
    /// The kick board of the map \a object stands on, locked.
    BotBoardRef<BotKickBoard> KickBoardOf(WorldObject const* object) const;

    // Fault injection: cast ids whose first claim already simulated a miss
    // (`Bot.Debug.InterruptClaimMiss`), by cast id, value the injector's own expiry, so a later
    // taker of the same cast instance really casts. Pruned with the claims.
    std::map<ObjectGuid, uint32> _interruptInjected;   // bot-state: lock _interruptMutex

    // The heal swap's per-bot clock (`_lastSwapCastId`/`_nextSwapMs`), the skip-reason
    // log throttle (`_skipLogLevel`/`_skipLogged`) and the refusal throttle (`_refusalLogged`) are
    // `BotRotationState` fields on the bot's own `BotAI`.
    bool _loaded = false;
    /// The compiled default `ready` condition, the fallback of `IsReadyForCombat`.
    BotRotationDsl::Program _defaultReady;
};

#define sBotRotationMgr BotRotationMgr::instance()

#endif // TRINITYCORE_BOT_ROTATION_MGR_H
