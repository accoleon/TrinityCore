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

#ifndef TRINITYCORE_BOT_DUNGEON_PREP_RULES_H
#define TRINITYCORE_BOT_DUNGEON_PREP_RULES_H

#include "Define.h"
#include <vector>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <cstddef>
#include <limits>
#include <string>

/// The between-pulls mana decisions, the keystone start's readiness test and top-up, and the guide boon's user pick of a
/// dungeon run (`BotPrepOrders`, `BotKeystoneOrders`, `BotBoonOrders`), on plain values so they are tested
/// offline.
namespace BotDungeonPrepRules
{
    /// A bounded hold for something \a pending: none while nothing is pending or the hold has no bound, else it holds
    /// until \a heldMs reaches \a boundMs.
    enum class Hold : uint8 { None, Holds, Spent };
    constexpr Hold BoundedHold(bool pending, uint32 heldMs, uint32 boundMs)
    {
        if (!pending || !boundMs)
            return Hold::None;
        return heldMs < boundMs ? Hold::Holds : Hold::Spent;
    }

    struct Point2
    {
        float X = 0.0f;
        float Y = 0.0f;
    };
    /// The point of the walk \a way (its corners, the walker first) where it comes \a yd from \a start; its end when it never does.
    inline Point2 EdgeOnWay(std::vector<Point2> const& way, Point2 start, float yd)
    {
        auto const gap = [&](Point2 const& p) { return std::hypot(p.X - start.X, p.Y - start.Y); };
        constexpr int STEPS = 16;
        for (std::size_t i = 1; i < way.size(); ++i)
            for (int k = 1; k <= STEPS; ++k)
            {
                float const t = float(k) / STEPS;
                Point2 const p{ way[i - 1].X + (way[i].X - way[i - 1].X) * t, way[i - 1].Y + (way[i].Y - way[i - 1].Y) * t };
                if (gap(p) >= yd)
                    return p;
            }
        return way.empty() ? start : way.back();
    }

    /// How long the puller stands after its pack's last kill before it picks the next pull: \a lootMs. In a keystone run the
    /// clock runs, and the corpses in reach are looted without a stand: it goes on once nobody fights any more (the
    /// between-pulls holds ask their questions out of combat).
    constexpr uint32 LootStandMs(bool keystone, bool partyFighting, uint32 lootMs)
    {
        return keystone && !partyFighting ? 0 : lootMs;
    }

    /// What is left of a pack in a keystone run, for `LeavesLeftover`.
    struct Leftover
    {
        uint32 Creatures = 0;           // the living creatures fighting the party
        uint32 NotFighting = 0;         // living creatures of the pack that do not fight the party yet
        bool Boss = false;              // one of them is an encounter boss
        double DeathSec = -1.0;         // when the last of them dies at the damage each takes now (< 0: not known)
        bool Dead = false;              // a member is dead
        float TankPct = 100.0f;         // the puller's health
        float LowestPct = 100.0f;       // the lowest health of the other members
        bool HealersReady = true;       // every healer at its rotation's `ready` line
        float HealerManaPct = 100.0f;   // the lowest mana of the healers
        uint32 OffTank = 0;             // creatures the tank has yet to take off another member (`OffTank`)
        bool RealPlayer = false;        // a member is a real player
        bool Overrun = false;           // creatures no part of the pull joined it and still live, and a member died in it (`Overruns`)
    };

    /// Whether a fight is more than the party chose: \a joined living creatures came to it that are no part of its pull, and \a deaths members
    /// died in it. The projection's choice was made without them, and what the party had ready for the fight is spent.
    constexpr bool Overruns(uint32 joined, uint32 deaths) { return joined && deaths; }

    /// Whether a creature the party fights keeps the puller until it has taken it: it attacks somebody else (\a attacks, \a attacksPuller)
    /// and comes to the puller that does. One that attacks nobody hits no member meanwhile, and a \a sessile one is held by no tank: the
    /// others kill it where it stands. One of the pack carried into the next boss that casts at a member from range (\a carriedCasts) is fought
    /// there with him: the puller cannot bring it by waiting.
    constexpr bool OffTank(bool attacks, bool attacksPuller, bool sessile, bool carriedCasts = false)
    {
        return attacks && !attacksPuller && !sessile && !carriedCasts;
    }

    /// The puller's and the other members' health at which a leftover is walked away from: the next stand's projection
    /// (`BotGatherCapacity`) sizes the pull from the pools as they are, and the walk to it heals what is missing.
    constexpr float LEFTOVER_TANK_PCT = 70.0f;
    constexpr float LEFTOVER_MEMBER_PCT = 60.0f;

    /// Whether the puller may leave a fight for the next pull at all: no creature left is a boss, and no death or low health keeps the
    /// party. A raid buff a raised member lacks does not: its caster renews it in the fight, and the whole party would wait for one member's.
    constexpr bool LeavesFight(Leftover const& left)
    {
        return left.Creatures && !left.Boss && !left.Dead
            && left.TankPct >= LEFTOVER_TANK_PCT && left.LowestPct >= LEFTOVER_MEMBER_PCT;
    }

    /// Whether the puller walks to the next pull while the others kill what is left of the pack: it may leave the fight, and
    /// every creature of the pack fights and the last one dies within \a withinSec at the damage it takes now. The healers are at their `ready` line, since the
    /// party stands out of combat before the next pull and holds for them there.
    constexpr bool LeavesLeftover(Leftover const& left, float withinSec)
    {
        return withinSec > 0.0f && LeavesFight(left) && !left.NotFighting && left.HealersReady && left.DeathSec >= 0.0 && left.DeathSec <= double(withinSec);
    }

    /// The time a pack is fought before the puller may bring the next one to it: the tank holds what it fights by then.
    inline constexpr uint32 OVERLAP_FIGHT_MS = 5000;

    /// The seconds a fight's last creatures may live on while the puller walks to a boss that turns on the party by a script
    /// once a member comes near: \a withinSec, or \a startSec less BOSS_START_MARGIN_S when that is longer. The walk to the boss is not
    /// counted: the party strikes less while the creatures follow the puller, and what is left dies in that time instead of beside the boss.
    /// 0 = no such boss.
    constexpr float BOSS_START_MARGIN_S = 1.5f;
    constexpr float WalkOnSec(float withinSec, float startSec)
    {
        return withinSec > 0.0f && startSec - BOSS_START_MARGIN_S > withinSec ? startSec - BOSS_START_MARGIN_S : withinSec;
    }

    constexpr uint32 WALK_LAST = 3;
    /// The seconds the last WALK_LAST creatures of a fight may live on while the puller walks to a pull too far to be brought to it: its
    /// walk of \a walkSec, at most FAR_WALK_ON_S, by which it is out of the healer's reach.
    constexpr float FAR_WALK_ON_S = 8.0f;
    constexpr float FarWalkOnSec(float withinSec, float walkSec, uint32 creatures)
    {
        return withinSec > 0.0f && creatures <= WALK_LAST ? std::max(withinSec, std::min(walkSec, FAR_WALK_ON_S)) : withinSec;
    }

    /// The state of a run, for `NotAsked`.
    struct AskView
    {
        bool Keystone = false;          // the run plays a keystone
        bool Guided = false;
        bool Ends = false;              // the party wiped or the run ends
        bool Enters = false;            // it is still at its entry
        bool Tank = false;              // a living puller in a group stands on the map
        bool Pack = false;              // the run has a pack in hand
        bool Cleared = false;           // that pack is dead
        bool Recovers = false;          // from a death
        bool Gathers = false;           // the puller draws a gather
        bool Walks = false;             // it walks to a pull it chose
    };

    /// What keeps the controller from asking about the next pull beside a fight; empty when it asks.
    constexpr char const* NotAsked(AskView const& view)
    {
        return !view.Keystone ? "no_keystone" : !view.Guided ? "no_guide" : view.Ends ? "run_ends" : view.Enters ? "entry" : !view.Tank ? "no_tank"
            : view.Recovers ? "recovery" : view.Gathers ? "gathers" : view.Walks ? "walks_to_pull" : !view.Pack ? "no_pack" : view.Cleared ? "pack_dead" : "";
    }

    /// Whether to ask if the next pull fits beside the creatures the party still fights (`BotGatherCapacity::FitsBeside`
    /// answers): the puller may leave the fight, holds every creature of it (they follow it), the pack was fought for
    /// OVERLAP_FIGHT_MS. A creature of the pack nobody has drawn by then is one that waits, as the next pull's are, and keeps nobody.
    /// A real player's party takes its pulls one after another, and an overrun fight (`Overruns`) is ended first. The healers' `ready` line is one of a party out
    /// of combat and is not asked: `HealerLasts` answers for the fight of both packs.
    constexpr bool AsksOverlap(Leftover const& left, uint32 foughtMs)
    {
        return LeavesFight(left) && !left.OffTank && !left.RealPlayer && !left.Overrun && foughtMs >= OVERLAP_FIGHT_MS;
    }

    /// Every condition of `AsksOverlap` that is false, comma separated; empty when it asks.
    inline std::string OverlapBars(Leftover const& left, uint32 foughtMs)
    {
        std::string bars;
        auto const add = [&bars](bool bar, char const* name)
        {
            if (bar)
                bars += (bars.empty() ? "" : ",") + std::string(name);
        };
        add(!left.Creatures, "nobody_fights");
        add(left.Boss, "boss");
        add(left.Dead, "dead");
        add(left.TankPct < LEFTOVER_TANK_PCT, "tank_health");
        add(left.LowestPct < LEFTOVER_MEMBER_PCT, "member_health");
        add(left.OffTank != 0, "off_tank");
        add(left.RealPlayer, "real_player");
        add(left.Overrun, "overrun");
        add(foughtMs < OVERLAP_FIGHT_MS, "fought_short");
        return bars;
    }

    /// Whether healers at \a manaPct last a fight of \a fightSec: a healer spends up to HEALER_FIGHT_MANA_PCT_S of its mana a second
    /// on a large fight and keeps HEALER_RESERVE_PCT for what goes wrong in it.
    constexpr float HEALER_FIGHT_MANA_PCT_S = 0.35f;
    constexpr float HEALER_RESERVE_PCT = 25.0f;
    constexpr bool HealerLasts(float manaPct, double fightSec)
    {
        return fightSec >= 0.0 && double(manaPct) - double(HEALER_FIGHT_MANA_PCT_S) * fightSec >= double(HEALER_RESERVE_PCT);
    }

    /// Whether a healer below its `ready` line still lasts the next pull of a keystone run: no hold stands for it.
    constexpr double PULL_FIGHT_SEC = 120.0;
    constexpr float PULL_HEALER_HEALTH_PCT = 80.0f;
    constexpr float PULL_HEALER_MANA_PCT = HEALER_RESERVE_PCT + HEALER_FIGHT_MANA_PCT_S * float(PULL_FIGHT_SEC);
    constexpr bool HealerPullsOn(bool keystone, float manaPct, float healthPct)
    {
        return keystone && healthPct >= PULL_HEALER_HEALTH_PCT && manaPct >= PULL_HEALER_MANA_PCT;
    }

    /// What a drink gives a second, and the seconds until a healer that stands sits with one.
    constexpr float DRINK_PCT_S = 5.0f;
    constexpr float DRINK_BEGIN_SEC = 1.5f;
    constexpr float DrinkSec(float manaPct, float needPct, bool drinking)
    {
        return manaPct >= needPct ? 0.0f : (needPct - manaPct) / DRINK_PCT_S + (drinking ? 0.0f : DRINK_BEGIN_SEC);
    }

    /// A healer of a keystone party that stays behind to drink while the others go on to the next draw.
    struct Rester
    {
        float ManaPct = 0.0f;
        float NeedPct = PULL_HEALER_MANA_PCT;
        bool Ready = false;         // at its `ready` line
        bool Drinking = false;
        bool Drinks = true;         // it drinks or carries a drink
        bool Safe = true;           // no creature comes to notice it where it sits
        bool Hurt = false;          // a member is hurt
        bool Wanted = false;        // the party waits for it at the place of the next step
        float WaySec = 0.0f;        // its way to within a heal's reach of the stand
        float StandSec = -1.0f;     // until the puller is at the stand with what it draws; negative: no draw is planned
        float BehindYd = 0.0f;      // from the tank
    };

    enum class RestStep : uint8 { Drinks, Unsafe, Dry, Ready, Wanted, InTime, Far };
    inline char const* RestStepName(RestStep step)
    {
        switch (step)
        {
            case RestStep::Drinks: return "drinks";
            case RestStep::Unsafe: return "unsafe";
            case RestStep::Dry:    return "no_drink";
            case RestStep::Ready:  return "ready";
            case RestStep::Wanted: return "wanted";
            case RestStep::InTime: return "in_time";
            case RestStep::Far:    return "far";
        }
        return "?";
    }

    /// With this much of its mana a healer comes to the draw in time and drinks no more: a late one costs the party the calm of the dungeon's
    /// hazard, and the pack stands without its heals.
    constexpr float REST_LEAST_PCT = 50.0f;
    /// Whether it drinks on. It stays only while it still comes in time, and with no draw planned no farther than REST_BEHIND_YD behind the
    /// tank, a way it makes good while the tank draws.
    constexpr float REST_BEHIND_YD = 70.0f;
    constexpr RestStep StepRest(Rester const& rester)
    {
        if (!rester.Safe)
            return RestStep::Unsafe;
        if (rester.Ready)
            return RestStep::Ready;
        if (!rester.Drinks)
            return RestStep::Dry;
        if (rester.ManaPct < std::min(rester.NeedPct, REST_LEAST_PCT))
            return RestStep::Drinks;
        if (rester.Hurt || (rester.Wanted && rester.ManaPct >= rester.NeedPct))
            return RestStep::Wanted;
        if (rester.Wanted)
            return RestStep::Drinks;
        if (rester.StandSec >= 0.0f)
            return rester.WaySec + DRINK_BEGIN_SEC >= rester.StandSec ? RestStep::InTime : RestStep::Drinks;
        return rester.BehindYd > REST_BEHIND_YD ? RestStep::Far : RestStep::Drinks;
    }

    /// Whether the puller waits with its first draw for that healer: begun now, its pack would stand before the healer has `REST_LEAST_PCT`
    /// (\a left: it is on its way, and drinks no more) and is there.
    constexpr bool DrawWaitsForRester(bool left, Rester const& rester)
    {
        return (left ? 0.0f : DrinkSec(rester.ManaPct, std::min(rester.NeedPct, REST_LEAST_PCT), rester.Drinking)) + rester.WaySec > rester.StandSec;
    }

    /// Whether the party waits where it stands for a healer below its `ready` line: not when it walks past creatures without a fight next
    /// (\a passageNext, `BotPassageOrders`). The walk costs no mana, the calm of the dungeon's hazard that holds it runs out meanwhile, and the
    /// hold comes before the pull behind it.
    constexpr bool HealerRestsHere(bool ready, bool passageNext) { return !ready && !passageNext; }

    /// What a boss asks of the healers, for `BossManaNeed`: 0 where nothing is known.
    struct BossDemand
    {
        double LoadPctS = 0.0;          // the damage the boss deals the party a second, in percent of the members' health together
        double Sec = 0.0;               // the boss's fight
        double PackSec = 0.0;           // what is left of the fight beside him, without the pack the route carries into him
    };

    /// The most mana a healer has fallen by a second between a boss's first strike and any later moment of it, by \a loadPctS: a boss below
    /// BOSS_LOAD_PCT_S is healed on the mana that comes back meanwhile, each percent above it costs BOSS_LOAD_MANA_PCT_S more.
    constexpr double BOSS_MANA_PCT_S = 0.10;
    constexpr double BOSS_LOAD_PCT_S = 6.8;
    constexpr double BOSS_LOAD_MANA_PCT_S = 0.07;
    constexpr double BossManaPctS(double loadPctS)
    {
        return BOSS_MANA_PCT_S + std::max(0.0, loadPctS - BOSS_LOAD_PCT_S) * BOSS_LOAD_MANA_PCT_S;
    }

    /// The mana a healer begins a boss with beside the last creatures of a fight: what the boss's fight and the rest of theirs are expected
    /// to cost over HEALER_RESERVE_PCT. A pack carried into the boss is not asked for: it costs the healer the same mana before him. Never more
    /// than BOSS_HEALER_MANA_PCT, which also stands where the demand is not known: a healer in a fight gains little above it, and its `ready`
    /// line is for one that can sit down to drink.
    constexpr float BOSS_HEALER_MANA_PCT = 85.0f;
    constexpr float BossManaNeed(BossDemand const& demand)
    {
        if (demand.LoadPctS <= 0.0 || demand.Sec <= 0.0)
            return BOSS_HEALER_MANA_PCT;
        double const need = double(HEALER_RESERVE_PCT) + BossManaPctS(demand.LoadPctS) * demand.Sec
            + double(HEALER_FIGHT_MANA_PCT_S) * std::max(0.0, demand.PackSec);
        return std::min(BOSS_HEALER_MANA_PCT, float(need));
    }
    constexpr bool HealerTakesBoss(float manaPct, BossDemand const& demand) { return manaPct >= BossManaNeed(demand); }

    /// Whether \a brought creatures may join a fight with \a living ones. A creature strikes as hard with
    /// little health as with all of it, so each counts whole. Up to this many the projection judges the fight as it judges a gather
    /// of that size with nothing beside it; more were not fought.
    constexpr std::size_t OVERLAP_MAX_CREATURES = 22;
    constexpr bool OverlapSizeHolds(std::size_t living, std::size_t brought)
    {
        return living + brought <= OVERLAP_MAX_CREATURES;
    }

    /// A creature the party fights as its puller asks for the next pull: the second of its death in the projection of that fight with the pull brought
    /// to it (infinite: it outlives that), and the damage a second it deals.
    struct Fought
    {
        double DeathSec = std::numeric_limits<double>::infinity();
        double Deals = 0.0;
    };

    /// The second by which the creatures of \a fought are dead that deal FOUGHT_SHARE of their damage: one that has more health than the others
    /// does not stand for them.
    constexpr double FOUGHT_SHARE = 0.75;
    inline double FoughtSec(std::vector<Fought> fought)
    {
        std::sort(fought.begin(), fought.end(), [](Fought const& a, Fought const& b) { return a.DeathSec < b.DeathSec; });
        double all = 0.0, dead = 0.0;
        for (Fought const& creature : fought)
            all += creature.Deals;
        for (Fought const& creature : fought)
            if ((dead += creature.Deals) >= FOUGHT_SHARE * all - 1e-6)
                return creature.DeathSec;
        return 0.0;
    }

    /// Whether the creatures a puller fights are nearly dead as it leaves them for a pull \a yd away that it reaches at \a arriveSec: at \a foughtSec
    /// (`FoughtSec`) they are dead, within OVERLAP_LEFT_SEC of its arrival, as those the reference tanks take along to a far pull are. The party goes with
    /// the puller and strikes them little until the next stand (`BotGatherProjection::BesidePace`): what is not dead by then lives on for the whole draw.
    /// A pull up to OVERLAP_NEAR_YD away takes the party from nobody and only adds its creatures: twice as long is left to them.
    constexpr double OVERLAP_LEFT_SEC = 5.0;
    constexpr float OVERLAP_NEAR_YD = 40.0f;
    constexpr std::size_t FOUGHT_FEW = 2;
    constexpr bool FewFought(std::size_t living) { return living <= FOUGHT_FEW; }
    constexpr bool NearlyDead(double foughtSec, double arriveSec, float yd)
    {
        return foughtSec - arriveSec <= (yd <= OVERLAP_NEAR_YD ? 2.0 : 1.0) * OVERLAP_LEFT_SEC;
    }

    /// Whether the puller leaves \a living creatures: they are `NearlyDead`, or no more than FOUGHT_FEW. So few keep no reference tank,
    /// whatever their health: the chance of a death alone decides about those (`BotGatherCapacity::Choose`).
    constexpr bool FoughtHolds(double foughtSec, std::size_t living, double arriveSec, float yd)
    {
        return FewFought(living) || NearlyDead(foughtSec, arriveSec, yd);
    }

    /// Whether a pull past the limit of the chance of a death is weighed by the seconds it saves (`BotGatherProjection::WorthTogether`): beside
    /// creatures that are \a nearlyDead, and beside so few that they keep no puller, however long they live in the joined fight.
    constexpr bool WeighsPastLimit(std::size_t living, bool nearlyDead) { return nearlyDead || FewFought(living); }

    /// The same for a next pack that is \a carried into its boss: the creatures fought go there with it and die beside the boss, so neither their
    /// health nor the seconds a wait for their end would take speak against it.
    constexpr bool LeavesFought(bool carried, double foughtSec, std::size_t living, double arriveSec, float yd)
    {
        return carried || FoughtHolds(foughtSec, living, arriveSec, yd);
    }

    /// Whether the puller fetches a pull to a fight that is far from over: it is at the pull at \a arriveSec, within OVERLAP_LEFT_SEC, so the party
    /// strikes on where it stands and the creatures fought run after the puller and back. The one fight \a passes the limit of the chance of a death with
    /// all of them alive, and \a savedSec, what it saves over two, is worth the way.
    constexpr double FETCH_SAVES_SEC = 10.0;
    constexpr bool FetchedToFight(bool passes, double arriveSec, double savedSec)
    {
        return passes && arriveSec <= OVERLAP_LEFT_SEC && savedSec >= FETCH_SAVES_SEC;
    }

    /// Whether a pull may wait for the end of the \a living creatures' fight while the key can spare the seconds. Not for a few, and not for ones that are
    /// \a nearlyDead when it \a passes the chance of a death beside them: they are dead before the pull stands, and the wait buys nothing.
    constexpr bool MayEndFirst(std::size_t living, bool nearlyDead, bool passes) { return !FewFought(living) && !(nearlyDead && passes); }

    /// Whether a gather of \a taken creatures, beside \a fightingHealth of whole creatures still fought, stays within the
    /// run's bound of \a maxCreatures (0: no bound).
    constexpr bool GatherSizeHolds(float fightingHealth, std::size_t taken, uint32 maxCreatures)
    {
        return !maxCreatures || fightingHealth + float(taken) <= float(maxCreatures);
    }

    /// Whether a gather is ordered whole, whatever its projection says: the route is \a given to the party (the route a reference log's party of the
    /// same specializations played), so its gathers are the log's. The projection plans the defensives, the healing and the haste for it. Only a party
    /// that is not complete as the gather starts, a member dead or away (\a present of \a members), takes what the projection says it lives through.
    constexpr bool GivenGatherWhole(bool given, std::size_t members, std::size_t present) { return given && present >= members; }

    /// How much of a gather is taken. `Steps`: pack by pack, as far as the projection says the party lives through. `Whole`: all of it (`GivenGatherWhole`),
    /// as the pull begins (\a begins) or with nothing fought beside it (\a fights false). `WholeOrNone`: all of it if the projection takes that beside
    /// the fight that runs, else nothing. A part taken along with a fight's last creatures leaves the rest to be fought alone later, which
    /// costs the party more seconds than the end of that fight.
    enum class GatherTake : uint8 { Steps, Whole, WholeOrNone };
    constexpr GatherTake GatherTakeOf(bool givenWhole, bool fights, bool begins)
    {
        return !givenWhole ? GatherTake::Steps : !fights || begins ? GatherTake::Whole : GatherTake::WholeOrNone;
    }

    /// How a fight the puller left for the next pull goes on: \a committed, that pull is opened; \a drawing, its walk or gather
    /// still runs; \a fights, a creature of it fights the party. The two packs are one fight from then on. Without a pull
    /// after \a pickMs, or \a maxMs after the puller left, the creatures left are the party's fight again. The choice of a \a boss does not
    /// run out with \a pickMs: it ends at a health \a limit (`BossLimit`), or once the walk to the boss ended without its fight.
    enum class Overlap : uint8 { Goes, Joined, NoPull, Long };
    constexpr Overlap OverlapOf(bool committed, bool drawing, bool fights, bool boss, bool limit, uint32 sinceMs, uint32 pickMs, uint32 maxMs)
    {
        if (committed && !drawing && fights)
            return Overlap::Joined;
        if (boss ? !drawing && (committed || limit) : !committed && sinceMs >= pickMs)
            return Overlap::NoPull;
        return sinceMs >= maxMs ? Overlap::Long : Overlap::Goes;
    }

    /// The next route pull, for `ComesBeside`.
    struct NextPull
    {
        bool Living = false;            // a creature of it is left to pull
        bool Carried = false;           // it is carried into a boss that cannot be pulled yet
        bool Boss = false;              // a boss comes with it
        bool BossHolds = false;         // the boss can be pulled now and the tank holds it with the creatures it fights
        float Yd = 0.0f;                // from the puller to its nearest creature
        bool PatrolMeets = false;       // a patrol the route leaves out meets the party on the way
        bool LustAlone = false;         // the route keeps a lust for its one creature (`KeepsLustAlone`)
    };
    /// Whether the route's pull of \a spawns creatures is one creature the guide keeps a lust for (\a lust): it is fought like a boss, at
    /// its own place and by the whole party. Brought to a fight it stays where it casts from, and the party stands between the two.
    constexpr bool KeepsLustAlone(std::size_t spawns, bool lust) { return spawns == 1 && lust; }

    /// Whether the next route pull may be brought to a fight, within \a maxYd: not one with a boss the tank does not hold beside the
    /// fight, one carried into a boss that cannot be pulled yet, one with nothing left, one the route keeps a lust for alone, or one a patrol meets on the way (the patrol walks on, and the pull is asked again).
    /// One that may not come is waited for: no later pull is brought before it.
    constexpr bool ComesBeside(NextPull const& next, float maxYd)
    {
        return next.Living && !next.Carried && (!next.Boss || next.BossHolds) && !next.PatrolMeets && !next.LustAlone && next.Yd <= maxYd;
    }

    /// Whether a pull is near enough to be brought to a fight of \a living creatures over the puller's own way of \a wayYd (0: none known),
    /// within \a maxYd. A long way leaves the party to its fight without the tank: with few creatures left they come along with it.
    constexpr bool FetchHolds(float wayYd, float maxYd, std::size_t living)
    {
        return wayYd <= maxYd || FewFought(living);
    }

    /// A waiting creature, for `ComesWith`. \a Formation: its creature group, 0 for none.
    struct Waiting
    {
        float X = 0.0f;
        float Y = 0.0f;
        std::uintptr_t Formation = 0;
    };
    /// The creatures of \a waiting a pull of \a seed brings, by index, the seed first: each within \a linkYd of one that comes, or
    /// of its formation.
    inline std::vector<std::size_t> ComesWith(std::vector<Waiting> const& waiting, std::size_t seed, float linkYd)
    {
        std::vector<std::size_t> pack;
        if (seed >= waiting.size())
            return pack;
        std::vector<bool> in(waiting.size());
        pack.push_back(seed);
        in[seed] = true;
        for (std::size_t i = 0; i < pack.size(); ++i)
        {
            Waiting const& from = waiting[pack[i]];
            for (std::size_t k = 0; k < waiting.size(); ++k)
                if (!in[k] && (std::hypot(waiting[k].X - from.X, waiting[k].Y - from.Y) <= linkYd
                    || (from.Formation && waiting[k].Formation == from.Formation)))
                {
                    in[k] = true;
                    pack.push_back(k);
                }
        }
        return pack;
    }

    /// The \a fight the puller leaves with the riders of its creatures (\a ridersOf): a rider nobody can strike dies with its mount, and
    /// counted as a creature of its own it keeps the pack and the members' fight open until then.
    template <class Fight, class RidersOf>
    Fight WithRiders(Fight const& fight, RidersOf&& ridersOf)
    {
        Fight all = fight;
        for (auto const& guid : fight)
            for (auto const& rider : ridersOf(guid))
                all.insert(rider);
        return all;
    }

    /// The creatures of \a pack that are no part of \a fight: as the puller leaves that fight for the next pull they are let go, and the
    /// commit of the pull they stand in takes them. Kept, they would hold the pack open and the puller would pick nothing.
    template <class Pack, class Fight>
    std::vector<typename Pack::value_type> LetGoWith(Pack const& pack, Fight const& fight)
    {
        std::vector<typename Pack::value_type> waits;
        for (auto const& guid : pack)
            if (!fight.count(guid))
                waits.push_back(guid);
        return waits;
    }

    /// The creatures of the fight before that join \a pack, which is one fight with them from then on: those that \a lives and
    /// are not in it yet.
    template <class Pack, class Before, class Lives>
    auto JoinsPack(Pack const& pack, Before const& before, Lives&& lives)
    {
        std::vector<typename Pack::value_type> joins;
        for (auto const& guid : before)
            if (lives(guid) && std::find(pack.begin(), pack.end(), guid) == pack.end())
                joins.push_back(guid);
        return joins;
    }

    /// A member this close to the puller (between their bodies) is with it whether or not the two see each other: standing on
    /// an object the puller stands in, its eyes are cut off by that object only.
    inline constexpr float BESIDE_YARDS = 2.0f;
    constexpr bool WithPuller(float yd, float radius, bool sees)
    {
        return yd <= radius && (sees || yd <= BESIDE_YARDS);
    }

    /// The walk goes on without a member this near the puller that lasting ground keeps from its follow stop (\a waitsAtGround): the stop
    /// goes with the puller, out of the ground, and the member follows. Waited for, both stand until the ground is gone.
    inline constexpr float FROM_GROUND_YARDS = 25.0f;
    constexpr bool WalksFromGround(bool waitsAtGround, bool sees, float yd)
    {
        return waitsAtGround && sees && yd <= FROM_GROUND_YARDS;
    }

    /// A creature's health loss a second, smoothed over the samples of the last seconds: \a rate after a sample of
    /// \a lost health in \a ms.
    constexpr double SmoothedRate(double rate, bool first, double lost, uint32 ms)
    {
        double const now = ms ? lost * 1000.0 / ms : 0.0;
        return first ? now : rate * 0.7 + now * 0.3;
    }

    /// A raid's healers cover one another: the raid waits only while more than half of them are not ready, a party for each.
    constexpr bool HealersKeepWaiting(bool raid, std::size_t waiting, std::size_t healers)
    {
        return waiting && (!raid || waiting * 2 > healers);
    }

    /// A hold the run stopped asking for longer than \a gapMs (it walked on, fought, left the question) is over: the next ask
    /// is a new hold with a fresh bound.
    constexpr bool HoldLapsed(bool holding, uint32 sinceAskedMs, uint32 gapMs)
    {
        return holding && sinceAskedMs > gapMs;
    }

    /// The gather hold's bound: \a configuredMs (0: none), at most \a shelterMs for a walk hold between shelters.
    constexpr uint32 GatherBoundMs(uint32 configuredMs, bool shelterWalk, uint32 shelterMs)
    {
        return shelterWalk && configuredMs > shelterMs ? shelterMs : configuredMs;
    }

    /// A `use` link hold past its bound goes on while \a walking members still come, up to \a maxMs.
    constexpr bool LinkHoldExtends(uint32 walking, uint32 heldMs, uint32 maxMs)
    {
        return walking && heldMs < maxMs;
    }

    /// The human leash's end: it holds for \a waitMs (0: for ever), then announces the give-up and its grace; a move in the
    /// grace voids it (a fresh wait), and a grace of \a graceMs without one leaves the run.
    enum class LeashStep : uint8 { Hold, Announce, Void, Leave };
    constexpr LeashStep LeashStepOf(uint32 waitMs, uint32 heldMs, bool announced, bool moved, uint32 graceMs, uint32 graceHeldMs)
    {
        if (!waitMs || heldMs < waitMs)
            return LeashStep::Hold;
        if (!announced)
            return LeashStep::Announce;
        if (moved)
            return LeashStep::Void;
        return !graceMs || graceHeldMs >= graceMs ? LeashStep::Leave : LeashStep::Hold;
    }

    /// A member's take from a party object: it walks to the object (dropped after \a walkMs), and once it \a used it,
    /// waits up to \a waitMs for the item's \a count to pass \a baseline. \a stepMs is the time since the walk began, or
    /// since the use.
    enum class TakeStep : uint8 { Walk, WalkTimedOut, Wait, Took, NoItem };
    constexpr TakeStep TakeStepOf(bool used, uint32 stepMs, uint32 count, uint32 baseline, uint32 walkMs, uint32 waitMs)
    {
        if (!used)
            return stepMs >= walkMs ? TakeStep::WalkTimedOut : TakeStep::Walk;
        if (count > baseline)
            return TakeStep::Took;
        return stepMs >= waitMs ? TakeStep::NoItem : TakeStep::Wait;
    }

    /// A healer below its ready line regains no mana in a hold: mana is its shortfall (health is the lower one only
    /// when it heals itself), it is not drinking and it carries no drink.
    constexpr bool HealerRegainsNoMana(float manaPct, float healthPct, bool drinking, uint32 drinksCarried)
    {
        return manaPct <= healthPct && !drinking && drinksCarried == 0;
    }

    /// Before the keystone goes in, a healer is waited for while it drinks to full, or while it is below its ready
    /// line for mana (not health, which it heals itself) with a drink to drink.
    constexpr bool KeystoneWaitsForDrink(bool drinking, float manaPct, float healthPct, bool ready, uint32 drinksCarried)
    {
        return manaPct < 100.0f && (drinking || (!ready && drinksCarried > 0 && manaPct <= healthPct));
    }

    /// What a party member still lacks before the keystone goes in, in the order a player party prepares: the party
    /// buffs the group can give, then the buffs of the consumables it carries (a dish eaten to its Well Fed tick), then
    /// full health and mana. The party moves to the ready check at `Ready` for every member.
    enum class KeystonePrep : uint8 { Buffs = 0, Consumables = 1, Resources = 2, Ready = 3 };

    /// Health and mana at or above this percent count as full.
    constexpr float KEYSTONE_FULL_PCT = 99.0f;

    /// A member's stage: \a buffsMissing party buffs it lacks that a member can cast, \a consumablesMissing carried
    /// consumables whose buff it lacks, \a eating a dish's eating aura before its Well Fed tick, \a manaPct 100 for a
    /// member without mana.
    constexpr KeystonePrep KeystonePrepStage(uint32 buffsMissing, uint32 consumablesMissing, bool eating, float healthPct, float manaPct)
    {
        if (buffsMissing)
            return KeystonePrep::Buffs;
        if (consumablesMissing || eating)
            return KeystonePrep::Consumables;
        if (healthPct < KEYSTONE_FULL_PCT || manaPct < KEYSTONE_FULL_PCT)
            return KeystonePrep::Resources;
        return KeystonePrep::Ready;
    }

    constexpr char const* KeystonePrepName(KeystonePrep stage)
    {
        switch (stage)
        {
            case KeystonePrep::Buffs:       return "buffs";
            case KeystonePrep::Consumables: return "consumables";
            case KeystonePrep::Resources:   return "resources";
            default:                        return "ready";
        }
    }

    /// A member uses its consumables only once the whole party stands at \a partyStage `Consumables` or later: a dish
    /// eaten before the buffs are out is stood up by the buff casts.
    constexpr bool KeystoneConsumablesOpen(KeystonePrep partyStage)
    {
        return partyStage >= KeystonePrep::Consumables;
    }

    /// What a gathered member at the resources stage tops up from its bags: mana first (a member with mana below full,
    /// not drinking, carrying a drink), else health (below full, not eating, carrying food).
    enum class KeystoneTopUp : uint8 { None, Drink, Eat };
    constexpr KeystoneTopUp KeystoneTopUpOf(bool hasMana, float manaPct, bool drinking, uint32 drinks, float healthPct, bool eating,
        uint32 foods)
    {
        if (hasMana && manaPct < KEYSTONE_FULL_PCT && !drinking && drinks)
            return KeystoneTopUp::Drink;
        if (healthPct < KEYSTONE_FULL_PCT && !eating && foods)
            return KeystoneTopUp::Eat;
        return KeystoneTopUp::None;
    }

    /// A guide boon's user: a member that meets the use now (\a meets) beats one that must take the boon's form first, and
    /// among equals the nearer to the spawn. Whether the candidate at \a yd replaces the user picked so far (none:
    /// \a haveUser false).
    constexpr bool BoonUserBetter(bool meets, float yd, bool haveUser, bool userMeets, float userYd)
    {
        return !haveUser || (meets && !userMeets) || (meets == userMeets && yd < userYd);
    }

    /// Whether a boon's user goes to the spawn now: the puller stands by it (\a arriveYd), or its walk there takes no longer than
    /// the user's walk, form and cast (\a useMs), so the cast ends as the party arrives.
    constexpr bool BoonUserLeaves(float pullerYd, float userYd, uint32 useMs, float yardsPerSec, float arriveYd)
    {
        return pullerYd <= arriveYd || pullerYd <= userYd + yardsPerSec * float(useMs) / 1000.0f;
    }

    /// Whether a chained gather's party stand is the place of its boon: at the pack's collapse (\a standFormed), once the
    /// members' wait point is within \a waitBoundYd of the stand, or as soon as the user's walk to a spawn beside the stand
    /// is clear (\a walkClear: what stood by it fights the puller), so its cast ends before the pack is there.
    constexpr bool BoonStandLatches(bool standFormed, float waitYd, float waitBoundYd, bool walkClear)
    {
        return standFormed || waitYd <= waitBoundYd || walkClear;
    }

    /// The place a boon is used from during a chained gather.
    enum class BoonAnchor
    {
        None,
        Stand,      // the party stand
        Wait,       // the members' wait point on the way there
    };

    /// The gather's place the boon's spawn stands beside: the stand (\a standYd) before the members' wait point (\a waitYd), within
    /// \a boundYd.
    constexpr BoonAnchor BoonAnchorOf(float standYd, float waitYd, float boundYd)
    {
        return standYd <= boundYd ? BoonAnchor::Stand : waitYd <= boundYd ? BoonAnchor::Wait : BoonAnchor::None;
    }

    /// The uses of one boon spawn a chained gather's stand orders before the pack is there.
    inline constexpr uint32 STAND_BOON_TRIES = 3;

    /// Whether a member uses the boon of a gather's stand while the party fights there: no creature attacks it (\a attacked), and its walk of
    /// \a yd there and back with the cast costs less than the boon gives the party.
    constexpr bool StandBoonInFight(float yd, bool attacked)
    {
        constexpr float WalkYd = 30.0f;
        return !attacked && yd <= WalkYd;
    }

    /// Whether the open use of a gather's stand ends without its cast: the party's fight at the stand has begun (\a standFormed),
    /// the use has not (\a fired), and its user does not go on with it in the fight (\a inFight, `StandBoonInFight`).
    constexpr bool StandBoonEnds(bool atStand, bool standFormed, bool fired, bool inFight)
    {
        return atStand && standFormed && !fired && !inFight;
    }

    /// What a boon's user does about the next hit on it, \a hitMs from now (negative: none is projected), when the use's cast begins in
    /// \a startMs and takes \a castMs; the hit breaks it. A hit that lands within \a standMs is waited for at the spawn (\a startMs 0).
    enum class BoonCast : uint8 { Go, Stand, Fight };
    constexpr BoonCast BoonCastOf(int32 hitMs, uint32 startMs, uint32 castMs, uint32 standMs)
    {
        constexpr uint32 SlackMs = 250;
        if (hitMs < 0 || uint32(hitMs) > startMs + castMs + SlackMs || uint32(hitMs) + SlackMs < startMs)
            return BoonCast::Go;
        return !startMs && uint32(hitMs) <= standMs ? BoonCast::Stand : BoonCast::Fight;
    }

    /// Whether a party's wait for one member far behind is over: all its waits (the walk's, the pull's, a passage's) share one bound, and
    /// \a heldMs of \a boundMs (0: none) are spent. The party goes on and the member catches up on foot.
    constexpr bool FarWaitSpent(uint32 heldMs, uint32 boundMs)
    {
        return boundMs && heldMs >= boundMs;
    }
    /// Whether the walk and the pull go on without the one member far behind: a damage dealer (\a dealer) that runs to the party over
    /// open ground (\a needsLink: a navigation link lies between) and is there about as the next pull stands (\a comesMs, in a straight
    /// line). The tank and a healer are needed for every pull, and two members behind (\a farMembers) are too many to miss.
    constexpr uint32 PULLS_WITHOUT_MS = 35000;
    constexpr bool PullsWithout(bool dealer, uint32 farMembers, bool needsLink, uint32 comesMs)
    {
        return dealer && farMembers == 1 && !needsLink && comesMs <= PULLS_WITHOUT_MS;
    }
    /// Whether a member behind is one the puller goes on without holding: a damage dealer (\a dealer) that fights (\a fights) only what is
    /// left of the fight the puller walks away from (\a leaves; \a besides: it fights something else too), no farther than FINISHES_YD.
    /// It kills what is left and follows; holding for it keeps the puller standing in the fight it left. The healer is waited for.
    constexpr float FINISHES_YD = 40.0f;
    constexpr bool FinishesLeftover(bool leaves, bool dealer, bool fights, bool besides, float yd)
    {
        return leaves && dealer && fights && !besides && yd <= FINISHES_YD;
    }
    /// A member farther than this from the anchor is far behind.
    inline constexpr float FAR_BEHIND_YD = 60.0f;

    /// Whether a boon's use of \a castMs, begun \a sinceMs ago, was broken: its user no longer casts (\a casting) well before the
    /// cast's end.
    constexpr bool BoonUseBroken(uint32 sinceMs, uint32 castMs, bool casting)
    {
        constexpr uint32 SlackMs = 500;
        return !casting && sinceMs + SlackMs < castMs;
    }

    /// Whether one member fetches a guide boon alone while the puller goes on with the run's route: the run follows a route and
    /// a member other than the puller can use the boon (\a haveFetcher). The puller of a route walks to no boon, however near.
    constexpr bool BoonFetchedAlone(bool onRoute, bool haveFetcher) { return onRoute && haveFetcher; }

    /// Whether a run on a route (\a onRoute) leaves a boon \a yd from its puller: no other member can fetch it (\a haveFetcher) and it is more than
    /// \a nearYd off. The whole party would walk there and back for it; it is used where the route passes it.
    constexpr bool BoonLeftOnRoute(bool onRoute, bool haveFetcher, float yd, float nearYd) { return onRoute && !haveFetcher && yd > nearYd; }

    /// A spawn farther than this from the puller is fetched by a member other than the puller and the healer; a member away
    /// is back once it stands this close to the puller, and is waited for again this long after its order at the latest.
    inline constexpr float FETCH_YARDS = 40.0f;

    /// Whether the puller of a keystone party goes on with its farthest member \a behindYd back: that one closes up while the puller walks the
    /// \a aheadYd to its pull. Up to FAR_BEHIND_YD; negative \a aheadYd: a walk with no pull at its end yet.
    constexpr bool GoesOnAhead(bool keystone, float behindYd, float aheadYd)
    {
        return keystone && behindYd <= FAR_BEHIND_YD && (aheadYd < 0.0f || behindYd <= aheadYd);
    }
    inline constexpr uint32 FETCH_RETURN_MS = 90000;
    /// A boon farther than this from the member that would fetch it is left: the party goes on meanwhile and fights its next gather
    /// without that member for the walk there and back, which costs more than the boon's aura gives.
    inline constexpr float FETCH_MAX_YARDS = 100.0f;
    constexpr bool BoonWorthFetch(float yd) { return yd <= FETCH_MAX_YARDS; }
    /// Whether the member that would fetch it, \a yd away, is at the next gather, \a onYd from the boon, when that stands in \a gatherInSec
    /// (negative: none is ahead): a dealer that is not costs the party the stand's strikes.
    inline constexpr float FETCH_USE_SEC = 5.0f;
    constexpr bool BoonBackForGather(float yd, float onYd, float runYdS, double gatherInSec)
    {
        return gatherInSec < 0.0 || runYdS <= 0.0f || double((yd + onYd) / runYdS + FETCH_USE_SEC) <= gatherInSec;
    }

    /// Whether a member uses a guide boon while the puller draws the gather to its stand: the run follows a route (\a onRoute), the puller
    /// gathers and has no stand yet (\a draws), nothing attacks the member (\a attacked), and the spawn is within `PASS_WAY_YARDS` of it
    /// (\a yd). The puller circles as it draws, so the way on from the spawn is not measured to it: the member is back before the stand.
    /// Once a use of the spawn came to nothing (\a missed) only a member within `PASS_YARDS` tries again: another walk there ends in the stand.
    inline constexpr float PASS_YARDS = 5.0f;
    inline constexpr float PASS_WAY_YARDS = 15.0f;
    /// Whether a member's way of \a yd to a boon is one it takes while the tank draws or the party fights (\a busy): only a spawn it passes.
    /// A longer walk leaves it out of the healer's reach, and the fight without it.
    constexpr bool BoonWayOpen(bool busy, float yd) { return !busy || yd <= PASS_WAY_YARDS; }
    /// Whether a member that set out alone for a boon between two pulls (\a fetch) goes on as the puller begins the next gather: while that is drawn
    /// (\a draws), has no stand yet (\a stands), and nothing attacks the member (\a attacked).
    constexpr bool FetchGoesOn(bool fetch, bool draws, bool stands, bool attacked) { return fetch && draws && !stands && !attacked; }
    constexpr bool BoonOnTheWay(bool onRoute, bool draws, float yd, bool attacked, bool missed)
    {
        return onRoute && draws && !attacked && yd <= (missed ? PASS_YARDS : PASS_WAY_YARDS);
    }

    /// Whether a member goes by a boon on its way to where the gather that the puller draws stands: it walks \a yd to the spawn, uses it in
    /// \a useSec and walks \a onYd on, where \a directYd lead straight there. The party misses it for the difference at most. A party aura of
    /// several minutes gives more than one member's strikes for `BOON_DETOUR_SEC`; a longer way costs it a good part of the gather.
    inline constexpr float BOON_DETOUR_SEC = 35.0f;
    constexpr bool BoonDetourPays(float yd, float onYd, float directYd, float runYdS, float useSec)
    {
        return runYdS > 0.0f && (yd + onYd - directYd) / runYdS + useSec <= BOON_DETOUR_SEC;
    }

    /// Whether a use on the way is given up, \a sinceMs after its order: the cast has not begun and the member is attacked or the party's stand has formed (\a called), or
    /// the walk (\a walkMs) and `PASS_MS` for the ground or a hit waited for have passed.
    inline constexpr uint32 PASS_MS = 6000;
    constexpr bool PassingBoonEnds(bool passing, bool fired, bool called, uint32 sinceMs, uint32 walkMs)
    {
        return passing && !fired && (called || sinceMs >= PASS_MS + walkMs);
    }

    /// Whether a speed ability is kept on the way to a boon (\a yd left): the walk after the use (\a onYd) is the longer one, and its
    /// cooldown (\a cooldownMs) is not over when that walk begins, \a useMs of the use's cast included.
    constexpr bool SpeedKeptForWayOn(float yd, float onYd, float runYdS, uint32 useMs, uint32 cooldownMs)
    {
        return onYd > yd && runYdS > 0.0f && float(cooldownMs) > yd / runYdS * 1000.0f + float(useMs);
    }

    /// Whether the party still leaves the member that fetched a boon or used a gate's spawn out of its gather: while its order is open
    /// (\a fetching), then until it is back within \a backYd of the puller or \a returnMs have passed since the order closed.
    constexpr bool FetcherAway(bool fetching, float yd, float backYd, uint32 closedMs, uint32 returnMs)
    {
        return fetching || (yd > backYd && closedMs < returnMs);
    }

    /// Whether a party waits with its next pull for a member away on an errand: in a keyed run (\a keyed) before the pull (\a pulls), not on the
    /// walk to it, while the member is farther than \a besideYd from the puller (\a yd). A damage dealer that is \a ahead of the puller, its errand
    /// lying toward the pull, is not waited for: the party comes to it, and it would run back only to go the same way again.
    constexpr bool PullWaitsForFetcher(bool keyed, bool pulls, float yd, float besideYd, bool ahead) { return keyed && pulls && yd > besideYd && !ahead; }
    /// Whether a member is ahead of the puller on the way to the next pull: a damage dealer (\a dealer) out of combat no farther from it (\a yd) than the
    /// puller (\a pullerYd), that keeps \a clearYd from the creatures there at least.
    constexpr bool AheadToPull(bool dealer, bool fights, float yd, float pullerYd, float clearYd)
    {
        return dealer && !fights && yd <= pullerYd && yd >= clearYd;
    }

    /// Whether a pack is drawn without a member away: a damage dealer (\a dealer) out of combat, away for the gate of the boss the pack is
    /// carried into (\a intoGate: it is brought to where the gathered is spent, the member's own way) or for the party's boon (\a forBoon: it is
    /// there about as the gather stands). The pack is projected without it (`BotGatherCapacity`).
    constexpr bool DrawnWithoutFetcher(bool dealer, bool fights, bool intoGate, bool forBoon) { return dealer && !fights && (intoGate || forBoon); }

    /// Whether a puller has walked past the waypoint before the next one: it stands no farther from the next waypoint, as
    /// the crow flies (\a yd) and by its walked path (\a pathYd), than the leg between the two is long (\a legYd; the path
    /// may bend by a quarter of it).
    constexpr bool WaypointBehind(float yd, float pathYd, float legYd)
    {
        return yd <= legYd && pathYd <= legYd * 1.25f;
    }

    /// Whether a walk tick asks which waypoints lie behind the puller: the path's first tick (\a opened: the pulls before it
    /// took the puller along the path without walking it) and the first one after a fight or a hold (\a gap).
    constexpr bool AsksWaypointBehind(bool opened, bool gap)
    {
        return opened || gap;
    }

    /// The drinks a member that drinks is stocked with at a run's start: none while it carries \a low or more,
    /// else up to \a stack.
    constexpr uint32 DrinksToSupply(uint32 carried, uint32 low, uint32 stack)
    {
        return carried >= low || carried >= stack ? 0 : stack - carried;
    }
}

#endif
