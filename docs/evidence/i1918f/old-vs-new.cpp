// The conditions BotDungeonMgr's puller had inline (transcribed from 17d7ee7f50e) against BotPullerRules on random inputs.
// g++ -std=c++20 -O2 -I<dir with a Define.h naming the integer types> -I../../../src/server/game/Bots old-vs-new.cpp
#include "BotPullerRules.h"
#include <cstdio>
#include <cstring>
#include <map>
#include <random>
#include <string>
using namespace BotPullerRules;

static uint32 Diff(uint32 a, uint32 b) { return a > b ? (0xFFFFFFFF - a) + b : b - a; }
struct Old { uint32 Since = 0; bool GaveUp = false; };
static HoldStep OldEngaged(Old& o, uint32 now, uint32 holdMs)
{
    if (!o.Since) { o.Since = now ? now : 1; o.GaveUp = false; }
    if (!holdMs || Diff(o.Since, now) < holdMs) return HoldStep::Hold;
    if (!o.GaveUp) { o.GaveUp = true; return HoldStep::GiveUp; }
    return HoldStep::Over;
}
static HoldStep OldRoom(Old& o, uint32 now, uint32 holdMs)
{
    if (!o.Since) { o.Since = now ? now : 1; o.GaveUp = false; }
    if (!holdMs || Diff(o.Since, now) >= holdMs)
    {
        if (!o.GaveUp) { o.GaveUp = true; return HoldStep::GiveUp; }
        return HoldStep::Over;
    }
    return HoldStep::Hold;
}

int main()
{
    std::mt19937 rng(1918);
    auto const r = [&](uint32 n) { return uint32(rng() % n); };
    std::map<std::string, uint32> bad;
    uint32 const N = 2000000;
    Old oe, oroom; HoldClock ne, nroom; uint32 now = 1, bound = 20000;
    for (uint32 i = 0; i < N; ++i)
    {
        now += r(3000);
        if (!r(40)) { oe = {}; ne = {}; }
        if (!r(40)) { oroom = {}; nroom = {}; }
        if (!r(200)) { bound = r(4) ? r(30) * 1000 : 0; oe = {}; ne = {}; oroom = {}; nroom = {}; }
        bad["engaged_hold"] += OldEngaged(oe, now, bound) != StepHold(ne, now, bound, true) || oe.GaveUp != ne.GaveUp;
        bad["boss_room_hold"] += OldRoom(oroom, now, bound) != StepHold(nroom, now, bound, false) || oroom.GaveUp != nroom.GaveUp;

        uint32 const engaged = r(8), cap = r(5), waiting = r(3), other = r(3), refused = r(3);
        bool const inPack = r(2), gaveUp = r(2), crossing = r(2);
        bad["engaged_only"] += (cap && engaged >= cap) != EngagedOnly(engaged, cap);
        bad["engaged_elsewhere"] += (cap && engaged >= cap && !inPack) != EngagedElsewhere(engaged, cap, inPack);
        bad["carry"] += (waiting && !other) != CarryDefers(waiting, other);
        bad["refusal"] += (refused && !gaveUp) != RefusalHoldsWalk(refused, gaveUp);
        uint32 const overlap = r(3) == 0 ? 0 : r(2) ? 0xFFFFFFFF : r(40);
        bad["route_only"] += (crossing || (overlap && overlap != 0xFFFFFFFF)) != RouteOnly(crossing, overlap, 0xFFFFFFFF);

        uint64 const prev = r(100), hp = r(100); bool const combat = r(2);
        bad["progress"] += (hp < prev && combat) != HurtInFight(prev, hp, combat);
        uint32 idle = r(40000); uint32 const before = idle, dt = r(500);
        bool const hit = r(2), elsewhere = r(2), shelters = r(2);
        if (hit) idle = 0; else if (!elsewhere && !shelters) idle += dt;
        bad["idle"] += idle != IdleAfter(before, dt, hit, elsewhere, shelters);
        bool const left = r(2), fought = r(2);
        bad["idle_reason"] += std::strcmp(!left ? "gone" : fought ? "disengaged" : "never_engaged", IdleReason(left, fought)) != 0;

        static char const* const names[] = { "engaged", "route", "walk_clear", "boss_room", "guide", "proximity" };
        uint32 const p = r(6); std::string const name = names[p]; Picker const picker = Picker(p + 1);
        bad["picker"] += name != PickerName(picker) || (name != "engaged") != OpensFight(picker)
            || (name == "walk_clear" || name == "route") != SkippedWhenGivenUp(picker);
    }
    uint32 all = 0;
    for (auto const& [what, count] : bad) { std::printf("%-18s %u\n", what.c_str(), count); all += count; }
    std::printf("%u inputs, %u differences\n", N, all);
    return all != 0;
}
