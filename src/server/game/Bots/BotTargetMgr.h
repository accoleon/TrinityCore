/*
 * Player bots (local/out-of-tree), roadmap item 810: the target layer.
 *
 * The one owner of what an open-world questing bot attacks. Each quest-controller tick the layer
 * classifies the bot's SITUATION (travelling, objective_area, grinding), resolves the TARGET BLOCK the
 * bot's strategy maps that situation to (`characters.bot_target_strategies`, compiled from
 * `bot_rotations_dsl/`), and plays it: a first-match list of DSL rules whose verbs are `engage`,
 * `rest` and `noop`. A block that matches nothing YIELDS - the guide step then walks, waits or
 * interacts as it always did. The quest controller only supplies hints (the step's objective
 * entries, its hunt point, the grind area) and executes the decision; the rotation's own
 * self-defence stands down while the layer runs, so a victim has exactly one owner.
 *
 * The candidate sets a block ranks (`attackers`, `party_fights`, `in_the_way`, `objectives`) and
 * their element facts (`distance`, `pack`, ...) are built here, per decision, by the
 * `TargetSource` the DSL evaluator reads. The layer also keeps the fight's damage samples the
 * retreat projects from (time to die against time to kill).
 */
#ifndef BOT_TARGET_MGR_H
#define BOT_TARGET_MGR_H

#include "BotRotationDsl.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <deque>
#include <map>
#include <set>
#include <memory>
#include <mutex>
#include <string>
#include <tuple>
#include <vector>

class Creature;
class Player;
class Unit;

enum class BotSituation : uint8
{
    Travelling,
    ObjectiveArea,
    Grinding,
    Count
};

char const* BotSituationName(BotSituation situation);

/// What the quest controller tells the layer about the bot's step: hints, never a target.
struct BotTargetHints
{
    uint32 Step = UINT32_MAX;               // the cursor these hints belong to
    bool ObjectiveLeg = false;              // the step's action works an objective in the world
    std::vector<uint32> Entries;            // objective creatures (kill targets, item droppers)
    std::vector<uint32> StickyEntries;      // Zygor sticky kills on the way (`Bot.Questing.StickyKillRadius`)
    uint32 QuestId = 0;
    uint32 ItemId = 0;                      // an item objective's id (droppers), 0 for a kill
    bool HasPoint = false;                  // the hunt point: the guide's coordinate, else a spawn
    float X = 0.0f;
    float Y = 0.0f;
    float Z = 0.0f;
    bool PointTried = false;                // the guide's coordinate was resolved (once per step)
    bool SpawnTried = false;                // ... and, without one, the entries' nearest spawn
    uint32 StickyMs = 0;                    // when the sticky kill list was last collected
    std::map<uint32, std::vector<uint32>> RowEntries;   // a bound group's rows, each its own entries
    std::vector<uint32> Protected;          // creatures the step itself works on (use/cast/click/talk)
    bool HoldPosition = false;              // a scripted event or an escort holds the bot: answer attackers only
    std::vector<uint32> EventActors;        // a scripted event's actors in its act phase: fair game in another player's fight
    bool HasHeading = false;                // where the bot is walking (the approach corridor)
    float HeadingX = 0.0f;
    float HeadingY = 0.0f;
    bool Grinding = false;                  // a level grind owns the step (item 775)
    float GrindX = 0.0f;
    float GrindY = 0.0f;
    float GrindRadius = 0.0f;
    uint64 EvAttemptId = 0;                 // the guide-step attempt and routed trip open now (event spans)
    uint64 EvTripId = 0;
};

/// The layer's per-bot memory, kept in the quest controller's state.
struct BotTargetState
{
    BotSituation Situation = BotSituation::Travelling;
    uint32 SituationSinceMs = 0;
    uint32 SituationStep = UINT32_MAX;
    float Score = 0.0f;
    uint32 LastRunMs = 0;                   // the rotation's self-defence stands down while recent

    ObjectGuid Target;                      // the creature the layer engaged
    uint32 TargetRule = 0;                  // the line of the rule that picked it
    std::string Block;                      // the block that is playing
    std::string LastDecision;               // for `.bots target`
    std::string LastDecisionKey;            // what changed decides whether it is logged
    uint32 Candidates[4] = { 0, 0, 0, 0 };  // in_the_way / objectives / party_fights / in_range sizes, last decision

    // Item 811: the odometer of a stint in a fighting situation (objective_area, grinding) on one step -
    // the yards the bot walked and the layer's picks it killed, written as `Combat.target.area`.
    uint32 AreaSinceMs = 0;
    uint32 AreaStep = UINT32_MAX;
    BotSituation AreaSituation = BotSituation::Travelling;
    float AreaYards = 0.0f;
    uint32 AreaKills = 0;
    bool HasLastPos = false;
    uint32 LastPosMap = 0;
    float LastPosX = 0.0f;
    float LastPosY = 0.0f;

    // `caught` (travelling): the first moment each attacker was seen on the bot.
    std::map<ObjectGuid, uint32> AttackerSinceMs;
    float TargetPickDistance = 0.0f;        // how far the pick stood when it was made
    uint32 TargetPickMs = 0;
    bool TargetIsObjective = false;
    uint32 LastFullDecisionMs = 0;

    // Item 867: a creature the layer engaged that stayed unhittable (no line of sight) while the bot made no
    // progress toward it is excluded until the step changes (Bot.Target.UnreachableMs).
    std::set<ObjectGuid> Excluded;
    uint32 ExcludedStep = UINT32_MAX;
    ObjectGuid UnhitTarget;
    uint32 UnhitSinceMs = 0;
    float UnhitBestDistance = 0.0f;

    // The retreat projection's samples: cumulative damage dealt to / taken from the fight.
    struct Sample
    {
        uint32 Ms = 0;
        double Dealt = 0.0;
        double Taken = 0.0;
    };
    std::deque<Sample> Samples;
    std::map<ObjectGuid, uint64> EnemyHp;   // last seen health of every attacker
    double Dealt = 0.0;
    double Taken = 0.0;
    uint64 LastBotHp = 0;
    uint32 LastSampleMs = 0;
};

/// The layer's answer for one tick.
struct BotTargetDecision
{
    enum class Kind : uint8 { Yield, Engage, Rest, Hold };

    Kind Verb = Kind::Yield;
    Creature* Target = nullptr;
    uint8 RestPct = 0;
    bool RestMana = false;   // item 666: `rest mana <pct>` - RestPct is a mana percentage
    bool RestReady = false;  // item 669: `rest ready` - the rest holds until ready_for_combat
    uint32 RuleLine = 0;
    bool IsObjective = false;
};

class TC_GAME_API BotTargetMgr
{
public:
    static BotTargetMgr* instance();

    /// `characters.bot_target_strategies`: every (strategy, spec, situation) block, parsed. A block
    /// that does not parse is refused and logged; a strategy without a mapping falls back to the
    /// default strategy's, then to the built-in block.
    void Load();

    /// Classify, resolve the block and play it. The quest controller executes the answer.
    BotTargetDecision Decide(Player* bot, BotTargetState& state, BotTargetHints const& hints);

    /// Item 811: the odometer - fold the bot's movement since the last tick into the stint (\a own: the
    /// bot moved under its own power, not on a vehicle or a flight path), and a pick's death.
    void Odometer(Player* bot, BotTargetState& state, bool own) const;
    void NoteKill(BotTargetState& state) const;

    /// Fold this tick's health into the fight's samples (cheap; throttled internally).
    void Sample(Player* bot, BotTargetState& state);

    /// The retreat's projection: true when the fight is lost on the current rates, with the
    /// numbers it decided on. False until enough samples exist.
    bool ProjectsLoss(Player* bot, BotTargetState const& state, float& timeToDie, float& timeToKill) const;

    /// The `.bots target` read-out.
    std::string Describe(Player* bot, BotTargetState const& state, BotTargetHints const& hints) const;

    std::string BlockNameFor(Player* bot, BotSituation situation) const;

    /// A creature a bot may take on: alive, a fighting creature, attackable, and not in another
    /// player's fight.
    static bool IsFightable(Player* bot, Creature* creature, std::vector<uint32> const* eventActors = nullptr);

private:
    BotTargetMgr() = default;

    struct Block
    {
        std::string Name;
        std::shared_ptr<BotRotationDsl::Program> Program;
    };

    void UpdateSituation(Player* bot, BotTargetState& state, BotTargetHints const& hints, uint32 now) const;
    bool IsCaught(Player* bot, BotTargetState& state, uint32 now) const;
    void CloseArea(Player* bot, BotTargetState& state, BotTargetHints const& hints, char const* endedBy, uint32 now) const;
    Block ResolveBlock(Player* bot, BotSituation situation) const;

    mutable std::mutex _blocksMutex;
    // (strategy, spec, situation) -> block
    std::map<std::tuple<std::string, uint32, uint8>, Block> _blocks;
    Block _builtin[uint8(BotSituation::Count)];
};

#define sBotTargetMgr BotTargetMgr::instance()

#endif
