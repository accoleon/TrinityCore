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

#include "BotChargePlan.h"
#include <algorithm>
#include <cmath>

using namespace BotChargePlan;

namespace
{
    ObjectGuid GuidOf(uint64 low)
    {
        ObjectGuid guid;
        guid.SetRawValue(1, low);
        return guid;
    }

    BotHazard::CreatureChargeRow const& Row()
    {
        static BotHazard::CreatureChargeRow const row = []
        {
            BotHazard::CreatureChargeRow r;
            r.InterceptRange = 3.5f;
            r.TargetReach = 4.0f;
            return r;
        }();
        return row;
    }

    Member MemberAt(uint64 low, float x, float y, float health, float loss)
    {
        Member member;
        member.Guid = GuidOf(low);
        member.X = x;
        member.Y = y;
        member.Speed = 7.0f;
        member.Health = health;
        member.HitLoss = loss;
        return member;
    }

    Order const* OrderOf(Plan const& plan, uint64 low)
    {
        auto const order = std::find_if(plan.Orders.begin(), plan.Orders.end(), [low](Order const& o) { return o.Member == GuidOf(low); });
        return order == plan.Orders.end() ? nullptr : &*order;
    }
}

TEST_CASE("Charge plan: a member leaving one path does not walk into a runner on another", "[botchargeplan]")
{
    // Zul'jarra at (4987.3, -4856.3). One Echo runs from the north-east and is 0.5 s from the tank, the next starts from beside the member
    // that has just taken one: the far side of the target is free, and the way there leads through the first one's path.
    constexpr float TargetX = 4987.33f, TargetY = -4856.3f;
    std::vector<std::pair<float, float>> const starts = { { 4997.86f, -4847.3f }, { 5000.9f, -4862.7f }, { 4998.2f, -4828.3f }, { 5006.8f, -4828.3f },
        { 4970.5f, -4858.0f }, { 5011.5f, -4844.0f } };
    std::vector<uint64> const takers = { 1, 1, 4, 5, 3, 1 };
    std::vector<Runner> runners(starts.size());
    for (uint32 i = 0; i < runners.size(); ++i)
    {
        runners[i].Guid = GuidOf(100 + i);
        runners[i].Row = &Row();
        runners[i].X = starts[i].first;
        runners[i].Y = starts[i].second;
        runners[i].TargetX = TargetX;
        runners[i].TargetY = TargetY;
        runners[i].Speed = 14.0f;
        runners[i].Reach = 3.5f;
        runners[i].Taker = GuidOf(takers[i]);
        runners[i].Running = !i;
        runners[i].StartsInSec = i ? float(i) - 0.3f : 0.0f;
    }
    std::vector<Member> party{ MemberAt(1, 4986.75f, -4857.2f, 1.0f, 0.18f), MemberAt(2, 4996.7f, -4860.6f, 0.75f, 0.25f),
        MemberAt(3, 4982.4f, -4851.5f, 1.0f, 0.49f), MemberAt(4, 4977.6f, -4845.2f, 1.0f, 0.34f), MemberAt(5, 4984.0f, -4855.0f, 0.77f, 0.26f) };
    party[0].First = true;
    party[1].Relieves = party[3].Relieves = party[4].Relieves = true;
    party[1].SinceHitSec = 0.2f;
    // Nalorakk stands beyond the target: the spots in reach of him are on the far side.
    party[1].HasFoe = true;
    party[1].FoeX = 4986.3f;
    party[1].FoeY = -4852.5f;
    party[1].FoeYd = 6.5f;
    Plan const plan = PlanCharges(runners, party, {});
    Order const* const order = OrderOf(plan, 2);
    REQUIRE(order);
    REQUIRE(order->What == Duty::Clear);
    INFO("walks to " << order->X << ", " << order->Y);
    // Where it is when the first Echo passes, its walk begun at once or a moment later.
    float const yd = std::hypot(order->X - 4996.7f, order->Y + 4860.6f);
    for (float const walked : { 0.0f, 1.5f, 3.0f, 4.5f })
    {
        float const part = yd > 0.0f ? std::min(walked / yd, 1.0f) : 0.0f;
        CHECK(ReachedAfterYd(runners[0], 4996.7f + (order->X - 4996.7f) * part, -4860.6f + (order->Y + 4860.6f) * part, 0.0f) < 0.0f);
    }
}
