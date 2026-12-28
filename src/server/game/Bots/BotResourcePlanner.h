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

#ifndef TRINITYCORE_BOT_RESOURCE_PLANNER_H
#define TRINITYCORE_BOT_RESOURCE_PLANNER_H

#include "BotLustSchedule.h"
#include "BotOrderBoard.h"
#include "BotBattleResRules.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <algorithm>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

/// The battle res lane of the instance's order board (`BotOrder::Board`): which member raises which dead member while an
/// encounter is in progress, within the encounter's combat resurrection charges.
///
/// A dead member of a planned party is a need. Needs are taken tank first, then healer, then damage dealer, the earliest
/// death first within a role. A need waits while the member lies in a lasting hazard (it would die again at once), and
/// while no charge is left: the charges the open orders and the pending resurrect requests hold are counted against the
/// encounter's charges, so the orders never ask for more raises than the encounter can pay for. The raiser is a member
/// with a battle res ready that reaches the corpse, a damage dealer before a healer before a tank (the healing rotation
/// and the boss are kept), not busy with another kind's order and not failed on this need before.
///
/// Nothing here reads the world: the instance controller builds a `Snapshot` on the instance map's worker, the executor
/// (the raiser's tick) acknowledges and casts, and the resurrect answer reports the outcome. Times are
/// `GameTime::GetGameTimeMS()` milliseconds.
namespace BotBattleResPlan
{
    using BotOrder::After;
    using BotOrder::Change;
    using BotOrder::Diff;
    using BotOrder::IsFailed;
    using BotOrder::IsOpen;
    using BotOrder::IsUnfired;
    using BotOrder::MemberRole;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;

    /// One member that may raise.
    struct Agent
    {
        ObjectGuid Bot;
        std::string Name;
        ObjectGuid Party;
        MemberRole Role = MemberRole::Damage;
        bool Alive = true;
        bool CanAct = true;             // not stunned, feared, confused or silenced
        uint32 Spell = 0;               // its battle res (0: none)
        uint32 ReadyInMs = 0;           // 0: ready now
        uint32 CastMs = 0;              // the spell's cast time (0: cast at once)
        bool Casting = false;           // it casts a resurrection now
        bool KeepsForm = false;         // it does not leave its form for the spell now (`BotBattleResRules::KeepsForm`)
        bool InHazard = false;          // it stands in a lasting hazard (a harmful liquid, a ground effect): the raised member stands up there
        std::vector<ObjectGuid> InReach;    // the dead members its battle res reaches now (range and line of sight)
    };

    /// One dead member.
    struct Dead
    {
        ObjectGuid Guid;
        std::string Name;
        ObjectGuid Party;
        MemberRole Role = MemberRole::Damage;
        uint32 DiedMs = 0;
        bool Requested = false;         // a resurrect request is pending on it
        bool Needed = true;             // a battle res is planned for it (the party has a battle res window open)
        BotBattleResRules::Call Call = BotBattleResRules::Call::Raise;  // whether this death gets a charge
    };

    struct Snapshot
    {
        uint32 NowMs = 0;
        bool Encounter = false;         // a battle res window is open: an encounter of the instance is in progress, or a
                                        // party of a keystone run (whose charges are the whole dungeon's) is in combat
        uint32 Charges = 0;             // its combat resurrection charges now
        std::vector<ObjectGuid> Parties;
        std::vector<Agent> Agents;
        std::vector<Dead> Dead;
        std::vector<ObjectGuid> Living;     // the planned parties' living members

        Agent const* FindAgent(ObjectGuid bot) const { return BotOrder::FindIn(Agents, &Agent::Bot, bot); }
        BotBattleResPlan::Dead const* FindDead(ObjectGuid guid) const;
        bool IsLiving(ObjectGuid guid) const;
    };

    struct Config
    {
        uint32 AckTimeoutMs = 600;      // an order not acknowledged within this: refused{unknown}
        uint32 FireTimeoutMs = 4000;    // an accepted order not cast this long: the executor refuses it{busy}
        uint32 OutcomeMs = 15000;       // a fired order whose target is not up this long: missed{no_outcome}
        uint32 KeepMs = 120000;         // a closed record stays this long
    };

    /// A need the plan held back, and why: no charge, or what keeps the raiser nearest to casting from it (`Hazard` with one that reaches it, `Range` with one
    /// ready and able, `Busy`, `Stunned`, `Cooldown`, `NotKnown` with none).
    struct Held
    {
        ObjectGuid Target;
        std::string Name;
        ObjectGuid Party;
        MemberRole Role = MemberRole::Damage;
        uint32 DiedMs = 0;
        Reason Why = Reason::None;
        BotBattleResRules::Call Call = BotBattleResRules::Call::Raise;  // not `Raise`: the charge itself is held back
    };

    /// A raiser's walk to a corpse nobody reaches (`BotBattleResRules::WalksToCorpse`), to the first point of its way that reaches it.
    struct Approach
    {
        ObjectGuid Target;
        uint32 DiedMs = 0;
        uint32 LookedMs = 0;            // when the way was last looked for
        bool Walks = false;
        uint32 SinceMs = 0;             // when it set out
        uint32 GivenUpMs = 0;           // when it turned back (0: it did not)
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        float Yd = 0.0f;
    };

    struct State
    {
        std::map<ObjectGuid, Approach> Approaches;  // bot-state: owner State - by raiser
        std::vector<ObjectGuid> Parties;            // bot-state: owner State
        std::map<ObjectGuid, uint32> DeadSince;     // bot-state: owner State - when each dead member was first seen dead
        std::map<ObjectGuid, uint32> RequestedMs;   // bot-state: owner State - since when each dead member holds its request open
        std::map<ObjectGuid, float> RunBackSec;     // bot-state: owner State - each dead member's way back (`BotRecoveryOrders`)
        std::map<ObjectGuid, BotBattleResRules::Call> Calls;    // bot-state: owner State - the last answer for each dead member
        std::vector<std::pair<ObjectGuid, uint32>> HeldLogged;  // bot-state: owner State - (member, reason) held rows written
    };

    class Lane
    {
    public:
        Lane(BotOrder::Board& board, State& state) : _board(board), _state(state) { }

        BotOrder::Board const& Board() const { return _board; }
        auto Orders() const { return std::as_const(_board).Of(OrderKind::BattleRes); }
        Order* Find(uint64 id);
        State& Own() { return _state; }

        /// \a bot's battle res \a spell was cast at \a target (SPELL_CAST_OK): its unfired order on that target -> Fired.
        /// With no such order an `Own` record is added (fired; it holds a charge until its outcome). Returns the order id.
        uint64 Fire(ObjectGuid bot, std::string const& botName, ObjectGuid party, ObjectGuid target, std::string const& targetName,
            uint32 spell, uint32 nowMs);
        /// The resurrect answer: \a target accepted (or declined) \a raiser's request.
        void Outcome(ObjectGuid raiser, ObjectGuid target, bool accepted, uint32 nowMs);

        /// The controller's sweep: ack timeouts, raisers gone or dead, targets up or gone, the encounter's end, fired orders
        /// with no outcome.
        void Sweep(Snapshot const& snapshot, Config const& config);
        /// Adds the planner's new orders and keeps the parties it planned.
        void Commit(Snapshot const& snapshot, std::vector<Order> orders);

        /// The charges held now: open orders (unfired, or fired with no outcome) and pending requests no order holds.
        uint32 InFlight(Snapshot const& snapshot) const;
        /// The unfired order \a bot holds and has accepted (null: none).
        Order const* AcceptedOrderOf(ObjectGuid bot) const { return BotOrder::AcceptedOf(Orders(), bot); }
        /// The open order (unfired, or fired with no outcome) on \a target (null: none).
        Order const* OpenOrderOn(ObjectGuid target) const;
        bool Planned(ObjectGuid party) const;

    private:
        BotOrder::Board& _board;
        State& _state;
    };

    /// The new orders: the needs in role order (tank, healer, damage dealer; the earliest death first), each given to the
    /// best raiser while a charge is left. \a held receives the needs held back and why.
    std::vector<Order> PlanBattleRes(Snapshot const& snapshot, Lane const& lane, Config const& config, std::vector<Held>& held);
}

/// The defensive lane of the instance's order board: a member's own defensive timed to a predicted hit.
///
/// A predicted hit is a timeline ability that would leave the member below the timeline's floor (its projection is deadly
/// by that ability once the claimed externals are walked in). A hit no external covers (an external's aura, or an open
/// external order on the member) gets one order to the member itself: the defensive of its own `self_deadly` rows that is
/// ready by the fire time, the one that comes back soonest first (the longer ones are kept for the next hit), fired so its
/// aura stands when the hit lands. The rows' own `self_deadly` cast stays the fallback: it waits while the member holds
/// an open order and answers again once an order is refused, expires or is cancelled.
///
/// Each hit is watched to two seconds past its landing: the member's lowest health in that window is the hit's result.
namespace BotDefensivePlan
{
    using BotOrder::After;
    using BotOrder::Diff;
    using BotOrder::IsFailed;
    using BotOrder::IsOpen;
    using BotOrder::IsUnfired;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;

    /// What a defensive does about a hit: it keeps the member alive alone, takes less off it, or nothing.
    enum class Effect : uint8 { Unknown, Nothing, Eases, Answers };

    struct Defensive
    {
        uint32 Spell = 0;
        uint32 ReadyInMs = 0;           // 0: ready now
        uint32 DurationMs = 0;          // its aura's length (0: none in its data)
        uint32 RecoveryMs = 0;          // its cooldown
        uint32 AgainInMs = 0;           // when it is ready again after a press now: its cooldown, sooner with another charge
        uint32 Charges = 1;             // the presses it holds at most
        uint32 StandsUntilMs = 0;       // its aura stands on the member until then (0: not standing)
        float Share = 0.0f;             // the share of a party-wide hit its aura takes away
        bool SpellHits = true;          // its aura answers a spell aimed at the member (not only area hits or melee swings)
        bool MoreHealth = false;        // it gives health and takes nothing off a hit (`Share`: what that is worth): another defensive goes beside it
        float WorthPct = 0.0f;          // what it takes off all that is expected while it stands, % of the maximum health (`BotDefensiveValue`; 0: not known)
        float BarPct = 0.0f;            // ... and the loss from which it is worth its recovery
        ObjectGuid WeighedCaster;       // the predicted hit it was weighed on
        uint32 WeighedSpell = 0;
        Effect Weighed = Effect::Unknown;
    };

    /// One predicted hit on a member.
    struct Hit
    {
        ObjectGuid Caster;
        uint32 Spell = 0;
        uint32 LandMs = 0;
        float ProjectedPct = 100.0f;    // the member's projected lowest health with no defensive
        uint32 Planned = 0;             // the defensive the whole-fight plan gives this hit (0: none)
        bool ThroughCover = false;      // it kills through the external that stands on the member: an own defensive goes beside it
        uint32 PlannedLeadMs = 0;       // `Planned`: how long before the hit the plan fires it (`FightUse::LeadMs`)
        bool ThroughOwn = false;        // it kills through the member's own defensive that stands: another goes beside it
    };

    /// A burst that nothing without a cooldown answers: several throws in a row at members the script draws at random.
    struct BurstWindow
    {
        uint32 StartMs = 0;             // its first hit
        uint32 EndMs = 0;               // its last hit
        float Chance = 1.0f;            // that the fight still lasts then (`BotCooldownPlan::TurnChance`)
        bool Served = false;            // a raid window that a raid cooldown answers
        bool First = false;             // the pull's first raid window, met at full health
        bool Shielded = false;          // a raid window that a shield on every member is planned for: a defensive of its own is worth less there
        bool PastEnd = false;           // a raid window past the fight's projected end: it costs no other window a defensive and holds none back
        bool Spared = false;            // a raid window about to land that leaves the member well above death without a defensive
    };

    /// A cast drawn at random members is planned for by each of them from this chance on that it is one of them: under it the defensive kept for
    /// it would mostly be kept for nothing.
    constexpr float LEAST_DRAWN_CHANCE = 0.5f;

    /// The chance that a cast at \a targets different members of \a alive draws one of them; 0 under `LEAST_DRAWN_CHANCE`.
    inline float DrawnChance(uint32 targets, uint32 alive)
    {
        float const chance = alive ? std::min(1.0f, float(targets) / float(alive)) : 0.0f;
        return chance >= LEAST_DRAWN_CHANCE ? chance : 0.0f;
    }

    /// One use of the member's own defensives in its whole-fight plan.
    struct FightUse
    {
        uint32 Spell = 0;
        uint32 StartMs = 0;             // its window's first hit
        uint32 RecoveryMs = 0;
        uint32 LeadMs = 0;              // it is fired this long before that hit
        uint32 AtMs = 0;                // `StartMs`, moved by how much earlier or later than the usual lead it is fired
        bool PastEnd = false;           // `BurstWindow::PastEnd`
    };

    /// The member's defensives over every window it is expected to live through, one defensive a window; a window a standing
    /// defensive reaches has its own. One that only gives health (`Defensive::MoreHealth`) is placed on the raid windows the others leave,
    /// and a raid window it stands over still takes another. The party's \a raid damage windows come before the bursts: they hit every member, a burst
    /// only the members the script draws. A defensive that lowers a party-wide hit (`Defensive::Share`) is placed on them from the
    /// first one on, the longest cooldown first, each time it is back: on as many as it can, of those on the ones no raid cooldown answers
    /// (`BurstWindow::Served`: it takes a small share), a window every member is shielded in (`BurstWindow::Shielded`) for half of another, and on the pull's first (`BurstWindow::First`) only where that costs no other. What is left is placed on the bursts, those that answer
    /// an aimed spell (`Defensive::SpellHits`) before the others and the one that comes back soonest first, every use at least its cooldown from its others and none before it is ready: the bursts whose chances
    /// (`BurstWindow::Chance`) add up to the most, and of the ways to reach that the latest, when the healer has the fewest cooldowns left. One with
    /// several charges is placed on every burst it has a charge for beside its other uses, the likeliest first.
    /// Windows a little closer together than a cooldown share it too: a use on a raid window may be fired earlier, up to 5 s and as long as its
    /// aura stands 3 s past the hit, so that it is back for the next one, one past the fight's projected end (`BurstWindow::PastEnd`) too.
    /// A raid window that spares the member (`BurstWindow::Spared`) takes none that would still recover at the next one before the fight's projected end:
    /// it stays for the window that comes on a hurt member.
    /// \a form: the member takes a form for a hit on the whole party that no defensive answers (a Feral's Bear Form). Its shortest cooldown
    /// then answers the pull's first raid window (\a firstMs; 0: it has landed), its longest the ones after it each time it is back, and
    /// the others are free for the bursts.
    std::vector<FightUse> PlanFight(std::vector<BurstWindow> windows, std::vector<Defensive> const& defensives, uint32 nowMs, uint32 leadMs,
        std::vector<BurstWindow> raid = {}, bool form = false, uint32 firstMs = 0);

    /// Whether casting \a spell now would leave it recovering at a window of \a uses the fight is expected to reach: false once that window is
    /// \a leadMs away. \a againInMs: when the spell is ready again after that cast (`Defensive::AgainInMs`), without it the use's own recovery.
    bool KeptForFight(uint32 spell, std::vector<FightUse> const& uses, uint32 nowMs, uint32 leadMs, std::optional<uint32> againInMs = {});

    /// A member and its cooldown that guards the party from magic alone (Anti-Magic Zone).
    struct GuardHolder
    {
        ObjectGuid Bot;
        Defensive Guard;
    };

    /// One such cooldown given to one burst of throws.
    struct GuardUse
    {
        ObjectGuid Bot;
        FightUse Use;
        uint32 EndMs = 0;               // the burst's last hit
    };

    /// The cooldowns against magic over the \a bursts of magic throws the fight still has, placed as a member's own defensives are
    /// (`PlanFight`): each on as many bursts as it is back for, one a burst.
    std::vector<GuardUse> PlanGuards(std::vector<BurstWindow> bursts, std::vector<GuardHolder> const& holders, uint32 nowMs, uint32 leadMs);

    /// What a shield on the whole party is worth at a raid window (`BurstWindow::Chance`): the share of the \a members with nothing of their own
    /// (\a open), times \a weight. Of windows worth the same the first is taken (\a turn: its place among those to come): the end of the
    /// fight the later ones are counted to is an estimate.
    constexpr float SHIELD_LATER_COST = 0.002f;     // above the tolerance `PlanFight` compares with, far below one member of a party of five
    constexpr float ShieldWorth(uint32 open, uint32 members, float weight, uint32 turn)
    {
        return float(open) / float(members) * weight - SHIELD_LATER_COST * float(turn);
    }

    /// Whether a burst that deals \a unreduced to a member every throw hits takes a guard: it kills a living member, the one with the least
    /// maximum health (\a leastMax) before any other. A tank's health says nothing of what the others outlive.
    inline bool BurstNeedsGuard(float unreduced, float leastMax) { return leastMax > 0.0f && unreduced >= leastMax; }

    /// A trinket that shields every member hands out its barriers one after another: the first stands this long after its use, the last this long.
    constexpr uint32 PARTY_SHIELD_FIRST_BARRIER_MS = 1600;
    constexpr uint32 PARTY_SHIELD_LAST_BARRIER_MS = 3600;
    /// It goes out before any other cast of its bearer from this long before the hit: one cast later the last barriers would come after it.
    constexpr uint32 PARTY_SHIELD_CAST_MS = 2000;
    /// Whether that trinket goes out now, before any other cast, for a hit on the whole party that lands in \a landsInMs.
    constexpr bool PartyShieldGoesFirst(int64 landsInMs)
    {
        return landsInMs >= int64(PARTY_SHIELD_FIRST_BARRIER_MS) && landsInMs <= int64(PARTY_SHIELD_LAST_BARRIER_MS + PARTY_SHIELD_CAST_MS);
    }

    /// Whether \a bot's \a spell waits for a burst of \a guards it would not be back for.
    bool GuardKept(std::vector<GuardUse> const& guards, ObjectGuid bot, uint32 spell, uint32 nowMs, uint32 leadMs);

    /// Whether a cast that spends \a spend of a resource, \a power of it left now, leaves the \a cost of a defensive ordered for \a inMs from
    /// now, with what comes back by then. A cast that spends none of it always does.
    bool LeavesCost(int32 power, int32 spend, int32 cost, float regenPerSec, uint32 inMs);

    /// Whether a defensive goes out in the middle of an urgent hazard escape: one of its own (\a share: what it takes off a hit) that neither
    /// stops nor moves the member nor ends the form it runs in.
    bool GoesOnEscape(bool holdsInPlace, bool movesCaster, bool onSelf, float share, bool endsForm);

    /// Whether a due defensive breaks the bot's own cast: \a castLeftMs of it are left, and the hit lands before the defensive could
    /// follow it by \a minLeadMs.
    bool BreaksOwnCast(uint32 castLeftMs, uint32 landMs, uint32 nowMs, uint32 minLeadMs);

    /// Whether the cast of \a spell by the member of \a order answers that order: its own spell does, another defensive only when the hit it is for
    /// leaves the member above \a floorPct with the \a takesOffPct (% of the maximum health) that one takes off. \a projectedPct: the last prediction
    /// of that hit; the lower of it and the order's own counts.
    bool Closes(Order const& order, uint32 spell, float takesOffPct, float projectedPct, float floorPct);

    /// What another defensive takes off a hit that leaves the member at \a projectedPct from \a healthPct, % of the maximum health: what it is worth
    /// over its whole effect (\a worthPct; 0: not known), its \a share of the hit at least, all of it for an immunity.
    float TakenOff(float healthPct, float projectedPct, float worthPct, float share);

    /// Whether a cast that holds its caster for the longer of \a globalMs and \a castMs keeps a defensive ordered for a hit at \a landMs from going out
    /// \a leadMs before it.
    bool HoldsOrder(uint32 landMs, uint32 nowMs, uint32 globalMs, uint32 castMs, uint32 leadMs);

    /// One hit a boss cast deals its victim (game time).
    struct TankHit
    {
        ObjectGuid Member;
        uint32 LandMs = 0;
        uint32 Spell = 0;
        uint64 Key = 0;                 // the boss event it comes from
        uint32 DueMs = 0;               // its cast starts
        float Damage = 0.0f;            // its damage on the member before absorbs, Stagger and passing reductions
        bool AskExternal = true;        // the external lane asks for an external ahead of it
        bool Magic = false;             // its hit is not physical
    };

    /// Adds to \a hits those of \a before whose cast has started and that have not landed: a boss event leaves its timer when the
    /// cast starts. One of the same event due within \a sameEventMs of it is the same hit.
    void KeepLandingHits(std::vector<TankHit>& hits, std::vector<TankHit> const& before, uint32 nowMs, uint32 sameEventMs);

    /// Milliseconds until the next hit of \a hits (with \a magic: of those that are not physical) on \a member that deals
    /// \a leastDamage or more; -1 with none.
    int32 NextTankHitMs(std::vector<TankHit> const& hits, ObjectGuid const& member, float leastDamage, uint32 nowMs, bool magic = false);

    /// One hit a boss script declares ahead of time that lands on players it picks at random.
    struct DeclaredHit
    {
        uint32 InMs = 0;                // until it lands
        bool Own = false;               // the member is one of those picked (it carries the mark)
        float Pct = 0.0f;               // `Own`: its damage at its hardest roll in percent of the member's maximum health, before absorbs
        float MeanPct = 0.0f;           // ... and at its mean roll
        bool Physical = false;          // `Own`: only of the physical school
        uint32 Spell = 0;               // the spell that deals it
        ObjectGuid Caster;              // `Own`: the creature that deals it
    };

    /// The hardest of \a hits (with \a physical: of the physical ones) on the member itself that lands within \a withinMs, in percent of its
    /// maximum health; 0 with none.
    float MarkedHitPct(std::vector<DeclaredHit> const& hits, uint32 withinMs, bool physical = false);

    /// A hit at members picked at random that a member may take: one that flies at it, or one that is still to be thrown.
    struct ThrowRisk
    {
        uint32 Spell = 0;
        uint32 LaunchMs = 0;            // until it is thrown: a share is taken off it as it leaves
        uint32 LandMs = 0;              // until it lands: absorbs, immunities and health count then
        bool Thrown = false;            // it flies at the member
        float Chance = 1.0f;            // that this member is drawn
        float Pct = 0.0f;               // the hardest it is expected to land, % of the member's maximum health, before absorbs
        float AbsorbPct = 0.0f;         // what stands against its school

        bool Kills(float healthPct) const { return Pct > 0.0f && Pct - AbsorbPct >= healthPct; }
    };

    /// What the member itself does about a hit that kills it.
    struct ThrowAnswer
    {
        uint32 Spell = 0;               // one of its defensives
        bool Potion = false;            // else its health potion
    };

    /// A defensive goes up this long before a throw leaves that draws the member at `LEAST_DRAWN_CHANCE` or more: until then the healer
    /// may raise the member.
    constexpr uint32 THROW_ANSWER_MS = 500;

    /// The member's answer at \a healthPct to \a risk: nothing while it outlives the hit; before the throw the ready defensive that leaves it alive,
    /// the one that is back soonest first; once the throw flies at it only an immunity or more health still counts, then the potion. One that
    /// answers area hits or swings alone, or that leaves the hit deadly, is not spent.
    ThrowAnswer AnswerThrow(ThrowRisk const& risk, float healthPct, std::vector<Defensive> const& defensives);

    /// Milliseconds until the first of \a hits that is or can be aimed at the member; -1 with none.
    int32 NextRandomHitMs(std::vector<DeclaredHit> const& hits);

    /// Milliseconds until the next of \a bursts begins, 0 while one runs, -1 with none left.
    int32 NextBurstMs(std::vector<BurstWindow> const& bursts, uint32 nowMs);

    /// The time until which a burst under way still lands on the party (0: none): its last throw and that one's \a flightMs. \a bursts hold
    /// the throws still to come, so one is under way from \a leadMs before its first throw, and \a untilMs, the last answer, stands until it
    /// has passed.
    uint32 BurstUntilMs(std::vector<BurstWindow> const& bursts, uint32 untilMs, uint32 nowMs, uint32 leadMs, uint32 flightMs);

    struct Member
    {
        ObjectGuid Guid;
        std::string Name;
        ObjectGuid Party;
        bool Alive = true;
        float HealthPct = 100.0f;
        uint32 CoveredUntilMs = 0;      // an external's aura stands, or an external order is open on it, until then (0: none)
        std::vector<Defensive> Defensives;
        std::vector<Hit> Hits;
        std::vector<FightUse> Fight;    // its whole-fight plan: a defensive kept for a later window answers no other hit
        uint32 PrisonMs = 0;            // a prison lands on it then, in which it casts no defensive (0: none known)
    };

    /// When a member fires a defensive of \a durationMs (0: not known) for a hit at \a landMs that it would else fire at \a fireAtMs, with a prison
    /// that lands on it at \a prisonMs (0: none) before that: PRISON_LEAD_MS ahead of the prison. None when its aura ends before the hit then.
    inline constexpr uint32 PRISON_LEAD_MS = 1000;
    std::optional<uint32> FireBeforePrison(uint32 fireAtMs, uint32 landMs, uint32 prisonMs, uint32 durationMs, uint32 nowMs);

    struct Snapshot
    {
        uint32 NowMs = 0;
        std::vector<ObjectGuid> Parties;
        std::vector<Member> Members;

        Member const* FindMember(ObjectGuid guid) const { return BotOrder::FindIn(Members, &Member::Guid, guid); }
    };

    struct Config
    {
        uint32 AckTimeoutMs = 600;      // an order not acknowledged within this: refused{unknown}
        uint32 LeadMs = 1500;           // the defensive is fired this long before the hit lands (less for a short aura)
        uint32 MinLeadMs = 300;         // ... and never later than this before it
        uint32 FreeLeadMs = 600;        // no cast of the member's own holds it from this long before the hit on
        uint32 SameHitMs = 1500;        // two predictions of one caster's ability on one member this close are one hit
        uint32 NeedHoldMs = 1200;       // a hit no longer predicted is kept this long
        uint32 OutcomeMs = 1500;        // a fired order with no aura this long: missed{no_outcome}
        uint32 WatchMs = 2000;          // the hit's lowest health is watched to this long past the landing
        uint32 KeepMs = 60000;          // a closed record stays this long
    };

    /// One predicted hit the lane tracks, from its first prediction to the end of its watch.
    struct Need
    {
        ObjectGuid Party;
        ObjectGuid Member;
        std::string Name;
        ObjectGuid Caster;
        uint32 Spell = 0;
        uint32 FirstMs = 0;
        uint32 LastMs = 0;              // last predicted
        uint32 LandMs = 0;
        float ProjectedPct = 100.0f;
        uint32 CoveredUntilMs = 0;      // an external covered the member when last seen
        bool ThroughCover = false;      // `Hit::ThroughCover` when last predicted
        bool ThroughOwn = false;        // `Hit::ThroughOwn` when last predicted
        bool OwnStanding = false;       // a defensive of the member's own already stood over the landing
        bool NoDefensive = false;       // the last plan found no defensive ready by the hit
        std::string NoneWhy;            // ... and what kept each of the member's: `<spell>:refused|kept|not_ready(<ms>)`
        uint32 Planned = 0;             // `Hit::Planned`
        uint32 PlannedLeadMs = 0;       // `Hit::PlannedLeadMs`
        uint64 Order = 0;               // the last order given for it
        uint32 Orders = 0;              // the orders given for it
        float LowestPct = 100.0f;       // the member's lowest health from the first prediction to the watch's end
        bool Died = false;
        bool Reported = false;          // its result row is written
    };

    struct State
    {
        std::vector<Need> Needs;                    // bot-state: owner State
        std::vector<ObjectGuid> Parties;            // bot-state: owner State
    };

    class Lane
    {
    public:
        Lane(BotOrder::Board& board, State& state) : _board(board), _state(state) { }

        BotOrder::Board const& Board() const { return _board; }
        auto Orders() const { return std::as_const(_board).Of(OrderKind::Defensive); }
        Order* Find(uint64 id);
        std::vector<Need>& Needs() { return _state.Needs; }
        std::vector<Need> const& Needs() const { return _state.Needs; }

        /// What a cast defensive takes off, for the order it may close.
        struct Protection
        {
            float HealthPct = 100.0f;       // its caster's health
            float WorthPct = 0.0f;          // `Defensive::WorthPct`
            float Share = 0.0f;             // `Defensive::Share`
            float FloorPct = 0.0f;          // a hit that leaves less is deadly
        };

        /// \a bot cast its defensive \a spell (SPELL_CAST_OK): the unfired order it answers (`Closes`) -> Fired (-> Landed when \a standing).
        /// With no such order an `Own` record is added, and an order it does not answer stays open. Returns the order id.
        uint64 Fire(ObjectGuid bot, std::string const& botName, ObjectGuid party, uint32 spell, bool standing, uint32 nowMs, Protection const& cast);

        /// The controller's sweep: the needs updated from the snapshot's hits and health, then ack timeouts, members dead or
        /// gone, covered or vanished hits, deadlines, outcomes.
        void Sweep(Snapshot const& snapshot, Config const& config);
        void Commit(Snapshot const& snapshot, std::vector<Order> orders);

        /// The unfired order \a bot holds and has accepted (null: none).
        Order const* AcceptedOrderOf(ObjectGuid bot) const { return BotOrder::AcceptedOf(Orders(), bot); }
        /// Whether \a bot's own `self_deadly` rows wait for its order: it holds an unfired order, or a fired one whose hit has
        /// not landed yet.
        bool Holds(ObjectGuid bot, uint32 nowMs) const;
        bool Planned(ObjectGuid party) const;

    private:
        BotOrder::Board& _board;
        State& _state;
    };

    /// One raid damage window of the party: what it is expected to deal one member, and whether the party meets it at full
    /// health before any window of the pull landed.
    struct DamageWindow
    {
        uint32 StartMs = 0;
        uint32 EndMs = 0;
        float Weight = 0.0f;
        bool Fresh = false;
    };

    /// The member's own state for `HeldForWindow`.
    struct HoldInput
    {
        uint32 NowMs = 0;
        float Health = 0.0f;
        float MaxHealth = 1.0f;
        float HealPerSec = 0.0f;        // the healing it receives a second
        bool Danger = false;            // low, or projected to die, now
        float PresentLowest = 0.0f;     // the lowest health the damage on its way now is projected to leave it
        uint32 LeadMs = 2000;           // a window starting within this is answered now
        float FloorPct = 35.0f;         // a window it ends under this without a defensive needs one
        float DieNowPct = 25.0f;        // at or under this health every ready defensive may be spent
        bool LossAhead = false;         // a hit or periodic damage on its way takes health from the member
        bool HitAhead = false;          // a hit still to land, not periodic damage alone, takes it to `PresentLowest`
    };

    /// Whether a heavy hit landing \a landMs needs no wall: one of the \a shorts, the short mitigation a tank's rotation casts for such a
    /// hit, stands over it, or is ready \a leadMs before it.
    bool AnsweredByShort(std::vector<Defensive> const& shorts, uint32 landMs, uint32 nowMs, uint32 leadMs);

    /// Whether the member keeps a defensive its whole-fight plan holds for a later window (`KeptForFight`) through what is on its way
    /// now. It goes to a member at or under `DieNowPct` that still loses health, and to one at half its health or less that a hit to
    /// come leaves at or under it. Periodic damage alone, however much is still to tick, does not take it above that: the member
    /// is healed while it ticks, and the burst the defensive is held for comes with the member's health low from it.
    bool KeepsPlanned(HoldInput const& in);

    /// Whether the member keeps its defensive \a spell for a raid damage window of its party rather than cast it now. One
    /// defensive answers one moment: another of its own that stands, or one that is ready and comes back sooner, goes first.
    /// In danger the last one ready is spent, unless the member is projected to outlive the damage on its way (more than
    /// `DieNowPct` of its health left) and a later window that finds the defensive still recovering takes more than that
    /// damage does and leaves the member under `FloorPct`. False with no window known.
    bool HeldForWindow(uint32 spell, std::vector<Defensive> const& defensives, std::vector<DamageWindow> windows, HoldInput const& in);

    /// Whether a defensive ready in \a readyInMs can be cast at \a fireAtMs, or now once that moment is reached.
    bool ReadyByFire(uint32 readyInMs, uint32 fireAtMs, uint32 nowMs);

    /// The new orders: one per hit that lands later than now, that no external covers, no defensive of the member stands
    /// over and no open order serves, to the member itself with the defensive ready by the fire time that fits what is expected
    /// under it (`BotDefensiveValue::Fittest`), the one back soonest where no worth is known (a spell refused on this hit before is
    /// skipped). A hit the value rule itself adds (its caster is the member, its spell the defensive) takes that defensive or none.
    std::vector<Order> PlanDefensives(Snapshot const& snapshot, Lane& lane, Config const& config);

    /// Moves the unfired order of \a need's member, issued for a later hit, to this nearer one that kills it: a member holds one order at a
    /// time. Only with its defensive ready by then, and not for a hit the whole-fight plan gives a defensive.
    bool PullForward(Snapshot const& snapshot, Lane& lane, Need& need, Config const& config);
}

/// The lust lane of the instance's order board: the raid's Bloodlust (or Heroism, Time Warp, Fury of the Aspects) cast by
/// one member at the pull plan's moment (`BotPullPlan`, its `Lust` entry), or, on the trash of a running Mythic Keystone,
/// at the moment a creature of a route pull the guide's `lust` lines name (`bot_dungeon_lust`) joins the party's pull.
///
/// One order per party and pull, to the member the plan's entry names, fired at the pull plus the entry's moment and by its
/// window's end. The member acknowledges it (or refuses: dead, stunned, silenced, the spell unknown or not back by the
/// moment, sated, out of the boss's reach); a refusal leaves the member out of the plan's lust entries and the re-plan names
/// another, whose order replaces the refused one. The cast fires the order; the raid haste aura seen on the party lands it.
/// While the party's plan holds a lust entry not yet spent, the rotation's own lust rows wait; once the window closes with
/// no lust they cast it as before. A lust the rotation (or another member) cast with no order is recorded as `Own`.
///
/// Times are `getMSTime()` milliseconds, the pull plan's clock. Nothing here reads the world.
namespace BotLustPlan
{
    using BotOrder::After;
    using BotOrder::Diff;
    using BotOrder::IsOpen;
    using BotOrder::IsUnfired;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;

    /// One party with a pull plan.
    struct Party
    {
        ObjectGuid Guid;
        ObjectGuid Boss;
        uint32 BossEntry = 0;
        bool Engaged = false;
        uint32 PullMs = 0;              // the pull (Engaged)
        // The plan's lust entry (EntryId 0: none, or none left to cast).
        uint32 EntryId = 0;
        uint32 EntryAtMs = 0;           // its moment, from the pull
        uint32 EntryEndMs = 0;          // its window's end, from the pull
        ObjectGuid Bot;
        std::string BotName;
        uint32 Spell = 0;
        uint32 Candidates = 0;          // the members with a lust spell
        // The raid haste aura seen on the party this pull: its caster and spell, and the members carrying it.
        bool Spent = false;
        ObjectGuid SpentBy;
        std::string SpentByName;
        uint32 SpentSpell = 0;
        uint32 Buffed = 0;
    };

    struct Snapshot
    {
        uint32 NowMs = 0;
        std::vector<Party> Parties;

        Party const* FindParty(ObjectGuid guid) const;
    };

    struct Config
    {
        uint32 AckTimeoutMs = 600;      // an order not acknowledged within this: refused{unknown}
        uint32 OutcomeMs = 1500;        // a fired order with no aura on the party this long: missed{no_outcome}
        uint32 KeepMs = 120000;         // a closed record stays this long
    };

    /// A party's trash pull in a running Mythic Keystone: from its first member in combat to the last out of it.
    struct KeystonePull
    {
        uint32 PullMs = 0;              // the first member in combat
        uint32 QualifiedMs = 0;         // from the pull, when a creature of a guide lust route pull joined it
        ObjectGuid Victim;              // that creature (the order's reach is measured to it)
        uint32 VictimEntry = 0;
        ObjectGuid Bot;                 // the member that casts the lust
        std::string BotName;
        uint32 Spell = 0;

        /// The lust's moment and the end of its window, from the pull: the schedule's answer comes at the stand, so it is cast at once.
        /// The moment of a boss pull's plan (`BotPullPlan::LustMomentMs`) is no part of it.
        uint32 AtMs() const { return QualifiedMs; }
        uint32 EndMs(uint32 windowMs) const { return QualifiedMs + windowMs; }
        /// Whether that window has passed \a sinceMs after the pull.
        bool Over(uint32 sinceMs, uint32 windowMs) const { return !Victim.IsEmpty() && sinceMs > EndMs(windowMs); }
    };

    /// What `BotLustOrders` keeps of one party's schedule (`BotLustSchedule`) between its evaluations.
    struct ScheduleState
    {
        uint32 EvalMs = 0;
        uint32 FightMs = 0;             // the party last seen fighting
        uint32 JoinedMs = 0;            // the last creature that joined the fight
        std::set<ObjectGuid> Fighting;   // bot-state: owner ScheduleState
        uint32 Taken = 0;               // the creatures of a chained gather the party takes (0: whole gathers)
        double RouteSec = 0.0;          // the route's projected time at the first evaluation, made at RouteMs
        uint32 RouteMs = 0;
        double HeldWorth = 0.0;         // the most the held fight was worth (0: not held)
        bool Hold = false;
        bool Granted = true;            // the last answer gives the fight now the haste, or nobody has one to give
        bool PotionWaits = false;
        bool BurstSettles = false;      // the pack does not stand yet: a major cooldown waits for it
        bool BurstCloses = false;       // its creatures are on their way to the tank's place: a shorter one waits too
        uint32 BurstStandMs = 0;        // when a gather last stood
        uint32 BurstJoinMs = 0;         // since when the pack that stands is on its way to its boss (0: it is not)
        uint32 BurstRestMs = 0;         // since when the cooldowns wait for the rest of the gather the party fights (0: they do not)
        double BurstNow = 0.0;          // the fight now over a major cooldown's window, and the fights ahead measured the same way
        std::vector<BotLustSchedule::Fight> BurstLater;     // bot-state: owner ScheduleState
        float GatherX = 0.0f, GatherY = 0.0f;   // where the first gather of `BurstLater` stands
        bool Stands = false;            // what fights the party stands with the tank (not on its way to him)
        std::vector<BotLustSchedule::Fight> Ahead;          // bot-state: owner ScheduleState - the fights ahead over whole gathers, as of AheadMs
        uint32 AheadMs = 0;
        uint32 LoggedBurst = UINT32_MAX;
        uint32 LoggedAnswer = UINT32_MAX;
        uint32 LoggedNext = 0;
    };

    struct State
    {
        std::vector<std::pair<ObjectGuid, uint32>> OwnRecorded;     // bot-state: owner State - (party, pull) whose lust has a record
        std::map<ObjectGuid, KeystonePull> KeystonePulls;           // bot-state: owner State - per party, its keystone trash pull (BotRotationMgr::PlanLustOrders)
        std::map<ObjectGuid, ScheduleState> Schedules;             // bot-state: owner State - per party (BotLustOrders)
    };

    class Lane
    {
    public:
        Lane(BotOrder::Board& board, State& state) : _board(board), _state(state) { }

        BotOrder::Board const& Board() const { return _board; }
        auto Orders() const { return std::as_const(_board).Of(OrderKind::Lust); }
        Order* Find(uint64 id);

        /// \a bot cast its lust \a spell (SPELL_CAST_OK) on its order: the unfired order -> Fired. Returns the order id (0: none).
        uint64 Fire(ObjectGuid bot, uint32 spell, uint32 nowMs);

        /// The controller's sweep: ack timeouts, deadlines, the plan's end, the aura seen (Landed, or Cancelled{covered} for an
        /// unfired order), fired orders with no aura; and an `Own` record of a lust no order fired.
        void Sweep(Snapshot const& snapshot, Config const& config);
        void Commit(std::vector<Order> orders);

        /// The open order (unfired, or fired with no outcome) of \a party in the pull at \a pullMs (null: none).
        Order const* OpenOrderOf(ObjectGuid party, uint32 pullMs) const;
        /// The orders of \a party in the pull at \a pullMs so far, and the last of them (null: none).
        uint32 OrdersOf(ObjectGuid party, uint32 pullMs, Order const** last) const;

    private:
        BotOrder::Board& _board;
        State& _state;
    };

    /// Whether the member of \a order may be ordered the same lust again in the pull: it refused for a reason that passes, REFUSED_AGAIN_MS ago, and
    /// did not cast it.
    constexpr uint32 REFUSED_AGAIN_MS = 500;
    bool AskedAgain(Order const& order, uint32 nowMs);

    /// The new orders: one per engaged party whose plan names a lust member, whose aura is not seen yet, with no open order
    /// and its window still open; none again to a member whose order of this pull failed for good (`AskedAgain`).
    std::vector<Order> PlanLust(Snapshot const& snapshot, Lane const& lane);
}

#endif // TRINITYCORE_BOT_RESOURCE_PLANNER_H
