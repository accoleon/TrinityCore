/*
 * Player bots (local/out-of-tree), roadmap item 810: see BotTargetMgr.h.
 */
#include "BotTargetMgr.h"
#include "BotAI.h"
#include "BotEventLog.h"
#include "BotQuestMgr.h"
#include "BotRotationMgr.h"
#include "CellImpl.h"
#include "Config.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "DatabaseEnv.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "Log.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Pet.h"
#include "Player.h"
#include "SpellAuraDefines.h"
#include "StringFormat.h"
#include "Timer.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <set>

namespace
{
    using BotRotationDsl::Element;
    using BotRotationDsl::ElementFact;
    using BotRotationDsl::BotFact;
    using BotRotationDsl::Set;

    constexpr float OBJECTIVE_SEARCH_RANGE = 120.0f;   // the quest controller's creature search
    constexpr uint32 SAMPLE_INTERVAL_MS = 200;
    // Height between the bot and an unseen creature past which the creature stands on another floor (a deck, a
    // ledge): the ship decks of Two By Sea lie 5-7 yd apart.
    constexpr float IN_THE_WAY_FLOOR_DZ = 4.5f;

    char const* const SITUATION_NAMES[] = { "travelling", "objective_area", "grinding", "grab_and_go" };

    // The block every situation plays when no strategy maps it (an empty or missing table): the
    // same text `bot_rotations_dsl/_targeting/` ships, so a stack without the rows still fights.
    char const* const BUILTIN_CLEAR =
        "when any(attackers, true) -> engage lowest_hp(attackers, distance <= reach + 5)\n"
        "when any(attackers, true) -> engage nearest(attackers, true)\n"
        "when any(party_fights, true) -> engage nearest(party_fights, true)\n"
        "when not in_combat and self_hp_pct < 80 -> rest 80\n"
        "when any(in_range, true) -> engage edge(in_range, true)\n"
        "when any(in_the_way, true) -> engage edge(in_the_way, true)\n"
        "when any(objectives, true) -> engage edge(objectives, true)\n";
    char const* const BUILTIN_TRAVEL =
        "when caught -> engage lowest_hp(attackers, distance <= reach + 5)\n"
        "when caught -> engage nearest(attackers, true)\n"
        "when any(party_fights, true) -> engage nearest(party_fights, true)\n"
        "when not in_combat and self_hp_pct < 80 and any(objectives, distance <= 30) -> rest 80\n"
        "when any(objectives, distance <= 30) -> engage nearest(objectives, distance <= 30)\n";

    // Item 813: the same text `bot_rotations_dsl/_targeting/grab_and_go.dsl` ships.
    char const* const BUILTIN_GRAB =
        "when not leaving and any(attackers, true) -> engage lowest_hp(attackers, distance <= reach + 5)\n"
        "when not leaving and any(attackers, true) -> engage nearest(attackers, true)\n"
        "when not leaving and any(party_fights, true) -> engage nearest(party_fights, true)\n"
        "when not in_combat and self_hp_pct < 80 -> rest ready\n"
        "when not in_combat and (self_mana_pct < 60 or drinking) -> rest ready\n"
        "when not leaving and any(objectives, true) -> engage nearest(objectives, true)\n";

    // Item 813: an attacker that has been in melee of a leaving bot and faster than it for this long has
    // caught it (`fight_back`). The leaving starts in melee of what is on the bot, so the class kit's
    // crowd control and escape (one rotation tick later) must get to act before the speed test counts.
    constexpr uint32 LEAVE_OUTRUN_GRACE_MS = 1500;

    float Cfg(char const* key, float def) { return sConfigMgr->GetFloatDefault(key, def); }

    /// Item 813: a drop-combat or immunity aura (Divine Shield, Vanish's stealth, Feign Death, Invisibility):
    /// a leaving bot under one is not caught, whatever stands in melee of it.
    bool HasEscapeAura(Player* bot)
    {
        return bot->HasAuraType(SPELL_AURA_FEIGN_DEATH) || bot->HasAuraType(SPELL_AURA_MOD_STEALTH)
            || bot->HasAuraType(SPELL_AURA_MOD_INVISIBILITY) || bot->HasAuraType(SPELL_AURA_SCHOOL_IMMUNITY)
            || bot->HasAuraType(SPELL_AURA_DAMAGE_IMMUNITY);
    }

    /// Item 813: the live attackers on the bot, their count and the highest level above the bot.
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
    bool Fightable(Player* bot, Creature* c, std::vector<uint32> const* eventActors = nullptr)
    {
        if (!c || !c->IsAlive() || c->IsCritter() || c->IsTotem() || c->IsInEvadeMode())
            return false;
        if (CreatureTemplate const* const info = c->GetCreatureTemplate())
            if (info->type == CREATURE_TYPE_NON_COMBAT_PET || info->type == CREATURE_TYPE_TOTEM)
                return false;
        if (OwnedByPlayer(c) || !bot->IsValidAttackTarget(c))
            return false;
        if (Unit* const victim = c->GetVictim())
            if (victim->GetCharmerOrOwnerPlayerOrPlayerItself() && !IsOurs(bot, victim)
                && !(eventActors && std::find(eventActors->begin(), eventActors->end(), c->GetEntry()) != eventActors->end()))
                return false;
        return true;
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
        TargetFacts(Player* bot, BotTargetHints const& hints, bool caught, bool leaving, std::set<ObjectGuid> const& excluded)
            : _bot(bot), _hints(hints), _caught(caught), _leaving(leaving), _excluded(excluded), _base(sBotRotationMgr->DslSource())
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
            if (!hints.HoldPosition)
            {
                if (!hints.Grinding)
                    BuildObjectives();
                BuildInTheWay();
                // Item 811: the objectives a ranged posture can open on from where it stands.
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

        Unit* UnitFor(Player* bot, Unit* victim, BotRotationDsl::TargetKind kind, uint8 healBandPct) const override
        {
            if (kind == BotRotationDsl::TargetKind::Attacker)
                return Nearest(_attackers);
            return _base.UnitFor(bot, victim, kind, healBandPct);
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
                case Set::AliveAttackers:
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
                case ElementFact::AttackingMe:
                    return (unit->GetVictim() == bot
                        || std::find(_attackers.begin(), _attackers.end(), unit) != _attackers.end()) ? 1 : 0;
                case ElementFact::LevelDiff:   return int64(unit->GetLevelForTarget(bot)) - int64(bot->GetLevel());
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

        // The live enemies on the bot and on its pet - the fight it is already in.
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
            if (Pet* const pet = _bot->GetPet())
                take(pet);
        }

        // Enemies fighting a party member in reach (`Bot.Assist.Leash`): the party's fight.
        void BuildPartyFights()
        {
            Group* const group = _bot->GetGroup();
            if (!group)
                return;
            float const leash = Cfg("Bot.Assist.Leash", 40.0f);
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

        // The step's objective creatures in reach of the search, and its sticky kills in theirs.
        void BuildObjectives()
        {
            float const stickyRadius = Cfg("Bot.Questing.StickyKillRadius", 30.0f);
            auto const take = [this](uint32 entry, float range)
            {
                std::list<Creature*> creatures;
                _bot->GetCreatureListWithEntryInGrid(creatures, entry, range);
                for (Creature* c : creatures)
                    if (Fightable(_bot, c, &_hints.EventActors) && !_excluded.count(c->GetGUID()))
                        AddUnique(_objectives, c);
            };
            for (uint32 entry : _hints.Entries)
                take(entry, OBJECTIVE_SEARCH_RANGE);
            if (stickyRadius > 0.0f)
                for (uint32 entry : _hints.StickyEntries)
                    take(entry, stickyRadius);
        }

        /// Item 811: a ranged posture can open on the unit without taking a step - inside its
        /// stand-off and in its line of sight.
        bool InRangeOfSpot(Unit* unit) const
        {
            return _ranged && _bot->GetDistance(unit) <= _reach && _bot->IsWithinLOSInMap(unit);
        }

        // At-level hostiles in reach: around the bot (its aggro reach, and the corridor ahead of it),
        // or - for a level grind - anywhere in the grind area at most the bot's level. The same
        // creatures inside a ranged posture's stand-off and sight, wherever they stand, are its
        // `in_range` (item 811).
        void BuildInTheWay()
        {
            uint32 const botLevel = _bot->GetLevel();
            bool const grind = _hints.Grinding;
            int32 const above = grind ? 0 : sConfigMgr->GetIntDefault("Bot.Target.MaxLevelAbove", 3);
            float const margin = Cfg("Bot.Target.AggroMargin", 10.0f);
            float const cap = Cfg("Bot.Target.AggroCap", 30.0f);
            float const corridorLength = Cfg("Bot.Target.CorridorLength", 35.0f);
            float const corridorHalfWidth = Cfg("Bot.Target.CorridorHalfWidth", 10.0f);
            bool const grouped = _bot->GetGroup() != nullptr;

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

            for (Unit* unit : units)
            {
                Creature* const c = unit->ToCreature();
                if (!Fightable(_bot, c, &_hints.EventActors) || _excluded.count(c->GetGUID()) || c->isWorldBoss())
                    continue;
                if (_protected.count(c->GetEntry()))
                    continue;   // the step uses, casts on or clicks this one: killing it loses the credit
                bool const objective = IsObjectiveEntry(c->GetEntry());
                if (!objective && !c->IsHostileTo(_bot))
                    continue;   // a neutral creature is only fair game when the step needs it
                if (!_bot->isHonorOrXPTarget(c))
                    continue;   // grey or no experience: not worth the fight
                if (int32(c->GetLevelForTarget(_bot)) > int32(botLevel) + above)
                    continue;
                if (c->IsElite() && !grouped)
                    continue;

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
        }

        // How many other fighting creatures stand within `Bot.Target.PackRadius` of the unit.
        int64 PackOf(Unit* unit) const
        {
            auto const itr = _pack.find(unit);
            if (itr != _pack.end())
                return itr->second;

            float const radius = Cfg("Bot.Target.PackRadius", 10.0f);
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

bool BotTargetMgr::IsFightable(Player* bot, Creature* creature, std::vector<uint32> const* eventActors)
{
    return Fightable(bot, creature, eventActors);
}

char const* BotSituationName(BotSituation situation)
{
    return uint8(situation) < uint8(BotSituation::Count) ? SITUATION_NAMES[uint8(situation)] : "?";
}

BotTargetMgr* BotTargetMgr::instance()
{
    static BotTargetMgr inst;
    return &inst;
}

void BotTargetMgr::Load()
{
    // The built-in blocks first: they are what a strategy without a mapping plays.
    char const* const builtinText[] = { BUILTIN_TRAVEL, BUILTIN_CLEAR, BUILTIN_CLEAR, BUILTIN_GRAB };
    char const* const builtinName[] = { "builtin_avoid_unless_caught", "builtin_lowest_health_in_reach",
        "builtin_lowest_health_in_reach", "builtin_grab_and_go" };
    static_assert(std::size(SITUATION_NAMES) == size_t(BotSituation::Count), "a situation without a name");
    for (uint8 i = 0; i < uint8(BotSituation::Count); ++i)
    {
        auto program = std::make_shared<BotRotationDsl::Program>();
        std::string error;
        if (!BotRotationDsl::Parse(builtinText[i], *program, error, BotRotationDsl::ParseMode::Targeting))
            TC_LOG_ERROR("bots", "Bot target layer: the built-in {} block does not parse: {}", SITUATION_NAMES[i], error);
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
                TC_LOG_ERROR("bots", "Bot target layer: strategy '{}' spec {} maps unknown situation '{}' - row refused",
                    strategy, spec, situationName);
                ++refused;
                continue;
            }

            auto program = std::make_shared<BotRotationDsl::Program>();
            std::string error;
            if (!BotRotationDsl::Parse(rules, *program, error, BotRotationDsl::ParseMode::Targeting))
            {
                TC_LOG_ERROR("bots", "Bot target layer: block '{}' (strategy '{}' spec {} situation {}) refused: {}",
                    blockName, strategy, spec, situationName, error);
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
    std::string const fallback = sConfigMgr->GetStringDefault("Bot.Rotation.Strategy", "native");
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

std::string BotTargetMgr::BlockNameFor(Player* bot, BotSituation situation) const
{
    return ResolveBlock(bot, situation).Name;
}

void BotTargetMgr::UpdateSituation(Player* bot, BotTargetState& state, BotTargetHints const& hints, uint32 now) const
{
    // Item 813: grab_and_go held past its step (leaving after the grab, a break-off) is not reclassified.
    if (UpdateGrab(bot, state, hints, now))
        return;

    BotSituation wanted = BotSituation::Travelling;
    float score = 0.0f;
    if (hints.Grinding)
        wanted = BotSituation::Grinding;
    else if (hints.ObjectiveLeg)
    {
        // The objective-area score: the hunt point's proximity weighs most, an objective in view less.
        float const pointWeight = Cfg("Bot.Target.Area.PointWeight", 0.7f);
        float const viewWeight = Cfg("Bot.Target.Area.ViewWeight", 0.3f);
        float const pointRange = std::max(1.0f, Cfg("Bot.Target.Area.PointRange", 120.0f));
        float const viewRange = Cfg("Bot.Target.Area.ViewRange", 60.0f);

        if (hints.HasPoint)
            score += pointWeight * std::max(0.0f, 1.0f - bot->GetDistance(hints.X, hints.Y, hints.Z) / pointRange);

        bool inView = false;
        for (std::vector<uint32> const* entries : { &hints.Entries, &hints.StickyEntries })
            for (uint32 entry : *entries)
                if (!inView && bot->FindNearestCreature(entry, viewRange, true))
                    inView = true;
        if (inView)
            score += viewWeight;

        float const enter = Cfg("Bot.Target.Area.Enter", 0.6f);
        float const exit = Cfg("Bot.Target.Area.Exit", 0.35f);
        // Item 813: a step that takes one thing and leaves plays grab_and_go where it would play objective_area.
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
    uint32 const dwell = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Target.Area.DwellMs", 10000)));
    if (state.SituationStep == hints.Step && state.SituationSinceMs && now - state.SituationSinceMs < dwell)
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
        // other than the step's own objective while solo - is walked away from instead (a break-off), and the
        // step is tried again out of combat. A kill step's one elite (a quest's named boss) is the grab itself.
        int32 const above = sConfigMgr->GetIntDefault("Bot.Target.MaxLevelAbove", 3);
        bool const solo = !bot->GetGroup();
        bool strong = maxDiff > above;
        if (!strong && solo)
            for (Unit* attacker : bot->getAttackers())
                if (attacker && attacker->IsAlive() && attacker->ToCreature() && attacker->ToCreature()->IsElite()
                    && std::find(hints.Entries.begin(), hints.Entries.end(), attacker->GetEntry()) == hints.Entries.end())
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

    if (yards >= Cfg("Bot.Target.Leave.ClearYd", 40.0f) && !melee)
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
    uint32 const fightBackMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Target.Leave.FightBackMs", 8000)));
    if ((state.LeaveMeleeSinceMs && now - state.LeaveMeleeSinceMs >= fightBackMs)
        || (state.LeaveOutrunSinceMs && now - state.LeaveOutrunSinceMs >= LEAVE_OUTRUN_GRACE_MS))
    {
        EndLeaving(bot, state, hints, "fight_back", now);
        state.FoughtBack = true;
    }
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
    // The pick is let go: the block yields while leaving.
    state.Target.Clear();
    state.TargetRule = 0;
    state.TargetPickMs = 0;
    state.TargetIsObjective = false;
    TC_LOG_INFO("bots", "Bot '{}' leaving ({}) step {}: {} attacker(s), max level diff {}",
        bot->GetName(), reason, state.LeaveStep == UINT32_MAX ? -1 : int64(state.LeaveStep), state.LeaveAttackers,
        state.LeaveMaxLevelDiff);
    (void)hints;
}

void BotTargetMgr::EndLeaving(Player* bot, BotTargetState& state, BotTargetHints const& hints, char const* endedBy, uint32 now) const
{
    float const yards = bot->GetMapId() == state.LeaveMap ? bot->GetExactDist2d(state.LeaveX, state.LeaveY) : 0.0f;
    BotEvent("Combat", "target", "leave").Bot(bot).Span(hints.EvAttemptId, hints.EvTripId)
        .Int("step", state.LeaveStep == UINT32_MAX ? -1 : int64(state.LeaveStep)).Str("reason", state.LeaveReason)
        .Str("ended_by", endedBy).UInt("ms", now - state.LeaveSinceMs).Real("yards", yards)
        .UInt("attackers", state.LeaveAttackers).Int("max_level_diff", state.LeaveMaxLevelDiff)
        .UInt("break_offs", state.LeaveReason == "break_off" ? state.BreakOffs : 0).Emit();
    TC_LOG_INFO("bots", "Bot '{}' left ({}) step {}: ended by {} after {} ms, {:.1f} yd from the grab point, {} attacker(s) now",
        bot->GetName(), state.LeaveReason, state.LeaveStep == UINT32_MAX ? -1 : int64(state.LeaveStep), endedBy,
        now - state.LeaveSinceMs, yards, LiveAttackers(bot));
    state.Leaving = false;
    state.LeaveMeleeSinceMs = 0;
    state.LeaveOutrunSinceMs = 0;
    // The `Bot.Target.Grab.MaxBreakOffs`-th break-off on the step has run its course (whatever ended it): the step
    // goes down the step-failure path now - a break-off that ends in a fight with what the bot must not fight
    // would otherwise spend the step's deaths first.
    if (state.LeaveReason == "break_off" && state.BreakOffStep == hints.Step
        && state.BreakOffs >= uint32(std::max(1, sConfigMgr->GetIntDefault("Bot.Target.Grab.MaxBreakOffs", 2))))
        state.BreakOffsSpent = true;
}

bool BotTargetMgr::IsCaught(Player* bot, BotTargetState& state, uint32 now) const
{
    uint32 const caughtMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Target.CaughtMs", 6000)));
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
    uint32 const idleMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Target.IdleDecisionMs", 750)));
    if (state.Target.IsEmpty() && bot->getAttackers().empty() && !bot->IsInCombat()
        && state.LastFullDecisionMs && now - state.LastFullDecisionMs < idleMs
        && state.LastDecisionKey.find(Trinity::StringFormat("|{}|", uint8(BotTargetDecision::Kind::Yield))) != std::string::npos)
        return BotTargetDecision();
    state.LastFullDecisionMs = now;

    UpdateSituation(bot, state, hints, now);
    bool const caught = IsCaught(bot, state, now);

    Block const block = ResolveBlock(bot, state.Situation);
    state.Block = block.Name;

    BotTargetDecision decision;
    if (!block.Program)
        return decision;

    if (state.ExcludedStep != hints.Step)
    {
        state.Excluded.clear();
        state.ExcludedStep = hints.Step;
    }
    TargetFacts facts(bot, hints, caught, state.Leaving, state.Excluded);
    state.Candidates[0] = uint32(facts.InTheWayCount());
    state.Candidates[1] = uint32(facts.ObjectiveCount());
    state.Candidates[2] = uint32(facts.PartyFightCount());
    state.Candidates[3] = uint32(facts.InRangeCount());

    Creature* const current = state.Target.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*bot, state.Target);
    bool const currentLive = current && Fightable(bot, current, &hints.EventActors) && !state.Excluded.count(current->GetGUID());

    BotRotationDsl::Context ctx(bot, bot->GetVictim(), facts);
    // Item 669: an open `rest ready` window keeps its rule whatever the entry condition reads by now
    // (`self_mana_pct < 60` opened it; `ready_for_combat` ends it).
    bool const readyRestOpen = sBotQuestMgr->IsReadyRestOpen(bot);
    for (BotRotationDsl::Rule const& rule : block.Program->Rules())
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
                // Item 666: `rest mana <pct>` compares the bot's mana (a bot with no mana pool skips the
                // rule); a plain `rest <pct>` compares health.
                if (bot->IsInCombat())
                    continue;
                // Item 669: `rest ready` holds until the bot is ready_for_combat and has nothing left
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
                // much nearer than it was when it was picked (`Bot.Target.SwitchYd`).
                float const switchYd = Cfg("Bot.Target.SwitchYd", 10.0f);
                if (currentLive && current != pick && rule.Line >= state.TargetRule
                    && (bot->GetVictim() == current || bot->GetDistance(pick) + switchYd > bot->GetDistance(current)))
                    pick = current;
                decision.Verb = BotTargetDecision::Kind::Engage;
                decision.Target = pick;
                decision.RuleLine = pick == current && current ? std::min(rule.Line, state.TargetRule) : rule.Line;
                decision.IsObjective = facts.IsObjectiveEntry(pick->GetEntry());
                break;
            }
            default:
                continue;
        }
        break;
    }

    // Nothing matched, but the pick of a moment ago is still live and about where it was: keep it
    // (a rule's edge - `distance <= 30` - must not drop a pull the bot is walking into).
    uint32 const keepMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Target.KeepPickMs", 15000)));
    if (decision.Verb == BotTargetDecision::Kind::Yield && currentLive && state.TargetPickMs
        && now - state.TargetPickMs < keepMs
        && bot->GetDistance(current) <= state.TargetPickDistance + Cfg("Bot.Target.SwitchYd", 10.0f))
    {
        decision.Verb = BotTargetDecision::Kind::Engage;
        decision.Target = current;
        decision.RuleLine = state.TargetRule;
        decision.IsObjective = state.TargetIsObjective;
    }

    // Item 867: an engaged creature the bot cannot hit (no line of sight) and is not closing on is dropped.
    if (decision.Verb == BotTargetDecision::Kind::Engage && decision.Target && !bot->getAttackers().count(decision.Target))
    {
        Creature* const t = decision.Target;
        float const dist = bot->GetDistance(t);
        if (state.UnhitTarget != t->GetGUID())
        {
            state.UnhitTarget = t->GetGUID();
            state.UnhitSinceMs = now;
            state.UnhitBestDistance = dist;
        }
        else if (dist < state.UnhitBestDistance - 1.0f || bot->IsWithinLOSInMap(t))
        {
            state.UnhitSinceMs = now;
            state.UnhitBestDistance = std::min(dist, state.UnhitBestDistance);
            if (bot->IsWithinLOSInMap(t))
                state.UnhitBestDistance = dist;
        }
        else if (now - state.UnhitSinceMs >= uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Target.UnreachableMs", 8000))))
        {
            state.Excluded.insert(t->GetGUID());
            TC_LOG_INFO("bots", "Bot '{}' drops unreachable target '{}' (entry {}, guid {}): no line of sight and no progress for {} ms (closest {:.1f} yd, now {:.1f} yd)",
                bot->GetName(), t->GetName(), t->GetEntry(), t->GetSpawnId(), now - state.UnhitSinceMs, state.UnhitBestDistance, dist);
            state.UnhitTarget.Clear();
            state.Target.Clear();
            state.TargetRule = 0;
            state.TargetPickMs = 0;
            state.TargetIsObjective = false;
            state.LastFullDecisionMs = 0;
            return Decide(bot, state, hints);
        }
    }
    else
        state.UnhitTarget.Clear();

    // The decision line: logged when the verb or the pick changes, which is what a reader follows.
    std::string const line = Trinity::StringFormat("{} {} ({}{}) by '{}' line {}",
        BotSituationName(state.Situation),
        decision.Verb == BotTargetDecision::Kind::Engage ? "engage"
            : decision.Verb == BotTargetDecision::Kind::Rest ? "rest"
            : decision.Verb == BotTargetDecision::Kind::Hold ? "hold" : "yield",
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
    if (key != state.LastDecisionKey)
    {
        BotEvent ev("Combat", "target", "decision");
        ev.Bot(bot).Span(hints.EvAttemptId, hints.EvTripId).Str("situation", BotSituationName(state.Situation))
            .Str("verb", decision.Verb == BotTargetDecision::Kind::Engage ? "engage"
                : decision.Verb == BotTargetDecision::Kind::Rest ? "rest"
                : decision.Verb == BotTargetDecision::Kind::Hold ? "hold" : "yield");
        if (decision.Target)
            ev.UInt("entry", decision.Target->GetEntry()).Str("guid", decision.Target->GetGUID().ToString())
                .Str("name", decision.Target->GetName()).Real("distance", bot->GetDistance(decision.Target))
                .Real("hp", decision.Target->GetHealthPct()).Bool("objective", decision.IsObjective);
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
    uint32 const now = getMSTime();
    if (state.LastSampleMs && now - state.LastSampleMs < SAMPLE_INTERVAL_MS)
        return;
    state.LastSampleMs = now;

    std::map<ObjectGuid, uint64> seen;
    for (Unit* attacker : bot->getAttackers())
        if (attacker && attacker->IsAlive())
            seen[attacker->GetGUID()] = attacker->GetHealth();

    if (seen.empty())
    {
        // TRACE item 955
        if (state.FightStartMs)
            TC_LOG_INFO("bots", "Bot '{}' rtrace end ms={} t={} dealt={:.0f} taken={:.0f} bothp={} botmax={} alive={}",
                bot->GetName(), now, now - state.FightStartMs, state.Dealt, state.Taken, bot->GetHealth(), bot->GetMaxHealth(),
                bot->IsAlive() ? 1 : 0);
        state.FightStartMs = 0;
        // Out of the fight: the next one starts its own samples.
        state.Samples.clear();
        state.EnemyHp.clear();
        state.Dealt = 0.0;
        state.Taken = 0.0;
        state.LastBotHp = bot->GetHealth();
        return;
    }

    // Damage dealt: what every known enemy lost since the last sample - all of it, for one that died.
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
    state.EnemyHp = std::move(seen);

    // Damage taken, net of healing - the rate the bot's health actually falls at.
    uint64 const hp = bot->GetHealth();
    if (state.LastBotHp)
        state.Taken += double(int64(state.LastBotHp) - int64(hp));
    state.LastBotHp = hp;

    state.Samples.push_back({ now, state.Dealt, state.Taken });
    uint32 const window = uint32(std::max(1000, sConfigMgr->GetIntDefault("Bot.Retreat.WindowMs", 5000)));
    while (!state.Samples.empty() && now - state.Samples.front().Ms > window)
        state.Samples.pop_front();

    // TRACE item 955: one line per sample while a fight is on.
    if (!state.FightStartMs)
        state.FightStartMs = now;
    {
        float ttd = 0.0f;
        float ttk = 0.0f;
        bool const loss = ProjectsLoss(bot, state, ttd, ttk);
        std::string hps;
        for (auto const& [guid, ehp] : state.EnemyHp)
            hps += Trinity::StringFormat("{}{}:{}", hps.empty() ? "" : ",", guid.GetCounter(), ehp);
        TC_LOG_INFO("bots", "Bot '{}' rtrace ms={} t={} dealt={:.0f} taken={:.0f} bothp={} botmax={} span={} ttd={:.1f} ttk={:.1f} loss={} power={} enemies=[{}]",
            bot->GetName(), now, now - state.FightStartMs, state.Dealt, state.Taken, hp, bot->GetMaxHealth(),
            state.Samples.back().Ms - state.Samples.front().Ms, ttd, ttk, loss ? 1 : 0, bot->GetPower(bot->GetPowerType()), hps);
    }
}

bool BotTargetMgr::ProjectsLoss(Player* bot, BotTargetState const& state, float& timeToDie, float& timeToKill) const
{
    timeToDie = std::numeric_limits<float>::infinity();
    timeToKill = std::numeric_limits<float>::infinity();
    if (state.Samples.size() < 2)
        return false;

    BotTargetState::Sample const& first = state.Samples.front();
    BotTargetState::Sample const& last = state.Samples.back();
    uint32 const minSpan = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Retreat.MinSampleMs", 3000)));
    uint32 const span = last.Ms - first.Ms;
    if (span < minSpan || span == 0)
        return false;

    double const seconds = double(span) / 1000.0;
    double const dealtRate = (last.Dealt - first.Dealt) / seconds;
    double const takenRate = (last.Taken - first.Taken) / seconds;

    uint64 enemyHp = 0;
    for (auto const& [guid, hp] : state.EnemyHp)
        enemyHp += hp;

    if (takenRate > 0.0)
        timeToDie = float(double(bot->GetHealth()) / takenRate);
    if (dealtRate > 0.0)
        timeToKill = float(double(enemyHp) / dealtRate);

    // No damage dealt yet is no projection - a melee bot closing on a caster, an opener in flight -
    // so the kill rate must have been measured (the health floor answers a bot that cannot hurt its
    // attacker at all). A fight the bot outlasts for longer than the horizon is not lost yet either:
    // five seconds of rates are too noisy to abandon a long fight on.
    float const margin = Cfg("Bot.Retreat.Margin", 1.25f);
    float const horizon = float(std::max(0, sConfigMgr->GetIntDefault("Bot.Retreat.HorizonMs", 20000))) / 1000.0f;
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
        "grab: {}",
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
                state.BreakOffStep == UINT32_MAX ? -1 : int64(state.BreakOffStep)));
}
