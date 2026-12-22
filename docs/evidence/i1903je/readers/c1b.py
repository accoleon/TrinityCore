B='src/server/game/Bots/'
def sub(f,a,b,n=1):
    s=open(f).read(); assert s.count(a)>=1,(f,a[:60],s.count(a)); open(f,'w').write(s.replace(a,b,n))
f=B+'BotRotationMgr.cpp'
sub(f,'''    bool TargetPicksOnIncoming(Expr const& node)
''','''    std::optional<Position> AllyLinkSpot(Expr const& node, Context& ctx)
    {
        if (node.Type != Expr::Kind::Gate || node.Gate != G_AllyLink || node.Args.size() < 2)
            return std::nullopt;
        Position spot;
        if (!FindAllyLink(ctx.Bot, float(EvalNumber(*node.Args[0], ctx, nullptr)), float(EvalNumber(*node.Args[1], ctx, nullptr)), spot))
            return std::nullopt;
        return spot;
    }

    bool TargetPicksOnIncoming(Expr const& node)
''')
sub(f,'''        int64 FindAllyLink(Player* bot,''','''        /// `ally_link(radius, range)`: the \\a spot whose circle holds the party's member with the least health and the most others
        /// (`BotGatherKit::BestLink`); returns how many it holds (0: none).
        int64 FindAllyLink(Player* bot,''')
sub(B+'BotRotationMgrDsl.cpp','linkSpot = AllyLinkSpot(','linkSpot = BotRotationDsl::AllyLinkSpot(')
sub('contrib/bots/rotation-dsl/dsl_vocab.py','''    "ally_cluster_count":          ("int",  2),
''','''    "ally_cluster_count":          ("int",  2),
    # The spot within Args[1] yd of the bot whose Args[0]-yard circle holds the member with the least health and the most
    # others (a `cast_at` target: the spell lands on the spot), and that member count.
    "ally_link":                   ("ptr",  2),
    "ally_link_count":             ("int",  2),
''')
r='contrib/bots/rotations/native/264_restoration.dsl'
s=open(r).read()
L='ally_link_count(10, 40) >= 2'
A='-> cast_at 98008 at ally_link(10, 40)'
s=s.replace('include _kits/group_cd.dsl 98008\n',f'''# Spirit Link Totem 98008 evens the health of the members within 10 yd of it: it goes where its circle holds the lowest
# member and the most others, and is kept while that is one member alone. The rows below are the `group_cd` kits' with that spot.
when knows(98008) and ready(98008) and deadly_count >= group_cooldown_members and not group_cooldown_claimed and {L} {A}
''')
s=s.replace('include _kits/group_cd_party.dsl 98008 220\n',f'when knows(98008) and ready(98008) and in_combat and group_members < 10 and pull_gather != 1 and party_incoming_pct(6000) >= 220 and not group_cooldown_claimed and {L} {A}\n')
s=s.replace('include _kits/group_cd_assigned.dsl 98008\n',f'when assigned_group_cooldown_spell == 98008 and ready(98008) and not group_cooldown_claimed and {L} {A}\n')
s=s.replace('include _kits/group_cd_raid.dsl 98008 70 5\n',f'when knows(98008) and ready(98008) and in_combat and group_members >= 10 and (raid_cooldown_window or count(party_members, hp_pct <= 70) >= 5) and not group_cooldown_claimed and {L} {A}\n')
s=s.replace('>= 20) >= 2 -> cast 98008',f'>= 20) >= 2 and {L} {A}')
open(r,'w').write(s)
t='tests/game/BotGatherKit.cpp'
open(t,'a').write('''
TEST_CASE("BotGatherKit: a health link lands between the lowest member and the others", "[bots][gather]")
{
    using BotGatherKit::BestLink;
    BotGatherKit::Point const caster{ 0.0f, 0.0f };
    // The healer (lowest) stands 14 yd from the tank and two melee members: round any of them the circle misses the other side.
    std::vector<BotGatherKit::Point> const stand = { { 0.0f, 0.0f }, { 14.0f, 0.0f }, { 15.0f, 1.0f }, { 14.0f, 2.0f } };
    BotGatherKit::LinkSpot const link = BestLink(stand, 0, caster, 10.0f, 40.0f);
    REQUIRE(link.Count == 4);
    REQUIRE(std::hypot(link.X, link.Y) <= 9.0f);
    // The lowest member is always inside, the larger group elsewhere is not chosen.
    std::vector<BotGatherKit::Point> const apart = { { 0.0f, 0.0f }, { 5.0f, 0.0f }, { 35.0f, 0.0f }, { 36.0f, 0.0f }, { 37.0f, 0.0f } };
    REQUIRE(BestLink(apart, 0, caster, 10.0f, 40.0f).Count == 2);
    REQUIRE(BestLink(apart, 3, caster, 10.0f, 40.0f).Count == 3);
    // Out of the caster's range, or nobody near: one member at most.
    REQUIRE(BestLink(apart, 3, caster, 10.0f, 20.0f).Count == 0);
    REQUIRE(BestLink({ { 0.0f, 0.0f }, { 30.0f, 0.0f } }, 0, caster, 10.0f, 40.0f).Count == 1);
    REQUIRE(BestLink({}, 0, caster, 10.0f, 40.0f).Count == 0);
}
''')
