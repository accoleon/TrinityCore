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


#ifndef TRINITYCORE_BOT_DISPEL_PLANNER_H
#define TRINITYCORE_BOT_DISPEL_PLANNER_H

#include "BotOrderBoard.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <optional>
#include <string>
#include <utility>
#include <vector>

/// The dispel lane of the instance's order board (`BotOrder::Board`): which bot dispels which debuff application on
/// which raid member.
///
/// A need is one dispellable debuff application (an aura of dispel type Magic, Curse, Poison, Disease or Bleed on a member of a
/// run party) that no listed rule keeps (`bot_dispel_skip`) and that no walk-out hold keeps (`BotEncounter::DispelHeld`);
/// a held application has no need until its hold releases. A member has at most one open dispel order at a time.
/// The order goes to a healer of the bearer's party whose dispel spell covers the type, is ready and reaches the bearer
/// (range and line of sight); with none, to the nearest other dispeller of the raid; with none, to the bearer itself
/// when it has a dispel spell for the type. While a living healer of the bearer's party that can act has a dispel spell for the type
/// (ready or not, in reach or not), the need is the healers' alone for `HealerFirstMs` from when it was first seen: no
/// other member dispels it before then. A healer assigned to a tank (`Agent::TankAssigned`) is chosen last of the
/// healers. An order a bot refuses, does not acknowledge or does not fire is given to the next candidate while the
/// need holds; a bot that failed the need is not asked again for `RetryHoldMs`.
///
/// A need that costs its bearer less than a damage dealer's global cooldown is worth (`Light`) is a healer's alone.
/// A bot that ran out of time on its order (its rows cast something else) or was stunned or silenced meanwhile is asked again at
/// once when no other bot can take the need.
///
/// A cure that reaches nobody but its caster (`Dispeller::OwnOnly`: Stoneform) has a cooldown of minutes: its bearer is ordered to it for a need
/// that is worth it (`WorthOwnCure`) when no healer's cure is left for that need: none covers the type (a bleed), none is ready within
/// `OwnCureWaitMs`, or as many other bearers with such a need and no own cure wait for the ones that are. So the healers' cures go to the
/// bearers that cannot help themselves, and a light aura never takes the own cure. A bleed on one member alone is healed until its bearer has
/// `HealersBleedPct` of its health left: the own cure is kept for one that comes with other damage.
///
/// The needs are served by the auras whose own ticks kill the bearer unless it is healed, the healer's own first where its life hangs on the cure
/// (`LifeAtStake`: the party dies with it), then by stacks that lower maximum health (`EXPOSED_STACKS` more on an exposed bearer, which also goes first of the single ones; of two alike the one that carries the pack), then the bearers whose auras' own damage takes `HeavyLossPct` or more
/// until they end, the one with the least health left once a cure spent on another is back (`Need::UnservedPct`) first, then by age. An order
/// not yet cast gives way to a much graver need that came up after it (`Lane::Yield`). A bearer whose own cure is ready (`Application::SelfCure`)
/// is left to it for `SelfCureMs`. `ProjectRemovals` gives each need the time the plan expects it gone; a need with none runs
/// its full time, and the bearer's defensive rows count that loss (`BotAuraLoss.h`). A bearer that still collects the aura
/// (`Application::Gathers`) gets no single cure before it is done: one cure takes every stack. It counts for a group cure.
///
/// A bearer the healer cannot target, because an aura that bars targeting stands on one of the two alone, is in nobody's reach: another
/// member dispels it, or one of the two walks to the other's side (`PlanCrossings`). An aura that kills its bearer goes to the other
/// dispellers at once when the healer cannot answer it now.
///
/// Nothing here reads the world: the instance controller builds a `Snapshot` on the instance map's worker, the planner
/// is a function of it and the board, the executor (each bot's tick) acknowledges and the `assigned_dispel` rows fire,
/// and the dispel effect reports the outcome. Times are `GameTime::GetGameTimeMS()` milliseconds.
namespace BotDispelPlan
{
    using BotOrder::After;
    using BotOrder::Change;
    using BotOrder::Diff;
    using BotOrder::IsFailed;
    using BotOrder::IsOpen;
    using BotOrder::IsUnfired;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;
    using BotOrder::ReasonName;

    /// The dispel types, in the core's `DispelType` values.
    constexpr uint8 TYPE_MAGIC = 1;
    constexpr uint8 TYPE_CURSE = 2;
    constexpr uint8 TYPE_DISEASE = 3;
    constexpr uint8 TYPE_POISON = 4;
    constexpr uint8 TYPE_BLEED = 11;        // the client's value; the core's enum ends before it

    /// The stacks of a lowered maximum health an `Application::Exposed` bearer counts more than it has: it dies of the same hits sooner.
    constexpr uint8 EXPOSED_STACKS = 2;

    /// The creatures on one member from which it carries the party's pack (`Application::Fronts`).
    constexpr uint32 FRONT_CREATURES = 5;

    /// Whether the lane plans auras of dispel type \a type.
    constexpr bool PlannedType(uint32 type)
    {
        return (type >= TYPE_MAGIC && type <= TYPE_POISON) || type == TYPE_BLEED;
    }

    /// Whether a dispel takes off an aura of its type, as `Unit::GetDispellableAuraList` offers them: the harmful ones of a
    /// friend, the beneficial ones (an enrage among them) of an enemy, never a passive one.
    constexpr bool DispelOffers(bool positive, bool passive, bool friendly)
    {
        return !passive && positive != friendly;
    }

    /// One dispel spell a bot's `assigned_dispel` rows cast.
    struct Dispeller
    {
        uint32 Spell = 0;
        uint32 TypeMask = 0;            // 1 << DispelType for every type it removes (the spell's own effects, its caster's mods applied)
        uint32 ReadyInMs = 0;           // 0: ready now
        float GroupRadiusYd = 0.0f;     // above 0: a group cure (`GroupCures`), and how far its pulses reach
        uint32 RecoveryMs = 0;          // its cooldown once cast
        bool OwnOnly = false;           // every dispel effect of it targets the caster: the bot's cure of itself, off the global cooldown
        bool Usable = true;             // `OwnOnly`: the bot's state lets it cast this one now (a silence does not stop a physical one)
    };

    /// One member a bot's dispel reaches now (range and line of sight), and how far it is.
    struct Reach
    {
        ObjectGuid Member;
        float DistanceYd = 0.0f;
    };

    /// How one of two members that cannot target each other stands to the aura that bars it.
    struct Side
    {
        bool Walks = false;             // a bot that can move, and that nothing stronger moves or holds
        bool Tank = false;
        bool Inside = false;            // it carries the aura
        uint32 Mates = 0;               // the other living members on its side
    };

    /// One bearer a bot's dispel would reach, were it not for an aura that bars targeting: one of the two carries it, the other does not.
    struct Barred
    {
        ObjectGuid Member;
        uint32 Aura = 0;                // the aura that bars it
        ObjectGuid Source;              // ... and its caster
        Side Dispeller;
        Side Bearer;
    };

    /// Who walks to the other's side of an aura that bars targeting.
    enum class Crosser : uint8 { None, Dispeller, Bearer };

    /// The one of \a dispeller and \a bearer that loses less by the walk: never the tank and none that cannot walk; the one that leaves fewer
    /// members behind, who are out of its reach afterwards; of two alike the one outside the aura.
    Crosser WhoCrosses(Side const& dispeller, Side const& bearer);

    /// A walk that brings a healer and the bearer of an aura it cannot target to one side.
    struct Crossing
    {
        ObjectGuid Bearer;
        uint32 Aura = 0;
        ObjectGuid Caster;
        ObjectGuid Dispeller;
        bool BearerWalks = false;
        uint32 BarAura = 0;
        ObjectGuid Source;              // the caster of the aura that bars it
        uint32 SinceMs = 0;
        uint32 ClearMs = 0;             // nothing has barred the healer from the bearer since then, 0 while it is barred
        bool Heals = false;             // for a heal, not for a cure (`PlanHealCrossing`): `Dispeller` is the healer, `Bearer` the member it heals
        bool Reaches = false;           // `Bearer` is held out of `Dispeller`'s range or sight: it walks until it reaches it and stays there until that one is free
        bool Frees = false;             // for a cast that ends a prison (`BotRootOrders::Walk`): `Dispeller` casts it, `Bearer` is the prisoner
        ObjectGuid Striker;             // the creature whose strike lands after that walk and cast

        ObjectGuid Walker() const { return BearerWalks ? Bearer : Dispeller; }
        ObjectGuid Toward() const { return BearerWalks ? Dispeller : Bearer; }
    };

    /// One bot that may be ordered.
    struct Agent
    {
        ObjectGuid Bot;
        std::string Name;
        ObjectGuid Party;               // the raid group
        uint8 Subgroup = 0;
        bool Alive = true;
        bool CanAct = true;             // not stunned, feared, confused or silenced
        bool Healer = false;
        bool TankAssigned = false;      // a healer assigned to a tank: chosen after the healers that are not
        std::vector<Dispeller> Spells;
        std::vector<Reach> InReach;     // the bearers it reaches now; the bot itself is not listed
        std::vector<Barred> Bars;     // the bearers it does not reach only because an aura bars targeting
    };

    /// One member of a run party.
    struct Member
    {
        ObjectGuid Guid;
        std::string Name;
        ObjectGuid Party;
        uint8 Subgroup = 0;
        bool Alive = true;
    };

    /// One dispellable debuff application on a member.
    struct Application
    {
        ObjectGuid Bearer;
        uint32 Aura = 0;
        ObjectGuid Caster;
        uint8 Type = 0;
        bool Held = false;              // a carried aura whose walk-out hold has not released (`BotEncounter::DispelHeld`), or the bearer holds one of its type
        bool Skip = false;              // a `bot_dispel_skip` aura of its type stands on the bearer
        int32 RemainingMs = 0;
        uint8 Stacks = 1;
        bool LowersHealth = false;      // it lowers the bearer's maximum health
        float LoweredPct = 0.0f;        // ... by this much, all stacks, %
        float LossPct = 0.0f;           // what its ticks take until it ends, % of the bearer's maximum health
        float LeftPct = 100.0f;         // the bearer's health now less that loss
        std::optional<float> UnservedLossPct;   // what its ticks take while a cure spent on another bearer recovers (`Config::RecoveryMs`); unset: `LossPct`
        float HitRisk = 0.0f;           // what the aura costs the bearer at the hits known to come (`BotSoakPlan::CarryRisk`)
        float HitLeftPct = 100.0f;      // ... and the health a strike among them leaves it with the aura on
        float HitCleanPct = 100.0f;     // ... and with the aura off
        bool Healer = false;            // the bearer is the party's healer
        bool Gathers = false;           // the bearer still collects more of it (`BotSoakPlan::Lane::Gathers`), healthy enough to bear them
        uint32 OpenMs = 0;              // circles that leave more of it on the party stand or fall untouched this long, and the bearer is healthy enough to wait
        uint32 BurstMs = 0;             // a burst of throws at the party is under way: until its last one has landed
        float BurstLossPct = 0.0f;      // ... and what the aura's ticks take until then, % of the bearer's maximum health
        uint32 StruckMs = 0;            // members of the party die of the ticks on them unless they are healed: until the last of those ends (`StruckLeftMs`)
        bool SelfCure = false;          // the bearer has a cure of its own ready for it (`SelfCures`), not held for a window
        bool Exposed = false;           // the bearer is a healer, or ticks on it take `HeavyLossPct` or more of its health until they end
        bool Fronts = false;            // `FRONT_CREATURES` or more strike the bearer: every swing of the pack takes a larger share of a lowered maximum health
    };

    struct Snapshot
    {
        uint32 NowMs = 0;
        std::vector<ObjectGuid> Parties;    // the parties planned this tick
        std::vector<Agent> Agents;
        std::vector<Member> Members;
        std::vector<Application> Applications;

        Agent const* FindAgent(ObjectGuid bot) const { return BotOrder::FindIn(Agents, &Agent::Bot, bot); }
        Member const* FindMember(ObjectGuid guid) const { return BotOrder::FindIn(Members, &Member::Guid, guid); }
        Application const* FindApplication(ObjectGuid bearer, uint32 aura, ObjectGuid caster) const;
    };

    struct Config
    {
        uint32 AckTimeoutMs = 600;      // an order not acknowledged within this (a few bot ticks): refused{unknown}
        uint32 FireTimeoutMs = 1500;    // an accepted order its row has not cast this long: the executor refuses it{busy}
        uint32 CastTimeoutMs = 4000;    // ... or this long while a cast of its own runs, which the dispel follows
        uint32 OutcomeMs = 1500;        // a fired order with no outcome this long: missed{no_outcome}
        uint32 RetryHoldMs = 2000;      // a bot whose order for a need was refused or expired is not asked for it again this long
        uint32 GraceMs = 600;           // the rows' own walk leaves a need this long for the planner to order
        uint32 HealerFirstMs = 15000;   // a need a healer of the bearer's party can dispel waits this long for it before a non-healer takes it (one that lowers maximum health only while the healer can answer it now)
        uint32 KeepMs = 60000;          // a closed record stays this long
        float DealerLoweredPct = 25.0f; // a lowered maximum health below this is no work for a damage dealer or a tank
        float HeavyLossPct = 20.0f;     // a need whose aura takes this much until it ends goes before the lighter ones
        uint32 RecoveryMs = 8000;       // a healer's cure is back this long after its cast: a bearer it passes over loses this much of its aura's ticks
        float SelfCureLossPct = 60.0f;  // the loss the bearer's own cure is spent on (the `aura_loss_pct` of its row)
        uint32 SelfCureMs = 600;        // ... and how long it has for it; within `GraceMs`, so the rows' own walk waits too
        uint32 LandMs = 700;            // an order's expected time from the plan to the aura's end
        uint32 LateMs = 1000;           // an order that has not removed the aura this long after it was issued is late
        float HealersBleedPct = 60.0f;  // a bleed on one member alone is the healer's to heal while its bearer has more health than this
        uint32 OwnCureWaitMs = 1000;    // a healer's cure back within this is waited for before the bearer spends its own
        /// While a burst of throws lands, a healer's global cooldown gives a member about this much, % of its maximum health: an aura that takes
        /// less until the burst is over is cured after it.
        float BurstHealPct = 25.0f;
        float StruckSafePct = 50.0f;    // while members of the party die unless healed, a bearer the aura leaves with this much health is cured after them
        uint32 CrossReadyMs = 1500;     // a walk to the other side of an aura that bars targeting starts with the cure back within this
        uint32 CrossMaxMs = 6000;       // ... and ends after this
        uint32 CrossClearMs = 500;      // on one side it holds its place this long for the order on the bearer
        uint32 GroupBearers = 2;        // a group cure is ordered with this many bearers of its type in reach
    };

    /// One open need on the board: an application, when it was first seen and whether the last plan found a bot for it.
    struct Need
    {
        ObjectGuid Party;
        ObjectGuid Bearer;
        uint32 Aura = 0;
        ObjectGuid Caster;
        uint8 Type = 0;
        uint32 SinceMs = 0;
        bool NoCandidate = false;
        uint8 HealthStacks = 0;         // the stacks of an aura that lowers the bearer's maximum health, 0 for another aura
        float LoweredPct = 0.0f;        // `Application::LoweredPct`
        float LossPct = 0.0f;           // `Application::LossPct`
        float LeftPct = 100.0f;
        float UnservedPct = 100.0f;     // the bearer's health once a cure spent on another bearer is back (`Application::UnservedLossPct`)
        float HitRisk = 0.0f;
        float HitLeftPct = 100.0f;      // `Application::HitLeftPct`
        float HitCleanPct = 100.0f;     // `Application::HitCleanPct`
        bool Healer = false;            // `Application::Healer`
        bool SelfCure = false;          // the bearer's own cure is ready and the loss is worth it
        bool Exposed = false;           // `Application::Exposed`
        bool Fronts = false;            // `Application::Fronts`
        bool Gathers = false;           // `Application::Gathers`: no cure yet, one takes every stack at the end
        uint32 OpenMs = 0;              // `Application::OpenMs`: the bearer's own long cooldown waits, one use takes every stack at the end
        uint32 WaitMs = 0;              // no healer's cure this long yet: a heal gives more (`HealsFirstMs`)
        uint32 RemovedMs = 0;           // when the plan expects it dispelled (0: nobody will before it ends)
    };

    /// Whether \a need only lowers its bearer's maximum health, by too little for anyone but a healer to spend a global cooldown on. On the
    /// bearer that carries the pack (`Need::Fronts`) no loss is too little.
    bool Light(Need const& need, Config const& config);

    /// Whether \a need is worth its bearer's own long cooldown: it kills the bearer, takes `HeavyLossPct` or more until it ends, or
    /// lowers its maximum health by `DealerLoweredPct` or more.
    bool WorthOwnCure(Need const& need, Config const& config);

    /// What the harmful ticks on one member take until they end.
    struct Struck
    {
        ObjectGuid Member;
        float HealthPct = 100.0f;       // its health with what absorbs it
        float LossPct = 0.0f;           // what the ticks take, % of its maximum health
        uint32 EndsMs = 0;              // until the last of them
    };

    /// How long the healer's global cooldowns belong to members other than \a bearer that \a struck shows dying of the ticks on them: until the
    /// last such tick, 0 with none.
    uint32 StruckLeftMs(std::vector<Struck> const& struck, ObjectGuid bearer);

    /// How long a healer's cure of \a application waits because its global cooldown gives more as a heal: a burst of throws lands and the aura takes
    /// less than a heal gives until it is over, or other members die unless healed and the bearer comes out of the aura healthy. An aura that
    /// lowers maximum health does not wait, nor one that leaves its bearer close to death at a coming strike: for the burst, on the healer for neither.
    uint32 HealsFirstMs(Application const& application, Config const& config);

    /// Whether the cure of \a need now is its bearer's life: a coming strike leaves it close to death with the aura on and alive with it off, or the ticks
    /// kill it before a cure spent on another bearer is back.
    bool LifeAtStake(Need const& need, Config const& config);

    /// Whether \a need's ticks kill its bearer unless it is healed: alone before the aura ends, or at the hits to come.
    bool Deadly(Need const& need, Config const& config);

    /// The dispel lane's own state: the needs the last plan kept, the parties it covered and the walks it wants.
    struct State
    {
        std::vector<Crossing> Crossings;        // bot-state: owner State
        std::vector<Need> Needs;                // bot-state: owner State
        std::vector<ObjectGuid> Parties;        // bot-state: owner State
    };

    /// One aura a dispel cast tried.
    struct Attempt
    {
        uint32 Aura = 0;
        ObjectGuid Caster;
        bool Removed = false;
    };

    /// The dispel records of a board. The ids, the acknowledgement and the change stream are the board's.
    class Lane
    {
    public:
        Lane(BotOrder::Board& board, State& state) : _board(board), _state(state) { }

        BotOrder::Board const& Board() const { return _board; }
        auto Orders() const { return std::as_const(_board).Of(OrderKind::Dispel); }
        std::vector<Need> const& Needs() const { return _state.Needs; }
        Order* Find(uint64 id);

        /// A dispel row cast \a spell at \a target (SPELL_CAST_OK): \a bot's unfired order of that spell on that target ->
        /// Fired (-> its outcome when the effect ran inside the cast call). With no such order an `Own` record is
        /// added (fired; it claims the target while in flight). Returns the order id.
        uint64 Fire(ObjectGuid bot, std::string const& botName, ObjectGuid party, ObjectGuid target, std::string const& targetName,
            uint32 spell, uint32 nowMs);
        /// The dispel effect: \a bot's \a spell reached \a bearer and tried \a attempts (none: the bearer had nothing to
        /// dispel). The bot's open order on the bearer is Landed when its aura was removed, Missed when it was resisted
        /// or not among the removed; with no order an `Own` record takes the outcome. A \a human dispeller holds no
        /// order: its cast is its `Own` record, and the bots' orders on the auras it removed are cancelled as covered.
        /// Returns the order id (0: no record).
        uint64 Outcome(ObjectGuid bot, std::string const& botName, ObjectGuid party, uint32 spell, ObjectGuid bearer,
            std::string const& bearerName, std::vector<Attempt> const& attempts, uint32 nowMs, bool triggered = false,
            bool human = false);
        /// \a aura of \a caster ended on \a bearer (dispelled by anyone, expired, the bearer died): its open orders close.
        void AuraEnded(ObjectGuid bearer, uint32 aura, ObjectGuid caster, bool bearerDied, uint32 nowMs);

        /// The controller's sweep: ack timeouts, bots gone or dead, needs gone, fired orders with no outcome.
        void Sweep(Snapshot const& snapshot, Config const& config);
        /// An order the healer has not cast yet ends when a graver need came up after it: one that goes before it, that kills its bearer and leaves
        /// it `HeavyLossPct` less health than the order's bearer has while the cure recovers, or that is the healer's own life (`LifeAtStake`), and that no
        /// other healer can answer now.
        void Yield(Snapshot const& snapshot, std::vector<Need> const& needs, Config const& config);
        /// Adds the planner's new orders (ids and the issue time are given here) and keeps the needs it planned.
        void Commit(Snapshot const& snapshot, std::vector<Order> orders, std::vector<Need> needs);

        /// Keeps the walks of `PlanCrossings`.
        void Cross(std::vector<Crossing> crossings) { _state.Crossings = std::move(crossings); }
        std::vector<Crossing> const& Crossings() const { return _state.Crossings; }
        /// The walk \a bot is asked for (null: none).
        Crossing const* CrossingOf(ObjectGuid bot) const;

        /// The unfired order \a bot holds and has accepted (null: none).
        Order const* AcceptedOrderOf(ObjectGuid bot) const { return BotOrder::AcceptedOf(Orders(), bot); }
        /// What \a order's aura still takes from its bearer as of the last plan (`Need::LossPct`), 0 when no need of it is open.
        float LossOf(Order const& order) const;
        /// The milliseconds until \a aura is expected off \a bearer; 0: nobody is counted on to take it off, 1 while the plan has not looked at it yet.
        /// An order that is late, one asked again of a bot that failed this need, and a cure expected after a failed order are not counted on.
        int64 DueMs(ObjectGuid bearer, uint32 aura, uint32 nowMs, Config const& config) const;
        /// Whether \a bearer has needs and all of them are `Light`, a bleed left out (nobody else's cure takes it): no work for a bot that is not a healer.
        bool OnlyLight(ObjectGuid bearer, Config const& config) const;
        /// Whether the last plan covered \a party.
        bool Planned(ObjectGuid party) const;
        /// The open order on \a bearer (unfired, or fired with no outcome; an own cast is open \a inFlightMs after it
        /// fired), null when none.
        Order const* OpenOrderOn(ObjectGuid bearer, uint32 nowMs, uint32 inFlightMs) const;
        /// Whether the dispel rows' own walk leaves \a bearer to the planner: it has an open order, or a need the last
        /// plan found a bot for that is younger than `GraceMs`.
        bool Claimed(ObjectGuid bearer, uint32 nowMs, Config const& config) const;

    private:
        BotOrder::Board& _board;
        State& _state;
    };

    /// The open needs of the snapshot: each application on a living member with no skip and no hold, with the time it
    /// was first seen (kept from \a lane's last plan).
    std::vector<Need> FindNeeds(Snapshot const& snapshot, Lane const& lane, Config const& config);

    /// The new orders: for each need with no open order on its bearer, one order to the best candidate (see the
    /// namespace). A ready group cure goes first: with `Config::GroupBearers` bearers of its type in reach its caster is
    /// ordered to it, named on the bearer waiting longest, and the single cures go on for the other bearers. A group cure is
    /// never a single cure's candidate and does not make its healer the need's owner. \a needs receives the needs with their no-candidate mark.
    std::vector<Order> PlanDispels(Snapshot const& snapshot, Lane const& lane, Config const& config, std::vector<Need>& needs);

    /// The walks for the needs that kill or take `HeavyLossPct` and that nobody dispels because an aura bars the healer's targeting: one for each
    /// healer. A walk goes on, with the same walker while it can walk, until its need ends: the walker holds its place on the other's side.
    std::vector<Crossing> PlanCrossings(Snapshot const& snapshot, Lane const& lane, Config const& config, std::vector<Order> const& orders,
        std::vector<Need> const& needs);

    /// A member of a healer's party as the healer's walk for a heal weighs it.
    struct Patient
    {
        ObjectGuid Member;
        float HealthPct = 100.0f;
        bool Falls = false;             // what is known to land on it takes it below the floor
        std::optional<Barred> Bar;      // the aura that bars the healer from it; none: the healer reaches it
        bool Far = false;               // it stands out of the healer's range or sight as well: it comes to the healer, whose walk leaves the others
        bool Held = false;              // a prison holds it: it comes nowhere, so the healer goes to it at any health
        bool HealerWalks = false;       // the healer can walk to the one held out of its reach
    };
    /// A member across the edge of such an aura needs the healer at this health or when it falls, and until it is above the other.
    constexpr float CROSS_BELOW_PCT = 50.0f, CROSS_UNTIL_PCT = 65.0f;
    /// On one side the walker holds its place this long for the healer's casts: longer keeps it from its own.
    constexpr uint32 CROSS_HEAL_MS = 2500;
    /// The walk that brings \a healer and the lowest member it cannot target to one side of the aura that bars it, as no heal and no external reaches that
    /// member: by `WhoCrosses`. The healer itself leaves nobody behind that stands lower, itself (\a healerPct) included. \a under: the walk of the last
    /// plan, which goes on until its member is well or `CROSS_HEAL_MS` have passed on one side, `Config::CrossMaxMs` at most. None: nobody needs one, or
    /// neither of the two can walk.
    /// A held member out of its range or sight (`Patient::Held`) is gone to whatever its health, and the walk lasts as long as the prison does.
    std::optional<Crossing> PlanHealCrossing(ObjectGuid healer, float healerPct, std::vector<Patient> const& patients, Crossing const* under, uint32 nowMs,
        Config const& config);

    /// The yards a walk along the unit vector (\a dirX, \a dirY) takes to leave a circle of \a radius whose centre lies (\a dx, \a dy) from its begin.
    float ExitYd(float dx, float dy, float dirX, float dirY, float radius);
    /// Whether a walk of \a exitYd out of a strike's area ends before it lands in \a landsInMs: such a strike does not keep the walker where it is.
    constexpr int64 EXIT_SPARE_MS = 500;
    constexpr bool LeavesInTime(float exitYd, float speed, int64 landsInMs)
    {
        return int64(exitYd / (speed > 1.0f ? speed : 1.0f) * 1000.0f) + EXIT_SPARE_MS <= landsInMs;
    }

    /// Sets each need's `RemovedMs`: the open orders of \a lane and \a orders land in `LandMs`, the rest wait for the healer (with no
    /// healer that cures the type, any member) whose cure is back first, in the order the needs are served.
    void ProjectRemovals(Snapshot const& snapshot, Lane const& lane, Config const& config, std::vector<Order> const& orders, std::vector<Need>& needs);

    /// A class cure of the bot's own debuffs that no dispel effect in its data shows: its immunity ends them.
    struct SelfCure
    {
        uint32 Spell;
        uint8 Type;
    };

    inline constexpr SelfCure SelfCures[] =
    {
        { 31224, TYPE_MAGIC },          // Cloak of Shadows (35729: immune to every magic school)
    };

    /// Whether a bearer's own cure is spent at once with \a bearers members carrying the aura and \a healers healers alive: each healer
    /// cures one and its next cure is a cooldown away, so from the second one waiting on, the aura runs most of its time.
    constexpr bool SelfCureFirst(uint32 bearers, uint32 healers)
    {
        return bearers >= healers + 2;
    }

    /// A group cure: a spell whose own data has no dispel effect, because the totem it summons casts the cure on one member
    /// after another. \a Cure is the dispel each pulse casts: it gives the types and what the dispel reads ask.
    struct GroupCure
    {
        uint32 Spell;
        uint32 Cure;
        float Radius;                   // yards from the caster the pulses reach
        uint32 LengthMs;                // ... and how long it pulses
    };

    inline constexpr GroupCure GroupCures[] =
    {
        { 383013, 383015, 30.0f, 6000 },   // Poison Cleansing Totem: all Poison effects of one member every 1.5 s for 6 s
    };

    inline constexpr GroupCure const* FindGroupCure(uint32 spell)
    {
        for (GroupCure const& entry : GroupCures)
            if (entry.Spell == spell)
                return &entry;
        return nullptr;
    }

    /// A healer's cure whose extra types are dispel effects with no points, completed by an "Improved" talent that is a
    /// dummy aura with no data link to the cure: the class spell script gives those effects the cure's full value while
    /// the caster has the talent, and the bot's dispel reads ask the same pair here.
    struct ImprovedCure
    {
        uint32 Cure;
        uint32 Talent;
    };

    inline constexpr ImprovedCure ImprovedCures[] =
    {
        { 77130, 383016 },  // Purify Spirit: Curse with Improved Purify Spirit
        { 88423, 392378 },  // Nature's Cure: Curse and Poison with Improved Nature's Cure
        { 4987, 393024 },   // Cleanse: Poison and Disease with Improved Cleanse
        { 527, 390632 },    // Purify: Disease with Improved Purify
        { 115450, 388874 }, // Detox (Mistweaver): Poison and Disease with Improved Detox
    };

    /// The value a cure's dispel effect carries: the full dispel count (100) for a 0-point effect of an improved cure
    /// whose talent the caster has, else \a value. \a hasTalent answers whether the caster has a talent aura.
    template <typename HasTalent>
    double CureEffectValue(uint32 cure, double value, HasTalent&& hasTalent)
    {
        if (value > 0.0)
            return value;
        for (ImprovedCure const& entry : ImprovedCures)
            if (entry.Cure == cure && hasTalent(entry.Talent))
                return 100.0;
        return value;
    }
}

#endif // TRINITYCORE_BOT_DISPEL_PLANNER_H
