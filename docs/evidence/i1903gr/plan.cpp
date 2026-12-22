// BotForcesRules.h for fetch.py: a pack's place and the packs that cover a shortage, from plain arrays.
#include "BotForcesRules.h"
using namespace BotForcesRules;
extern "C" {
// stops: section, boss a stop; ways: (stops + 2)^2, the pack last; joins: stop, added seconds, fits each. out: before, joins, way s, fight s, cost s, possible, far
void place(int nStops, int const* stops, double const* ways, int forces, int section, double fightSec, double lostSec, int fits, int linked, int nJoins, double const* joins, double speed, double legYd, double* out)
{
    std::vector<Stop> list;
    for (int i = 0; i < nStops; ++i) list.push_back({ uint32(stops[2 * i]), stops[2 * i + 1] != 0 });
    Pack pack; pack.Forces = forces; pack.Section = section; pack.FightSec = fightSec; pack.LostSec = lostSec; pack.Fits = fits; pack.Linked = linked;
    for (int i = 0; i < nJoins; ++i) pack.Joins.push_back({ std::size_t(joins[3 * i]), joins[3 * i + 1], joins[3 * i + 2] != 0 });
    std::size_t const n = nStops + 2;
    Place const at = PlaceOf(pack, list, [&](std::size_t a, std::size_t b) { return ways[a * n + b]; }, speed, legYd);
    double const r[] = { double(at.Before), double(at.Joins), at.WaySec, at.FightSec, at.Possible ? at.CostSec : -1, double(at.Possible), double(at.Far) };
    std::copy(r, r + 7, out);
}
int cover(int n, int const* forces, double const* sec, int need, int* out)
{
    std::vector<Candidate> items; for (int i = 0; i < n; ++i) items.push_back({ uint32(forces[i]), sec[i] });
    auto const picks = Cover(items, need); std::copy(picks.begin(), picks.end(), out); return int(picks.size());
}
int leave(int n, int const* forces, double const* sec, int surplus, int* out)
{
    std::vector<Candidate> items; for (int i = 0; i < n; ++i) items.push_back({ uint32(forces[i]), sec[i] });
    auto const picks = LeaveOut(items, surplus); std::copy(picks.begin(), picks.end(), out); return int(picks.size());
}
}
