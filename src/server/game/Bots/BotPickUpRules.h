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
#ifndef TRINITYCORE_BOT_PICK_UP_RULES_H
#define TRINITYCORE_BOT_PICK_UP_RULES_H

#include <algorithm>
#include <cstdint>

/// Which of the creatures on other members the tank takes first (`BotRotationMgr::ResolvePeelTarget`), on plain values.
namespace BotPickUpRules
{
    /// A creature that swings at its victim within this time is taken before one still on its way: a taunt cast now turns it in time.
    constexpr float URGENT_SEC = 1.5f;
    /// A swing that takes this share of the victim's health is answered before any other.
    constexpr float HEAVY_SHARE = 0.4f;
    /// A blow that takes this share of the victim's health leaves it dead or a second blow from it.
    constexpr float DEADLY_SHARE = 0.9f;

    struct Loose
    {
        bool OnHealer = false;
        float VictimGapYd = 0.0f;       // to its victim, less the reach of its blow (a swing's, or its shot's)
        float SpeedYdSec = 7.0f;
        float SwingShare = 0.0f;        // one blow against the victim's health now, 0 for a creature that has none
        float TankYd = 0.0f;
    };

    /// Whether a creature is loose from the tank: it is on another member (\a onMember) that is no tank (\a onTank). The prison round a rooted
    /// member (\a prison) names whoever strikes it and hits nobody: a taunt brings nothing, and a pull takes it out of the reach of the member in it.
    constexpr bool IsLoose(bool onMember, bool onTank, bool prison) { return onMember && !onTank && !prison; }

    inline float SwingSec(Loose const& loose)
    {
        return std::max(0.0f, loose.VictimGapYd) / std::max(1.0f, loose.SpeedYdSec);
    }

    /// Creatures that reach their victim within this strike it in one instant.
    constexpr float INSTANT_SEC = 1.0f;

    /// The creatures on one member as its next instant: each one that swings within `INSTANT_SEC` adds its blow.
    struct Instant
    {
        float Share = 0.0f;
        unsigned Blows = 0;

        void Add(Loose const& loose)
        {
            if (loose.SwingShare <= 0.0f || SwingSec(loose) > INSTANT_SEC)
                return;
            Share += loose.SwingShare;
            ++Blows;
        }

        /// Whether two blows and more of that instant take all the member's health: no heal comes between them.
        bool Fells() const { return Blows >= 2 && Share >= 1.0f; }
    };

    /// Whether \a a is taken before \a b: the one about to swing, of those the one that hits heavily, then the healer's, then the nearest.
    inline bool Before(Loose const& a, Loose const& b)
    {
        bool const urgentA = SwingSec(a) <= URGENT_SEC, urgentB = SwingSec(b) <= URGENT_SEC;
        if (urgentA != urgentB)
            return urgentA;
        bool const heavyA = urgentA && a.SwingShare >= HEAVY_SHARE, heavyB = urgentB && b.SwingShare >= HEAVY_SHARE;
        if (heavyA != heavyB)
            return heavyA;
        if (a.OnHealer != b.OnHealer)
            return a.OnHealer;
        return a.TankYd < b.TankYd;
    }

    /// A creature the tank has not struck, as the aim of its next ranged strike.
    struct Unstruck
    {
        bool OnMember = false;          // it goes for a member that is no tank
        bool Fresh = false;             // no strike of the tank has landed on it: any heal turns it
        bool Shoots = false;            // it shoots or casts from where it stands and never comes into the tank's area hits
        float TankYd = 0.0f;
    };

    /// Whether the tank strikes \a a at range before \a b: one on a member, one it never struck, one that shoots, then the nearest.
    inline bool StrikesFirst(Unstruck const& a, Unstruck const& b)
    {
        if (a.OnMember != b.OnMember)
            return a.OnMember;
        if (a.Fresh != b.Fresh)
            return a.Fresh;
        return a.Shoots != b.Shoots ? a.Shoots : a.TankYd < b.TankYd;
    }

    /// How much of the way to a creature \a yd away (centre to centre) a ground strike of \a rangeYd and \a radiusYd is aimed: at the creature within
    /// its range, else at the farthest spot it reaches while that still strikes the creature; 0 when it does not.
    constexpr float AimShare(float yd, float rangeYd, float radiusYd)
    {
        /// The creature moves while the strike is cast.
        constexpr float MARGIN_YD = 1.0f;
        if (yd <= rangeYd - MARGIN_YD)
            return 1.0f;
        return yd <= rangeYd - 2.0f * MARGIN_YD + radiusYd ? (rangeYd - MARGIN_YD) / yd : 0.0f;
    }

    /// A loose creature the tank does not answer in time is stopped by another member: it swings within this.
    constexpr float STOP_AHEAD_SEC = 2.5f;
    /// A creature this near the tank is struck by it.
    constexpr float TANK_STRIKES_YD = 8.0f;

    struct Answer
    {
        bool TankLives = false;
        bool Taunted = false;           // the tank's taunt is on it, or it is the tank's next pick with the taunt ready in its reach
        bool Moves = true;              // it walks (a stationary summon has nothing to stop)
        bool Held = false;              // it stands under a stun, root or other control
        bool Ordered = false;           // a stop is under way for it, or was cast at it in the last seconds
    };

    /// Whether a stop is one for a creature: one that sends it running (\a sendsRunning) is none for a creature that fights from its place
    /// (\a fromItsPlace). It would leave the spot the party strikes it at, and stand where the run ended.
    constexpr bool StopFits(bool sendsRunning, bool fromItsPlace) { return !sendsRunning || !fromItsPlace; }

    /// Whether \a loose needs a stop of a member. Never a second one for a creature that has one. The tank's strikes answer a creature
    /// beside it, except one whose next blow is deadly: they win its threat too late.
    inline bool NeedsStop(Loose const& loose, Answer const& answer)
    {
        if (!answer.Moves || answer.Held || answer.Ordered || SwingSec(loose) > STOP_AHEAD_SEC)
            return false;
        if (!answer.TankLives)
            return true;
        return !answer.Taunted && (loose.TankYd > TANK_STRIKES_YD || loose.SwingShare >= DEADLY_SHARE);
    }

    /// Whether a member is asked for a stop: the tank answers with its taunt and strikes, and one with an order to bring a member back or to
    /// hold a creature casts that first.
    constexpr bool FreeForStop(bool tank, bool bringsBack, bool holds) { return !tank && !bringsBack && !holds; }

    /// One ability of one member against the creatures that need a stop.
    struct Stop
    {
        uint32_t Covers = 0;            // the creatures it takes that need one and are not immune to it
        bool Area = false;
        bool Healer = false;
        uint32_t RecoveryMs = 0;
        uint32_t DelayMs = 0;           // until it holds
    };

    /// An area stop is spent on one creature only when nothing else is there.
    inline bool StopBefore(Stop const& a, Stop const& b)
    {
        if (a.Covers != b.Covers)
            return a.Covers > b.Covers;
        if (a.Area != b.Area)
            return a.Covers > 1 ? a.Area : !a.Area;
        if (a.Healer != b.Healer)
            return !a.Healer;
        if (a.RecoveryMs != b.RecoveryMs)
            return a.RecoveryMs < b.RecoveryMs;
        return a.DelayMs < b.DelayMs;
    }
}

#endif // TRINITYCORE_BOT_PICK_UP_RULES_H
