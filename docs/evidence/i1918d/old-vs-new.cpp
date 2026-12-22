// Compares the branches of the removed BotDungeonMgrNavLink.cpp (transcribed below as Old*) with BotCrossRules on random
// inputs. Build: see README.md.
#include <cstdint>
#include <cstdio>
#include <functional>
#include <map>
#include <optional>
#include <random>
#include "BotCrossRules.h"
using namespace BotCrossRules;

std::mt19937 Rng(1918);
float F(float a, float b) { return std::uniform_real_distribution<float>(a, b)(Rng); }
bool B() { return Rng() & 1; }
int I(int a, int b) { return std::uniform_int_distribution<int>(a, b)(Rng); }
Point P(float s) { return { F(-s, s), F(-s, s), F(-s, s) }; }

enum : int { NORMAL = 1, SHORTCUT = 2, INCOMPLETE = 4, NOPATH = 8, NOT_USING = 16, SHORT_ = 32, FAR_START = 64, FAR_END = 128, FAR_ = 192 };
struct Path { bool built; int type; int polys; Point end; };
Path RandomPath(Point const& to)
{
    static int const types[] = { 0, NORMAL, INCOMPLETE, NOPATH, INCOMPLETE | FAR_END, INCOMPLETE | FAR_START, NORMAL | NOT_USING, NOPATH | FAR_START,
        SHORTCUT, NORMAL | FAR_END, SHORT_, INCOMPLETE | NOT_USING };
    Path p{ I(0, 9) != 0, types[I(0, 11)], I(0, 3) == 0 ? 74 : I(0, 4), P(60) };
    if (B()) p.end = { to.X + F(-6, 6), to.Y + F(-4, 4), to.Z + F(-3, 3) };
    return p;
}
Walk W(Path const& p)
{
    Walk w; w.Built = p.built; w.Normal = p.type == NORMAL; w.Incomplete = p.type & INCOMPLETE; w.NoPath = p.type & NOPATH;
    w.FarFromPoly = p.type & FAR_; w.FarStart = p.type & FAR_START; w.NotUsingPath = p.type & NOT_USING;
    w.OnePolygon = p.polys <= 1; w.Capped = p.polys >= 74; w.End = p.end; return w;
}
float D(Point const& a, Point const& b) { float x = a.X - b.X, y = a.Y - b.Y, z = a.Z - b.Z; return std::sqrt(x * x + y * y + z * z); }

// TryNavLinkCross's commit.
bool OldCommit(bool swim, bool use, bool chase, std::optional<bool> chain, Path own, Path toFar, Path farSide, Point here, Point far, Point to, float radius)
{
    bool commit = false, chainDecides = false;
    if (own.type != NORMAL && !chase && !swim && chain) { chainDecides = true; commit = *chain; }
    if (!chainDecides && (!own.built || (own.type & (NOPATH | FAR_))))
    {
        commit = true;
        if (use)
        {
            float const farGap = (farSide.type & (NOPATH | FAR_)) ? std::numeric_limits<float>::max() : D(farSide.end, to);
            commit = farGap < D(here, to) - 1.0f;
        }
    }
    else if (!chainDecides && (own.type & INCOMPLETE))
    {
        float const startDist = D(here, to), endDist = D(own.end, to);
        commit = endDist >= startDist - 1.0f;
        if (!commit && !(toFar.type == NORMAL && D(toFar.end, far) <= radius))
        {
            float const farGap = (farSide.type & (NOPATH | FAR_START)) ? std::numeric_limits<float>::max() : D(farSide.end, to);
            commit = farGap < endDist - 1.0f;
        }
    }
    if (swim) commit = true;
    return commit;
}
bool NewCommit(bool swim, bool use, bool chase, std::optional<bool> chain, Path own, Path toFar, Path farSide, Point here, Point far, Point to, float radius)
{
    Walk const w = W(own), f = W(farSide);
    bool const chained = !w.Normal && !chase && !swim && chain;
    switch (TakeOf(swim, chained, chained && *chain, w, use, Gap(here, to), Gap(w.End, to)))
    {
        case Take::No: return false;
        case Take::Yes: return true;
        case Take::AskFarSide: return FarSideTakes(f.NoPath || f.FarFromPoly ? NO_WAY : Gap(f.End, to), Gap(here, to));
        case Take::AskMesh:
            if (MeshCrosses(W(toFar), far, radius)) return false;
            return FarSideTakes(f.NoPath || f.FarStart ? NO_WAY : Gap(f.End, to), Gap(w.End, to));
    }
    return false;
}

// PlanNavChain's search.
struct Dir { Point N, F; int Ni, Fi; bool cool; };
std::vector<int> OldChain(std::vector<Dir> const& dirs, int start, int goal, Point from, Point to)
{
    std::vector<float> dist(dirs.size(), std::numeric_limits<float>::max());
    std::vector<int> parent(dirs.size(), -1);
    std::vector<bool> done(dirs.size(), false);
    for (std::size_t i = 0; i < dirs.size(); ++i)
    {
        if (dirs[i].Ni != start || dirs[i].cool) continue;
        dist[i] = D(dirs[i].N, from) + D(dirs[i].F, dirs[i].N);
    }
    int best = -1; float bestTotal = std::numeric_limits<float>::max();
    for (;;)
    {
        int u = -1;
        for (std::size_t i = 0; i < dirs.size(); ++i)
            if (!done[i] && dist[i] < std::numeric_limits<float>::max() && (u < 0 || dist[i] < dist[u])) u = int(i);
        if (u < 0) break;
        done[u] = true;
        if (dirs[u].Fi == goal)
        {
            float const total = dist[u] + D(to, dirs[u].F);
            if (total < bestTotal) { bestTotal = total; best = u; }
            continue;
        }
        for (std::size_t v = 0; v < dirs.size(); ++v)
        {
            if (done[v] || dirs[v].Ni != dirs[u].Fi || dirs[v].Fi == start) continue;
            float const d = dist[u] + D(dirs[v].N, dirs[u].F) + D(dirs[v].F, dirs[v].N);
            if (d < dist[v]) { dist[v] = d; parent[v] = u; }
        }
    }
    std::vector<int> chain;
    for (int c = best; c >= 0; c = parent[c]) chain.push_back(c);
    std::reverse(chain.begin(), chain.end());
    return chain;
}

int main()
{
    long const N = 2000000;
    long bad = 0, taken = 0;
    std::map<char const*, long> fails;
    auto check = [&](char const* what, bool same) { if (!same) { ++bad; ++fails[what]; } };
    for (long i = 0; i < N; ++i)
    {
        Point const here = P(60), far = P(60), to = P(60);
        Path const own = RandomPath(to), toFar = RandomPath(far), farSide = RandomPath(to);
        float const radius = F(1, 12);
        bool const use = B(), chase = I(0, 3) == 0, swim = I(0, 7) == 0;
        std::optional<bool> chain; if (I(0, 2) == 0) chain = B();
        bool const o = OldCommit(swim, use, chase, chain, own, toFar, farSide, here, far, to, radius);
        taken += o;
        check("commit", o == NewCommit(swim, use, chase, chain, own, toFar, farSide, here, far, to, radius));

        // The approach's own walk.
        {
            bool needs = true; bool const capped = (own.type & INCOMPLETE) && own.polys >= 74; float gap = 0;
            if (own.built && own.type == NORMAL) needs = false;
            else
            {
                gap = (capped || !own.built || (own.type & (NOPATH | FAR_))) ? D(here, to) : D(own.end, to);
                if ((own.type & INCOMPLETE) && own.polys <= 1) gap = D(here, to);
                needs = gap > 5.0f;
            }
            OwnWalk const n = OwnWalkOf(W(own), Gap(here, to), Gap(own.end, to));
            check("own walk", needs == n.NeedsLink && (!needs || (gap == n.Gap && capped == n.Capped)));
        }
        // The walk to the near mouth: 0 none, 1 reaches, 2 the wider search.
        {
            float const end = D(toFar.end, far);
            int old = 1;
            if (toFar.type != NORMAL || end > radius)
                old = (!use || !(toFar.type & INCOMPLETE) || (toFar.type & (NOPATH | NOT_USING))) ? 0 : 2;
            NearWalk const n = NearWalkOf(W(toFar), end, radius, use);
            check("near walk", old == (n == NearWalk::None ? 0 : n == NearWalk::Reaches ? 1 : 2));
        }
        // The held approach's target. Guids: 0 is empty.
        {
            int const a = I(0, 2), t = I(0, 2); bool const ch = B(), asksChase = t != 0 ? true : I(0, 4) == 0;
            float const mx = F(-3, 3), my = F(-3, 3);
            bool const approachUse = (ch && t == 0 && !asksChase) || use;
            bool const chaseSame = a != 0 && a == t, changed = !approachUse && a != t;
            bool const same = !changed && (approachUse || chaseSame || (std::fabs(mx) <= 2.0f && std::fabs(my) <= 2.0f));
            HeldFor const n = HeldForOf(use, ch, asksChase, a != 0, t != 0, a == t, mx, my);
            check("held for", same == n.Same && changed == n.ChaseChanged);
            // Its end: 0 open, 1 probe now, 2 cooldown.
            bool const inMouth = B();
            int const old = changed || ch ? 1 : (!inMouth && !use) ? 2 : 0;
            check("after", old == int(AfterOf(changed, ch, inMouth, use)));
            // Its release.
            int rel = 0; float const botGap = D(here, to), farGap = D(far, to);
            if (own.built && own.type == NORMAL) rel = 1;
            else if (!(own.type & (NOPATH | FAR_)) && !((own.type & INCOMPLETE) && own.polys <= 1) && D(own.end, to) <= 5.0f) rel = 2;
            else if (!ch && farGap >= botGap) rel = 3;
            check("release", rel == int(ReleaseOf(W(own), Gap(own.end, to), ch, farGap, botGap)));
        }
        if (i % 20 == 0)
        {
            std::vector<Dir> dirs; std::vector<Crossing> crossings;
            for (int n = I(0, 10); n > 0; --n)
            {
                Dir d{ P(100), P(100), I(0, 4), I(0, 4), I(0, 4) == 0 };
                if (d.Ni == d.Fi) continue;
                dirs.push_back(d); crossings.push_back({ d.N, d.F, d.Ni, d.Fi, d.cool });
            }
            float total = 0;
            std::vector<int> const old = OldChain(dirs, 0, 4, here, to);
            std::vector<std::size_t> const now = ShortestChain(crossings, 0, 4, here, to, total);
            check("chain", std::equal(old.begin(), old.end(), now.begin(), now.end(), [](int a, std::size_t b) { return std::size_t(a) == b; }));
        }
    }
    std::printf("cases %ld, links taken %ld, differences %ld\n", N, taken, bad);
    for (auto const& [what, n] : fails) std::printf("  %s: %ld\n", what, n);
    return bad != 0;
}
