// Compares the decisions that moved out of BotDungeonMgr and BotRecoveryOrders (transcribed below as Old*) with
// BotRecoveryRules on random inputs. Build: see README.md. A difference that a listed fix makes on purpose is counted apart.
#include <cstdio>
#include <random>
#include "BotRecoveryRules.h"
using namespace BotRecoveryRules;

std::mt19937 Rng(1918);
bool B() { return Rng() & 1; }
int I(int a, int b) { return std::uniform_int_distribution<int>(a, b)(Rng); }
float F(float a, float b) { return std::uniform_real_distribution<float>(a, b)(Rng); }

uint32 Diff(uint32 a, uint32 b) { return a > b ? 0xFFFFFFFFu - a + b : b - a; }   // getMSTimeDiff
void OldPrune(std::deque<uint32>& d, uint32 now, int32 windowS)
{
    if (windowS > 0)
        while (!d.empty() && Diff(d.front(), now ? now : 1) > uint32(windowS) * 1000u) d.pop_front();
}
bool OldWiped(uint32 members, uint32 dead, uint32 window, int32 wipeDeaths)
{
    if (wipeDeaths <= 0) return false;
    uint32 const threshold = members > 5 ? std::max<uint32>(uint32(wipeDeaths), members / 2) : uint32(wipeDeaths);
    return !(members < 3 || (dead < threshold && window < threshold));
}
int OldEnd(uint32 inWipeMs, uint32 wipes, int32 seconds, int32 maxWipes)   // 0 recovers, 1 out of time, 2 out of wipes
{
    uint32 const s = uint32(std::max(0, seconds));
    bool const time = s && inWipeMs && inWipeMs >= s * 1000u, out = maxWipes > 0 && wipes > uint32(maxWipes);
    return out ? 2 : time ? 1 : 0;
}
DeathCall OldDeath(DeathView const& v, bool tankOrHealer, DeathConfig const& c)
{
    if (v.Encounter)
    {
        if (!v.Wipe && !v.AllDead && v.BattleResReady && v.Charges > 0) return DeathCall::WaitBattleRes;
        if (v.DeadMs < c.EncounterHoldMs) return DeathCall::WaitEncounterEnd;
        return v.Carrier && !v.Wipe && !v.AllDead ? DeathCall::WaitRes : DeathCall::Release;
    }
    if (v.Wipe || v.AllDead) return DeathCall::Release;
    if (v.Keystone && tankOrHealer && v.PartyInCombat && v.BattleResReady && v.Charges > 0) return DeathCall::WaitBattleRes;
    if (!v.Carrier || v.DeadMs >= c.ResWaitMs || (!v.PartyInCombat && v.OutOfCombatMs >= c.ResAfterCombatMs)) return DeathCall::Release;
    return DeathCall::WaitRes;
}
std::size_t OldSafe(std::vector<Point> const& r, std::size_t w, float back)
{
    if (r.empty()) return 0;
    if (w >= r.size()) w = r.size() - 1;
    float walked = 0; std::size_t i = w;
    while (i > 0 && walked < back)
    {
        float const x = r[i][0] - r[i - 1][0], y = r[i][1] - r[i - 1][1], z = r[i][2] - r[i - 1][2];
        walked += std::sqrt(x * x + y * y + z * z); --i;
    }
    return i;
}
std::size_t OldClear(std::vector<Point> const& r, std::size_t safe, std::vector<Danger> const& ds, float floorYd)
{
    std::size_t to = safe;
    for (Danger const& d : ds)
        for (std::size_t i = 0; i <= to && i < r.size(); ++i)
        {
            float const x = r[i][0] - d.At[0], y = r[i][1] - d.At[1];
            if (std::fabs(r[i][2] - d.At[2]) <= floorYd && x * x + y * y <= d.ReachYd * d.ReachYd) { to = i ? i - 1 : 0; break; }
        }
    return to;
}

int main()
{
    long const N = 2000000; long bad[7] = {}, fix[7] = {};
    for (long n = 0; n < N; ++n)
    {
        uint32 now = I(0, 20) ? Rng() : uint32(I(0, 3));
        std::deque<uint32> a; uint32 t = now - uint32(I(0, 90000));
        for (int k = I(0, 6); k > 0; --k) { a.push_back(t); t += std::min<uint32>(uint32(I(0, 20000)), now - t); }
        std::deque<uint32> b = a; int32 const w = I(-1, 60);
        OldPrune(a, now, w); PruneDeaths(b, now, w); bad[0] += a != b;
        uint32 const m = I(0, 30), dead = I(0, 30), win = I(0, 12); int32 const wd = I(-1, 8);
        bad[1] += OldWiped(m, dead, win, wd) != Wiped(m, dead, win, wd);
        uint32 const in = I(0, 900000), wn = I(0, 5); int32 const rs = I(-1, 700), mr = I(-1, 4);
        bad[2] += OldEnd(in, wn, rs, mr) != int(WipeEndOf(in, wn, rs, mr));
        DeathView v; v.Wipe = !I(0, 5); v.AllDead = !I(0, 5); v.Encounter = B(); v.Keystone = B(); v.Charges = I(0, 2); v.BattleResReady = B();
        v.Carrier = B(); v.PartyInCombat = B(); v.DeadMs = I(0, 200000); v.OutOfCombatMs = I(0, 40000); v.RunBackSec = B() ? -1.0f : F(0, 120);
        bool const role = B(); DeathConfig const c;
        if (OldDeath(v, role, c) != DecideDeath(v, c))
        {
            // The fixes of a keystone trash fight: a damage dealer waits for the battle resurrection, the wait is bounded, a short way back releases.
            bool const trash = !v.Encounter && !v.Wipe && !v.AllDead && v.Keystone && v.PartyInCombat;
            bool const res = v.BattleResReady && v.Charges > 0;
            bool const meant = trash && ((res && !role) || (res && v.DeadMs >= c.ResWaitMs) || (v.RunBackSec >= 0 && v.RunBackSec <= c.FightRunBackSec));
            ++(meant ? fix : bad)[3];
        }
        std::vector<Point> r; Point p{ 0, 0, 0 };
        for (int k = I(0, 40); k > 0; --k) { r.push_back(p); p = { p[0] + F(-4, 9), p[1] + F(-6, 6), p[2] + (I(0, 30) ? F(-1, 1) : F(-30, 30)) }; }
        std::size_t const wi = I(0, 45);
        std::size_t const safe = OldSafe(r, wi, 30.0f);
        bad[4] += safe != SafeIndexBefore(r, wi, 30.0f);
        std::vector<Danger> ds;
        for (int k = I(0, 4); k > 0; --k) ds.push_back({ { F(-20, 120), F(-40, 40), F(-20, 20) }, F(5, 30) });
        std::size_t blocker;
        if (!r.empty()) bad[5] += OldClear(r, safe, ds, 12.0f) != ClearGoal(r, 0, safe, ds, 12.0f, blocker);
        bool const wipe = B(), enc = B(), ordered = B(), combat = B(), fights = combat && B();
        bool const oldOwns = (wipe && enc) || (ordered && !combat);
        if (oldOwns != OwnsMember(wipe, enc, ordered, fights)) ++(ordered && combat && !fights ? fix : bad)[6];
    }
    char const* name[] = { "window", "latch", "end", "death call", "safe index", "clear goal", "owns" };
    long all = 0;
    for (int i = 0; i < 7; ++i) { std::printf("%-10s %ld inputs: %ld differences, %ld by a listed fix\n", name[i], N, bad[i], fix[i]); all += bad[i]; }
    return all != 0;
}
