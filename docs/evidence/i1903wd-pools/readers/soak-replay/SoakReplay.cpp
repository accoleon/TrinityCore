#include "tc_catch2.h"
#include "BotSoakPlanner.h"
#include "BotOrderBoard.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <numeric>
#include <set>
#include <sstream>
#define BotSoakPlan BotSoakPlanOld
#include "OldSoakPlanner.h"
#include "OldSoakPlanner.inc"
#undef BotSoakPlan
namespace
{
    struct Who { uint64 Id; char Role; float X, Y, Hp; std::string Name; uint64 Held = 0; uint32 Stacks = 0, LeftMs = 0; };
    struct Circle { uint64 Id; float X, Y; int64 SpawnMs, EndMs; };
    struct Wave { std::string Key; float Speed = 8.0f, BossX = 0, BossY = 0, LossPct = 0, TickPct = 3; int64 HitMs = -1; uint32 EndMs = 0; std::vector<Who> Members; std::vector<Circle> Circles; };
    ObjectGuid G(uint64 low) { ObjectGuid g; g.SetRawValue(1, low); return g; }
    uint64 Low(ObjectGuid const& g) { return g.GetRawValue(0); }
}
namespace ReplayNew {
#define SOAK BotSoakPlan
#include "Replay.inc"
#undef SOAK
}
namespace ReplayOld {
#define SOAK BotSoakPlanOld
#include "Replay.inc"
#undef SOAK
}
TEST_CASE("Soak replay", "[.soakreplay]")
{
    std::ifstream in(std::getenv("SOAK_WAVES"));
    char const* const show = std::getenv("SOAK_SHOW");
    std::vector<Wave> waves; std::string line;
    while (std::getline(in, line))
    {
        std::istringstream s(line); std::string kind; s >> kind;
        if (kind == "W") { Wave w; s >> w.Key >> w.EndMs >> w.BossX >> w.BossY >> w.HitMs >> w.LossPct; waves.push_back(w); }
        if (kind == "M") { Who m; s >> m.Id >> m.Role >> m.X >> m.Y >> m.Hp >> m.Name >> m.Held >> m.Stacks >> m.LeftMs; waves.back().Members.push_back(m); }
        if (kind == "C") { Circle c; s >> c.Id >> c.X >> c.Y >> c.SpawnMs >> c.EndMs; waves.back().Circles.push_back(c); }
    }
    for (float const speed : { 8.0f, 7.0f, 6.0f })
    {
        std::size_t circles = 0, old = 0, now = 0, worse = 0, better = 0;
        for (Wave wave : waves)
        {
            wave.Speed = speed;
            bool const trace = show && wave.Key == show;
            std::string a, b;
            auto const o = ReplayOld::Play(wave, trace ? &a : nullptr);
            auto const n = ReplayNew::Play(wave, trace ? &b : nullptr);
            circles += wave.Circles.size(); old += o.size(); now += n.size(); worse += n.size() > o.size(); better += n.size() < o.size();
            if (o.size() != n.size()) std::cout << "speed " << speed << " " << wave.Key << " circles " << wave.Circles.size() << " left before " << o.size() << " now " << n.size() << "\n";
            if (trace) std::cout << "before\n" << a << "now\n" << b;
        }
        std::cout << "speed " << speed << ": waves " << waves.size() << " circles " << circles << " left before " << old << " now " << now << ", waves better " << better << " worse " << worse << "\n";
    }
}
