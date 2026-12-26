// One wave of recorded touch circles played by the planner of the namespace SOAK: returns the circles nobody touched.
static std::vector<uint64> Play(Wave const& wave, std::string* trace)
{
    BotOrder::Board board; SOAK::State state; SOAK::Lane lane{ board, state }; SOAK::Config config;
    ObjectGuid const party = G(900);
    std::vector<SOAK::Member> members;
    std::map<uint64, std::pair<float, float>> home;
    std::map<uint64, uint32> stacks, until, began;
    for (Who const& who : wave.Members)
    {
        SOAK::Member m;
        m.Guid = G(who.Id); m.Name = who.Name; m.Party = party; m.Tank = who.Role == 'T'; m.Healer = who.Role == 'H';
        m.X = who.X; m.Y = who.Y; m.RunSpeed = wave.Speed; m.HealthPct = who.Hp; m.WorkX = wave.BossX; m.WorkY = wave.BossY;
        m.WorkYd = who.Role == 'R' || who.Role == 'H' ? 40.0f : 8.0f; m.WorkStands = who.Role == 'R'; m.HealPctPerSec = 2.0f;
        home[who.Id] = { who.X, who.Y };
        stacks[who.Id] = who.Stacks; until[who.Id] = who.LeftMs;
        members.push_back(m);
    }
    std::set<uint64> touched, left;
    constexpr uint32 Base = 100000, Step = 100, Aura = 1234846;
    for (uint32 t = 0; t <= wave.EndMs; t += Step)
    {
        SOAK::Snapshot snap; snap.NowMs = Base + t; snap.Parties = { party };
        for (Circle const& c : wave.Circles)
        {
            if (touched.count(c.Id) || c.SpawnMs > int64(t)) continue;
            if (c.EndMs <= int64(t)) { left.insert(c.Id); continue; }
            SOAK::Cast cast; cast.Party = party; cast.Caster = G(c.Id); cast.CastId = G(c.Id); cast.CasterEntry = 241812; cast.Spell = 1234740;
            cast.X = c.X; cast.Y = c.Y; cast.Radius = 2.0f; cast.RuleSoakers = 1; cast.AtCaster = true; cast.Standing = true; cast.PreferLowAura = Aura;
            cast.RemainingMs = int32(c.EndMs - int64(t)); cast.AgeMs = uint32(int64(t) - c.SpawnMs);
            snap.Casts.push_back(cast);
        }
        for (SOAK::Member& m : members)
        {
            uint64 const id = Low(m.Guid);
            if (until[id] <= t) stacks[id] = 0;
            m.AuraStacks = { { Aura, stacks[id] } };
            m.Hits.clear(); m.Touches.clear();
            if (wave.HitMs > int64(t)) { SOAK::PartyHit hit; hit.InMs = uint32(wave.HitMs - int64(t)); hit.LossPct = wave.LossPct; m.Hits.push_back(hit); }
            SOAK::TouchAura a; a.Aura = Aura; a.Stacks = stacks[id]; a.LeftMs = until[id] > t ? until[id] - t : 0; a.DurationMs = 12000; a.PeriodMs = 1000; a.TickPct = wave.TickPct;
            m.Touches.push_back(a);
        }
        snap.Members = members;
        if (!t)
        {
            std::vector<SOAK::Order> given;
            for (Who const& who : wave.Members)
                if (SOAK::Cast const* const cast = snap.FindCast(G(who.Held), G(who.Held)))
                {
                    SOAK::Order order; order.Kind = BotOrder::OrderKind::Soak; order.Bot = G(who.Id); order.BotName = who.Name; order.Party = party; order.Spell = cast->Spell;
                    order.Soak.Caster = cast->Caster; order.Soak.CastId = cast->CastId; order.Soak.X = cast->X; order.Soak.Y = cast->Y; order.Soak.Radius = 2.0f;
                    order.Soak.LandMs = Base + uint32(cast->RemainingMs); order.Soak.Rank = 1; order.Soak.Planned = 1;
                    given.push_back(order);
                }
            lane.Commit(snap, given);
        }
        lane.Sweep(snap, config);
        std::vector<SOAK::Gathering> gathering;
        lane.Commit(snap, SOAK::PlanSoaks(snap, lane, config, &gathering));
        lane.SetGathering(gathering);
        std::vector<std::pair<uint64, uint64>> acks;
        for (auto const& order : lane.Orders()) if (order.State == BotOrder::OrderState::Issued) acks.emplace_back(order.Id, Low(order.Bot));
        for (auto const& [id, bot] : acks)
        {
            board.Ack(id, BotOrder::Reason::None, Base + t); lane.Fire(id, Base + t);
            if (trace) for (auto const& order : lane.Orders()) if (order.Id == id)
                *trace += "  " + std::to_string(t) + " " + order.BotName + " -> " + std::to_string(Low(order.Soak.CastId)) + " " + std::to_string(int(order.Soak.DistanceYd)) + " yd, " + std::to_string(int64(order.Soak.LandMs) - int64(Base + t)) + " ms left\n";
        }
        for (SOAK::Member& m : members)
        {
            uint64 const id = Low(m.Guid);
            auto const* order = lane.OpenOrderOf(m.Guid);
            float const toX = order ? order->Soak.X : home[id].first, toY = order ? order->Soak.Y : home[id].second;
            float const yd = std::hypot(toX - m.X, toY - m.Y), go = wave.Speed * float(Step) / 1000.0f;
            if (yd <= go) { m.X = toX; m.Y = toY; } else { m.X += (toX - m.X) / yd * go; m.Y += (toY - m.Y) / yd * go; }
            for (SOAK::Cast const& cast : snap.Casts)
                if (uint64 const c = Low(cast.CastId); !touched.count(c) && std::hypot(cast.X - m.X, cast.Y - m.Y) <= 2.0f)
                {
                    touched.insert(c); ++stacks[id]; until[id] = t + 12000;
                    lane.Land(cast.Caster, cast.CastId, { m.Guid }, Base + t);
                    if (trace) *trace += "  " + std::to_string(t) + " " + m.Name + " touches " + std::to_string(c) + "\n";
                }
        }
    }
    return { left.begin(), left.end() };
}
