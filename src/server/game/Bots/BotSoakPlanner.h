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

#ifndef TRINITYCORE_BOT_SOAK_PLANNER_H
#define TRINITYCORE_BOT_SOAK_PLANNER_H

#include "BotOrderBoard.h"
#include "BotTurn.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

/// The soak lane of the instance's order board (`BotOrder::Board`): which members stand in an encounter's soak circle
/// (`bot_encounter_soak`) for each soak cast, and where.
///
/// A need is one soak cast in progress (its caster and cast instance). The planner chooses how many hits the cast takes
/// (`HitsFor`) and gives each chosen member one `Soak` order: the member the circle forms on (the marked member) holds
/// still, every other soaker walks into the circle. The soakers are the living non-tank members nearest the circle that
/// reach it before the cast lands; a healer is not walked more than `MaxWalkYd` for it. A human, or a tank, already in
/// the circle is a hit the plan counts on and is not ordered; a human who walks in after the plan stands down the bots
/// still walking in beyond the planned hits, the farthest first (`Cancelled{covered}`). An order its bot refuses (dead, stunned, or out of reach:
/// the executor checks on every tick until it stands in the circle) or does not acknowledge is given to the nearest
/// member whose run in the time left reaches the circle, while the cast still leaves time to walk in. The outcome comes from the cast itself: as it lands, the members its area hits are reported (`Landed`), an
/// ordered member it does not hit is `Missed`; a cast that stops before it lands cancels its orders, and one that ends
/// with no report expires them.
///
/// Nothing here reads the world: the controller builds a `Snapshot` on the instance map's worker, the planner is a
/// function of it and the board, each bot's tick (`BotAI::UpdateEncounterSoak`) acknowledges and carries the order out,
/// and the spell's target selection reports the hit. Times are `getMSTime()` milliseconds.
namespace BotSoakPlan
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

    /// The share of a soaker's straight-line run a plan counts on (paths wind, a bot starts late): a member is chosen, and an
    /// accepted order is kept, only while it reaches the circle at this share of its run speed in the time left.
    constexpr float TravelSlack = 0.6f;

    /// One coming hit as one member will take it, its own planned defensive and the planned raid cooldown counted: one on the whole
    /// party, or a burst of throws at random members, of which it takes the mean share.
    struct PartyHit
    {
        uint32 InMs = 0;                // its first damage lands in
        uint32 SpanMs = 0;              // ... and its last this long after it
        float LossPct = 0.0f;           // the health it takes, % of the member's maximum (0: no hit known)
    };

    /// The damage over time a touch leaves on one member.
    struct TouchAura
    {
        uint32 Aura = 0;
        uint32 Stacks = 0;              // the stacks it carries now
        uint32 LeftMs = 0;              // ... and until they end
        float TickPct = 0.0f;           // what one tick of one stack takes, % of the member's maximum health
        uint32 PeriodMs = 0;            // from tick to tick
        uint32 DurationMs = 0;          // how long a new stack lasts
        bool InitialTick = false;       // the first stack ticks as it comes on; one more keeps the ticks' cadence
    };

    /// One member of a run party on the instance.
    struct Member
    {
        ObjectGuid Guid;
        std::string Name;
        ObjectGuid Party;
        bool Bot = true;                // a human is never ordered
        bool Alive = true;
        bool CanMove = true;            // not stunned, rooted, feared or confused
        bool Tank = false;
        bool Healer = false;
        float X = 0.0f;
        float Y = 0.0f;
        float RunSpeed = 7.0f;          // yards per second
        float WorkX = 0.0f;             // the boss it fights
        float WorkY = 0.0f;
        float WorkYd = -1.0f;           // ... and how far from there it still does (negative: not known)
        bool WorkStands = false;        // its casts need it to stand: every yard it walks takes from them
        bool BossCasts = false;         // the boss casts: it stands and strikes nobody, whoever tanks it
        float HealthPct = 100.0f;
        std::vector<std::pair<uint32, uint32>> AuraStacks;  // (aura, stacks) of each aura a cast's `PreferLowAura` names
        std::vector<PartyHit> Hits;     // the hits known to come, by their time
        float HealPctPerSec = 0.0f;     // the healing it receives a second while the party is hurt, % of its maximum health
        std::vector<TouchAura> Touches; // what each aura a cast's `PreferLowAura` names does to it, where it is known
        uint32 ImmuneMs = 0;            // an immunity that keeps those auras off it stands this long yet
        bool ShellReady = false;        // ... or is its own to cast as it steps on a circle (`TouchShells`)
        uint32 SideShell = 0;           // an immunity (`SideShells`) that keeps off it what waits outside the whole party's circle: ready, or standing
        uint32 SideShellMs = 0;         // ... for this long

        TouchAura const* TouchOf(uint32 aura) const;
        /// The stacks of \a aura the member carries (0 when it is not listed).
        uint32 StacksOf(uint32 aura) const;
    };

    /// A cure the party has for the aura of a touch: it takes every stack off one member.
    struct Cure
    {
        uint32 ReadyInMs = 0;
        uint32 RecoveryMs = 0;
    };

    /// How many of \a cures' uses fall between \a fromMs and \a untilMs (from now).
    uint32 CuresBetween(std::vector<Cure> const& cures, uint32 fromMs, uint32 untilMs);

    /// One soak cast in progress.
    struct Cast
    {
        ObjectGuid Party;               // the run party whose encounter rule it answers
        ObjectGuid Caster;
        uint32 CasterEntry = 0;
        ObjectGuid CastId;
        uint32 Spell = 0;
        ObjectGuid Marked;              // the member the circle forms on (empty: the circle is round the caster)
        float X = 0.0f;                 // the circle's centre now
        float Y = 0.0f;
        float Radius = 0.0f;
        uint8 RuleSoakers = 0;          // the rule's soaker count (`bot_encounter_soak.soakers`): the cap
        bool AtCaster = false;
        uint32 PreferLowAura = 0;       // the soakers with the fewest stacks of this aura are taken first (0: none)
        bool UnderImpact = false;       // an areatrigger circle a scripted impact still to land covers (`NotePendingImpact`)
        bool Standing = false;          // the circle is on the ground already (an areatrigger), RemainingMs until it is gone
        bool Projected = false;         // the caster has not begun it: its script's schedule names it, RemainingMs until its end
        int32 RemainingMs = 0;
        uint32 BurstMs = 0;             // a burst of throws at the party is under way: until its last one has landed
        uint32 AgeMs = 0;               // since an areatrigger circle appeared
        std::vector<std::pair<ObjectGuid, float>> Ways;     // the way of a member to the centre round what hurts between, where it is known
        std::vector<ObjectGuid> Planned;    // the members the pull plan assigned to it ahead (`BotPullPlan`): soakers taken first
        std::vector<Cure> Cures;        // the party's cures for `PreferLowAura`
    };

    struct Snapshot
    {
        uint32 NowMs = 0;
        std::vector<ObjectGuid> Parties;    // the parties planned this tick
        std::vector<Member> Members;
        std::vector<Cast> Casts;

        Member const* FindMember(ObjectGuid guid) const { return BotOrder::FindIn(Members, &Member::Guid, guid); }
        Cast const* FindCast(ObjectGuid caster, ObjectGuid castId) const;
    };

    struct Config
    {
        /// A circle that forms on a marked member takes about this share of the living raid. Its damage is split among the
        /// members it hits and every living member it misses takes the follow-up hit instead (Nek'zali's Hungering Pyre and
        /// Slithering Flame), so the share trades the split's size against the follow-ups; the retail raid finder kills
        /// of Nek'zali stand 13.0 hits against 11.8 Slithering Flames per cast, half the raid.
        float MarkedShare = 0.5f;
        /// The fewest hits a marked circle is planned for while that many members live: fewer leave each soaker a share it
        /// does not survive.
        uint8 MinHits = 8;
        uint32 ReactionMs = BotTurn::LengthMs(); // a soaker starts this long after its order
        float MaxWalkYd = 30.0f;        // a soaker within this always reaches; a healer is never walked further
        /// In a party of at most `TankSoakMembers` the tank clears the touch circles of a `PreferLowAura` rule one after another
        /// (`TankCircles`): its mitigation takes most of the aura's damage, and one dispel takes every stack it gathered, where the
        /// same stacks on four members take four. It starts at `TankSoakHealthPct` health or more.
        uint8 TankSoakMembers = 5;
        float TankSoakHealthPct = 50.0f;
        uint32 TankSoakStacks = 8;      // the stacks it gathers at most, those it carries included
        float TankSoakPace = 0.8f;      // the share of its run speed its way from circle to circle is counted at
        uint32 TankSoakTurnMs = 300;    // ... and its turn at each
        uint32 TankSoakSpareMs = 1500;  // it reaches a circle this long before the circle ends, or leaves it to the others
        uint32 TankSoakHoldMs = 2000;   // with no hit known, a circle on its way is kept from the others this long after it appeared
        /// What a yard of walk weighs beside the stacks and health of a small party's soaker (`TouchCost`).
        float WalkCost = 0.03f;
        /// ... and what the casts a damage dealer loses on the way weigh: one stack more at full health.
        float DamageDealerCost = 1.0f;
        /// Where the member's work is known (`Member::WorkYd`), a second the touch keeps it from that work (`AwaySec`) weighs this many
        /// stacks instead of the yard and the casts above: least for a healer, whose instant heals go on.
        float AwayCost = 2.0f;
        float AwayRangedCost = 1.0f;    // its instant casts go on while it walks
        float AwayTankCost = 2.0f;
        float AwayTankFreeCost = 0.2f;  // ... while the boss casts: nothing strikes the tank and the boss does not follow it
        float AwayHealerCost = 0.2f;
        /// ... and what the health the touch takes from it at each coming hit weighs (`TouchRisk`): this many stacks when it takes
        /// all the member has left there, a member left under `RiskFloorPct` counted as left that much.
        float RiskCost = 6.0f;
        float RiskFloorPct = 10.0f;
        uint32 BurstTurnMs = 2500;      // from one touch circle to the next beside it, for a member that takes several after a burst (`BurstHolds`)
        /// The first soaker of a circle for one with less than this to spare on its walk may fail it: a push, or what comes across its way, costs
        /// as much. The next member is asked too as its own last moment to set out comes (`SecondGoes`).
        uint32 SecondSpareMs = 2000;
        uint32 SecondLastCallMs = 750;
        uint32 CureLeadMs = 500;        // a cure lands this long before the hit its bearer is to meet clean
        uint32 LateMs = 1000;           // no new soaker is ordered once the cast lands within this
        /// A circle for the whole party (`WholeParty`) takes each member off its work only for the walk it needs: its order is
        /// given once the cast's end is no further away than that walk (`WalkInMs`) and this.
        uint32 WholeSlackMs = 1000;
        float WholeStandShare = 0.6f;   // ... counted to this share of the radius, not to the edge
        /// A circle beside the whole party's (`SideStand`) is soaked from the point of it nearest the whole party's circle, this far
        /// inside its edge, and as far inside the whole party's as this where the two overlap.
        float SideInsetYd = 1.0f;
        /// ... by a member that leaves the whole party's circle as late as its walk allows, and only when the point is no further
        /// outside than this (what waits outside hits once a second), further for a tank.
        float SideOutsideYd = 6.0f;
        float SideOutsideTankYd = 10.0f;
        float SideHealthPct = 70.0f;    // ... with this much health, a tank `TankSoakHealthPct`
        float SidePace = 0.85f;         // the share of its run speed that walk is counted at
        uint32 SideOutcomeMs = 200;     // ... that waits this long for the circle's hit to be reported
        uint32 SideSpareMs = 1000;      // ... and the time it is there ahead of the circle's end
        /// A member that needs its immunity for the stand is asked this much earlier: a global cooldown that has just begun ends within it.
        uint32 ShellLeadMs = 1500;
        float ShellWaitInsetYd = 3.0f;  // ... and waits for it this far inside the whole party's circle, so that a push leaves it in there
        /// An areatrigger circle under a pending impact gets its first soaker once the impacts are over, or once this
        /// little of it is left: a soaker does not walk through the impacts still landing round it while it has time.
        uint32 ImpactHoldMs = 6000;
        uint32 SoakTurnMs = 30000;      // a member that stood in such a circle this recently comes after the other (`KeptFromDealers`)
        uint32 AckTimeoutMs = 600;      // an order not acknowledged within this (a few bot ticks): refused{unknown}
        uint32 OutcomeMs = 1500;        // a cast past its end with no hit reported this long: its orders expire{no_outcome}
        uint32 KeepMs = 60000;          // a closed record stays this long
    };

    /// Whether \a cast is a circle on the ground that one member of a small party stands in until it ends, with no aura to share out:
    /// its hit is one the healer or the tank bears without help. The healer takes the first, for its instant heals go on in it; the
    /// tank the one that follows, or one beside the circle the whole party stands in; a damage dealer goes when neither can.
    inline bool KeptFromDealers(Cast const& cast, uint32 members, Config const& config)
    {
        return cast.Standing && !cast.PreferLowAura && cast.RuleSoakers == 1 && members <= config.TankSoakMembers;
    }

    /// Whether \a cast is a circle round its caster, or one on the ground, with a soaker for each of the \a alive members (more
    /// than one): everyone stands in it, the healer and the tank too.
    inline bool WholeParty(Cast const& cast, uint32 alive)
    {
        return (cast.AtCaster || (cast.Standing && !cast.UnderImpact)) && cast.RuleSoakers > 1 && cast.RuleSoakers >= alive;
    }
    /// The time \a member needs from its order until it stands well inside the circle of \a cast.
    uint32 WalkInMs(Member const& member, Cast const& cast, Config const& config);

    /// Where the soaker of a circle stands that lands while the whole party stands in a circle of its own.
    struct SideStand
    {
        float X = 0.0f;
        float Y = 0.0f;
        float OutsideYd = 0.0f;         // how far outside the whole party's circle that is (0: inside both)
        float WholeX = 0.0f;            // the whole party's circle
        float WholeY = 0.0f;
        float WholeYd = 0.0f;
    };

    /// The stand of \a cast's soaker beside \a whole, a circle the whole party stands in (round its caster, with a soaker for each of
    /// the \a alive members); none when \a whole asks nothing of it: another party's, or \a cast's circle lands early enough
    /// for the walk back. A circle that lies inside the other is stood in at its centre.
    std::optional<SideStand> SideStandOf(Cast const& cast, Cast const& whole, uint32 alive, Config const& config);
    std::optional<SideStand> SideStandOf(Cast const& cast, Snapshot const& snapshot, Config const& config);

    /// The time \a member needs from its order until it stands at \a stand, `SideSpareMs` counted.
    uint32 SideWalkMs(Member const& member, SideStand const& stand, Config const& config);

    /// Whether an area that strikes at \a strikeMs leaves a soaker, \a insideYd inside its edge, the time to walk out of it once its
    /// circle has ended at \a circleEndMs.
    bool StrikesPast(int64 circleEndMs, int64 strikeMs, float insideYd, float runSpeed);

    /// A lasting ground area as a member's centre meets it: inside it within Radius of (X, Y).
    struct GroundArea
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;
    };

    /// Where a member of the whole party stands in its circle (\a radius round \a x, \a y): a spot of the circle that lies in the
    /// fewest of the lasting areas that hurt (\a ground), among these one in an area that keeps pushes off (\a holds). The member's own
    /// place while no spot is better, else the spot \a held from before while that is still one, else the one nearest the member.
    /// None while no area of either kind reaches into the circle. A spot off the \a floor of the fight counts as one more area that hurts.
    std::optional<std::pair<float, float>> CircleStand(float x, float y, float radius, std::vector<GroundArea> const& ground,
        std::vector<GroundArea> const& holds, std::pair<float, float> member, std::optional<std::pair<float, float>> const& held,
        std::optional<GroundArea> const& floor = {});

    /// Where a lone soaker stands in a circle that creatures striking at a touch (\a touches, each \a marginYd wider than it strikes)
    /// reach into: its own or the nearest spot out of all of them, by the margin where one is and else just out of their strike. None
    /// while none reaches into the circle, or none of its spots is out of them.
    std::optional<std::pair<float, float>> ClearOfTouch(float x, float y, float radius, std::vector<GroundArea> const& touches, float marginYd,
        std::pair<float, float> member, std::optional<std::pair<float, float>> const& held);

    /// `CircleStand` in the part of the circle within \a nearYd of its centre while a spot there lies in none of \a ground, so the
    /// pushes that follow leave the member in the circle; else in all of it.
    std::optional<std::pair<float, float>> CircleStandNear(float x, float y, float radius, float nearYd, std::vector<GroundArea> const& ground,
        std::vector<GroundArea> const& holds, std::pair<float, float> member, std::optional<std::pair<float, float>> const& held,
        std::optional<GroundArea> const& floor = {});

    /// Whether nobody but the tank sets out for the touch circle \a cast until the burst of throws under way (`Cast::BurstMs`) has landed, so
    /// the aura does not tick between the throws. \a circles are the party's touch circles nobody has an order for: the other members of
    /// the party take them after the burst in the order they end, one each and `BurstTurnMs` later the next, and it holds while \a cast is
    /// reached in time that way. Until then the circle is no other member's to spare the tank the way (`Config::AwayTankCost`).
    bool BurstHolds(Cast const& cast, std::vector<Cast const*> const& circles, std::vector<Member> const& members, Config const& config);

    /// Whether \a member goes to \a stand under its immunity: that one holds from the edge of the whole party's circle until the soak ends.
    bool Shielded(Member const& member, SideStand const& stand, Config const& config);

    /// A soaker that must have its immunity before it leaves the whole party's circle for its stand.
    struct ShellWay
    {
        float ToWaitYd = 0.0f;          // to the point inside the whole party's circle it waits at (`ShellWait`)
        float OutYd = 0.0f;             // from there to the stand
        float OutsideYd = 0.0f;         // the part of it outside
        float RunSpeed = 7.0f;
        int32 RemainingMs = 0;          // until the circle ends
        uint32 ShellMs = 0;             // how long the immunity holds
        uint32 BusyMs = 0;              // a global cooldown keeps it back this long yet
        bool Ready = true;              // the immunity has no cooldown of its own and nothing on the member bars it
    };

    struct ShellStep
    {
        uint32 PressInMs = 0;           // the immunity goes out then: once it holds until the member is back inside, at the latest as the member leaves
        bool GivesUp = false;           // it cannot come in time any more: the member stays inside
    };

    ShellStep StepOfShell(ShellWay const& way, Config const& config);

    /// Where a soaker waits for its immunity: the point of the whole party's circle nearest its stand, `ShellWaitInsetYd` inside the edge.
    std::pair<float, float> ShellWait(float wholeX, float wholeY, float wholeYd, float standX, float standY, Config const& config);

    /// Whether a cast that starts now and holds its caster for the longer of \a globalMs and \a castMs is still holding it in \a pressInMs.
    inline bool HoldsOver(uint32 pressInMs, uint32 globalMs, uint32 castMs) { return (globalMs > castMs ? globalMs : castMs) > pressInMs; }

    /// Whether the whole party's circle keeps everyone out of \a cast's: its stand is further outside than any member goes, and none is shielded there.
    bool KeptOut(Cast const& cast, Snapshot const& snapshot, Config const& config);

    /// One cast the lane tracks: its key, when it lands and whether its hit was reported.
    struct Tracked
    {
        ObjectGuid Party;
        ObjectGuid Caster;
        ObjectGuid CastId;
        uint32 Spell = 0;
        uint32 LandMs = 0;
        uint8 Planned = 0;
        bool Resolved = false;
        uint32 ResolvedMs = 0;
        std::string Unasked;            // why nobody had an order for it on the last plan (`Unasked::Why`), empty while somebody has
    };

    /// A circle of one soaker nobody has an order for after a plan, and why.
    struct Unasked
    {
        ObjectGuid Caster;
        ObjectGuid CastId;
        std::string Why;                // "far": further outside the whole party's circle than anybody goes; "waits": its soaker sets out later;
                                        // "impact": what still lands round it; "late"; "nobody" with what keeps each member
    };

    /// The key a cast not begun yet is planned under (`Cast::Projected`): one per cast of its caster's schedule.
    struct Projection
    {
        ObjectGuid Caster;
        uint32 Spell = 0;
        ObjectGuid Key;
        uint32 LandMs = 0;
    };

    /// A member still collecting touch circles, a tank on its way through several or any member with an order on one: the aura they leave
    /// on it, and when it reaches the last one on its way.
    struct Gathering
    {
        ObjectGuid Bot;
        uint32 Aura = 0;
        uint32 UntilMs = 0;
        uint32 FirstMs = 0;             // when it reaches the first of them
    };

    /// The touch circles of one party: until when some stand or fall that nobody has touched, and when their caster's next ones come.
    struct TouchField
    {
        ObjectGuid Party;
        uint32 Aura = 0;
        uint32 OpenUntilMs = 0;         // 0: none
        uint32 NextMs = 0;              // 0: not known
    };

    /// The soak lane's own state: the casts it tracks and the parties the last plan covered.
    struct State
    {
        std::vector<Gathering> Gatherers;       // bot-state: owner State
        std::vector<TouchField> Fields;         // bot-state: owner State
        std::vector<Projection> Projections;    // bot-state: owner State
        std::vector<Tracked> Casts;             // bot-state: owner State
        std::vector<ObjectGuid> Parties;        // bot-state: owner State
    };

    /// What a cast's landing did to its orders.
    struct LandResult
    {
        bool Tracked = false;
        uint32 Planned = 0;
        uint32 Ordered = 0;             // open orders when it landed
        uint32 Landed = 0;              // ordered members it hit
        uint32 Missed = 0;              // ordered members it did not hit
        uint32 Unordered = 0;           // members it hit with no order
        std::string Unasked;            // why nobody was ordered into it, when nobody was
    };

    /// The hits planned for \a cast with \a alive living members in its party: a marked circle takes `MarkedShare` of
    /// them (rounded up), at least `MinHits` (never more than live), at most the rule's soakers plus the marked member; a
    /// circle round its caster takes the rule's soakers.
    uint32 HitsFor(Cast const& cast, uint32 alive, Config const& config);

    /// The soak records of a board. The ids, the acknowledgement and the change stream are the board's.
    class Lane
    {
    public:
        Lane(BotOrder::Board& board, State& state) : _board(board), _state(state) { }

        BotOrder::Board const& Board() const { return _board; }
        auto Orders() const { return std::as_const(_board).Of(OrderKind::Soak); }
        std::vector<Tracked> const& Casts() const { return _state.Casts; }
        Order* Find(uint64 id);

        /// The key of \a caster's coming cast of \a spell that ends at \a landMs: the one it had on the last tick while its
        /// time moved by less than `SameProjectionMs`, else \a fresh.
        ObjectGuid ProjectionKey(ObjectGuid caster, uint32 spell, uint32 landMs, ObjectGuid fresh);
        /// \a caster began the cast of \a spell: its next one is another projection.
        void EndProjection(ObjectGuid caster, uint32 spell);
        static constexpr uint32 SameProjectionMs = 5000;
        /// The last circle's own aura, and the next circle a caster still at it makes, come within this.
        static constexpr uint32 GatherGraceMs = 1200;

        /// The open (unfired or fired) soak order \a bot holds, null when none.
        Order const* OpenOrderOf(ObjectGuid bot) const;
        /// Whether the last plan covered \a party.
        bool Planned(ObjectGuid party) const;
        /// Whether \a bot still collects circles that leave \a aura on it.
        bool Gathers(ObjectGuid bot, uint32 aura, uint32 nowMs) const;
        void SetGathering(std::vector<Gathering> gathering) { _state.Gatherers = std::move(gathering); }
        std::vector<TouchField> const& Fields() const { return _state.Fields; }
        void SetFields(std::vector<TouchField> fields) { _state.Fields = std::move(fields); }
        /// The time until no touch circle of \a party that leaves \a aura stands or falls untouched, 0 with none.
        uint32 OpenMs(ObjectGuid party, uint32 aura, uint32 nowMs) const;
        /// The time until \a bot steps on the first touch circle on its way, else until the circles its party's boss makes next;
        /// circles that stand while it has no order, and those about to be made, count as a second away at least. -1 with none known.
        int32 NextTouchMs(ObjectGuid bot, ObjectGuid party, uint32 nowMs) const;
        /// Whether \a caster's cast \a castId is a cast the lane tracks and has not resolved.
        bool Tracks(ObjectGuid caster, ObjectGuid castId) const;

        /// The executor carries \a id out (its move is installed, or it stands in the circle): Accepted -> Fired.
        bool Fire(uint64 id, uint32 nowMs);
        /// \a caster's cast \a castId landed and its area hit \a hit: each open order of the cast -> Landed when its bot
        /// is in \a hit, Missed{range} otherwise.
        LandResult Land(ObjectGuid caster, ObjectGuid castId, std::vector<ObjectGuid> const& hit, uint32 nowMs);

        /// Notes why the circles of \a unasked have no order; returns those whose reason is new.
        std::vector<Unasked> NoteUnasked(std::vector<Unasked> const& unasked);

        /// The controller's sweep: ack timeouts, bots gone or dead, casts that stopped or ended with no report.
        void Sweep(Snapshot const& snapshot, Config const& config);
        /// Adds the planner's new orders (ids and the issue time are given here) and tracks the snapshot's casts. A bot's open order on
        /// another cast ends for the new one.
        void Commit(Snapshot const& snapshot, std::vector<Order> orders);

    private:
        Tracked* FindTracked(ObjectGuid caster, ObjectGuid castId);
        Tracked const* FindTracked(ObjectGuid caster, ObjectGuid castId) const;

        BotOrder::Board& _board;
        State& _state;
    };

    /// The seconds the way to \a cast's circle and back to where it works keeps \a member from its work: for one that stands to cast
    /// the walk there, for one that strikes the way outside its reach. 0 where its work is not known, or when the circle lies on it.
    float AwaySec(Member const& member, Cast const& cast);
    /// ... in the stacks of `TouchCost`, by the member's role.
    float AwayCostOf(Member const& member, Cast const& cast, Config const& config);

    /// What a touch of \a cast's circle costs \a member: `TouchCost` by its yards, or with `AwayCostOf` where its work is known. The stacks
    /// weigh nothing on a member an immunity keeps the aura off.
    float TouchCost(Member const& member, Cast const& cast, Config const& config);

    /// What a touch costs \a member at \a distance from the circle: the stacks of \a aura it would carry over the square of its
    /// health, and the walk. The lowest goes: a hurt member takes a circle only from one that carries far more stacks.
    float TouchCost(Member const& member, uint32 aura, float distance, Config const& config);

    /// The lowest health (% of its maximum, negative: dead by that much) \a member has while each of its `Hits` lands, the healing it
    /// receives, the hits before it and the stacks of \a aura it carries counted. With \a touchMs it steps on a circle in that time:
    /// the new stack makes every one it carries last anew.
    std::vector<float> LowestAtHits(Member const& member, uint32 aura, std::optional<uint32> touchMs);

    /// The lowest of `LowestAtHits`; the member's health with no hit known.
    float LowestAtHit(Member const& member, uint32 aura, std::optional<uint32> touchMs);

    /// What stepping on a circle in \a touchMs costs \a member at its coming hits, in the stacks of `TouchCost`: for each the health the
    /// touch takes from it there against what it has left there with it. 0 with no hit known, or when the touch is over and healed by then.
    float TouchRisk(Member const& member, uint32 aura, uint32 touchMs, Config const& config);

    /// What the stacks \a member carries of \a aura cost it at its coming hits, in the same measure: what a cure now spares it.
    float CarryRisk(Member const& member, uint32 aura, Config const& config);

    /// An immunity a tank casts as it steps on a touch circle: it keeps the aura off it.
    inline constexpr uint32 TouchShells[] =
    {
        48707,                          // Anti-Magic Shell: no harmful magic effect is applied
    };

    /// The immunities a member walks out of the whole party's circle with, to a circle no other member goes to: it moves and heals under them.
    inline constexpr uint32 SideShells[] =
    {
        642,                            // Divine Shield
    };

    /// Whether an immunity keeps the aura of a circle touched in \a touchMs off \a member.
    inline bool Refuses(Member const& member, uint32 touchMs) { return member.ShellReady || member.ImmuneMs > touchMs; }

    /// The yards \a member walks to the centre of \a cast's circle: its way round what hurts between, else the straight line.
    float WayYd(Member const& member, Cast const& cast);

    /// Whether the next member sets out for a circle of one soaker beside the one asked first: that one has \a firstWalkMs left to walk and little
    /// time to spare on it, and the next one, \a nextWalkMs away, cannot wait any longer to be asked. Asked after the first one failed it would
    /// come too late.
    bool SecondGoes(int32 remainingMs, uint32 firstWalkMs, uint32 nextWalkMs, Config const& config);

    /// The time \a member needs to the edge of \a cast's circle at its full run speed.
    uint32 WalkMs(Member const& member, Cast const& cast);

    /// When \a member best steps on \a cast's circle: as soon as it is there, or once a hit is over that the touch would tick into,
    /// when that costs it less and the circle still stands long enough. \a risk: the `TouchRisk` of it, which a member the party still has
    /// a cure for before the next hit does not run (`PlanSoaks`).
    uint32 BestTouchMs(Member const& member, Cast const& cast, Config const& config, float& risk);

    /// One circle on a tank's way.
    struct TankStep
    {
        Cast const* Circle = nullptr;
        uint32 ArriveMs = 0;            // when it reaches it, the circles before it counted
    };

    /// The circles of \a casts that \a tank reaches one after another, each `TankSoakSpareMs` before it ends: the nearest first, or another one first
    /// where the way then leaves fewer that nobody else reaches (\a lostWith; empty: not asked), takes more of them, or as many that end sooner;
    /// \a walkingTo is the circle it already has an order for (null: none). At most `TankSoakStacks` with those it carries.
    std::vector<TankStep> TankCircles(Member const& tank, Cast const* walkingTo, std::vector<Cast const*> casts, Config const& config,
        std::function<uint32(std::vector<TankStep> const&)> const& lostWith = {});

    /// Whether \a step, not the tank's next one, stays kept for it: \a other (null: nobody else can take it) could still reach the
    /// circle should the tank not come.
    bool TankKeeps(TankStep const& step, Member const* other, Config const& config);

    /// The new orders: for each cast of the snapshot the lane has not resolved, enough orders that its open orders reach
    /// `HitsFor` (see the namespace). The members the pull plan assigned (`Cast::Planned`) that reach the circle are taken
    /// before the others, then (a cast with `PreferLowAura`) the fewest stacks of that aura first, nearest first within each. In a small
    /// party the tank's own circles go to it, in the order of its way through them (it is asked for no other one meanwhile), but for one that keeps it from its boss longer than the touch costs another member; each is
    /// kept for it as long as another member could still reach it (`TankKeeps`; with no hit
    /// known `TankSoakHoldMs`), the others to the lowest `TouchCost` and `TouchRisk` together, at the time that costs that member least
    /// (`BestTouchMs`). Another member is chosen only for a planned one dead, refused or out of reach. A replacement of a failed order
    /// carries its id in `Replaces` and its attempt + 1. A one-soaker circle beside the whole party's (`SideStandOf`) takes a member off
    /// that one: a tank before a damage dealer when the stand is outside, the healer last, then the shortest walk.
    /// \a gathering (when given) receives the members still collecting circles, \a unasked the circles of one soaker left without an order.
    std::vector<Order> PlanSoaks(Snapshot const& snapshot, Lane const& lane, Config const& config, std::vector<Gathering>* gathering = nullptr,
        std::vector<Unasked>* unasked = nullptr);
}

#endif // TRINITYCORE_BOT_SOAK_PLANNER_H
