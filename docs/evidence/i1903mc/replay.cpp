// The order the rules give for each stored arrival (arrivals.tsv on stdin): g++ -std=c++20 -I<tree>/src/server/game/Bots replay.cpp
#include "BotPickUpRules.h"
#include <cstdint>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
int main()
{
    constexpr float TAUNT_YD = 28.0f, SWING_YD = 5.0f, BESIDE_YD = 8.0f; // PULLER_TAUNT_YD and PULLER_BESIDE_YD of BotPullChainRules
    struct Row { std::string Label; long Run, T, Held; unsigned Entry, Spawn; std::string Who; int Class; float VictimYd, TankYd, MemberTankYd; long Struck; int Swings; long Damage; int Deaths; };
    std::map<std::pair<std::string, long>, std::vector<Row>> waves;
    for (std::string line; std::getline(std::cin, line);)
    {
        std::istringstream in(line); Row r;
        in >> r.Label >> r.Run >> r.T >> r.Held >> r.Entry >> r.Spawn >> r.Who >> r.Class >> r.VictimYd >> r.TankYd >> r.MemberTankYd >> r.Struck >> r.Swings >> r.Damage >> r.Deaths;
        waves[{ r.Label, r.T }].push_back(r);
    }
    std::map<std::string, int> count;
    for (auto& [key, wave] : waves)
    {
        Row const* first = nullptr;
        auto facts = [](Row const& r) { return BotPickUpRules::Loose{ .OnHealer = r.Class == 2, .VictimGapYd = r.VictimYd - SWING_YD, .TankYd = r.TankYd }; };
        for (Row const& r : wave)
            if (r.Who != "tank" && r.Entry != 245567 && r.TankYd <= TAUNT_YD && (!first || BotPickUpRules::Before(facts(r), facts(*first))))
                first = &r;
        std::map<int, int> onMember;
        for (Row const& r : wave)
            onMember[r.Class] += r.Who != "tank" && r.Entry != 245567;
        for (Row const& r : wave)
        {
            char const* order = r.Who == "tank" ? "on_tank" : r.Entry == 245567 ? "stands_still" : &r == first ? "tank_taunts"
                : r.MemberTankYd <= BESIDE_YD ? "tank_strikes" : r.TankYd > TAUNT_YD || onMember[r.Class] > 1 ? "member_walks_to_tank" : "NO_ORDER";
            ++count[order];
            if (r.Who != "tank" && r.Entry != 245567)
                std::cout << r.Label << '\t' << r.Run << '\t' << r.T << '\t' << r.Entry << '\t' << r.Spawn << "\tclass " << r.Class << "\tvictim " << r.VictimYd
                    << "\ttank " << r.TankYd << "\tmember-tank " << r.MemberTankYd << "\tstruck " << r.Struck << "\tswings " << r.Swings << '\t' << order << '\n';
        }
    }
    for (auto const& [order, n] : count)
        std::cout << "# " << order << ' ' << n << '\n';
}
