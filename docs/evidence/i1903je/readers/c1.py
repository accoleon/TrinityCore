import re
B='src/server/game/Bots/'
def sub(f,a,b,n=1):
    s=open(f).read(); assert s.count(a)>=1,(f,a[:60],s.count(a)); open(f,'w').write(s.replace(a,b,n))
sub(B+'BotGatherKit.h','''    enum class Pace
    {''','''    struct LinkSpot
    {
        float X = 0.0f;
        float Y = 0.0f;
        std::size_t Count = 0;      // the members its circle holds; 0: no spot
    };

    /// The spot for a ground effect that shares its members' health: the \\a radius circle round one of \\a points, or round the
    /// middle of two, that holds points[\\a must] and the most of them (ties: the nearer to \\a must). The centre lies within
    /// \\a range of \\a caster. The circle is taken \\a marginYd smaller, for a step the members make as it lands.
    inline LinkSpot BestLink(std::vector<Point> const& points, std::size_t must, Point const& caster, float radius, float range, float marginYd = 1.0f)
    {
        LinkSpot best;
        if (must >= points.size())
            return best;
        float const reach = radius - marginYd;
        float bestYd = 0.0f;
        for (std::size_t i = 0; i < points.size(); ++i)
            for (std::size_t k = i; k < points.size(); ++k)
            {
                float const x = (points[i].X + points[k].X) * 0.5f;
                float const y = (points[i].Y + points[k].Y) * 0.5f;
                float const mustYd = std::hypot(points[must].X - x, points[must].Y - y);
                if (mustYd > reach || std::hypot(caster.X - x, caster.Y - y) > range)
                    continue;
                std::size_t n = 0;
                for (Point const& other : points)
                    if (std::hypot(other.X - x, other.Y - y) <= reach)
                        ++n;
                if (n > best.Count || (n == best.Count && mustYd < bestYd))
                {
                    best = { x, y, n };
                    bestYd = mustYd;
                }
            }
        return best;
    }

    enum class Pace
    {''')
f=B+'BotRotationMgr.cpp'
sub(f,'''        { "ally_cluster_count",      G_AllyClusterCount,     false, 2 },
''','''        { "ally_cluster_count",      G_AllyClusterCount,     false, 2 },
        // The spot within the second argument's yards of the bot whose first argument's yard circle holds the party's lowest
        // member and the most others (`FindAllyLink`): as a `cast_at` target the spell lands on the spot itself, and that count.
        { "ally_link",               G_AllyLink,             false, 2 },
        { "ally_link_count",         G_AllyLinkCount,        false, 2 },
''')
sub(f,'''        { "ally_cluster",            TargetKind::PointerGate },
''','''        { "ally_cluster",            TargetKind::PointerGate },
        { "ally_link",               TargetKind::PointerGate },
''')
sub(B+'BotRotationMgrInternal.h','G_AllyCluster, G_AllyClusterCount,','G_AllyCluster, G_AllyClusterCount, G_AllyLink, G_AllyLinkCount,')
sub(f,'''                case G_EnemyCluster:
                case G_EnemyClusterCount:''','''                case G_AllyLink:
                case G_AllyLinkCount:
                {
                    if (node.Args.size() < 2)
                        return gate == G_AllyLink ? Value::Unit_(nullptr) : Value::Num(0);
                    Position spot;
                    int64 const count = FindAllyLink(bot, float(EvalNumber(*node.Args[0], ctx, element)),
                        float(EvalNumber(*node.Args[1], ctx, element)), spot);
                    return gate == G_AllyLink ? Value::Unit_(count ? bot : nullptr) : Value::Num(count);
                }
                case G_EnemyCluster:
                case G_EnemyClusterCount:''')
sub(f,'''        /// The enemies within \\a range of \\a bot that fight (alive,''','''        int64 FindAllyLink(Player* bot, float radius, float range, Position& spot)
        {
            Group* const group = bot->GetGroup();
            if (!group)
                return 0;
            std::vector<BotGatherKit::Point> points;
            std::size_t lowest = 0;
            float lowestPct = std::numeric_limits<float>::max();
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (!member || !member->IsAlive() || !member->IsInMap(bot) || !bot->IsWithinDistInMap(member, range + radius))
                    continue;
                points.push_back({ member->GetPositionX(), member->GetPositionY(), bot->GetExactDist2d(member), true });
                if (member->GetHealthPct() < lowestPct)
                {
                    lowestPct = member->GetHealthPct();
                    lowest = points.size() - 1;
                }
            }
            BotGatherKit::LinkSpot const best = BotGatherKit::BestLink(points, lowest, { bot->GetPositionX(), bot->GetPositionY() }, radius, range);
            if (!best.Count)
                return 0;
            float z = bot->GetMap()->GetHeight(bot->GetPhaseShift(), best.X, best.Y, bot->GetPositionZ() + 5.0f, true, 30.0f);
            if (!std::isfinite(z) || z <= INVALID_HEIGHT)
                z = bot->GetPositionZ();
            if (!bot->IsWithinLOS(best.X, best.Y, z + 2.0f))
            {
                // No sight of the middle: the bot's own place.
                spot = bot->GetPosition();
                return AlliesAround(bot, spot, radius);
            }
            spot.Relocate(best.X, best.Y, z);
            return int64(best.Count);
        }

        /// The enemies within \\a range of \\a bot that fight (alive,''')
g=B+'BotRotationMgrDsl.cpp'
sub(g,'''        SpellCastResult const result = castId == spellId
            ? bot->CastSpell(static_cast<WorldObject*>(castTarget), spellId)
''','''        // `ally_link` names a spot, not a member: the spell lands there.
        std::optional<Position> linkSpot;
        if (action.Kind == BotRotationDsl::ActionKind::CastAt && action.TargetExpr)
            linkSpot = AllyLinkSpot(*action.TargetExpr, ctx);
        SpellCastResult const result = linkSpot ? bot->CastSpell(*linkSpot, castId, CastSpellExtraArgs(castFlags)) : castId == spellId
            ? bot->CastSpell(static_cast<WorldObject*>(castTarget), spellId)
''')
