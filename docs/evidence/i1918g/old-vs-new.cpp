// The decisions BotDungeonMgrPullChain.cpp had inline (transcribed from 86ca3b51555) against BotPullChainRules on random inputs.
// A chain of calls is compared with its side effects: which points were asked for clearance, in which order.
// g++ -std=c++20 -O2 -I<dir with a Define.h naming the integer types> -I../../../src/server/game/Bots old-vs-new.cpp
#include "BotPullChainRules.h"
#include <cstdio>
#include <map>
#include <random>
#include <string>
#include <vector>
namespace R = BotPullChainRules;

struct Run
{
    bool Gathering, Fighting, Wipe, Ending, IsTank, PackEmpty, Carry, PartyStand, IsTagger;
    uint32 StandAtMs, SinceMs;
};

int main()
{
    std::mt19937 rng(1918);
    auto const r = [&](uint32 n) { return uint32(rng() % n); };
    // Distances fall on and beside the bounds often: a tenth of a yard's grid, and quarters.
    auto const yd = [&](uint32 max) { return r(2) ? float(r(max * 10)) / 10.0f : float(r(max * 4)) / 4.0f; };
    std::map<std::string, uint32> bad;
    std::map<std::string, uint32> took;
    uint32 const N = 2000000;
    for (uint32 n = 0; n < N; ++n)
    {
        Run run{ r(3) != 0, r(2) != 0, r(6) == 0, r(6) == 0, r(4) == 0, r(6) == 0, r(2) != 0, r(2) != 0, r(2) != 0, r(2) ? r(100000) : 0,
            r(4) ? r(110000) : uint32(49990 + r(20) + (r(2) ? 45000 : 0)) };
        R::Phase const phase{ run.Gathering, run.Fighting, run.Wipe, run.Ending };
        float const waitYd = yd(40);

        // ChainFightReach
        bool oldReach = !(!run.Gathering || run.Wipe || run.Ending) && waitYd <= 26.0f;
        bad["fight_reach"] += oldReach != (R::Draws(phase) && R::InMembersFight(waitYd));
        // ChainTagging
        bool const oldTagging = run.Gathering && run.IsTagger && !run.Wipe && !run.Ending && waitYd > 6.0f;
        bad["tagging"] += oldTagging != R::TagsAway(phase, run.IsTagger, waitYd);
        // ChainPullFocus
        bool const oldFocus = (run.Gathering || run.Fighting) && !run.IsTank && !run.Wipe && !run.Ending && !run.PackEmpty;
        bad["pull_focus"] += oldFocus != R::Focuses(phase, run.IsTank, run.PackEmpty);
        // ChainStackAnchor
        bool const oldStack = !(!run.StandAtMs || (!run.Gathering && !run.Fighting) || run.Wipe || run.Ending);
        bad["stack_anchor"] += oldStack != R::Stacks(phase, run.StandAtMs);
        // ChainGatherOwnsMovement: whom the gather owns
        bool const oldOwns = !(!run.Gathering || run.IsTank || run.Wipe || run.Ending || run.PackEmpty
            || run.SinceMs > (!run.Carry ? 45000u : 90000u) + 5000);
        bad["owns"] += oldOwns != R::OwnsMember(phase, run.IsTank, run.PackEmpty, run.SinceMs, run.Carry);
        took["owned"] += oldOwns;
        // ChainEnd: whether the party fights the chain on
        bool const alive = r(2);
        bad["fights_after"] += (!run.Wipe && !run.Ending && alive) != R::FightsAfter(phase, alive);
        bool const fights = r(2), known = r(2), charmed = r(2);
        bad["leaves_pack"] += (alive && !fights) != R::LeavesPack(alive, fights);
        bad["joins_pack"] += !(charmed || !alive || known) != R::JoinsPack(charmed, alive, known);

        // The trail: up to 12 points, their distances from the bot and whether each stands clear.
        uint32 const count = r(12);
        std::vector<float> trail(count);
        std::vector<char> clear(count);
        for (uint32 i = 0; i < count; ++i)
        {
            trail[i] = yd(30);
            clear[i] = r(3) != 0;
        }
        uint32 const waitIdx = r(14);
        // ChainWaitOf (0: the stop point, 1: the wait point)
        bad["wait_of"] += (run.PartyStand ? 1 : trail.empty() ? 0 : 1) != (R::WaitsAtStop(run.PartyStand, trail.empty()) ? 0 : 1);

        // ChainTrailStep, from the wait pick on: -1 not looked at, -2 kept, -3 none, else the point; and the points asked.
        {
            uint32 const waitMs = r(3) ? 1 + r(9) : 0, since = r(1000);
            float const tankYd = yd(30);
            bool const waitClear = r(2);
            std::vector<int> oldAsked, newAsked;
            int oldPick = -3, newPick = -3;
            [&]
            {
                if (waitMs && since < 500) { oldPick = -1; return; }
                if (tankYd <= (run.Carry ? 14.0f : 24.0f) && (oldAsked.push_back(-1), waitClear)) { oldPick = -2; return; }
                for (size_t i = trail.size(); i-- > waitIdx + 1;)
                {
                    if (trail[i] < 12.0f)
                        continue;
                    oldAsked.push_back(int(i));
                    if (!clear[i])
                        continue;
                    oldPick = int(i);
                    break;
                }
            }();
            [&]
            {
                if (!R::PicksWait(waitMs, since)) { newPick = -1; return; }
                if (R::WaitInReach(tankYd, run.Carry) && (newAsked.push_back(-1), waitClear)) { newPick = -2; return; }
                uint32 const chosen = R::NewestClear(count, waitIdx + 1, R::TRAIL_BACK_YD, [&](uint32 i) { return trail[i]; },
                    [&](uint32 i) { newAsked.push_back(int(i)); return bool(clear[i]); });
                if (chosen < count)
                    newPick = int(chosen);
            }();
            bad["trail_step"] += oldPick != newPick || oldAsked != newAsked;
            took["trail_step moved"] += oldPick >= 0;
        }
        // ChainStandAt (the trail holds at least one point there)
        if (count)
        {
            std::vector<int> oldAsked, newAsked;
            uint32 oldPick = count - 1;
            for (size_t i = trail.size(); i-- > waitIdx;)
            {
                if (trail[i] < 8.0f)
                    continue;
                oldAsked.push_back(int(i));
                if (!clear[i])
                    continue;
                oldPick = uint32(i);
                break;
            }
            uint32 const found = R::NewestClear(count, waitIdx, R::STAND_BACK_YD, [&](uint32 i) { return trail[i]; },
                [&](uint32 i) { newAsked.push_back(int(i)); return bool(clear[i]); });
            bad["stand_at"] += oldPick != (found < count ? found : count - 1) || oldAsked != newAsked;
            took["stand_at behind"] += found < count;
        }
        bad["trail_point"] += (waitYd >= 3.0f) != R::AddsTrailPoint(waitYd);
        bad["party_wait"] += (waitYd < 0.5f) != R::AtStandSpot(waitYd);

        // ChainGatherOwnsMovement: the walk to the wait point (-1: the wait point itself, else the trail point)
        {
            int step = -1;
            if (!trail.empty())
            {
                uint32 const last = std::min<uint32>(waitIdx, uint32(trail.size() - 1));
                uint32 nearest = 0;
                float best = std::numeric_limits<float>::max();
                for (uint32 i = 0; i <= last; ++i)
                    if (float const d = trail[i]; d < best)
                    {
                        best = d;
                        nearest = i;
                    }
                uint32 k = nearest;
                while (k < last && trail[k] < 8.0f)
                    ++k;
                step = int(k);
                if (k == last && trail[step] < 8.0f)
                    step = -1;
            }
            uint32 const next = R::NextTrailPoint(count, waitIdx, [&](uint32 i) { return trail[i]; });
            bad["walk_step"] += step != (next < count ? int(next) : -1);
            took["walk_step on trail"] += step >= 0;
        }
        // ChainGatherOwnsMovement: 0 its fight places it, 1 walk, 2 settle, 3 stand
        {
            bool const chases = r(2), melee = r(2);
            int const old = melee && oldReach && (!run.IsTagger || waitYd <= 6.0f) ? 0 : waitYd > 6.0f ? 1 : chases ? 2 : 3;
            int const now = melee && oldReach && R::FightPlaces(run.IsTagger, waitYd) ? 0 : 1 + int(R::WaitMoveOf(waitYd, chases));
            bad["wait_move"] += old != now;
        }
        // ChainTagStep, once the creature is chosen: 0 hand back, 1 start, 2 give up, 3 go on
        {
            uint32 const tagTarget = r(4), target = 1 + r(3);       // 0: none yet
            bool const attacked = r(2), ranged = r(2);
            float const hp = yd(100);
            uint32 const since = r(4) ? r(30000) : 14990 + r(20);
            int const old = tagTarget != target && tagTarget && attacked && (!ranged || hp < 50.0f) ? 0
                : tagTarget != target ? 1 : since >= 15000 ? 2 : 3;
            bad["tag_call"] += old != int(R::TagCallOf(tagTarget == target, tagTarget != 0, attacked, ranged, hp, since));
            float const spell = yd(45);
            bad["tag_range"] += std::max(5.0f, spell - 4.0f) != R::TagRange(spell);
            bool const pointing = r(2), started = r(2);
            bad["tag_walk"] += (!pointing || started) != R::WalksToTag(pointing, started);
        }
    }
    uint32 all = 0;
    for (auto const& [what, count] : bad) { std::printf("%-14s %u\n", what.c_str(), count); all += count; }
    for (auto const& [what, count] : took) std::printf("# %-20s %u of the inputs\n", what.c_str(), count);
    std::printf("%u inputs, %u differences\n", N, all);
    return all != 0;
}
