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

#ifndef TRINITYCORE_BOT_ROTATION_DSL_H
#define TRINITYCORE_BOT_ROTATION_DSL_H

#include "Define.h"
#include "Position.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

class Aura;
class Player;
class Unit;
class WorldObject;

/// The rotation DSL, parsed and evaluated.
///
/// The rotation of a `characters.bot_rotation_strategies` row is **text**: one rule
/// per line, `when <expr> -> <action>`, first match wins, `#` starts a comment.
/// The grammar is `contrib/bots/rotation-dsl/dslcheck.py` (the reference parser,
/// which also checks every rule the compiler publishes) and the gate vocabulary
/// is `contrib/bots/rotation-dsl/dsl_vocab.py` (`GATES`); this module is the one
/// reader of that text - parse once at load into a compact tree, evaluate per
/// tick, no per-strategy C++ class and no re-parsing.
///
/// Two shapes of "no answer" are kept apart, because they read very differently
/// in the log:
///   * a rule the *parser* cannot read (a stray token, an action verb the grammar
///     does not carry, a gate or symbol no engine predicate answers) is refused at
///     load with the line number and the strategy/spec it came from - the
///     all-or-nothing discipline the voidspark compiler's `refusals.md` follows,
///     and the reason a typo can never silently drop a rule from a rotation, nor a
/// gate quietly read as "false";
///   * a *gate* that is false, or an action whose target cannot be resolved on
///     this tick (no untaunted enemy to taunt, no ally to intervene on), skips the
///     rule and moves to the next one.
///
/// The vocabulary has three tables on the engine side, and the root-repo
/// `dslcheck.py --check-engine` compares its declared copy against all three: `GATES[]`,
/// `SYMBOLS[]`/`SETS[]`, and `DERIVED_SPELLS[]` - the last one for the names whose value is a
/// function of the bot (`DerivedSpell`) rather than a constant.
namespace BotRotationDsl
{
    /// Where an action puts its spell / where a `start_attack` chain looks. The
    /// names are the grammar's own `target` production (`dslcheck.py`'s
    /// `TARGETS`); the resolution of each kind against the game is the engine's
    /// (`TargetSource`), so the parser stays free of the game and there is still
    /// exactly one resolver.
    enum class TargetKind : uint8
    {
        None,            // no explicit target: the action casts on the caster
        Victim,          // the bot's current victim
        CurrentTarget,   // ... the same unit under the grammar's other name
        Untaunted,       // an enemy on a party member this bot holds no threat on
        Interruptible,   // the victim, while it casts something interruptible
        Kick,            // the kick target (the victim, when it is interruptible)
        LowestAlly,      // the party's lowest-health member below the rotation's band
        LowestManaAlly,  // the party's lowest-mana caster
        GroupTank,       // the party's tank
        Attacker,        // a hostile unit already attacking the bot (nearest first)
        NearbyEnemy,     // a hostile unit nearby (nearest first)
        Self,            // the bot itself
        Focus,           // the bot's selected target, when it is attackable
        /// `party_member`: the member a heal lands on - the party's tank while it is inside the
        /// rule's band, else the member with the lowest health, skipping anyone not actually hurt,
        /// who carries the rule's aura-missing aura, or who is already the target of a heal in
        /// flight (`BotRotationMgr::ResolvePartyHealTarget`, which native's healer rotations reach
        /// through this same kind).
        PartyMember,
        // A gate-only kind (not a grammar target): the selector the engine resolves for the
        // bare `dispel_candidate` (`dead_member`/`dead_member_priority` stay out of
        // this enum - their map-aware scans live in `GateValue`).
        DispelCandidate,
        /// A generic `at <pointer-gate>` target: the action carries the gate
        /// expression in `Action::TargetExpr` and the play path resolves it through
        /// `ResolveUnitGate`. This is **not** a unit selection of its own, so `TargetKind` stays a
        /// cache index the `Context` knows nothing new about.
        PointerGate
    };

    /// The action verbs of the grammar (`dslcheck.py`'s `ACTIONS`): `cast`, `cast_at`, `pet_cast`,
    /// `start_attack` (the family's original surface) plus `noop` (the mapper's
    /// `DoNothing`, an idle rule that consumes the tick and blocks later rules) and `cancel_cast`
    /// (the heal-swap's `DoCancelHealForSwap`, dropping an in-flight cast).
    // `Engage` and `Rest` are the target blocks' verbs: a rotation refuses them and a
    // target block refuses every other verb but `noop` (`ParseMode`).
    // `UseItem` is a rotation verb: `use_item <category>` uses a bag consumable on the bot.
    // `CancelChannel` is a rotation verb: `cancel_channel` ends the bot's current channel
    // and stands it up from a food / drink aura.
    // `UseTrinket` is a rotation verb: `use_trinket` uses the first ready on-use effect of the bot's equipped trinkets.
    enum class ActionKind : uint8 { Cast, CastAt, PetCast, StartAttack, Noop, CancelCast, Engage, Rest, UseItem, CancelChannel, UseTrinket };

    /// A rotation plays casts; a target block only engages, rests or holds (`noop`).
    enum class ParseMode : uint8 { Rotation, Targeting };

    struct Expr;   // defined below; `Action` carries a gate expression for `at <pointer-gate>`

    /// A **derived** spell: a name in spell-id position whose value is not a constant but a fact
    /// about the bot casting it, resolved per bot at evaluation time (`BotRotationMgr::
    /// ResolveDerivedSpellId`, which the engine's `DERIVED_SPELLS[]` table names). `taunt` is the
    /// first one: the bot's own class taunt, discovered from the class-ability data instead of
    /// written down per class, exactly the way the resurrect assistant discovers its spell.
    ///
    /// A derived name is *not* a `Symbol`: `SYMBOLS[]` is compile-time constants (the same value for
    /// every bot), a derived value is a function of the bot. Nothing in the tree may assume the
    /// two are interchangeable - `CollectSpellIds` cannot see a derived id at load (it does not
    /// exist yet), which is why a rotation that uses one records the reference (`Program::
    /// ReferencesDerived`) and the id is resolved and taught at runtime instead.
    enum class DerivedSpell : uint8
    {
        None = 0,
        Taunt,      // the bot's class taunt (the id the rotation's `cast taunt` action casts)
        // the value-helper picks (mapper spec §1.3). Each name resolves per bot
        // to the first variant of an ordered pair the bot actually knows (`ResolveDerivedSpellId`),
        // the way `taunt` resolves the class ability.
        DemonSpikes,
        FieryBrand,
        FelDevastation,
        SigilOfFlame,
        ThrowGlaive,
        Corruption,
        Soulstone,
        Immolate,
        Shadowstep,      // known && ready, else 0
        RollTheBones,    // known && ready, else 0
        ShurikenStorm,   // known && ready, else 0
        Bloodlust,       // Bloodlust else Heroism
        BladeDance,      // Havoc variant when known && ready, else base
        Count
    };

    struct Action
    {
        ActionKind Kind = ActionKind::Cast;
        /// The literal spell id, or 0 when \a Derived names the spell instead (`cast taunt`): the
        /// parser stores one or the other, never both.
        uint32 SpellId = 0;
        /// The derived spell this action casts (`DerivedSpell::None` for a literal id).
        DerivedSpell Derived = DerivedSpell::None;
        /// The action's target. `cast_at <id> at <target>` keeps the grammar's
        /// position form and is played as a plain `cast` (the fallback the
        /// grammar documents): a position is not a unit, and the engine's cast
        /// machinery takes units.
        TargetKind Target = TargetKind::None;
        /// `start_attack a else b else c`: the ordered chain; the first kind that
        /// resolves to a unit wins.
        std::vector<TargetKind> Chain;
        /// A generic `at <pointer-gate>` target: the gate expression the action
        /// points at, null for a named `Target` kind. Resolved by `ResolveUnitGate`.
        Expr const* TargetExpr = nullptr;
        /// `empower N` - the rank an empower spell is released at; 0 = max (the core's own release).
        uint8 EmpowerRank = 0;
        /// `pool` - on `cast` only: when the rule's gates pass and the bot lacks the power
        /// the spell costs, the tick ends on this rule (no lower rule spends the power it waits for)
        /// and the executor holds one `Combat.rotation.pool` span open until the cast or the rule drops.
        bool Pool = false;
        /// `rest <pct>` - the health the rest holds the bot until.
        uint8 RestPct = 0;
        /// `rest mana <pct>` - the rest holds on the bot's mana instead of its health.
        bool RestMana = false;
        /// `rest ready` - the rest holds until the bot's `ready_for_combat` condition is true.
        bool RestReady = false;
        /// `use_item <category> [spell]` - the BotConsumables::Category byte.
        uint8 ItemCategory = 0;
        /// The named item: the on-use spell of the one the rule takes when the bot carries it, 0 for the strongest.
        uint32 ItemSpell = 0;
    };

    /// One AST node. The tree is owned by the `Program` that parsed it and is
    /// read-only once loading is done (`Expr` holds pointers into the pool).
    struct Expr
    {
        enum class Kind : uint8
        {
            Number,   // an integer literal
            Symbol,   // an enum constant (`unknown`, `tank`, ...), in Number
            Derived,  // a derived spell name (`taunt`), resolved per bot in Derived
            Gate,     // a gate, called or bare; Args holds the call's arguments
            Not,
            Or,
            And,
            Cmp,      // Args[0] <op> Args[1]; Op holds the comparison
            Add, Sub, Mul, Div,
            Ternary,  // Args[0] ? Args[1] : Args[2]
            Any,      // Args[0]: the set name (a Gate node), Args[1]: the element expression
            Count,
            First,    // Args[0]: the set name, Args[1]: the element expression; the first matching
                      // element's unit (`Value::Unit_`), or a null unit when none matches
            // The target blocks' rankings, shaped like `First`: the matching element
            // nearest the bot, the one with the least health, or the pack's edge (the fewest
            // neighbours among the candidates near the nearest one, then the nearest).
            Nearest,
            LowestHp,
            Edge
        };

        Kind Type;
        int64 Number = 0;
        uint32 Op = 0;        // the Cmp/Add/... operator, a `CmpOp` value
        uint32 Gate = 0;      // a `GateId` value
        DerivedSpell Derived = DerivedSpell::None;  // a `Derived` node's spell
        std::vector<Expr const*> Args;
        /// A bit for each gate id.
        static constexpr uint32 GATE_WORDS = 5;
        std::array<uint64, GATE_WORDS> GateBits = { };  // the gates of this tree, set by `Program::New`
        uint32 Shared = 0;    // the same number for each equal tree the program's guards hold more than once, set by `Parse`; else 0

        /// Whether a node of this tree is \a gate.
        bool ReferencesGate(uint32 gate) const { return gate / 64 < GATE_WORDS && (GateBits[gate / 64] >> (gate % 64) & 1) != 0; }
    };

    /// The aggregate sets `any(<set>, <expr>)` / `count(<set>, <expr>)` iterate -
    /// the family's loop shapes (`dslcheck.py`: the set is a bare name, the element
    /// expression's fields are unqualified). A set name outside this list is
    /// refused at parse time.
    enum class Set : uint8
    {
        Attackers,           // the units currently attacking the bot
        FightableAttackers,  // ... the ones this bot may attack
        AliveNearbyEnemies,  // hostile units near the bot
        OwnAuras,            // the bot's own auras
        /// `party_members`: the bot's group members, the bot itself included
        /// (the family's `ctx.group.members()` counts self, which is what the solo branches read).
        PartyMembers,
        /// The target blocks' candidate sets - only a target block's source collects
        /// them; a rotation's collects nothing.
        InTheWay,            // at-level hostiles in reach of the bot or on its approach line
        Objectives,          // living, attackable creatures of the step's objective entries
        PartyFights,         // enemies fighting a party member
        /// What a ranged posture can open on from where it stands - in_the_way's
        /// creatures and the objectives within the stand-off and in line of sight (empty for melee).
        InRange
    };

    /// The per-element facts a target block ranks and filters on (`distance`, `pack`,
    /// ...), answered by the target source; a rotation's source answers
    /// `distance` and 0 for the rest.
    enum class ElementFact : uint8 { Distance, Pack, IsObjective };

    /// The bot-level facts only a target block reads (`caught`, `reach`); `leaving`
    /// is read by both (the rotation's source answers it from the quest controller's target state).
    enum class BotFact : uint8 { Caught, Reach, Leaving, ApproachHold };  // `approach_hold`

    /// One element of an aggregate set: a unit, or an aura (an aura set's).
    struct Element
    {
        Unit* Unit = nullptr;
        Aura* Aura = nullptr;
    };

    /// The engine facts the gates read. One implementation exists
    /// (`BotRotationMgr`): a gate whose answer needs the group, the grid or the
    /// threat manager asks here rather than re-implementing the scan, so one
    /// rotation's gate and another's cannot read different facts.
    class TargetSource
    {
    public:
        virtual ~TargetSource() = default;

        /// The unit a pointer-shaped gate or an action target names (`nullptr`
        /// when there is none this tick). \a healBandPct is the `party_member`
        /// selection's band: the health percent the member must be below to be
        /// picked (`100` = "anyone not at full health"), which is how the row
        /// engine's `target_hp_max` column reaches the selection, and \a healSpellId the heal
        /// it is made for (0 = any).
        virtual Unit* UnitFor(Player* bot, Unit* victim, TargetKind kind, uint8 healBandPct = 100, uint32 healSpellId = 0) const = 0;

        /// How many hostile units stand within \a range of \a center: the count
        /// `enemies_within` and `target_enemies_within` read.
        virtual uint32 EnemiesWithin(Player* bot, WorldObject* center, float range) const = 0;

        /// The units/auras of one aggregate set.
        virtual void CollectSet(Player* bot, Unit* victim, Set set, std::vector<Element>& out) const = 0;

        /// Voidspark's `lowest_hp_on_map(map_id, role, range)`: the living
        /// party member on the bot's map with the lowest health inside \a range, optionally
        /// restricted to \a role (0 = any) and to \a mapId (0 = any; the emitted argument is the
        /// bot's own map id), in line of sight, never the bot itself. The bare `lowest_hp_on_map`
        /// call and its companions (`_hp`, `_max_hp`, `_guid`, ...) resolve through this one
        /// selection.
        virtual Unit* LowestHpOnMapFiltered(Player* bot, uint8 role, float range, uint32 mapId) const = 0;

        /// Voidspark's `untaunted_enemy(range)`: the peel pick
        /// (`ResolvePeelTarget`) inside \a range. The bare `untaunted` target asks through
        /// `UnitFor` with the family's own 30-yard default, so both reach the same scan.
        virtual Unit* PeelTargetFiltered(Player* bot, float range) const = 0;

        virtual int64 ElementFactOf(Player* /*bot*/, Unit* /*unit*/, ElementFact /*fact*/) const { return 0; }

        virtual int64 BotFactOf(Player* /*bot*/, BotFact /*fact*/) const { return 0; }
    };

    /// The clock half of a `ready()` gate, as the one override a `ready()` gate accepts: the *global*
    /// cooldown of \a SpellId is not an obstacle (`IgnoreGcd`).
    ///
    /// Every instant heal shares its *global* cooldown category with the cast-time heals of the
    /// same rotation (133, started when the cast started), so a healer mid-cast has every instant rule
    /// of its rotation on that cooldown - and the heal swap weighs cancelling the cast for exactly
    /// such a rule. The swap's walk needs the cooldown out of the way to answer its two questions:
    /// "is the clock the *only* thing holding this rule back?" (so that a band, an aura, a power
    /// gate or the spell's own cooldown is still seen to fail - none of those is a clock the swap
    /// can beat, and the decline line must not blame one of them on the clock), and "does that
    /// cooldown end before the in-flight cast would have landed?" (read off the spell's own history,
    /// where that margin lives - the walk admits the rule on a strict `<`).
    ///
    /// The clause names exactly one spell (the rule the walk is asking about) because the walk asks
    /// one rule at a time, and it never forgives a spell's *own* cooldown. The per-tick loop leaves
    /// it empty, so `ready()` there is exactly the rule it always was - a running global cooldown is
    /// "not next" - which is what makes a rotation's next rule the one that loop would pick.
    struct GcdClause
    {
        uint32 SpellId = 0;
        bool IgnoreGcd = false;
    };

    /// Everything one tick's evaluation needs, plus the per-tick cache that keeps
    /// a rotation's repeated pointer gates (the published Protection rotation asks
    /// `lowest_hp_on_map.*` five times per pass) from re-scanning the group.
    /// Built once per tick, by value; nothing here allocates.
    class Context
    {
    public:
        Context(Player* bot, Unit* victim, TargetSource const& source)
            : Bot(bot), Victim(victim), Source(source) { }

        Player* const Bot;
        Unit* const Victim;
        TargetSource const& Source;

        /// The unit the rule's *action* targets, resolved before its guard is
        /// evaluated: the `target_*` gates read it (`StepTarget ? StepTarget
        /// : Victim`). Null for an action with no explicit target (`cast <id>`),
        /// whose target-side gates then read the victim.
        Unit* StepTarget = nullptr;
        /// The spell the rule's action casts (0 outside the rotation walk's own match): `group_cooldown_claimed`
        /// reads it, so a healer's planned row holds only its own planned cooldown.
        uint32 StepSpell = 0;
        /// The `party_member` selection's band, taken from the rule's own
        /// `target_hp_pct <= N` gate when it has one (native's healer rotations carry
        /// their band there) and handed to `ResolvePartyHealTarget` as the health
        /// percent the member must be below to be picked.
        uint8 HealBandPct = 100;
        /// The rule being matched targets `party_member`, so its `target_hp_pct` reads
        /// the member's projected health while `Bot.Heal.PredictMs > 0` - the number the pick's
        /// band reads. Set by the rotation tick for the rule's own match only.
        bool PartyMemberStep = false;

        /// The answers of the `Shared` trees read by the early matches of the rules one after the other: kept while nothing but such a match
        /// happened in between (0 = none kept; the walk sets it so once it goes on with a rule). Read and written by an early match only.
        uint64 GuardRound = 0;
        bool KeepsGuards = false;

        /// The clock clause `ready()` reads, which only the heal swap's rotation walk
        /// sets (empty = the loop's own rule, `GcdClause` above).
        GcdClause Clock;

        /// The pointer-shaped gate's answer, asked at most once per tick.
        Unit* UnitFor(TargetKind kind) const;

        /// Armed by the `party_members` quantifier when the bot has no group: the family's
        /// `WoundedFriendCount` clamps its solo `hp_pct <= N` threshold to a 45% survival floor
        /// (as Voidspark's bots do).
        mutable bool SoloWoundedClamp = false;

    private:
        static constexpr size_t CACHE_SLOTS = 16;
        mutable bool _asked[CACHE_SLOTS] = { };
        mutable Unit* _units[CACHE_SLOTS] = { };
    };

    /// One compiled rule: the guard and the action, in text order.
    struct Rule
    {
        Expr const* Guard = nullptr;
        Action Action;
        uint32 Line = 0;
    };

    /// A parsed rotation. Move-only; the AST lives in `_pool`.
    class Program
    {
    public:
        Program() = default;
        Program(Program&&) = default;
        Program& operator=(Program&&) = default;
        Program(Program const&) = delete;
        Program& operator=(Program const&) = delete;

        bool Empty() const { return _rules.empty(); }
        std::vector<Rule> const& Rules() const { return _rules; }

        /// Every spell id the rotation casts (`cast`/`cast_at`/`pet_cast`): the
        /// spells the bot must know for the rotation to be playable at all, and the
        /// list `BotRotationMgr` teaches. A **derived** spell contributes nothing
        /// here - its id is not known at load - so a rotation that uses one is asked
        /// `ReferencesDerived` instead and the id is taught at runtime.
        void CollectSpellIds(std::vector<uint32>& out) const;

        /// Whether the rotation names the derived spell \a spell anywhere - as an action's id
        /// (`cast taunt`) or as an expression atom (`ready(taunt)`, `knows(taunt)`). The loader
        /// records the reference while parsing, because `CollectSpellIds` cannot: the resolved id
        /// does not exist until a bot asks for it.
        bool ReferencesDerived(DerivedSpell spell) const
        {
            return (_derivedRefs & (1u << uint8(spell))) != 0;
        }

        /// Whether \a rule's guard is true for \a ctx right now.
        static bool Match(Rule const& rule, Context& ctx);

        /// `Match` before the rule's own target is resolved: the `target_*` gates read the victim, never the
        /// target an earlier rule of the walk resolved (a `group_tank` rule's tank).
        static bool EarlyMatch(Rule const& rule, Context& ctx);

        /// The parser's write path: `BotRotationDsl::Parse` is its only caller (the `Parser` class
        /// lives beside the manager, not inside this header). A rotation is immutable once `Parse`
        /// has returned - nothing else ever writes these.
        void AddRule(Rule&& rule)
        {
            if (rule.Action.Kind == ActionKind::CancelChannel)
                _cancelChannelRules.push_back(uint32(_rules.size()));
            _rules.push_back(std::move(rule));
        }

        /// The indices into `Rules()` of the `cancel_channel` rules, in text order: the only rules a casting bot asks.
        std::vector<uint32> const& CancelChannelRules() const { return _cancelChannelRules; }

        /// The indices into `Rules()` of the interrupt rules (`BotRotationDetail::RuleIsInterruptAction`), in text order,
        /// set by `Parse`: the only rules the kick-spell lookups walk.
        std::vector<uint32> const& InterruptRules() const { return _interruptRules; }

        /// The indices into `Rules()`, in text order, of the rules whose guard and whose action's target expression mention \a gate
        /// (a `GateId`) anywhere, set by `Parse`: what the planners ask every member's rotation for.
        std::vector<uint32> const& GuardRules(uint32 gate) const { return RulesOf(_guardRules, gate); }
        std::vector<uint32> const& TargetRules(uint32 gate) const { return RulesOf(_targetRules, gate); }

        /// Whether a rule of the rotation kicks (`BotRotationMgr::RotationHasInterrupt`), set once by the loader.
        bool HasInterruptRule() const { return _hasInterruptRule; }
        void SetHasInterruptRule(bool kicks) { _hasInterruptRule = kicks; }
        Expr* Alloc(Expr&& expr) { return New(std::move(expr)); }
        /// Record that the rotation being parsed names \a spell (see `ReferencesDerived`); `Parse`
        /// is its only caller, at every place the derived token is read.
        void NoteDerived(DerivedSpell spell) { _derivedRefs |= (1u << uint8(spell)); }

    private:
        friend bool Parse(std::string_view text, Program& out, std::string& error, ParseMode mode);

        std::vector<std::unique_ptr<Expr>> _pool;
        std::vector<Rule> _rules;
        std::vector<uint32> _cancelChannelRules;
        std::vector<uint32> _interruptRules;
        // By gate; a gate past the end is mentioned by no rule.
        std::vector<std::vector<uint32>> _guardRules;
        std::vector<std::vector<uint32>> _targetRules;
        static std::vector<uint32> const& RulesOf(std::vector<std::vector<uint32>> const& byGate, uint32 gate)
        {
            static std::vector<uint32> const none;
            return gate < byGate.size() ? byGate[gate] : none;
        }
        /// Numbers the trees that the guards hold more than once (`Expr::Shared`).
        void NumberSharedGuards();
        /// Adds \a index to the list of every gate \a expr mentions.
        static void NoteGates(std::vector<std::vector<uint32>>& byGate, Expr const& expr, uint32 index)
        {
            if (expr.Type == Expr::Kind::Gate)
            {
                if (expr.Gate >= byGate.size())
                    byGate.resize(expr.Gate + 1);
                if (byGate[expr.Gate].empty() || byGate[expr.Gate].back() != index)
                    byGate[expr.Gate].push_back(index);
            }
            for (Expr const* const arg : expr.Args)
                if (arg)
                    NoteGates(byGate, *arg, index);
        }
        uint32 _derivedRefs = 0;
        bool _hasInterruptRule = false;
        /// The arguments of a node are made before it and never change, so its gate bits are theirs and its own.
        Expr* New(Expr expr)
        {
            expr.GateBits = { };
            if (expr.Type == Expr::Kind::Gate)
                expr.GateBits[expr.Gate / 64] = uint64(1) << (expr.Gate % 64);
            for (Expr const* const arg : expr.Args)
                if (arg)
                    for (uint32 word = 0; word < Expr::GATE_WORDS; ++word)
                        expr.GateBits[word] |= arg->GateBits[word];
            _pool.push_back(std::make_unique<Expr>(std::move(expr)));
            return _pool.back().get();
        }
    };

    /// Parse one rotation's text. On failure \a error is "line N: <what>", the
    /// shape the loader logs (the strategy and the spec are added by the caller).
    /// Every non-comment, non-blank line must parse: a rotation is all-or-nothing.
    bool Parse(std::string_view text, Program& out, std::string& error, ParseMode mode = ParseMode::Rotation);

    /// The unit a generic `at <pointer-gate>` / `at first(...)` target expression names this tick
    /// (`nullptr` when none): the expression's `Value::Unit_`, resolved through the same evaluator
    /// the guards use.
    Unit* ResolveUnitGate(Expr const& gateNode, Context& ctx);

    /// The spot an `ally_link(radius, range)` target names this tick; none for any other target or with no spot.
    std::optional<Position> AllyLinkSpot(Expr const& node, Context& ctx);

    /// The target expression picks its member on the `incoming_pct` element field.
    bool TargetPicksOnIncoming(Expr const& node);
}

#endif // TRINITYCORE_BOT_ROTATION_DSL_H
