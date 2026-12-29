/*
 * Player bots (local/out-of-tree), see BotTargetMgr.h.
 */
#include "BotTargetMgr.h"
#include "BotConfig.h"
#include "BotAI.h"
#include "BotAggroMap.h"
#include "BotEventLog.h"
#include "BotHuntDanger.h"
#include "BotPerf.h"
#include "BotQuestMgr.h"
#include "BotRotationMgr.h"
#include "BotSteer.h"
#include "BotTravelMgr.h"
#include "CellImpl.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "DatabaseEnv.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "Log.h"
#include "Map.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "PathGenerator.h"
#include "Pet.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "StringFormat.h"
#include "TemporarySummon.h"
#include "Timer.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <string_view>
#include <set>

namespace
{
    // How long a creature the bot hits may stay unharmed while fighting no one before the bot gives up on its entry.
    constexpr uint32 BOT_UNHARMED_GIVE_UP_MS = 10000;

    // The no-path total (`BotTargetState::NoPath`): the most one tick adds, and the unbroken time in melee with
    // a path that starts it over (longer than the moment between an engage and the first chase tick).
    constexpr uint32 BOT_NO_PATH_MAX_TICK_MS = 1000;
    constexpr uint32 BOT_NO_PATH_RESET_MS = 2000;
    // Ticks that engage a creature this far apart are not one unbroken approach to it.
    constexpr uint32 BOT_UNHIT_AWAY_MS = 2000;

    using BotRotationDsl::Element;
    using BotRotationDsl::ElementFact;
    using BotRotationDsl::BotFact;
    using BotRotationDsl::Set;

    constexpr float OBJECTIVE_SEARCH_RANGE = 120.0f;   // the quest controller's creature search
    constexpr uint32 SAMPLE_INTERVAL_MS = 200;
    // Height between the bot and an unseen creature past which the creature stands on another floor (a deck, a
    // ledge): the ship decks of Two By Sea lie 5-7 yd apart.
    constexpr float IN_THE_WAY_FLOOR_DZ = 4.5f;
    // Home spots this close together are one pack: a creature here fights beside the others when one is pulled.
    constexpr float BOT_GRAB_PACK_YD = 15.0f;

    char const* const SITUATION_NAMES[] = { "travelling", "objective_area", "grinding", "grab_and_go", "approach" };

    // The block every situation plays when no strategy maps it (an empty or missing table): the
    // same text `contrib/bots/rotations/_targeting/` ships, so a stack without the rows still fights.
    char const* const BUILTIN_CLEAR =
        "when any(attackers, true) -> engage lowest_hp(attackers, distance <= reach + 5)\n"
        "when any(attackers, true) -> engage nearest(attackers, true)\n"
        "when any(party_fights, true) -> engage nearest(party_fights, true)\n"
        "when not in_combat and self_hp_pct < 80 -> rest ready\n"
        "when not in_combat and (self_mana_pct < 60 or drinking) -> rest ready\n"
        "when any(in_range, pack <= 1) -> engage edge(in_range, pack <= 1)\n"
        "when not in_combat and any(in_the_way, pack <= 1) -> engage edge(in_the_way, pack <= 1)\n"
        "when not in_combat and any(objectives, pack <= 1) -> engage edge(objectives, pack <= 1)\n"
        "when not in_combat and self_hp_pct < 95 -> rest 95\n"
        "when any(in_range, true) -> engage edge(in_range, true)\n"
        "when not in_combat and any(in_the_way, true) -> engage edge(in_the_way, true)\n"
        "when not in_combat and any(objectives, true) -> engage edge(objectives, true)\n";
    char const* const BUILTIN_TRAVEL =
        "when caught -> engage lowest_hp(attackers, distance <= reach + 5)\n"
        "when caught -> engage nearest(attackers, true)\n"
        "when any(party_fights, true) -> engage nearest(party_fights, true)\n"
        "when not in_combat and self_hp_pct < 80 and any(objectives, distance <= 30) -> rest 80\n"
        "when any(objectives, distance <= 30) -> engage nearest(objectives, distance <= 30)\n";

    // The same text `contrib/bots/rotations/_targeting/grab_and_go.dsl` ships.
    char const* const BUILTIN_GRAB =
        "when not leaving and any(attackers, true) -> engage lowest_hp(attackers, distance <= reach + 5)\n"
        "when not leaving and any(attackers, true) -> engage nearest(attackers, true)\n"
        "when not leaving and any(party_fights, true) -> engage nearest(party_fights, true)\n"
        "when not in_combat and self_hp_pct < 80 -> rest ready\n"
        "when not in_combat and (self_mana_pct < 60 or drinking) -> rest ready\n"
        "when not leaving and any(objectives, true) -> engage nearest(objectives, true)\n";

    // The approach block - the rules of `contrib/bots/rotations/_targeting/approach.dsl`: answer what is on the
    // bot, rest to 95%, hold while the lane planner holds (`approach_hold`), then pull the lane's pullable creatures
    // (in_the_way is the lane's set) one at a time from the edge, only out of combat.
    char const* const BUILTIN_APPROACH =
        "when any(attackers, true) -> engage lowest_hp(attackers, distance <= reach + 5)\n"
        "when any(attackers, true) -> engage nearest(attackers, true)\n"
        "when any(party_fights, true) -> engage nearest(party_fights, true)\n"
        "when not in_combat and self_hp_pct < 95 -> rest 95\n"
        "when not in_combat and (self_mana_pct < 60 or drinking) -> rest ready\n"
        "when approach_hold -> noop\n"
        "when not in_combat and any(in_the_way, true) -> engage edge(in_the_way, true)\n";

    // An attacker that has been in melee of a leaving bot and faster than it for this long has
    // caught it (`fight_back`). The leaving starts in melee of what is on the bot, so the class kit's
    // crowd control and escape (one rotation tick later) must get to act before the speed test counts.
    constexpr uint32 LEAVE_OUTRUN_GRACE_MS = 1500;

    // A travelling break-off walks away until nothing is on the bot (the creature gives up the chase past its
    // leash from home, which a creature the bot never struck keeps). Past this long it fights what caught it.
    constexpr uint32 TRAVEL_LEAVE_MAX_MS = 30000;
    // Travelling break-offs on one step before the step goes down the step-failure path: the walk resumes on the
    // same way and meets the same creatures again.
    constexpr uint32 TRAVEL_MAX_BREAK_OFFS = 3;

    /// A drop-combat or immunity aura (Divine Shield, Vanish's stealth, Feign Death, Invisibility):
    /// a leaving bot under one is not caught, whatever stands in melee of it.
    bool HasEscapeAura(Player* bot)
    {
        return bot->HasAuraType(SPELL_AURA_FEIGN_DEATH) || bot->HasAuraType(SPELL_AURA_MOD_STEALTH)
            || bot->HasAuraType(SPELL_AURA_MOD_INVISIBILITY) || bot->HasAuraType(SPELL_AURA_SCHOOL_IMMUNITY)
            || bot->HasAuraType(SPELL_AURA_DAMAGE_IMMUNITY);
    }

    /// The creature the step's item pulled, while it lives and fights. It can turn to another player who used the same
    /// item on it, and its death credits only those who harmed it.
    Creature* ItemFightOf(Player* bot, BotTargetHints const& hints)
    {
        Creature* const pulled = hints.ItemFight.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*bot, hints.ItemFight);
        return pulled && pulled->IsAlive() && bot->IsInCombatWith(pulled) && bot->IsValidAttackTarget(pulled) ? pulled : nullptr;
    }

    /// The live attackers on the bot, their count and the highest level above the bot.
    uint32 LiveAttackers(Player* bot, int32* maxLevelDiff = nullptr)
    {
        uint32 count = 0;
        int32 maxDiff = std::numeric_limits<int32>::min();
        for (Unit* attacker : bot->getAttackers())
        {
            if (!attacker || !attacker->IsAlive())
                continue;
            ++count;
            maxDiff = std::max(maxDiff, int32(attacker->GetLevelForTarget(bot)) - int32(bot->GetLevel()));
        }
        if (maxLevelDiff)
            *maxLevelDiff = count ? maxDiff : 0;
        return count;
    }

    bool OwnedByPlayer(Unit const* unit)
    {
        return unit->GetCharmerOrOwnerPlayerOrPlayerItself() != nullptr;
    }

    /// The bot, its pet or one of its party: a fight they are in is not "someone else's".
    bool IsOurs(Player* bot, Unit const* unit)
    {
        if (!unit)
            return false;
        if (unit == bot || unit->GetCharmerOrOwnerGUID() == bot->GetGUID())
            return true;
        Player const* const player = unit->GetCharmerOrOwnerPlayerOrPlayerItself();
        return player && (player == bot || (bot->GetGroup() && player->GetGroup() == bot->GetGroup()));
    }

    /// A creature a bot may take on at all: alive, a fighting creature, attackable, and not in
    /// another player's fight (one fighting a guard or a quest ally is fair game). \a eventActors:
    /// the entries of the scripted event the bot is in the act phase of - those are fought even in
    /// another player's fight (the event's script credits every player on their tap lists).
    /// \a objectiveEntries: the step's objective creatures - a critter among them is fought (its
    /// loot holds the step's item), any other critter is not, and one of them is joined in another player's fight when
    /// BotHunt::Joinable says so.
    bool Fightable(Player* bot, Creature* c, std::vector<uint32> const* eventActors = nullptr,
        std::vector<uint32> const* objectiveEntries = nullptr)
    {
        if (!c || !c->IsAlive() || c->IsTotem() || c->IsInEvadeMode())
            return false;
        bool const objective = objectiveEntries
            && std::find(objectiveEntries->begin(), objectiveEntries->end(), c->GetEntry()) != objectiveEntries->end();
        if (c->IsCritter() && !objective)
            return false;
        // A creature shown by an invisible model is scenery (a spell's visual, a trigger): its AI drops every fight
        // it enters and it heals back out of combat, so only the step's own objective or event entry is fought.
        if (c->HasInvisibleModel() && !objective
            && !(eventActors && std::find(eventActors->begin(), eventActors->end(), c->GetEntry()) != eventActors->end()))
            return false;
        if (CreatureTemplate const* const info = c->GetCreatureTemplate())
            if (info->type == CREATURE_TYPE_NON_COMBAT_PET || info->type == CREATURE_TYPE_TOTEM)
                return false;
        if (OwnedByPlayer(c) || !bot->IsValidAttackTarget(c))
            return false;
        if (Unit* const victim = c->GetVictim())
            if (victim->GetCharmerOrOwnerPlayerOrPlayerItself() && !IsOurs(bot, victim) && !(objective && BotHunt::Joinable(c))
                && !(eventActors && std::find(eventActors->begin(), eventActors->end(), c->GetEntry()) != eventActors->end()))
                return false;
        return true;
    }

    // A cached walk distance is reused while neither end moved this far and it is this young.
    constexpr float WALK_CACHE_MOVE_YD = 5.0f;
    constexpr uint32 WALK_CACHE_MS = 3000;
    constexpr size_t WALK_CACHE_MAX = 64;

    /// The navmesh walk distance from the bot to \a unit, in the yards `GetDistance` counts (the two
    /// combat reaches off), so a walk is never shorter than the straight line. Without a complete path
    /// (BotSteer::CompleteWalkYards) it is the walk over an authored link the steering crosses (BotSteer::LinkWalkYards),
    /// infinite when there is none. A NORMAL | NOT_USING_PATH answer (a swimming or flying bot, a map without
    /// mmaps) is the straight line the movement itself takes.
    float WalkDistance(Player* bot, Unit* unit, BotTargetState& state, uint32 now)
    {
        float const bx = bot->GetPositionX(), by = bot->GetPositionY(), bz = bot->GetPositionZ();
        float const ux = unit->GetPositionX(), uy = unit->GetPositionY(), uz = unit->GetPositionZ();
        auto const moved = [](float ax, float ay, float az, float cx, float cy, float cz)
        {
            float const dx = ax - cx, dy = ay - cy, dz = az - cz;
            return dx * dx + dy * dy + dz * dz > WALK_CACHE_MOVE_YD * WALK_CACHE_MOVE_YD;
        };
        auto const itr = state.WalkCache.find(unit->GetGUID());
        if (itr != state.WalkCache.end())
        {
            BotTargetState::WalkEntry const& e = itr->second;
            if (e.Map == bot->GetMapId() && now - e.Ms < WALK_CACHE_MS && !moved(bx, by, bz, e.BotX, e.BotY, e.BotZ)
                && !moved(ux, uy, uz, e.X, e.Y, e.Z))
            {
                ++state.WalkHits;
                return e.Yd;
            }
        }
        ++state.WalkQueries;

        G3D::Vector3 const to(ux, uy, uz);
        PathGenerator path(bot);
        path.CalculatePath(ux, uy, uz, false);
        float yd = BotSteer::CompleteWalkYards(path, to);
        if (!std::isfinite(yd))
            yd = BotSteer::LinkWalkYards(bot, to);
        if (std::isfinite(yd))
            yd = std::max(yd - bot->GetCombatReach() - unit->GetCombatReach(), bot->GetDistance(unit));

        if (state.WalkCache.size() >= WALK_CACHE_MAX)
        {
            for (auto e = state.WalkCache.begin(); e != state.WalkCache.end();)
                e = now - e->second.Ms >= WALK_CACHE_MS ? state.WalkCache.erase(e) : std::next(e);
            if (state.WalkCache.size() >= WALK_CACHE_MAX)
                state.WalkCache.clear();
        }
        state.WalkCache[unit->GetGUID()] = BotTargetState::WalkEntry{ yd, now, bot->GetMapId(), bx, by, bz, ux, uy, uz };
        return yd;
    }

    // A grind looks at the nearest creatures first, and at no more of them than this.
    constexpr size_t GRIND_WALKS_TRIED = 16;
    constexpr size_t GRIND_WALKS_ENOUGH = 6;

    /// The nearest of \a creatures the bot can walk to, nearest first by the straight line.
    std::vector<Creature*> WalkableNearest(Player* bot, std::vector<Creature*> creatures, BotTargetState& state, uint32 now)
    {
        std::ranges::sort(creatures, {}, [bot](Creature const* c) { return bot->GetExactDistSq(c); });
        std::vector<Creature*> walkable;
        for (size_t i = 0; i < creatures.size() && i < GRIND_WALKS_TRIED && walkable.size() < GRIND_WALKS_ENOUGH; ++i)
            if (std::isfinite(WalkDistance(bot, creatures[i], state, now)))
                walkable.push_back(creatures[i]);
        return walkable;
    }

    /// A fightable creature worth a fight nobody asked for: hostile unless it is an objective, gives experience or honor,
    /// is at most \a above levels over the bot, and is no boss, nor an elite for a bot without a group.
    bool WorthFighting(Player* bot, Creature* c, bool objective, int32 above, std::vector<uint32> const* eventActors = nullptr)
    {
        return Fightable(bot, c, eventActors) && !c->isWorldBoss()
            && (objective || c->IsHostileTo(bot))
            && bot->isHonorOrXPTarget(c)
            && int32(c->GetLevelForTarget(bot)) <= int32(bot->GetLevel()) + above
            && (!c->IsElite() || bot->GetGroup());
    }

    struct CreatureCheck
    {
        WorldObject const* Center;
        float Range;
        bool operator()(Unit* unit) const
        {
            return unit && unit->GetTypeId() == TYPEID_UNIT && unit->IsAlive() && Center->IsWithinDist(unit, Range);
        }
    };

    std::vector<Unit*> CreaturesAround(WorldObject* center, float range)
    {
        std::vector<Unit*> units;
        CreatureCheck check{ center, range };
        Trinity::UnitListSearcher searcher(center->GetPhaseShift(), units, check);
        Cell::VisitAllObjects(center, searcher, range);
        return units;
    }

    /// The facts one decision reads: the candidate sets, built once, and the element facts.
    class TargetFacts : public BotRotationDsl::TargetSource
    {
    public:
        TargetFacts(Player* bot, BotTargetHints const& hints, bool caught, bool leaving, BotTargetState& state, uint32 now)
            : _bot(bot), _hints(hints), _caught(caught), _leaving(leaving), _excluded(state.Excluded), _state(state), _now(now),
              _base(sBotRotationMgr->DslSource())
        {
            for (uint32 entry : hints.Entries)
                _objectiveEntries.insert(entry);
            for (uint32 entry : hints.StickyEntries)
                _objectiveEntries.insert(entry);

            float const standOff = BotAI::ResolveEngageStandOff(bot);
            _reach = standOff > 0.0f ? standOff : 5.0f;
            _ranged = standOff > 0.0f;

            for (uint32 entry : hints.Protected)
                _protected.insert(entry);

            BuildAttackers();
            BuildPartyFights();
            // A held bot (a scripted event's point, an escort) answers attackers and nothing else; a
            // grind fights the grind area, never the step's own (too high) objectives.
            if (!hints.HoldPosition && hints.Hunt)
            {
                // The hunt chose one creature of the whole area: it is the only pull besides what blocks the lane to it.
                Creature* const prey = hints.HuntTarget.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*bot, hints.HuntTarget);
                if (Fightable(bot, prey, &hints.EventActors, &hints.Entries) && !_excluded.count(prey->GetGUID()))
                {
                    _objectives.push_back(prey);
                    if (InRangeOfSpot(prey))
                        _inRange.push_back(prey);
                }
                if (hints.Approach && state.Situation == BotSituation::Approach)
                    BuildInTheWay();
            }
            else if (!hints.HoldPosition)
            {
                if (!hints.Grinding)
                    BuildObjectives();
                BuildInTheWay();
                // The objectives a ranged posture can open on from where it stands.
                for (Unit* unit : _objectives)
                    if (InRangeOfSpot(unit))
                        AddUnique(_inRange, unit);
            }
        }

        std::vector<Unit*> const& Attackers() const { return _attackers; }
        size_t InTheWayCount() const { return _inTheWay.size(); }
        size_t InRangeCount() const { return _inRange.size(); }
        size_t ObjectiveCount() const { return _objectives.size(); }
        size_t PartyFightCount() const { return _partyFights.size(); }
        bool IsObjectiveEntry(uint32 entry) const { return _objectiveEntries.count(entry) != 0; }
        float Reach() const { return _reach; }
        bool IsPartyFight(Unit* unit) const { return std::find(_partyFights.begin(), _partyFights.end(), unit) != _partyFights.end(); }
        /// A creature of an entry the bot gave up on as unharmed this step (never one of the step's objectives).
        bool ExcludedEntry(Creature const* c) const { return _state.ExcludedEntries.count(c->GetEntry()) && !IsObjectiveEntry(c->GetEntry()); }

        Unit* UnitFor(Player* bot, Unit* victim, BotRotationDsl::TargetKind kind, uint8 healBandPct, uint32 healSpellId) const override
        {
            if (kind == BotRotationDsl::TargetKind::Attacker)
                return Nearest(_attackers);
            return _base.UnitFor(bot, victim, kind, healBandPct, healSpellId);
        }

        uint32 EnemiesWithin(Player* bot, WorldObject* center, float range) const override
        {
            return _base.EnemiesWithin(bot, center, range);
        }

        void CollectSet(Player* bot, Unit* victim, Set set, std::vector<Element>& out) const override
        {
            std::vector<Unit*> const* units = nullptr;
            switch (set)
            {
                case Set::Attackers:
                case Set::FightableAttackers: units = &_attackers; break;
                case Set::InTheWay:           units = &_inTheWay; break;
                case Set::Objectives:         units = &_objectives; break;
                case Set::PartyFights:        units = &_partyFights; break;
                case Set::InRange:            units = &_inRange; break;
                default:
                    _base.CollectSet(bot, victim, set, out);
                    return;
            }
            out.clear();
            for (Unit* unit : *units)
                out.push_back(Element{ unit, nullptr });
        }

        Unit* LowestHpOnMapFiltered(Player* bot, uint8 role, float range, uint32 mapId) const override
        {
            return _base.LowestHpOnMapFiltered(bot, role, range, mapId);
        }

        Unit* PeelTargetFiltered(Player* bot, float range) const override
        {
            return _base.PeelTargetFiltered(bot, range);
        }

        int64 ElementFactOf(Player* bot, Unit* unit, ElementFact fact) const override
        {
            switch (fact)
            {
                case ElementFact::Distance:    return int64(bot->GetDistance(unit));
                case ElementFact::Pack:        return PackOf(unit);
                case ElementFact::IsObjective: return unit->GetTypeId() == TYPEID_UNIT && IsObjectiveEntry(unit->GetEntry()) ? 1 : 0;
            }
            return 0;
        }

        int64 BotFactOf(Player* /*bot*/, BotFact fact) const override
        {
            switch (fact)
            {
                case BotFact::Caught: return _caught ? 1 : 0;
                case BotFact::Reach:  return int64(_reach);
                case BotFact::Leaving: return _leaving ? 1 : 0;
                case BotFact::ApproachHold: return _state.LaneHold ? 1 : 0;
            }
            return 0;
        }

    private:
        Unit* Nearest(std::vector<Unit*> const& units) const
        {
            Unit* best = nullptr;
            float bestDistance = 0.0f;
            for (Unit* unit : units)
            {
                float const distance = _bot->GetDistance(unit);
                if (!best || distance < bestDistance)
                {
                    best = unit;
                    bestDistance = distance;
                }
            }
            return best;
        }

        void AddUnique(std::vector<Unit*>& out, Unit* unit) const
        {
            if (std::find(out.begin(), out.end(), unit) == out.end())
                out.push_back(unit);
        }

        // The live enemies on the bot, its pet and its other summons - the fight it is already in.
        void BuildAttackers()
        {
            auto const take = [this](Unit* owner)
            {
                for (Unit* attacker : owner->getAttackers())
                {
                    Creature* const c = attacker ? attacker->ToCreature() : nullptr;
                    if (c && c->IsAlive() && !OwnedByPlayer(c) && _bot->IsValidAttackTarget(c))
                        AddUnique(_attackers, c);
                }
            };
            take(_bot);
            for (Unit* const summon : _bot->m_Controlled)
                if (summon && summon->IsInMap(_bot))
                    take(summon);

            if (Creature* const pulled = ItemFightOf(_bot, _hints))
                AddUnique(_attackers, pulled);

            // The summons of the step's own event (the waves a quest NPC sends at the bot) are fought before anything
            // else on the bot: their death moves the event on, an incidental attacker's does not.
            if (std::ranges::any_of(_attackers, [this](Unit* unit) { return BotTargetMgr::IsStepEventSummon(unit, _hints.GroupNpcs, _hints.GroupKills); }))
                std::erase_if(_attackers, [this](Unit* unit) { return !BotTargetMgr::IsStepEventSummon(unit, _hints.GroupNpcs, _hints.GroupKills); });
        }

        // Enemies fighting a party member in reach (`Bot.Assist.Leash`): the party's fight.
        void BuildPartyFights()
        {
            Group* const group = _bot->GetGroup();
            if (!group)
                return;
            float const leash = sBotConfig->Assist.Leash;
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (!member || member == _bot || member->GetMap() != _bot->GetMap() || !member->IsAlive()
                    || !_bot->IsWithinDist(member, leash))
                    continue;
                for (Unit* attacker : member->getAttackers())
                {
                    Creature* const c = attacker ? attacker->ToCreature() : nullptr;
                    if (c && c->IsAlive() && !OwnedByPlayer(c) && _bot->IsValidAttackTarget(c)
                        && std::find(_attackers.begin(), _attackers.end(), c) == _attackers.end())
                        AddUnique(_partyFights, c);
                }
            }
        }

        // The step's objective creatures in reach of the search, and its sticky kills in theirs. a
        // sticky kill is in reach by its navmesh walk, not the map - one 30 yd away through a wall the walk takes
        // 100 yd around is not on the way (the grid search is the free first filter: a walk is never shorter).
        void BuildObjectives()
        {
            float const stickyRadius = sBotConfig->Questing.StickyKillRadius;
            auto const take = [this](uint32 entry, float range, bool walk, std::vector<ObjectGuid> const& only)
            {
                std::list<Creature*> creatures;
                _bot->GetCreatureListWithEntryInGrid(creatures, entry, range);
                for (Creature* c : creatures)
                    if (Fightable(_bot, c, &_hints.EventActors, &_hints.Entries) && !_excluded.count(c->GetGUID())
                        && (only.empty() || std::ranges::find(only, c->GetGUID()) != only.end())
                        && (!walk || std::find(_objectives.begin(), _objectives.end(), c) != _objectives.end()
                            || WalkDistance(_bot, c, _state, _now) <= range))
                        AddUnique(_objectives, c);
            };
            for (uint32 entry : _hints.Entries)
                take(entry, OBJECTIVE_SEARCH_RANGE, false, _hints.EntryGuids);
            if (stickyRadius > 0.0f)
                for (uint32 entry : _hints.StickyEntries)
                    take(entry, stickyRadius, true, {});
        }

        /// A ranged posture can open on the unit without taking a step - inside its
        /// stand-off and in its line of sight.
        bool InRangeOfSpot(Unit* unit) const
        {
            return _ranged && _bot->GetDistance(unit) <= _reach && _bot->IsWithinLOSInMap(unit);
        }

        // At-level hostiles in reach: around the bot (its aggro reach, and the corridor ahead of it),
        // or - for a level grind - anywhere in the grind area at most the bot's level. The same
        // creatures inside a ranged posture's stand-off and sight, wherever they stand, are its
        // `in_range`.
        void BuildInTheWay()
        {
            // On an approach the lane planner's pullable creatures whose reach covers the way in are the set,
            // never the heading corridor's (the corridor across the Havenshire paddock took every mob in it).
            if (_hints.Approach && _state.Situation == BotSituation::Approach)
            {
                for (ObjectGuid const& guid : _state.LaneBlockers)
                {
                    Creature* const c = ObjectAccessor::GetCreature(*_bot, guid);
                    if (!Fightable(_bot, c, &_hints.EventActors) || _excluded.count(guid) || _protected.count(c->GetEntry())
                        || ExcludedEntry(c))
                        continue;
                    AddUnique(_inTheWay, c);
                    if (InRangeOfSpot(c))
                        AddUnique(_inRange, c);
                }
                return;
            }
            bool const grind = _hints.Grinding;
            int32 const above = grind ? 0 : sBotConfig->Target.MaxLevelAbove;
            float const margin = sBotConfig->Target.AggroMargin;
            float const cap = sBotConfig->Target.AggroCap;
            float const corridorLength = sBotConfig->Target.CorridorLength;
            float const corridorHalfWidth = sBotConfig->Target.CorridorHalfWidth;

            float headX = 0.0f;
            float headY = 0.0f;
            bool corridor = !grind && _hints.HasHeading;
            if (corridor)
            {
                headX = _hints.HeadingX - _bot->GetPositionX();
                headY = _hints.HeadingY - _bot->GetPositionY();
                float const length = std::sqrt(headX * headX + headY * headY);
                corridor = length > 1.0f;
                if (corridor)
                {
                    headX /= length;
                    headY /= length;
                }
            }

            std::vector<Unit*> units;
            if (grind)
            {
                // The grind area's own centre, not the bot: the grind walks back to it.
                std::vector<Unit*> around = CreaturesAround(_bot, std::min(2.0f * _hints.GrindRadius,
                    std::max(cap, _hints.GrindRadius + _bot->GetExactDist2d(_hints.GrindX, _hints.GrindY))));
                for (Unit* unit : around)
                    if (unit->GetExactDist2d(_hints.GrindX, _hints.GrindY) <= _hints.GrindRadius)
                        units.push_back(unit);
            }
            else
                units = CreaturesAround(_bot, std::max({ cap, corridorLength + corridorHalfWidth, _ranged ? _reach : 0.0f }));

            std::vector<Creature*> creatures;
            for (Unit* unit : units)
            {
                Creature* const c = unit->ToCreature();
                if (!c || _excluded.count(c->GetGUID()) || ExcludedEntry(c))
                    continue;
                if (_protected.count(c->GetEntry()))
                    continue;   // the step uses, casts on or clicks this one: killing it loses the credit
                if (WorthFighting(_bot, c, IsObjectiveEntry(c->GetEntry()), above, &_hints.EventActors))
                    creatures.push_back(c);
            }
            // A grind goes to any creature around, so one without a walk to it is left out. In a fight the grind pulls none.
            if (grind && !_bot->IsInCombat())
                creatures = WalkableNearest(_bot, std::move(creatures), _state, _now);

            for (Creature* c : creatures)
            {
                if (InRangeOfSpot(c))
                    AddUnique(_inRange, c);

                if (!grind)
                {
                    float const distance = _bot->GetDistance(c);
                    bool const inReach = distance <= std::min(c->GetAggroRange(_bot) + margin, cap);
                    bool onLine = false;
                    if (corridor)
                    {
                        float const dx = c->GetPositionX() - _bot->GetPositionX();
                        float const dy = c->GetPositionY() - _bot->GetPositionY();
                        float const along = dx * headX + dy * headY;
                        float const across = std::fabs(dx * headY - dy * headX);
                        onLine = along >= 0.0f && along <= corridorLength && across <= corridorHalfWidth;
                    }
                    if (!inReach && !onLine)
                        continue;
                    // The reach and the corridor are measured on the map, not on the walk: a creature on another floor
                    // (a ship's upper deck over the hold the bot crosses - 14382's Forsaken Sailors over Captain Anson)
                    // that the bot cannot see is not on its route, and chasing it turns the bot back up the stairs.
                    if (std::fabs(c->GetPositionZ() - _bot->GetPositionZ()) > IN_THE_WAY_FLOOR_DZ && !_bot->IsWithinLOSInMap(c))
                        continue;
                }

                AddUnique(_inTheWay, c);
            }

            // The creature the layer already goes to stays in the set: its walk may lead out of the corridor's length,
            // where dropping it turns the bot to another target and back again.
            if (_state.Situation == BotSituation::ObjectiveArea && !_state.Target.IsEmpty() && !_state.TargetIsObjective && !_excluded.count(_state.Target))
                if (Creature* const held = ObjectAccessor::GetCreature(*_bot, _state.Target);
                    held && !ExcludedEntry(held) && !_protected.count(held->GetEntry())
                    && _bot->GetDistance(held) <= 2.0f * corridorLength
                    && WorthFighting(_bot, held, IsObjectiveEntry(held->GetEntry()), above, &_hints.EventActors))
                    AddUnique(_inTheWay, held);
        }

        // How many other fighting creatures stand within `Bot.Target.PackRadius` of the unit.
        int64 PackOf(Unit* unit) const
        {
            auto const itr = _pack.find(unit);
            if (itr != _pack.end())
                return itr->second;

            float const radius = sBotConfig->Target.PackRadius;
            int64 count = 0;
            for (Unit* other : CreaturesAround(unit, radius))
            {
                Creature* const c = other->ToCreature();
                if (other == unit || !c || c->IsCritter() || c->IsTotem() || OwnedByPlayer(c))
                    continue;
                if (c->IsHostileTo(_bot) || IsObjectiveEntry(c->GetEntry()))
                    ++count;
            }
            _pack.emplace(unit, count);
            return count;
        }

        Player* _bot;
        BotTargetHints const& _hints;
        bool _caught;
        bool _leaving;
        std::set<ObjectGuid> const& _excluded;
        BotTargetState& _state;                 // the walk-distance cache
        uint32 _now;
        BotRotationDsl::TargetSource const& _base;
        float _reach = 5.0f;
        bool _ranged = false;
        std::set<uint32> _objectiveEntries;
        std::set<uint32> _protected;
        std::vector<Unit*> _attackers;
        std::vector<Unit*> _partyFights;
        std::vector<Unit*> _objectives;
        std::vector<Unit*> _inTheWay;
        std::vector<Unit*> _inRange;
        mutable std::map<Unit*, int64> _pack;
    };
}

namespace
{
    /// One hostile creature around an approach: its aggro reach of the bot, and whether a lane may cover it.
    struct LaneThreat
    {
        Creature* C = nullptr;
        float Reach = 0.0f;
        bool Blocks = false;            // an avoid creature, a pack, or one standing in an avoid creature's reach
        char const* Why = "pullable";   // pullable / elite / level / boss / pack
        bool Patrol = false;
    };

    /// One candidate lane - a navmesh path to one action point, straight or through a detour point.
    struct LaneCandidate
    {
        std::vector<G3D::Vector3> Path;
        size_t Target = 0;
        std::string Kind;
        bool HasDetour = false;
        G3D::Vector3 Detour;
        float LengthYd = 0.0f;
        float ExitYd = 0.0f;
        std::vector<std::pair<Creature*, float>> Pulls;     // a pullable creature covering the lane, and the walk to it
        bool Blocked = false;
        LaneThreat const* BlockBy = nullptr;
        float BlockAlong = 0.0f;
        float BlockLine = 0.0f;
        float EntryAlong = -1.0f;       // the walk to the first reach of any threat (-1: the lane enters none)
        float Cost = 0.0f;
    };

    float PathYd(std::vector<G3D::Vector3> const& path)
    {
        float yd = 0.0f;
        for (size_t i = 0; i + 1 < path.size(); ++i)
            yd += (path[i + 1] - path[i]).length();
        return yd;
    }

    /// The navmesh walk from \a from (the bot itself when \a fromBot) to \a to. A path the mesh ends short of \a to by at
    /// most \a slackYd ends with the straight step to \a to; \a straight: a walk with no mesh path is the straight line.
    bool NavPath(Player* bot, G3D::Vector3 const& from, G3D::Vector3 const& to, bool fromBot, float slackYd, bool straight,
        std::vector<G3D::Vector3>& out)
    {
        PathGenerator path(bot);
        if (fromBot)
            path.CalculatePath(to.x, to.y, to.z, false);
        else
            path.CalculatePath(from.x, from.y, from.z, to.x, to.y, to.z, false);
        Movement::PointsArray const& pts = path.GetPath();
        bool const none = pts.size() < 2 || (path.GetPathType() & PATHFIND_NOPATH);
        if (!none)
        {
            out.assign(pts.begin(), pts.end());
            float const shortYd = std::hypot(out.back().x - to.x, out.back().y - to.y);
            if (shortYd <= 1.0f)
                return true;
            if (shortYd <= slackYd)
            {
                out.push_back(to);
                return true;
            }
        }
        if (!straight)
            return false;
        out = { fromBot ? G3D::Vector3(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()) : from, to };
        return true;
    }

    void EvalLane(Player* bot, LaneCandidate& lane, std::vector<LaneThreat> const& threats, float margin, float patrolMargin, float pullCost)
    {
        lane.LengthYd = PathYd(lane.Path);
        lane.Pulls.clear();
        lane.Blocked = false;
        lane.BlockBy = nullptr;
        lane.EntryAlong = -1.0f;
        for (LaneThreat const& t : threats)
        {
            float line = 0.0f, along = 0.0f;
            bool const covered = BotAggroMap::CoversPath(t.C, bot, lane.Path, 0, line, &along);
            if (covered && (lane.EntryAlong < 0.0f || along < lane.EntryAlong))
                lane.EntryAlong = along;
            if (t.Blocks)
            {
                float bline = 0.0f, balong = 0.0f;
                if (BotAggroMap::CoversPath(t.C, bot, lane.Path, 0, bline, &balong, margin + (t.Patrol ? patrolMargin : 0.0f))
                    && (!lane.Blocked || balong < lane.BlockAlong))
                {
                    lane.Blocked = true;
                    lane.BlockBy = &t;
                    lane.BlockAlong = balong;
                    lane.BlockLine = bline;
                }
            }
            else if (covered)
                lane.Pulls.emplace_back(t.C, along);
        }
        lane.Cost = lane.LengthYd + lane.ExitYd + pullCost * float(lane.Pulls.size());
    }

    /// The approach lane planner. Every Bot.Approach.LaneRefreshMs while the bot is within
    /// Bot.Approach.PlanRangeYd of the step's action point, it lists the threats around the way (BotAggroMap: pullable,
    /// or blocking - an elite while solo, a creature above the bot's level, a pack of more than
    /// Bot.Approach.MaxPackNeighbours, one in an avoid creature's reach), builds the candidate lanes - the navmesh path to
    /// each action point (several vehicles, several gameobject spawns) and, around what covers the cheapest ones, paths
    /// through detour points at reach + Bot.Approach.DetourMarginYd on either side of each blocking creature and of all
    /// of them at once - and takes the cheapest lane no blocking creature's reach (+ Bot.Approach.HoldMarginYd) covers:
    /// cost = its yards + Bot.Approach.PullCostYd per pull + the exit leg toward the guide's next point. With none
    /// unblocked the bot walks the cheapest lane to Bot.Approach.HoldLookaheadYd short of its block and holds there
    /// (`approach_hold`), out of combat, re-planning each refresh: a patrol moves on; a pack held for
    /// Bot.Approach.PackWaitMs is pulled from its edge (rested); an elite held for Bot.Approach.HoldMaxMs is gone through.
    void PlanLanes(Player* bot, BotTargetState& state, BotTargetHints const& hints, uint32 now)
    {
        bool const newStep = state.LaneStep != hints.Step;
        if (newStep)
        {
            state.LaneStep = hints.Step;
            state.LaneKey.clear();
            state.LaneHold = false;
            state.LaneHoldBy.Clear();
            state.LaneHoldSinceMs = 0;
            state.LaneHoldSpent = false;
            state.LaneHoldWhy.clear();
            state.LanePackPull = false;
            state.LaneBlockedSinceMs = 0;
            state.LaneDetour = false;
            state.LaneHasPick = false;
            state.LanePick.Clear();
            state.LaneEntered = false;
            state.LaneActed = false;
            state.LaneRunForVehicle = false;
            state.LaneMs = 0;
            state.LaneAtPoint = false;
            state.LaneLeftYd = -1.0f;
            state.LaneRunRefused = false;
            state.LaneBoardWaitBy.Clear();
            state.LaneBackOffBy.Clear();
            state.LaneBackOffCombat = false;
            state.LaneTrail.clear();
        }
        G3D::Vector3 const botPos(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
        uint32 const refreshMs = uint32(std::max(250, sBotConfig->Approach.LaneRefreshMs));
        // In a fight the lane stands as planned (the block answers the attackers); it is re-planned once the fight ends.
        if (state.LanePlanned && !newStep && state.LaneMs && (now - state.LaneMs < refreshMs || bot->IsInCombat()))
        {
            // Between plans the walk shortens the way to the block and to the first reach.
            float const walked = state.Lane.empty() ? 0.0f : std::hypot(botPos.x - state.Lane.front().x, botPos.y - state.Lane.front().y);
            if (state.LaneBlocked)
                state.LaneBlockAlongYd = std::max(0.0f, state.LaneBlockAlongYd - walked);
            if (state.LaneEntryYd > 0.0f)
                state.LaneEntryYd = std::max(0.0f, state.LaneEntryYd - walked);
            if (!state.Lane.empty())
                state.Lane.front() = botPos;
            return;
        }
        state.LaneMs = now;
        state.LanePlanned = true;
        BotPerf::CountActed(BotPerf::Id::ApproachPlan);
        BotPerf::Scope const perfFull(BotPerf::Id::ApproachPlanFull);

        float const margin = sBotConfig->Approach.HoldMarginYd;
        float const patrolMargin = sBotConfig->Approach.PatrolMarginYd;
        float const detourMargin = sBotConfig->Approach.DetourMarginYd;
        float const pullCost = sBotConfig->Approach.PullCostYd;
        float const packYd = sBotConfig->Approach.PackRadiusYd;
        uint32 const maxNeighbours = uint32(std::max(0, sBotConfig->Approach.MaxPackNeighbours));
        int32 const above = sBotConfig->Target.MaxLevelAbove;

        // The action points: the step's alternatives (nearest first, at most six), else its point.
        std::vector<BotTargetHints::ApproachTarget> targets = hints.ApproachTargets;
        std::sort(targets.begin(), targets.end(), [&](BotTargetHints::ApproachTarget const& a, BotTargetHints::ApproachTarget const& b)
            { return std::hypot(a.X - botPos.x, a.Y - botPos.y) < std::hypot(b.X - botPos.x, b.Y - botPos.y); });
        if (targets.size() > 6)
            targets.resize(6);
        if (targets.empty())
            targets.push_back(BotTargetHints::ApproachTarget{ ObjectGuid::Empty, hints.X, hints.Y, hints.Z });
        float farYd = 0.0f;
        for (BotTargetHints::ApproachTarget const& t : targets)
            farYd = std::max(farYd, std::hypot(t.X - botPos.x, t.Y - botPos.y));

        // The threats: blocking or pullable.
        std::set<uint32> const protectedEntries(hints.Protected.begin(), hints.Protected.end());
        std::vector<LaneThreat> threats;
        for (Unit* unit : CreaturesAround(bot, std::min(200.0f, farYd + 60.0f)))
        {
            Creature* const c = unit->ToCreature();
            if (!BotAggroMap::IsThreat(c, bot) || protectedEntries.count(c->GetEntry()) || c->GetGUID() == hints.HuntPrey)
                continue;
            LaneThreat t;
            t.C = c;
            t.Reach = BotAggroMap::Reach(c, bot);
            t.Patrol = BotAggroMap::IsPatrol(c);
            char const* why = "pullable";
            if (BotAggroMap::Classify(c, bot, above, why) == BotAggroMap::Kind::Avoid)
            {
                t.Blocks = true;
                t.Why = why;
            }
            threats.push_back(t);
        }
        for (LaneThreat& t : threats)
        {
            if (t.Blocks)
                continue;
            for (LaneThreat const& a : threats)
                if (a.Blocks && a.Why != std::string_view("pack") && a.C->GetExactDist(t.C) <= a.Reach + margin)
                {
                    t.Blocks = true;    // its pull brings the avoid creature
                    t.Why = a.Why;
                    break;
                }
            if (t.Blocks || state.LanePackPull)
                continue;
            uint32 neighbours = 0;
            for (LaneThreat const& o : threats)
                if (o.C != t.C && o.C->GetExactDist(t.C) <= packYd)
                    ++neighbours;
            if (neighbours > maxNeighbours)
            {
                t.Blocks = true;
                t.Why = "pack";
            }
        }

        // The candidates: the direct lane to each action point.
        std::vector<LaneCandidate> lanes;
        lanes.reserve(64);
        auto exitYd = [&](BotTargetHints::ApproachTarget const& t)
            { return hints.HasExit ? std::hypot(hints.ExitX - t.X, hints.ExitY - t.Y) : 0.0f; };
        bool const keptOk = !newStep && state.LaneHasPick;
        auto isKept = [&](BotTargetHints::ApproachTarget const& t)
        {
            return keptOk && (state.LanePick.IsEmpty() ? std::hypot(t.X - state.LanePickPos.x, t.Y - state.LanePickPos.y) < 2.0f
                : t.Guid == state.LanePick);
        };
        // The lane walked so far stays the pick unless another is cheaper by Bot.Approach.SwitchCostYd: creatures that
        // wander in and out of a lane's reach otherwise flipped the pick between detours every plan.
        float const keepBonus = sBotConfig->Approach.SwitchCostYd;
        for (size_t i = 0; i < targets.size(); ++i)
        {
            LaneCandidate lane;
            lane.Target = i;
            lane.Kind = "direct";
            lane.ExitYd = exitYd(targets[i]);
            G3D::Vector3 const to(targets[i].X, targets[i].Y, targets[i].Z);
            NavPath(bot, botPos, to, true, 10.0f, true, lane.Path);
            EvalLane(bot, lane, threats, margin, patrolMargin, pullCost);
            if (isKept(targets[i]) && !state.LaneDetour)
                lane.Cost -= keepBonus;
            lanes.push_back(std::move(lane));
        }

        // Detours: around what covers the two cheapest direct lanes that are blocked or pull.
        // At most Bot.Approach.MaxDetours of them are pathed (two navmesh queries each) - the kept detour, then
        // the cheapest direct lane's nearest covering creatures first; a full plan's p95 passed 2 ms with 8 bots at ~16.
        Map* const map = bot->GetMap();
        uint32 const maxDetours = uint32(std::max(0, sBotConfig->Approach.MaxDetours));
        uint32 detours = 0;
        auto tryDetour = [&](size_t target, G3D::Vector3 point, std::string kind, bool kept)
        {
            if (detours >= maxDetours)
                return;
            float const ground = map->GetHeight(bot->GetPhaseShift(), point.x, point.y, point.z + 10.0f, true, 50.0f);
            if (ground <= INVALID_HEIGHT)
                return;
            point.z = ground;
            for (LaneThreat const& t : threats)
                if (t.Blocks && t.C->GetExactDist2d(point.x, point.y) < t.Reach + margin)
                    return;     // the detour point itself is in a blocking reach
            ++detours;
            G3D::Vector3 const to(targets[target].X, targets[target].Y, targets[target].Z);
            LaneCandidate lane;
            lane.Target = target;
            lane.Kind = std::move(kind);
            lane.ExitYd = exitYd(targets[target]);
            std::vector<G3D::Vector3> second;
            if (!NavPath(bot, botPos, point, true, 4.0f, false, lane.Path) || !NavPath(bot, point, to, false, 10.0f, false, second))
                return;
            lane.HasDetour = true;
            lane.Detour = point;
            lane.Path.insert(lane.Path.end(), second.begin() + 1, second.end());
            EvalLane(bot, lane, threats, margin, patrolMargin, pullCost);
            if (kept)
                lane.Cost -= keepBonus;
            lanes.push_back(std::move(lane));
        };
        if (keptOk && state.LaneDetour)
            for (size_t i = 0; i < targets.size(); ++i)
                if (isKept(targets[i]))
                    tryDetour(i, state.LaneDetourPos, "kept", true);

        std::vector<size_t> order(targets.size());
        for (size_t i = 0; i < order.size(); ++i)
            order[i] = i;
        std::sort(order.begin(), order.end(), [&](size_t a, size_t b)
            { return lanes[a].Cost + (lanes[a].Blocked ? 10000.0f : 0.0f) < lanes[b].Cost + (lanes[b].Blocked ? 10000.0f : 0.0f); });
        for (size_t k = 0; k < order.size() && k < 2; ++k)
        {
            LaneCandidate const direct = lanes[order[k]];
            if (!direct.Blocked && direct.Pulls.empty())
                continue;
            G3D::Vector3 const to(targets[direct.Target].X, targets[direct.Target].Y, targets[direct.Target].Z);
            float dx = to.x - botPos.x, dy = to.y - botPos.y;
            float const len = std::hypot(dx, dy);
            if (len < 5.0f)
                continue;
            dx /= len;
            dy /= len;
            float const nx = -dy, ny = dx;
            // What covers the direct lane (with the hold margin for a blocking creature), nearest first, at most three.
            std::vector<std::pair<float, LaneThreat const*>> covering;
            for (LaneThreat const& t : threats)
            {
                float line = 0.0f, along = 0.0f;
                if (BotAggroMap::CoversPath(t.C, bot, direct.Path, 0, line, &along, t.Blocks ? margin + (t.Patrol ? patrolMargin : 0.0f) : 0.0f))
                    covering.emplace_back(along, &t);
            }
            std::sort(covering.begin(), covering.end(), [](auto const& a, auto const& b) { return a.first < b.first; });
            if (covering.size() > 3)
                covering.resize(3);
            if (covering.empty())
                continue;
            float left = -std::numeric_limits<float>::max(), right = std::numeric_limits<float>::max(), alongSum = 0.0f;
            for (auto const& [along, t] : covering)
            {
                float const ox = t->C->GetPositionX() - botPos.x, oy = t->C->GetPositionY() - botPos.y;
                float const lateral = ox * nx + oy * ny;
                float const extra = t->Reach + detourMargin + (t->Blocks && t->Patrol ? patrolMargin : 0.0f);
                left = std::max(left, lateral + extra);
                right = std::min(right, lateral - extra);
                alongSum += ox * dx + oy * dy;
                for (float side : { 1.0f, -1.0f })
                    tryDetour(direct.Target, G3D::Vector3(t->C->GetPositionX() + nx * side * extra, t->C->GetPositionY() + ny * side * extra,
                        t->C->GetPositionZ()), Trinity::StringFormat("{}_{}", side > 0.0f ? "left" : "right", t->C->GetEntry()), false);
            }
            if (covering.size() > 1)
            {
                float const along = std::clamp(alongSum / float(covering.size()), 5.0f, std::max(5.0f, len - 5.0f));
                float const z = covering.front().second->C->GetPositionZ();
                tryDetour(direct.Target, G3D::Vector3(botPos.x + dx * along + nx * left, botPos.y + dy * along + ny * left, z), "around_left", false);
                tryDetour(direct.Target, G3D::Vector3(botPos.x + dx * along + nx * right, botPos.y + dy * along + ny * right, z), "around_right", false);
            }
        }

        // The pick: the cheapest unblocked lane; with none, the cheapest blocked one is walked up to its block.
        LaneCandidate const* best = nullptr;
        for (LaneCandidate const& lane : lanes)
            if (!lane.Blocked && (!best || lane.Cost < best->Cost))
                best = &lane;
        bool const blocked = !best;
        if (blocked)
            for (LaneCandidate const& lane : lanes)
                if (lane.Kind == "direct" && (!best || lane.Cost < best->Cost))
                    best = &lane;
        if (!best)
            return;

        BotTargetHints::ApproachTarget const& pick = targets[best->Target];
        state.Lane = best->Path;
        state.LaneHasPick = true;
        state.LanePick = pick.Guid;
        state.LanePickPos = G3D::Vector3(pick.X, pick.Y, pick.Z);
        state.LaneDetour = best->HasDetour && std::hypot(best->Detour.x - botPos.x, best->Detour.y - botPos.y) > 4.0f;
        state.LaneDetourPos = best->Detour;
        state.LaneKind = best->Kind;
        state.LaneCost = best->Cost;
        state.LaneBlocked = blocked;
        state.LaneBlockBy = blocked && best->BlockBy ? best->BlockBy->C->GetGUID() : ObjectGuid::Empty;
        state.LaneBlockWhy = blocked && best->BlockBy ? best->BlockBy->Why : "";
        state.LaneBlockAlongYd = blocked ? best->BlockAlong : 0.0f;
        state.LaneBlockLineYd = blocked ? best->BlockLine : 0.0f;
        state.LaneEntryYd = best->EntryAlong;
        if (!blocked)
            state.LaneBlockedSinceMs = 0;
        else if (!state.LaneBlockedSinceMs)
            state.LaneBlockedSinceMs = now;

        // The lane's pulls (a blocked lane's up to its block) within Bot.Approach.PullAheadYd of the bot: the lane is cleared
        // as it is walked, one pull at a time - a pull 135 yd up the lane walked the bot past everything between. At the
        // action point nothing is pulled: the step acts (a click, a seat) instead.
        state.LaneBlockers.clear();
        std::string pulls;
        float const pullAhead = sBotConfig->Approach.PullAheadYd;
        // At the action point (UpdateLane's test: along the lane and in 3D interaction reach) nothing is pulled.
        bool const atPoint = state.LaneAtPoint;
        for (auto const& [c, along] : best->Pulls)
        {
            if ((blocked && along >= best->BlockAlong) || along > pullAhead || atPoint)
                continue;
            state.LaneBlockers.push_back(c->GetGUID());
            if (pulls.size() < 160)
                pulls += Trinity::StringFormat("{}{}", pulls.empty() ? "" : ",", c->GetEntry());
        }

        std::string const key = Trinity::StringFormat("{}|{}|{}|{}|{}", best->Kind, best->Target, pulls,
            blocked ? state.LaneBlockWhy : "", blocked && best->BlockBy ? best->BlockBy->C->GetEntry() : 0);
        if (key != state.LaneKey)
        {
            state.LaneKey = key;
            std::string rejected;
            for (LaneCandidate const& lane : lanes)
            {
                if (&lane == best || rejected.size() > 600)
                    continue;
                rejected += Trinity::StringFormat("{}{}@t{}:{:.0f}", rejected.empty() ? "" : ";", lane.Kind, lane.Target, lane.Cost);
                if (lane.Blocked && lane.BlockBy)
                    rejected += Trinity::StringFormat(":blocked={}:{}@{:.0f}", lane.BlockBy->Why, lane.BlockBy->C->GetEntry(), lane.BlockAlong);
                else if (!lane.Pulls.empty())
                    rejected += Trinity::StringFormat(":pulls={}", lane.Pulls.size());
            }
            uint32 blocking = 0;
            for (LaneThreat const& t : threats)
                blocking += t.Blocks ? 1 : 0;
            BotEvent("Combat", "approach", "lane").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId).UInt("zygor_step", hints.Order)
                .Str("lane", best->Kind).UInt("target", uint32(best->Target)).Str("target_guid", pick.Guid.ToString())
                .Real("to_x", pick.X).Real("to_y", pick.Y).Real("lane_yd", best->LengthYd).Real("exit_yd", best->ExitYd)
                .Real("cost", best->Cost).UInt("points", uint32(best->Path.size())).Bool("detour", best->HasDetour)
                .Real("detour_x", best->HasDetour ? best->Detour.x : 0.0f).Real("detour_y", best->HasDetour ? best->Detour.y : 0.0f)
                .UInt("pulls_n", uint32(state.LaneBlockers.size())).Str("pulls", pulls).Bool("blocked", blocked)
                .Str("block_why", state.LaneBlockWhy).UInt("block_entry", blocked && best->BlockBy ? best->BlockBy->C->GetEntry() : 0)
                .Real("block_along_yd", state.LaneBlockAlongYd).Real("entry_yd", best->EntryAlong)
                .UInt("threats", uint32(threats.size())).UInt("blocking", blocking).UInt("candidates", uint32(lanes.size()))
                .Str("rejected", rejected).Bool("pack_pull", state.LanePackPull).Emit();
        }
    }

    /// The bot stands at the chosen action point: within Bot.Approach.ActReachYd of it in 3D (the reach a click
    /// or a spellclick is measured in) and, where the navmesh has a path to it, that walk no longer than twice as much. A
    /// flat test fired 4.2 yd from a Bloodsail camp's gameobject (204454) on the deck above it, 103 yd of walk away.
    bool AtActionPoint(Player* bot, BotTargetState& state)
    {
        state.LaneLeftYd = -1.0f;
        if (!state.LaneHasPick)
            return false;
        float const reach = sBotConfig->Approach.ActReachYd;
        G3D::Vector3 const& p = state.LanePickPos;
        if (bot->GetExactDist(p.x, p.y, p.z) > reach)
            return false;
        PathGenerator path(bot);
        path.CalculatePath(p.x, p.y, p.z, false);
        Movement::PointsArray const& pts = path.GetPath();
        if (pts.size() < 2 || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_SHORTCUT)))
            return true;    // no walk on the mesh: the 3D reach is the click's own test
        float walk = 0.0f;
        for (size_t i = 0; i + 1 < pts.size(); ++i)
            walk += (pts[i + 1] - pts[i]).length();
        state.LaneLeftYd = walk;
        return walk <= 2.0f * reach;
    }

    /// The latest point of the lane as walked that lies outside \a c's reach with \a extraYd (the trail's start
    /// when none does). False with no trail.
    bool TrailPointOutside(Player* bot, BotTargetState const& state, Creature const* c, float extraYd, G3D::Vector3& out)
    {
        if (state.LaneTrail.empty())
            return false;
        float const reach = BotAggroMap::Reach(c, bot) + extraYd;
        for (size_t i = state.LaneTrail.size(); i-- > 0;)
            if (c->GetExactDist(state.LaneTrail[i].x, state.LaneTrail[i].y, state.LaneTrail[i].z) > reach)
            {
                out = state.LaneTrail[i];
                return true;
            }
        out = state.LaneTrail.front();
        return true;
    }

    /// The point straight away from \a c, beyond its reach with \a extraYd, on the floor and walkable from the bot: where
    /// the bot leaves a reach its lane as walked never left (it came in by air, or the lane starts inside it).
    bool RadialPointOutside(Player* bot, Creature const* c, float extraYd, G3D::Vector3& out)
    {
        float dx = bot->GetPositionX() - c->GetPositionX(), dy = bot->GetPositionY() - c->GetPositionY();
        float const len = std::hypot(dx, dy);
        if (len < 0.1f)
            return false;
        dx /= len;
        dy /= len;
        float const yd = BotAggroMap::Reach(c, bot) + extraYd;
        float const x = c->GetPositionX() + dx * yd, y = c->GetPositionY() + dy * yd;
        float const z = bot->GetMap()->GetHeight(bot->GetPhaseShift(), x, y, bot->GetPositionZ() + 10.0f, true, 50.0f);
        if (z <= INVALID_HEIGHT)
            return false;
        PathGenerator path(bot);
        if (!path.CalculatePath(x, y, z, false) || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_SHORTCUT | PATHFIND_INCOMPLETE)))
            return false;
        out = G3D::Vector3(x, y, z);
        return true;
    }

    /// The hold creature is in the bot's fight (it attacks the bot, or the bot attacks it): the hold ends.
    bool HoldCreatureFights(Player* bot, Creature* by)
    {
        return by && (bot->getAttackers().count(by) || bot->GetVictim() == by || by->GetVictim() == bot);
    }

    /// Starts leaving by the same lane (\a why: the step changed after the act, or the bot sat on its vehicle).
    void StartLeave(Player* bot, BotTargetState& state, char const* why)
    {
        state.LaneLeaveActive = true;
        state.LaneLeaveTrail = state.LaneTrail;
        state.LaneLeaveIdx = state.LaneLeaveTrail.empty() ? 0 : state.LaneLeaveTrail.size() - 1;
        state.LaneLeaveSinceMs = getMSTime();
        state.LaneLeaveFromStep = state.LaneStep;
        state.LaneActed = false;
        state.LaneTrail.clear();
        float trailYd = 0.0f;
        for (size_t i = 0; i + 1 < state.LaneLeaveTrail.size(); ++i)
            trailYd += (state.LaneLeaveTrail[i + 1] - state.LaneLeaveTrail[i]).length();
        Unit const* const mover = bot->GetVehicleBase() ? bot->GetVehicleBase() : bot;
        BotEvent("Combat", "approach", "leave").Bot(bot).Str("why", why).Str("lane", state.LaneKind)
            .UInt("trail_points", uint32(state.LaneLeaveTrail.size())).Real("trail_yd", trailYd)
            .Real("start_x", state.LaneLeaveTrail.empty() ? 0.0f : state.LaneLeaveTrail.front().x)
            .Real("start_y", state.LaneLeaveTrail.empty() ? 0.0f : state.LaneLeaveTrail.front().y)
            .Bool("vehicle", bot->GetVehicleBase() != nullptr).UInt("mover_entry", mover->GetEntry())
            .Real("x", mover->GetPositionX()).Real("y", mover->GetPositionY()).Emit();
    }

    /// The approach under way (the situation is `approach`): on foot, the hold at the block's last point
    /// before it, the pack wait and the elite's give-up, and the act at the action point.
    void UpdateLane(Player* bot, BotTargetState& state, BotTargetHints const& hints, uint32 now)
    {
        if (!state.LaneEntered)
        {
            state.LaneEntered = true;
            state.LaneStartX = bot->GetPositionX();
            state.LaneStartY = bot->GetPositionY();
            BotEvent("Combat", "approach", "enter").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId).UInt("zygor_step", hints.Order)
                .Real("entry_yd", state.LaneEntryYd).Str("lane", state.LaneKind).Bool("mounted", bot->IsMounted())
                .Bool("blocked", state.LaneBlocked).UInt("pulls_n", uint32(state.LaneBlockers.size()))
                .Real("to_target_yd", state.LaneHasPick ? bot->GetExactDist2d(state.LanePickPos.x, state.LanePickPos.y) : -1.0f).Emit();
        }
        // The bot walks the lane: mounted, it outran nothing and rode its pulls into the next camp. Not when its trip flies
        // the hop because no walk reaches the target (a cliff top over the bot): that mount is the way there.
        if ((bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED)) && !bot->IsFlying() && !sBotQuestMgr->BlockedWalkFlight(bot))
            BotTravelMgr::Dismount(bot);

        float const lookahead = sBotConfig->Approach.HoldLookaheadYd;
        uint32 const holdMaxMs = uint32(std::max(0, sBotConfig->Approach.HoldMaxMs));
        uint32 const packWaitMs = uint32(std::max(0, sBotConfig->Approach.PackWaitMs));
        Creature* const blockBy = state.LaneBlocked ? ObjectAccessor::GetCreature(*bot, state.LaneBlockBy) : nullptr;
        // The lane as walked: the cleared way in is the way out (LeaveWaypoint).
        G3D::Vector3 const here(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
        if (state.LaneTrail.empty() || (here - state.LaneTrail.back()).length() >= 3.0f)
        {
            if (state.LaneTrail.size() >= 600)
                state.LaneTrail.erase(state.LaneTrail.begin());
            state.LaneTrail.push_back(here);
        }
        bool const atPoint = AtActionPoint(bot, state);
        state.LaneAtPoint = atPoint;
        // At the action point a pack's hold yields to the step (the bot is already there); an avoid creature whose reach
        // (with its margins) covers the point still holds it - the bot backs off along the lane (Decide).
        // A hold that is up when a fight starts stays up through it (the bot fights outside the hold creature's
        // reach, Decide) unless the hold creature itself is in the fight; no hold starts in a fight.
        Creature* const holdBy = state.LaneHold ? ObjectAccessor::GetCreature(*bot, state.LaneHoldBy) : nullptr;
        bool const holdThroughFight = state.LaneHold && blockBy && !HoldCreatureFights(bot, blockBy) && !HoldCreatureFights(bot, holdBy);
        bool hold = state.LaneBlocked && blockBy && state.LaneBlockAlongYd <= lookahead && (!bot->IsInCombat() || holdThroughFight)
            && !state.LaneHoldSpent && !(atPoint && state.LaneBlockWhy == "pack");
        if (hold && !state.LaneHold)
        {
            state.LaneHoldSinceMs = now;
            state.LaneHoldBy = blockBy->GetGUID();
            state.LaneHoldWhy = state.LaneBlockWhy;
            BotEvent("Combat", "approach", "hold").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId).UInt("zygor_step", hints.Order)
                .UInt("entry", blockBy->GetEntry()).Str("guid", blockBy->GetGUID().ToString()).Str("why", state.LaneBlockWhy)
                .Bool("patrol", BotAggroMap::IsPatrol(blockBy)).Real("reach", BotAggroMap::Reach(blockBy, bot))
                .Real("to_target_yd", blockBy->GetExactDist2d(state.LanePickPos.x, state.LanePickPos.y)).Real("to_lane_yd", state.LaneBlockLineYd)
                .Real("lane_along_yd", state.LaneBlockAlongYd).Real("bot_yd", bot->GetDistance(blockBy)).Str("lane", state.LaneKind)
                .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Emit();
        }
        else if (hold && blockBy->GetGUID() != state.LaneHoldBy)
        {
            // A re-plan moved the block to another creature while held (a back-off walked the bot onto a lane
            // another creature covers): the hold is now on it - the back-off and the fight's reach test that creature. The
            // hold's clock (Bot.Approach.HoldMaxMs) runs on.
            BotEvent("Combat", "approach", "hold").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId).UInt("zygor_step", hints.Order)
                .UInt("entry", blockBy->GetEntry()).Str("guid", blockBy->GetGUID().ToString()).Str("why", state.LaneBlockWhy)
                .Bool("patrol", BotAggroMap::IsPatrol(blockBy)).Real("reach", BotAggroMap::Reach(blockBy, bot))
                .Real("to_target_yd", blockBy->GetExactDist2d(state.LanePickPos.x, state.LanePickPos.y)).Real("to_lane_yd", state.LaneBlockLineYd)
                .Real("lane_along_yd", state.LaneBlockAlongYd).Real("bot_yd", bot->GetDistance(blockBy)).Str("lane", state.LaneKind)
                .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).UInt("switched_from", state.LaneHoldBy.GetEntry())
                .UInt("held_ms", now - state.LaneHoldSinceMs).Emit();
            state.LaneHoldBy = blockBy->GetGUID();
            state.LaneHoldWhy = state.LaneBlockWhy;
        }
        else if (hold && state.LaneHoldWhy == "pack" && packWaitMs && now - state.LaneHoldSinceMs >= packWaitMs && !state.LanePackPull)
        {
            // A pack that stays: no other lane gets round it, so it is pulled from its edge, rested.
            BotEvent("Combat", "approach", "pack_pull").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId).UInt("zygor_step", hints.Order)
                .UInt("held_ms", now - state.LaneHoldSinceMs).UInt("entry", blockBy->GetEntry()).Real("bot_yd", bot->GetDistance(blockBy)).Emit();
            state.LanePackPull = true;
            state.LaneMs = 0;
            hold = false;
        }
        else if (hold && state.LaneHoldWhy != "pack" && holdMaxMs && now - state.LaneHoldSinceMs >= holdMaxMs)
        {
            BotEvent("Combat", "approach", "abort").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId).UInt("zygor_step", hints.Order)
                .Str("why", "hold_max").UInt("held_ms", now - state.LaneHoldSinceMs).UInt("entry", blockBy->GetEntry())
                .Real("to_target_yd", blockBy->GetExactDist2d(state.LanePickPos.x, state.LanePickPos.y)).Real("to_lane_yd", state.LaneBlockLineYd).Emit();
            state.LaneHoldSpent = true;
            hold = false;
        }
        else if (!hold && state.LaneHold)
        {
            // The go verdict: where the creature that held the bot stands now against its reach of the lane and target.
            Creature* const was = ObjectAccessor::GetCreature(*bot, state.LaneHoldBy);
            float laneMin = -1.0f;
            if (was)
                for (size_t i = 0; i + 1 < state.Lane.size(); ++i)
                {
                    float line = 0.0f;
                    BotAggroMap::CoversSegment(was, bot, state.Lane[i], state.Lane[i + 1], line);
                    laneMin = laneMin < 0.0f ? line : std::min(laneMin, line);
                }
            BotEvent("Combat", "approach", "go").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId).UInt("zygor_step", hints.Order)
                .UInt("held_ms", now - state.LaneHoldSinceMs).UInt("entry", was ? was->GetEntry() : 0).Str("why", state.LaneHoldWhy)
                .Real("reach", was ? BotAggroMap::Reach(was, bot) : -1.0f)
                .Real("to_target_yd", was ? was->GetExactDist2d(state.LanePickPos.x, state.LanePickPos.y) : -1.0f)
                .Real("to_lane_yd", laneMin).Str("lane", state.LaneKind).Bool("blocked", state.LaneBlocked)
                .Bool("in_combat", bot->IsInCombat()).UInt("blockers", uint32(state.LaneBlockers.size())).Emit();
        }
        state.LaneHold = hold;

        // The act: the bot reaches the chosen action point - where every avoid creature stands against its reach of it and
        // of the lane walked.
        if (!state.LaneActed && atPoint && !hold)
        {
            state.LaneActed = true;
            std::string avoid;
            int32 const above = sBotConfig->Target.MaxLevelAbove;
            for (Unit* unit : CreaturesAround(bot, 80.0f))
            {
                Creature* const c = unit->ToCreature();
                char const* why = "";
                if (!BotAggroMap::IsThreat(c, bot) || BotAggroMap::Classify(c, bot, above, why) != BotAggroMap::Kind::Avoid || avoid.size() > 300)
                    continue;
                float laneMin = -1.0f;
                for (size_t i = 0; i + 1 < state.Lane.size(); ++i)
                {
                    float line = 0.0f;
                    BotAggroMap::CoversSegment(c, bot, state.Lane[i], state.Lane[i + 1], line);
                    laneMin = laneMin < 0.0f ? line : std::min(laneMin, line);
                }
                avoid += Trinity::StringFormat("{}{}:{}:reach={:.1f}:to_target={:.1f}:to_lane={:.1f}", avoid.empty() ? "" : ";", c->GetEntry(), why,
                    BotAggroMap::Reach(c, bot), c->GetExactDist2d(state.LanePickPos.x, state.LanePickPos.y), laneMin);
            }
            BotEvent("Combat", "approach", "act").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId).UInt("zygor_step", hints.Order)
                .Str("target_guid", state.LanePick.ToString()).Str("lane", state.LaneKind).Bool("in_combat", bot->IsInCombat())
                .UInt("attackers", uint32(bot->getAttackers().size())).Real("hp_pct", bot->GetHealthPct()).Str("avoid", avoid)
                .Real("lane_left_yd", state.LaneLeftYd).Real("dist3d", bot->GetExactDist(state.LanePickPos.x, state.LanePickPos.y, state.LanePickPos.z))
                .Real("dist2d", bot->GetExactDist2d(state.LanePickPos.x, state.LanePickPos.y)).UInt("trail_points", uint32(state.LaneTrail.size())).Emit();
        }
    }
}

Creature* BotTargetMgr::AvoidCovering(Player* bot, G3D::Vector3 const& from, G3D::Vector3 const& to, float* lineYd)
{
    float const margin = sBotConfig->Approach.HoldMarginYd;
    float const patrolMargin = sBotConfig->Approach.PatrolMarginYd;
    int32 const above = sBotConfig->Target.MaxLevelAbove;
    float const span = std::max(bot->GetExactDist2d(from.x, from.y), bot->GetExactDist2d(to.x, to.y)) + 60.0f;
    std::vector<G3D::Vector3> const path{ from, to };
    for (Unit* unit : CreaturesAround(bot, std::min(150.0f, span)))
    {
        Creature* const c = unit->ToCreature();
        char const* why = "";
        if (!BotAggroMap::IsThreat(c, bot) || BotAggroMap::Classify(c, bot, above, why) != BotAggroMap::Kind::Avoid)
            continue;
        float line = 0.0f;
        if (BotAggroMap::CoversPath(c, bot, path, 0, line, nullptr, margin + (BotAggroMap::IsPatrol(c) ? patrolMargin : 0.0f)))
        {
            if (lineYd)
                *lineYd = line;
            return c;
        }
    }
    return nullptr;
}

bool BotTargetMgr::LeaveWaypoint(Player* bot, Unit* mover, BotTargetState& state, G3D::Vector3& out)
{
    if (!bot || !mover)
        return false;
    if (!state.LaneLeaveActive)
    {
        // Seated on the vehicle the lane went to: the ride out starts by the lane.
        if (!bot->GetVehicleBase() || mover != bot->GetVehicleBase() || !state.LaneActed || state.LaneTrail.size() < 2)
            return false;
        StartLeave(bot, state, "seated");
    }
    uint32 const now = getMSTime();
    float const extra = sBotConfig->Approach.LeaveClearYd;
    uint32 const maxMs = uint32(std::max(0, sBotConfig->Approach.LeaveMaxMs));
    Creature* cover = nullptr;
    for (Unit* unit : CreaturesAround(mover, 60.0f))
    {
        Creature* const c = unit->ToCreature();
        if (BotAggroMap::IsThreat(c, bot) && c->GetExactDist(mover) <= BotAggroMap::Reach(c, bot) + extra)
        {
            cover = c;
            break;
        }
    }
    while (state.LaneLeaveIdx > 0 && mover->GetExactDist2d(state.LaneLeaveTrail[state.LaneLeaveIdx].x, state.LaneLeaveTrail[state.LaneLeaveIdx].y) < 4.0f)
        --state.LaneLeaveIdx;
    char const* end = nullptr;
    if (!cover)
        end = "clear";
    else if (state.LaneLeaveTrail.empty() || (state.LaneLeaveIdx == 0
        && mover->GetExactDist2d(state.LaneLeaveTrail[0].x, state.LaneLeaveTrail[0].y) < 4.0f))
        end = "trail_end";
    else if (maxMs && now - state.LaneLeaveSinceMs >= maxMs)
        end = "timeout";
    if (end)
    {
        BotEvent("Combat", "approach", "leave_end").Bot(bot).Str("why", end).UInt("ms", now - state.LaneLeaveSinceMs)
            .UInt("trail_points", uint32(state.LaneLeaveTrail.size())).UInt("trail_left", uint32(state.LaneLeaveIdx))
            .UInt("cover_entry", cover ? cover->GetEntry() : 0).Bool("vehicle", mover != bot)
            .Real("x", mover->GetPositionX()).Real("y", mover->GetPositionY()).Emit();
        state.LaneLeaveActive = false;
        state.LaneLeaveTrail.clear();
        state.LaneLeaveIdx = 0;
        return false;
    }
    out = state.LaneLeaveTrail[state.LaneLeaveIdx];
    return true;
}

Creature* BotTargetMgr::NearestGrindEnemy(Player* bot, BotTargetState& state, Position const& center, float radius)
{
    std::vector<Creature*> creatures;
    for (Unit* unit : CreaturesAround(bot, radius + bot->GetExactDist2d(center)))
        if (Creature* const c = unit->ToCreature(); c && c->GetExactDist2d(center) <= radius && !state.Excluded.contains(c->GetGUID())
            && !state.ExcludedEntries.contains(c->GetEntry()) && WorthFighting(bot, c, false, 0))
            creatures.push_back(c);

    uint32 const now = getMSTime();
    std::vector<Creature*> const walkable = WalkableNearest(bot, std::move(creatures), state, now);
    auto const nearest = std::ranges::min_element(walkable, {}, [&](Creature* c) { return WalkDistance(bot, c, state, now); });
    return nearest != walkable.end() ? *nearest : nullptr;
}

bool BotTargetMgr::IsFightable(Player* bot, Creature* creature, std::vector<uint32> const* eventActors,
    std::vector<uint32> const* objectiveEntries)
{
    return Fightable(bot, creature, eventActors, objectiveEntries);
}

char const* BotSituationName(BotSituation situation)
{
    return uint8(situation) < uint8(BotSituation::Count) ? SITUATION_NAMES[uint8(situation)] : "?";
}

bool BotTargetMgr::IsStepEventSummon(Unit const* unit, std::vector<uint32> const& groupNpcs, std::vector<uint32> const& groupKills)
{
    if (!unit || !unit->IsSummon())
        return false;
    if (std::ranges::find(groupKills, unit->GetEntry()) != groupKills.end())
        return true;
    ObjectGuid const summoner = unit->ToTempSummon()->GetSummonerGUID();
    return summoner.IsCreatureOrVehicle() && std::ranges::find(groupNpcs, summoner.GetEntry()) != groupNpcs.end();
}

BotTargetMgr* BotTargetMgr::instance()
{
    static BotTargetMgr inst;
    return &inst;
}

void BotTargetMgr::Load()
{
    // The built-in blocks first: they are what a strategy without a mapping plays.
    char const* const builtinText[] = { BUILTIN_TRAVEL, BUILTIN_CLEAR, BUILTIN_CLEAR, BUILTIN_GRAB, BUILTIN_APPROACH };
    char const* const builtinName[] = { "builtin_avoid_unless_caught", "builtin_lowest_health_in_reach",
        "builtin_lowest_health_in_reach", "builtin_grab_and_go", "builtin_approach" };
    static_assert(std::size(SITUATION_NAMES) == size_t(BotSituation::Count), "a situation without a name");
    for (uint8 i = 0; i < uint8(BotSituation::Count); ++i)
    {
        auto program = std::make_shared<BotRotationDsl::Program>();
        std::string error;
        if (!BotRotationDsl::Parse(builtinText[i], *program, error, BotRotationDsl::ParseMode::Targeting))
        {
            BotEvent("Debug", "startup", "target_layer").By("framework").Str("problem", "builtin_block_does_not_parse").Str("situation", SITUATION_NAMES[i])
                .Str("error", error).Emit();
        }
        _builtin[i] = Block{ builtinName[i], std::move(program) };
    }

    std::map<std::tuple<std::string, uint32, uint8>, Block> blocks;
    uint32 refused = 0;
    if (QueryResult result = CharacterDatabase.Query("SELECT strategy, spec_id, situation, block, rules FROM bot_target_strategies"))
    {
        do
        {
            Field* const f = result->Fetch();
            std::string const strategy = f[0].GetString();
            uint32 const spec = f[1].GetUInt32();
            std::string const situationName = f[2].GetString();
            std::string const blockName = f[3].GetString();
            std::string const rules = f[4].GetString();

            uint8 situation = uint8(BotSituation::Count);
            for (uint8 i = 0; i < uint8(BotSituation::Count); ++i)
                if (situationName == SITUATION_NAMES[i])
                    situation = i;
            if (situation == uint8(BotSituation::Count))
            {
                BotEvent("Debug", "startup", "target_layer").By("framework").Str("problem", "unknown_situation").Str("strategy", strategy)
                    .UInt("spec", spec).Str("situation", situationName).Emit();
                ++refused;
                continue;
            }

            auto program = std::make_shared<BotRotationDsl::Program>();
            std::string error;
            if (!BotRotationDsl::Parse(rules, *program, error, BotRotationDsl::ParseMode::Targeting))
            {
                BotEvent("Debug", "startup", "target_layer").By("framework").Str("problem", "block_refused").Str("block", blockName).Str("strategy", strategy)
                    .UInt("spec", spec).Str("situation", situationName).Str("error", error).Emit();
                ++refused;
                continue;
            }
            blocks[{ strategy, spec, situation }] = Block{ blockName, std::move(program) };
        } while (result->NextRow());
    }

    TC_LOG_INFO("server.loading", ">> Loaded {} bot target block mapping(s) ({} refused)", blocks.size(), refused);

    std::lock_guard<std::mutex> lock(_blocksMutex);
    _blocks = std::move(blocks);
}

BotTargetMgr::Block BotTargetMgr::ResolveBlock(Player* bot, BotSituation situation) const
{
    std::string const strategy = sBotRotationMgr->GetStrategyName(bot);
    std::string const fallback = sBotConfig->Rotation.Strategy;
    uint32 const spec = uint32(bot->GetPrimarySpecialization());

    std::lock_guard<std::mutex> lock(_blocksMutex);
    for (std::string const* name : { &strategy, &fallback })
        for (uint32 key : { spec, 0u })
        {
            auto const itr = _blocks.find({ *name, key, uint8(situation) });
            if (itr != _blocks.end())
                return itr->second;
        }
    return _builtin[uint8(situation)];
}

void BotTargetMgr::UpdateSituation(Player* bot, BotTargetState& state, BotTargetHints const& hints, uint32 now) const
{
    // Grab_and_go held past its step (leaving after the grab, a break-off) is not reclassified.
    if (UpdateGrab(bot, state, hints, now))
        return;
    // Nor is a travelling break-off in flight.
    if (UpdateTravelBreakOff(bot, state, hints, now))
        return;

    BotSituation wanted = BotSituation::Travelling;
    float score = 0.0f;
    if (hints.Grinding)
        wanted = BotSituation::Grinding;
    // The approach starts where the planned lane first enters a threat's reach (Bot.Approach.EntryLeadYd ahead
    // of it) and holds for the rest of the step; a lane that enters no reach plays the step's own situation.
    else if (hints.Approach && hints.HasPoint && !bot->GetVehicleBase() && state.LanePlanned && state.LaneStep == hints.Step
        && ((state.Situation == BotSituation::Approach && state.SituationStep == hints.Step)
            || (state.LaneEntryYd >= 0.0f && state.LaneEntryYd <= sBotConfig->Approach.EntryLeadYd)))
        wanted = BotSituation::Approach;
    // A hunting bot answers what attacks it and pulls what it chose wherever that is, not only near the step's point.
    else if (hints.Hunt)
    {
        score = 1.0f;
        wanted = BotSituation::ObjectiveArea;
    }
    else if (hints.ObjectiveLeg)
    {
        // The objective-area score: the hunt point's proximity weighs most, an objective in view less.
        float const pointWeight = sBotConfig->Target.Area.PointWeight;
        float const viewWeight = sBotConfig->Target.Area.ViewWeight;
        float const pointRange = std::max(1.0f, sBotConfig->Target.Area.PointRange);
        float const viewRange = sBotConfig->Target.Area.ViewRange;

        if (hints.HasPoint)
            score += pointWeight * std::max(0.0f, 1.0f - bot->GetDistance(hints.X, hints.Y, hints.Z) / pointRange);

        bool inView = false;
        for (std::vector<uint32> const* entries : { &hints.Entries, &hints.StickyEntries })
            for (uint32 entry : *entries)
                if (!inView && bot->FindNearestCreature(entry, viewRange, true))
                    inView = true;
        if (inView)
            score += viewWeight;

        float const enter = sBotConfig->Target.Area.Enter;
        float const exit = sBotConfig->Target.Area.Exit;
        // A step that takes one thing and leaves plays grab_and_go where it would play objective_area.
        BotSituation const area = hints.GrabAndGo ? BotSituation::GrabAndGo : BotSituation::ObjectiveArea;
        bool const inArea = state.Situation == area && state.SituationStep == hints.Step;
        wanted = (inArea ? score >= exit : score >= enter) ? area : BotSituation::Travelling;
    }
    state.Score = score;

    if (wanted == state.Situation)
    {
        // A new step in the same fighting situation is a new stint on the odometer.
        if (state.AreaSinceMs && state.AreaStep != hints.Step)
        {
            CloseArea(bot, state, hints, "step", now);
            state.AreaSinceMs = now;
            state.AreaStep = hints.Step;
            state.AreaSituation = wanted;
        }
        state.SituationStep = hints.Step;
        return;
    }

    // The minimum dwell keeps the edge from flapping; a new step is classified at once.
    uint32 const dwell = uint32(std::max(0, sBotConfig->Target.Area.DwellMs));
    // The approach starts at once - the next yards walk into a reach.
    if (wanted != BotSituation::Approach && state.SituationStep == hints.Step && state.SituationSinceMs && now - state.SituationSinceMs < dwell)
        return;

    BotEvent("Combat", "target", "situation").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId)
        .Str("from", BotSituationName(state.Situation)).Str("to", BotSituationName(wanted))
        .Int("step", hints.Step == UINT32_MAX ? -1 : int64(hints.Step)).UInt("zygor_step", hints.Order).Real("score", score)
        .Str("block", ResolveBlock(bot, wanted).Name).Emit();
    if (state.AreaSinceMs)
        CloseArea(bot, state, hints, "situation", now);
    state.Situation = wanted;
    state.SituationSinceMs = now;
    state.SituationStep = hints.Step;
    if (wanted != BotSituation::Travelling)
    {
        state.AreaSinceMs = now;
        state.AreaStep = hints.Step;
        state.AreaSituation = wanted;
    }
}

void BotTargetMgr::CloseArea(Player* bot, BotTargetState& state, BotTargetHints const& hints, char const* endedBy, uint32 now) const
{
    BotEvent("Combat", "target", "area").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId)
        .Str("situation", BotSituationName(state.AreaSituation))
        .Int("step", state.AreaStep == UINT32_MAX ? -1 : int64(state.AreaStep))
        .UInt("ms", now - state.AreaSinceMs).Real("yards", state.AreaYards).UInt("kills", state.AreaKills)
        .Str("ended_by", endedBy).Emit();
    state.AreaSinceMs = 0;
    state.AreaStep = UINT32_MAX;
    state.AreaYards = 0.0f;
    state.AreaKills = 0;
}

void BotTargetMgr::Odometer(Player* bot, BotTargetState& state, bool own) const
{
    float const x = bot->GetPositionX();
    float const y = bot->GetPositionY();
    if (own && state.AreaSinceMs && state.HasLastPos && state.LastPosMap == bot->GetMapId())
    {
        // A step longer than a tick's run is a teleport, a summon or a relog, not walking.
        float const moved = std::sqrt((x - state.LastPosX) * (x - state.LastPosX) + (y - state.LastPosY) * (y - state.LastPosY));
        if (moved < 20.0f)
            state.AreaYards += moved;
    }
    state.HasLastPos = true;
    state.LastPosMap = bot->GetMapId();
    state.LastPosX = x;
    state.LastPosY = y;
}

void BotTargetMgr::NoteKill(BotTargetState& state) const
{
    if (state.AreaSinceMs)
        ++state.AreaKills;
}

bool BotTargetMgr::UpdateGrab(Player* bot, BotTargetState& state, BotTargetHints const& hints, uint32 now) const
{
    if (state.Situation != BotSituation::GrabAndGo)
        return false;

    int32 maxDiff = 0;
    uint32 const attackers = LiveAttackers(bot, &maxDiff);
    bool const inCombat = bot->IsInCombat() || attackers;

    // The held phase ends out of combat (or dead): the next step - or the same one, after a break-off - is
    // classified as usual, and the bot rests before it walks back.
    if (state.GrabHeld && (!inCombat || !bot->IsAlive()))
    {
        if (state.Leaving)
            EndLeaving(bot, state, hints, "out_of_combat", now);
        state.GrabHeld = false;
        state.FoughtBack = false;
        return false;
    }

    if (!state.GrabHeld && attackers && hints.Step != UINT32_MAX && hints.Step != state.SituationStep)
    {
        // After the grab: the cursor left the grab_and_go step with an attacker still on the bot - it walks on.
        state.GrabHeld = true;
        StartLeaving(bot, state, hints, "after_grab", now);
    }
    else if (!state.Leaving && !state.FoughtBack && attackers && hints.Step == state.SituationStep)
    {
        // Before the grab: an attacker the bot must not fight - above `Bot.Target.MaxLevelAbove`, or an elite
        // other than an objective while solo - is walked away from instead (a break-off), and the step is tried
        // again out of combat. A kill step's one elite (a quest's named boss) is the grab itself, and an elite a
        // sticky kill row of the step credits is an objective the target layer fights on the way, not a reason to leave.
        // An elite a kill row of the step's group names is the step's own too.
        int32 const above = sBotConfig->Target.MaxLevelAbove;
        bool const solo = !bot->GetGroup();
        bool strong = maxDiff > above;
        auto const objective = [&hints](uint32 entry)
        {
            return std::find(hints.Entries.begin(), hints.Entries.end(), entry) != hints.Entries.end()
                || std::find(hints.StickyEntries.begin(), hints.StickyEntries.end(), entry) != hints.StickyEntries.end()
                || std::find(hints.GroupKills.begin(), hints.GroupKills.end(), entry) != hints.GroupKills.end();
        };
        // The step's own fight: a non-objective elite on the bot while a live objective creature of the step is in
        // combat with the bot, or one that guards a live objective creature (in its formation, or with its home
        // spot in the objective's pack) fights beside the step's objective. Walking away from it cannot reach the
        // grab - the next try meets the same guard - so it is part of the step's fight, not a reason to leave; a
        // fight that goes badly is the retreat's to answer (the health floor and the loss projection).
        bool objectiveInFight = false;
        if (!strong && solo)
            for (auto const& [guid, ref] : bot->GetCombatManager().GetPvECombatRefs())
                if (Unit* const other = ref->GetOther(bot); other && other->IsAlive() && objective(other->GetEntry()))
                    objectiveInFight = true;
        auto const besideObjective = [&](Creature* elite)
        {
            if (objectiveInFight)
                return true;
            float homeX = elite->GetPositionX();
            float homeY = elite->GetPositionY();
            elite->GetHomePosition().GetPosition(homeX, homeY);
            // A guard that chased the bot is searched from where it stands out to its pack's home spot.
            float const reach = elite->GetExactDist2d(homeX, homeY) + BOT_GRAB_PACK_YD * 2.0f;
            std::list<Creature*> pack;
            for (uint32 entry : hints.Entries)
                elite->GetCreatureListWithEntryInGrid(pack, entry, reach);
            for (Creature* const member : pack)
            {
                if (!member->IsAlive())
                    continue;
                if (elite->GetFormation() && elite->GetFormation() == member->GetFormation())
                    return true;
                float memberX = member->GetPositionX();
                float memberY = member->GetPositionY();
                member->GetHomePosition().GetPosition(memberX, memberY);
                if (std::hypot(homeX - memberX, homeY - memberY) <= BOT_GRAB_PACK_YD)
                    return true;
            }
            return false;
        };
        if (!strong && solo)
            for (Unit* attacker : bot->getAttackers())
                if (attacker && attacker->IsAlive() && attacker->ToCreature() && attacker->ToCreature()->IsElite()
                    && !objective(attacker->GetEntry()) && !besideObjective(attacker->ToCreature()))
                    strong = true;
        if (strong)
        {
            // One break-off per fight: a re-start in the same held phase is not counted again.
            if (!state.GrabHeld)
            {
                if (state.BreakOffStep != hints.Step)
                {
                    state.BreakOffStep = hints.Step;
                    state.BreakOffs = 0;
                }
                ++state.BreakOffs;
            }
            state.GrabHeld = true;
            StartLeaving(bot, state, hints, "break_off", now);
        }
    }

    if (!state.GrabHeld)
        return false;
    if (!state.Leaving)
        return true;    // fight_back or clear: held (the block's attacker rules fight) until out of combat

    // While leaving: `clear` - far enough from the grab point with nothing in melee; `fight_back` - an attacker
    // stayed in melee for `Bot.Target.Leave.FightBackMs`, or one in melee outruns the bot. An escape aura on the
    // bot (Divine Shield, Vanish, Feign Death, Invisibility) is never caught.
    float const yards = bot->GetMapId() == state.LeaveMap ? bot->GetExactDist2d(state.LeaveX, state.LeaveY) : 0.0f;
    bool melee = false;
    bool outrun = false;
    for (Unit* attacker : bot->getAttackers())
    {
        if (!attacker || !attacker->IsAlive() || !attacker->IsWithinMeleeRange(bot))
            continue;
        melee = true;
        bool const free = !attacker->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_ROOT | UNIT_STATE_CONFUSED
            | UNIT_STATE_FLEEING | UNIT_STATE_DISTRACTED) && !attacker->HasBreakableByDamageCrowdControlAura();
        if (free && bot->GetSpeed(MOVE_RUN) + 0.01f < attacker->GetSpeed(MOVE_RUN))
            outrun = true;
    }

    if (yards >= sBotConfig->Target.Leave.ClearYd && !melee)
    {
        EndLeaving(bot, state, hints, "clear", now);
        // After the grab the next step plays as usual; a break-off stays held (not counted again) until
        // the bot is out of combat.
        if (state.LeaveReason == "after_grab")
            state.GrabHeld = false;
        return state.GrabHeld;
    }

    if (HasEscapeAura(bot))
    {
        state.LeaveMeleeSinceMs = 0;
        state.LeaveOutrunSinceMs = 0;
        return true;
    }
    state.LeaveMeleeSinceMs = melee ? (state.LeaveMeleeSinceMs ? state.LeaveMeleeSinceMs : now) : 0;
    state.LeaveOutrunSinceMs = outrun ? (state.LeaveOutrunSinceMs ? state.LeaveOutrunSinceMs : now) : 0;
    uint32 const fightBackMs = uint32(std::max(0, sBotConfig->Target.Leave.FightBackMs));
    if ((state.LeaveMeleeSinceMs && now - state.LeaveMeleeSinceMs >= fightBackMs)
        || (state.LeaveOutrunSinceMs && now - state.LeaveOutrunSinceMs >= LEAVE_OUTRUN_GRACE_MS))
    {
        EndLeaving(bot, state, hints, "fight_back", now);
        state.FoughtBack = true;
    }
    return true;
}

bool BotTargetMgr::UpdateTravelBreakOff(Player* bot, BotTargetState& state, BotTargetHints const& hints, uint32 now) const
{
    bool const travelLeave = state.Leaving && state.LeaveReason == "travel_break_off";
    if (state.Situation != BotSituation::Travelling && !travelLeave)
        return false;

    int32 maxDiff = 0;
    uint32 const attackers = LiveAttackers(bot, &maxDiff);
    if (travelLeave)
    {
        // Over when nothing is on the bot (the chase was shed), the bot died, or the walk ran out its time: then
        // the travelling block fights what is still on the bot until it is out of combat.
        if (!bot->IsAlive())
            EndLeaving(bot, state, hints, "died", now);
        else if (!attackers)
            EndLeaving(bot, state, hints, "clear", now);
        else if (now - state.LeaveSinceMs >= TRAVEL_LEAVE_MAX_MS)
        {
            EndLeaving(bot, state, hints, "fight_back", now);
            state.FoughtBack = true;
        }
        return state.Leaving;
    }

    if (!bot->IsInCombat() && !attackers)
    {
        state.FoughtBack = false;
        return false;
    }
    if (state.FoughtBack || !attackers || bot->GetGroup() || !bot->IsAlive())
        return false;

    // An attacker the bot must not fight on its way - above `Bot.Target.MaxLevelAbove`, or an elite that is not the
    // step's objective while solo - is walked away from before the bot strikes it: a creature the bot has not damaged
    // gives the chase up at its leash, one it fights it cannot beat.
    int32 const above = sBotConfig->Target.MaxLevelAbove;
    bool strong = maxDiff > above;
    auto const objective = [&hints](uint32 entry)
    {
        return std::find(hints.Entries.begin(), hints.Entries.end(), entry) != hints.Entries.end()
            || std::find(hints.StickyEntries.begin(), hints.StickyEntries.end(), entry) != hints.StickyEntries.end()
            || std::find(hints.GroupKills.begin(), hints.GroupKills.end(), entry) != hints.GroupKills.end();
    };
    std::string names;
    for (Unit* attacker : bot->getAttackers())
        if (attacker && attacker->IsAlive() && attacker->ToCreature() && attacker->ToCreature()->IsElite()
            && !objective(attacker->GetEntry()) && bot->isHonorOrXPTarget(attacker))
        {
            // A grey elite is far below the bot: it is fought, not walked away from.
            strong = true;
            if (names.size() < 120)
                names += Trinity::StringFormat("{}{}@{:.1f}", names.empty() ? "" : ",", attacker->GetEntry(), bot->GetDistance(attacker));
        }
    if (!strong)
        return false;

    if (state.BreakOffStep != hints.Step)
    {
        state.BreakOffStep = hints.Step;
        state.BreakOffs = 0;
    }
    ++state.BreakOffs;
    state.SituationStep = hints.Step;
    if (bot->GetVictim())
        bot->AttackStop();
    StartLeaving(bot, state, hints, "travel_break_off", now);
    BotEvent("Combat", "target", "travel_break_off").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId)
        .Int("step", hints.Step == UINT32_MAX ? -1 : int64(hints.Step)).UInt("zygor_step", hints.Order)
        .UInt("attackers", attackers).Int("max_level_diff", maxDiff).Str("elites", names)
        .Real("hp_pct", bot->GetHealthPct()).UInt("break_offs", state.BreakOffs).Emit();
    return true;
}

bool BotTargetMgr::ForceLeave(Player* bot, BotTargetState& state, BotTargetHints const& hints, std::string& error) const
{
    if (!LiveAttackers(bot))
    {
        error = "no live attacker is on the bot";
        return false;
    }
    if (state.Leaving)
    {
        error = "the bot is leaving already";
        return false;
    }
    uint32 const now = getMSTime();
    if (state.Situation != BotSituation::GrabAndGo)
    {
        BotEvent("Combat", "target", "situation").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId)
            .Str("from", BotSituationName(state.Situation)).Str("to", BotSituationName(BotSituation::GrabAndGo))
            .Int("step", hints.Step == UINT32_MAX ? -1 : int64(hints.Step)).UInt("zygor_step", hints.Order).Real("score", state.Score)
            .Str("block", ResolveBlock(bot, BotSituation::GrabAndGo).Name).Str("by", "console").Emit();
        if (state.AreaSinceMs)
            CloseArea(bot, state, hints, "situation", now);
        state.Situation = BotSituation::GrabAndGo;
        state.SituationSinceMs = now;
    }
    state.SituationStep = hints.Step;
    state.GrabHeld = true;
    StartLeaving(bot, state, hints, "after_grab", now);
    return true;
}

void BotTargetMgr::StartLeaving(Player* bot, BotTargetState& state, BotTargetHints const& hints, char const* reason, uint32 now) const
{
    int32 maxDiff = 0;
    state.Leaving = true;
    state.FoughtBack = false;
    state.LeaveReason = reason;
    state.LeaveStep = state.SituationStep;
    state.LeaveSinceMs = now;
    state.LeaveMap = bot->GetMapId();
    state.LeaveX = bot->GetPositionX();
    state.LeaveY = bot->GetPositionY();
    state.LeaveAttackers = LiveAttackers(bot, &maxDiff);
    state.LeaveMaxLevelDiff = maxDiff;
    state.LeaveMeleeSinceMs = 0;
    state.LeaveOutrunSinceMs = 0;
    state.LeaveMoveMs = 0;
    if (std::strcmp(reason, "break_off") == 0 || std::strcmp(reason, "travel_break_off") == 0)
    {
        if (state.BreakOffAttackersStep != state.BreakOffStep)
        {
            state.BreakOffAttackersStep = state.BreakOffStep;
            state.BreakOffAttackers.clear();
        }
        int32 const above = sBotConfig->Target.MaxLevelAbove;
        for (Unit* attacker : bot->getAttackers())
        {
            Creature* const creature = attacker && attacker->IsAlive() ? attacker->ToCreature() : nullptr;
            if (!creature)
                continue;
            bool const elite = creature->IsElite();
            int32 const diff = int32(creature->GetLevel()) - int32(bot->GetLevel());
            if (elite || diff > above)
                state.BreakOffAttackers.emplace(creature->GetEntry(), Trinity::StringFormat("{} L{}{}", creature->GetName(),
                    uint32(creature->GetLevel()), elite ? " elite" : ""));
        }
    }
    // The pick is let go: the block yields while leaving.
    state.Target.Clear();
    state.TargetRule = 0;
    state.TargetPickMs = 0;
    state.TargetIsObjective = false;
    (void)hints;
}

void BotTargetMgr::EndLeaving(Player* bot, BotTargetState& state, BotTargetHints const& hints, char const* endedBy, uint32 now) const
{
    float const yards = bot->GetMapId() == state.LeaveMap ? bot->GetExactDist2d(state.LeaveX, state.LeaveY) : 0.0f;
    BotEvent("Combat", "target", "leave").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId)
        .Int("step", state.LeaveStep == UINT32_MAX ? -1 : int64(state.LeaveStep)).Str("reason", state.LeaveReason)
        .Str("ended_by", endedBy).UInt("ms", now - state.LeaveSinceMs).Real("yards", yards)
        .UInt("attackers", state.LeaveAttackers).Int("max_level_diff", state.LeaveMaxLevelDiff)
        .UInt("break_offs", state.LeaveReason == "break_off" || state.LeaveReason == "travel_break_off" ? state.BreakOffs : 0)
        .UInt("attackers_now", LiveAttackers(bot)).Emit();
    state.Leaving = false;
    state.LeaveMeleeSinceMs = 0;
    state.LeaveOutrunSinceMs = 0;
    // The `Bot.Target.Grab.MaxBreakOffs`-th break-off on the step has run its course (whatever ended it): the step
    // goes down the step-failure path now - a break-off that ends in a fight with what the bot must not fight
    // would otherwise spend the step's deaths first.
    if (state.LeaveReason == "break_off" && state.BreakOffStep == hints.Step
        && state.BreakOffs >= uint32(std::max(1, sBotConfig->Target.Grab.MaxBreakOffs)))
        state.BreakOffsSpent = true;
    if (state.LeaveReason == "travel_break_off" && state.BreakOffStep == hints.Step && state.BreakOffs >= TRAVEL_MAX_BREAK_OFFS)
        state.BreakOffsSpent = true;
}

bool BotTargetMgr::IsCaught(Player* bot, BotTargetState& state, uint32 now) const
{
    // Standing this long, the bot is not on its way: it outruns nothing (a talk started the fight, or it waits at its step).
    constexpr uint32 STANDING_CAUGHT_MS = 500;
    uint32 const caughtMs = uint32(std::max(0, sBotConfig->Target.CaughtMs));
    if (bot->isMoving() || !bot->movespline->Finalized())
        state.StandingSinceMs = 0;
    else if (!state.StandingSinceMs)
        state.StandingSinceMs = now;
    bool const standing = state.StandingSinceMs && now - state.StandingSinceMs >= STANDING_CAUGHT_MS;
    bool caught = false;
    std::map<ObjectGuid, uint32> melee;
    for (Unit* attacker : bot->getAttackers())
    {
        if (!attacker || !attacker->IsAlive())
            continue;
        // A fight the bot opened itself (the layer's own pick, or its victim) is its own to finish.
        if (attacker->GetGUID() == state.Target || attacker == bot->GetVictim())
            caught = true;
        // Still on the bot after `Bot.Target.CaughtMs` - in melee or shooting from range - it was
        // not outrun.
        auto const itr = state.AttackerSinceMs.find(attacker->GetGUID());
        uint32 const since = itr != state.AttackerSinceMs.end() ? itr->second : now;
        melee[attacker->GetGUID()] = since;
        if (now - since >= caughtMs)
            caught = true;
        if (standing)
            caught = true;
        // In melee and the bot is slower than it: it cannot be outrun.
        if (attacker->IsWithinMeleeRange(bot) && bot->GetSpeed(MOVE_RUN) + 0.01f < attacker->GetSpeed(MOVE_RUN))
            caught = true;
    }
    state.AttackerSinceMs = std::move(melee);

    if (!bot->getAttackers().empty()
        && (bot->HasAuraWithMechanic(uint64(1) << MECHANIC_DAZE) || bot->HasUnitState(UNIT_STATE_ROOT)
            || bot->HasRootAura()))
        caught = true;
    return caught;
}

BotTargetDecision BotTargetMgr::Decide(Player* bot, BotTargetState& state, BotTargetHints const& hints)
{
    uint32 const now = getMSTime();
    state.LastRunMs = now;
    Sample(bot, state);

    // Idle - nothing on the bot, nothing picked, nothing to rest for: the world scan is repeated at
    // most every `Bot.Target.IdleDecisionMs` (the scans are grid visits at the quest tick's 4 Hz).
    // The last decision's verb, not a substring of its key: a Walk (the approach back-off, the detour, the
    // leave) has an empty target and rule line 0, so its key `s|4||0|block` also held `|0|` and the next 750 ms yielded
    // to the step's own walk toward its point.
    uint32 const idleMs = uint32(std::max(0, sBotConfig->Target.IdleDecisionMs));
    if (state.Target.IsEmpty() && bot->getAttackers().empty() && !bot->IsInCombat()
        && state.LastFullDecisionMs && now - state.LastFullDecisionMs < idleMs && state.LastDecisionYield)
        return BotTargetDecision();
    state.LastFullDecisionMs = now;

    // The step acted at its point and the guide moved on: the way out is the lane walked in.
    if (!state.LaneLeaveActive && state.LaneActed && state.LaneStep != hints.Step && state.LaneTrail.size() >= 2 && !bot->GetVehicleBase())
        StartLeave(bot, state, "step_done");

    // The approach lane planner, within Bot.Approach.PlanRangeYd of the step's action point.
    // An approach under way keeps its plan out to half as far again (a fight on the lane's start walks the bot back).
    if (hints.Approach && hints.HasPoint && !bot->GetVehicleBase()
        && bot->GetExactDist2d(hints.X, hints.Y) <= sBotConfig->Approach.PlanRangeYd
            * (state.LaneEntered && state.LaneStep == hints.Step ? 1.5f : 1.0f))
    {
        // The planner's cost (`BOTPERF approach_plan`; acted = a full plan past the refresh early return).
        BotPerf::Scope const perfScope(BotPerf::Id::ApproachPlan);
        PlanLanes(bot, state, hints, now);
    }
    else if (state.LanePlanned)
    {
        state.LanePlanned = false;
        state.LaneDetour = false;
        state.LaneRunForVehicle = false;
    }
    UpdateSituation(bot, state, hints, now);
    // A travelling break-off walks away: the block does not answer what is on the bot meanwhile.
    if (state.Leaving && state.LeaveReason == "travel_break_off")
    {
        state.LastDecisionYield = true;
        return BotTargetDecision();
    }
    if (state.Situation == BotSituation::Approach && hints.Approach && state.LanePlanned)
        UpdateLane(bot, state, hints, now);
    else
    {
        state.LaneHold = false;
        state.LaneBlockers.clear();
        state.LaneRunForVehicle = false;
    }
    bool const caught = IsCaught(bot, state, now) || ItemFightOf(bot, hints);

    Block const block = ResolveBlock(bot, state.Situation);
    state.Block = block.Name;

    BotTargetDecision decision;
    if (!block.Program)
        return decision;

    if (state.ExcludedStep != hints.Step)
    {
        state.Excluded.clear();
        state.ExcludedEntries.clear();
        state.NoPath.clear();
        state.ExcludedStep = hints.Step;
    }
    TargetFacts facts(bot, hints, caught, state.Leaving, state, now);
    state.Candidates[0] = uint32(facts.InTheWayCount());
    state.Candidates[1] = uint32(facts.ObjectiveCount());
    state.Candidates[2] = uint32(facts.PartyFightCount());
    state.Candidates[3] = uint32(facts.InRangeCount());

    Creature* const current = state.Target.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*bot, state.Target);
    bool const currentLive = current && Fightable(bot, current, &hints.EventActors, &hints.Entries) && !state.Excluded.count(current->GetGUID())
        && !facts.ExcludedEntry(current);

    BotRotationDsl::Context ctx(bot, bot->GetVictim(), facts);
    // At the action point the step acts (the click, the use, the seat) unless something attacks the bot: no
    // pull and no rest there (a bot 4 yd from its gameobject rested to 95% in the Bloodsail camp instead of clicking).
    bool const actNow = state.Situation == BotSituation::Approach && state.LanePlanned && state.LaneAtPoint && !state.LaneHold
        && bot->getAttackers().empty();
    // An open `rest ready` window keeps its rule whatever the entry condition reads by now
    // (`self_mana_pct < 60` opened it; `ready_for_combat` ends it).
    bool const readyRestOpen = sBotQuestMgr->IsReadyRestOpen(bot);
    static std::vector<BotRotationDsl::Rule> const noRules;
    for (BotRotationDsl::Rule const& rule : actNow ? noRules : block.Program->Rules())
    {
        bool const heldOpen = readyRestOpen && rule.Action.Kind == BotRotationDsl::ActionKind::Rest && rule.Action.RestReady;
        if (!heldOpen && !BotRotationDsl::Program::Match(rule, ctx))
            continue;

        switch (rule.Action.Kind)
        {
            case BotRotationDsl::ActionKind::Noop:
                decision.Verb = BotTargetDecision::Kind::Hold;
                decision.RuleLine = rule.Line;
                break;
            case BotRotationDsl::ActionKind::Rest:
                // `rest mana <pct>` compares the bot's mana (a bot with no mana pool skips the
                // rule); a plain `rest <pct>` compares health.
                if (bot->IsInCombat())
                    continue;
                // `rest ready` holds until the bot is ready_for_combat and has nothing left
                // to sit out (a channel, a food / drink aura) - the rotation's cancel_channel ends those.
                if (rule.Action.RestReady)
                {
                    if (sBotRotationMgr->IsReadyForCombat(bot, facts) && !sBotQuestMgr->RestAuraUp(bot))
                        continue;
                    decision.Verb = BotTargetDecision::Kind::Rest;
                    decision.RestReady = true;
                    decision.RuleLine = rule.Line;
                    break;
                }
                if (rule.Action.RestMana
                    ? (bot->GetMaxPower(POWER_MANA) <= 0 || bot->GetPowerPct(POWER_MANA) >= float(rule.Action.RestPct))
                    : bot->GetHealthPct() >= float(rule.Action.RestPct))
                    continue;
                decision.Verb = BotTargetDecision::Kind::Rest;
                decision.RestPct = rule.Action.RestPct;
                decision.RestMana = rule.Action.RestMana;
                decision.RuleLine = rule.Line;
                break;
            case BotRotationDsl::ActionKind::Engage:
            {
                Unit* const unit = rule.Action.TargetExpr
                    ? BotRotationDsl::ResolveUnitGate(*rule.Action.TargetExpr, ctx)
                    : ctx.UnitFor(rule.Action.Target);
                Creature* pick = unit ? unit->ToCreature() : nullptr;
                if (!pick || !pick->IsAlive() || !bot->IsValidAttackTarget(pick))
                    continue;   // the action does not resolve: the next rule is asked

                // One fight at a time: the creature already picked is kept unless an earlier rule
                // wants another (an add on the bot outranks a pull in progress), or another one is
                // nearer than it by `Bot.Target.SwitchYd` - nearer by the walk, not the map.
                if (currentLive && current != pick && rule.Line >= state.TargetRule)
                {
                    bool keep = bot->GetVictim() == current;
                    if (!keep)
                    {
                        float const switchYd = sBotConfig->Target.SwitchYd;
                        float const walkCurrent = WalkDistance(bot, current, state, now);
                        // A walk is never shorter than the straight line: a pick that is not that much nearer
                        // on the map is not on the walk either (no path query).
                        keep = bot->GetDistance(pick) + switchYd > walkCurrent
                            || !(WalkDistance(bot, pick, state, now) + switchYd <= walkCurrent);
                    }
                    if (keep)
                        pick = current;
                }
                decision.Verb = BotTargetDecision::Kind::Engage;
                decision.Target = pick;
                decision.RuleLine = pick == current && current ? std::min(rule.Line, state.TargetRule) : rule.Line;
                if (state.Situation == BotSituation::Approach && pick != current
                    && std::find(state.LaneBlockers.begin(), state.LaneBlockers.end(), pick->GetGUID()) != state.LaneBlockers.end())
                {
                    std::string neighbours;
                    uint32 near = 0;
                    for (Unit* other : CreaturesAround(pick, sBotConfig->Target.PackRadius))
                        if (other != pick && BotAggroMap::IsThreat(other->ToCreature(), bot))
                        {
                            ++near;
                            if (neighbours.size() < 120)
                                neighbours += Trinity::StringFormat("{}{}@{:.1f}", neighbours.empty() ? "" : ",", other->GetEntry(), pick->GetDistance(other));
                        }
                    BotEvent("Combat", "approach", "pull").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId)
                        .UInt("zygor_step", hints.Order).UInt("entry", pick->GetEntry()).Str("guid", pick->GetGUID().ToString())
                        .Real("yd", bot->GetDistance(pick)).Real("hp_pct", bot->GetHealthPct()).UInt("neighbours", near)
                        .Str("near", neighbours).UInt("blockers", uint32(state.LaneBlockers.size())).Emit();
                }
                decision.IsObjective = facts.IsObjectiveEntry(pick->GetEntry());
                break;
            }
            default:
                continue;
        }
        break;
    }

    // Nothing matched, but the pick is still valid - live, fightable, not excluded, and still a
    // reason to fight (an objective or sticky entry of the step, an attacker, the party's fight, the bot's
    // victim): it is kept, wherever it stands (a rule's edge - `distance <= 30` - must not drop a pull the bot
    // is walking into, nor a chase that walks around a wall). A pick the bot cannot close on ends by the
    // unreachable give-up below (`Bot.Target.UnreachableMs`), not by its distance.
    if (decision.Verb == BotTargetDecision::Kind::Yield && currentLive && !actNow
        && ((!hints.HoldPosition && !hints.Grinding && facts.IsObjectiveEntry(current->GetEntry()))
            || bot->getAttackers().count(current) || facts.IsPartyFight(current) || bot->GetVictim() == current))
    {
        decision.Verb = BotTargetDecision::Kind::Engage;
        decision.Target = current;
        decision.RuleLine = state.TargetRule;
        decision.IsObjective = state.TargetIsObjective;
    }

    // On the approach lane. Caught short of the vehicle with it nearer than the way back, the bot runs for it
    // (the spellclick seat takes a bot in combat) instead of fighting in the camp; out of the fight, a lane through a
    // detour point is walked to that point first (the step's own walk goes straight at its point).
    if (state.Situation == BotSituation::Approach && state.LanePlanned)
    {
        bool run = false;
        float toPick = -1.0f, back = -1.0f;
        if (hints.ApproachVehicle && state.LaneHasPick && !bot->getAttackers().empty())
        {
            toPick = bot->GetExactDist2d(state.LanePickPos.x, state.LanePickPos.y);
            back = std::hypot(bot->GetPositionX() - state.LaneStartX, bot->GetPositionY() - state.LaneStartY);
            run = toPick < back && toPick <= sBotConfig->Approach.RunForVehicleYd;
            // Only where no avoid creature's reach (with the hold margin, and the patrol margin for a patrol, at its current
            // position) covers the vehicle or the run to it: a seated bot cannot fight back (a vehicle with a hostile creature such as Stable Master Kitrik
            // 28683 beside it is a trap). Refused, the bot fights where it is caught, or retreats.
            float line = -1.0f;
            if (run)
                if (Creature* const avoid = AvoidCovering(bot, G3D::Vector3(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()),
                    state.LanePickPos, &line))
                {
                    run = false;
                    if (!state.LaneRunRefused)
                        BotEvent("Combat", "approach", "run_refused").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId)
                            .UInt("zygor_step", hints.Order).Str("target_guid", state.LanePick.ToString()).Real("to_target_yd", toPick)
                            .UInt("avoid_entry", avoid->GetEntry()).Str("avoid_guid", avoid->GetGUID().ToString())
                            .Real("avoid_reach", BotAggroMap::Reach(avoid, bot)).Real("avoid_to_run_yd", line)
                            .Real("avoid_to_target_yd", avoid->GetExactDist2d(state.LanePickPos.x, state.LanePickPos.y))
                            .Bool("patrol", BotAggroMap::IsPatrol(avoid)).UInt("attackers", uint32(bot->getAttackers().size()))
                            .Real("hp_pct", bot->GetHealthPct()).Emit();
                    state.LaneRunRefused = true;
                }
        }
        if (bot->getAttackers().empty())
            state.LaneRunRefused = false;
        if (run)
        {
            if (!state.LaneRunForVehicle)
                BotEvent("Combat", "approach", "run_for_vehicle").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId)
                    .UInt("zygor_step", hints.Order).Str("target_guid", state.LanePick.ToString()).Real("to_target_yd", toPick)
                    .Real("back_yd", back).UInt("attackers", uint32(bot->getAttackers().size())).Real("hp_pct", bot->GetHealthPct()).Emit();
            decision = BotTargetDecision();
        }
        state.LaneRunForVehicle = run;
        if (state.LaneDetour && bot->GetExactDist2d(state.LaneDetourPos.x, state.LaneDetourPos.y) <= 4.0f)
            state.LaneDetour = false;
        if (!run && decision.Verb == BotTargetDecision::Kind::Yield && state.LaneDetour && !state.LaneHold)
        {
            decision.Verb = BotTargetDecision::Kind::Walk;
            decision.WalkX = state.LaneDetourPos.x;
            decision.WalkY = state.LaneDetourPos.y;
            decision.WalkZ = state.LaneDetourPos.z;
        }
        // Held while the avoid creature's reach (with its margins) covers where the bot stands - a patrol walked up to the
        // hold, or the hold is the action point itself: the bot backs off along the lane it walked, out of that reach.
        Creature* by = state.LaneHold ? ObjectAccessor::GetCreature(*bot, state.LaneHoldBy) : nullptr;
        bool const fight = bot->IsInCombat() || !bot->getAttackers().empty();
        // In a fight with no hold up, a creature that is not hostile and must not be fought (BotAggroMap::IsStrikeHazard)
        // whose body the fight stands beside is the hold creature of that fight: the bot's own area strikes would bring it,
        // so the bot walks out of its reach and fights from there, the same as beside an avoid creature it held off.
        bool const engaging = decision.Verb == BotTargetDecision::Kind::Engage && decision.Target && !decision.IsObjective;
        bool hazard = false;
        if (!by && (fight || engaging) && !run)
        {
            int32 const above = sBotConfig->Target.MaxLevelAbove;
            float const near = sBotConfig->Approach.HoldMarginYd + std::max(0.0f, sBotConfig->Approach.FightClearYd)
                + BotAggroMap::STRIKE_SPLASH_YD;
            float best = 0.0f;
            for (Unit* unit : CreaturesAround(bot, 120.0f))
            {
                Creature* const c = unit->ToCreature();
                if (!BotAggroMap::IsStrikeHazard(c, bot, above) || facts.IsObjectiveEntry(c->GetEntry()))
                    continue;
                float const over = BotAggroMap::Reach(c, bot) + near - bot->GetExactDist(c);
                if (over > 0.0f && (!by || over > best))
                {
                    by = c;
                    best = over;
                }
            }
            if (by)
            {
                hazard = true;
                state.LaneHoldWhy = "strike_reach";
            }
        }
        // Out of a fight, no pull starts beside the hazard: a pull of a creature inside its reach, or made from inside it,
        // lands the bot's first strikes there. The step's own walk goes on; an attack on the way is the fight branch's.
        if (hazard && !fight && engaging)
        {
            float const zone = BotAggroMap::Reach(by, bot) + sBotConfig->Approach.HoldMarginYd;
            if (bot->GetExactDist(by) <= zone || decision.Target->GetExactDist(by) <= zone)
            {
                if (state.LanePullRefusedBy != decision.Target->GetGUID())
                    BotEvent("Combat", "approach", "pull_refused").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId)
                        .UInt("zygor_step", hints.Order).UInt("entry", decision.Target->GetEntry()).Str("guid", decision.Target->GetGUID().ToString())
                        .UInt("hazard_entry", by->GetEntry()).Str("hazard_guid", by->GetGUID().ToString()).Real("reach", BotAggroMap::Reach(by, bot))
                        .Real("bot_yd", bot->GetExactDist(by)).Real("target_yd", decision.Target->GetExactDist(by)).Emit();
                state.LanePullRefusedBy = decision.Target->GetGUID();
                decision = BotTargetDecision();
            }
            by = nullptr;
            hazard = false;
        }
        if (!by || !fight || run)
            state.LaneBackOffCombat = false;
        if (by && !fight && (decision.Verb == BotTargetDecision::Kind::Hold || decision.Verb == BotTargetDecision::Kind::Yield))
        {
            float const extra = sBotConfig->Approach.HoldMarginYd + (BotAggroMap::IsPatrol(by) ? sBotConfig->Approach.PatrolMarginYd : 0.0f);
            G3D::Vector3 back;
            if (bot->GetExactDist(by) <= BotAggroMap::Reach(by, bot) + extra && TrailPointOutside(bot, state, by, extra, back)
                && std::hypot(back.x - bot->GetPositionX(), back.y - bot->GetPositionY()) > 2.0f)
            {
                if (state.LaneBackOffBy != by->GetGUID())
                    BotEvent("Combat", "approach", "back_off").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId).UInt("zygor_step", hints.Order)
                        .UInt("entry", by->GetEntry()).Str("guid", by->GetGUID().ToString()).Str("why", state.LaneHoldWhy)
                        .Real("bot_yd", bot->GetExactDist(by)).Real("reach", BotAggroMap::Reach(by, bot)).Real("extra_yd", extra)
                        .Real("to_x", back.x).Real("to_y", back.y).Bool("at_point", state.LaneAtPoint).Bool("in_combat", false)
                        .UInt("attackers", 0).Emit();
                state.LaneBackOffBy = by->GetGUID();
                decision = BotTargetDecision();
                decision.Verb = BotTargetDecision::Kind::Walk;
                decision.WalkX = back.x;
                decision.WalkY = back.y;
                decision.WalkZ = back.z;
            }
        }
        // Held and in a fight (the hold creature is not in it - UpdateLane ends the hold when it is). Within the
        // hold creature's reach + margins the bot walks out along the lane as walked (a melee attacker follows it) to a
        // point Bot.Approach.FightClearYd further out, and fights only from there: a back-off under way runs to that point
        // before anything is engaged (the walk stops the bot's attack; re-engaging at the edge looped stop/attack). A
        // target standing inside that reach is never engaged nor chased: the bot holds outside it - a ranged bot shoots one
        // within its own reach.
        else if (by && fight && !run)
        {
            float const extra = sBotConfig->Approach.HoldMarginYd + (BotAggroMap::IsPatrol(by) ? sBotConfig->Approach.PatrolMarginYd : 0.0f);
            float const clear = std::max(0.0f, sBotConfig->Approach.FightClearYd);
            float const zone = BotAggroMap::Reach(by, bot) + extra;
            float const botYd = bot->GetExactDist(by);
            G3D::Vector3 back;
            bool walk = false;
            // The lane as walked first; where it never left the reach, the point straight away from the creature.
            bool hasBack = TrailPointOutside(bot, state, by, extra + clear, back);
            if ((!hasBack || by->GetExactDist(back.x, back.y, back.z) <= zone) && (botYd <= zone || state.LaneBackOffCombat))
            {
                G3D::Vector3 radial;
                if (RadialPointOutside(bot, by, extra + clear, radial))
                {
                    back = radial;
                    hasBack = true;
                }
            }
            if ((botYd <= zone || state.LaneBackOffCombat) && hasBack
                && std::hypot(back.x - bot->GetPositionX(), back.y - bot->GetPositionY()) > 2.0f)
                walk = true;
            if (walk)
            {
                if (!state.LaneBackOffCombat)
                {
                    std::string attackers;
                    for (Unit* a : bot->getAttackers())
                        if (a && a->IsAlive() && attackers.size() < 120)
                            attackers += Trinity::StringFormat("{}{}@{:.1f}", attackers.empty() ? "" : ",", a->GetEntry(), a->GetExactDist(by));
                    BotEvent("Combat", "approach", "back_off").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId).UInt("zygor_step", hints.Order)
                        .UInt("entry", by->GetEntry()).Str("guid", by->GetGUID().ToString()).Str("why", state.LaneHoldWhy)
                        .Real("bot_yd", botYd).Real("reach", BotAggroMap::Reach(by, bot)).Real("extra_yd", extra + clear)
                        .Real("to_x", back.x).Real("to_y", back.y).Bool("at_point", state.LaneAtPoint).Bool("in_combat", true)
                        .UInt("attackers", uint32(bot->getAttackers().size())).Str("attackers_at", attackers).Emit();
                }
                state.LaneBackOffCombat = true;
                state.LaneBackOffBy = by->GetGUID();
                decision = BotTargetDecision();
                decision.Verb = BotTargetDecision::Kind::Walk;
                decision.WalkX = back.x;
                decision.WalkY = back.y;
                decision.WalkZ = back.z;
            }
            else
            {
                state.LaneBackOffCombat = false;
                // Outside the reach: what stands inside it is not engaged; the nearest attacker outside it is, else the bot
                // stands (an attacker in melee follows it out). One the bot hits from where it stands - in its melee range, or
                // a ranged bot's reach - is fought: a melee attacker on the reach's side of a bot that cannot leave it was
                // otherwise never answered.
                auto inside = [&](Unit const* u) { return u->GetExactDist(by) <= zone; };
                auto canHit = [&](Unit const* u)
                {
                    return bot->IsWithinMeleeRange(u)
                        || (facts.Reach() > 8.0f && bot->GetDistance(u) <= facts.Reach() && bot->IsWithinLOSInMap(u));
                };
                if (decision.Verb != BotTargetDecision::Kind::Engage && bot->GetVictim() && bot->GetVictim() != by
                    && inside(bot->GetVictim()) && !canHit(bot->GetVictim()))
                {
                    decision = BotTargetDecision();
                    decision.Verb = BotTargetDecision::Kind::Hold;
                    decision.StopAttack = true;
                }
                else if (decision.Verb == BotTargetDecision::Kind::Engage && decision.Target && decision.Target != by
                    && inside(decision.Target) && !canHit(decision.Target))
                {
                    Creature* alt = nullptr;
                    for (Unit* a : bot->getAttackers())
                    {
                        Creature* const c = a ? a->ToCreature() : nullptr;
                        if (!c || !c->IsAlive() || c == by || !bot->IsValidAttackTarget(c) || (inside(c) && !canHit(c)))
                            continue;
                        if (!alt || bot->GetExactDist(c) < bot->GetExactDist(alt))
                            alt = c;
                    }
                    if (alt)
                    {
                        decision.Target = alt;
                        decision.IsObjective = facts.IsObjectiveEntry(alt->GetEntry());
                    }
                    else
                    {
                        decision = BotTargetDecision();
                        decision.Verb = BotTargetDecision::Kind::Hold;
                        decision.StopAttack = true;
                    }
                }
            }
        }
    }

    // Leaving by the same lane - nothing on the bot: it walks back along the lane it cleared until it is outside
    // every threat's reach (what the step's own walk toward the guide's next point would cut through).
    if (state.LaneLeaveActive && !bot->GetVehicleBase())
    {
        G3D::Vector3 out;
        if (bot->getAttackers().empty() && !bot->IsInCombat() && decision.Verb != BotTargetDecision::Kind::Engage
            && LeaveWaypoint(bot, bot, state, out))
        {
            decision = BotTargetDecision();
            decision.Verb = BotTargetDecision::Kind::Walk;
            decision.WalkX = out.x;
            decision.WalkY = out.y;
            decision.WalkZ = out.z;
        }
    }

    // An engaged creature the bot neither hits nor closes on is dropped. closing on it is
    // its walk distance shrinking (a yard at a time); hitting it is its attacking the bot, or the bot standing
    // in its reach with sight of it. The tracker follows the creature: a yield keeps it, so a pick dropped and
    // taken again does not start over; a new pick or the creature's death ends it.
    if (decision.Verb == BotTargetDecision::Kind::Engage && decision.Target)
    {
        Creature* const t = decision.Target;
        // A melee bot under a creature nobody fights yet (a bird hovering just over its swing) hits it only in melee range.
        bool const swings = facts.Reach() > 8.0f || t->IsEngaged() || bot->IsWithinMeleeRange(t);
        bool const hitting = bot->getAttackers().count(t)
            || (swings && bot->GetDistance(t) <= facts.Reach() + 2.0f && bot->IsWithinLOSInMap(t));

        // The pick is dropped for the rest of the step as one the bot cannot reach.
        auto const dropUnreachable = [&](uint32 ms, float walk)
        {
            state.Excluded.insert(t->GetGUID());
            state.NoPath.erase(t->GetGUID());
            BotEvent("Combat", "target", "unreachable").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId).Str("name", t->GetName())
                .UInt("entry", t->GetEntry()).UInt("spawn", t->GetSpawnId()).UInt("ms", ms)
                .Real("closest_yd", std::isfinite(state.UnhitBestDistance) ? state.UnhitBestDistance : -1.0f)
                .Real("walk_yd", std::isfinite(walk) ? walk : -1.0f).Real("distance", bot->GetDistance(t)).Emit();
            state.UnhitTarget.Clear();
            state.NoPathTickTarget.Clear();
            state.Target.Clear();
            state.TargetRule = 0;
            state.TargetPickMs = 0;
            state.TargetIsObjective = false;
            state.LastFullDecisionMs = 0;
            return Decide(bot, state, hints);
        };

        // The no-path total counts while the creature is the bot's attacker, and nothing on the first tick of
        // an engage. An excluded creature still attacking is not counted again.
        uint32 const awayMs = now - state.NoPathTickMs;     // since the last tick that engaged
        uint32 const tickMs = state.NoPathTickTarget == t->GetGUID() ? std::min(now - state.NoPathTickMs, BOT_NO_PATH_MAX_TICK_MS) : 0;
        state.NoPathTickTarget = t->GetGUID();
        state.NoPathTickMs = now;
        if (!state.Excluded.count(t->GetGUID()))
        {
            auto const tracked = state.NoPath.find(t->GetGUID());
            if (!bot->getAttackers().count(t))
            {
                if (tracked != state.NoPath.end())
                    tracked->second.ClearMs = 0;
            }
            else if (t->CanNotReachTarget())
            {
                BotTargetState::NoPathEntry& entry = state.NoPath[t->GetGUID()];
                entry.ClearMs = 0;
                entry.NoPathMs += tickMs;
                if (entry.NoPathMs && entry.NoPathMs >= uint32(std::max(0, sBotConfig->Target.UnreachableMs)))
                    return dropUnreachable(entry.NoPathMs, WalkDistance(bot, t, state, now));
            }
            else if (tracked != state.NoPath.end())
            {
                // Only a creature in melee has reached the bot: one that stalls at the end of a path short of it
                // reads as having a path until the stall is counted.
                tracked->second.ClearMs = tickMs && bot->IsWithinMeleeRange(t) ? tracked->second.ClearMs + tickMs : 0;
                if (tracked->second.ClearMs >= BOT_NO_PATH_RESET_MS)
                    state.NoPath.erase(tracked);
            }
        }

        if (state.UnhitTarget != t->GetGUID())
        {
            state.UnhitTarget = t->GetGUID();
            state.UnhitSinceMs = now;
            state.UnhitBestDistance = hitting ? -1.0f : WalkDistance(bot, t, state, now);
            state.UnharmedSinceMs = now;
            state.UnharmedLowHealth = t->GetHealth();
        }
        else if (hitting)
        {
            state.UnhitSinceMs = now;
            state.UnhitBestDistance = -1.0f;    // the next walk measured is the new baseline
        }
        else if (awayMs > BOT_UNHIT_AWAY_MS)
        {
            // Something else had the bot since: that time does not count, and the way is measured from where it stands now.
            state.UnhitSinceMs += std::min(awayMs, now - state.UnhitSinceMs);
            state.UnhitBestDistance = WalkDistance(bot, t, state, now);
        }
        else if (float const walk = WalkDistance(bot, t, state, now); state.UnhitBestDistance < 0.0f || walk < state.UnhitBestDistance - 1.0f)
        {
            // The first walk measured after a hit, or a yard closer: progress.
            state.UnhitSinceMs = now;
            state.UnhitBestDistance = walk;
        }
        else if (now - state.UnhitSinceMs >= uint32(std::max(0, sBotConfig->Target.UnreachableMs)))
            return dropUnreachable(now - state.UnhitSinceMs, walk);

        // Hit but unharmed: a creature that is not fighting anyone and whose health never falls below its lowest
        // seen (it drops each fight and heals back out of combat, or it is immune) is given up with its whole entry.
        // The step's objectives and its event's actors are kept: their fight is the step.
        bool const keep = t->GetVictim() || facts.IsObjectiveEntry(t->GetEntry())
            || std::find(hints.EventActors.begin(), hints.EventActors.end(), t->GetEntry()) != hints.EventActors.end();
        if (!hitting || keep || t->GetHealth() < state.UnharmedLowHealth)
        {
            state.UnharmedSinceMs = now;
            state.UnharmedLowHealth = t->GetHealth();
        }
        else if (now - state.UnharmedSinceMs >= BOT_UNHARMED_GIVE_UP_MS)
        {
            state.Excluded.insert(t->GetGUID());
            state.ExcludedEntries.insert(t->GetEntry());
            BotEvent("Combat", "target", "unharmed").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId).Str("name", t->GetName())
                .UInt("entry", t->GetEntry()).UInt("spawn", t->GetSpawnId()).UInt("ms", now - state.UnharmedSinceMs)
                .Real("hp_pct", t->GetHealthPct()).Real("distance", bot->GetDistance(t)).Emit();
            state.UnhitTarget.Clear();
            state.Target.Clear();
            state.TargetRule = 0;
            state.TargetPickMs = 0;
            state.TargetIsObjective = false;
            state.LastFullDecisionMs = 0;
            return Decide(bot, state, hints);
        }
    }
    else if (!state.UnhitTarget.IsEmpty())
    {
        state.NoPathTickTarget.Clear();
        Creature* const t = ObjectAccessor::GetCreature(*bot, state.UnhitTarget);
        if (!t || !t->IsAlive())
            state.UnhitTarget.Clear();
    }

    // The walk distance's cost, once a minute per bot that queried it.
    if (!state.WalkStatSinceMs)
        state.WalkStatSinceMs = now;
    else if (now - state.WalkStatSinceMs >= 60000)
    {
        if (state.WalkQueries || state.WalkHits)
            BotEvent("Combat", "target", "walk_cost").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId)
                .UInt("ms", now - state.WalkStatSinceMs).UInt("queries", state.WalkQueries).UInt("hits", state.WalkHits)
                .UInt("cached", uint32(state.WalkCache.size())).Emit();
        state.WalkQueries = 0;
        state.WalkHits = 0;
        state.WalkStatSinceMs = now;
    }

    // The decision line: logged when the verb or the pick changes, which is what a reader follows.
    std::string const line = Trinity::StringFormat("{} {} ({}{}) by '{}' line {}",
        BotSituationName(state.Situation),
        decision.Verb == BotTargetDecision::Kind::Engage ? "engage"
            : decision.Verb == BotTargetDecision::Kind::Rest ? "rest"
            : decision.Verb == BotTargetDecision::Kind::Hold ? "hold"
            : decision.Verb == BotTargetDecision::Kind::Walk ? "walk" : "yield",
        decision.Target ? decision.Target->GetName() : std::string(decision.Verb == BotTargetDecision::Kind::Rest
            ? Trinity::StringFormat("to {}%", uint32(decision.RestPct)) : "-"),
        decision.Target ? Trinity::StringFormat(", entry {}, {:.0f} yd, {:.0f}% hp{}", decision.Target->GetEntry(),
            bot->GetDistance(decision.Target), decision.Target->GetHealthPct(), decision.IsObjective ? ", objective" : "")
            : std::string(),
        block.Name, decision.RuleLine);
    // Logged when the situation, the verb, the pick or the rule changes - not its distance or health.
    std::string const key = Trinity::StringFormat("{}|{}|{}|{}|{}", uint8(state.Situation), uint8(decision.Verb),
        decision.Target ? decision.Target->GetGUID().ToString() : std::string(), decision.RuleLine, block.Name);
    state.LastDecision = line;
    state.LastDecisionYield = decision.Verb == BotTargetDecision::Kind::Yield;
    if (key != state.LastDecisionKey)
    {
        BotEvent ev("Combat", "target", "decision");
        ev.Bot(bot).Span(hints.EvAttemptId, hints.EvTripId).Str("situation", BotSituationName(state.Situation))
            .Str("verb", decision.Verb == BotTargetDecision::Kind::Engage ? "engage"
                : decision.Verb == BotTargetDecision::Kind::Rest ? "rest"
                : decision.Verb == BotTargetDecision::Kind::Hold ? "hold"
                : decision.Verb == BotTargetDecision::Kind::Walk ? "walk" : "yield");
        if (decision.Target)
            ev.UInt("entry", decision.Target->GetEntry()).Str("guid", decision.Target->GetGUID().ToString())
                .Str("name", decision.Target->GetName()).Real("distance", bot->GetDistance(decision.Target))
                .Real("hp", decision.Target->GetHealthPct()).Bool("objective", decision.IsObjective);
        // The shortest walk the tracker has measured to the pick: -1 in reach of it or with no way to it.
        if (decision.Verb == BotTargetDecision::Kind::Engage)
            ev.Real("walk_yd", std::isfinite(state.UnhitBestDistance) ? state.UnhitBestDistance : -1.0f);
        if (decision.Verb == BotTargetDecision::Kind::Rest)
            ev.UInt("rest_pct", decision.RestPct);
        ev.Str("rule", block.Name).UInt("line", decision.RuleLine).Real("bot_hp", bot->GetHealthPct())
            .Json("candidates", Trinity::StringFormat(R"({{"attackers":{},"party_fights":{},"in_the_way":{},"objectives":{},"in_range":{}}})",
                facts.Attackers().size(), facts.PartyFightCount(), facts.InTheWayCount(), facts.ObjectiveCount(), facts.InRangeCount()))
            .Emit();
        state.LastDecisionKey = key;
    }

    if (decision.Verb == BotTargetDecision::Kind::Engage)
    {
        if (state.Target != decision.Target->GetGUID())
        {
            state.TargetPickDistance = bot->GetDistance(decision.Target);
            state.TargetPickMs = now;
        }
        state.Target = decision.Target->GetGUID();
        state.TargetRule = decision.RuleLine;
        state.TargetIsObjective = decision.IsObjective;
    }
    else
    {
        state.Target.Clear();
        state.TargetRule = 0;
        state.TargetPickMs = 0;
        state.TargetIsObjective = false;
    }
    return decision;
}

void BotTargetMgr::Sample(Player* bot, BotTargetState& state)
{
    BotPerf::Scope const perfScope(BotPerf::Id::TargetSample);
    uint32 const now = getMSTime();
    if (state.LastSampleMs && now - state.LastSampleMs < SAMPLE_INTERVAL_MS)
        return;
    state.LastSampleMs = now;

    std::map<ObjectGuid, uint64> seen;
    std::set<ObjectGuid> noDamage;
    for (Unit* attacker : bot->getAttackers())
        if (attacker && attacker->IsAlive())
        {
            seen[attacker->GetGUID()] = attacker->GetHealth();
            if (TakesNoDamage(attacker))
                noDamage.insert(attacker->GetGUID());
        }

    if (seen.empty())
    {
        // Out of the fight: the next one starts its own samples.
        state.Samples.clear();
        state.EnemyHp.clear();
        state.NoDamage.clear();
        state.Dealt = 0.0;
        state.Taken = 0.0;
        state.DealtSinceMs = 0;
        state.LastBotHp = bot->GetHealth();
        return;
    }

    // Damage dealt: what every known enemy lost since the last sample - all of it, for one that died.
    double const dealtBefore = state.Dealt;
    for (auto const& [guid, lastHp] : state.EnemyHp)
    {
        auto const itr = seen.find(guid);
        if (itr != seen.end())
        {
            if (itr->second < lastHp)
                state.Dealt += double(lastHp - itr->second);
        }
        else if (Unit* const unit = ObjectAccessor::GetUnit(*bot, guid); !unit || !unit->IsAlive())
            state.Dealt += double(lastHp);
    }
    // The rate dealt while an enemy took no damage is what its companions lost beside it: once damage gets through to it,
    // the kill rate is measured anew.
    bool const damageable = std::ranges::any_of(state.NoDamage, [&](ObjectGuid const& guid) { return seen.contains(guid) && !noDamage.contains(guid); });
    state.EnemyHp = std::move(seen);
    state.NoDamage = std::move(noDamage);

    // Damage taken, net of healing - the rate the bot's health actually falls at.
    uint64 const hp = bot->GetHealth();
    if (state.LastBotHp)
        state.Taken += double(int64(state.LastBotHp) - int64(hp));
    state.LastBotHp = hp;

    if (damageable)
    {
        state.Dealt = 0.0;
        state.DealtSinceMs = 0;
    }

    // The kill rate is measured from the fight's first damage dealt: the time before it (the attackers closing
    // in, the bot's first swing) is not the rate the fight is won at. The clock starts at the last sample
    // without damage, the earliest the first hit can have landed.
    if (!state.DealtSinceMs && dealtBefore <= 0.0 && state.Dealt > 0.0)
        state.DealtSinceMs = state.Samples.empty() ? now : state.Samples.back().Ms;

    state.Samples.push_back({ now, state.Dealt, state.Taken });
    uint32 const window = uint32(std::max(1000, sBotConfig->Retreat.WindowMs));
    while (!state.Samples.empty() && now - state.Samples.front().Ms > window)
        state.Samples.pop_front();
}

bool BotTargetMgr::TakesNoDamage(Unit const* unit)
{
    if (!unit)
        return false;
    if (unit->IsImmunedToDamage(SPELL_SCHOOL_MASK_ALL))
        return true;
    if (!unit->IsCreature())
        return false;
    // A script sets the amount below zero for an absorb it decides per hit; on a creature that is the whole hit.
    for (AuraEffect const* const absorb : unit->GetAuraEffectsByType(SPELL_AURA_SCHOOL_ABSORB))
        if (absorb->GetAmount() < 0 && (absorb->GetMiscValue() & SPELL_SCHOOL_MASK_ALL) == SPELL_SCHOOL_MASK_ALL)
            return true;
    return false;
}

bool BotTargetMgr::ProjectsLoss(Player* bot, BotTargetState const& state, float& timeToDie, float& timeToKill) const
{
    timeToDie = std::numeric_limits<float>::infinity();
    timeToKill = std::numeric_limits<float>::infinity();
    if (state.Samples.size() < 2)
        return false;

    BotTargetState::Sample const& first = state.Samples.front();
    BotTargetState::Sample const& last = state.Samples.back();
    uint32 const minSpan = uint32(std::max(0, sBotConfig->Retreat.MinSampleMs));
    uint32 const span = last.Ms - first.Ms;
    if (span < minSpan || span == 0)
        return false;

    // Damage taken: the window's rate - a fight that turns (an add, a hard hitter) shows in it at once.
    double const seconds = double(span) / 1000.0;
    double const takenRate = (last.Taken - first.Taken) / seconds;
    // Damage dealt: the fight's own rate since its first damage, over at least `Bot.Retreat.MinSampleMs`. A
    // builder/spender melee deals it in a few large hits (a level-8 Demon Hunter's Demon's Bite and Chaos Strike
    // take a Webwood Spider in three or four), so a window that opens before the first hit or holds one or two
    // of them measure a kill rate far too low.
    uint32 const dealtSpan = state.DealtSinceMs ? last.Ms - state.DealtSinceMs : 0;
    double const dealtRate = dealtSpan >= std::max<uint32>(minSpan, 1) ? last.Dealt / (double(dealtSpan) / 1000.0) : 0.0;

    // An enemy that takes no damage now is not one the measured rate kills: the fight is projected over the others.
    uint64 enemyHp = 0;
    for (auto const& [guid, hp] : state.EnemyHp)
        if (!state.NoDamage.contains(guid))
            enemyHp += hp;

    if (takenRate > 0.0)
        timeToDie = float(double(bot->GetHealth()) / takenRate);
    if (dealtRate > 0.0)
        timeToKill = float(double(enemyHp) / dealtRate);

    // No damage dealt yet is no projection - a melee bot closing on a caster, an opener in flight -
    // so the kill rate must have been measured (the health floor answers a bot that cannot hurt its
    // attacker at all). A fight the bot outlasts for longer than the horizon is not lost yet either:
    // five seconds of rates are too noisy to abandon a long fight on.
    float const margin = sBotConfig->Retreat.Margin;
    float const horizon = float(std::max(0, sBotConfig->Retreat.HorizonMs)) / 1000.0f;
    return std::isfinite(timeToDie) && std::isfinite(timeToKill) && timeToDie <= horizon
        && timeToDie * margin < timeToKill;
}

std::string BotTargetMgr::Describe(Player* bot, BotTargetState const& state, BotTargetHints const& hints) const
{
    float ttd = 0.0f;
    float ttk = 0.0f;
    bool const loss = ProjectsLoss(bot, state, ttd, ttk);
    Creature* const target = state.Target.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*bot, state.Target);
    return Trinity::StringFormat(
        "situation {} (score {:.2f}, step {}, since {:.0f} s), block '{}', last ran {} ms ago\n"
        "last decision: {}\n"
        "target: {}\n"
        "hints: {} objective entr(y/ies), {} sticky, quest {}, item {}, point {}, grinding {}\n"
        "candidates (last decision): {} in the way, {} objective(s), {} party fight(s), {} in range; {} attacker(s) now\n"
        "projection: time to die {:.1f} s, time to kill {:.1f} s, {} sample(s){}\n"
        "area: {}\n"
        "grab: {}\n"
        "approach: {}",
        BotSituationName(state.Situation), state.Score, state.SituationStep,
        state.SituationSinceMs ? float(getMSTime() - state.SituationSinceMs) / 1000.0f : 0.0f, state.Block,
        state.LastRunMs ? getMSTime() - state.LastRunMs : 0,
        state.LastDecision.empty() ? "-" : state.LastDecision,
        target ? Trinity::StringFormat("'{}' (entry {}, {:.0f} yd, {:.0f}% hp, rule line {})", target->GetName(),
            target->GetEntry(), bot->GetDistance(target), target->GetHealthPct(), state.TargetRule) : std::string("-"),
        hints.Entries.size(), hints.StickyEntries.size(), hints.QuestId, hints.ItemId,
        hints.HasPoint ? Trinity::StringFormat("({:.0f}, {:.0f}) {:.0f} yd", hints.X, hints.Y, bot->GetDistance(hints.X, hints.Y, hints.Z))
            : std::string("-"),
        hints.Grinding ? "yes" : "no",
        state.Candidates[0], state.Candidates[1], state.Candidates[2], state.Candidates[3], bot->getAttackers().size(),
        ttd, ttk, state.Samples.size(), loss ? " - LOSING" : "",
        state.AreaSinceMs ? Trinity::StringFormat("{} on step {}, {:.0f} s, {:.0f} yd walked, {} kill(s)",
            BotSituationName(state.AreaSituation), state.AreaStep, float(getMSTime() - state.AreaSinceMs) / 1000.0f,
            state.AreaYards, state.AreaKills) : std::string("-"),
        state.Situation != BotSituation::GrabAndGo ? std::string(hints.GrabAndGo ? "step is grab_and_go" : "-")
            : Trinity::StringFormat("{}, break-offs {} on step {}",
                state.Leaving ? Trinity::StringFormat("leaving ({}) from step {}, {:.0f} s, {:.0f} yd from the grab point, {} attacker(s) at start, max level diff {}",
                    state.LeaveReason, int64(state.LeaveStep == UINT32_MAX ? -1 : int64(state.LeaveStep)),
                    float(getMSTime() - state.LeaveSinceMs) / 1000.0f,
                    bot->GetMapId() == state.LeaveMap ? bot->GetExactDist2d(state.LeaveX, state.LeaveY) : 0.0f,
                    state.LeaveAttackers, state.LeaveMaxLevelDiff)
                    : std::string(state.GrabHeld ? (state.FoughtBack ? "held: fighting back" : "held: left, in combat") : "approach (before the grab)"),
                state.BreakOffs,
                state.BreakOffStep == UINT32_MAX ? -1 : int64(state.BreakOffStep)),
        // The lane hold (`approach: hold <entry> <why> ...`).
        !state.LanePlanned ? std::string("-") : state.LaneHold
            ? Trinity::StringFormat("hold {} {} {} ms{}", state.LaneHoldBy.GetEntry(), state.LaneHoldWhy, getMSTime() - state.LaneHoldSinceMs,
                state.LaneBackOffCombat ? ", backing off in a fight" : "")
            : Trinity::StringFormat("lane {}{}", state.LaneKind, state.LaneBlocked ? " blocked" : ""));
}
