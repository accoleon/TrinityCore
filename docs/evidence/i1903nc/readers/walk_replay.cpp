// walk_replay TRACK...: the slice's rules over two recorded walks of the puller (flat ground, no line of sight).
#include "BotPatrolRules.h"
#include "BotWayRules.h"
#include <fstream>
#include <iostream>
using namespace BotWayRules;
template<class V> float Len(V const& w) { float l = 0; for (size_t i = 1; i < w.size(); ++i) l += std::hypot(w[i].X - w[i-1].X, w[i].Y - w[i-1].Y); return l; }
int main(int argc, char** argv)
{
    std::cout << "chase of key ba past the Spirit of Hunger that stands (notice 15 yd)\n";
    std::vector<Step> const way{ { 4203.0f, -5178.3f, 0 }, { 4223.9f, -5167.3f, 0 }, { 4265.2f, -5154.0f, 0 } };
    Body const body{ 1, 15.0f, { { 4248.9f, -5165.7f, 0, 0 } } };
    Meeting const m = FirstMeeting(way, 8.4f, { body }, [](Body const&, BotPatrolRules::TrackPoint const&, Step const&) { return true; });
    std::cout << "  meets " << (m.Body == 0) << "\n";
    for (auto const& p : RoundPoints(way, { { 4248.9f, -5165.7f, 15.0f, 1 } }, {}, 2.0f))
    {
        std::vector<Step> const round{ way[0], { p.first, p.second, 0 }, way[2] };
        std::cout << "  first point " << p.first << " " << p.second << ", straight " << Len(way) << " yd, by it at least " << Len(round) << " yd, +" << (Len(round) - Len(way)) / 8.4f << " s\n";
    }
    std::vector<BotPatrolRules::Point> const gate{ { 4133, -5080 }, { 4143, -5089 }, { 4151, -5097 }, { 4160, -5105 }, { 4165, -5110 }, { 4175, -5120 } };
    for (int a = 1; a < argc; ++a)
    {
        std::vector<BotPatrolRules::TrackPoint> track; std::ifstream in(argv[a]); float s, x, y;
        while (in >> s >> x >> y) track.push_back({ x, y, s });
        for (float ahead : { 0.0f, 20.0f, 40.0f })
        {
            auto w = gate; if (ahead > 0) w.push_back({ 4175 + ahead * 0.7f, -5120 - ahead * 0.7f });
            std::cout << "gate walk of key bc, " << argv[a] << ", way on past the join " << ahead << " yd:";
            for (float reach : { 16.0f, 18.0f, 20.0f }) std::cout << "  reach " << reach << " wait " << BotPatrolRules::WalkDelay(w, 8.05f, 15.0f, track, reach, 20) << " s";
            std::cout << "\n";
        }
    }
}
