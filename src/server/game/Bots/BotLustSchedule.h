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

#ifndef TRINITYCORE_BOT_LUST_SCHEDULE_H
#define TRINITYCORE_BOT_LUST_SCHEDULE_H

#include "Define.h"
#include <vector>

/// Which fight of a dungeon run takes the raid haste (Bloodlust, Heroism, Time Warp, Fury of the Aspects, Primal Rage). The
/// exhaustion it leaves keeps the next one out for ten minutes, so a cast in the fight standing now is weighed against the
/// fights still ahead: the party casts when the fight now, plus the best set of later fights that stand once the exhaustion is
/// over, is worth at least the best set without a cast now.
///
/// A fight's worth is the party's damage over the haste's 40 s against its damage on one creature: `n^a` on n creatures (the
/// party's own area exponent, `WorthExp` when it is set), for as long as the fight lasts. A boss counts `BossWorth` more (its
/// fight cannot be made shorter by a smaller pull), a pull the party is projected not to outlast `ForcedWeight` times, a pull the guide names
/// (`lust route N`) `NamedWeight` times. A later fight counts less the further away it is.
///
/// Plain numbers in, no world read: `BotLustOrders` fills them, tests/game/BotLustSchedule.cpp checks them.
namespace BotLustSchedule
{
    struct Config
    {
        double LustSec = 40.0;
        double SatedSec = 600.0;
        double BossWorth = 2.0;
        double WorthExp = 0.0;          // the area exponent of a fight's worth (0: the party's own, which its kill times always use)
        double ForcedWeight = 1.5;
        double NamedWeight = 1.25;
        double HorizonSec = 1800.0;     // a later fight's worth falls by 1/e over this
        double HoldMargin = 1.2;        // a hold must be worth this many times the cast now
        double GrowFactor = 1.2;        // a held fight is asked again once it is worth this many times what it was held at
        double MinWorth = 0.5;          // a fight worth less than this never takes it
        double PullGapSec = 20.0;       // from one fight's end to the next one's stand, the walk aside
        double WalkYdPerSec = 7.0;
        double MaxFightSec = 300.0;
        double BossFightSec = 240.0;    // a boss whose health is not known yet (0)
        double MaxPace = 5.0;
        double PaceSettleSec = 60.0;    // the projected route time that must be behind the party before its pace counts
        double PotionSec = 300.0;       // a damage potion's cooldown
        double PotionLookSec = 200.0;   // a potion is kept at most this long for a better fight without a haste of its own
        double BurstWindowSec = 20.0;   // how long a major cooldown works
        double BurstSettleSec = 75.0;   // a major cooldown of this length or more waits until the pack stands
        double BurstLookSec = 45.0;     // a major cooldown is kept for a stand at most this far away
        double BurstMargin = 1.25;      // what the later stand must be worth more, its time being a projection
        uint32 BurstGatherCreatures = 6;    // a stand of this many is a gather: the whole party's cooldowns meet there, so one is kept for it
        double BurstGatherLookSec = 75.0;   // from further away and for less
        double BurstGatherMargin = 0.65;
        double BurstCloseSec = 20.0;    // while the pack closes on its stand a cooldown of this length or more waits too
        double BurstRestSec = 8.0;      // from the tank's walk to the rest of the gather it fights until that stands with the pack
        double BurstRestGrow = 1.35;    // the rest is waited for when the pack is worth this many times as much with it
        double BurstRestMaxSec = 20.0;  // and no longer than this
        double BurstJoinMaxSec = 30.0;  // the same for the boss the pack is brought to
        double LustBonus = 0.3;
        double HasteBossWorth = 0.5;    // `BossWorth` and `WorthExp` when the raid haste itself is weighed (`HasteConfig`)
        double HasteWorthExp = 0.65;
    };

    /// The party: its damage a second on one creature, its area exponent, and the creatures it took from its last chained
    /// gather when it could not take the whole one (0: it takes whole gathers). `Pace` is the time the route took so far over
    /// the time projected for it (`PaceOf`): the fights ahead are that many times further away than their projection.
    struct Party
    {
        double Damage = 0.0;
        double AoeExp = 0.6;
        uint32 Taken = 0;
        double Pace = 1.0;
    };

    /// One pull ahead in route order. Pulls of one `Gather` (not 0) that follow one another are fought as one.
    struct Pull
    {
        uint32 Number = 0;
        uint32 Gather = 0;
        std::vector<double> Health;
        double WalkYd = 0.0;            // from the pull before it
        bool Boss = false;
        bool Forced = false;
        bool Named = false;
        float X = 0.0f, Y = 0.0f;       // where one of its creatures stands
        bool Joins = false;             // a boss the creatures the party fights now are brought to: its fight does not wait for their deaths
    };

    /// One fight: its stand's time from now, how long it lasts from there, its creatures and its worth.
    struct Fight
    {
        uint32 Pull = 0;                // its first route pull (a boss: its entry)
        double InSec = 0.0;
        double Sec = 0.0;
        uint32 Creatures = 0;
        bool Boss = false;
        double Worth = 0.0;
        bool Named = false;             // one of its pulls is a haste pull of the guide
        bool Joins = false;             // a boss the creatures the party fights now are brought to
    };

    struct Decision
    {
        bool Cast = false;
        double CastWorth = 0.0;         // the fight now and the best later fights after its exhaustion
        double HoldWorth = 0.0;         // the best later fights without a cast now
        uint32 NextPull = 0;            // the pull the next cast is planned for when this one is held (0: none)
        double NextInSec = -1.0;
        double NextWorth = 0.0;
    };

    /// The seconds the party needs to kill creatures of \a health when its damage spreads evenly over the living.
    TC_GAME_API double KillSec(std::vector<double> health, Party const& party, Config const& config);
    /// A fight's worth: the mean of `n^a` over the haste's time with the living count falling as the creatures die.
    TC_GAME_API double Worth(std::vector<double> health, Party const& party, bool boss, bool forced, bool named, Config const& config);
    /// The fights \a pulls make, the first one's walk starting \a freeInSec from now.
    TC_GAME_API std::vector<Fight> Fights(std::vector<Pull> const& pulls, Party const& party, double freeInSec, Config const& config);
    /// The rest of the gather \a gather the party fights with creatures of \a health: the pulls of it that lead \a pulls, brought to the
    /// pack as it stands. The fight now is \a forced and \a named, and so is the one with its rest. No creatures: nothing is left of it.
    TC_GAME_API Fight RestOf(uint32 gather, std::vector<double> health, bool forced, bool named, std::vector<Pull> const& pulls, Party const& party,
        Config const& config);
    /// Whether a creature of a route pull is a fight still ahead: it lives (\a alive), does not fight the party (\a fights), and the party is
    /// not done with it. One that is beaten, not killed, lives on friendly (\a friendly) on a pull the run has reached (\a reached); one that
    /// is friendly on a pull the run has not reached turns hostile there.
    constexpr bool StillAhead(bool alive, bool fights, bool friendly, bool reached) { return alive && !fights && !(friendly && reached); }

    /// The projected time of the whole of \a pulls taken in whole gathers at pace 1.
    TC_GAME_API double RouteSec(std::vector<Pull> const& pulls, Party party, Config const& config);
    /// The party's pace: \a elapsedSec since its route was projected at \a startSec, \a leftSec of it still ahead.
    TC_GAME_API double PaceOf(double elapsedSec, double startSec, double leftSec, Config const& config);
    /// Whether the fight \a now (its `InSec` 0) takes the haste, ready in \a readyInSec (0: ready), with \a later ahead.
    TC_GAME_API Decision Decide(Fight const& now, std::vector<Fight> const& later, double readyInSec, Config const& config);
    /// Whether a member keeps its damage potion for the haste planned \a dueSec from now in a fight worth \a dueWorth
    /// instead of drinking in the fight now, worth \a nowWorth: when the potion would not be back by then and the haste
    /// makes up for the time the potion waits.
    TC_GAME_API bool PotionWaits(double nowWorth, double dueSec, double dueWorth, Config const& config);
    /// Whether a member keeps its damage potion for a fight of \a later seconds away (a boss, a gather) that is worth more than
    /// the fight now with the share of the potion's cooldown the wait costs taken off.
    TC_GAME_API bool PotionKept(double nowWorth, std::vector<Fight> const& later, Config const& config);
    /// Whether what is ready now, back \a cooldownSec after its use, is kept for the haste pull the guide names among \a later (whole gathers at
    /// pace 1): it stands before a use now would be over, and the fight now holds none (\a nowNamed). The guide's haste pulls are where the
    /// logged parties spend the raid haste and their potions; no projected worth moves them.
    TC_GAME_API bool KeptForNamed(bool nowNamed, std::vector<Fight> const& later, double cooldownSec);
    /// Whether a haste pull of the guide is left of the gather \a gather among \a pulls.
    TC_GAME_API bool NamedAhead(uint32 gather, std::vector<Pull> const& pulls);
    /// \a config as the raid haste is weighed: it raises the damage of the whole party alike, so a fight is worth the damage a
    /// party deals in it. That is its damage on one creature at a boss, and the `HasteWorthExp`-th power of the count in a pack
    /// (the exponent over the party's own seconds in logged and in bot-played keystones).
    TC_GAME_API Config HasteConfig(Config config);
    /// \a config with a fight's worth measured over a major cooldown's window instead of the haste's.
    TC_GAME_API Config BurstConfig(Config config);
    /// Whether a ready major cooldown of \a cooldownSec stays out of the fight now, worth \a nowWorth over the cooldown's window,
    /// for one of \a later (measured with `BurstConfig`): waiting costs its share of the cooldown. While the pack does not stand
    /// yet (\a settles) a long one waits for the stand; a shorter one is used, the seconds until then cost more of it than the stand gives,
    /// but for the last of them, when the creatures of the gather are on their way to the tank's place (\a closes). One that is not back by
    /// then waits for the boss the pack is brought to (`Joins`), whatever the pack is worth: it fights on beside him.
    TC_GAME_API bool BurstWaits(bool settles, bool closes, double nowWorth, std::vector<Fight> const& later, double cooldownSec, Config const& config);
}

#endif // TRINITYCORE_BOT_LUST_SCHEDULE_H
