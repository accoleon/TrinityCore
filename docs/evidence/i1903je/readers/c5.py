B='src/server/game/Bots/'
def sub(f,a,b,n=1):
    s=open(f).read(); assert s.count(a)>=1,(f,a[:70],s.count(a)); open(f,'w').write(s.replace(a,b,n))
sub(B+'BotAIHazard.cpp','''        // The tank's gather walk leaves a small ground area by itself: an escape would turn it back into the pack behind it.
        if (BotPullApproachOrders::GatherWalksThrough(me, hazard))
            continue;''','''        // The tank's gather walk leaves a small ground area by itself: an escape would turn it back into the pack behind it.
        // A member already leaving the area moves by its escape, not by its walk: the escape goes on to its end.
        if (BotPullApproach::WalkLeavesGround(_hazardAvoidActive && hazard.SameAs(_hazardSource, _hazardSpot), sBotLfgMgr->IsPartyTank(me))
            && BotPullApproachOrders::GatherWalksThrough(me, hazard))
            continue;''')
sub(B+'BotPullApproach.h','''    /// Whether \\a point lies in one of \\a grounds.
''','''    /// Whether a bot's walk of a gather may be what takes it out of an area: not the movement of a member's own escape from it
    /// (\\a escaping). The tank's walk goes on whatever else moved it.
    constexpr bool WalkLeavesGround(bool escaping, bool tank) { return tank || !escaping; }

    /// Whether \\a point lies in one of \\a grounds.
''')
sub('tests/game/BotPullApproach.cpp','''    CHECK_FALSE(BotPullApproach::WalksThrough(2.5f, 0.0f));
}
''','''    CHECK_FALSE(BotPullApproach::WalksThrough(2.5f, 0.0f));
}

TEST_CASE("Pull approach: a member's escape from ground is not taken for its walk to the wait point", "[botpullapproach]")
{
    CHECK(BotPullApproach::WalkLeavesGround(false, false));
    CHECK_FALSE(BotPullApproach::WalkLeavesGround(true, false));
    CHECK(BotPullApproach::WalkLeavesGround(true, true));
}
''')
r='contrib/bots/rotations/native/268_brewmaster.dsl'
sub(r,'''when in_combat and knows(322507) and self_deadly and not has_aura(322507) and ready(322507) -> cast 322507
''','''# In the draw a pack that takes half the tank's health within seconds kills it before the 35% rows run: at 60% health or less with
# the projection at 25% or less and no Celestial Infusion shield standing, the wall is cast.
when in_combat and knows(115203) and pull_gather == 1 and self_hp_pct <= 60 and projected_hp_pct <= 25 and not has_aura(1241059) and not has_aura(120954) and ready(115203) -> cast 115203
when in_combat and knows(322507) and self_deadly and not has_aura(322507) and ready(322507) -> cast 322507
''')
sub(r,'''# While the tank draws a chained gather (`pull_gather` 1) Celestial Infusion waits for the stand unless the tank is at 35%
# health.
''','''# While the tank draws a chained gather (`pull_gather` 1) Celestial Infusion waits for the stand unless the tank is at 35%
# health, or at 65% with its projection at half health: the brew is back within seconds of the stand.
when in_combat and knows(1241059) and pull_gather == 1 and self_hp_pct <= 65 and projected_hp_pct <= 50 and not has_aura(1241059) and not has_aura(450711) and ready(1241059) -> cast 1241059
''')
r='contrib/bots/rotations/native/264_restoration.dsl'
sub(r,'''# periodic damage that nobody will dispel and that would leave a quarter of its health or less at its end (`aura_lowest_pct`).
''','''# periodic damage that nobody will dispel and that would leave a quarter of its health or less at its end (`aura_lowest_pct`).
# While the tank draws a chained gather (`pull_gather` 1) it waits for half health: its 120 s cooldown belongs to the stand.
''')
sub(r,'aura_lowest_pct <= 25) and not defensive_held -> cast 108271 self','aura_lowest_pct <= 25) and (pull_gather != 1 or self_hp_pct <= 50) and not defensive_held -> cast 108271 self')
