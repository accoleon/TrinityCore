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

#include "tc_catch2.h"

#include "BotPullJail.h"

using namespace BotPullJail;

namespace
{
    /// The puller 50 yd from a jailer's pack, its three damage dealers 60 yd behind it.
    View Ahead()
    {
        View view;
        view.LegJails = true;
        view.LegYd = 50.0f;
        view.Dealers = 3;
        return view;
    }
}

TEST_CASE("BotPullJail: a leg without a jailer has no wait", "[bots][pulljail]")
{
    View view = Ahead();
    view.LegJails = false;
    view.LegYd = 20.0f;
    view.HazardMeets = true;
    CHECK(Decide(view) == Wait::None);
}

TEST_CASE("BotPullJail: the puller walks up to the jailer's pack and waits there for two damage dealers", "[bots][pulljail]")
{
    View view = Ahead();
    CHECK(Decide(view) == Wait::None);
    CHECK_FALSE(Settles(view));
    view.LegYd = HOLD_YD;
    CHECK(Decide(view) == Wait::Party);
    view.Near = 1;
    CHECK(Decide(view) == Wait::Party);
    view.Near = 2;
    CHECK(Decide(view) == Wait::None);
    CHECK(Settles(view));
    view.Near = 0;
    view.LegYd = HOLD_YD + 5.0f;            // the jailer's patrol walks off a little
    CHECK(Decide(view) == Wait::None);
    view.Waiting = true;
    CHECK(Decide(view) == Wait::Party);
    view.LegYd = HOLD_YD;
    view.PartyMs = PARTY_MS;
    CHECK(Decide(view) == Wait::None);
}

TEST_CASE("BotPullJail: fewer than two living damage dealers are waited for as far as there are any", "[bots][pulljail]")
{
    View view = Ahead();
    view.LegYd = 30.0f;
    view.Dealers = 1;
    CHECK(Decide(view) == Wait::Party);
    view.Near = 1;
    CHECK(Decide(view) == Wait::None);
    view.Dealers = view.Near = 0;
    CHECK(Decide(view) == Wait::None);
}

TEST_CASE("BotPullJail: an instance hazard on the way holds the leg at any distance, within the gather's bound", "[bots][pulljail]")
{
    View view = Ahead();
    view.Near = 3;
    view.HazardMeets = true;
    CHECK(Decide(view) == Wait::Hazard);
    view.HeldMs = HELD_MAX_MS;
    CHECK(Decide(view) == Wait::None);
}

TEST_CASE("BotPullJail: once the jailer fights, a far creature is drawn only with the party close, else left", "[bots][pulljail]")
{
    View view;
    view.JailerFights = true;
    view.Dealers = 3;
    view.LegYd = DRAW_YD;
    CHECK(Decide(view) == Wait::None);
    view.LegYd = 36.0f;
    view.Near = 3;
    CHECK(Decide(view) == Wait::Party);
    view.Close = 2;
    CHECK(Decide(view) == Wait::None);
    view.Close = 0;
    view.PartyMs = FOLLOW_MS;
    CHECK(Decide(view) == Wait::Leave);
}

TEST_CASE("BotPullJail: once the jailer fights, a creature beyond a short walk is left at once", "[bots][pulljail]")
{
    View view;
    view.JailerFights = true;
    view.Dealers = view.Near = view.Close = 3;
    view.LegYd = WALK_ON_YD;
    CHECK(Decide(view) == Wait::None);
    view.LegYd = 55.0f;
    CHECK(Decide(view) == Wait::Leave);
}

namespace
{
    /// A jailer fights and a pull 105 yd away is asked for beside it, the damage dealers close.
    View Beside()
    {
        View view;
        view.JailerFights = view.Beside = true;
        view.Dealers = view.Near = view.Close = 3;
        view.LegYd = 105.0f;
        view.PrisonMs = 12000;
        return view;
    }
}

TEST_CASE("BotPullJail: a far pull is fetched beside the jailer's fight once no prison is there", "[bots][pulljail]")
{
    View view = Beside();
    CHECK(Decide(view) == Wait::None);
    CHECK_FALSE(Settles(view));             // it stops for a prison on the way
    view.Prisoned = true;
    CHECK(Decide(view) == Wait::Prison);
    view.Prisoned = false;
    view.PrisonMs = int32(PRISON_STAND_MS);
    CHECK(Decide(view) == Wait::Prison);
}

TEST_CASE("BotPullJail: a far pull is left when the next prison is not known, the hazard comes or the party is not close", "[bots][pulljail]")
{
    View view = Beside();
    view.PrisonMs = -1;
    CHECK(Decide(view) == Wait::Leave);
    view = Beside();
    view.HazardMeets = true;
    CHECK(Decide(view) == Wait::Leave);
    view = Beside();
    view.Close = 1;
    CHECK(Decide(view) == Wait::Party);
    view.PartyMs = FOLLOW_MS;
    CHECK(Decide(view) == Wait::Leave);
    view = Beside();
    view.Beside = false;                    // a boss is fetched
    CHECK(Decide(view) == Wait::Leave);
}

TEST_CASE("BotPullJail: on the way to a far pull the puller stands for each prison, no longer than its pause", "[bots][pulljail]")
{
    View view = Beside();
    view.UnderWay = true;
    view.LegYd = 60.0f;
    view.Close = 0;                         // behind it on the way: they close up as it stands
    CHECK(Decide(view) == Wait::None);
    view.PrisonMs = 2000;
    CHECK(Decide(view) == Wait::Prison);
    view.PrisonMs = 18000;
    view.Prisoned = true;
    CHECK(Decide(view) == Wait::Prison);
    view.StoodMs = PRISON_PAUSE_MS;
    CHECK(Decide(view) == Wait::None);
    view.StoodMs = 0;
    view.FoughtHeldMs = HELD_MAX_MS;
    CHECK(Decide(view) == Wait::None);
    view.FoughtHeldMs = 0;
    view.LegYd = DRAW_YD;                   // the creature is drawn from here
    CHECK(Decide(view) == Wait::None);
}

TEST_CASE("BotPullJail: the pause for a prison counts when it lands before the walk's end", "[bots][pulljail]")
{
    View view = Beside();
    CHECK(PauseMs(view) == PRISON_PAUSE_MS);        // 105 yd: 15 s
    view.PrisonMs = 16000;
    CHECK(PauseMs(view) == 0);
    view.PrisonMs = -1;
    CHECK(PauseMs(view) == PRISON_PAUSE_MS);
}

TEST_CASE("BotPullJail: a jailer left over from a fight walked on from does not hold the next pull", "[bots][pulljail]")
{
    CHECK_FALSE(Holds(false, false, false));
    CHECK(Holds(true, false, false));
    CHECK_FALSE(Holds(true, true, false));
    CHECK(Holds(true, true, true));

    // The next pack stands beyond the walk on, the prisons of the dying jailer are not known.
    View view;
    view.LegYd = 51.9f;
    view.Dealers = 3;
    view.Close = 3;
    view.JailerFights = Holds(true, false, false);
    CHECK(Decide(view) == Wait::Leave);
    view.JailerFights = Holds(true, true, false);
    CHECK(Decide(view) == Wait::None);
    // Under way to it the leg is kept when the fight behind is the party's again.
    view.JailerFights = true;
    view.UnderWay = true;
    CHECK(Decide(view) == Wait::None);
}

TEST_CASE("BotPullJail: the party gathers for a prison, not while a strike runs or comes first", "[bots][pulljail]")
{
    CHECK(Musters(5000, 13000, false));
    CHECK(Musters(0, 9000, false));
    CHECK(Musters(5000, -1, false));
    CHECK_FALSE(Musters(MUSTER_LEAD_MS + 1, 17000, false));
    CHECK_FALSE(Musters(-1, 8000, false));
    // The strike lands first, or is under way: the party leaves its area.
    CHECK_FALSE(Musters(5000, 4000, false));
    CHECK_FALSE(Musters(2000, 3000, true));
    CHECK_FALSE(Musters(18000, 3000, true));
}

TEST_CASE("BotPullJail: the way out of a strike begins while it leaves the time to walk", "[bots][pulljail]")
{
    // Ten yards are 1.4 s and one to spare.
    CHECK(LeavesNow(2400, 10000, 10.0f, 7.0f));
    CHECK_FALSE(LeavesNow(2600, 10000, 10.0f, 7.0f));
    CHECK(LeavesNow(12000, 2400, 10.0f, 7.0f));
}

TEST_CASE("BotPullJail: no next pull while a jailer fights, and a prison is struck during a draw", "[bots][pulljail]")
{
    CHECK_FALSE(DrawsNext(true));
    CHECK(DrawsNext(false));
    // One about to fall holds nobody.
    CHECK(BotPullJail::NearlyDead(4.0f));
    CHECK_FALSE(BotPullJail::NearlyDead(20.0f));

    // The prison lies too far from the gather's wait point for any other creature there.
    CHECK(StrikesInDraw(true, false));
    CHECK(StrikesInDraw(true, true));
    CHECK_FALSE(StrikesInDraw(false, false));
    CHECK(StrikesInDraw(false, true));
}

TEST_CASE("BotPullJail: what a gather waited before its first creature fought keeps no further leg from it", "[bots][pulljail]")
{
    CHECK(HeldFighting(true, 35200, 35200) == 0);
    CHECK(HeldFighting(true, 41000, 35200) == 5800);
    // Nothing fought yet, or no gather: every wait counts. A count started anew never falls below none.
    CHECK(HeldFighting(false, 35200, 0) == 35200);
    CHECK(HeldFighting(false, 4000, 35200) == 4000);
    CHECK(HeldFighting(true, 4000, 35200) == 0);

    View view = Beside();
    view.PrisonMs = 16000;
    view.Dealers = view.Near = view.Close = 3;
    view.HeldMs = HELD_MAX_MS + 200;
    CHECK(Decide(view) == Wait::None);
    // The bound still ends a wait that would last.
    view.FoughtHeldMs = HELD_MAX_MS;
    CHECK(Decide(view) == Wait::Leave);
    // The wait before the jailer's own leg counts all of them.
    View first = Ahead();
    first.HazardMeets = true;
    first.HeldMs = HELD_MAX_MS;
    CHECK(Decide(first) == Wait::None);
}
