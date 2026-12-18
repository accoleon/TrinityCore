/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "BotDungeonMgrInternal.h"

namespace
{

    /// How close the puller has to be to a guide
    /// step's own point to count as "there" when the guide names no arrival
    /// tolerance of its own (Zygor writes one on most `|goto` lines - `< 8` - and
    /// a *floor change* carries a loose `< 200`).
    constexpr float BOT_DUNGEON_GUIDE_ARRIVE_RADIUS = 8.0f;
    // How long a guide step's resolved point height (GuideStepZ) is kept before it is resolved again.
    constexpr uint32 BOT_DUNGEON_GUIDE_Z_MS = 2000;
    // How close the puller has to be to a Zygor `path` waypoint (which names no tolerance) to count as there.
    constexpr float BOT_DUNGEON_GUIDE_PATH_ARRIVE_RADIUS = 6.0f;
    // How far the resolved height of the row walked to has to move before a new Guide.step.point_z row.
    constexpr float BOT_DUNGEON_GUIDE_Z_LOG_YD = 1.0f;
    /// ... and how long the party holds a step's point whose outcome the run
    /// cannot observe (an event spawn, a door click, a talk) before moving on.
    /// Long enough for the event to start and its wave to be pulled.
    constexpr uint32 BOT_DUNGEON_GUIDE_ARRIVE_HOLD_MS = 25000;
    /// How often the "walking to the guide's step N" line repeats while the walk
    /// lasts.
    constexpr uint32 BOT_DUNGEON_GUIDE_WALK_RELOG_MS = 20000;

    /// How far from the run's own entrance a guide step's point
    /// may lie before the run calls it *not in this instance* and skips it
    /// (`Bot.Dungeon.GuideStepMaxDistanceYards`). Over every compiled dungeon guide, the largest entrance-to-step
    /// distance whose point is inside its own map's content is 1958 yd
    /// (Naxxramas, map 533, whose instance is 1260 x 2326 yd), so the honest
    /// in-instance walks stay below ~2000; the bad rows this guard rejects sit at
    /// 2363 yd for the Wailing Caverns rows (the guide's percentages resolved
    /// against the Barrens' own map rectangle instead of the instance's) and 3946-4130 for Maraudon's. 2200 is the round number inside
    /// that window [1958, 2363]: 242 yd above the largest legitimate walk,
    /// 163 yd below the bad rows. It is a sanity bound,
    /// not a localisation: a step the party is genuinely meant to walk that far
    /// is out of this instance's league, and the run moves on instead of crossing
    /// the map.
    constexpr int32 BOT_DUNGEON_GUIDE_MAX_DISTANCE_YARDS = 2200;

    /// Whether the run can *act on* a guide row: it has a point to walk to, or it
    /// is a `kill`. The guide's own quest interactions (`talk`/`accept`/`turnin`
    /// - the run does not take the guide's quests), a `click` row with no object
    /// to click, and its tactic lines (`tip`, which carry a coordinate but are
    /// not an instruction) are not actionable, and selecting one is exactly how a
    /// run parked on a step it could not finish.
    bool IsActionableGuideStep(BotGuideStep const& step)
    {
        switch (step.Action)
        {
            case BotGuideAction::Tip:
            case BotGuideAction::None:
                return false;
            default:
                break;
        }

        if (IsUncompletableGuideStep(step))
            return false;

        return step.HasWorldCoordinate || step.Action == BotGuideAction::Kill;
    }

    /// The guide's own upper-case tag for the role, as the compiled `role`
    /// column spells it (`TANK`, `HEALER`, `DAMAGE`).
    char const* GuideRoleTag(uint8 role)
    {
        switch (role)
        {
            case GUIDE_ROLE_TANK:   return "TANK";
            case GUIDE_ROLE_HEALER: return "HEALER";
            default:                return "DAMAGE";
        }
    }

    /// Which member a chat line goes through when the guide addresses \a role:
    /// the first member of the party holding that role, and - for a general line
    /// or Zygor's `EVERYONE` - the tank, which is the run's voice. nullptr when
    /// nobody holds the role the line is for (the line still reaches the
    /// members' own logs, it is just not spoken).
    ///
    /// One speaker per role on purpose: three damage bots reading the same tactic
    /// line is noise in a party's chat, not guidance.
    Player* PickGuideSpeaker(Player* const (&speakers)[GUIDE_ROLE_COUNT], std::string const& role)
    {
        if (role.empty() || role.find("EVERYONE") != std::string::npos)
            return speakers[GUIDE_ROLE_TANK];

        for (uint8 r = GUIDE_ROLE_TANK; r < GUIDE_ROLE_COUNT; ++r)
            if (role.find(GuideRoleTag(r)) != std::string::npos)
                return speakers[r];

        return nullptr;
    }

    /// The mechanic the framework already implements for a tactic line, or an
    /// empty string. Zygor's tips are prose; the ones that name a mechanic the
    /// server actually models are worth pointing at the code that runs it, and
    /// the rest are carried to the bot's own log as the data they are.
    char const* GuideTipMechanism(std::string const& tip)
    {
        std::string const lower = [&tip]
        {
            std::string s = tip;
            std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return char(std::tolower(c)); });
            return s;
        }();

        if (lower.find("in front") != std::string::npos || lower.find("frontal") != std::string::npos
            || lower.find("cone") != std::string::npos)
            return "the front-arc avoidance (Bot.Avoid.CombatHazards) is the mechanic for it";
        if (lower.find("spread") != std::string::npos || lower.find("spread out") != std::string::npos)
            return "the party's own spread (the follow/posture arcs) is the mechanic for it";
        if (lower.find("avoid standing") != std::string::npos || lower.find("dodge") != std::string::npos
            || lower.find("ground") != std::string::npos)
            return "the ground-hazard avoidance (Bot.Avoid.CombatHazards) is the mechanic for it";
        if (lower.find("interrupt") != std::string::npos)
            return "not implemented: the rotation has no interrupt gate";
        if (lower.find("range") != std::string::npos)
            return "partly implemented: the ranged posture (Bot.Combat.RangedDistance) holds the distance";
        return "carried to the bot's own log only";
    }

    /// One `creature` spawn row of an instance map, for the runtime spawn-anchor
    /// fallback of. The live creature is resolved from the map's
    /// spawn store by id, so a dead, despawned or off-phase spawn simply does not
    /// resolve and is skipped.
    struct BotMapSpawnPoint
    {
        ObjectGuid::LowType SpawnId;
        uint32 Entry;
        float X;
        float Y;
    };

    /// The `creature` spawn table of \a mapId, grouped by map once from the
    /// ObjectMgr's in-memory spawn store (no per-map `WorldDatabase.Query` under a mutex on a map thread). The index
    /// is built whole on the first call (function-static init, thread-safe), each
    /// map's vector is in spawn-id order (as `ORDER BY guid` would give), and the index
    /// is immutable afterwards, so a reader holds a stable reference.
    std::vector<BotMapSpawnPoint> const& GetMapSpawnPoints(uint32 mapId)
    {
        static std::unordered_map<uint32, std::vector<BotMapSpawnPoint>> const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            std::vector<CreatureData const*> all;
            all.reserve(sObjectMgr->GetAllCreatureData().size());
            for (auto const& pair : sObjectMgr->GetAllCreatureData())
                all.push_back(&pair.second);
            std::sort(all.begin(), all.end(), [](CreatureData const* a, CreatureData const* b) { return a->spawnId < b->spawnId; });

            std::unordered_map<uint32, std::vector<BotMapSpawnPoint>> built;
            for (CreatureData const* data : all)
                built[data->mapId].push_back({ data->spawnId, data->id, data->spawnPoint.GetPositionX(), data->spawnPoint.GetPositionY() });

            BotEvent("Debug", "startup", "map_spawn_index").By("framework").UInt("spawns", all.size()).UInt("maps", built.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();

        static std::vector<BotMapSpawnPoint> const empty;
        auto itr = index.find(mapId);
        return itr != index.end() ? itr->second : empty;
    }

    /// Whether \a creature is an encounter boss whose instance script still has
    /// it unfinished (`GetBossState != DONE`) - the cheap "encounter-directed"
    /// preference of the spawn-anchor fill. A creature that is not
    /// a dungeon boss, a map with no instance script (map 34 has none), or a boss
    /// whose script does not map it to an encounter answers false: the anchor is
    /// then just another creature, which is correct.
    bool IsUnfinishedEncounterBoss(InstanceScript* script, Creature* creature)
    {
        if (!script || !creature || !creature->IsDungeonBoss())
            return false;

        DungeonEncounterEntry const* const encounter = script->GetBossDungeonEncounter(creature);
        if (!encounter)
            return false;

        for (uint32 id = 0; id < script->GetEncounterCount(); ++id)
            if (script->GetBossDungeonEncounter(id) == encounter)
                return script->GetBossState(id) != DONE;

        return false;
    }
}


void BotDungeonMgr::ResolveGuide(Player* bot, Run& run)
{
    if (run.GuideResolved)
        return;

    // A raid finder instance walks its own wing's guide: the wing is the LFGDungeons row the finder created the
    // instance for, else the party's finder dungeon. A map with wing guides waits until the wing is known.
    uint32 raidFinderWing = 0;
    if (Map* const map = bot->GetMap(); map && map->IsLFR() && map->GetId() == run.MapId)
    {
        if (InstanceMap* const instance = map->ToInstanceMap())
            raidFinderWing = instance->GetLfgDungeonsId().value_or(0);
        if (!raidFinderWing)
            raidFinderWing = run.DungeonId;
        if (!raidFinderWing && sBotGuideMgr->HasRaidFinderWingGuides(run.MapId))
            return;
    }

    run.GuideResolved = true;
    // The party's own copy of the guide - its leader's faction (the resolving member's when the leader is
    // not online), with the guide's `Both` rows.
    Player const* factionOf = bot;
    if (Group const* group = bot->GetGroup())
        if (Player const* leader = ObjectAccessor::FindConnectedPlayer(group->GetLeaderGUID()))
            factionOf = leader;
    uint8 const faction = BotGuideMgr::FactionOf(factionOf);
    run.Guide = sBotGuideMgr->GetDungeonRoute(run.MapId, faction, raidFinderWing);
    run.Guided = run.Guide != nullptr;
    run.GuideOnlyFalse.clear();

    if (!run.Guided)
    {
        // The control case, stated so a run's log says *which* case it is: this
        // instance map has no compiled dungeon guide, so the party advances by
        // the proximity pack finder exactly as it did before the guide existed.
        RunBlockRow("enter", bot, run.DungeonId, run.Group, run.InstanceId).Str("what", "guide").Str("guide", std::string())
            .UInt("steps", 0).UInt("raid_finder_wing", raidFinderWing).Emit();
        return;
    }

    // A row whose `|only if` the party fails is not this run's (`heroic_dung()` tips on a normal run, and the
    // reverse). Evaluated once, on the resolving member, so only a row whose every `only` atom is `heroic_dung` (the
    // difficulty, fixed for the run) is judged here; a row that also tests a quest, a scenario or the bot's area keeps
    // every row as before, since its answer at entry is not its answer later in the run (a `quest_active` kill row whose
    // quest the run accepts inside).
    for (BotGuideStep const& step : run.Guide->Steps)
    {
        if (!step.HasOnly)
            continue;
        bool difficultyOnly = true;
        for (BotGuideStepCondition const& c : step.Conditions)
            if (c.StepRole == BotGuideStepCondition::Role::Only && c.KindId != BotGuideCondKind::HeroicDung)
                difficultyOnly = false;
        if (!difficultyOnly)
            continue;
        std::string failing;
        if (EvaluateBotGuideRole(bot, step, BotGuideStepCondition::Role::Only, true, false, nullptr, &failing))
            continue;
        run.GuideOnlyFalse.insert(step.StepId);
        DungeonGuideRow("failed", bot, run.Guide->Key, step, run.Group, run.InstanceId).Str("reason", "only_false")
            .UInt("step_id", step.StepId).Str("failing", failing).Str("then", "skipped").Emit();
    }

    RunBlockRow("enter", bot, run.DungeonId, run.Group, run.InstanceId).Str("what", "guide").Str("guide", run.Guide->Key)
        .Str("source", run.Guide->Source).UInt("raid_finder_wing", raidFinderWing)
        .UInt("steps", run.Guide->Steps.size()).UInt("faction", faction).UInt("only_false", uint32(run.GuideOnlyFalse.size()))
        .Bool("heroic", bot->GetMap() && bot->GetMap()->IsHeroic()).Emit();
}

void BotDungeonMgr::SeedGuideFromBosses(Player* bot, Run& run)
{
    if (!run.Guided || !run.Guide || run.GuideOrder == UINT32_MAX)
        return;
    Map* map = bot->GetMap();
    InstanceMap* instanceMap = map && map->GetId() == run.MapId ? map->ToInstanceMap() : nullptr;
    InstanceScript* instance = instanceMap ? instanceMap->GetInstanceScript() : nullptr;
    if (!instance)
        return;

    uint32 done = 0;
    for (uint32 id = 0; id < instance->GetEncounterCount(); ++id)
        if (instance->GetBossState(id) == DONE)
            ++done;
    if (done == run.GuideSeedDone)
        return;
    run.GuideSeedDone = done;
    if (!done)
        return;

    // Per order: whether it names a boss of the instance, and whether all of them are DONE.
    std::map<uint32, bool> bossOrders;
    for (BotGuideStep const& step : run.Guide->Steps)
    {
        if (step.Action != BotGuideAction::Kill || run.GuideOnlyFalse.count(step.StepId))
            continue;
        std::vector<uint32> entries = step.NpcEntries();
        if (step.NpcId)
            entries.push_back(step.NpcId);
        bool named = false, allDone = true;
        for (uint32 entry : entries)
            if (Optional<uint32> const boss = instance->GetEncounterBossIdOfCreatureEntry(entry))
            {
                named = true;
                allDone = allDone && instance->GetBossState(*boss) == DONE;
            }
        if (!named)
        {
            InstanceScript* linkedScript = nullptr;
            uint32 bossIndex = 0;
            if (GuideLinkedEncounter(bot, run, step, linkedScript, bossIndex))
            {
                named = true;
                allDone = linkedScript->GetBossState(bossIndex) == DONE;
            }
        }
        if (!named)
            continue;
        auto [itr, added] = bossOrders.emplace(step.Order, allDone);
        if (!added)
            itr->second = itr->second && allDone;
    }

    uint32 seed = 0;
    bool any = false;
    for (auto const& [order, orderDone] : bossOrders)
    {
        if (!orderDone)
            break;
        seed = order;
        any = true;
    }
    if (!any || seed <= run.GuideOrder)
        return;

    RunRow("lead", "drive", bot, run.Group, run.InstanceId).Str("result", "guide_seed").Str("guide", run.Guide->Key)
        .UInt("from", run.GuideOrder).UInt("to", seed).UInt("bosses_done", done).Emit();
    run.GuideOrder = seed;
    run.GuideInPlaceMs = 0;
    run.GuideMoveLogOrder = UINT32_MAX;
    run.GuideMoveTarget = nullptr;
    run.GuideClockOrder = UINT32_MAX;
}

void BotDungeonMgr::SetStagedGuideStart(ObjectGuid group, uint32 instanceId, uint32 order, uint32 pathIdx)
{
    std::lock_guard<std::mutex> lock(_stagedStartMutex);
    _stagedStarts[group] = { instanceId, order, pathIdx };
    _stagedStartsPending.store(true, std::memory_order_release);
}

void BotDungeonMgr::ApplyStagedGuideStart(Player* bot, Run& run)
{
    if (!_stagedStartsPending.load(std::memory_order_acquire) || !run.Guided || !run.Guide)
        return;
    StagedGuideStart start;
    {
        std::lock_guard<std::mutex> lock(_stagedStartMutex);
        auto const itr = _stagedStarts.find(run.Group);
        if (itr == _stagedStarts.end() || itr->second.InstanceId != run.InstanceId)
            return;
        start = itr->second;
        _stagedStarts.erase(itr);
        _stagedStartsPending.store(!_stagedStarts.empty(), std::memory_order_release);
    }
    if (start.Order < run.GuideOrder)
        return;

    RunRow("lead", "drive", bot, run.Group, run.InstanceId).Str("result", "guide_staged_start").Str("guide", run.Guide->Key)
        .UInt("from", run.GuideOrder).UInt("to", start.Order).UInt("path_idx", start.PathIdx).Emit();
    uint32 const now = getMSTime();
    run.GuideOrder = start.Order;
    run.GuideInPlaceMs = 0;
    run.GuideMoveLogOrder = UINT32_MAX;
    run.GuideMoveTarget = nullptr;
    run.GuideClockOrder = UINT32_MAX;
    run.GuidePathOrder = start.Order;
    run.GuidePathIdx = start.PathIdx;
    run.GuidePathMs = now ? now : 1;
}

BotGuideStep const* BotDungeonMgr::CurrentGuideStep(Run const& run) const
{
    if (!run.Guided || !run.Guide)
        return nullptr;

    // The first order at or after the cursor that carries a row the run can *act
    // on*, and within it the row to act on: a point to walk to beats a
    // target-only `kill`, and a `kill` that names its creature entry beats one
    // that does not (the run can observe the former finishing). The guide's own
    // quest interactions (`talk`/`accept`/`turnin`) and its tactic lines (`tip`)
    // are never selected, whatever else they carry: acting on the `talk` row of
    // Gnomeregan's order 1 walked nowhere and pulled nothing, because it names a
    // friendly NPC and no point, while the order's own objective (200+ yd inside)
    // has the coordinate the party has to reach.
    BotGuideStep const* best = nullptr;
    int bestScore = -1;
    for (BotGuideStep const& step : run.Guide->Steps)
    {
        if (step.Order < run.GuideOrder || !IsActionableGuideStep(step) || run.GuideOnlyFalse.count(step.StepId))
            continue;

        int score = 0;
        if (step.HasWorldCoordinate)
            score += 4;
        if (step.Action == BotGuideAction::Kill)
            score += step.NpcId ? 3 : 2;

        if (!best || step.Order < best->Order || (step.Order == best->Order && score > bestScore))
        {
            best = &step;
            bestScore = score;
        }
    }

    return best;
}

DungeonEncounterEntry const* BotDungeonMgr::GuideLinkedEncounter(Player* bot, Run const& run, BotGuideStep const& step,
    InstanceScript*& script, uint32& bossIndex) const
{
    // An order with no kill row naming an npc id and a kill row naming only a boss (Zygor's
    // `Defeat Tribunal of Ages`) is linked to the instance boss whose encounter name it matches.
    script = nullptr;
    if (!bot || !run.Guide || step.Action != BotGuideAction::Kill)
        return nullptr;

    std::string rowName;
    for (BotGuideStep const& row : run.Guide->Steps)
    {
        if (row.Order != step.Order || row.Action != BotGuideAction::Kill)
            continue;
        if (!row.NpcEntries().empty())
            return nullptr;
        if (rowName.empty() && !row.NpcName.empty())
            rowName = row.NpcName;
    }
    if (rowName.empty())
        return nullptr;

    Map* map = bot->GetMap();
    InstanceMap* instanceMap = map ? map->ToInstanceMap() : nullptr;
    InstanceScript* instance = instanceMap ? instanceMap->GetInstanceScript() : nullptr;
    if (!instance)
        return nullptr;

    auto norm = [](std::string text)
    {
        std::transform(text.begin(), text.end(), text.begin(), [](unsigned char ch) { return char(std::tolower(ch)); });
        if (text.rfind("the ", 0) == 0)
            text.erase(0, 4);
        return text;
    };
    std::string const wanted = norm(rowName);
    for (uint32 i = 0; i < instance->GetEncounterCount(); ++i)
    {
        DungeonEncounterEntry const* encounter = instance->GetBossDungeonEncounter(i);
        if (!encounter)
            continue;
        char const* raw = encounter->Name[LOCALE_enUS];
        std::string const name = norm(raw ? raw : "");
        if (name.empty())
            continue;
        if (wanted == name || wanted.rfind(name + " ", 0) == 0)
        {
            script = instance;
            bossIndex = i;
            return encounter;
        }
    }
    return nullptr;
}

bool BotDungeonMgr::GuideOrderEncounterLocked(Player* bot, Run const& run, BotGuideStep const& step, uint32& bossId) const
{
    bossId = 0;
    if (!bot || !run.Guide || step.Action != BotGuideAction::Kill)
        return false;

    Map* map = bot->GetMap();
    InstanceMap* instanceMap = map && map->GetId() == run.MapId ? map->ToInstanceMap() : nullptr;
    InstanceScript* instance = instanceMap ? instanceMap->GetInstanceScript() : nullptr;
    if (!instance)
        return false;

    bool locked = false;
    for (BotGuideStep const& row : run.Guide->Steps)
    {
        if (row.Order != step.Order || row.Action != BotGuideAction::Kill)
            continue;
        for (uint32 entry : row.NpcEntries())
        {
            Optional<uint32> boss = instance->GetBossIdOfCreatureEntry(entry);
            if (!boss)
                continue;
            if (instance->GetBossState(*boss) == DONE || instance->CheckRequiredBosses(*boss))
                return false;
            locked = true;
            bossId = *boss;
        }
    }
    return locked;
}

bool BotDungeonMgr::GuideStepDone(Player* bot, Run const& run, BotGuideStep const& step, uint32 now,
    DungeonEncounterEntry const*& encounter) const
{
    encounter = nullptr;
    {
        InstanceScript* script = nullptr;
        uint32 bossIndex = 0;
        if (DungeonEncounterEntry const* linked = GuideLinkedEncounter(bot, run, step, script, bossIndex))
        {
            // A linked order is done by its boss, and never by the arrival hold.
            if (script->GetBossState(bossIndex) == DONE)
            {
                encounter = linked;
                return true;
            }
            return false;
        }
    }

    // A kill the run can see: the creature entry the guide names has died in this
    // run (the counter is fed by `CreditKillBook`'s booked kills, whatever pulled them).
    // A creature the instance script maps to an encounter is done with that encounter: the guide can name a creature
    // of the encounter that never dies (The Lost Explorers' Mor'zahi, 267077, a friendly at the camp).
    if (step.Action == BotGuideAction::Kill && step.NpcId)
    {
        if (run.GuideKilled.count(step.NpcId) != 0)
            return true;
        Map* map = bot ? bot->GetMap() : nullptr;
        InstanceMap* instanceMap = map && map->GetId() == run.MapId ? map->ToInstanceMap() : nullptr;
        if (InstanceScript* instance = instanceMap ? instanceMap->GetInstanceScript() : nullptr)
            if (Optional<uint32> boss = instance->GetBossIdOfCreatureEntry(step.NpcId))
                return instance->GetBossState(*boss) == DONE;
        return false;
    }

    // Everything else the guide names - an event spawn (`Defeat Grubbis`), a door
    // (`click The Final Chamber`), a talk - is not something a headless bot party
    // can satisfy, and the run must not hold at its point for ever. The step is
    // given up on once the party has held the point long enough for the fight it
    // triggers to happen.
    if (step.HasWorldCoordinate && run.GuideInPlaceMs && now - run.GuideInPlaceMs >= BOT_DUNGEON_GUIDE_ARRIVE_HOLD_MS)
        return true;

    return false;
}

void BotDungeonMgr::AdvanceGuide(Player* bot, Run& run)
{
    if (!run.Guided || !run.Guide)
        return;

    // The step the run is on is the first actionable order at or after the
    // stored cursor, not the cursor itself: a run starts at order 0 while its
    // first actionable order is later, and advancing from the stored value would
    // land on that same order again (its rows re-logged, its point held twice).
    BotGuideStep const* const current = CurrentGuideStep(run);
    uint32 const from = current ? current->Order : run.GuideOrder;
    uint32 next = UINT32_MAX;
    for (BotGuideStep const& step : run.Guide->Steps)
        if (step.Order > from && step.Order < next && IsActionableGuideStep(step) && !run.GuideOnlyFalse.count(step.StepId))
            next = step.Order;

    if (next == UINT32_MAX)
    {
        run.GuideOrder = UINT32_MAX;
        RunRow("lead", "drive", bot, run.Group, run.InstanceId).Str("result", "guide_end").Str("guide", run.Guide->Key).Emit();
        return;
    }

    // The orders the cursor steps over carry nothing the run can act on: say
    // each of their un-completable rows (the guide's own quest interactions), so
    // a skipped guide block is visible in the log instead of silent. The filter
    // above is what stops a `talk` row from being the next step merely because it
    // names an NPC. The rows between the stored cursor and the
    // current order (a run's opening quest rows) are said here too; the current
    // order's own rows were said when the run entered it.
    for (BotGuideStep const& step : run.Guide->Steps)
        if (step.Order >= run.GuideOrder && step.Order != from && step.Order < next && IsUncompletableGuideStep(step)
            && !run.GuideOnlyFalse.count(step.StepId))
            LogSkippedGuideRow(bot, run, step);

    run.GuideOrder = next;
    run.GuideInPlaceMs = 0;
    run.GuideMoveLogOrder = UINT32_MAX;
    run.GuideMoveTarget = nullptr;
    // The new order's give-up clocks start when the run first acts on it.
    run.GuideClockOrder = UINT32_MAX;
}

void BotDungeonMgr::LogSkippedGuideRow(Player* bot, Run const& run, BotGuideStep const& step) const
{
    // Two classes of row the run can never satisfy, each named for what it is: a
    // quest interaction the run does not take, and a `click` row whose object the
    // compiler could not resolve (`Click here to skip Bael'Gar |confirm` - an
    // informative line of the human guide, not a step to walk to and hold).
    char const* const reason = step.Action == BotGuideAction::Click
        ? "it names no object this world has, so the run cannot click it"
        : "the run does not take the guide's quests";

    DungeonGuideRow("failed", bot, run.Guide ? run.Guide->Key : std::string(), step, run.Group, run.InstanceId)
        .Str("reason", step.Action == BotGuideAction::Click ? "unresolved_object" : "quest_row").Str("detail", reason)
        .Str("then", "skipped").Emit();
}

bool BotDungeonMgr::GuideStepInsideInstance(Run const& run, BotGuideStep const& step, float& outYards) const
{
    outYards = 0.0f;

    // A row with no point has nothing to walk to: which step to take *because* of
    // that is the give-up watchdog's question (and `PickGuideTarget`'s), not this
    // one.
    if (!step.HasWorldCoordinate)
        return true;

    // The run has not captured its own entrance yet (the first ticks on the map);
    // it cannot judge a step's distance before it knows where the party came in.
    if (run.EntranceMap != run.MapId)
        return true;

    float const dx = step.WorldX - run.EntranceX;
    float const dy = step.WorldY - run.EntranceY;
    float const yardsSq = dx * dx + dy * dy;

    // A row the compiler filed under another map, *with* a point: the guide is
    // keyed by instance map, so this is a row out of a different map's body -
    // walked to it would be a cross-map teleport (the `walk` refuses it already,
    // but the step's point would still be the anchor the target search probes
    // from). It is out of this instance by construction, whatever its distance.
    if (step.InstanceMap != run.MapId)
    {
        outYards = std::sqrt(yardsSq);
        return false;
    }

    float const maxYards = float(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.GuideStepMaxDistanceYards", BOT_DUNGEON_GUIDE_MAX_DISTANCE_YARDS)));
    if (!maxYards || yardsSq <= maxYards * maxYards)
        return true;

    outYards = std::sqrt(yardsSq);
    return false;
}

void BotDungeonMgr::LogOutOfInstanceGuideRow(Player* bot, Run const& run, BotGuideStep const& step, float yards) const
{
    DungeonGuideRow("failed", bot, run.Guide ? run.Guide->Key : std::string(), step, run.Group, run.InstanceId)
        .Str("reason", "outside_instance").Real("yards", yards).Real("step_x", step.WorldX).Real("step_y", step.WorldY)
        .Int("floor", int64(step.Floor)).Str("then", "skipped").Emit();
}

bool BotDungeonMgr::GuideStepZ(Player* bot, Run const& run, BotGuideStep const& step, float& z) const
{
    uint32 const now = getMSTime();
    // A step and its waypoints are asked about on the same tick (the walk's target, the `passed` check),
    // so the cache holds one entry per row; it only ever holds the rows of the orders the run has walked.
    if (run.GuideZCache.size() > 256)
        run.GuideZCache.clear();
    Run::GuideZEntry& e = run.GuideZCache[&step];
    if (!e.Ms || getMSTimeDiff(e.Ms, now) >= BOT_DUNGEON_GUIDE_Z_MS)
    {
        e.Ms = now ? now : 1;
        float x = 0.0f, y = 0.0f, rz = 0.0f;
        char const* rule = "none";
        // ResolveCoordinate reads the bot's own map: only a bot on the step's instance map resolves the step's floor.
        bool const onMap = bot->GetMapId() == step.InstanceMap;
        // A step that names a creature spawned at its point (FindTargetSnap) is on that spawn's floor: of the
        // floors at the point, the one within 3 yd of the spawn's height. ResolveCoordinate's UiMap rule comes first
        // otherwise and can pick another floor the client shows in the same UiMap (Lord Godfrey's kill row: the
        // walkable floor at z 150.3 under his spawn at 155.8).
        bool resolved = false;
        // The kill anchor (a kill order moved onto the named creature's live spawn) is on that spawn's floor: the
        // floor nearest the spawn's height, else the spawn's height itself.
        if (onMap && run.KillAnchor && &step == run.KillAnchor.get())
        {
            float fz;
            rz = sBotGuideMgr->NearestFloorAt(bot, step.WorldX, step.WorldY, run.KillAnchorZ, fz)
                && std::fabs(fz - run.KillAnchorZ) <= 3.0f ? fz : run.KillAnchorZ;
            rule = "anchored-spawn";
            resolved = true;
        }
        if (!resolved && onMap && step.HasWorldCoordinate)
        {
            float tx, ty, tz, fz;
            if (sBotGuideMgr->FindTargetSnap(bot->GetMapId(), step, tx, ty, tz)
                && sBotGuideMgr->NearestFloorAt(bot, step.WorldX, step.WorldY, tz, fz) && std::fabs(fz - tz) <= 3.0f)
            {
                rz = fz;
                rule = "target-floor";
                resolved = true;
            }
        }
        if (!resolved)
            resolved = onMap && step.HasCoordinate() && sBotGuideMgr->ResolveCoordinate(bot, step, x, y, rz, &rule)
                && std::isfinite(rz);
        // ResolveCoordinate's last rule (`ground`) is the terrain's top over (x, y) - in a dungeon the
        // ground under the building, not a floor of it. Such a step, and one that does not resolve, takes the floor
        // over the full height range nearest its named target's spawn (judged on that floor), else nearest the bot
        // (judged in 2D).
        bool hasZ = resolved;
        if (resolved && !std::strcmp(rule, "ground"))
            resolved = hasZ = false;
        if (!resolved && onMap && sBotGuideMgr->ResolveDungeonFloor(bot, step, rz, &rule))
        {
            resolved = true;
            hasZ = !std::strcmp(rule, "any-target");
        }
        if (!resolved)
        {
            rz = bot->GetPositionZ();
            rule = "bot";
        }
        e.HasZ = hasZ;
        e.Z = rz;
        e.Rule = rule;

        // One `Guide.step.point_z` row per row walked to, and again when its height moves: the step order,
        // the point, the height and the rule that chose it, beside the terrain's top.
        if (onMap && (!e.Logged || std::fabs(e.LoggedZ - rz) > BOT_DUNGEON_GUIDE_Z_LOG_YD))
        {
            e.Logged = true;
            e.LoggedZ = rz;
            float const top = bot->GetMap()->GetHeight(bot->GetPhaseShift(), step.WorldX, step.WorldY, MAX_HEIGHT);
            std::vector<BotGuideStep> const* path = run.Guide ? run.Guide->PathAt(step.Order) : nullptr;
            int64 waypoint = -1;
            if (path && &step >= path->data() && &step < path->data() + path->size())
                waypoint = int64(&step - path->data());
            DungeonGuideRow("point_z", bot, run.Guide ? run.Guide->Key : std::string(), step, run.Group, run.InstanceId)
                .UInt("step_id", step.StepId).Int("waypoint", waypoint).Real("x", step.WorldX).Real("y", step.WorldY)
                .Real("z", rz).Str("rule", rule).Bool("has_z", hasZ).Real("terrain_z", std::isfinite(top) ? top : 0.0f)
                .UInt("uimap", step.LocUiMap).Real("bot_z", bot->GetPositionZ())
                .Real("bot_d2", bot->GetExactDist2d(step.WorldX, step.WorldY)).Emit();
        }
    }
    z = e.Z;
    return e.HasZ;
}

BotGuideStep const& BotDungeonMgr::GuideWalkTarget(Run const& run, BotGuideStep const& step) const
{
    BotGuideStep const* const original = &step;
    std::vector<BotGuideStep> const* path = run.Guide ? run.Guide->PathAt(step.Order) : nullptr;
    if (!path)
        return *original;
    // An order the cursor has not been moved onto yet starts at its first waypoint.
    uint32 const idx = run.GuidePathOrder == step.Order ? run.GuidePathIdx : 0u;
    return idx < path->size() ? (*path)[idx] : *original;
}

void BotDungeonMgr::GuidePathRow(Player* bot, Run const& run, BotGuideStep const& point, uint32 idx, uint32 count, uint32 now,
    char const* skipReason) const
{
    auto const zItr = run.GuideZCache.find(&point);
    Run::GuideZEntry const* const ze = zItr == run.GuideZCache.end() ? nullptr : &zItr->second;
    BotTravelMgr::TargetMeasure const m = BotTravelMgr::Measure(bot, point.WorldX, point.WorldY, ze ? ze->Z : bot->GetPositionZ());
    BotEvent ev("Travel", "steer", skipReason ? "path_waypoint_skipped" : "path_waypoint");
    ev.Bot(bot);
    GroupJoinKey(ev, run.Group, run.InstanceId);
    ev.Str("guide", run.Guide ? run.Guide->Key : std::string()).UInt("step", point.Order).UInt("step_id", point.StepId)
        .UInt("idx", idx).UInt("points", count).UInt("map", point.InstanceMap).Real("x", point.WorldX).Real("y", point.WorldY)
        .Real("z", ze ? ze->Z : 0.0f).Bool("has_z", ze && ze->HasZ).Str("rule", ze ? ze->Rule : "none").UInt("uimap", point.LocUiMap).Real("d2", m.D2)
        .Real("dz", m.Dz).Real("s", run.GuidePathMs ? getMSTimeDiff(run.GuidePathMs, now) / 1000.0 : 0.0);
    if (skipReason)
        ev.Str("reason", skipReason).Real("idle_s", run.GuideProgressMs ? getMSTimeDiff(run.GuideProgressMs, now) / 1000.0 : 0.0)
            .Real("best", run.GuideBestDistance);
    ev.Emit();
}

void BotDungeonMgr::AdvanceGuidePath(Player* bot, Run& run, BotGuideStep const& step, uint32 now, uint32 walkTimeoutMs)
{
    std::vector<BotGuideStep> const* path = run.Guide ? run.Guide->PathAt(step.Order) : nullptr;
    if (!path)
        return;
    uint32 const count = uint32(path->size());
    auto nextWaypoint = [&]()
    {
        ++run.GuidePathIdx;
        run.GuidePathMs = now ? now : 1;
        // A new target restarts the walk's progress measures (WalkToGuideStep: GuideBestDistance 0).
        run.GuideBestDistance = 0.0f;
        run.GuideProgressMs = now;
    };
    if (run.GuidePathOrder != step.Order)
    {
        run.GuidePathOrder = step.Order;
        run.GuidePathIdx = 0;
        run.GuidePathMs = now ? now : 1;
    }
    // A walk tick ROUTED_WALK_GAP_MS after the previous one (the party hold, a fight, the walk-clear pull took the
    // ticks between) restarts the progress measures from where the puller stands: time the walk did not run is not a
    // waypoint the party cannot get closer to.
    bool const gap = run.GuidePathTickMs && getMSTimeDiff(run.GuidePathTickMs, now) > BotRoutedWalk::ROUTED_WALK_GAP_MS;
    run.GuidePathTickMs = now ? now : 1;
    if (gap)
    {
        run.GuideBestDistance = 0.0f;
        run.GuideProgressMs = now;
    }
    // A puller back on the path further along (a pull chain, a wipe's regroup or the walk itself took it past the
    // next waypoint) skips the waypoints behind it, `passed`: the step's own point, else the furthest later waypoint,
    // it stands in reach of (2D first; the point's floor is resolved only within the radius).
    if (run.GuidePathIdx < count)
    {
        uint32 passedTo = UINT32_MAX;     // count: the step's own point
        float const stepArrive = std::max(step.ArriveRadius, BOT_DUNGEON_GUIDE_ARRIVE_RADIUS);
        if (bot->GetExactDist2d(step.WorldX, step.WorldY) <= stepArrive)
        {
            float sz = 0.0f;
            bool const shz = GuideStepZ(bot, run, step, sz);
            if (BotTravelMgr::InReach(bot, step.WorldX, step.WorldY, sz, stepArrive, shz))
                passedTo = count;
        }
        for (uint32 j = count; passedTo == UINT32_MAX && j-- > run.GuidePathIdx + 1; )
        {
            BotGuideStep const& later = (*path)[j];
            if (later.InstanceMap != run.MapId || bot->GetExactDist2d(later.WorldX, later.WorldY) > BOT_DUNGEON_GUIDE_PATH_ARRIVE_RADIUS)
                continue;
            float lz = 0.0f;
            bool const lhz = GuideStepZ(bot, run, later, lz);
            if (BotTravelMgr::InReach(bot, later.WorldX, later.WorldY, lz, BOT_DUNGEON_GUIDE_PATH_ARRIVE_RADIUS, lhz))
                passedTo = j;
        }
        // A waypoint the walk clear has not cleared round is not skipped: a fight that dragged the puller on past it
        // leaves what stands in sight of it unpulled. The puller walks back to it and the walk clear picks it there;
        // the waypoint's own arrival still advances the path, so a creature the walk clear refuses holds nothing.
        float const walkClearRange = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.WalkClearRange", BOT_DUNGEON_WALK_CLEAR_RANGE));
        if (passedTo != UINT32_MAX && walkClearRange > 0.0f)
            for (uint32 k = run.GuidePathIdx; k < std::min(passedTo, count); ++k)
            {
                BotGuideStep const& skipped = (*path)[k];
                if (skipped.InstanceMap != run.MapId)
                    continue;
                if (Creature* const left = WaypointWalkClearTrash(bot, run, skipped, walkClearRange))
                {
                    if (run.GuidePathKeptLogged.insert({ step.Order, k }).second)
                        RunRow("lead", "path_kept", bot, run.Group, run.InstanceId).UInt("idx", k).UInt("points", count)
                            .Real("wx", skipped.WorldX).Real("wy", skipped.WorldY).UInt("entry", left->GetEntry())
                            .Str("name", left->GetName()).UInt("spawn_id", uint32(left->GetSpawnId()))
                            .Real("target_x", left->GetPositionX()).Real("target_y", left->GetPositionY())
                            .Real("target_yd", left->GetExactDist2d(skipped.WorldX, skipped.WorldY)).Emit();
                    passedTo = k;
                    break;
                }
            }
        while (passedTo != UINT32_MAX && run.GuidePathIdx < std::min(passedTo, count))
        {
            GuidePathRow(bot, run, (*path)[run.GuidePathIdx], run.GuidePathIdx, count, now, "passed");
            nextWaypoint();
        }
    }
    for (uint32 guard = 0; run.GuidePathIdx < count && guard < count; ++guard)
    {
        BotGuideStep const& point = (*path)[run.GuidePathIdx];
        if (point.InstanceMap != run.MapId)
        {
            GuidePathRow(bot, run, point, run.GuidePathIdx, count, now, "other_map");
            nextWaypoint();
            continue;
        }
        float z = 0.0f;
        bool const hasZ = GuideStepZ(bot, run, point, z);
        if (BotTravelMgr::InReach(bot, point.WorldX, point.WorldY, z, BOT_DUNGEON_GUIDE_PATH_ARRIVE_RADIUS, hasZ))
        {
            GuidePathRow(bot, run, point, run.GuidePathIdx, count, now, nullptr);
            nextWaypoint();
            continue;
        }
        // A waypoint the party gets no closer to for half the step's walk timeout is skipped, so the step's own
        // give-up clock never ends the step on a waypoint.
        if (walkTimeoutMs && run.GuideBestDistance > 0.0f && run.GuideProgressMs && now - run.GuideProgressMs >= walkTimeoutMs / 2)
        {
            GuidePathRow(bot, run, point, run.GuidePathIdx, count, now, "no_progress");
            nextWaypoint();
            continue;
        }
        break;
    }
}

Creature* BotDungeonMgr::WaypointWalkClearTrash(Player* bot, Run& run, BotGuideStep const& point, float range)
{
    float wz = 0.0f;
    bool const hasZ = GuideStepZ(bot, run, point, wz);
    if (!hasZ)
        wz = bot->GetPositionZ();
    struct AroundCheck
    {
        float X;
        float Y;
        float RadiusSq;
        bool operator()(Unit* unit) const
        {
            return unit && unit->ToCreature()
                && (unit->GetPositionX() - X) * (unit->GetPositionX() - X) + (unit->GetPositionY() - Y) * (unit->GetPositionY() - Y) <= RadiusSq;
        }
    } check{ point.WorldX, point.WorldY, range * range };
    std::vector<Unit*> near;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), near, check);
    Cell::VisitAllObjects(point.WorldX, point.WorldY, bot->GetMap(), searcher, range);
    Creature* best = nullptr;
    float bestYd = range;
    for (Unit* unit : near)
    {
        Creature* const creature = unit->ToCreature();
        if (!IsFightableHostile(bot, creature) || creature->IsInCombat() || !creature->HasReactState(REACT_AGGRESSIVE)
            || IsEncounterBoss(creature) || BotAI::HoldsUnreachable(bot, creature->GetGUID())
            || run.RangedPullDone.count(creature->GetGUID()) || run.PullSkip.count(creature->GetGUID()))
            continue;
        float const yd = creature->GetExactDist2d(point.WorldX, point.WorldY);
        if (yd > bestYd || std::fabs(creature->GetPositionZ() - wz) > BOT_DUNGEON_BOSS_PULL_TRASH_HEIGHT)
            continue;
        if (NearUnengagedBoss(bot, creature) || !creature->IsWithinLOS(point.WorldX, point.WorldY, wz))
            continue;
        best = creature;
        bestYd = yd;
    }
    return best;
}

bool BotDungeonMgr::GuideStepAhead(Player* bot, Run const& run, BotGuideStep const& step) const
{
    if (!step.HasWorldCoordinate || step.InstanceMap != run.MapId)
        return false;

    // A `path` waypoint still to walk is a walk ahead.
    BotGuideStep const& target = GuideWalkTarget(run, step);
    if (&target != &step)
        return true;

    // Arrived = within the radius and on the point's floor (BotTravelMgr::InReach), 2D when the step's
    // floor does not resolve.
    float const arrive = std::max(step.ArriveRadius, BOT_DUNGEON_GUIDE_ARRIVE_RADIUS);
    float z = 0.0f;
    bool const hasZ = GuideStepZ(bot, run, step, z);
    return !BotTravelMgr::InReach(bot, step.WorldX, step.WorldY, z, arrive, hasZ);
}

BotGuideStep const& BotDungeonMgr::SpawnAnchoredStep(Player* bot, Run& run, BotGuideStep const& step)
{
    // The reference returned is the caller's own lvalue (the rvalue overload in the header is deleted), so the
    // identity the caller compares against stays &step.
    BotGuideStep const* const original = &step;
    if (step.Action != BotGuideAction::Kill || !step.NpcId || !step.HasWorldCoordinate || step.InstanceMap != run.MapId)
        return *original;

    Map* const map = bot->GetMap();
    if (!map || map->GetId() != run.MapId)
        return *original;

    // A live fightable spawn of the named creature within the pull range of the guide's point keeps the point:
    // the guide's own target search finds it there.
    float const range = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Dungeon.PullRange", BOT_DUNGEON_PULL_RANGE));
    InstanceMap* const anchorInstanceMap = map->ToInstanceMap();
    InstanceScript* const anchorInstance = anchorInstanceMap ? anchorInstanceMap->GetInstanceScript() : nullptr;
    // A boss of an encounter in progress anchors the step while it stands untargetable between its phases (The
    // Coiled Altar's Intermission): the encounter is still fought where the boss stands, so the walk holds the party
    // there instead of heading for the guide's own point.
    // A boss of an engageable encounter not yet fought anchors the step while it stands out of reach before its pull (a
    // pre-pull scene, a boss the encounter makes attackable when the raid arrives): the walk heads for where the boss
    // stands, never for the guide's own point, which can lie in another part of the instance.
    auto const anchorable = [bot, anchorInstance](Creature* creature)
    {
        if (IsFightableHostile(bot, creature))
            return true;
        if (!creature || !creature->IsAlive() || !anchorInstance || !bot->IsHostileTo(creature))
            return false;
        Optional<uint32> const boss = anchorInstance->GetBossIdOfCreatureEntry(creature->GetEntry());
        if (!boss)
            return false;
        EncounterState const state = anchorInstance->GetBossState(*boss);
        if (state == IN_PROGRESS)
            return creature->IsInCombat();
        return state != DONE && anchorInstance->CheckRequiredBosses(*boss);
    };
    Creature* nearest = nullptr;
    float nearestSq = 0.0f;
    for (BotMapSpawnPoint const& spawn : GetMapSpawnPoints(run.MapId))
    {
        if (spawn.Entry != step.NpcId)
            continue;

        Creature* const creature = map->GetCreatureBySpawnId(spawn.SpawnId);
        if (!anchorable(creature))
            continue;

        float const dx = creature->GetPositionX() - step.WorldX;
        float const dy = creature->GetPositionY() - step.WorldY;
        float const distSq = dx * dx + dy * dy;
        if (distSq <= range * range)
            return *original;

        if (!nearest || distSq < nearestSq)
        {
            nearest = creature;
            nearestSq = distSq;
        }
    }

    // The named creature has no fightable spawn on the map (a friendly creature of the boss's name): the fightable
    // spawn the instance script maps to the same boss stands in for it, and the anchor's target is that creature.
    uint32 standInEntry = 0;
    if (!nearest)
    {
        InstanceScript* const instance = anchorInstance;
        Optional<uint32> const boss = instance ? instance->GetBossIdOfCreatureEntry(step.NpcId) : Optional<uint32>();
        if (boss)
        {
            for (BotMapSpawnPoint const& spawn : GetMapSpawnPoints(run.MapId))
            {
                if (spawn.Entry == step.NpcId || instance->GetBossIdOfCreatureEntry(spawn.Entry) != boss)
                    continue;
                Creature* const creature = map->GetCreatureBySpawnId(spawn.SpawnId);
                if (!anchorable(creature))
                    continue;
                float const dx = creature->GetPositionX() - step.WorldX;
                float const dy = creature->GetPositionY() - step.WorldY;
                float const distSq = dx * dx + dy * dy;
                if (!nearest || distSq < nearestSq)
                {
                    nearest = creature;
                    nearestSq = distSq;
                }
            }
            if (nearest)
                standInEntry = nearest->GetEntry();
        }
    }

    if (!nearest)
        return *original;

    if (!run.KillAnchor)
        run.KillAnchor = std::make_shared<BotGuideStep>();

    bool const changed = run.KillAnchorOrder != step.Order || run.KillAnchorSpawn != nearest->GetSpawnId();
    *run.KillAnchor = step;
    if (standInEntry)
    {
        run.KillAnchor->NpcId = standInEntry;
        run.KillAnchor->TargetIds.clear();
    }
    run.KillAnchor->WorldX = nearest->GetPositionX();
    run.KillAnchor->WorldY = nearest->GetPositionY();
    run.KillAnchorZ = nearest->GetPositionZ();

    if (changed)
    {
        // The copy's address is reused across orders: its cached height and walk target belong to the old one.
        run.GuideZCache.erase(run.KillAnchor.get());
        if (run.GuideMoveTarget == run.KillAnchor.get())
            run.GuideMoveTarget = nullptr;
        run.GuideBestDistance = 0.0f;
        run.KillAnchorOrder = step.Order;
        run.KillAnchorSpawn = nearest->GetSpawnId();
        DungeonGuideRow("anchored", bot, run.Guide ? run.Guide->Key : std::string(), step, run.Group, run.InstanceId)
            .Real("guide_x", step.WorldX).Real("guide_y", step.WorldY)
            .UInt("spawn_id", nearest->GetSpawnId()).UInt("entry", nearest->GetEntry()).Real("x", nearest->GetPositionX()).Real("y", nearest->GetPositionY())
            .Real("z", nearest->GetPositionZ()).Real("guide_yd", std::sqrt(nearestSq)).Real("pull_range", range).Emit();
    }

    return *run.KillAnchor;
}

bool BotDungeonMgr::WalkToGuideStep(Player* bot, Run& run, BotGuideStep const& step, uint32 now,
    bool movementOverridden)
{
    // A hop in flight owns the tick - the walk must not emit a
    // point move over the hop's spline.
    if (IsCrossing(bot))
        return true;

    if (!step.HasWorldCoordinate || step.InstanceMap != run.MapId)
        return false;

    // The step's `path` waypoints are walked first, in idx order (AdvanceGuidePath moves past the ones
    // reached or skipped); the walk below heads for the next one, else for the step's own point.
    uint32 const walkTimeoutMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.GuideWalkTimeoutSeconds", BOT_DUNGEON_GUIDE_WALK_TIMEOUT_SECONDS))) * 1000u;
    AdvanceGuidePath(bot, run, step, now, walkTimeoutMs);
    BotGuideStep const& target = GuideWalkTarget(run, step);
    bool const toWaypoint = &target != &step;

    // The step's floor (GuideStepZ) when it resolves on the instance map; arrived = within the radius and on
    // that floor (BotTravelMgr::InReach), 2D otherwise. The walk below goes to that height too.
    float const arrive = std::max(step.ArriveRadius, BOT_DUNGEON_GUIDE_ARRIVE_RADIUS);
    float destZ = 0.0f;
    bool const hasZ = GuideStepZ(bot, run, target, destZ);

    if (!toWaypoint && BotTravelMgr::InReach(bot, step.WorldX, step.WorldY, destZ, arrive, hasZ))
    {
        if (!run.GuideInPlaceMs)
            run.GuideInPlaceMs = now;
        return false;
    }

    run.GuideInPlaceMs = 0;

    // The walk's own progress clock: the give-up watchdog
    // (`Bot.Dungeon.GuideWalkTimeoutSeconds`) ends a point the party cannot get
    // any closer to - a wall, a floor no path crosses - while a party still
    // closing on a far point is not stuck, however long its walk. Its measures are the walk watchdog's (ReadWalkProgress: the
    // 3D distance, the navmesh path left while the puller is off the point's
    // floor), never the flat 2D distance; GuideBestDistance 0 restarts them.
    BotTravelMgr::WalkProgress const prog = BotTravelMgr::ReadWalkProgress(bot, target.WorldX, target.WorldY, destZ, now, run.GuideGauge);
    float const distance = prog.M.D2;
    if (run.GuideBestDistance <= 0.0f)
    {
        BotTravelMgr::RestartWalkBest(run.GuideGauge, prog);
        run.GuideBestDistance = std::max(0.01f, BotTravelMgr::WalkBestInUse(run.GuideGauge, prog));
        run.GuideProgressMs = now;
    }
    else if (BotTravelMgr::NoteWalkProgress(run.GuideGauge, prog))
    {
        run.GuideBestDistance = std::max(0.01f, BotTravelMgr::WalkBestInUse(run.GuideGauge, prog));
        run.GuideProgressMs = now;
    }

    if (run.GuideMoveLogOrder != step.Order || !run.GuideMoveLogMs
        || getMSTimeDiff(run.GuideMoveLogMs, now) >= BOT_DUNGEON_GUIDE_WALK_RELOG_MS)
    {
        bool const stepChanged = run.GuideMoveLogOrder != step.Order;
        run.GuideMoveLogOrder = step.Order;
        run.GuideMoveLogMs = now;

        std::string const name = step.NpcName.empty()
            ? (step.Action == BotGuideAction::Click ? std::string("click target")
                                                    : std::string("objective"))
            : step.NpcName;
        // `Guide.step.open` once per step (the relog clock keeps pacing the walk's own bookkeeping).
        if (stepChanged)
            DungeonGuideRow("open", bot, run.Guide ? run.Guide->Key : std::string(), step, run.Group, run.InstanceId)
                .Str("objective", name).UInt("step_map", run.MapId).Real("step_x", step.WorldX).Real("step_y", step.WorldY)
                .Int("floor", int64(step.Floor)).Real("distance", distance).UInt("followed", run.GuideKilled.size())
                .UInt("path_points", run.Guide && run.Guide->PathAt(step.Order) ? uint32(run.Guide->PathAt(step.Order)->size()) : 0u).Emit();
    }

    if (movementOverridden)
        return true;

    // A guide point the on-mesh path cannot reach from a link
    // mouth (the SFK courtyard stairs are exactly this) commits the authored
    // traversal hop instead of leaving the party lip-stuck on the step. The probe
    // only ever happens from inside a mouth, and only NOPATH/INCOMPLETE commits -
    // otherwise the walk below is untouched.
    if (TryNavLinkCross(bot, target.WorldX, target.WorldY, destZ, "guide"))
        return true;

    // Outside every mouth, a walk that stops short goes to the near mouth of a link whose far side ends
    // nearer the point (Shadowfang Keep's loft: the walk to Lord Walden stopped 10-12 yd short, 101 legs, 18 yd from
    // the loft ramp's mouth).
    if (TryNavLinkApproach(bot, target.WorldX, target.WorldY, destZ, "guide"))
    {
        run.GuideMoveTarget = nullptr;
        return true;
    }

    bool const samePath = run.GuideMoveLogOrder == step.Order && run.GuideMoveTarget == &target
        && bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;

    if (!samePath)
    {
        if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_guide"))
            BotSteer::MoveTo(bot, target.WorldX, target.WorldY, destZ, toWaypoint ? "dungeon_guide_path" : "dungeon_guide");
        run.GuideMoveTarget = &target;
    }

    return true;
}

bool BotDungeonMgr::RouteFallbackEnabled()
{
    return sConfigMgr->GetBoolDefault("Bot.Dungeon.Route.Enabled", true);
}

char const* BotDungeonMgr::RouteRowOutsideWing(Player* bot, BotInstanceRoutePoint const& row) const
{
    Map* const map = bot ? bot->GetMap() : nullptr;
    InstanceMap* const instance = map && map->IsLFR() ? map->ToInstanceMap() : nullptr;
    InstanceScript* const script = instance ? instance->GetInstanceScript() : nullptr;
    if (!script)
        return nullptr;
    if (row.Source == "entrance")
        return "wing_entrance";
    if (row.Label.empty())
        return nullptr;
    for (BotMapSpawnPoint const& spawn : GetMapSpawnPoints(map->GetId()))
    {
        Optional<uint32> const boss = script->GetBossIdOfCreatureEntry(spawn.Entry);
        if (!boss)
            continue;
        CreatureTemplate const* const info = sObjectMgr->GetCreatureTemplate(spawn.Entry);
        if (!info || info->Name != row.Label)
            continue;
        if (script->GetBossState(*boss) != DONE && !script->CheckRequiredBosses(*boss))
            return "not_in_wing";
        return nullptr;
    }
    return nullptr;
}

void BotDungeonMgr::RouteRowDone(Player* bot, Run const& run, BotInstanceRoutePoint const& row, float radius, char const* how)
{
    // One row per route row the leader is done with - `consumed` (it already stood on it when the cursor
    // reached it) or `arrived` (its walk ended there) - with the leader's gap to it: d2 within the radius, dz its height
    // over the row's floor (NULL world_z: has_z false, judged in 2D).
    BotTravelMgr::TargetMeasure const m = BotTravelMgr::Measure(bot, row.WorldX, row.WorldY, row.HasZ ? row.WorldZ : bot->GetPositionZ());
    RunRow("lead", "drive", bot, run.Group, run.InstanceId).Str("result", "route_row_done").Str("how", how)
        .UInt("ordinal", row.Ordinal).Str("anchor", row.Label).Str("source", row.Source).Real("anchor_x", row.WorldX)
        .Real("anchor_y", row.WorldY).Real("anchor_z", row.WorldZ).Bool("has_z", row.HasZ).Real("radius", radius)
        .Real("d2", m.D2).Real("dz", m.Dz).Bool("same_floor", m.SameFloor).Emit();
}

bool BotDungeonMgr::AdvanceRoute(Player* bot, Run& run, uint32 now, bool movementOverridden, bool& leftRun)
{
    // A hop in flight owns the tick - the route must not emit a
    // point move over the hop's spline.
    if (IsCrossing(bot))
        return true;

    // The next anchor: the authored route's next
    // unconsumed row, else the map-wide nearest live attackable spawn.
    float anchorX = 0.0f;
    float anchorY = 0.0f;
    // The floor the anchor lies on - a row's world_z, a spawn's own z; anchorHasZ false (a NULL world_z)
    // judges the anchor in 2D and walks to the terrain's top, as before.
    float anchorZ = 0.0f;
    bool anchorHasZ = false;
    float arrive = BOT_DUNGEON_GUIDE_ARRIVE_RADIUS;
    std::string label;
    std::string source;
    ObjectGuid::LowType key = 0;
    bool keyIsRow = false;

    // A guided run whose guide has ended with an encounter of this instance still to fight (a kill step given up on
    // the way to its boss) walks to that boss first: the authored route's rows lead through the whole instance, back
    // past the bosses a raid finder wing does not hold.
    if (run.Guided)
        if (Map* const map = bot->GetMap())
            if (InstanceMap* const instance = map->ToInstanceMap())
                if (InstanceScript* const script = instance->GetInstanceScript())
                {
                    Creature* boss = nullptr;
                    float bossDistSq = 0.0f;
                    for (BotMapSpawnPoint const& spawn : GetMapSpawnPoints(run.MapId))
                    {
                        if (run.RouteSkippedSpawns.count(spawn.SpawnId))
                            continue;
                        Creature* const creature = map->GetCreatureBySpawnId(spawn.SpawnId);
                        if (!IsFightableHostile(bot, creature))
                            continue;
                        Optional<uint32> const bossId = script->GetBossIdOfCreatureEntry(creature->GetEntry());
                        if (!bossId || script->GetBossState(*bossId) == DONE || !script->CheckRequiredBosses(*bossId))
                            continue;
                        float const distSq = bot->GetExactDist2dSq(creature);
                        if (!boss || distSq < bossDistSq)
                        {
                            boss = creature;
                            bossDistSq = distSq;
                        }
                    }
                    if (boss)
                    {
                        anchorX = boss->GetPositionX();
                        anchorY = boss->GetPositionY();
                        anchorZ = boss->GetPositionZ();
                        anchorHasZ = true;
                        arrive = BOT_DUNGEON_GUIDE_ARRIVE_RADIUS;
                        label = boss->GetName();
                        source = "boss_left";
                        key = boss->GetSpawnId();
                    }
                }

    if (std::vector<BotInstanceRoutePoint> const* rows = key ? nullptr : sBotGuideMgr->GetInstanceRoute(run.MapId))
    {
        for (BotInstanceRoutePoint const& row : *rows)
        {
            if (row.Ordinal < run.RouteOrder)
                continue;

            // A raid finder wing instance holds one wing: the raid enters at the wing's own entrance, so the map
            // entrance row and the rows leading to bosses this instance holds out of reach are not walked.
            if (char const* why = RouteRowOutsideWing(bot, row))
            {
                RouteRowDone(bot, run, row, row.ArriveRadius, why);
                run.RouteOrder = row.Ordinal + 1;
                continue;
            }

            float const rowArrive = std::max(row.ArriveRadius, BOT_DUNGEON_GUIDE_ARRIVE_RADIUS);
            // Within the radius and on the row's floor (BotTravelMgr::InReach); 2D for a NULL world_z.
            if (BotTravelMgr::InReach(bot, row.WorldX, row.WorldY, row.WorldZ, rowArrive, row.HasZ))
            {
                // Consumed: the party already stands on it.
                RouteRowDone(bot, run, row, rowArrive, "consumed");
                run.RouteOrder = row.Ordinal + 1;
                continue;
            }

            anchorX = row.WorldX;
            anchorY = row.WorldY;
            anchorZ = row.WorldZ;
            anchorHasZ = row.HasZ;
            arrive = rowArrive;
            label = row.Label.empty() ? std::string("route point") : row.Label;
            source = row.Source;
            key = row.Ordinal;
            keyIsRow = true;
            break;
        }
    }

    if (!keyIsRow && !key)
    {
        // No table row left (or none at all): the runtime spawn-anchor fill -
        // the map-wide nearest live, attackable spawn, an unfinished instance
        // encounter first. `GetCreatureBySpawnId` resolves a spawn only while it
        // is live on this map, so a dead, despawned or off-phase spawn is skipped
        // and the next-nearest is tried.
        Map* const map = bot->GetMap();
        if (!map)
            return false;

        InstanceMap* const instance = map->ToInstanceMap();
        InstanceScript* const script = instance ? instance->GetInstanceScript() : nullptr;

        // The party's centre, exactly as `PickNextPack` measures from: a human in
        // the party is the point the pull must not drag the party away from.
        float sx = bot->GetPositionX();
        float sy = bot->GetPositionY();
        if (Group* const group = bot->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (member && member != bot && member->IsInWorld() && member->GetMapId() == run.MapId && IsRealPlayer(member))
                {
                    sx = member->GetPositionX();
                    sy = member->GetPositionY();
                    break;
                }
            }

        Creature* boss = nullptr;
        float bossDistSq = 0.0f;
        Creature* nearest = nullptr;
        float nearestDistSq = 0.0f;

        for (BotMapSpawnPoint const& spawn : GetMapSpawnPoints(run.MapId))
        {
            if (run.RouteSkippedSpawns.count(spawn.SpawnId))
                continue;

            Creature* const creature = map->GetCreatureBySpawnId(spawn.SpawnId);
            if (!IsFightableHostile(bot, creature))
                continue;

            float const cdx = creature->GetPositionX() - sx;
            float const cdy = creature->GetPositionY() - sy;
            float const distSq = cdx * cdx + cdy * cdy;

            // A boss the instance holds out of reach (a raid finder wing instance's other wings, a gated encounter)
            // is not walked to.
            if (IsUnfinishedEncounterBoss(script, creature))
            {
                if (Optional<uint32> const bossId = script->GetBossIdOfCreatureEntry(creature->GetEntry());
                    bossId && !script->CheckRequiredBosses(*bossId))
                    continue;
                if (!boss || distSq < bossDistSq)
                {
                    boss = creature;
                    bossDistSq = distSq;
                }
            }
            else if (!nearest || distSq < nearestDistSq)
            {
                nearest = creature;
                nearestDistSq = distSq;
            }
        }

        Creature* const chosen = boss ? boss : nearest;
        if (!chosen)
            return false;

        anchorX = chosen->GetPositionX();
        anchorY = chosen->GetPositionY();
        anchorZ = chosen->GetPositionZ();
        anchorHasZ = true;
        arrive = BOT_DUNGEON_GUIDE_ARRIVE_RADIUS;
        label = chosen->GetName();
        source = "spawn";
        key = chosen->GetSpawnId();
        keyIsRow = false;
    }

    // A new anchor resets its own clocks.
    if (!run.RouteKeySet || run.RouteKey != key || run.RouteKeyIsRow != keyIsRow)
    {
        run.RouteKeySet = true;
        run.RouteKey = key;
        run.RouteKeyIsRow = keyIsRow;
        run.RouteProgressMs = now ? now : 1;
        run.RouteBestDistance = 0.0f;
        run.RouteMoveLogMs = 0;
        run.RouteFloorMs = 0;
    }

    // The walk's target height: the anchor's floor. A NULL world_z is the floor at the anchor nearest the
    // leader over the full height range (BotGuideMgr::NearestFloorAt), never the terrain's top (the ground under a
    // building), else the leader's height; re-read every BOT_DUNGEON_GUIDE_Z_MS and when the anchor changes.
    float destZ = anchorZ;
    if (!anchorHasZ)
    {
        if (!run.RouteFloorMs || getMSTimeDiff(run.RouteFloorMs, now) >= BOT_DUNGEON_GUIDE_Z_MS)
        {
            run.RouteFloorMs = now ? now : 1;
            if (!sBotGuideMgr->NearestFloorAt(bot, anchorX, anchorY, bot->GetPositionZ(), run.RouteFloorZ))
                run.RouteFloorZ = bot->GetPositionZ();
        }
        destZ = run.RouteFloorZ;
    }

    // Arrived (within the radius and on the anchor's floor, BotTravelMgr::InReach): consume a table row, and
    // let the next tick pick on.
    if (BotTravelMgr::InReach(bot, anchorX, anchorY, anchorZ, arrive, anchorHasZ))
    {
        if (keyIsRow)
        {
            if (std::vector<BotInstanceRoutePoint> const* rows = sBotGuideMgr->GetInstanceRoute(run.MapId))
                for (BotInstanceRoutePoint const& row : *rows)
                    if (row.Ordinal == uint32(key))
                    {
                        RouteRowDone(bot, run, row, arrive, "arrived");
                        break;
                    }
            run.RouteOrder = uint32(key) + 1;
        }
        run.RouteKeySet = false;
        return true;
    }

    // The same progress clock `WalkToGuideStep` keeps: a point the party cannot
    // get any closer to is given up on rather than walked at for ever. Its measures are the walk watchdog's (BotTravelMgr::ReadWalkProgress: the 3D
    // distance, the navmesh path left while the leader is off the anchor's floor),
    // never the flat 2D distance; a tick ROUTED_WALK_GAP_MS after the previous one
    // (a fight, another layer's walk) restarts them from where the leader stands.
    BotTravelMgr::WalkProgress const prog = BotTravelMgr::ReadWalkProgress(bot, anchorX, anchorY, destZ, now, run.RouteGauge);
    float const distance = prog.M.D2;
    bool const gap = run.RouteTickMs && getMSTimeDiff(run.RouteTickMs, now) > BotRoutedWalk::ROUTED_WALK_GAP_MS;
    run.RouteTickMs = now ? now : 1;
    if (run.RouteBestDistance <= 0.0f || gap)
    {
        BotTravelMgr::RestartWalkBest(run.RouteGauge, prog);
        run.RouteBestDistance = std::max(0.01f, BotTravelMgr::WalkBestInUse(run.RouteGauge, prog));
        run.RouteProgressMs = now ? now : 1;
    }
    else if (BotTravelMgr::NoteWalkProgress(run.RouteGauge, prog))
    {
        run.RouteBestDistance = std::max(0.01f, BotTravelMgr::WalkBestInUse(run.RouteGauge, prog));
        run.RouteProgressMs = now ? now : 1;
    }

    uint32 const walkTimeoutMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Dungeon.GuideWalkTimeoutSeconds", BOT_DUNGEON_GUIDE_WALK_TIMEOUT_SECONDS))) * 1000u;
    if (walkTimeoutMs && run.RouteProgressMs && now - run.RouteProgressMs >= walkTimeoutMs)
    {
        RunRow("lead", "drive", bot, run.Group, run.InstanceId).Str("result", "anchor_gave_up").Str("anchor", label)
            .Str("source", source).Real("anchor_x", anchorX).Real("anchor_y", anchorY).Real("anchor_z", destZ)
            .Real("seconds", (now - run.RouteProgressMs) / 1000.0).Real("d3", prog.M.D3).Real("dz", prog.M.Dz)
            .Str("measure", prog.Kind).Real("progress", prog.Value).Real("best", run.RouteBestDistance).Emit();

        if (keyIsRow)
            run.RouteOrder = uint32(key) + 1;
        else
            run.RouteSkippedSpawns.insert(key);
        run.RouteKeySet = false;
        return true;
    }

    // The party's hold, before the walk: a real player who cannot follow stops
    // the march where it stands, exactly as it does before `WalkToGuideStep`.
    switch (PartyHoldHolds(bot, run, now, /*beforeWalk=*/true, movementOverridden))
    {
        case PartyHoldDecision::Advance:
            break;
        case PartyHoldDecision::Hold:
            return true;
        case PartyHoldDecision::Left:
            leftRun = true;
            return true;
    }

    if (!run.RouteMoveLogMs || getMSTimeDiff(run.RouteMoveLogMs, now) >= BOT_DUNGEON_GUIDE_WALK_RELOG_MS)
    {
        run.RouteMoveLogMs = now;
        // A row when the anchor changes, not on every relog.
        std::string const anchorKey = Trinity::StringFormat("{}|{}", label, source);
        if (run.DriveAnchorLogged != anchorKey)
        {
            run.DriveAnchorLogged = anchorKey;
            RunRow("lead", "drive", bot, run.Group, run.InstanceId).Str("result", "advancing").Str("anchor", label)
                .Str("source", source).Real("anchor_x", anchorX).Real("anchor_y", anchorY).Real("anchor_z", destZ)
                .Bool("anchor_has_z", anchorHasZ).Int("ordinal", keyIsRow ? int64(key) : -1).Real("distance", distance)
                .Real("d3", prog.M.D3).Real("dz", prog.M.Dz).Emit();
        }
    }

    if (movementOverridden)
        return true;

    // The same walk `WalkToGuideStep` uses: a point move to the anchor's floor (destZ above),
    // re-issued only when this anchor is not the one already being walked.
    // `WalkToGuideStep` keys this on the step's own order, and the route must
    // too: the destack sweep installs its own point motions on a parked party,
    // so testing only the motion *type* makes the walk never leave the landing
    // point (the party steps aside for ever instead of advancing).

    // Before walking the anchor, a bot standing in a link mouth
    // whose on-mesh path to it is NOPATH/INCOMPLETE commits the authored hop. The
    // far mouth is the route anchor beyond the split (the SFK stairs), so the
    // route then continues on the far side.
    if (TryNavLinkCross(bot, anchorX, anchorY, destZ, "route"))
        return true;

    // Outside every mouth, an anchor on another navmesh island (the next boss beyond a bridge) is walked over
    // the chain of links that joins the two islands.
    if (TryNavLinkApproach(bot, anchorX, anchorY, destZ, "route"))
    {
        run.RouteMoveKeySet = false;
        return true;
    }

    bool const samePath = run.RouteMoveKeySet && run.RouteMoveKey == key
        && bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;

    if (!samePath)
    {
        run.RouteMoveKey = key;
        run.RouteMoveKeySet = true;
        if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_route"))
            BotSteer::MoveTo(bot, anchorX, anchorY, destZ, "dungeon_route");
    }

    return true;
}

void BotDungeonMgr::GuideChat(Run const& run, Group* group, Player* speaker, BotGuideStep const& step, std::string const& role,
    std::string const& text)
{
    if (!group || !speaker || !speaker->GetSession() || text.empty())
        return;

    // The same broadcast the bots' `state goal` answer uses (`BotMgr::HandleGroupChat`):
    // the packet goes to the group's sessions, a socket-less bot's own copy is
    // dropped by `WorldSession::SendPacket`, and a real player in the party reads
    // it in their chat frame.
    WorldPackets::Chat::Chat packet;
    packet.Initialize(group->isRaidGroup() ? CHAT_MSG_RAID : CHAT_MSG_PARTY, LANG_UNIVERSAL, speaker, nullptr, text);
    group->BroadcastPacket(packet.Write(), false);

    DungeonGuideRow("tip", speaker, run.Guide ? run.Guide->Key : std::string(), step, run.Group, run.InstanceId)
        .Str("kind", "party_chat").Str("speaker_role", GuideRoleName(GuideRoleIndex(speaker))).Str("tactic", role)
        .Str("text", text).Emit();
}

void BotDungeonMgr::AnnounceGuideStep(Run& run, BotGuideStep const& step, Player* voice)
{
    uint32 const order = step.Order;
    if (!run.Guided || !run.Guide || run.GuideTippedOrder == order)
        return;

    run.GuideTippedOrder = order;

    Group* const group = voice ? voice->GetGroup() : nullptr;
    if (!group)
        return;

    bool const chat = sConfigMgr->GetBoolDefault("Bot.Dungeon.GuideChat", true);

    // One speaker per role, chosen once per step: the first member of the party
    // holding it (see `PickGuideSpeaker`).
    Player* speakers[GUIDE_ROLE_COUNT] = { nullptr, nullptr, nullptr };
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId)
            continue;

        uint8 const role = GuideRoleIndex(member);
        if (!speakers[role])
            speakers[role] = member;
    }

    // The step's own line first, in the run's voice: the puller is the party's
    // tank (the march anchor), and this is the line a human reading the guide
    // would go by ("Press _I_ and queue for The Stockade", "kill Randolph
    // Moloch").
    if (chat && !step.GuideText.empty())
        GuideChat(run, group, voice, step, std::string(), step.GuideText);

    // Which tactic line belongs to which role, for this step only: the tips of a
    // dungeon block sit at the same step order as the boss they are about.
    for (BotGuideStep const& tip : run.Guide->Steps)
    {
        if (tip.Order != order || tip.Action != BotGuideAction::Tip || tip.Tip.empty() || run.GuideOnlyFalse.count(tip.StepId))
            continue;

        // The party's chat: once per line, through the role's own speaker.
        if (chat)
            if (Player* const speaker = PickGuideSpeaker(speakers, tip.Role))
                GuideChat(run, group, speaker, step, tip.Role, tip.Tip);

        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId)
                continue;

            // A general tip (no role) is the party's; a role-tagged one is only
            // the members holding that role.
            std::string const roleUpper = GuideRoleTag(GuideRoleIndex(member));
            bool const addressed = tip.Role.empty()
                || tip.Role.find(roleUpper) != std::string::npos
                || tip.Role.find("EVERYONE") != std::string::npos;
            if (!addressed)
                continue;

            std::string const role = GuideRoleName(GuideRoleIndex(member));
            run.MemberTips[member->GetGUID()] = Trinity::StringFormat("{}: {}", role, tip.Tip);

            DungeonGuideRow("tip", member, run.Guide->Key, step, run.Group, run.InstanceId).Str("kind", "member_tip")
                .Str("role", role).Str("text", tip.Tip).Str("mechanism", GuideTipMechanism(tip.Tip)).Emit();
        }
    }
}
