// The server's projection (src/server/game/Bots/BotGatherProjection.h) over cases on stdin, one per line:
// label tank_pool healer_pool dealer_pool d1 aoe draw party_heal other_own other_reach other_spread raw reach taken dealt health spread n {health entry tank other spike stays}...
// Out, each as seconds, the chances of a death added up, the tank's part: the pack alone; the pack with the boss (it comes after 6.4 s) until the pack is dead;
// the boss alone over the same seconds; both to the boss's death; the boss alone to its death. Then the server's answer (`BossTakesPack`) and the added chance.
#include "BotGatherProjection.h"
#include <iostream>
#include <sstream>
using namespace BotGatherProjection;
int main()
{
    for (std::string line; std::getline(std::cin, line);)
    {
        std::istringstream in(line);
        std::string label; double tp, hp, dp, d1, aoe, draw, heal, own, reach, spread; TankKit kit; int n;
        in >> label >> tp >> hp >> dp >> d1 >> aoe >> draw >> heal >> own >> reach >> spread >> kit.Raw >> kit.Reach >> kit.HealTaken >> kit.HealDealt >> kit.HealHealth >> kit.Spread >> n;
        std::vector<Target> pack, boss;
        for (int i = 0; i < n; ++i)
        {
            Target t; double entry, stays;
            in >> t.Health >> entry >> t.Tank >> t.Other >> t.Spike >> stays;
            t.Entry = uint32(entry); t.MaxHealth = t.Health; t.Drawn = false; t.Stays = stays > 0;
            (stays > 0 ? boss : pack).push_back(t);
        }
        struct Out { double Sec, Deaths, Tank; };
        auto const run = [&](std::vector<Target> targets, double until = 0.0)
        {
            Fight f; f.D1 = d1; f.AoeExp = aoe; f.Heal = f.AfterOom = heal; f.MaxChance = OVERLAP_MAX_DEATH_CHANCE; f.UntilSec = until;
            TankKit other; other.Spread = spread;
            std::vector<Body> bodies = { { true, tp, tp, kit.Reach, 1.0, kit }, { false, hp, hp, reach / 4, own, other } };
            for (int i = 0; i < 3; ++i) bodies.push_back({ false, dp, dp, reach / 4, own, other });
            SimResult r;
            Step(f, targets, bodies, &r);
            double all = 0.0;
            for (Body const& b : bodies) all += b.Deaths;
            Out const out{ r.Killed ? r.KillSec : -1.0, all, bodies[0].Deaths };
            std::cout << ' ' << out.Sec << ' ' << out.Deaths << ' ' << out.Tank;
            return out;
        };
        std::cout << label;
        std::vector<Target> both = pack, end = pack, alone;
        for (Target b : boss) { b.ArriveSec = 6.4; both.push_back(b); b.Stays = false; end.push_back(b); alone.push_back(b); }
        run(pack);
        Out const with = run(both), without = run(alone, with.Sec);
        run(end); run(alone);
        std::cout << ' ' << BossTakesPack(with.Deaths, with.Tank, without.Deaths, OVERLAP_MAX_DEATH_CHANCE) << ' ' << AddedChance(with.Deaths, without.Deaths);
        std::cout << '\n';
    }
}
