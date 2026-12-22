// The orders the rules give for each stored death (deaths.py on stdin): g++ -std=c++20 -I<a dir with Define.h> -I<tree>/src/server/game/Bots replay.cpp
#include "BotAfterTankRules.h"
#include "BotBattleResRules.h"
#include <iostream>
#include <map>
#include <sstream>
#include <string>
namespace B = BotBattleResRules; namespace A = BotAfterTankRules;
struct D { std::string Label, Role; long Run, Lo, T; int Class, Living, Tank, Healer; float Back; int Encounter, Charges; long Used; int Before; long Next; std::vector<A::Member> Party; std::vector<std::string> Who; };
B::Call CallOf(D const& d, uint32 charges, uint32 nextMs, uint32 deadMs)
{
    return B::CallOf({ .Who = d.Role == "tank" ? B::Role::Tank : d.Role == "healer" ? B::Role::Healer : B::Role::Damage, .Encounter = d.Encounter != 0,
        .Charges = charges, .NextChargeMs = nextMs, .DeadMs = deadMs, .Members = 5, .Living = uint32(d.Living), .TankLives = d.Tank != 0, .RunBackSec = d.Back });
}
int main()
{
    std::vector<D> all;
    for (std::string line; std::getline(std::cin, line);)
    {
        std::istringstream in(line); std::string kind; in >> kind;
        if (kind == "D")
        {
            D d; in >> d.Label >> d.Run >> d.Lo >> d.T >> d.Role >> d.Class >> d.Living >> d.Tank >> d.Healer >> d.Back >> d.Encounter >> d.Charges >> d.Used >> d.Before >> d.Next;
            all.push_back(d);
            continue;
        }
        std::string role; int cls, on; float hp, max, armor, yd; in >> role >> cls >> hp >> max >> armor >> on >> yd;
        A::Member m; m.Healer = role == "healer"; m.Melee = cls == 1 || cls == 4 || cls == 11; m.Defensive = true; m.Drops = cls == 4;
        m.Toughness = hp * (1.0f + armor / 8000.0f); m.OnIt = on; m.NearestYd = yd;
        all.back().Party.push_back(m); all.back().Who.push_back(role + " " + std::to_string(cls));
    }
    // Every stored charge: the death it was spent on, the rule's answer 2 s after it, and with another answer the party's next death that gets it.
    std::map<std::string, int> sum;
    for (std::size_t i = 0; i < all.size(); ++i)
        if (D const& d = all[i]; d.Used >= 0)
        {
            B::Call const call = CallOf(d, 1, 600000, 2000);
            std::string to = "same";
            if (call != B::Call::Raise)
            {
                to = "stays, no later death in 10 min";
                for (std::size_t k = i + 1; k < all.size(); ++k)
                    if (D const& n = all[k]; n.Label == d.Label && n.Run == d.Run && n.Lo == d.Lo && n.T - d.T < 600000 && n.T > d.T && CallOf(n, 1, 600000, 2000) == B::Call::Raise)
                    {
                        to = n.Role + " " + std::to_string((n.T - d.T) / 1000) + " s later";
                        ++sum["charge moved from " + d.Role + " to " + n.Role];
                        break;
                    }
            }
            ++sum["charge " + d.Role + " " + B::CallName(call)];
            std::cout << "charge\t" << d.Label << ' ' << d.Run << ' ' << d.Lo << "\t" << d.Role << ' ' << d.Class << "\tliving " << d.Living << "\tback " << d.Back
                << "\tstored after " << d.Used << " ms\t" << B::CallName(call) << '\t' << to << '\n';
        }
    for (D const& d : all)
        if (!d.Party.empty())
        {
            int const holder = A::HolderOf(d.Party, -1);
            std::cout << "tank\t" << d.Label << ' ' << d.Run << ' ' << d.Lo << "\tcharges " << d.Charges << "\tnext death " << d.Next << " ms\traise " << B::CallName(CallOf(d, 1, 600000, 0)) << "\t";
            for (std::size_t m = 0; m < d.Party.size(); ++m)
            {
                A::Task const task = A::TaskOf(d.Party[m], int(m) == holder, holder >= 0 && int(m) != holder);
                ++sum[std::string("task ") + A::TaskName(task)]; if (task == A::Task::Hold) ++sum["holder " + d.Who[m]];
                std::cout << d.Who[m] << " on " << d.Party[m].OnIt << ": " << A::TaskName(task) << "; ";
            }
            ++sum[A::CallsWipe({ .Members = 5, .Living = uint32(d.Living), .HealerLives = d.Healer != 0, .Raise = d.Charges > 0 }) ? "wipe called" : "fought on"];
            ++sum["tank deaths " + d.Label];
            std::cout << '\n';
        }
    for (auto const& [what, n] : sum) std::cout << "# " << what << ' ' << n << '\n';
}
