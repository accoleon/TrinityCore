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

#ifndef TRINITYCORE_BOT_CASTER_ESCORT_H
#define TRINITYCORE_BOT_CASTER_ESCORT_H

#include "Define.h"
#include <algorithm>
#include <cmath>
#include <vector>

/// A caster of the party's fight that stands off from the tank walks only while its spell school is locked: it starts the next cast
/// about a second after one finishes and does not move between them. A member whose interrupt is back goes to such a caster,
/// interrupts it there and comes back with it; when it stands again outside the stack the next member goes. Plain numbers in, no world read: `BotAI::PlanTargetOrders`,
/// `BotTargetPlan::Plan` and `BotAI::UpdateCasterEscort` fill them. Distances to the tank are to the caster's body.
namespace BotCasterEscort
{
    /// A standing caster farther than this from the tank gets an escort, which leaves it within `STACKED_YD` or with its interrupt spent.
    inline constexpr float STANDS_OFF_YD = 12.0f;
    inline constexpr float STACKED_YD = 6.0f;
    /// A caster this far out gets a second escort at once: it casts again before one sent then arrives.
    inline constexpr float SECOND_ESCORT_YD = 60.0f;
    inline constexpr uint8 MAX_ESCORTS = 2;
    /// An escort whose interrupt is longer away than this after its walk goes back to the stack; one goes out when its interrupt is back at most
    /// `ARRIVE_READY_MS` after it arrives.
    inline constexpr uint32 SPENT_MS = 4000;
    inline constexpr uint32 ARRIVE_READY_MS = 2000;
    /// A member goes out with this much health, percent of its maximum, and turns back below the second.
    inline constexpr float GO_HEALTH_PCT = 50.0f;
    inline constexpr float STAY_HEALTH_PCT = 30.0f;
    /// The longest walk out to a caster; and while the tank still draws a gather: a member farther out stands among creatures the tank
    /// has struck once and runs from, which turn on it.
    inline constexpr float MAX_WALK_YD = 70.0f;
    inline constexpr float MAX_WALK_DRAWING_YD = 20.0f;
    /// Whether a member goes to a caster that stands off: while a gather is drawn, a creature its tagger draws is the tagger's alone. The
    /// pack behind it comes to whoever stands beside it, and the puller is not there yet to take it.
    inline constexpr bool GoesToTagged(bool drawing, bool tagCreature, bool taggerLives, bool isTagger)
    {
        return !drawing || !tagCreature || !taggerLives || isTagger;
    }
    inline constexpr float MaxWalkYd(bool drawing) { return drawing ? MAX_WALK_DRAWING_YD : MAX_WALK_YD; }
    /// A member keeps this far out of an unpulled creature's aggro radius on its way.
    inline constexpr float WAY_MARGIN_YD = 3.0f;
    /// A patrol stands in the way wherever it walks in this time: a member's way out and its first strikes there.
    inline constexpr float PATROL_SEC = 10.0f;

    /// Whether a caster \a tankYd from the tank has escorts now: \a held, it has one already; \a standing, it does not walk.
    inline bool Straggles(bool held, float tankYd, bool standing)
    {
        return held ? tankYd > STACKED_YD : standing && tankYd > STANDS_OFF_YD;
    }

    /// How far inside its range a ranged interrupt is used.
    inline constexpr float RANGED_SLACK_YD = 3.0f;

    /// An escort goes to a caster only while the tank stands within the healer's reach of it: beyond, the member is alone there. While the tank draws a
    /// gather it moves away from what it has struck, and only a caster beside its way is brought.
    inline constexpr float TANK_NEAR_YD = 50.0f;
    inline constexpr float TANK_NEAR_DRAWING_YD = 25.0f;
    /// At the stand a member that interrupts from \a kickYd stands that much nearer to the tank than the caster does.
    inline constexpr bool TankNear(bool drawing, float tankYd, float kickYd = 0.0f)
    {
        return drawing ? tankYd <= TANK_NEAR_DRAWING_YD : tankYd - (kickYd > 8.0f ? kickYd - RANGED_SLACK_YD : 0.0f) <= TANK_NEAR_YD;
    }

    /// How near a member whose interrupt reaches \a reachYd stands to a caster \a dz above or below it, on the flat: on a slope the level
    /// distance alone leaves the caster out of reach.
    inline float StandLevelYd(float reachYd, float dz) { return std::sqrt(std::max(1.0f, reachYd * reachYd - dz * dz)); }

    /// How many members go to a caster \a tankYd from the tank.
    inline uint8 Escorts(float tankYd)
    {
        return tankYd > SECOND_ESCORT_YD ? MAX_ESCORTS : uint8(1);
    }

    /// From this far off its place at the caster the escort has it as its victim; farther out it strikes what it passes.
    inline constexpr float CLOSE_YD = 10.0f;

    /// The walk to where an interrupt of \a kickYd range (0: a melee one) reaches a caster whose edge is \a gapYd away. A ranged one is
    /// used from `RANGED_SLACK_YD` inside its range.
    inline float KickWalkYd(float gapYd, float kickYd)
    {
        return std::max(0.0f, gapYd - (kickYd > 8.0f ? kickYd - RANGED_SLACK_YD : 0.0f));
    }

    /// Whether a member with its interrupt \a leftMs away is worth sending, or keeping (\a held), \a walkMs from the caster.
    inline bool InterruptServes(bool held, uint32 leftMs, uint32 walkMs)
    {
        return leftMs <= walkMs + (held ? SPENT_MS : ARRIVE_READY_MS);
    }

    /// How many of \a dealers living damage dealers may be away as escorts at once: one always stays, and all but one while the party
    /// strikes a creature that summons kill-first creatures (\a summoner).
    inline std::size_t MaxAway(std::size_t dealers, bool summoner = false)
    {
        return std::min<std::size_t>(summoner ? 1 : MAX_ESCORTS, dealers > 1 ? dealers - 1 : dealers);
    }

    /// Whether a member goes out while the party strikes a creature that summons: only a ranged one a short walk away. It goes on striking that
    /// creature from where its interrupt reaches the caster, and the caster stands out of the party's area damage and heals the pack until it is brought.
    inline constexpr float SUMMONER_WALK_YD = 30.0f;
    inline constexpr bool LeavesSummoner(bool ranged, float walkYd) { return ranged && walkYd <= SUMMONER_WALK_YD; }

    /// The seconds a member's area damage misses the stack while it brings a caster in, \a walkYd from where its interrupt reaches that caster:
    /// a melee one strikes it there for `STRIKE_SEC` and walks back, a ranged one strikes the stack again from the end of its walk.
    inline constexpr double STRIKE_SEC = 2.0;
    inline double AwaySec(bool ranged, float walkYd, float runYdPerSec)
    {
        double const walkSec = double(walkYd) / double(std::max(1.0f, runYdPerSec));
        return ranged ? walkSec : 2.0 * walkSec + STRIKE_SEC;
    }

    /// The damage the stack loses while a member is away \a awaySec: all of its \a perSec but what its single target takes, \a focusEnemies
    /// enemies' worth of \a fighting.
    inline double Lost(double perSec, double awaySec, float focusEnemies, uint32 fighting)
    {
        return perSec * awaySec * (1.0 - std::min(1.0, double(focusEnemies) / double(std::max(fighting, 1u))));
    }

    /// The area damage a caster with \a health takes once it stands in the stack: what the \a others creatures there lose from now on, one
    /// of them \a othersHealth / \a others, without what they lose in the \a comesSec until then. \a partyPerSec: the damage of the party.
    inline double Brings(double health, double othersHealth, uint32 others, double partyPerSec, double comesSec)
    {
        double const each = othersHealth / double(std::max(others, 1u));
        return std::clamp(each - partyPerSec / double(others + 1) * comesSec, 0.0, std::max(0.0, health));
    }

    /// Whether the caster is worth the member's way: the casts of one that heals or crowd-controls count as much again.
    inline constexpr double HEALS_WORTH = 2.0;
    inline bool Pays(double brings, double lost, bool heals) { return lost <= brings * (heals ? HEALS_WORTH : 1.0); }

    /// Whether a ranged escort keeps its strikes on the stack: it turns to its caster only to interrupt a cast (\a casting) with its own
    /// interrupt (\a ready) that no kick order gives it (\a ordered), since that one is pressed whatever it strikes.
    inline constexpr bool StrikesStack(bool melee, bool casting, bool ready, bool ordered)
    {
        return !melee && (ordered || !casting || !ready);
    }

    /// Whether a ranged escort whose interrupt reaches its caster goes after the tank instead of standing there: the caster's victim is the tank
    /// (\a onTank), so it comes along by itself, and the member would be left \a tankYd behind. \a going: it does so already. A cast under
    /// way (\a casting) is interrupted from where the member stands.
    inline constexpr float FALLS_BEHIND_YD = 25.0f;
    inline constexpr float CAUGHT_UP_YD = 15.0f;
    inline constexpr bool FollowsTank(bool ranged, bool onTank, bool casting, float tankYd, bool going)
    {
        return ranged && onTank && !casting && tankYd > (going ? CAUGHT_UP_YD : FALLS_BEHIND_YD);
    }

    struct Disk
    {
        float X = 0.0f, Y = 0.0f, Radius = 0.0f;
    };

    /// Whether the straight way from (\a ax, \a ay) to (\a bx, \a by) stays out of every disk. A disk the way starts in counts
    /// only when the way goes deeper into it.
    inline bool WayClear(float ax, float ay, float bx, float by, std::vector<Disk> const& disks)
    {
        float const dx = bx - ax, dy = by - ay;
        float const length2 = dx * dx + dy * dy;
        for (Disk const& disk : disks)
        {
            float const at = length2 > 0.0f ? std::clamp(((disk.X - ax) * dx + (disk.Y - ay) * dy) / length2, 0.0f, 1.0f) : 0.0f;
            float const nearest = std::hypot(ax + dx * at - disk.X, ay + dy * at - disk.Y);
            if (nearest < disk.Radius && nearest < std::hypot(ax - disk.X, ay - disk.Y) - 0.1f)
                return false;
        }
        return true;
    }

    /// Whether a member at (\a ax, \a ay) gets to where it interrupts a caster at (\a cx, \a cy), \a walkYd along the straight way there: the ground
    /// beyond that place is not walked, whatever stands beside the caster.
    inline bool KickWayClear(float ax, float ay, float cx, float cy, float walkYd, std::vector<Disk> const& disks)
    {
        float const yd = std::hypot(cx - ax, cy - ay);
        float const part = yd > 0.0f ? std::clamp(walkYd / yd, 0.0f, 1.0f) : 0.0f;
        return WayClear(ax, ay, ax + (cx - ax) * part, ay + (cy - ay) * part, disks);
    }

    enum class Step : uint8
    {
        Reach,      // walk into the interrupt's reach of the caster and stay there
        Lead        // the caster is on this member: walk to the tank, the caster follows
    };

    /// What an escort does with its caster: \a onMe, the caster attacks it; \a casting, it casts and so stands.
    inline Step Next(bool onMe, bool casting)
    {
        return onMe && !casting ? Step::Lead : Step::Reach;
    }
}

#endif // TRINITYCORE_BOT_CASTER_ESCORT_H
