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

#ifndef TRINITYCORE_BOT_DEFENSIVE_VALUE_H
#define TRINITYCORE_BOT_DEFENSIVE_VALUE_H

#include "Define.h"
#include <algorithm>
#include <cstddef>
#include <map>
#include <optional>
#include <vector>

/// What a member's own defensive is worth: the damage it takes off everything that lands while it stands, not off one hit. Logged players
/// press one as a stretch begins that is about as heavy as the heaviest the time of its recovery holds and that would leave them low, seldom
/// beside another of their own, and leave the rest of the time uncovered. Amounts are percent of the member's maximum health, times ms from now.
namespace BotDefensiveValue
{
    constexpr uint32 ALL_SCHOOLS = 127;

    /// One hit expected at the member, or a stream of them (`Pct` a second), before the defensive that is weighed.
    struct Incoming
    {
        uint32 Ms = 0;
        float Pct = 0.0f;
        uint32 Schools = 1;
        bool Melee = false;             // a swing: it can be dodged and parried
        bool Area = false;              // area avoidance lowers it
        uint32 EndMs = UINT32_MAX;      // a stream: its creature is dead by then
        bool Burns = false;             // of a creature that burns the party while it lives
        float Unavoided = 0.0f;         // a swing at a stunned member: the share its own avoidance would have left (0: it avoids as ever)
        bool Flies = false;             // it has left its caster with the member's reductions taken: an immunity stops it, no other reduction does
        bool Behind = false;            // a swing at the back of a member that walks away from it: nothing raises its avoidance there
    };

    struct Outlook
    {
        std::vector<Incoming> Hits;     // the hits known up to `HorizonMs`
        uint32 HorizonMs = 6000;
        std::vector<Incoming> Streams;  // what goes on past it: the pack's swings, damage that ticks on
        uint32 EndMs = UINT32_MAX;      // the fight's projected end: nothing lands past it
    };

    /// What a defensive takes off a hit: by its own data, each part for the hits it bears on.
    struct Effect
    {
        float Share = 0.0f;             // of a hit of `Schools`
        uint32 Schools = ALL_SCHOOLS;
        float AreaShare = 0.0f;         // of an area hit
        float MeleeShare = 0.0f;        // of the swings: dodge, parry
        float AbsorbPct = 0.0f;         // it takes hits of `AbsorbSchools` whole until this much is gone
        uint32 AbsorbSchools = ALL_SCHOOLS;
        float HealthShare = 0.0f;       // more maximum health: every hit is this much smaller a share of it
        bool StopsStun = false;         // no stun lands under it: its bearer avoids swings all the while
        bool StopsStrikes = false;      // its bearer strikes and casts nothing under it
        uint32 DurationMs = 0;
        uint32 RecoveryMs = 0;

        bool Any() const { return Share > 0.0f || AreaShare > 0.0f || MeleeShare > 0.0f || AbsorbPct > 0.0f || HealthShare > 0.0f; }
        /// The share of \a hit it takes off, its absorb apart.
        float TakesOff(Incoming const& hit) const;
        bool Answers(Incoming const& hit) const { return TakesOff(hit) > 0.0f || (AbsorbPct > 0.0f && (hit.Schools & AbsorbSchools)); }
    };

    /// Whether a member that needs \a leaveMs to walk out of a strike (0: it is held there, or the strike has no edge) still has that time at
    /// \a ageMs, for a strike that lands at \a landMs of a cast begun at \a dueMs.
    constexpr bool Leaves(uint32 landMs, uint32 dueMs, uint32 ageMs, uint32 leaveMs)
    {
        return leaveMs && landMs >= (dueMs > ageMs ? dueMs : ageMs) + leaveMs;
    }

    /// A defensive is weighed over this much of its effect at most: what comes later is not known.
    constexpr uint32 WEIGHED_MS = 8000;
    uint32 WeighedMs(Effect const& effect);

    /// The damage expected from \a fromMs on for \a lengthMs; with \a effect: of the hits it bears on.
    float LossPct(Outlook const& outlook, uint32 fromMs, uint32 lengthMs, Effect const* effect = nullptr);
    /// Whether a protection against hits of \a schools that stands on a member carries it through \a outlook: at least half of the loss is of those
    /// schools, or nothing is expected.
    bool Carries(Outlook const& outlook, uint32 schools);
    /// ... and whether a defensive of the member's own does: at least half of the loss is of hits that \a effect bears on, or nothing is expected.
    bool Carries(Outlook const& outlook, Effect const& effect);
    /// What \a effect takes off when it goes up at \a fromMs.
    float WorthPct(Outlook const& outlook, Effect const& effect, uint32 fromMs = 0);

    /// One second of the damage known to come to a tank from the creatures of its gather: percent of its maximum health, what of it the healing answers and
    /// how far the blows scatter round it, and whether it faces what strikes it (it does not on the walk: nothing raises its parry there).
    struct Second
    {
        float Pct = 0.0f;
        float HealedPct = 0.0f;
        float ScatterPct = 0.0f;
        bool Faces = true;

        /// What its death hangs on (`BotGatherProjection::BeyondSquared`): the mean square of the loss beyond the healing, with the share \a left of the damage.
        float Danger(float left) const
        {
            float const beyond = std::max(0.0f, Pct * left - HealedPct), scatter = ScatterPct * left;
            return beyond * beyond + scatter * scatter;
        }
    };

    /// A long defensive as the plan of a gather sees it.
    struct Planned
    {
        Effect Takes;
        uint32 ReadySec = 0;
        uint32 RecoverySec = 0;
        uint32 StandsSec = 0;           // what is left of it now (0: it does not stand)
        bool Free = false;              // it goes on cooldown at the stand, one such after the other: the others are planned round them
    };

    /// What the plan of a gather has for one of its options: whether it goes up at second 0, and the second of its first use after that.
    struct Use
    {
        bool Now = false;
        std::optional<uint32> NextSec;
    };

    /// Creatures that strike the tank and are held (a stun, a fear): when that ends, their part of what reaches it, the same of the squares its scatter is
    /// made of, and the time between two of their swings.
    struct Held
    {
        float EndSec = 0.0f;
        float Share = 0.0f;
        float SquaresShare = 0.0f;
        float SwingSec = 2.0f;
    };

    /// What second \a at of the fight has of the damage and of the scatter of an even stream, with \a held in it. A held creature's swing comes due while it is
    /// held, so all of them swing as the hold ends and stay in step for `HELD_ROUNDS`: each of these seconds has the swings of a whole round, the others none.
    struct HeldParts { float Loss = 1.0f; float Scatter = 1.0f; };
    constexpr uint32 HELD_ROUNDS = 3;
    HeldParts HeldSwings(std::vector<Held> const& held, uint32 at);

    /// The least health, percent, a tank of \a healthPct comes to within \a seconds of \a ahead under what stands of \a options, each second's end with the
    /// scatter of the last `BLOW_MS` \a deviations above the mean.
    float LeastPct(std::vector<Second> const& ahead, std::vector<Planned> const& options, float healthPct, uint32 seconds, float deviations);
    /// A redirect goes up for a tank that comes down to this without it: the healing answers the rest, and its caster pays for what it takes over.
    constexpr float REDIRECT_PCT = 35.0f;

    /// The uses of \a options when each is given the seconds of \a ahead it takes the most danger off (`Second::Danger`), again and again as
    /// they come back. What stands already takes its share first, so two go beside each other only where the blows are that much heavier than elsewhere.
    /// A use that takes off less than `LEAST_DANGER` over its seconds is none: a chance of a death of about 0.2 percent.
    constexpr float LEAST_DANGER = 20.0f;
    std::vector<Use> PlanUses(std::vector<Second> const& ahead, std::vector<Planned> const& options);

    /// Whether the plan keeps an option that is back after \a recoverySec from an earlier press: it has a \a use by then, and it is not back before the most
    /// dangerous second of the gather, \a peakSec from now.
    constexpr bool KeptForGather(Use const& use, uint32 recoverySec, uint32 peakSec)
    {
        return !use.Now && use.NextSec && *use.NextSec < recoverySec && recoverySec > peakSec;
    }

    /// What reaches the tank's health in the next \a ms of \a ahead under what stands of \a options, \a deviations of its scatter above the mean.
    float ReachesPct(std::vector<Second> const& ahead, std::vector<Planned> const& options, uint32 ms, float deviations);
    /// The next answer to a tank's loss is the healer's next heal: no sooner than one global cooldown, no later than `BLOW_MS`.
    constexpr uint32 LEAST_ANSWER_MS = 1500;
    /// How many deviations above the mean the loss is taken for a tank in danger, and for one that falls: what the plan keeps goes for the likelier one only.
    constexpr float DANGER_DEVIATIONS = 2.0f, FALLS_DEVIATIONS = 1.5f;

    /// How much damage the stretches of `WEIGHED_MS` held so far in this fight's instance, over the time they came in.
    class Track
    {
    public:
        void Add(float lossPct, uint32 nowMs);
        uint32 Count() const { return _count; }
        /// The heaviest stretch that a time as long as \a recoveryMs usually holds: its mean over all such times that began with damage and have
        /// run for half their length at least. None before the first of them.
        std::optional<float> UsualBest(uint32 recoveryMs) const;

    private:
        static constexpr uint32 BLOCK_MS = 5000;
        static constexpr std::size_t MOST_BLOCKS = 720;
        std::vector<float> _blocks;                 // the heaviest stretch begun in each `BLOCK_MS`, 0 with no damage
        uint32 _startMs = 0;
        uint32 _count = 0;
        mutable std::map<uint32, std::optional<float>> _usual;  // bot-state: owner Track - by recovery, dropped with every new block
    };
    constexpr uint32 SAMPLE_MS = 500;           // a member in a fight is sampled this often

    /// What is known of the time a defensive pressed now recovers in.
    struct Ahead
    {
        std::optional<uint32> FightMs;          // until this fight ends, where that is known
        std::optional<uint32> NextMs;           // until the route's next pull is met, the fight's rest and the walk there
        float RestPct = 0.0f;                   // the loss of the stretch that follows this one in the same fight
        bool Tank = false;
        std::vector<bool> Goes;                 // `Facts::Gathers`: which of the options the plan of the gather presses now (`PlanUses`),
        std::vector<bool> Kept;                 // ... and which it keeps for a later second (`KeptForGather`)
    };

    /// A press is worth all that the defensive takes off while it stands. Pressed now it is not ready for what comes before it is back, so the
    /// loss it goes up for must be as heavy as the best it would else find by then, less what is not certain of that: the heaviest stretch
    /// such a time usually holds; in a fight that ends within the stretch after this one, and where it is back
    /// before the next pull, no more than that stretch holds.
    constexpr float WORTH_SHARE = 0.7f;
    /// A defensive of a member that is no tank and that is back after `LONG_RECOVERY_MS` or later is kept for nearly the best, and for a stretch whose first
    /// `BLOW_MS` leave the member at `LEAVES_PCT` or less: the healing answers one that begins more slowly.
    constexpr float LONG_WORTH_SHARE = 0.9f, LEAVES_PCT = 60.0f;
    constexpr uint32 LONG_RECOVERY_MS = 30000;
    constexpr float LEAST_LOSS_PCT = 45.0f;
    constexpr float FIRST_LOSS_PCT = 60.0f;     // nothing is known of the fight yet
    constexpr uint32 FULL_RECOVERY_MS = 90000;  // one that is back sooner asks for less than `LEAST_LOSS_PCT` in proportion
    float BarPct(Effect const& effect, Track const& track, Ahead const& ahead = { });
    struct Facts
    {
        float HealthPct = 100.0f;
        float HealPctPerSec = 0.0f;     // the healing it receives
        bool Tank = false;
        float LostPct = 0.0f;           // the health it lost over the last `LOST_MS`, its healing apart
        bool Deadly = false;            // it is projected to die
        bool Endangered = false;        // `InDanger`: what is ready goes without its bar
        bool Covered = false;           // another own defensive or an external carries it for now
        bool Gathers = false;           // a tank whose long defensives are planned over its gather: its short answers go first, half its health is no danger
        bool Falls = false;             // ... and that is out of health before the next answer: what the plan keeps goes too
        float ShortHealPct = 0.0f;      // what the heal it has ready gives back
        float ReachesPct = 0.0f;        // what the projection of the gather takes until the next answer (`ReachesPct`, `DANGER_DEVIATIONS`)
    };

    /// The health the stretch must leave the member under, and the health above which only a heavy blow within `BLOW_MS` asks for one: what the
    /// healing answers needs no defensive.
    constexpr float LOW_PCT = 70.0f, LOW_TANK_PCT = 90.0f;
    constexpr float FULL_PCT = 90.0f;
    constexpr uint32 BLOW_MS = 3000;
    constexpr float BLOW_PCT = 40.0f, BLOW_TANK_PCT = 65.0f;
    constexpr float HEAL_MAX_PCT_SEC = 12.0f;
    /// One of the member's own that ends within this is followed by the next.
    constexpr uint32 CHAIN_MS = 1500;
    /// It waits this long when it takes off this much more then, and nothing it answers lands before.
    constexpr uint32 WAIT_MS = 1500;
    constexpr float WAIT_GAIN = 1.15f;
    constexpr float LEAST_WORTH_PCT = 2.0f;

    /// The loss over this long is measured on the member itself: a prediction that falls short of it does not count.
    constexpr uint32 LOST_MS = 3000;
    /// The member is left `DIES_PCT` or less within the blow's time, by what is known or at the rate it loses health now, or stands at half its
    /// health already. One that is only left low is weighed like any other: the healing answers most of those. A tank with a plan of its gather is in danger
    /// when that projection takes all it has before the next answer: the loss of the last seconds has been answered already.
    constexpr float DIES_PCT = 10.0f, HALF_PCT = 50.0f;
    /// ... or as much as the hardest roll of \a heaviestPct, the largest hit among them, takes over what is expected of it, when that is more.
    float DiesPct(float heaviestPct);
    bool InDanger(Facts const& facts, Outlook const& outlook);
    /// ... or a blow of `HEAVY_PCT` and more anywhere up to the horizon takes it there: nothing is kept back from it, though it is early to press.
    constexpr float HEAVY_PCT = 20.0f;
    bool BlowAhead(Facts const& facts, Outlook const& outlook);
    /// Whether a tank with a plan of its gather that is projected to die gives itself its short heal instead of what the plan keeps: it lives until that
    /// lands (\a strikePct: what the projection takes within `LEAST_ANSWER_MS`) and past it, by the projection and by the loss of the last seconds, and
    /// the casts due within `BLOW_MS`, \a castPct of its health, do not kill it.
    bool HealsFirst(Facts const& facts, float strikePct, float castPct);
    /// Whether nothing is kept back from the member: it dies, or it is in danger or has such a blow ahead (\a blowAhead) and none of its own stands.
    /// Under one that stands the next goes from half health on. A tank with a plan of its gather gets one at a time unless it dies.
    bool Opens(Facts const& facts, bool blowAhead);
    /// One hit of the last seconds, percent of the member's maximum health, and whether what dealt it is over: its aura ticks no more, its creature is dead.
    struct Struck
    {
        float Pct = 0.0f;
        bool Over = false;
    };
    /// The part of \a lostPct that may go on: without the share of \a struck whose source is over. A loss nothing of \a struck explains goes on.
    float GoingPct(float lostPct, std::vector<Struck> const& struck);
    /// \a outlook with the loss of the last seconds going on where less than that is expected.
    Outlook WithFelt(Outlook outlook, float lostPct);

    struct Choice
    {
        std::size_t Index = 0;
        float WorthPct = 0.0f;
        float LossPct = 0.0f;
        float BarPct = 0.0f;
    };
    /// A member in danger presses for a stretch of this much at least.
    constexpr float DANGER_LOSS_PCT = 25.0f;
    enum class Verdict : uint8 { Press, NoneReady, Covered, Healed, FullHealth, UnderBar, Waits, Slow, Planned };
    char const* NameOf(Verdict verdict);
    /// Of the ready \a options the one to press now: it meets its bar and takes the most off. A member in danger gets the one that takes the
    /// most off whatever its bar, one that is projected to die also over another that stands. None while waiting is better; \a verdict says why.
    /// A tank with a plan of its gather gets what the plan presses now, and an absorb once the stretch spends most of it (`FREE_SHARE` of it at its planned
    /// moment and for a tank that dies). In danger it gets what the plan does not keep for later as well, but not under one that stands; what is kept goes
    /// only when it falls or dies, and then after a free one that takes off `FREE_SHARE` as much.
    constexpr float FREE_SHARE = 0.5f;
    std::optional<Choice> Choose(Facts const& facts, Outlook const& outlook, std::vector<Effect> const& options, Track const& track, Verdict* verdict = nullptr,
        Ahead const& ahead = { });

    /// Whether a member at \a healthPct stands in \a stance, which costs it damage of its own for as long as it stands and can be changed again after
    /// \a changeMs: only for a blow of `STANCE_BLOW_PCT` within `STANCE_LEAD_MS` that, with what follows it within `BLOW_MS`, would leave it at
    /// `STANCE_LEAVES_PCT` or less without the stance. One that is \a worn is left once no such blow comes before the change back is over
    /// and what comes within `BLOW_MS` by itself leaves the member above that health. What \a outlook
    /// expects under a worn stance is smaller by its share already.
    constexpr float STANCE_LEAVES_PCT = 10.0f, STANCE_BLOW_PCT = 25.0f;
    constexpr uint32 STANCE_LEAD_MS = 1500;
    bool WearsStance(Outlook const& outlook, Effect const& stance, float healthPct, bool worn, uint32 changeMs);

    /// A defensive that keeps its caster's health and gives it back at the second press takes a blow off whole, and nothing of what comes after it:
    /// it goes up right before a blow of `RETURN_BLOW_PCT` and more, swings apart, that finds its caster at `RETURN_HEALTH_PCT` at least.
    constexpr float RETURN_BLOW_PCT = 40.0f, RETURN_HEALTH_PCT = 80.0f;
    constexpr uint32 RETURN_LEAD_MS = 1200;
    /// The landing (ms from now) of the blow it goes up for now; none while there is no such blow.
    std::optional<uint32> KeepsHealth(float healthPct, Outlook const& outlook);
    /// Whether the health \a savedPct is taken back now: it gives `RETURN_GAIN_PCT` at least, and no heavy hit that the member outlives lands within
    /// `RETURN_CLEAR_MS`, which it would take off too.
    constexpr float RETURN_GAIN_PCT = 15.0f;
    constexpr uint32 RETURN_CLEAR_MS = 1000;
    bool TakesHealthBack(float healthPct, float savedPct, Outlook const& outlook);

    /// What lies at the place the health is taken back at: nothing, an area that hurts whoever stands in it until it steps out, or one that strikes.
    enum class Ground : uint8 { Clear, Area, Strike };
    /// Whether the member goes back there at \a healthPct: from half health down the health is worth more than the steps out of an area cost.
    constexpr bool ReturnsTo(float healthPct, Ground ground) { return ground == Ground::Clear || (ground == Ground::Area && healthPct <= HALF_PCT); }

    /// The last answer of a member that dies: of the ready \a options the one that takes the most off what is expected (its place in the list),
    /// whatever its bar and whatever plan keeps it. None beside one of its own pressed within `LAST_AFTER_MS`, which has yet to show, and none
    /// that takes off less than `LEAST_WORTH_PCT`.
    /// Above \a lowPct of health only what stops every hit answers so, with the death no more than `STOPS_LEAD_MS` off (\a deadInMs): an ordered
    /// reduction that keeps the member alive has gone up by then.
    constexpr uint32 STOPS_LEAD_MS = 1200;
    constexpr bool AnswersAt(float healthPct, float lowPct, bool stopsAll, uint32 deadInMs) { return healthPct <= lowPct || (stopsAll && deadInMs <= STOPS_LEAD_MS); }
    constexpr uint32 LAST_AFTER_MS = 1000;
    /// Whether a forecast built at \a builtMs counts the member's own defensive pressed at \a pressedMs: a death it still foresees calls for the next one.
    constexpr bool Shows(uint32 pressedMs, uint32 builtMs) { return int32(builtMs - pressedMs) > 0; }
    std::optional<std::size_t> LastAnswer(std::vector<float> const& worths, std::optional<uint32> lastPressMs);

    /// Of the \a worths and \a bars of the defensives that answer a hit which leaves the member at \a projectedPct: of those that keep it above
    /// `SAVED_PCT` the one the stretch fits best (its worth over its bar), else the one that takes the most off. None when no worth is known.
    constexpr float SAVED_PCT = 5.0f;
    std::optional<std::size_t> Fittest(float projectedPct, std::vector<float> const& worths, std::vector<float> const& bars);
}

#endif // TRINITYCORE_BOT_DEFENSIVE_VALUE_H
