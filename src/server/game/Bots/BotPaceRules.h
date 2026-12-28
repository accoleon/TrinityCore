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

#ifndef TRINITYCORE_BOT_PACE_RULES_H
#define TRINITYCORE_BOT_PACE_RULES_H

#include "Define.h"

/// Pure rules of the pace lane (`BotPaceOrders`): which movement ability a member spends on a walk between two pulls.
namespace BotPaceRules
{
    /// What an ability is kept for: a fight that can use it finds it ready.
    enum class Kept : uint8 { None, Fight, Boss };

    /// A row of `bot_walk_pace`.
    struct Ability
    {
        float MinYd = 0.0f;        // the least walk left it is spent on
        Kept For = Kept::None;
        uint32 NeedMs = 0;         // how long into that fight it may come back
        int32 ChargesKept = 0;     // the charges the next fight finds
        bool Jump = false;         // a dash, teleport or leap
        bool Group = false;        // it speeds up the members beside its caster
    };

    /// The cooldown the ability starts; \a Charges below 0: it has none.
    struct Clock
    {
        uint32 CooldownMs = 0;
        int32 Charges = -1;
        int32 MaxCharges = 0;
        uint32 RechargeMs = 0;
    };

    /// The member's walk. \a FarthestYd: from the tank to its farthest living member; \a Beside of \a Others: the other members
    /// near enough to the caster for its group speed.
    struct Walk
    {
        bool Tank = false;
        float LeftYd = 0.0f;
        float FarthestYd = 0.0f;
        uint32 Beside = 0;
        uint32 Others = 0;
        bool TankBeside = false;
        uint32 FightMs = 0;        // until the next fight
        uint32 BossMs = 0;         // until the next boss
        bool Gathers = false;      // the tank walks out to the first creature of its next pull, nothing drawn yet
        bool SpedUp = false;       // another speed effect carries the member already
    };

    /// The tank spends nothing while a member is this far behind it.
    constexpr float PARTY_LAG_YD = 30.0f;

    /// The least walk to a pull's first creature a speed ability is spent on: with less of it left the ability waits for the walk with
    /// the drawn creatures, on a longer one nobody fights until the tank is there.
    constexpr float GATHER_OUT_YD = 60.0f;
    /// The run speed rate from which a member counts as sped up: a form's own speed is below it.
    constexpr float SPED_UP_RATE = 1.34f;

    enum class Use : uint8 { Yes, Short, PartyLags, Alone, Kept, ChargesKept, SpedUp };

    constexpr Use Decide(Ability const& ability, Clock const& clock, Walk const& walk)
    {
        if (walk.LeftYd < ability.MinYd)
            return Use::Short;
        if (walk.SpedUp && !ability.Jump)
            return Use::SpedUp;
        // The gather's own pace spends the dashes (`BotGatherKit::DashPace`).
        if (walk.Gathers && ability.Jump)
            return Use::Kept;
        if (walk.Gathers && walk.LeftYd < GATHER_OUT_YD)
            return Use::Short;
        if (walk.Tank && !ability.Group && walk.FarthestYd > PARTY_LAG_YD)
            return Use::PartyLags;
        if (ability.Group && (!walk.TankBeside || walk.Beside * 2 < walk.Others))
            return Use::Alone;
        if (clock.Charges >= 0 && clock.MaxCharges > 0)
        {
            int32 const back = clock.Charges - 1 + (clock.RechargeMs ? int32(walk.FightMs / clock.RechargeMs) : 0);
            int32 const kept = ability.ChargesKept < clock.MaxCharges ? ability.ChargesKept : clock.MaxCharges - 1;
            return back < kept ? Use::ChargesKept : Use::Yes;
        }
        if (ability.For == Kept::Fight && clock.CooldownMs > walk.FightMs + ability.NeedMs)
            return Use::Kept;
        if (ability.For == Kept::Boss && clock.CooldownMs > walk.BossMs + ability.NeedMs)
            return Use::Kept;
        return Use::Yes;
    }

    /// A mount's summon, for which its rider stands still, and the least seconds a ride saves over the walk.
    constexpr float MOUNT_CAST_SEC = 1.5f;
    constexpr float RIDE_MIN_SAVE_SEC = 2.0f;
    /// What a ready speed ability, the tank's own or one for the party, saves on the yards it carries the walker: the tank's ride leaves it
    /// unspent and has to beat the walk with it.
    constexpr float SPEED_ABILITY_SEC = 3.0f;
    constexpr float SPEED_ABILITY_YD = 90.0f;
    /// What \a ready of them save on a walk of \a yd: two do not run at once, the second begins where the first ends.
    constexpr float AbilitiesSaveSec(uint32 ready, float yd)
    {
        float const covered = yd <= 0.0f ? 0.0f : yd / SPEED_ABILITY_YD;
        return SPEED_ABILITY_SEC * (covered < float(ready) ? covered : float(ready));
    }
    /// A rider goes on foot this far from the creature the tank draws first (beyond the reach of its taunt), from a fight of its party (a
    /// heal's reach), from a tank on foot that goes on, and from the place where the party waits.
    constexpr float FOOT_PULL_YD = 35.0f;
    /// The same for a tank that rides in a form of its own: it takes its fighting form on the run, and that cast's global cooldown is over
    /// where its first strike reaches.
    constexpr float FOOT_PULL_FORM_YD = 50.0f;
    constexpr float FootPullYd(bool form) { return form ? FOOT_PULL_FORM_YD : FOOT_PULL_YD; }
    constexpr float FOOT_FIGHT_YD = 40.0f;
    constexpr float FOOT_TANK_YD = 30.0f;
    constexpr float FOOT_PARTY_YD = 12.0f;
    /// A rider that stands this long goes on foot: the walk has ended, or something is to be done here.
    constexpr uint32 FOOT_STAND_MS = 1500;
    /// The same for a rider that has not ridden yet: the walk it mounted for goes on once a hazard or a member's summon is over.
    constexpr uint32 FOOT_STAND_FIRST_MS = 5000;
    constexpr float RIDE_BEGUN_YD = 3.0f;
    /// The tank rides off with a member this far behind it: that member rides the gap while the tank walks its last FOOT_PULL_YD.
    constexpr float RIDE_LAG_YD = 60.0f;

    /// The seconds a ride saves over a walk of \a yd: the summon, then the way at the mount's speed.
    /// \a castSec: 0 for a form taken on the run.
    constexpr float RideSavesSec(float yd, float runYdS, float rideYdS, float castSec = MOUNT_CAST_SEC)
    {
        return yd <= 0.0f || runYdS <= 0.0f || rideYdS <= 0.0f ? 0.0f : yd / runYdS - castSec - yd / rideYdS;
    }

    /// A walk a member may ride. \a LeftYd: up to the place where the rider goes on foot.
    struct RideWay
    {
        bool Fights = false;       // the member is in combat: no mount can be summoned
        bool Mountable = false;    // outdoors, in an area with ground mounts, with a mount
        bool Together = false;     // the tank's ride: it takes its whole party along
        bool PartyRides = false;   // every member that goes with the tank can ride too, now or once its cast has ended
        float FarthestYd = 0.0f;   // from the tank to its farthest member
        char const* Lags = "";     // why the member that cannot ride does not
        bool Wakes = false;        // the way comes within a waiting creature's reach: a struck rider is dazed
        float LeftYd = 0.0f;
        float RunYdS = 7.0f;
        float RideYdS = 14.0f;
        float CastSec = MOUNT_CAST_SEC;
        float AbilitySec = 0.0f;   // what the ready speed abilities save on this walk
    };

    enum class Ride : uint8 { Yes, Fights, Short, NoMount, PartyLags, Wakes };
    inline char const* RideName(Ride ride)
    {
        switch (ride)
        {
            case Ride::Yes:       return "yes";
            case Ride::Fights:    return "fights";
            case Ride::Short:     return "short";
            case Ride::NoMount:   return "no_mount";
            case Ride::PartyLags: return "party_lags";
            case Ride::Wakes:     return "wakes";
        }
        return "?";
    }

    constexpr Ride DecideRide(RideWay const& way)
    {
        if (way.Fights)
            return Ride::Fights;
        if (RideSavesSec(way.LeftYd, way.RunYdS, way.RideYdS, way.CastSec) < RIDE_MIN_SAVE_SEC + way.AbilitySec)
            return Ride::Short;
        if (!way.Mountable)
            return Ride::NoMount;
        if (way.Together && (!way.PartyRides || way.FarthestYd > RIDE_LAG_YD))
            return Ride::PartyLags;
        return way.Wakes ? Ride::Wakes : Ride::Yes;
    }

    /// A rider as its next tick reads it.
    struct Rider
    {
        bool Struck = false;       // in combat
        bool Rests = false;        // it eats or drinks
        bool PackNear = false;     // within a waiting creature's reach
        bool Route = false;        // it runs back along the cleared route: a hold there is no end of the ride
        float LeftYd = 0.0f;       // up to the place where it goes on foot
        float FightYd = -1.0f;     // to its nearest member that fights (negative: none does)
        uint32 StandsMs = 0;
        float RodeYd = 0.0f;       // since the summon
    };

    enum class RideEnd : uint8 { Rides, Struck, Rests, FightNear, PackNear, Arrived, Stands };
    inline char const* RideEndName(RideEnd end)
    {
        switch (end)
        {
            case RideEnd::Rides:     return "rides";
            case RideEnd::Struck:    return "struck";
            case RideEnd::Rests:     return "rests";
            case RideEnd::FightNear: return "fight_near";
            case RideEnd::PackNear:  return "pack_near";
            case RideEnd::Arrived:   return "arrived";
            case RideEnd::Stands:    return "stands";
        }
        return "?";
    }

    constexpr RideEnd EndOf(Rider const& rider)
    {
        if (rider.Struck)
            return RideEnd::Struck;
        if (rider.Rests)
            return RideEnd::Rests;
        if (rider.FightYd >= 0.0f && rider.FightYd <= FOOT_FIGHT_YD)
            return RideEnd::FightNear;
        if (rider.PackNear)
            return RideEnd::PackNear;
        if (rider.LeftYd <= 0.0f)
            return RideEnd::Arrived;
        return !rider.Route && rider.StandsMs >= (rider.RodeYd < RIDE_BEGUN_YD ? FOOT_STAND_FIRST_MS : FOOT_STAND_MS) ? RideEnd::Stands : RideEnd::Rides;
    }

    /// Whether a member that rides (\a rides) to a creature goes to its place instead of chasing it: a chase moves only a member whose victim
    /// the creature is (\a attacks), and a rider attacks nothing before it is on foot.
    constexpr bool RidesToPoint(bool rides, bool attacks) { return rides && !attacks; }

    /// Whether a member beside the tank may ride after it: not on an errand of its own (\a errand), and during a gather (\a gathers), when
    /// the members keep behind the tank on purpose, only one that rides already, comes back from an errand (\a cameBack), or was left behind:
    /// the tank rides (\a tankRides) or is farther than RIDE_LAG_YD from it (\a behindYd).
    constexpr bool CatchUpRides(bool errand, bool gathers, bool rides, bool cameBack, bool tankRides, float behindYd)
    {
        return !errand && (!gathers || rides || cameBack || tankRides || behindYd > RIDE_LAG_YD);
    }

    /// The yards of a way of \a yd a member goes on foot: the last ones to the fight when a ride of the others pays (\a mayRide: it can
    /// summon its mount), else all of them.
    constexpr float FootYd(bool mayRide, float yd, float runYdS, float rideYdS)
    {
        return mayRide && RideSavesSec(yd - FOOT_FIGHT_YD, runYdS, rideYdS) >= RIDE_MIN_SAVE_SEC ? FOOT_FIGHT_YD : yd;
    }

    /// The seconds of a way back of \a yd, \a rideYd of them where a mount carries the member: ridden when that is faster.
    constexpr float WayBackSec(float yd, float rideYd, float runYdS, float rideYdS)
    {
        float const saves = RideSavesSec(rideYd - FOOT_FIGHT_YD, runYdS, rideYdS);
        return yd / runYdS - (saves >= RIDE_MIN_SAVE_SEC ? saves : 0.0f);
    }
}

#endif // TRINITYCORE_BOT_PACE_RULES_H
