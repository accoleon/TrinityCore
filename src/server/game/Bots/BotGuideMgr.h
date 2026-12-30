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

#ifndef TRINITYCORE_BOT_GUIDE_MGR_H
#define TRINITYCORE_BOT_GUIDE_MGR_H

#include "Define.h"
#include "BotGuideStepDefect.h"
#include "ObjectGuid.h"
#include <deque>
#include <map>
#include <optional>
#include <set>
#include <unordered_map>
#include <mutex>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

class Player;
struct AreaTriggerSpawn;

/// Server-meaningful subset of the Zygor guide step vocabulary. Steps the game
/// server cannot model (client UI, scenes, ...) map to `Other` and are skipped
/// by the runtime.
enum class BotGuideAction : uint8
{
    None = 0,
    Goto,
    Accept,
    TurnIn,
    Kill,       // Zygor `kill`
    Mob,        // RestedXP `mob` (kept for completeness)
    Collect,
    Complete,
    Objective,
    Target,
    Talk,
    /// Zygor `home <inn>`: bind the hearthstone at the innkeeper.
    Home,
    /// Zygor `buy <item>##<id> |q q/n`: buy the quest item from the step's vendor (`npc_id`).
    Buy,
    Use,
    /// Zygor's `click <gameobject>##<id>` (`click Kurzen Cage##4154`): walk to the
    /// object and use it. A distinct action and a distinct column from `Use`,
    /// which names an *item* (`use the Milly's Fire Extinguisher##58362`): the two
    /// steps do different things with different ids, so overloading `ItemId` with a
    /// gameobject entry would make the controller guess which it holds.
    Click,
    Cast,
    Zone,
    /// Zygor's `Reach Level N |ding N` level gate (compiled as `action='ding'`,
    /// `ding_level`): the route continues at level >= `DingLevel`; below it the bot grinds
    /// in place.
    Ding,
    /// A *tactic* line of a dungeon guide: Zygor's `|tip ...`, with the role it
    /// is addressed to (`|grouprole TANK or DAMAGE`, `_HEALER_`) in `Role` and
    /// the text in `Tip`. It is not an
    /// interaction: the run's consumer reads it to say what the bot holding that
    /// role has to watch out for at this step.
    Tip,
    Other
};

/// The `bot_guide_step.action` text's action (`fpath` is a `Goto`; an unknown word is `Other`).
TC_GAME_API BotGuideAction ParseGuideAction(std::string const& action);

enum class BotGuideCoordFrame : uint8
{
    None = 0,
    UiMap,      // RestedXP: UiMap id + 0..100 percentages (not used; Zygor only)
    Zone        // Zygor: zone name + 0..100 percentages
};

/// Where a step's place came from (`bot_guide_step.loc_source`). Zone/Manual/Inherited/Npc/Poi
/// carry a world coordinate the bot walks to; Stand/Unresolved/None = act where the bot stands.
enum class BotGuideLocSource : uint8
{
    None = 0,
    Zone,
    Manual,
    Inherited,
    Npc,
    Poi,
    Stand,
    Unresolved
};

/// The `bot_condition.kind` vocabulary (tools/guide-compiler/README.md: guide steps and travel gates),
/// parsed once at load. An unrecognized string is Unknown (evaluates "unknown", like Unparsed).
enum class BotGuideCondKind : uint8
{
    Unknown = 0, Unparsed, Never, Future,
    QuestCompleted, QuestActive, QuestReady,
    Currency, CurrencyMax, Item, ObjectiveRemaining, Renown,
    Faction, Race, Class, Spec, Gender, Level, Skill, ReputationRank, ReputationValue,
    AreaZone, AreaSub, Aura, InVehicle, InScenario, Walking, Indoors, ChromieTime, Achievement,
    Phase, SpellKnown, GameEvent, UiMap, PlayerCondition, WorldStateExpression,
    Always, Money, WmoArea,   // the compiler's `always`, `money` (copper) and `wmo_area` (WMOAreaTable id, compared by name)
    HeroicDung,               // Zygor's heroic_dung() - the bot's dungeon map is on a heroic difficulty
    ChromiePolicy,            // the UIChromieTimeExpansionInfo id Bot.ChromieTime.Expansion resolves to (0 = off: false)
    ScenarioCriteria,         // arg1 ScenarioStep, arg2 CriteriaTree of that step (0 = the whole step), arg3 a quantity threshold
    Count_
};

/// One typed atom of a step's |only / |complete / |future expression
/// (`bot_condition` rows, owner 'guide'). BotGuideCondition.h evaluates the `only` and `future` roles
/// (BotGuideCondition.h); `complete` is a bound row's done rule and, on an unbound step, ORed
/// with the action's done rule in SkipSatisfiedSteps.
struct BotGuideStepCondition
{
    enum class Role : uint8 { Only, Complete, Future };

    Role StepRole = Role::Only;
    uint32 Alt = 0;
    std::string Kind;
    BotGuideCondKind KindId = BotGuideCondKind::Unknown;
    bool HasArg1 = false, HasArg2 = false, HasArg3 = false;
    int32 Arg1 = 0, Arg2 = 0, Arg3 = 0;
    std::string Op;
    bool Negate = false;
    std::string Raw;
};

/// How a scripted-event step starts (`bot_guide_step.event_trigger`). AtSpawn: a
/// server-spawned areatrigger (`world.areatrigger.SpawnId`) whose script fires on the unit's entry.
enum class BotGuideEventTrigger : uint8 { None, Use, AreaTrigger, Talk, Click, AtSpawn };
/// The signal that ends a scripted event's hold (`bot_guide_step.event_end`).
enum class BotGuideEventEnd : uint8 { None, VehicleExit, TargetsAttackable, Credit };

/// One row of `characters.bot_guide_step`, normalized in memory.
struct BotGuideStep
{
    uint32 StepId = 0;                                  // bot_guide_step.id
    uint8 Faction = 0;                                  // bot_guide_step.faction: 0 Both, 1 Alliance, 2 Horde
    uint32 MapId = 0;                                   // map the compiler placed the step on
    bool HasMapId = false;
    uint32 AreaId = 0;
    BotGuideLocSource LocSource = BotGuideLocSource::None;
    bool Sticky = false;                                // Zygor |sticky: shown beside later steps (DoKill)
    /// The step_order of each later step a Zygor `stickystart "L"` window open at this step
    /// names (`bot_guide_step.sticky_orders`); their kill targets are killed on the way (BotQuestMgr::DoStickyKill).
    std::vector<uint32> StickyOrders;
    /// A scripted-event step (`bot_guide_step.event_*`, NULL on rows outside the compiler's resolved
    /// scope). The credit comes through an event the bot starts (EventTrigger/EventTriggerId), holds through
    /// (EventHoldMs, 0 = not known) until EventEnd, then acts on (BotQuestMgr::DoScriptedEvent).
    BotGuideEventTrigger EventTrigger = BotGuideEventTrigger::None;
    uint32 EventTriggerId = 0;
    uint32 EventHoldMs = 0;
    std::string EventHoldSrc;
    BotGuideEventEnd EventEnd = BotGuideEventEnd::None;
    std::string EventRef;
    bool HasScriptedEvent() const { return EventTrigger != BotGuideEventTrigger::None && EventTriggerId != 0; }
    bool HasFuture = false;                             // a `future` condition row: the quest need not be in the log
    bool AreaQuest = false;                             // the quest starts by entering its area (`areatrigger_task_quest`)
    /// An `accept` row that is one alternative of its Zygor step's `|or` accept group
    /// (`bot_guide_step.accept_or`); OrQuests are the group's other quests (filled at route load).
    bool AcceptOr = false;
    std::vector<uint32> OrQuests;
    bool HasOnly = false;                               // at least one `only` row
    /// Item ids of the later rows of the same Zygor step (filled at route load for a `click` row): the items the step goes
    /// on to collect or use.
    std::vector<uint32> LaterItemIds;
    std::vector<BotGuideStepCondition> Conditions;
    uint32 Order = 0;                                   // guide step_order (the "step" group)
    BotGuideAction Action = BotGuideAction::None;
    uint32 QuestId = 0;                                 // 0 = none
    int32 ObjectiveIndex = -1;                          // guide `|q q/n` / `.complete q,n`
    uint32 NpcId = 0;                                   // creature entry (Zygor)
    std::string NpcName;
    uint32 ItemId = 0;                                  // item a `use` step names (0 = none)
    uint32 SpellId = 0;                                 // spell a `cast` step names (0 = none)
    /// Zygor's leading `collect|loot|buy N` count (`bot_guide_step.item_count`; 0 = none, which counts as 1).
    uint32 ItemCount = 0;
    /// Zygor's `|petaction N` - the 1-based pet-bar slot of the unit the bot possesses (0 = none).
    uint32 PetAction = 0;
    /// Zygor's `|gossip <GossipOptionID>` on the step (`Select _"I'm ready."_ |gossip 122851`): the offered
    /// gossip option the bot picks at the step's NPC or object before its SmartAI match (0 = none).
    int32 GossipOptionId = 0;
    /// Zygor's `Select _"<text>"_` on the step (`bot_guide_step.gossip_option_text`): the offered gossip option
    /// whose OptionText equals it is picked when none carries GossipOptionId (empty = none).
    std::string GossipOptionText;
    uint32 DingLevel = 0;                               // `ding` step's level gate
    /// A *bound* row - one action line of a Zygor step bound to the step's `|q` objective
    /// (`bot_guide_step.bound`). It is done only when its complete condition holds (or its quest is
    /// finished), and the bound rows of one step (same Order, consecutive) loop until then.
    bool Bound = false;
    /// A bound kill row whose own ITEM objective is looted only from spawned gameobjects, with a click or collect row of
    /// the same objective in its Zygor step: the kill gives nothing, so the row is done from the start (IsBoundStepDone).
    bool KillGivesNoItem = false;
    bool KillRowBeside = false;   // a bound row whose step also has a kill row for the same objective: they share one budget
    bool HasComplete = false;                           // at least one `complete` condition row
    /// The spawntimesecs of the bound action's target (`bot_guide_step.respawn_s`, 0 = none/unknown),
    /// or the longer respawn its own SmartAI gives it when it despawns it:
    /// a bound row with no living target waits up to 1.5x this for a respawn.
    uint32 RespawnS = 0;
    uint32 LoneRespawnS = 0;        // Kill row whose creatures have one or two spawns: the respawn of the slowest one
    /// The gameobject a `click` step clicks (`click Kurzen Cage##4154` -> 204828),
    /// from the same-named column. Zygor's own `##<id>` is resolved against
    /// `gameobject_template` by the compiler (it may be a Cata-era id the world no
    /// longer has), and the controller checks the entry again before walking
    /// anywhere, so a stale row is skipped with a reason instead of stalling.
    uint32 GameObjectId = 0;                            // gameobject a `click` step uses (0 = none)
    /// Every `##id` of a Zygor target line that names several (`bot_guide_step.npc_ids`):
    /// creature ids on a kill/talk row, gameobject ids on a click row. Empty = the line names one id, which is
    /// NpcId / GameObjectId alone; when filled, its first id is that same NpcId / GameObjectId.
    std::vector<uint32> TargetIds;
    /// The creature entries this step names: TargetIds, else NpcId (empty when it names none).
    std::vector<uint32> NpcEntries() const
    {
        if (!TargetIds.empty() && Action != BotGuideAction::Click)
            return TargetIds;
        return NpcId ? std::vector<uint32>{ NpcId } : std::vector<uint32>{};
    }
    /// The gameobject entries a click step names: TargetIds on a click row, else GameObjectId.
    std::vector<uint32> GameObjectEntries() const
    {
        if (!TargetIds.empty() && Action == BotGuideAction::Click)
            return TargetIds;
        return GameObjectId ? std::vector<uint32>{ GameObjectId } : std::vector<uint32>{};
    }
    /// Zygor's `|noway`: the step must not be walked - the guide expects a flight
    /// path, a portal or a boat to cover it. The hop's destination is the
    /// coordinate of the following step (`ResolveTravelTarget`), because the
    /// hop's own coordinate is what it starts from
    /// (`Fly to Goldshire |goto Stormwind 70.9,72.5 > 30`).
    bool NoWalk = false;
    /// Zygor's `|invehicle`: the guide expects a vehicle or a
    /// client scene to carry the bot (`Begin the Mind Vision |invehicle`,
    /// `Begin Flying to Suramar |invehicle`). The framework drives no vehicle and
    /// runs no scene, so the controller *skips* such a step instead of walking to
    /// its point - a leg the guide meant to be ridden is not a leg to walk, and
    /// walking it spent a whole travel budget on a target the bot never had to
    /// reach.
    bool InVehicle = false;
    /// Zygor's `|walk` (`bot_guide_step.force_walk`): the step's point is reached on foot - an arrival on
    /// the ground at the point, never from the air, never skipped by a lookahead or skip-if-done ('Enter the tower
    /// |walk'). A bot resumed or staged onto a later row inside the building it leads into walks through it first.
    bool ForceWalk = false;
    /// Zygor's resolved UiMap of the step's coordinate (`bot_guide_step.loc_uimap`, 0 = none),
    /// `|notravel` (the guide does not want a trip to this step) and `|travelcfg` as sorted
    /// `field=0|1` pairs. carried for BotRouter; the step planner ignores them.
    uint32 LocUiMap = 0;
    bool NoTravel = false;
    std::string TravelCfg;
    BotGuideCoordFrame CoordFrame = BotGuideCoordFrame::None;
    uint32 UiMapId = 0;
    std::string ZoneName;
    float X = 0.0f;
    float Y = 0.0f;
    /// The level the step's content starts at / ends at, from the client's
    /// `ContentTuning` DB2: the tuning of the step's quest
    /// (`quest_template.ContentTuningID`) or, for a kill/collect step without a
    /// quest of its own, of its creature target
    /// (`creature_template_difficulty.ContentTuningID`). 0 = not resolvable (no
    /// tuning id, no `ContentTuning` row, or a level-less row) - such a step is
    /// treated exactly as it was before the content level existed.
    uint16 ContentMinLevel = 0;
    uint16 ContentMaxLevel = 0;

    /// The *dungeon* half. A leveling step
    /// carries none of it: `InstanceMap` is 0 and `WorldX/WorldY` are unused.
    ///
    /// The instance map the step belongs to (90 for Gnomeregan), and Zygor's floor
    /// index inside it (`|goto Gnomeregan/3` is floor 3 - the floors are separate
    /// client maps over the one instance map, which is why the compiler keeps the
    /// index).
    uint32 InstanceMap = 0;
    int32 Floor = -1;
    /// The `|goto` percentage already converted to *world* coordinates on
    /// `InstanceMap` by the compiler (from the client's `UiMapAssignment` rects,
    /// through dev-tools/wowdb2): the run walks here directly, with no coordinate
    /// math at runtime and no dependency on the bot's zone resolving.
    bool HasWorldCoordinate = false;
    float WorldX = 0.0f;
    float WorldY = 0.0f;
    /// The height the compiler proved for the point from the target's spawn, the quest data or the navmesh.
    std::optional<float> WorldZ;
    /// The arrival tolerance Zygor writes after the coordinate
    /// (`|goto Gnomeregan/1 72.60,69.50 < 8`); 0 = the guide names none.
    float ArriveRadius = 0.0f;
    /// A `Tip` step's role set, comma-separated from the guide's own vocabulary:
    /// `TANK`, `HEALER`, `DAMAGE` (Zygor's `DPS`), `EVERYONE` - or empty for a
    /// general tip.
    std::string Role;
    /// A `Tip` step's text, verbatim from the guide.
    std::string Tip;
    /// The scenario outcome the guide names for this step's completion
    /// (`|scenariogoal 24958` / `|scenariostage 1`), 0 = none.
    uint32 OutcomeId = 0;
    /// The guide's own words on this step, directives stripped by the compiler
    /// (`Press _I_ and queue for The Stockade`, `kill Randolph Moloch`, a tactic
    /// line's `|tip` text). What the run's chat voice echoes to the party
    /// (`Bot.Dungeon.GuideChat`): the bot tank narrates the step, and a role
    /// holder says its own tactic line. Empty for a leveling step.
    std::string GuideText;

    /// True only for a step the compiler located: a walkable world coordinate with a loc_source that
    /// names a place. A 'stand' / unresolved / NULL step is acted on where the bot stands.
    bool HasCoordinate() const
    {
        if (!HasWorldCoordinate)
            return false;
        switch (LocSource)
        {
            case BotGuideLocSource::Zone: case BotGuideLocSource::Manual: case BotGuideLocSource::Inherited:
            case BotGuideLocSource::Npc: case BotGuideLocSource::Poi:
                return true;
            default:
                return false;
        }
    }
};

/// One waypoint of the *instance route* layer: a row of
/// `characters.bot_instance_route`, the authored skeleton a dungeon run follows
/// when the compiled guide has no actionable order left, or the map has no
/// compiled guide at all. `world_z` is the floor the point lies on
/// (NULL = unknown: the row is judged in 2D and walked to the terrain's top).
struct BotInstanceRoutePoint
{
    uint32 Ordinal = 0;          // order along the route, 0-based
    float WorldX = 0.0f;         // world x on the instance map
    float WorldY = 0.0f;         // world y on the instance map
    float WorldZ = 0.0f;         // the floor the point lies on (HasZ)
    bool HasZ = false;           // false: world_z is NULL
    float ArriveRadius = 6.0f;   // how close counts as arrived
    std::string Label;           // the boss/step name the point came from
    std::string Source;          // compiled | boss | entrance
};

/// One row of `characters.bot_guide_step_point`: another place a bound row's targets stand
/// (the compiler's Zygor "find more around" points, else its spawn-cluster centroids).
struct BotGuideHuntPoint
{
    uint32 Idx = 0;              // order within the step's points
    uint32 MapId = 0;
    float X = 0.0f;
    float Y = 0.0f;
    float Z = 0.0f;
    bool HasZ = false;           // false: the ground height at (X, Y), taken at use time
    bool Spawns = false;         // source 'spawns' (else 'zygor')
};

/// One row of `characters.bot_guide_step_path` - a Zygor `path` waypoint of a dungeon step, walked in idx
/// order before the step's own point.
struct BotGuidePathRow
{
    uint32 Idx = 0;
    uint32 MapId = 0;
    float X = 0.0f;
    float Y = 0.0f;
    uint32 LocUiMap = 0;         // 0 = NULL
};

/// One floor at a step point's (x, y): its height and the UiMap the client maps it to (0 = none).
struct BotGuideFloorProbe { float Z = 0.0f; uint32 UiMap = 0; bool Terrain = false; bool Indoor = false; };

/// One row of `characters.bot_guide_step_jump` - a Zygor `|next "<label>"` / `|next "<guide>"` of a step.
struct BotGuideStepJump
{
    static constexpr uint32 END_ORDER = 65535;          // target_order: past the guide's last step
    uint32 Ord = 0;
    bool OnComplete = false;     // fires when the step completes; else checked on entry and every skip pass
    uint32 CondId = 0;           // bot_condition id (owner guide); 0 = unconditional
    std::vector<BotGuideStepCondition> Cond;    // its rows (alts ORed, rows of an alt ANDed)
    bool HasTargetOrder = false;
    uint32 TargetOrder = 0;      // a step_order of the same guide
    std::string TargetGuide;     // another guide's key (when !HasTargetOrder)
    std::string Label;           // the label / key the Zygor line names
};

/// A route selected from `characters.bot_guide_map` plus the steps of the
/// referenced `bot_guide_step` guide.
struct BotGuideRoute
{
    std::string Source;      // bot_guide_step.source: "zygor" | "rxp"
    std::string Key;         // guide key, e.g. "Leveling Guides\\Starter Guides\\Human Starter"
    uint8 Race = 0;          // 0 = any
    uint8 Class = 0;         // 0 = any
    /// 0 = any, 1 = Alliance, 2 = Horde. The compiled guides carry the faction in
    /// their steps (`bot_guide_step.faction`); the selection rows derived from them
    /// use it instead of expanding the guide into one row per race.
    uint8 Faction = 0;
    uint16 MinLevel = 0;     // 0 = any
    uint16 MaxLevel = 0;     // 0 = any
    /// The map the guide's content lives on, derived from the zone coordinates
    /// of its steps (the most frequent one wins, so a capital-city leg does not
    /// decide it). `MAP_UNKNOWN` when it cannot be resolved. A bot can only walk a
    /// guide whose map is the one it is standing on unless a travel mode crosses
    /// (the route travel: portal/boat), so a cross-map guide is a trip, not a
    /// walk. Note the sentinel: **map 0 is the Eastern Kingdoms**, so 0 must not
    /// double as "unknown" - that read every EK guide as unresolved.
    static constexpr uint32 MAP_UNKNOWN = UINT32_MAX;
    uint32 MapId = MAP_UNKNOWN;
    /// The map of the guide's first located step (`HasCoordinate() && HasMapId`, the
    /// faction's own steps): where a bot entering the guide starts walking. A guide
    /// can open on one map and spend most of its steps on another (a capital-city
    /// lead-in to a new continent), so a chain successor is judged by this map, not
    /// by `MapId`. `MAP_UNKNOWN` when no step is located.
    uint32 StartMapId = MAP_UNKNOWN;
    /// The level the guide's content starts at / ends at: the min/max over the
    /// steps' own `ContentMin/MaxLevel`, with the steps whose content level did
    /// not resolve skipped. 0 = no step of this guide had a resolvable content
    /// level (the guide is then treated exactly as before this existed).
    uint16 ContentMinLevel = 0;
    uint16 ContentMaxLevel = 0;
    std::vector<BotGuideStep> Steps;
    /// Zygor step_order -> its jumps, in `ord` order (`bot_guide_step_jump`).
    std::map<uint32, std::vector<BotGuideStepJump>> Jumps;
    /// Zygor step_order -> its `path` waypoints (`bot_guide_step_path`), in idx order,
    /// each a located `goto` row of its own (InstanceMap/MapId the waypoint's map, LocUiMap its floor's UiMap) so its
    /// floor is resolved the way a step point's is. The rows' addresses are stable for the route's lifetime.
    std::map<uint32, std::vector<BotGuideStep>> Paths;

    std::vector<BotGuideStep> const* PathAt(uint32 order) const
    {
        auto itr = Paths.find(order);
        return itr == Paths.end() || itr->second.empty() ? nullptr : &itr->second;
    }

    std::vector<BotGuideStepJump> const* JumpsAt(uint32 order) const
    {
        auto itr = Jumps.find(order);
        return itr == Jumps.end() ? nullptr : &itr->second;
    }

    /// The row index of the first row of Zygor step \a order, or of the first step after it (Steps.size()
    /// when none follows).
    uint32 IndexOfOrder(uint32 order) const
    {
        uint32 i = 0;
        while (i < Steps.size() && Steps[i].Order < order)
            ++i;
        return i;
    }

    /// Whether this guide's content is open to a bot of \a level. Only a
    /// *known* content level that starts above the bot is a mismatch; a guide
    /// whose content level could not be resolved is "as today" and fits.
    bool ContentFitsLevel(uint16 level) const { return ContentMinLevel == 0 || level >= ContentMinLevel; }

    /// The same test for the part of the guide a bot at \a fromStep would walk
    /// next: the first step at or after \a fromStep that carries a resolvable
    /// content level. 0 steps resolve, or the cursor is past the end, means a
    /// fit. This is what defers a guide already in progress whose *next* steps
    /// are above the bot rather than walking into them.
    bool NextStepsFitLevel(uint32 fromStep, uint16 level) const
    {
        uint16 const next = NextStepContentMinLevel(fromStep);
        return !next || level >= next;
    }

    /// The content level of the first step at or after \a fromStep that carries
    /// one (0 = none resolves, i.e. the rest of the guide has no opinion).
    uint16 NextStepContentMinLevel(uint32 fromStep) const
    {
        for (uint32 i = fromStep; i < Steps.size(); ++i)
            if (Steps[i].ContentMinLevel)
                return Steps[i].ContentMinLevel;

        return 0;
    }

    /// The level the guide opens at: the lowest content level of its first three accept rows that carry one (0 = none).
    /// A guide whose later rows are open to the bot while these are not starts with accepts the bot is refused.
    uint16 OpeningMinLevel() const
    {
        uint16 lowest = 0;
        uint32 accepts = 0;
        for (BotGuideStep const& step : Steps)
        {
            if (step.Action != BotGuideAction::Accept || !step.ContentMinLevel)
                continue;
            lowest = lowest ? std::min(lowest, step.ContentMinLevel) : step.ContentMinLevel;
            if (++accepts == 3)
                break;
        }
        return lowest;
    }

    bool OpeningFitsLevel(uint16 level) const { return level >= OpeningMinLevel(); }
};

/// Mirrors the `bot_guide_map.kind` ENUM. `Zone` is a levelling guide;
/// values are the ENUM's 1-based index (`CAST(kind AS UNSIGNED)`); every other kind is a max-level guide, only ever handed to a max-level bot.
enum class BotGuideKind : uint8
{
    Zone        = 1,
    Side        = 2,
    Daily       = 3,
    Reputation  = 4,
    Profession  = 5,
    PetsMount   = 6,
    Achievement = 7,
    Title       = 8
};

/// A guide that can be *selected* but whose steps are not loaded yet: what a bot
/// has to match (race/class/faction/level band) and the guide the selection row
/// names. The steps cost a query and a few hundred bytes each, so loading them for
/// every candidate (hundreds of guides, 147k steps) at startup is exactly what the
/// selection table must not force; `BotGuideMgr::LoadRoute` loads the one that wins.

struct BotGuideCandidate
{
    std::string Source;      // bot_guide_map.source: "zygor" | "rxp"
    std::string Key;         // guide key, e.g. "Leveling Guides\\Classic (1-70)\\..."
    uint8 Race = 0;          // 0 = any
    uint8 Class = 0;         // 0 = any
    uint8 Faction = 0;       // 0 = any, 1 = Alliance, 2 = Horde
    uint16 MinLevel = 0;     // 0 = any
    uint16 MaxLevel = 0;     // 0 = any
    BotGuideKind Kind = BotGuideKind::Zone; // bot_guide_map.kind: anything but Zone is never for a levelling bot
};

/// Loads the compiled guide routes (M2) and resolves their data against the
/// live server: which guide a bot should follow, where its zone coordinates are
/// in the world, and which creature gives/ends a quest.
///
/// The compiled guides of every source (Zygor, RestedXP) are consumed; a bot is offered the selection rows of its
/// own source (`BotGuideSource`), and a route loaded by key takes the key's source. The compiled steps live in
/// `characters.bot_guide_step` (imported locally by
/// `tools/guide-compiler/import-routes.sh`); the committed, hand-maintained
/// race -> guide mapping lives in `characters.bot_guide_map`.
class TC_GAME_API BotGuideMgr
{
public:
    static BotGuideMgr* instance();

    BotGuideMgr(BotGuideMgr const&) = delete;
    BotGuideMgr(BotGuideMgr&&) = delete;
    BotGuideMgr& operator=(BotGuideMgr const&) = delete;
    BotGuideMgr& operator=(BotGuideMgr&&) = delete;

    /// Load `bot_guide_map` + the step rows of each referenced guide. Called
    /// once from BotMgr::Initialize (before any bot logs in). Idempotent.
    void Load();
    /// World thread, at startup: the spawn indexes a guide step's point is resolved with.
    static void BuildSpawnIndexes();

    /// Pick the highest-priority route whose race/class/level band matches the
    /// bot, preferring one whose content is on the map the bot is standing on
    /// (including through Zygor's `next` chain, whose successors are loaded on
    /// demand). Returns nullptr if no route is configured for it.
    ///
    /// A candidate whose *content* starts above the bot's level (the client's
    /// `ContentTuning` band of its quests / kill targets) never wins, even when
    /// Zygor's own guide-level label admits the bot: the label is per guide and
    /// wide (`Stormsong Valley (10-70)` is content level 30..60), so selection
    /// has to read the content's real level, not the guide's. A guide whose
    /// content level cannot be resolved is treated exactly as before.
    ///
    /// A candidate whose opening accept is blocked by a prerequisite the bot lacks
    /// and the guide does not contain (`OpeningPrerequisiteBlock`) is refused in
    /// every pass: the bot would fail `prereq_missing` on its first step. Death
    /// avoidance is per bot: the caller passes the routes this bot keeps dying in
    /// (`BotQuestMgr::DeadlyRoutes`) in \a exclude.
    ///
    /// A `side` candidate (`bot_guide_map.kind`: a daily, blueprint, glyph,
    /// tutorial or `(Story Only)` guide) is never a candidate for a bot below the
    /// maximum player level, in either pass: it is not a fallback, so a levelling
    /// bot that matches no zone guide gets nullptr (logged, and it parks) rather
    /// than a guide it would finish and stand still after. A max-level bot is
    /// unchanged. A persisted cursor on such a guide (a chain, a step jump, a GM stage) is kept by
    /// `ResumeRouteCursor`: the refusal is the selection's only.
    ///
    /// A max-level bot tries `zone` first, then the max-level kinds
    /// (daily, reputation, side, profession, petsmount, achievement, title),
    /// one kind at a time; an empty kind is skipped with a log line. With every kind empty the
    /// bot is handed to raiding (`HandOffToRaiding`) and no guide is returned.
    ///
    /// A guide whose quests are mostly dead (`DeadShareOf` >= `DEAD_SHARE_THRESHOLD`) is refused in
    /// every selection path. `SelectRoute` runs with that refusal on; when it finds nothing and at least one
    /// guide was refused for it, it runs once more with the refusal off (today's order) and logs
    /// `Guide.selection.selected via=dead_share_exempt`.
    ///
    /// A bot that can enter a Chromie Time timeline and holds none is handed the Chromie Time guide first
    /// (`SelectChromieTimeChoice`).
    BotGuideRoute const* SelectRoute(Player* bot, std::vector<std::string> const* exclude = nullptr);

    /// The guide a bot picks its Chromie Time timeline in: Zygor's 'Starter Guides\Chromie Time', which walks it to
    /// Chromie (167032) in its faction's capital, selects "Select a timeline" and dispatches on the timeline it chose.
    static constexpr char const* CHROMIE_TIME_GUIDE_KEY = "Leveling Guides\\Starter Guides\\Chromie Time";

    /// The Chromie Time guide (its faction's route) for a bot whose level is in [Player::ChromieTimeMinLevel,
    /// Player::ChromieTimeMaxEntryLevel), that holds no timeline, while `Bot.ChromieTime.Expansion` names one; nullptr
    /// otherwise, or when \a exclude holds the guide. Logs `Guide.selection.selected via=chromie_time_choice` with
    /// \a from (the selection path asking).
    BotGuideRoute const* SelectChromieTimeChoice(Player* bot, std::vector<std::string> const* exclude, char const* from);
    /// On a map no loaded travel edge leaves, the bot's class guide that starts on that map and is refused
    /// only for the bot's level above its band maximum (`via=exitless_map_class_guide`); nullptr on a map with an exit.
    BotGuideRoute const* SelectExitlessMapClassGuide(Player* bot, std::vector<std::string> const* exclude);

    /// `SelectRoute` with the dead-share refusal on and no exemption: nullptr when every open guide is dead.
    /// The chain successor and the cursor resume ask it whether a non-dead alternative exists.
    BotGuideRoute const* SelectRouteStrict(Player* bot, std::vector<std::string> const* exclude = nullptr);

    /// True when \a key's dead quests / distinct quests >= `DEAD_SHARE_THRESHOLD`.
    /// \a quests / \a dead receive the counts (0 for a guide with no quest steps).
    bool IsGuideDead(std::string const& key, uint32* quests = nullptr, uint32* dead = nullptr) const;
    static constexpr double DEAD_SHARE_THRESHOLD = 0.85;

    /// A trip to `mapId` failed for this bot (the planner/estimate said a mode
    /// exists, execution proved none completes it - e.g. a portal edge whose object is not
    /// spawned). `SelectRoute` stops offering that map's guides to the bot as off-map
    /// fallbacks until `ClearRefusedMaps` (logout), so one refusal costs one reselect, not
    /// one per guide on that continent.
    void NoteTravelRefused(ObjectGuid guid, uint32 mapId);
    void ClearRefusedMaps(ObjectGuid guid);
    /// The bot's entry in BotMgr::LogoutBot's teardown list: its refused maps (`ClearRefusedMaps`)
    /// and its UI-map floor choices (`_floorCache`, `_floorDiagAt`, keyed by (bot, step)).
    void StopBot(ObjectGuid guid);
    /// The bot stands at the step's (x, y) and no walk brings it closer to the height resolved there: ResolveCoordinate
    /// answers the bot's own height for the step from now on. False when (x, y) is not the step's point.
    bool SettleStepPoint(Player* bot, BotGuideStep const& step, float x, float y);
    /// How many teardown-tagged members still hold \a guid; \a kept receives the kept-tagged ones (none).
    std::size_t CountBotState(ObjectGuid guid, std::size_t& kept) const;

    /// The level the guide's content starts at, from the index built at Load
    /// (the `ContentTuning` band of each of its steps' quests / kill targets).
    /// 0 = the guide has no resolvable content level, or is not imported.
    uint16 GetGuideContentMinLevel(std::string const& key) const;

    /// The class \a key belongs to, 0 = any class. Built at Load from
    /// `bot_guide_class`.
    uint8 GuideClass(std::string const& key) const;

    /// Whether \a key is a guide a bot of \a botClass / \a botLevel may walk, with
    /// the reason it may not copied into \a reason for the caller's log line.
    ///
    /// Two facts decide it, and both are the guide's own: the class it belongs to
    /// (`bot_guide_class`, derived from the guide's class marker) and the level
    /// band it is for (`bot_guide_map`: Zygor's `(<min>-<max>)` label, else the
    /// band its steps carry). `0` on either means "any" and admits every bot - a
    /// guide with no class marker is *not* a class guide, which matters because
    /// the compiled data carries no class field at all and a key that merely
    /// mentions a class (`Mage Tower`, `The Warlock`) must stay open to everyone.
    ///
    /// Every site that hands a route to a bot consults it: a fresh selection
    /// already matches the selection row itself (`CandidateMatchesBot`), and the
    /// two sites that load a route *by key* - a chain successor (Zygor's `next`,
    /// `FindChainedRouteOnMap` / `GetNextRoute`) and a persisted cursor
    /// (`BotQuestMgr::ResumeRouteCursor`, which does not trust the stored key for
    /// its own sake) - ask here.
    /// \a aboveBandOnly (when given) is set true when the only refusal is the bot's level above the guide's band
    /// maximum (the class fits, the level is not below the minimum), and \a bandMax receives that maximum: the resume
    /// check keeps such a cursor on a map the bot cannot leave.
    bool GuideFitsBot(std::string const& key, uint8 botClass, uint16 botLevel, std::string* reason = nullptr,
        bool* aboveBandOnly = nullptr, uint16* bandMax = nullptr) const;

    /// True when \a level is inside the level band \a minLevel - \a maxLevel (`bot_guide_map`; `0` on either side
    /// is open). A maximum on an expansion boundary (`IsExpansionBoundaryLevel`: `70-80` is The War Within, `10-70`
    /// the legacy content) is exclusive: it is the level the next expansion's band starts at, so a bot that reached it
    /// is outlevelled and belongs to the next band. Every other maximum is inclusive: a starter guide (`1-10`,
    /// `10-11`, `70-76`) carries its breadcrumbs into the next zone and is finished at its maximum. A single-level
    /// band (`min == max`) is inclusive. Every band check (`CandidateMatchesBot`, `GuideFitsBot`) uses it.
    static bool LevelInBand(uint16 level, uint16 minLevel, uint16 maxLevel);
    /// True when \a level is the maximum level of an expansion (`GetMaxLevelForExpansion`) below the server's
    /// maximum player level (`CONFIG_MAX_PLAYER_LEVEL`).
    static bool IsExpansionBoundaryLevel(uint16 level);

    /// False when the guide has a compiled `condition_valid` (`bot_guide_valid`) the bot fails (a
    /// `chromie_time` or unparsed row counts as true). \a why receives the failing row text. Every path that hands
    /// a bot a guide asks; a guide with no row is valid.
    bool GuideValidForBot(Player* bot, std::string const& key, std::string* why = nullptr) const;
    /// GuideValidForBot, and on false logs `Bot '<name>' skips guide '<key>': condition_valid false (<row>)`.
    bool GuideValidOrLog(Player* bot, std::string const& key) const;

    /// Resolve one step's content level: the `ContentTuning` band of \a questId
    /// when it has one, else of \a npcId's default creature difficulty. Returns
    /// false when neither resolves to a level-bearing band (no tuning id, no
    /// `ContentTuning` row, or a row without a level band).
    static bool ResolveStepContentLevels(uint32 questId, uint32 npcId, uint16& minLevel, uint16& maxLevel);

    /// The level the core resolves a *target creature* to for \a bot - the
    /// number the bot's combat, aggro and XP actually use, so the number a
    /// "do not walk into this" guard has to compare against the bot's own level
    ///.
    ///
    /// It is the creature's content band, **redirected by \a bot's own
    /// `CtrOptions` flags** the way `Creature::GetViewerScalingLevels` redirects
    /// a spawn's tuning, clamped into the bot's effective level
    /// (`RoundToInterval`, the same clamp `Creature::GetLevelForTarget` applies
    /// to a scalable spawn). A band that *starts* above the bot resolves to its
    /// floor - that is the "content is above me" answer.
    ///
    /// Deliberately **not** the spawn's own level: `Creature::SelectLevel` sets
    /// a scalable creature's level to its band's *max* (`ScalingLevelMax`), so
    /// every creature of a 10..30 zone is created at level 30 and a 15-level bot
    /// would read every target in the zone as "far above me" while the core
    /// scales every one of them to level 15. 0 = not resolvable (no creature
    /// template, no tuning id, or a level-less/absent `ContentTuning` row) - the
    /// caller then behaves exactly as before the guard existed.
    static uint16 ResolveTargetLevelFor(Player* bot, uint32 creatureEntry);

    /// Resolve a step's compiled world coordinate (world_x/world_y) on the bot's current map;
    /// the height is sampled from the terrain. Returns false when the coordinate cannot be resolved.
    /// \a ruleOut, when given, is the floor rule that chose z (`single`, `walkable`, `fallback-ground`, `snap`, ...).
    /// \a floorCreatureOut, when given, is the entry of the creature whose spawn lent z under `step-creature`, else 0.
    bool ResolveCoordinate(Player* bot, BotGuideStep const& step, float& x, float& y, float& z, char const** ruleOut = nullptr,
        uint32* floorCreatureOut = nullptr) const;
    /// How far (2D) from a step's point the step's creature can spawn and still name the point's floor.
    static constexpr float STEP_CREATURE_YD = 80.0f;
    /// The floor at (\a x, \a y) over the full height range (every floor ProbeFloors finds; of them the ones
    /// with a navmesh polygon when any has one) nearest \a refZ. False when no floor is found.
    bool NearestFloorAt(Player* bot, float x, float y, float refZ, float& z) const;
    /// The height of the creature spawn of \a mapId nearest (\a x, \a y) within \a reach yd. False when there is none.
    static bool NearestSpawnHeight(uint32 mapId, float x, float y, float reach, float& z);
    /// A dungeon step's floor when ResolveCoordinate's floor rules leave it on the terrain's top (`ground`):
    /// NearestFloorAt the step's named target spawn (FindTargetSnap, \a ruleOut `any-target`), else the bot
    /// (`any-bot`). False when no floor is found.
    bool ResolveDungeonFloor(Player* bot, BotGuideStep const& step, float& z, char const** ruleOut) const;
    /// The spawn of the step's named target within Bot.Questing.TargetSnapYd of its point; \a floorOnly widens the
    /// search to TARGET_FLOOR_YD, for a caller that takes only the spawn's floor.
    bool FindTargetSnap(uint32 mapId, BotGuideStep const& step, float& x, float& y, float& z, bool floorOnly = false) const;
    /// Of several floors at (x, y) in the step's UiMap, the one the navmesh walks the bot to.
    /// Chosen by the walk from the ground under the bot over the floors with a navmesh polygon; with no walk to any,
    /// the nearest floor whose navmesh a flight reaches from open sky (BotTravelMgr::CutBackToOpenSky). \a how is the
    /// rule taken (`walk`, `walk-offmesh`, `fallback-target`, `fallback-ground`, `fallback-bot`; a `-sky` suffix when a
    /// nearer floor cut off from open sky was passed over; `target-mesh` when only the floors of TargetMeshFloors were weighed).
    float ResolveWalkableFloor(Player* bot, BotGuideStep const& step, float x, float y, std::vector<float> const& floors,
        char const** how = nullptr) const;
    /// The floors of \a floors that lie on the navmesh piece of the step's named creature or gameobject, when another of them does not and
    /// a flight or a walk from open sky enters that piece; else empty (no choice).
    std::vector<float> TargetMeshFloors(Player* bot, BotGuideStep const& step, float x, float y, std::vector<float> const& floors) const;
    /// An `objective` step takes the floor of its quest objective's target spawn, when one of \a floors is.
    /// So does a step that names its target (accept, turnin, talk, kill).
    bool PreferTargetFloor(Player* bot, BotGuideStep const& step, std::vector<float> const& floors, float& z) const;
    /// A `use` or `kill` step whose creature hovers takes the highest of \a floors under that creature: the creature's own
    /// height is on none of them, and the floor nearest the bot is the ground when the bot stands under a platform.
    bool PreferHoverFloor(Player* bot, BotGuideStep const& step, std::vector<float> const& floors, float& z) const;
    /// An `objective` step takes the floor of \a floors that lies inside a scripted or quest-bound
    /// AreaTrigger.db2 trigger on the bot's map at the step's (x, y), when those floors are one level; false otherwise.
    bool PreferAreaTriggerFloor(Player* bot, BotGuideStep const& step, float x, float y, std::vector<float> const& floors, float& z) const;
    /// A step at the spot of a spawned gameobject whose use casts the kill credit of an open objective stands on that
    /// object's floor.
    bool PreferCreditObjectFloor(Player* bot, BotGuideStep const& step, float& x, float& y, float& z) const;
    /// A step acting at a place whose open objective is credited by entering a spawned areatrigger (a MONSTER objective
    /// the trigger's SmartAI kill-credits, or an AREA_TRIGGER_ENTER objective naming the trigger's entry), or a kill step
    /// whose own objective is sequenced behind such an open objective: the nearest such trigger covering the step's
    /// point, its centre on the floor nearest its height; false when none covers it. `spawnOut` receives the spawn.
    bool PreferCreditAreaTrigger(Player* bot, BotGuideStep const& step, float& x, float& y, float& z,
        AreaTriggerSpawn const** spawnOut = nullptr) const;
    /// The spawn PreferCreditAreaTrigger stands the step in, without the floor probe; nullptr when none.
    AreaTriggerSpawn const* FindCreditAreaTrigger(Player* bot, BotGuideStep const& step) const;
    /// A step naming creatures (talk, accept, turnin, kill) whose point has several floors: the floor nearest the
    /// height of the step's creature spawned near the point, else of a creature spawned at the point; the spawn's own
    /// position when it is the step's creature within interact reach of the point. False when no such spawn names a floor.
    bool PreferStepCreatureFloor(Player* bot, BotGuideStep const& step, float& x, float& y, float& z, uint32* floorCreatureOut) const;
    /// Diagnostic: the floors at a step point, their UiMap and path, and the z chosen (rate-limited per bot+step).
    void LogFloorChoice(Player* bot, BotGuideStep const& step, float x, float y, std::vector<BotGuideFloorProbe> const& all,
        char const* rule, float chosenZ) const;

    /// Creature entry that starts / ends the quest (from ObjectMgr's loaded
    /// `creature_queststarter` / `creature_questender` relations). A quest can have
    /// several starter entries (one per city board, a phased copy of an NPC);
    /// `GetQuestStarter` is the lowest of them and `GetQuestStarters` is all of
    /// them - the accept step searches every entry, since the lowest can be an
    /// unspawned one.
    uint32 GetQuestStarter(uint32 questId) const;
    std::vector<uint32> const& GetQuestStarters(uint32 questId) const;
    uint32 GetQuestEnder(uint32 questId) const;

    /// Gameobject entry that starts / ends the quest (reverse of
    /// `gameobject_queststarter` / `gameobject_questender`). A quest a creature
    /// cannot give - a wanted poster, a corpse - has only one of these, and the
    /// controller accepts from and turns in to it exactly as it does a creature:
    /// a gameobject guid is a first-class quest source in the core
    /// (`WorldSession::HandleQuestgiverAcceptQuestOpcode` resolves it through
    /// `TYPEMASK_GAMEOBJECT` and `GameObject::hasQuest`). 840 quests in this
    /// world DB have no creature starter at all and 980 no creature ender, so
    /// without these a whole chain head is unstartable - and everything behind
    /// it records `prereq_missing`.
    uint32 GetQuestStarterGameObject(uint32 questId) const;
    std::vector<uint32> const& GetQuestStarterGameObjects(uint32 questId) const;
    uint32 GetQuestEnderGameObject(uint32 questId) const;

    /// Item entry whose `StartQuestID` is \a questId - the third kind of quest
    /// source. `Item::hasQuest` is exactly `GetTemplate()->GetStartQuest() ==
    /// questId` (`ItemTemplate::GetStartQuest()` = `ItemSparse.StartQuestID`),
    /// and `WorldSession::HandleQuestgiverAcceptQuestOpcode` resolves an item
    /// guid through `TYPEMASK_ITEM` exactly as it does a creature or gameobject
    /// guid, so an item is as much a giver as they are. Quest 26353 ("Captain
    /// Sanders' Hidden Treasure") has neither a creature nor a gameobject
    /// starter - Captain Sanders' Treasure Map (1357) is the only thing that starts it - and other accept steps
    /// with no creature and no gameobject starter are of that shape. Reverse of the item templates'
    /// `StartQuestID` (this branch has no `world.item_template`); when several
    /// items start one quest the lowest entry id wins, so it is deterministic.
    uint32 GetQuestStarterItem(uint32 questId) const;

    /// True when an `AdventureMapPOI` row starts \a questId (the Scouting Map, `CMSG_ADVENTURE_MAP_START_QUEST`).
    /// Whether the map offers it to a given player is that row's PlayerCondition. A Prey hunt quest is not one: the
    /// Hunt Table gives it.
    bool HasAdventureMapStarter(uint32 questId) const;

    /// The guide that Zygor's `next` field chains to after \a currentKey, loaded
    /// on demand from `bot_guide_next` + `bot_guide_step`. Returns nullptr when
    /// the guide has no successor (or its steps are not imported). The returned
    /// pointer is stable for the lifetime of the manager.
    ///
    /// A successor in \a exclude (the bot's own deadly routes,
    /// `BotQuestMgr::DeadlyRoutes`) or one whose opening accept is blocked
    /// (`OpeningPrerequisiteBlock`) is left for later exactly like an above-content
    /// one; \a exclude is also passed to the on-map re-selection it falls back to.
    /// \a jumpTarget (not null) is the successor a step's `|next "<guide>"` jump names; it is
    /// checked exactly like the `next` chain's successor.
    /// A bot `SelectChromieTimeChoice` hands the Chromie Time guide gets it here before any successor; with
    /// `Bot.ChromieTime.Expansion` off, a successor that is the Chromie Time guide is refused and the bot reselects.
    BotGuideRoute const* GetNextRoute(Player* bot, std::string const& currentKey,
        std::vector<std::string> const* exclude = nullptr, std::string const* jumpTarget = nullptr);

    /// The prerequisite that blocks \a route's opening for \a bot, or 0.
    /// The opening is the route's first `accept` step whose quest the bot has not
    /// rewarded, does not hold, and is not variant-excluded from (class/race); it is
    /// blocked when `BotQuestMgr::GetBlockingPrerequisite` names a quest and that
    /// quest has no step anywhere in \a route (a guide that contains its own
    /// prerequisite walks the bot through it). An incomplete quest the bot holds before that step blocks it too when
    /// its `PrevQuestID` is not rewarded and has no step in \a route. \a openingQuest receives the quest.
    static uint32 OpeningPrerequisiteBlock(Player* bot, BotGuideRoute const& route, uint32* openingQuest = nullptr);

    /// An areatrigger of template \a entry, the one an AREA_TRIGGER_ENTER objective names, is spawned somewhere or made by a spell.
    static bool EnterAreaTriggerCanAppear(uint32 entry);
    /// A spawned areatrigger whose SmartAI gives a quest's kill credit on entry.
    struct QuestCreditTrigger
    {
        ObjectGuid::LowType SpawnId = 0;
        uint32 CreditEntry = 0;
    };
    /// The triggers whose SmartAI kill credit names \a questId in its conditions (CONDITION_QUESTSTATE), by SpawnId: the
    /// order a course of rings is flown in. Read once from the world DB.
    static std::vector<QuestCreditTrigger> const& GetQuestCreditTriggers(uint32 questId);

    /// The raw `next` successor of \a currentKey, without `GetNextRoute`'s on-map
    /// preference: the cross-map travel path needs the guide the chain actually
    /// names, because it travels to that guide's continent instead of being
    /// re-routed onto the bot's own map. Returns nullptr when there is no
    /// successor or its steps are not imported.
    BotGuideRoute const* GetNextRouteRaw(std::string const& currentKey, uint8 faction = 0);
    /// The raw route a jump names (\a key), without GetNextRoute's checks; nullptr when not imported.
    BotGuideRoute const* GetJumpRouteRaw(std::string const& key, uint8 faction) { return LoadRouteByKey(key, faction); }
    /// The map \a bot starts \a route on: its first located step whose `|only if` does not exclude the bot (a guide of
    /// both factions opens with one faction's capital rows); the route's own StartMapId when every one excludes it.
    static uint32 StartMapFor(Player* bot, BotGuideRoute const& route);
    /// The Dragonflight intro a bot of the RestedXP source takes after Exile's Reach's housing skip (its Exile's Reach
    /// guides are one text for both factions and carry no per-faction successor); empty for a Zygor bot, whose guide's
    /// own successor is that intro.
    std::string HousingSkipSuccessor(Player const* bot) const;

    /// The guide source (`bot_guide_step.source`) of \a key: guide keys are disjoint across sources, so the key
    /// alone names it. "zygor" for a key no imported step carries.
    std::string const& GuideSourceOf(std::string const& key) const;

    /// The guide source \a bot is offered at selection (`Bot.Questing.GuideSource`, read at `Load`): "zygor" or
    /// "rxp"; `mixed` gives an even low guid "zygor" and an odd one "rxp", so a bot keeps its source across logins.
    std::string const& BotGuideSource(Player const* bot) const;

    /// 1 = Alliance, 2 = Horde, 0 = no bot (no faction filter). The compiled
    /// guides of one key often carry *both* factions' copies of the same zone -
    /// Zygor registers "Northern Stranglethorn (10-70)" in the Alliance and in
    /// the Horde levelling file, and each copy has its own step order. Loading a
    /// route is per faction on purpose: the two copies' rows share one
    /// `step_order` space, so an unfiltered load interleaves them and a
    /// successor's `accept` can land *before* its prerequisite's `turnin` (the
    /// live route did: "accept 188" at route step 200, "turnin 186" at 204 - and
    /// a bot that walks that order can never take 188, because the accept step
    /// of 187 it needs is already behind its cursor).
    static uint8 FactionOf(Player const* bot);

    /// Look a guide up by its key, loading it from `bot_guide_step` on demand.
    /// Used to resolve a persisted route cursor (`character_bot_route`) back to
    /// the route it names. Returns nullptr when no guide with that key exists,
    /// so the caller falls back to SelectRoute() instead of resuming into a
    /// route that has no steps.
    BotGuideRoute const* GetRouteByKey(std::string const& key, uint8 faction = 0);

    /// The *dungeon* guide of the instance map \a instanceMap - "which guide is
    /// this instance's?" - loaded on demand from `bot_dungeon_guide` (the
    /// instance-map key compiled from the guide's own `|goto` coordinates and the
    /// client's `UiMapAssignment` rows). Returns nullptr when the map has no
    /// compiled dungeon guide, which is the control case: the run falls back to
    /// the proximity pack finder. The returned pointer is stable for the lifetime
    /// of the manager.
    /// The guide's rows for \a faction (1 = Alliance, 2 = Horde) plus its `Both` rows - a dungeon guide
    /// compiles one copy per faction where the faction bodies differ - cached per (map, faction, wing); faction 0
    /// loads every row.
    /// \a raidFinderWing is the LFGDungeons id of a raid finder instance (0 for any other instance). A map with raid
    /// finder wing guides (`bot_dungeon_guide.lfg_dungeon_id` set) gives a raid finder instance only its wing's guide,
    /// and nullptr for a wing without one; every other instance of the map takes the map's own guide.
    BotGuideRoute const* GetDungeonRoute(uint32 instanceMap, uint8 faction, uint32 raidFinderWing = 0);

    /// Whether \a instanceMap has a raid finder wing guide: a raid finder instance of it is guided only once its
    /// wing is known.
    bool HasRaidFinderWingGuides(uint32 instanceMap) const { return _wingGuideMaps.count(instanceMap) != 0; }

    /// How many instance maps have a compiled dungeon guide (`.bots dungeon
    /// status` and the startup line report it).
    uint32 GetDungeonGuideCount() const { return uint32(_dungeonGuideKeys.size()); }

    /// The instance-route waypoints of \a instanceMap (`bot_instance_route`), in
    /// `ordinal` order - the authored skeleton a run follows when its compiled
    /// guide has no actionable order left. Loaded once by
    /// `Load`, all maps; a map absent here has none (the compiler has not emitted
    /// rows for it), which is the normal case, and the runtime then falls back to
    /// the map-wide nearest live spawn anchor. Returns nullptr when the map has
    /// no rows. The pointer is stable for the manager's lifetime.
    std::vector<BotInstanceRoutePoint> const* GetInstanceRoute(uint32 instanceMap) const;

    /// The hunt points of the step with this `bot_guide_step.id`, ordered by idx; nullptr when it has none.
    std::vector<BotGuideHuntPoint> const* GetHuntPoints(uint32 stepId) const;

    /// The compiler's dead-target rows (`bot_guide_step_defect`, owner `guide`) of the step with this
    /// `bot_guide_step.id` that passed the stale-row guard at `Load`; nullptr when the step has none.
    std::vector<BotGuideStepDefect> const* GetStepDefects(uint32 stepId) const;

    bool IsLoaded() const { return _loaded; }
    /// The loaded step with this `bot_guide_step.id`; when no loaded route has it, the route is
    /// loaded for the bot's faction first (the `.bots guide cond` GM command).
    BotGuideStep const* FindStepById(uint32 stepId, Player* bot);

private:
    BotGuideMgr() = default;
    ~BotGuideMgr() = default;

    /// What one `SelectRouteInternal` pass refused, for the log: without it a
    /// refusal is invisible in a run that only ever prints the winner.
    struct RouteRefusals
    {
        /// The first candidate refused because its content starts above the bot,
        /// and its content floor.
        BotGuideCandidate const* FirstContentAbove = nullptr;
        uint16 FirstContentAboveMin = 0;
        uint32 ContentAboveCount = 0;
        /// Candidates refused because their opening accept is blocked by
        /// a prerequisite the bot lacks and the guide does not contain.
        uint32 PrerequisiteCount = 0;
        std::set<std::string> PrerequisiteKeys;
        /// Guides counted in ContentAboveCount because their opening accepts are above the bot (each key once per pass).
        std::set<std::string> OpeningAboveKeys;
        /// Candidates refused because they are `side` guides and the bot is
        /// still levelling, and the first of them.
        BotGuideCandidate const* FirstSide = nullptr;
        uint32 SideCount = 0;
        /// Same-map candidates the router cannot reach from the bot, and the first.
        BotGuideCandidate const* FirstUnreachable = nullptr;
        uint32 UnreachableCount = 0;
        /// Guides refused because the bot fails their `condition_valid` (each key once per pass).
        uint32 InvalidCount = 0;
        std::set<std::string> InvalidKeys;
        /// Candidates refused because most of their quests are dead, and the first.
        BotGuideCandidate const* FirstDeadShare = nullptr;
        std::vector<std::string> DeadShareKeys;     // every refused key, in selection order (each logged once)
        uint32 DeadShareCount = 0;
    };

    /// First guide along \a key's `next` chain whose content is on \a mapId, is
    /// open to \a bot, is not in \a exclude and whose opening is not blocked by a
    /// prerequisite (`OpeningPrerequisiteBlock`), or nullptr. Loads that guide's
    /// steps (bounded by MAX_CHAIN_WALK hops).
    BotGuideRoute const* FindChainedRouteOnMap(Player* bot, std::string const& key, uint32 mapId, uint8 faction,
        std::vector<std::string> const* exclude, RouteRefusals& refusals, bool refuseDead = false);

    /// False when the guide \a key has a located start point on \a map and the router
    /// finds no route to it from \a bot; true when it does or the guide has no start point to ask about.
    /// \a memo (per selection pass) answers a repeated key without a second Reach.
    bool SameMapStartReachable(Player* bot, std::string const& key, uint32 map, std::unordered_map<std::string, bool>& memo);
    /// Does the giver of the guide's first quest stand on the transport the bot rides (\a transportMap, the map the
    /// transport's passengers spawn on)? The guide's start point is then another spawn of the giver (the NPE ship's
    /// Jaina is located at her camp ashore), which no walk from the deck reaches.
    bool OpeningGiverAboard(Player* bot, std::string const& source, std::string const& key, int32 transportMap);

    /// True (and counted/logged once in \a refusals) when \a route's
    /// opening is prerequisite-blocked for \a bot (`OpeningPrerequisiteBlock`).
    static bool OpeningRefused(Player* bot, BotGuideRoute const& route, RouteRefusals& refusals);

    /// The selection for one candidate kind; \a quiet drops the
    /// "no guide" logs (an empty max-level kind is logged by `SelectRoute`).
    /// \a refuseDead turns the dead-share refusal on; \a deadRefused (when set) is raised if it refused one.
    /// The mode is an argument, never a member: selections run from several map update threads.
    BotGuideRoute const* SelectRouteOfKind(Player* bot, BotGuideKind kind, std::vector<std::string> const* exclude, bool quiet,
        bool refuseDead = false, bool* deadRefused = nullptr);
    BotGuideRoute const* SelectRouteMode(Player* bot, std::vector<std::string> const* exclude, bool refuseDead, bool* deadRefused);

    /// The raiding kind, the last max-level kind: with `Bot.Raid.Enabled` the bot's goal becomes `Raiding`
    /// (logged once, when it changes); with the key off one `raiding_disabled` line per bot session.
    void HandOffToRaiding(Player* bot);

    /// The selection itself, for one candidate kind.
    BotGuideRoute const* SelectRouteInternal(Player* bot, BotGuideKind kind, RouteRefusals& refusals, std::vector<std::string> const* exclude = nullptr,
        bool refuseDead = false);

    /// Fill \a route with the rows of `bot_guide_step` for its source/key that
    /// \a faction can walk ('Both' rows always; \a faction 0 loads every row).
    void LoadRouteSteps(BotGuideRoute& route, uint8 faction);
    void LoadRouteJumps(BotGuideRoute& route);
    void OrderGuideChains();                        // chain order inside a band
    /// An unbound step with a quest; \a Guide points into the loader's own table.
    struct QuestStepRef { std::string_view Guide; uint32 QuestId; uint32 StepId; };
    void LoadStepDefects(std::vector<QuestStepRef> const& questSteps);     // bot_guide_step_defect (owner guide) + the stale-row guard
    /// A `quest_missing` / `no_starter` / `no_ender` row the world data this server loaded contradicts.
    bool DefectContradictedByLoadedWorld(BotGuideStepDefect const& defect) const;

    /// Load (or return the already-loaded) route for \a key and \a faction: the
    /// cache is per (key, faction), because the same key can hold both factions'
    /// copies of a zone (see `FactionOf`).
    BotGuideRoute const* LoadRoute(std::string const& source, std::string const& key, uint8 faction = 0);
    /// LoadRoute with the source resolved from the key (`GuideSourceOf`).
    BotGuideRoute const* LoadRouteByKey(std::string const& key, uint8 faction = 0) { return LoadRoute(GuideSourceOf(key), key, faction); }

    /// In the loader's order (`priority DESC, id ASC`): the most advanced band
    /// first, the hand-authored race starter guides first of all; inside a band a
    /// guide chain (`bot_guide_next`, `|next` jumps) is rewritten into story order
    /// by `OrderGuideChains`.
    std::vector<BotGuideCandidate> _guideCandidates;
    /// guide key -> the index of its selection row in `_guideCandidates` (the
    /// first row wins). A route loaded *by key* - a chain successor, a persisted
    /// cursor - is not one of the candidates, so this is how it is still asked
    /// for the band its selection row declares.
    std::map<std::string, std::size_t> _candidateByKey;
    /// guide key -> the class the guide belongs to (`bot_guide_class`), derived from the guide's own class marker. Merged into the candidate's
    /// `Class` at load, and consulted for a key no selection row covers. A key
    /// absent here has no class marker and is available to every class.
    std::map<std::string, uint8> _guideClasses;
    /// Guide key -> the `bot_condition` (owner guide) id of its `condition_valid` (`bot_guide_valid`).
    std::map<std::string, uint32> _guideValid;
    /// Refuses \a key once per \a refusals pass: logs, counts and returns true when the bot fails its validity.
    bool ValidityRefused(Player* bot, std::string const& key, RouteRefusals& refusals) const;

    // std::deque so pointers handed to BotQuestMgr stay valid when a chained
    // guide is appended at runtime.
    std::deque<BotGuideRoute> _routes;
    std::unordered_set<uint32> _areaTaskQuests;             // quests an area starts (`areatrigger_task_quest`)
    /// (source, guide key, faction) -> index into _routes (one route per (source, key, faction): the same key can carry
    /// both factions' copies of a zone). Looked up with string views, so a cache hit allocates nothing.
    struct RouteKey { std::string Source; std::string Key; uint8 Faction = 0; };
    struct RouteKeyView { std::string_view Source; std::string_view Key; uint8 Faction = 0; };
    struct RouteKeyLess
    {
        using is_transparent = void;
        static RouteKeyView View(RouteKey const& k) { return { k.Source, k.Key, k.Faction }; }
        static RouteKeyView View(RouteKeyView const& v) { return v; }
        template <class A, class B>
        bool operator()(A const& a, B const& b) const
        {
            RouteKeyView const x = View(a), y = View(b);
            return std::tie(x.Key, x.Source, x.Faction) < std::tie(y.Key, y.Source, y.Faction);
        }
    };
    std::map<RouteKey, std::size_t, RouteKeyLess> _routeIndex;
    /// guide key -> Zygor `next` guide key.
    std::map<std::string, std::string> _nextGuide;
    /// guide key -> its source (`SELECT DISTINCT source, guide FROM bot_guide_step`), loaded once by `Load`.
    std::unordered_map<std::string, std::string> _guideSource;
    /// `Bot.Questing.GuideSource`: zygor, rxp or mixed (by low guid parity).
    enum class GuideSourceMode : uint8 { Zygor, Rxp, Mixed };
    GuideSourceMode _guideSourceMode = GuideSourceMode::Zygor;
    /// Chain member key -> index into `_chainMembers` (its component), and each component's member keys.
    std::map<std::string, uint32> _chainComponent;
    std::vector<std::vector<std::string>> _chainMembers;
    /// guide key -> the map its content is on (majority of its zone coordinates),
    /// loaded for *every* guide in one aggregate query. Route selection uses it to
    /// keep a bot on the map it is standing on - including through the guide
    /// chain, whose successors are not loaded yet at selection time.
    std::map<std::string, uint32> _guideMaps;
    /// guide key -> its START map: the map_id of its first located step (lowest step_order whose
    /// loc_source names a place). Reachability at selection is judged by this, not by the majority
    /// map (a Dark Iron / Mechagnome starter guide starts on 2081 / 2268 and finishes in Stormwind).
    std::map<std::string, uint32> _guideStartMaps;
    /// The first located step's world point per guide (the router's target for "can the bot reach it").
    struct GuideStartPoint { uint32 Map = 0; float X = 0.0f, Y = 0.0f; uint32 UiMap = 0; };
    std::map<std::string, GuideStartPoint> _guideStartPoints;
    mutable std::mutex _refusedMapsMutex;
    /// The bots that logged `raiding_disabled` this session (cleared by `StopBot`).
    std::set<ObjectGuid> _raidingDisabledLogged;   // bot-state: teardown BotGuideMgr::StopBot
    mutable std::mutex _raidingDisabledMutex;
    struct SnapResult { bool Found = false; float X = 0.0f, Y = 0.0f, Z = 0.0f; };
    mutable std::mutex _snapMutex;
    mutable std::unordered_map<BotGuideStep const*, SnapResult> _snapCache;
    mutable std::unordered_map<BotGuideStep const*, SnapResult> _floorTargetCache;
    /// The spawn of PreferHoverFloor's creature nearest the step's point; Found = it hovers.
    mutable std::unordered_map<BotGuideStep const*, SnapResult> _hoverTargetCache;
    /// A creature spawn PreferStepCreatureFloor weighs for a step: \a Named when it is the step's creature, \a Yd its
    /// horizontal distance from the step's point.
    struct StepCreatureSpawn { float X = 0.0f, Y = 0.0f, Z = 0.0f, Yd = 0.0f; bool Named = false; uint8 PhaseUseFlags = 0; uint32 PhaseId = 0, PhaseGroup = 0, Entry = 0; };
    /// (step, the bot's map) -> the step's spawn list on that map; node-based so a stored list stays where it is.
    mutable std::map<std::pair<BotGuideStep const*, uint32>, std::vector<StepCreatureSpawn>> _stepCreatureCache;
    /// Whether the floor at the step's point is a scrap of navmesh no walk joins to the creature \a spawn.
    bool PointCutOffFrom(Player* bot, BotGuideStep const& step, StepCreatureSpawn const& spawn, float floor) const;
    struct PointCutOff { float SpawnX = 0.0f, SpawnY = 0.0f, Floor = 0.0f; bool CutOff = false; };
    mutable std::map<std::pair<BotGuideStep const*, uint32>, PointCutOff> _pointCutOffCache;    // guarded by _snapMutex
    /// The step's answer of TargetMeshFloors; one that is not \a Final (a search ended at its caps or at an unloaded tile) is asked again.
    struct MeshFloors { std::vector<float> Kept; uint32 AtMs = 0; bool Final = false; };
    mutable std::map<std::pair<BotGuideStep const*, uint32>, MeshFloors> _targetMeshCache;   // guarded by _floorMutex
    struct FloorChoice { float Z = 0.0f, FromX = 0.0f, FromY = 0.0f, FromZ = 0.0f; uint32 AtMs = 0; char const* How = "walk"; };
    mutable std::mutex _floorMutex;
    mutable std::map<std::pair<ObjectGuid, BotGuideStep const*>, FloorChoice> _floorCache;   // bot-state: teardown BotGuideMgr::StopBot
    std::map<std::pair<ObjectGuid, BotGuideStep const*>, float> _settledZ;   // bot-state: teardown BotGuideMgr::StopBot
    mutable std::map<std::pair<ObjectGuid, BotGuideStep const*>, uint32> _floorDiagAt;   // bot-state: teardown BotGuideMgr::StopBot
    // bot-state: teardown BotGuideMgr::ClearRefusedMaps
    std::map<ObjectGuid, std::set<uint32>> _refusedMaps;   // session-only
    /// guide key -> the level its content starts at (the min over its steps of
    /// the `ContentTuning` band min, and the max of the band max). Built in the
    /// same one-shot pass as `_guideMaps`, so selection can honour the content's
    /// real level without loading any candidate's steps. A guide absent here has
    /// no resolvable content level and is selected exactly as before.
    std::map<std::string, std::pair<uint16, uint16>> _guideContentLevels;
    /// instance map -> the (source, guide) of the dungeon guide compiled for it
    /// (`bot_dungeon_guide`). Loaded by `Load`; a map absent here has no dungeon
    /// guide and keeps the proximity-pack behaviour.
    struct DungeonGuideKey
    {
        std::string Source;
        std::string Guide;
    };
    /// (instance map, raid finder LFGDungeons id) -> the guide key; the map's own guide has wing 0.
    std::map<std::pair<uint32, uint32>, DungeonGuideKey> _dungeonGuideKeys;
    /// The instance maps with at least one raid finder wing guide.
    std::set<uint32> _wingGuideMaps;
    /// instance map -> the loaded dungeon route. A `std::deque` so the pointers
    /// handed to the dungeon runs (`BotDungeonRun::Guide`) stay valid when another map's guide is loaded.
    std::deque<BotGuideRoute> _dungeonRoutes;
    std::map<std::tuple<uint32, uint8, uint32>, std::size_t> _dungeonRouteIndex;     // (instance map, faction, wing) -> _dungeonRoutes
    /// Bot_guide_step.id -> its `path` waypoints (`bot_guide_step_path`), loaded once by `Load`.
    std::unordered_map<uint32, std::vector<BotGuidePathRow>> _stepPaths;
    /// instance map -> the authored instance-route waypoints
    /// (`bot_instance_route`). Loaded once by `Load`; a map
    /// absent here has none and the runtime falls back to the map-wide nearest
    /// live spawn anchor.
    std::map<uint32, std::vector<BotInstanceRoutePoint>> _instanceRoutes;
    /// bot_guide_step.id -> its hunt points (`bot_guide_step_point`), loaded once by `Load`.
    std::unordered_map<uint32, std::vector<BotGuideHuntPoint>> _huntPoints;
    /// bot_guide_step.id -> its accepted dead-target rows (`bot_guide_step_defect`), loaded once by `Load`.
    std::unordered_map<uint32, std::vector<BotGuideStepDefect>> _stepDefects;
    /// Guide key -> {distinct quests, dead quests}, computed once by `LoadStepDefects` (read-only afterwards).
    std::unordered_map<std::string, std::pair<uint32, uint32>> _guideDeadShare;
    /// quest id -> every starter creature entry, ascending (reverse of creature_queststarter).
    std::map<uint32, std::vector<uint32>> _questStarters;
    /// quest id -> every starter gameobject entry, ascending (reverse of gameobject_queststarter).
    std::map<uint32, std::vector<uint32>> _questGoStarters;
    /// Row totals of the two relations above (entries summed over quests), for the load line.
    uint32 _questStarterEntries = 0;
    uint32 _questGoStarterEntries = 0;
    /// quest id -> starter item entry (reverse of the item templates' StartQuestID).
    std::map<uint32, uint32> _questItemStarters;
    /// Quest ids of the `AdventureMapPOI` rows.
    std::set<uint32> _adventureMapQuests;
    bool _loaded = false;
    /// Guards the lazily-filled route caches (_routes/_routeIndex/_dungeonRoutes/
    /// _dungeonRouteIndex) and the _lethalGuides rebuild against concurrent map-update threads.
    mutable std::recursive_mutex _cacheMutex;
};

#define sBotGuideMgr BotGuideMgr::instance()

#endif // TRINITYCORE_BOT_GUIDE_MGR_H
