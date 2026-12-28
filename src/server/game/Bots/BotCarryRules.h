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

#ifndef TRINITYCORE_BOT_CARRY_RULES_H
#define TRINITYCORE_BOT_CARRY_RULES_H

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

/// Pure rules of the carry lane (`BotCarryOrders`).
namespace BotCarryRules
{
    /// A boss its script makes attackable within this is as good as ready: its pack is fetched meanwhile.
    constexpr unsigned SOON_MS = 30000;
    constexpr bool ComesSoon(unsigned attackableInMs) { return attackableInMs && attackableInMs <= SOON_MS; }

    /// How long the puller of a carry gather strikes the pack it drew before it goes for the next one: while \a unstruck creatures of
    /// it have no damage from it, at most this long.
    constexpr unsigned STRIKE_MS = 4000;
    constexpr bool StrikesOn(unsigned unstruck, unsigned sinceJoinedMs)
    {
        return unstruck && sinceJoinedMs < STRIKE_MS;
    }
    /// The same for a gather that is fought where it is drawn to: until the tank has threat on each of the \a untouched creatures of
    /// the pack it walked to, at most the seconds a pack taunted from 30 yd takes into Keg Smash's 15 yd, and only while the tank's
    /// health lets it draw (\a drawsOn). While creatures of it go for a member behind the puller (\a onMembers) it stays longer, whatever
    /// its health: walking on it leaves them to that member.
    constexpr unsigned GATHER_STRIKE_MS = 2500;
    constexpr unsigned GATHER_MEMBER_MS = 5000;
    /// With the walk to the stand next (\a toStand) both come along to it: the puller waits no longer than its taunted creatures take to turn.
    constexpr unsigned GATHER_LAST_MS = 1000;
    constexpr bool GatherStrikesOn(unsigned untouched, unsigned onMembers, unsigned sinceJoinedMs, bool drawsOn, bool toStand = false)
    {
        if (toStand)
            return untouched && drawsOn && sinceJoinedMs < GATHER_LAST_MS;
        return (untouched && drawsOn && sinceJoinedMs < GATHER_STRIKE_MS) || (onMembers && sinceJoinedMs < GATHER_MEMBER_MS);
    }

    /// How long the puller's walk has no way round the waiting creatures before they wait no more: the walk leads to what opens
    /// the boss's gate, so neither would end the other. Two answers farther apart than `SHUT_GAP_MS` are two walks.
    constexpr unsigned SHUT_MS = 3000;
    constexpr unsigned SHUT_GAP_MS = 3000;
    struct Shut
    {
        unsigned SinceMs = 0;           // the first of the answers in a row (0: none)
        unsigned LastMs = 0;

        void Note(unsigned nowMs)
        {
            if (!SinceMs || nowMs - LastMs > SHUT_GAP_MS)
                SinceMs = nowMs ? nowMs : 1;
            LastMs = nowMs;
        }
        bool Ends(unsigned nowMs) const { return SinceMs && nowMs - LastMs <= SHUT_GAP_MS && nowMs - SinceMs >= SHUT_MS; }
    };

    /// Whether the puller of a carry gather goes on from the stand to its boss before the pack has closed on it: the boss can be pulled
    /// (\a pullable), every creature of the pack that fights comes for the puller (\a loose do not), the healers begin a boss
    /// (\a healersTake) and the puller's health lets it draw (\a draws). The pack follows it to the boss either way.
    constexpr bool GoesOnToBoss(bool pullable, unsigned loose, bool healersTake, bool draws)
    {
        return pullable && !loose && healersTake && draws;
    }

    constexpr unsigned FOLLOW_WAIT_MS = 12000;  // the puller waits this long at most at its stand for the pack to be inside the boss's door

    /// Whether the puller sets out for a boss that cannot be pulled yet: its script makes it attackable in \a attackableInMs (0: not
    /// known), and the walk of \a walkYd at \a ydPerSec ends no sooner than LEAVE_EARLY_MS before that. The question comes once a second,
    /// so the puller stands before the boss that long at most.
    constexpr unsigned LEAVE_EARLY_MS = 1000;
    constexpr bool LeavesForBoss(unsigned attackableInMs, float walkYd, float ydPerSec)
    {
        return attackableInMs && ydPerSec > 0.0f && float(attackableInMs) <= 1000.0f * walkYd / ydPerSec + float(LEAVE_EARLY_MS);
    }
    /// How long before the puller leaves for its boss the members are asked to its floor: they walk there while it still stands.
    constexpr unsigned MEMBERS_LEAD_MS = 4000;
    /// \a attackableInMs as the question for the members sees it.
    constexpr unsigned WithLead(unsigned attackableInMs, unsigned leadMs)
    {
        return !attackableInMs ? 0 : attackableInMs > leadMs ? attackableInMs - leadMs : 1;
    }

    /// A carried creature that casts from afar stands off from its boss, out of the cleave on it, and casts on. The puller brings it
    /// in with a pull (Death Grip): a creature whose body is more than PULL_GAP_YD from the boss's and that has stood still for
    /// PULL_STILL_MS, while the boss is on the puller where it is fought (\a holdsBoss) and casts nothing the puller has to face or
    /// to walk for (\a bossCasts).
    constexpr float PULL_GAP_YD = 10.0f;
    constexpr unsigned PULL_STILL_MS = 1000;
    constexpr bool PullsBeside(bool holdsBoss, bool bossCasts, float gapYd, unsigned stillMs)
    {
        return holdsBoss && !bossCasts && gapYd > PULL_GAP_YD && stillMs >= PULL_STILL_MS;
    }
    /// Whether the puller of a carry gather keeps its pull at the stand: the boss can be pulled within KEEP_PULL_MS, the pack goes
    /// with it to where the boss is fought, and a pull spent at the stand is not ready again there.
    constexpr unsigned KEEP_PULL_MS = 10000;
    constexpr bool KeepsPull(bool carryGather, bool pullable, unsigned attackableInMs)
    {
        return carryGather && (pullable || (attackableInMs && attackableInMs <= KEEP_PULL_MS));
    }

    /// Whether the party begins a boss beside the living creatures it fights. Not while one of them summons creatures that are killed
    /// first (\a summoner): the projection counts none of those, and the party cannot turn from the boss to each. It does beside one that is
    /// dead before it summons again (`SummonsNoMore`) when the whole chance is at most BESIDE_LAST_CHANCE. Nor when the whole
    /// projected \a chance of a death until the pack is dead, the boss's own part included, is past BESIDE_MAX_CHANCE: a boss that is
    /// dangerous by itself waits until the pack is dead. \a maxChance: the bound for a pack the guide's plan brings to this very boss
    /// (`Bot.Dungeon.CarriedBossMaxChance`).
    constexpr double BESIDE_MAX_CHANCE = 0.35;
    constexpr double BESIDE_LAST_CHANCE = 0.05;
    constexpr bool BeginsBeside(bool fits, bool summoner, double chance, bool summonsNoMore = false, double maxChance = BESIDE_MAX_CHANCE)
    {
        return fits && chance <= (!summoner ? maxChance : summonsNoMore ? BESIDE_LAST_CHANCE : -1.0);
    }

    /// Whether a carry gather that drew nothing is walked again: \a times it came back without a creature, this one included.
    constexpr unsigned EMPTY_GATHERS = 2;
    constexpr bool GathersAgain(unsigned times) { return times < EMPTY_GATHERS; }

    /// Whether the summoners of a fight are dead before the next of them summons, \a nextMs from now (below 0: not known): the fight is over in
    /// \a killSec, SUMMON_SPARE_SEC sooner. Not while a creature they summoned lives (\a summoned).
    constexpr double SUMMON_SPARE_SEC = 2.0;
    constexpr bool SummonsNoMore(bool summoned, int nextMs, double killSec)
    {
        return !summoned && nextMs >= 0 && killSec >= 0.0 && (killSec + SUMMON_SPARE_SEC) * 1000.0 <= double(nextMs);
    }

    /// Whether the puller leaves a fight for \a awaySec: what a summoner in it (\a summoner) summons stands where it appears, and out of the party's reach
    /// it lives on. It leaves when nothing summoned lives (\a summoned) and it is back before the next summon, \a nextMs from now (below 0: not
    /// known), or the summoners are dead by then (`SummonsNoMore`).
    constexpr bool LeavesSummoner(bool summoner, bool summoned, int nextMs, double killSec, double awaySec)
    {
        return (!summoner && !summoned) || SummonsNoMore(summoned, nextMs, killSec)
            || (!summoned && nextMs >= 0 && awaySec >= 0.0 && awaySec * 1000.0 <= double(nextMs));
    }

    /// A member that strikes a creature the puller leaves: its damage a second, and the seconds it reaches it while it follows the puller.
    struct Striker
    {
        double PerSec = 0.0;
        double ReachSec = 0.0;
    };

    /// The seconds a member at \a yd reaches a creature that runs \a creatureYdS yards a second after the puller, from as far as \a reachYd: a \a melee
    /// one runs beside it at \a memberYdS, one that casts stands.
    inline double ReachSec(bool melee, float yd, float reachYd, float memberYdS, float creatureYdS)
    {
        float const awayYdS = melee ? creatureYdS - memberYdS : creatureYdS;
        return awayYdS > 0.0f ? double(std::max(0.0f, reachYd - yd) / awayYdS) : std::numeric_limits<double>::infinity();
    }

    /// The seconds until \a strikers have dealt \a health; below 0 when it is out of their reach before.
    inline double DownBehindPuller(double health, std::vector<Striker> strikers)
    {
        std::sort(strikers.begin(), strikers.end(), [](Striker const& a, Striker const& b) { return a.ReachSec < b.ReachSec; });
        double rate = 0.0, at = 0.0;
        for (Striker const& striker : strikers)
            rate += striker.PerSec;
        for (Striker const& striker : strikers)
        {
            if (rate > 0.0 && health <= rate * (striker.ReachSec - at))
                return at + health / rate;
            health -= rate * (striker.ReachSec - at);
            at = striker.ReachSec;
            rate -= striker.PerSec;
        }
        return -1.0;
    }

    /// The walk left to the boss from where its pack is fought until the boss can be pulled (the Mythic+ logs: 40 to 52 yd, the
    /// damage dealers strike the pack there while a member spends the gate's last uses).
    constexpr float STAND_YD = 45.0f;

    struct Point
    {
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
    };

    /// Whether a door at \a door that shuts as the boss is pulled would shut between \a from and the \a boss: the straight way between them passes
    /// within DOOR_YD of it, or \a from stands in it.
    constexpr float DOOR_YD = 10.0f;
    constexpr float DOOR_SILL_YD = 5.0f;
    inline bool DoorShutsBetween(Point const& from, Point const& boss, Point const& door)
    {
        float const x = boss.X - from.X, y = boss.Y - from.Y, length = x * x + y * y;
        float const along = length > 0.0f ? ((door.X - from.X) * x + (door.Y - from.Y) * y) / length : 0.0f;
        if (along <= 0.0f)
            return std::hypot(door.X - from.X, door.Y - from.Y) <= DOOR_SILL_YD;
        return along < 1.0f && std::hypot(from.X + along * x - door.X, from.Y + along * y - door.Y) <= DOOR_YD;
    }

    /// Whether one that comes along with a puller is past the door by the time the boss is struck: the puller, \a pullerYd from him, walks on to
    /// PULL_YD of him, and what follows it falls back by FALLS_BACK_YD on the way, a cast's time of walk. \a yd and \a doorYd: from the boss to
    /// the one that follows and to the door.
    constexpr float PULL_YD = 30.0f;
    constexpr float FALLS_BACK_YD = 10.0f;
    constexpr bool InsideByPull(float yd, float pullerYd, float doorYd)
    {
        return yd - std::max(0.0f, pullerYd - PULL_YD) + FALLS_BACK_YD <= doorYd - DOOR_SILL_YD;
    }

    /// The same for one that only casts: it comes no nearer to the puller than its casts reach, so it stays before a door that lies within that
    /// reach of where the puller strikes the boss.
    constexpr float CASTS_FROM_YD = 40.0f;
    constexpr bool CasterInsideByPull(float yd, float pullerYd, float doorYd)
    {
        return InsideByPull(yd, pullerYd, doorYd) && PULL_YD + CASTS_FROM_YD <= doorYd - DOOR_SILL_YD;
    }

    /// Whether \a way ends at \a place: a path over many navmesh polygons is cut short, and its last point is any point of the way.
    inline bool EndsAt(std::vector<Point> const& way, Point const& place)
    {
        constexpr float END_YD = 12.0f;
        return !way.empty() && std::hypot(way.back().X - place.X, way.back().Y - place.Y) <= END_YD;
    }

    /// The point \a yd of walk before the end of \a way; its start when it is shorter.
    inline Point PointBefore(std::vector<Point> const& way, float yd)
    {
        for (std::size_t i = way.size(); i-- > 1;)
        {
            Point const& a = way[i - 1];
            Point const& b = way[i];
            float const length = std::hypot(b.X - a.X, b.Y - a.Y);
            if (length >= yd && length > 0.0f)
            {
                float const f = yd / length;
                return { b.X + (a.X - b.X) * f, b.Y + (a.Y - b.Y) * f, b.Z + (a.Z - b.Z) * f };
            }
            yd -= length;
        }
        return way.empty() ? Point() : way.front();
    }

    /// Whether a member goes a way of \a wayYd round a patrol's walk instead of the straight one of \a pathYd: no more than ROUND_WALK_YD longer.
    /// On the straight one it waits for the patrol to pass (`BotWayOrders`), which takes less time than a longer way round.
    constexpr float ROUND_WALK_YD = 40.0f;
    constexpr bool GoesRoundWalk(float wayYd, float pathYd) { return wayYd <= pathYd + ROUND_WALK_YD; }

    /// What is left of a found \a way from \a from: the points past the last one within \a reachedYd.
    inline std::vector<Point> WayLeft(Point const& from, std::vector<Point> way, float reachedYd)
    {
        for (std::size_t i = way.size(); i-- > 0;)
            if (std::hypot(way[i].X - from.X, way[i].Y - from.Y) <= reachedYd)
            {
                way.erase(way.begin(), way.begin() + std::ptrdiff_t(i) + 1);
                break;
            }
        return way;
    }

    /// Whether a member out of the fight goes round every creature nobody has pulled yet on its walk: one more than \a loneYd from the living
    /// tank (\a tankYd, negative without one or for the tank itself), every member of a wiped party, whose walk along the tank's
    /// way cuts its corners into the packs it passed, and the puller on its way to an object (\a ownWay).
    constexpr bool GoesRoundAll(bool ownWay, float tankYd, float loneYd)
    {
        return ownWay || tankYd > loneYd;
    }
}

#endif // TRINITYCORE_BOT_CARRY_RULES_H
