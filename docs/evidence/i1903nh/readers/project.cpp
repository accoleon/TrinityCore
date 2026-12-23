// The server's projection (src/server/game/Bots/BotGatherProjection.h) over cases on stdin, one per line:
// label tank_pool healer_pool dealer_pool d1 aoe party_heal other_own other_reach other_spread reach taken dealt health spread lust burst_gain burst_ready until limit n
// {health entry tank other spike arrive boss stays}...
// Out: label, the seconds projected, the chances of a death added up, the tank's part of them. `until` 0: to the kill.
// -DBASE: the header has no `Target::Boss`. Else the scatter of a boss's blows is the program's argument when it has one (the header's
// BOSS_SCATTER is made a variable by the reader that builds it).
#include "BotGatherProjection.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace BotGatherProjection;
int main(int argc, char** argv)
{
#ifdef FIT
    if (argc > 1)
        BOSS_SCATTER = std::atof(argv[1]);
#endif
    for (std::string line; std::getline(std::cin, line);)
    {
        std::istringstream in(line);
        std::string label; double tp, hp, dp, d1, aoe, heal, own, reach, spread, lust, gain, ready, until, limit; TankKit kit; int n;
        in >> label >> tp >> hp >> dp >> d1 >> aoe >> heal >> own >> reach >> spread >> kit.Reach >> kit.HealTaken >> kit.HealDealt >> kit.HealHealth >> kit.Spread
            >> lust >> gain >> ready >> until >> limit >> n;
        std::vector<Target> targets;
        for (int i = 0; i < n; ++i)
        {
            Target t; double entry, boss, stays;
            in >> t.Health >> entry >> t.Tank >> t.Other >> t.Spike >> t.ArriveSec >> boss >> stays;
            t.Entry = uint32(entry); t.MaxHealth = t.Health; t.Drawn = false; t.Stays = stays > 0;
#ifndef BASE
            t.Boss = boss > 0;
#endif
            targets.push_back(t);
        }
        Fight f; f.D1 = d1; f.AoeExp = aoe; f.Heal = f.AfterOom = heal; f.MaxChance = limit; f.UntilSec = until; f.Lust = lust > 0; f.Burst.Gain = gain; f.Burst.Ready = ready;
        TankKit other; other.Spread = spread;
        std::vector<Body> bodies = { { true, tp, tp, kit.Reach, 1.0, kit }, { false, hp, hp, reach / 4, own, other } };
        for (int i = 0; i < 3; ++i) bodies.push_back({ false, dp, dp, reach / 4, own, other });
        SimResult r;
        Step(f, targets, bodies, &r);
        double all = 0.0;
        for (Body const& b : bodies) all += b.Deaths;
        std::cout << label << ' ' << r.KillSec << ' ' << all << ' ' << bodies[0].Deaths << '\n';
    }
}
