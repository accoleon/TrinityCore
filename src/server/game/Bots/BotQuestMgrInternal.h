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

// The helpers more than one BotQuestMgr*.cpp part uses: the types, templates and constants are defined here, the
// functions are declared here and defined in BotQuestMgrCreditSources.cpp or BotQuestMgrTravel.cpp (or the part named beside them). Only
// BotQuestMgr*.cpp include this header.

#ifndef TRINITYCORE_BOT_QUEST_MGR_INTERNAL_H
#define TRINITYCORE_BOT_QUEST_MGR_INTERNAL_H

#include "BotPerf.h"
#include "BotConfig.h"
#include "BotGuideMgr.h"
#include "BotQuestMgr.h"
#include "BotTravelMgr.h"
#include "GossipDef.h"
#include "SmartScriptMgr.h"
#include <array>
#include <map>

/// One DiagStep call site inside a BotQuestMgr member, timed as quest_diag_step. The reason and detail arguments are
/// built only while Bot.Questing.Debug is on: DiagStep writes nothing otherwise.
#define BOT_QUEST_DIAG(...) do { BotPerf::Scope const botQuestDiagScope(BotPerf::Id::QuestDiagStep); \
    if (BotQuestDetail::QuestDebugOn()) DiagStep(__VA_ARGS__); } while (0)

namespace BotQuestDetail
{
    /// The guide a bot of the prey goal plays until the Hunt Table is unlocked: the way to Silvermoon City and Astalor's quests.
    inline constexpr char const* PREY_UNLOCK_GUIDE = "Prey\\Unlock the Hunt Table";
    /// The guides of the Midnight campaign in the order of its story: the Hunt Table lists hunts only after the campaign.
    inline constexpr std::array<char const*, 6> MIDNIGHT_CAMPAIGN_GUIDES =
    { {
        "Leveling Guides\\Midnight (80-90)\\Story Campaigns\\Midnight Intro & Campaign (Story Only)",
        "Leveling Guides\\Midnight (80-90)\\Story Campaigns\\Eversong Woods (Story Only)",
        "Leveling Guides\\Midnight (80-90)\\Story Campaigns\\Zul'Aman (Story Only)",
        "Leveling Guides\\Midnight (80-90)\\Story Campaigns\\Harandar (Story Only)",
        "Leveling Guides\\Midnight (80-90)\\Story Campaigns\\Arator's Journey (Story Only)",
        "Leveling Guides\\Midnight (80-90)\\Story Campaigns\\Voidstorm (Story Only)"
    } };
    /// Bot.Questing.Debug: the step diagnostics (DiagStep, DiagEnterStep) write their lines.
    inline bool QuestDebugOn() { return sBotConfig->Questing.Debug; }
    bool WithinStepArriveRadius(Player const* bot, BotGuideStep const& step, float x, float y, float z);
    /// The nearest spawned gameobject within \a range of the bot that is the spell focus \a focus; nullptr without one.
    GameObject* NearestSpellFocusObject(Player* bot, uint32 focus, float range);
    /// A click step's point moved onto the step's gameobject spawn that stands at it (within 10 yd in 2D), whatever
    /// floor the guide point resolved to. False (the point unchanged) when no spawn stands there.
    bool SnapClickPointToSpawn(Player const* bot, BotGuideStep const& step, float& x, float& y, float& z);
    template <class S>
    BotEvent GuideEv(char const* feature, char const* type, Player const* bot, S const& state)
    {
        BotEvent ev("Guide", feature, type);
        ev.Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Int("step", state.Route ? int64(state.Step) : -1);
        return ev;
    }

    /// A Guide.interact.<type> event: the thing interacted with, the quest it served and what came of it.
    template <class S>
    BotEvent InteractEv(char const* type, Player const* bot, S const& state, uint32 entry, ObjectGuid guid, uint32 questId, char const* result)
    {
        BotEvent ev = GuideEv("interact", type, bot, state);
        ev.UInt("entry", entry).Str("guid", guid.ToString()).UInt("quest", questId).Str("result", result);
        return ev;
    }
    BotEvent GuideEvBot(char const* feature, char const* type, Player const* bot);

    // Upper bound on the guide transitions of one bot, so a malformed chain
    // cannot loop forever.
    constexpr uint32 MAX_ROUTE_TRANSITIONS = 50;

    // Stop this close to an NPC before interacting. Must stay below
    // INTERACTION_DISTANCE (5.0) so the core accepts the interaction.
    constexpr float BOT_INTERACT_RANGE = 4.0f;
    constexpr uint8 BOT_EVENT_TALK_HEALTH_PCT = 95;     // the health a bot rests to before a talk that summons the creatures it fights

    // Beyond this the bot walks to its target with a point move instead of a
    // chase. ChaseMovementGenerator gives up silently when the spline for a long
    // path is rejected (MoveSplineInitArgs::Validate: _checkPathLengths() failed)
    // and then never retries, so a bot whose dropper is 150 yd away stands still
    // forever while its rotation fails every cast on an out-of-range target.
    // Point moves are what the guide steps use over hundreds of yards.
    constexpr float BOT_APPROACH_RANGE = 30.0f;

    // Search radius for a quest-item objective creature/gameobject. Larger than
    // the generic creature search so the bot can find (and walk to) every fire
    // in the Northshire Vineyards from the guide's single hint coordinate.
    constexpr float BOT_QUEST_ITEM_SEARCH_RANGE = 250.0f;

    // Search radius for the gameobject a GAMEOBJECT objective names. Mirrors
    // BOT_CREATURE_SEARCH_RANGE: the guide's point does the travelling, the
    // search only matters once the bot is near it.
    constexpr float BOT_GAMEOBJECT_SEARCH_RANGE = 120.0f;

    // How far to look for a quest NPC / objective creature before walking to
    // the guide's fallback coordinate. A creature is only visible once its grid
    // is loaded, so this matters once the bot is walking toward the NPC; the
    // guide point does the travelling.
    constexpr float BOT_NPC_SEARCH_RANGE = 400.0f;
    constexpr float BOT_CREATURE_SEARCH_RANGE = 120.0f;

    /// Height over the floor below it above which an objective creature is airborne for the step's walk
    /// (BotQuestMgr::WalkableObjective): a bot standing under it is out of its reach.
    constexpr float BOT_OBJECTIVE_AIRBORNE_HEIGHT = 25.0f;

    /// How far below an objective creature (and away from it) the bot's navmesh path toward it may end before the
    /// creature counts as perched out of the walk's reach (BotQuestMgr::WalkableObjective).
    constexpr float BOT_OBJECTIVE_PERCH_HEIGHT = 10.0f;

    /// How far around the bot an `|invehicle` leg looks for a spellclick vehicle to board (the Havenshire
    /// stable's horses stand within 70 yd of each other; the pick weighs them by the hostile elites near them).
    constexpr float BOT_VEHICLE_PICK_RANGE = 50.0f;

    // Consider a movement step complete this close to its destination.
    constexpr float BOT_ARRIVE_RANGE = 3.0f;
    bool IsCoordinateOnlyObjective(BotGuideStep const& step);
    bool IsCompletableArrivalRow(BotGuideStep const& step);
    /// A `turnin` row whose point has no spawn of the quest's ender (creature or gameobject) within
    /// QUEST_SOURCE_NEAR_POINT_YD - the guide names an NPC there the world does not spawn - is handed in at an ender spawn
    /// on the bot's map: the `creature_questender` spawn nearest the bot, else (no creature ender spawns on the map) the
    /// nearest `gameobject_questender` spawn. True with that spawn's point and entry; \a gameObject says which kind \a entry is.
    bool TurnInEnderSpawnAwayFromPoint(Player* bot, BotGuideStep const& step, float& x, float& y, float& z, uint32& entry,
        bool& gameObject);
    /// An `accept` row of a quest not in the log that no creature starts, whose point has no spawn of a
    /// `gameobject_queststarter` entry within QUEST_SOURCE_NEAR_POINT_YD, is taken at that gameobject's spawn on the bot's
    /// map nearest the bot: true with that spawn's point.
    bool AcceptObjectSpawnAwayFromPoint(Player* bot, BotGuideStep const& step, float& x, float& y, float& z);
    bool AtArrivalRowPoint(Player* bot, BotGuideStep const& step);
    bool TaxiClickDestinationSide(Player* bot, BotGuideRoute const& route, uint32 index, float& toNode, float& toClick);
    BotGuideStep const* WalkRowBefore(BotGuideRoute const& route, uint32 index);
    bool OnStepMap(Player const* bot, uint32 mapId);
    /// An accept, turn-in or talk row whose point is on another map or beyond the bot's search range, while another spawn
    /// of the quest's own starter or ender, or of the row's npc offering the gossip option it names, stands beside the bot:
    /// the row is done there, without a trip.
    bool QuestNpcBesideBot(Player* bot, BotGuideStep const& step);
    // True while a far teleport in progress has the map as its destination.
    bool ArrivingOnMap(Player const* bot, uint32 mapId);
    uint32 StepTargetMap(BotGuideRoute const* route, uint32 step);

    uint32 ConfigSecondsToMs(int32 seconds);

    /// A `creature` row's spawn point: what the engagement gate scores a candidate
    /// against.
    struct BotCreatureSpawnPoint
    {
        uint32 Map;
        float X;
        float Y;
        float Z;
        ObjectGuid::LowType SpawnId = 0;
    };
    std::vector<BotCreatureSpawnPoint> const& GetCreatureSpawnPoints(uint32 entry);
    /// The range in which the SmartAI of \a entry gives the kill credit \a creditEntry to a player who comes near it
    /// (SMART_EVENT_OOC_LOS, directly or along its link chain); 0 when it does not.
    float ApproachCreditRange(uint32 entry, uint32 creditEntry);
    /// A quest starter spawn the accept step takes instead of a threatened one (AvoidThreatenedStarter).
    struct BotStarterChoice
    {
        uint32 Entry = 0;
        BotCreatureSpawnPoint Spawn{};
    };
    /// For a quest with more than one `creature_queststarter` entry: when the starter spawn the accept step would use
    /// (the spawn of \a npcId nearest the bot when \a npcId starts the quest, else the nearest starter spawn) stands
    /// inside the reach of a threat more than Bot.Questing.MaxTargetLevelDelta levels above the bot
    /// (BotTravelMgr::AboveLevelThreats / ThreatCovering), the nearest other starter spawn on the bot's map, in the
    /// bot's phase, that no such threat covers. \a skipped names the spawn left and its threat. False when there is
    /// nothing to change (one starter, the delta negative, the spawn clear, or no clear spawn).
    bool AvoidThreatenedStarter(Player* bot, uint32 questId, uint32 npcId, BotStarterChoice& choice, std::string& skipped);
    Creature* FindNearestOfEntries(Player* bot, std::vector<uint32> const& entries, float range, bool attackableOnly);
    /// Per entry of \a entries, what `from->FindNearestCreature(entry, range, alive)` returns, in the same order (one
    /// slot per entry, duplicates included).
    std::vector<Creature*> NearestOfEachEntry(WorldObject const* from, std::vector<uint32> const& entries, float range, bool alive);
    /// The creatures `from->GetCreatureListWithEntryInGrid(list, entry, range)` gives for each entry of \a entries, one
    /// entry after the other in the order of \a entries.
    std::vector<Creature*> CreaturesOfEntries(WorldObject const* from, std::vector<uint32> const& entries, float range);
    char const* ActionName(BotGuideAction action);
    uint32 GetItemOnUseSpell(Item* item);
    Item* FindUsableQuestItem(Player* bot, uint32 preferredItemId = 0);
    /// A `use` row whose carried item's on-use spell teleports its caster to the row's point and credits the row's open
    /// objective on the caster: the item is used where the bot stands, and the point is where it lands. \a spellId and
    /// \a landing are set on true.
    bool UseItemTeleportsToRowPoint(Player* bot, BotGuideStep const& step, uint32& spellId, WorldLocation& landing);
    // The most of a step's interaction clock the target layer's fights and rests may leave uncharged.
    constexpr uint32 LAYER_HOLD_UNCHARGED_MAX_MS = 10 * MINUTE * IN_MILLISECONDS;
    bool SpellReagentsMissing(Player* bot, Item* castItem, SpellInfo const* spellInfo);

    /// The item \a quest counts whose use makes \a itemId, else 0: eight Fragmented Keystones 237895 combine into the
    /// Master's Override 242254. Such an item has no loot source of its own.
    uint32 GetQuestItemMaking(Quest const* quest, uint32 itemId);
    bool IsQuestItemForQuest(Item* item, uint32 onUseSpell, Quest const* quest, uint32 guideItemId);
    int32 GetQuestObjectiveTotal(Player* bot, uint32 questId);
    std::string DescribeTravelTarget(Player* bot, BotGuideStep const& step);
    char const* QuestStatusName(QuestStatus status);
    uint32 NeverOfferedPrerequisiteHead(Player* bot, Quest const* quest);
    uint32 GetBlockingDependentPrevious(Player* bot, Quest const* quest, BotGuideRoute const* route = nullptr,
        uint32 beforeStep = UINT32_MAX);
    bool IsQuestEnderCreature(uint32 questId, uint32 npcEntry);
    char const* const PROBLEM_OBJECTIVE_UNHANDLED = "objective_unhandled";
    char const* const PROBLEM_OBJECTIVE_NO_CREDIT = "objective_no_credit";
    /// A step of this quest that the controller can never *act* on: an `objective`
    /// row with no coordinate, no NPC, no gameobject and no item, while the quest's
    /// remaining objective cannot be credited by anything in this world either (no
    /// spawn anywhere and no kill-credit mapping). The guide's own line for such a
    /// step is an interaction the compiled route does not carry - Zygor's
    /// `Begin the Mind Vision |invehicle` (quest 26773) is the shape: the marker is
    /// on a sibling line the compiler maps to a step of its own, so the step the bot
    /// lands on names the quest's objective and nothing it can do. The row says the
    /// step was never executable, which `objective_no_credit` (the objective's
    /// credit did not arrive) would misreport as an objective failure.
    char const* const PROBLEM_OBJECTIVE_STEP_UNACTIONABLE = "objective_step_unactionable";
    /// The log is full and every quest on it is one this route still needs:
    /// the accept was refused by the handler's *last* gate - `Player::CanAddQuest` ->
    /// `SatisfyQuestLog` - after the giver was reached and `CanTakeQuest` passed, and the sweep
    /// that abandons what the route has given up on (`FreeQuestLogSlot`) found nothing it may
    /// drop. Distinct from `accept_refused` on purpose: this one is not a defect of the quest's
    /// data but the route wanting more quests than `MAX_QUEST_LOG_SIZE` (35) can hold, and the
    /// `detail` names both the occupancy and the rule the sweep applied before giving up. The
    /// step is skipped instead of standing at the giver for its whole interaction budget.
    char const* const PROBLEM_QUEST_LOG_FULL = "quest_log_full";
    /// A quest whose work lies in a dungeon or raid (`Map.db2` `InstanceType`) that the bot is not running: it
    /// stands outside it, is in no Dungeon Finder group and no member of its group is inside it. A questing bot
    /// does not enter group instance content on its own, so the route gives the quest up for this pass and skips
    /// its rows. The `detail` names the guide row, the map and why it counts as instance content.
    char const* const PROBLEM_INSTANCE_CONTENT = "instance_content";
    uint32 GetBlockingPrerequisite(Player* bot, Quest const* quest, BotGuideRoute const* route = nullptr,
        uint32 beforeStep = UINT32_MAX);
    bool HasIncompleteInteractionObjective(Player* bot, uint32 questId);
    std::string DescribeUnhandledObjectives(Player* bot, uint32 questId);
    void SortUnique(std::vector<uint32>& v);
    bool HasGameObjectLootSource(uint32 itemId);
    std::vector<uint32> const& GetItemSourceGameObjects(uint32 itemId, bool withoutQuest = false);
    /// One opening of an object that loots \a itemId hands out at least ten times what one kill of its best dropper does.
    bool ObjectsOutyieldCreatures(uint32 itemId);
    std::vector<uint32> const& GetItemSpellClickCreatures(uint32 itemId);
    bool CreatureEntryIsSpawned(uint32 entry);
    bool SpellCreditsEntry(uint32 spellId, uint32 entry, uint32 depth = 0);
    /// The spells using a gameobject of this template casts on its user: a spellcaster's or a goober's use spell, and
    /// the spells a goober's or a chest's SmartGameObjectAI casts on the invoker, or has it cast on itself, from its
    /// gossip-hello rows and their link chains.
    std::vector<uint32> GameObjectUseSpells(GameObjectTemplate const& info);
    bool SpawnedGameObjectSpellCredits(uint32 entry);
    /// A spawned object at the row's own point gives \a creditEntry by its use spell and is not hidden from \a bot.
    bool SpellCreditObjectAtRowPoint(Player* bot, BotGuideStep const& step, uint32 creditEntry);
    /// The spawn nearest \a bot of an object that credits \a own by its use and fills a hidden objective of its own that is still
    /// open: the objects a counted objective counts, each once. Null without one.
    GameObjectData const* OpenCounterObjectSpawn(Player* bot, Quest const* quest, QuestObjective const& own);
    std::vector<uint32> SpellTargetSaiCreditEntries(uint32 spellId);
    /// Appends to \a credits the SMART_ACTION_CALL_KILLEDMONSTER entries of the SmartAI row \a start and of the rows
    /// along its link chain.
    void AppendSaiLinkCredits(SmartAIEventList const& events, SmartScriptHolder const& start, std::vector<uint32>& credits);
    void AppendSaiLinkCastCredits(SmartAIEventList const& events, SmartScriptHolder const& start, std::vector<uint32>& credits);
    std::vector<uint32> GetSpawnlessMonsterObjectives(Player* bot, uint32 questId);
    bool GameObjectIsScripted(GameObject* go);
    /// The spell the lock of \a go names as its key, which a client's click casts at the object; null without one.
    SpellInfo const* GetLockKeySpell(GameObject const* go);
    bool IsOppositeFactionPortal(Player* bot, GameObject* go);
    GameObject* FindObjectiveGameObject(Player* bot, float x, float y, float z, float range);
    std::string NormalizeGossipText(std::string_view text);
    GossipMenuItem const* FindGossipOptionByIdOrText(GossipMenu const& menu, int32 gossipOptionId, std::string_view text,
        char const** pickedBy = nullptr);
    bool SelectGameObjectGossipOption(Player* bot, GameObject* go, int32 gossipOptionId, uint32 questId, std::string_view gossipOptionText = {});
    bool FindIncompleteItemObjective(Player* bot, uint32 questId, uint32& itemId);
    bool IsCollectSourceItemStep(BotGuideStep const& step);
    uint32 SourceItemCollectCount(BotGuideStep const& step);
    bool StepOwnObjectiveFull(Player* bot, BotGuideStep const& step, uint32 questId);
    /// A kill row whose own objective is an item made from what the kills drop, with every reagent of it in the bags: the
    /// kills are done, and the use row after it makes the item (86541: 8 x 237895 make 242254).
    bool StepKillsGaveReagents(Player* bot, BotGuideStep const& step, uint32 questId);
    bool StepLaterItemObjectiveFull(Player* bot, BotGuideStep const& step, uint32 questId);
    std::vector<uint32> const& GetItemSourceCreatures(uint32 itemId, bool withoutQuest = false);

    /// Why a creature/gameobject entry is invisible to the bot although the world
    /// does spawn it: every one of its spawns is in a non-default phase (the
    /// `PhaseId` column). The target searches go through the grid searchers,
    /// which filter on phase, so such an entry can never be seen - the step
    /// walked to its hint coordinate and timed out with no explanation, which is
    /// what this turns into a ledger row (1 130 of the 6 583 guide-referenced
    /// creature entries have no default-phase spawn at all, e.g. Westfall's
    /// `Defias Pillager` spawns are phase 226; 27 of the 257 gameobject-objective
    /// entries are the same). \a table is one of the two literals below.
    ///
    /// The helpers below are the spawn/phase summary (cached for the process
    /// lifetime), the ledger wording, and the phase ids of the spawns - the ledger
    /// row is written only while the bot holds none of them (DescribePhasedAway).
    using PhasedSpawnInfo = BotWorldIndex::SpawnSummary;
    PhasedSpawnInfo const& GetPhasedSpawnInfo(std::string const& table, uint32 entry);
    std::unordered_map<uint32, std::vector<uint32>> const& GetKillCreditIndex();
    /// World thread, at startup: the loot, kill-credit and spawn indexes over every creature, which otherwise the first
    /// quest step that needs one builds inside its map's update.
    void BuildCreatureIndexes();
    /// Part of BuildCreatureIndexes: the creatures whose SmartAI casts a spell.
    void BuildSpellCasterIndex();
    /// Part of BuildCreatureIndexes: the creatures a spell summons as the caster's own.
    void BuildOwnedSummonIndex();
    std::vector<uint32> const& GetKillCreditCreatures(uint32 creditEntry);
    /// The creatures whose deaths fill \a questId's progress bar when \a objective is that bar or one of its parts:
    /// for every PART_OF_PROGRESS_BAR MONSTER objective with a share of the bar and still below its Amount, the creatures crediting it, appended to
    /// \a targets after what is already there. A guide row names one creature of the bar; the bar fills from any of them.
    void AddProgressBarKillTargets(Player* bot, uint32 questId, QuestObjective const* objective, std::vector<uint32>& targets);

    /// The rule behind both the ledger detail and the quest-item path: an incomplete MONSTER
    /// objective whose creature entry has no spawn anywhere *and* which no `creature_template`
    /// names it in `KillCredit1`/`KillCredit2` (the rule the kill step's hunt applies,
    /// GetKillCreditCreatures). No kill, no loot and no grid search can move such an objective, so
    /// the only thing left is what the client's own interaction does with it - a scripted
    /// gameobject, a priced gossip option, or the quest's own item.
    /// The creature entries a `smart_scripts` row credits by SMART_ACTION_CALL_KILLEDMONSTER (33) - the
    /// spellhit credit of a scripted quest (Bloodfang Stalker 35229 hit by Throw Torch 67063 credits 35582 for 14212).
    /// Each credited entry keeps the scripts that credit it (source_type, entryorguid).
    /// Read once from the world DB (the scripts do not change while the server runs).
    using SaiCreditSource = std::pair<int32, int32>;
    std::unordered_map<uint32, std::vector<SaiCreditSource>> const& GetSaiCreditIndex();
    /// The items a `smart_scripts` row gives by SMART_ACTION_ADD_ITEM (56), each with the scripts that give it
    /// (source_type, entryorguid). Read once from the world DB.
    std::unordered_map<uint32, std::vector<SaiCreditSource>> const& GetSaiItemIndex();
    /// The respawn, in seconds, of the creatures whose SmartAI gossip hello gives the kill credit \a creditEntry (their
    /// spawns' respawn time or the respawn their script's despawn forces, the longest); 0 when no hello gives it.
    uint32 GossipHelloCreditRespawnS(uint32 creditEntry);
    /// The creatures whose SmartAI credits \a creditEntry when a spell of item \a itemId hits them (its on-use spell, or a
    /// spell of the action bar that spell puts on its caster, aimed at the creatures the spell's conditions name), and
    /// the longest respawn, in seconds, of their spawns.
    struct SpellHitCreditSources
    {
        std::vector<uint32> Creatures;
        uint32 RespawnS = 0;
    };
    SpellHitCreditSources const& ItemSpellHitCreditSources(uint32 itemId, uint32 creditEntry);
    std::unordered_map<uint32, std::vector<uint32>> const& GetSpellCreditIndex();
    /// Credit entry -> the (spellclick creature entry, click spell) pairs whose click gives it: by the spell's
    /// kill-credit effect, or by the clicked creature's own SmartAI on the click or on the spell's hit.
    std::unordered_map<uint32, std::vector<std::pair<uint32, uint32>>> const& GetSpellClickCreditIndex();
    /// True when a spell click gives \a creditEntry's credit and every creature whose death would give it is one to click for it.
    bool LaterRowHoldsObjective(BotGuideRoute const& route, uint32 index, BotGuideStep const& step);

    /// Whether the guide step of row \a index is a sticky kill step that is done beside the steps after it: each of its
    /// rows is a kill whose objective a later step holds, and a step between shows it (`sticky_orders`), so
    /// CollectStickyEntries hands its creatures to the target layer there.
    bool StickyKillsGoAlong(BotGuideRoute const& route, uint32 index);
    bool SpellClickIsTheCredit(uint32 creditEntry);

    /// Whether \a entry is spawned only as a friendly stand-in for its own kill credit: no other creature's death gives
    /// the credit and the bot cannot fight this one.
    bool IsFriendlyCreditStandIn(Player const* bot, uint32 entry);

    /// True when a spell click of creature \a clickNpc gives \a creditEntry's credit (GetSpellClickCreditIndex), whether
    /// or not that entry has a spawn.
    bool SpellClickCreditsEntry(uint32 clickNpc, uint32 creditEntry);

    /// True when the spell click NPC \a clickNpc can credit the spawnless objective creature \a creditEntry: its click
    /// carries the credit effect, or its creature has a C++ script or SmartAI rows, or a click spell has a spell script
    /// (the credit comes from script code). A bare click (a ride's dummy effect, no script) credits nothing.
    bool SpellClickCanCreditEntry(uint32 clickNpc, uint32 creditEntry);

    /// The SmartAI of the vendor \a npcEntry has the players near it cast a spell that credits \a creditEntry (a purchase's credit).
    bool VendorCastCreditsEntry(uint32 npcEntry, uint32 creditEntry);
    /// True when a SmartAI gossip option of creature \a npcEntry casts a spell that credits \a creditEntry
    /// (SpellCreditsEntry), from the gossip-select row or along its link chain.
    bool GossipSelectSpellCreditsEntry(uint32 npcEntry, uint32 creditEntry);

    /// "a, b, c, d, e +N more" - at most 5 of \a items.
    template <typename T, typename F>
    std::string JoinCapped(std::vector<T> const& items, F&& format)
    {
        std::string text;
        for (size_t i = 0; i < items.size() && i < 5; ++i)
            text += (i ? ", " : "") + format(items[i]);
        if (items.size() > 5)
            text += " +" + std::to_string(items.size() - 5) + " more";
        return text;
    }
    bool MonsterObjectiveIsUndeliverable(Player* bot, QuestObjective const& objective);
    /// The spawned NPC whose gossip brings \a objective's creature: the creature has a script and stands nowhere in the
    /// world, and the same quest has a talk objective at a spawned NPC with a scripted gossip; or the quest has a kill
    /// objective at a spawned NPC whose SmartAI summons the creature from a gossip option; or a spawned NPC offers the
    /// guide row's gossip option \a gossipOptionId and its SmartAI summons the creature. 0 when there is none.
    uint32 SummoningTalkNpc(QuestObjective const& objective, int32 gossipOptionId = 0);
    /// What the gossip options of \a npcEntry ask for: item id -> the fewest any option takes (its CONDITION_ITEM). Empty for
    /// a talk that costs nothing.
    std::map<uint32, uint32> GossipItemCosts(uint32 npcEntry);
    std::string DescribeUndeliverableObjective(uint32 objectiveId, uint32 entry);
    std::string DescribeUndeliverableObjectives(Player* bot, uint32 questId);
    /// A gossip option of the C++-scripted creature \a npcEntry carries the spell a gain-aura criterion of the tree counts.
    bool ScriptedGossipCreditsCriteriaTree(uint32 npcEntry, uint32 criteriaTreeId);
    /// An objective with no credit at all that nothing in the world data can credit: a MONSTER objective
    /// (MonsterObjectiveIsUndeliverable), a TALKTO objective whose creature has no spawn and no kill-credit creature, or a
    /// CRITERIA_TREE objective whose tree needs a criterion nothing server-side delivers (an achievement with no criteria
    /// tree, an aura of a trait node's spell).
    bool ObjectiveIsUncreditable(Player* bot, QuestObjective const& objective);
    /// The quest has a C++ script and a spell's kill-credit effect names the objective's creature: the script casts that spell
    /// when its event is over, so the bot goes to the point and waits there before the controller credits the objective.
    bool QuestScriptMayCredit(QuestObjective const& objective);
    /// Why ObjectiveIsUncreditable holds for \a objective, naming the missing credit source.
    std::string DescribeUncreditableObjective(QuestObjective const& objective);
    /// The open required (not QUEST_OBJECTIVE_FLAG_OPTIONAL) objectives of \a questId nothing in the world data
    /// credits (ObjectiveIsUncreditable); empty when the bot does not hold the quest incomplete.
    std::vector<QuestObjective const*> UncreditableObjectives(Player* bot, uint32 questId);
    /// The event and ledger reason of a credit, an item or a trip the controller passes for such an objective.
    char const* const PROBLEM_MECHANIC_SKIP = "mechanic_skip";

    // --- Shared by the BotQuestMgr*.cpp parts that split along subsystem lines ---

    // How often the controller runs its logic. Player::Update() ticks much more
    // often; the search/DB work is throttled to this interval.
    constexpr uint32 ACTION_INTERVAL_MS = 250;

    // --- Death loop -------------------------------------
    // `BotAI`'s corpse-recovery layer revives a dead or ghost bot at full health
    // after a few seconds, and `OnBotResurrected` hands the interrupted step a
    // fresh watchdog budget - so a step whose content kills the bot would
    // refresh its own timeout on every death: die, revive at full health, walk
    // back, die again, with no step advance and no ledger row. Deaths at one
    // step count, exactly like the hazard-avoidance interruptions that skip
    // a step.
    //
    // Three deaths, not one: a single death is *survivable* and must be resumed
    // normally (the bot comes back at full health, walks back and finishes the
    // step), and even two can be bad luck - a wandering patrol, a second spawn
    // joining the fight. A step that has killed the bot three times with *no
    // objective progress in between* is one this bot cannot execute, and
    // waiting for the step's own timeout instead costs the whole budget per
    // attempt on a fleet that could be questing somewhere it survives.
    constexpr uint32 DEATH_GIVEUP_COUNT = 3;
    /// The levels a bot gains before it tries a quest again that killed it in both rounds.
    constexpr uint8 DEADLY_RETRY_LEVELS = 3;

    /// A step whose content killed the bot DEATH_GIVEUP_COUNT times
    /// with no objective progress in between: the corpse-recovery layer revives
    /// the bot at full health a few seconds later, so the step's objective never
    /// credits and the route never moves. The `detail` carries the death count. The
    /// row is the work list for steps a bot of its level cannot survive (the content
    /// above its band, an elite it cannot out-damage, a spawn point an AoE covers),
    /// which a level/gear or spawn-side fix can address; the bot itself moves on.
    char const* const PROBLEM_STEP_KILLS_BOT = "step_kills_bot";
    /// The step's objective creature out-lasts the bot: repeated deaths to it while it kept much
    /// of its health. The `detail` names the creature, its health left and the death count.
    char const* const PROBLEM_OBJECTIVE_OUTMATCHED = "objective_outmatched";
    /// The server does not give the bot the quest and no work of the bot changes that: another branch of its exclusive
    /// group, a cooldown, a disabled quest.
    char const* const PROBLEM_QUEST_DECLINED = "quest_declined";

    /// `Bot.StartFastForward.*` - start zones bots cannot quest (the Evoker Forbidden Reach, map
    /// 2570; the Demon Hunter Mardum 1481 and Vault of the Wardens 1468). Each named start
    /// (`Bot.StartFastForward.Starts`) lists its maps, the quests to reward in order and how long to
    /// wait for the zone intro's first quest; the per-team destination is shared. Read once at first use.
    struct StartFastForwardEntry
    {
        std::string Name;
        std::vector<uint32> Maps;
        std::vector<uint32> Quests;
        std::vector<uint32> Spells;   // `.Spells`: cast on the bot after the quest loop, before the teleport
        uint32 WaitMs = 0;
    };

    struct StartFastForwardConfig
    {
        std::vector<StartFastForwardEntry> Starts;
        bool HasDest[2] = { false, false };   // [0] Alliance, [1] Horde
        WorldLocation Dest[2];

        StartFastForwardEntry const* ForMap(uint32 mapId) const
        {
            for (StartFastForwardEntry const& e : Starts)
                if (std::find(e.Maps.begin(), e.Maps.end(), mapId) != e.Maps.end())
                    return &e;
            return nullptr;
        }
    };

    template<class T>
    struct ScopedValue
    {
        T& Ref;
        T Old;
        ScopedValue(T& ref, T value) : Ref(ref), Old(ref) { Ref = value; }
        ~ScopedValue() { Ref = Old; }
    };

    /// The retreat line walked from the bot along (dirX, dirY) for \a distance with the walk validator
    /// following the ground (BotWalkValidator::Options::FollowGround). The end point is on the floor the bot walks:
    /// `UpdateAllowedPositionZ` at a point inside rock has no vmap floor and falls back to the ADT heightmap
    /// hundreds of yards under a cave. Reach is the distance walked before a wall, a ledge or a missing floor
    /// stops the line. A bot the validator does not judge (swimming, flying, a transport, a hover start) keeps
    /// the plain point and the full reach.
    struct RetreatLine
    {
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        float Reach = 0.0f;
        float OldZ = 0.0f;      // the UpdateAllowedPositionZ height at the line's end, for the diag
        uint64 Us = 0;
        bool Traced = false;
        bool Wet = false;       // from dry ground through magma or slime that hurts the bot, or ending in it
    };

    // Defined in BotQuestMgr.cpp.
    uint32 RowWorkQuest(BotGuideRoute const* route, uint32 step);
    // Defined in BotQuestMgr.cpp.
    void SetOpenHint(uint64 guid, char const* openedBy, bool overwrite);
    // Defined in BotQuestMgr.cpp.
    char const* TakeOpenHint(uint64 guid);
    // Defined in BotQuestMgr.cpp.
    bool FirstSightThisBoot(uint64 guid);
    // Defined in BotQuestMgrUse.cpp.
    bool SpellClickSeatsOnVehicle(Creature const* creature, uint32 clickSpell);
    // Defined in BotQuestMgrUse.cpp.
    uint32 CountNewHostiles(Player* bot, float x, float y, float radius);
    // Defined in BotQuestMgrUse.cpp.
    bool IsHarmfulLiquidAt(Player* bot, float x, float y, float z);
    // Defined in BotQuestMgrUse.cpp.
    RetreatLine TraceRetreatLine(Player* bot, float dirX, float dirY, float distance);
    // Defined in BotQuestMgrUse.cpp.
    bool VehicleRunsOwnPath(Creature const* vehicle);
    // Defined in BotQuestMgrUse.cpp.
    bool IsInSpellReach(Unit const* caster, Unit const* target, SpellInfo const* spellInfo, float selfReach);
    // Defined in BotQuestMgrUse.cpp.
    bool HasTrajDestEffect(SpellInfo const* spellInfo);
} // namespace BotQuestDetail

/// One UpdateBot call's shared values: the stages of the tick (BotQuestMgr::UpdateBot's table) read and set them.
struct BotQuestMgr::QuestTick
{
    Player* Bot;
    State& BotState;
    uint32 Now;
    uint32* NextActionMs;
    BotGuideStep const* Step = nullptr;       // bound by TickBindStep
    bool ObjectiveLeg = false;                 // TickObjectiveWatch: the step's action feeds a quest objective
    uint32 TravelTimeout = 0;                  // TickInteractWatchdog: Bot.Questing.TravelTimeout in ms
    uint32 StepIndex = 0;                      // TickInteractPhase: the step the travel clock belongs to
    std::optional<BotGuideStep> NarrowedStep;  // TickNarrowTarget: the talk/target line narrowed to one id
    BotGuideStep const* ActStep = nullptr;     // TickNarrowTarget: the row the step action runs
};

// The guide side of the bot's routed trip (BotTravelHost): BotTravelMgr's executor reaches the mover, the step budget,
// the stop, the teleport-object exit, the teleport notice and the accounting spans of this bot's State through it.
struct BotQuestMgr::TravelHost final : BotTravelHost
{
    TravelHost(BotQuestMgr& mgr, Player* bot, State& state) : _mgr(mgr), _bot(bot), _state(state) { }

    BotMoveOutcome MoveTo(float x, float y, float z, float arrivalRange, bool allowFly, char const* caller,
        BotSteer::Issue* issue, BotArriveMetric metric) override
    {
        return _mgr.MoveToArriving(_bot, _state, x, y, z, arrivalRange, allowFly, caller, issue, metric);
    }
    void ForgetMoveTarget() override { _state.HasMoveTarget = false; }
    void ForgetApproach() override
    {
        _state.HasMoveTarget = false;
        _state.ApproachTarget.Clear();
        _state.ApproachDistance = 0.0f;
    }
    void RefreshStepBudget(uint32 now) override { _mgr.RefreshStepBudget(_state, now); }
    void HopFinished(uint32 now) override
    {
        _state.HasMoveTarget = false;
        _state.RouteTravelFailures = 0;
        _mgr.RefreshStepBudget(_state, now);
    }
    void TeleportedMidTrip() override
    {
        _state.HasMoveTarget = false;
        _state.RouteTravelActive = false;
        _state.TravelStartedStep = UINT32_MAX;
        _state.TravelCheckStep = UINT32_MAX;
    }
    void Stop(char const* reason, std::string const& detail) override { _mgr.StopForRoute(_bot, _state, reason, detail); }
    bool FindExitObject(WorldLocation const& dest, GameObject*& exit, WorldLocation& landing) override
    {
        // the exit object is walked to and used by the guide step's tick, which a goal without a route does not run
        return !_state.GoalTravelling && _state.ExitObjectStep != _state.Step && _mgr.FindTeleportObjectExit(_bot, dest, exit, landing);
    }
    void TakeExitObject(GameObject const* exit) override
    {
        _state.HasMoveTarget = false;
        _state.ExitObjectStep = _state.Step;
        _state.ExitObject = exit->GetGUID();
        _state.ExitObjectUsedMs = 0;
        _state.ExitObjectChosenMs = getMSTime();
        _state.TravelStartedStep = UINT32_MAX;
    }
    bool CanIslandRecover() const override { return _state.IslandRecoverStep != _state.Step; }
    bool WalksOnly() const override
    {
        // MoveToArriving's rule: the step's |notravel or |walk keeps TryFlyTo out of its trip.
        BotGuideStep const* const current = _state.Route && _state.Step < _state.Route->Steps.size() ? &_state.Route->Steps[_state.Step] : nullptr;
        return current && (BotQuestMgr::RowForceWalk(_bot, *current) || BotQuestMgr::RowNoTravel(_bot, _state, *current));
    }
    void TookIslandRecovery() override { _state.IslandRecoverStep = _state.Step; }
    bool TakeTeleport() override { return _mgr.TakeTeleport(_bot->GetGUID(), &_state.ShortTeleport); }
    bool WalkOnAfterShortTeleport() override
    {
        if (!_state.ShortTeleport)
            return false;
        _state.ShortTeleport = false;
        _state.HasMoveTarget = false;
        return true;
    }
    void Diag(std::string const& reason) override { _mgr.DiagStep(_bot, _state, reason); }
    uint64 AttemptId() const override { return _state.EvAttemptId; }
    // The span's id is set (open) or cleared (close) before ActEdgeEnd: the segment it opens stamps the trip and hop ids.
    void OpenSpan(Span s, uint64& id, std::function<uint64(int64 at)> const& open) override
    {
        State::ActivitySnap& snap = SnapOf(s);
        int64 const at = ActEdgeBegin(_state);
        ActSnap(_state.Act, snap);
        id = open(at);
        snap.Open = id != 0;
        ActEdgeEnd(_state, at);
    }
    void CloseSpan(Span s, uint64& id, std::function<void(int64 at, BotSpanTotals const* totals)> const& close) override
    {
        State::ActivitySnap& snap = SnapOf(s);
        int64 const at = ActEdgeBegin(_state);
        BotSpanTotals const totals = ActTotals(_state.Act, snap);
        close(at, snap.Open ? &totals : nullptr);
        id = 0;
        snap.Open = false;
        ActEdgeEnd(_state, at);
    }

private:
    State::ActivitySnap& SnapOf(Span s) { return s == Span::Trip ? _state.Act.Trip : _state.Act.Hop; }

    BotQuestMgr& _mgr;
    Player* _bot;
    State& _state;
};

namespace BotQuestDetail
{
    bool IsPureTurnInQuest(Quest const* quest);
} // namespace BotQuestDetail

#endif // TRINITYCORE_BOT_QUEST_MGR_INTERNAL_H
