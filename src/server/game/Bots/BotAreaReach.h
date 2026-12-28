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

#ifndef TRINITYCORE_BOT_AREA_REACH_H
#define TRINITYCORE_BOT_AREA_REACH_H

#include "Define.h"
#include <cmath>

/// Whether an area spell reaches a creature nobody has pulled. Plain numbers in, no world read: `BotDungeonMgr::AreaOpenAllowed` fills them.
namespace BotAreaReach
{
    /// The yards an area that lands later or lasts (a cast time, a projectile, an area trigger, a periodic trigger, a script that strikes
    /// again) is widened by: the caster, its pet or the creature moves before it strikes.
    inline constexpr float LASTING_MARGIN_YD = 5.0f;
    /// The same for an area that strikes in the tick it is asked for: its targets stand where the test sees them.
    inline constexpr float INSTANT_MARGIN_YD = 1.0f;
    /// How far off its aim the caster may still be turned when a cone is cast, degrees.
    inline constexpr float CONE_SLACK_DEG = 10.0f;

    /// The margin of an area that is laid on the ground and stays where it lies: the creature beside it may take a step.
    inline constexpr float LYING_MARGIN_YD = 1.5f;
    /// The radius \a yd of such an area as a test with `LASTING_MARGIN_YD` is to be asked, 0 for no area.
    inline constexpr float LyingYd(float yd) { return yd > 0.0f ? yd + LYING_MARGIN_YD - LASTING_MARGIN_YD : 0.0f; }

    /// Whether a heal that may lay a striking area beside a creature nobody has pulled is left for another one: not when its target, at
    /// \a healthPct, needs it.
    inline constexpr float HEAL_WAITS_PCT = 50.0f;
    inline constexpr bool HealWaits(float healthPct) { return healthPct >= HEAL_WAITS_PCT; }

    /// Whether a cast sends rings out for some time from wherever the caster is by then: Halo, whose ring moves with the priest under Divine Halo and
    /// is sent again under Power Surge. A priest that walks with its party has it judged every `RING_STEP_YD` of that walk.
    inline constexpr float RING_STEP_YD = 10.0f;
    inline constexpr bool RingsOnWay(uint32 spell) { return spell == 120517 || spell == 120644; }

    inline constexpr float MarginYd(bool strikesAtOnce)
    {
        return strikesAtOnce ? INSTANT_MARGIN_YD : LASTING_MARGIN_YD;
    }

    /// Whether a cast at a target sends an orb down the whole of the caster's line, past that target: the orb itself, or a spell that a worn
    /// talent lets launch one. The creatures along the line count then, not only those round the target.
    inline constexpr bool SendsOrb(bool isOrb, bool launchesOrb, bool wearsTalent)
    {
        return isOrb || (launchesOrb && wearsTalent);
    }

    /// The next yard of an orb's way of \a longYd to test after \a yd: a step of the orb's radius on, and its end last. Below 0: the way is tested.
    /// Its end strikes as the rest of it does, wherever a step falls.
    inline constexpr float NextOrbYd(float yd, float radiusYd, float longYd)
    {
        if (radiusYd <= 0.0f || yd >= longYd)
            return -1.0f;
        return yd + radiusYd < longYd ? yd + radiusYd : longYd;
    }

    /// Whether a creature lies within the circle: \a yd to its centre, \a reachYd its combat reach.
    inline constexpr bool CircleReaches(float yd, float radiusYd, float reachYd, float marginYd)
    {
        return yd <= radiusYd + reachYd + marginYd;
    }

    /// A member holds its attacks for a proc's strike this long at most: a creature that walks by is on its way out of the strike's circle by
    /// then, and one that stands there costs the member no more than two casts.
    inline constexpr uint32 PROC_HOLD_MS = 3000;
    /// The same for a creature on a patrol: it walks through the strike's circle, which takes it longer than one that turns at the edge, and a
    /// patrol that joins costs the party its whole fight.
    inline constexpr uint32 PATROL_HOLD_MS = 10000;
    /// How far ahead a patrol's walk is looked at for a worn proc's strike, which comes with a later hit of the attack too, and for an orb on its way.
    inline constexpr float PROC_LOOK_SEC = 2.0f;
    /// Effects that run already go on striking after the attack stops: a member with some holds so much earlier.
    inline constexpr float RUNNING_LOOK_SEC = 3.0f;
    inline constexpr float ORB_LOOK_SEC = 3.0f;
    /// An area that lasts (Earthquake) sets off procs at each of its ticks: the walk is looked at for its time, this long at most.
    inline constexpr float LASTING_LOOK_SEC = 8.0f;
    constexpr float ProcLookSec(bool strikesAtOnce, float lastsSec)
    {
        if (strikesAtOnce || lastsSec <= 0.0f)
            return PROC_LOOK_SEC;
        return lastsSec + PROC_LOOK_SEC < LASTING_LOOK_SEC ? lastsSec + PROC_LOOK_SEC : LASTING_LOOK_SEC;
    }
    /// A strike asked about again after this long with no creature in it is a new hold.
    inline constexpr uint32 PROC_HOLD_GAP_MS = 3000;

    /// The hold of one member: since when a creature nobody has pulled is in its proc's strike, and when it was last seen there.
    struct Hold
    {
        uint32 SinceMs = 0;
        uint32 LastMs = 0;
    };

    /// Whether the tank's attack is held for its proc's strike as a member's is: only a damaging one (\a strikes) from beyond its melee reach on a
    /// creature that is not on a member. A draw by taunt or pull strikes nothing, and what it reaches in melee it fights where it stands.
    constexpr bool HoldsTank(bool strikes, bool inMelee, bool onMember)
    {
        return strikes && !inMelee && !onMember;
    }

    /// Whether the member attacks at \a now, with a creature in the strike (\a reached) or none. A hold used up stays used up while the
    /// creature stays in the strike; for one that \a walksBy on its patrol it lasts longer. The \a tank's is not used up: it draws without a strike, and its target leaves the creatures that stand there.
    inline bool ProcAttacks(Hold& hold, bool reached, uint32 now, bool tank = false, bool walksBy = false)
    {
        bool const running = hold.LastMs && now - hold.LastMs < PROC_HOLD_GAP_MS;
        if (!reached)
        {
            if (!running)
                hold = {};
            return true;
        }
        if (!running)
            hold.SinceMs = now;
        hold.LastMs = now ? now : 1;
        return !tank && now - hold.SinceMs >= (walksBy ? PATROL_HOLD_MS : PROC_HOLD_MS);
    }

    /// Whether a cone of \a coneDeg degrees may reach a creature \a offDeg degrees (0 to 180) off the direction of the cone's target,
    /// \a yd yards from the caster. The caster turns so that the cone holds the most enemies with the target still in it, so either
    /// edge lies up to the whole angle off the target; the creature's reach widens it. A creature that touches the caster is reached.
    inline bool ConeReaches(float coneDeg, float offDeg, float yd, float reachYd, float marginYd)
    {
        if (coneDeg <= 0.0f || coneDeg >= 180.0f || yd <= reachYd + marginYd)
            return true;
        float const widthDeg = std::asin((reachYd + marginYd) / yd) * 180.0f / 3.14159265f;
        return offDeg <= coneDeg + widthDeg + CONE_SLACK_DEG;
    }

    /// Whether a wave from the caster through its target, \a halfWidthYd yards to either side, may reach a creature \a offDeg degrees
    /// (0 to 180) off the target's direction, \a yd yards from the caster. A creature that touches the caster is reached.
    inline bool LineReaches(float halfWidthYd, float offDeg, float yd, float reachYd, float marginYd)
    {
        if (yd <= reachYd + marginYd)
            return true;
        return offDeg < 90.0f && yd * std::sin(offDeg * 3.14159265f / 180.0f) <= halfWidthYd + reachYd + marginYd;
    }
}

#endif
