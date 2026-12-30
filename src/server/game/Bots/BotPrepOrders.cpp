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

#include "BotGuideWalkOrders.h"
#include "BotPrepOrders.h"
#include "BotGuideMgr.h"
#include "BotConfig.h"
#include "BotConsumables.h"
#include "BotEncounterBoss.h"
#include "BotInstanceController.h"
#include "BotInstanceLog.h"
#include "BotPerf.h"
#include "BotPullJail.h"
#include "BotQuestMgr.h"
#include "BotShelterPlan.h"
#include "BotBoonOrders.h"
#include "BotBossFloorOrders.h"
#include "BotCarryOrders.h"
#include "BotCarryRules.h"
#include "BotCrossOrders.h"
#include "BotPatrolOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotDungeonPrepRules.h"
#include "BotFinishRules.h"
#include "BotGateOrders.h"
#include "BotHeldMember.h"
#include "BotWakeGate.h"
#include "BotWalkValidator.h"
#include "DatabaseEnv.h"
#include "InstanceBotInfo.h"
#include "InstanceScript.h"
#include "BotKeystoneOrders.h"
#include "BotOrderEmit.h"
#include "BotPaceOrders.h"
#include "BotPassageOrders.h"
#include "BotPullApproach.h"
#include "BotPullApproachOrders.h"
#include "BotPullerOrders.h"
#include "BotRaidBuffs.h"
#include "BotRotationMgrInternal.h"
#include "BotTankTools.h"
#include "BotWayOrders.h"
#include "BotShelterOrders.h"
#include "BotAI.h"
#include "MotionMaster.h"
#include "BotWayRules.h"
#include "GameObject.h"
#include "Vehicle.h"

namespace
{
    using BotDungeonPrepRules::Hold;
    using BotDungeonPrepRules::TakeStep;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::PrepStep;
    using BotOrder::Reason;

    /// An instance-entry quest: the quest and the creature entry that gives and takes it.
    struct EntryQuest
    {
        uint32 QuestId = 0;
        uint32 GiverEntry = 0;
    };
    /// `world.bot_instance_entry_quest` by map id. Loaded once at world init, read-only after.
    std::map<uint32, std::vector<EntryQuest>> g_entryQuests;

    /// The conjure search radius (Refreshment Table / Soulwell place detection and take). It
    /// is an object search, not the party's spacing: a member within the gather radius of the anchor on one side
    /// stands up to twice that from a table a placer put down on the other, so it keeps the 30 yd it always had.
    constexpr float BOT_DUNGEON_CONJURE_RADIUS = 30.0f;
    /// The walk and the interaction of one member are dropped after this long.
    constexpr uint32 BOT_DUNGEON_ENTRY_QUEST_WALK_MS = 25000;
    /// The party's first-pull hold for the members that still owe an entry quest.
    constexpr uint32 BOT_DUNGEON_ENTRY_QUEST_HOLD_MS = 30000;
    /// How often a member out of combat looks for a carried flask whose aura it lacks.
    constexpr uint32 BOT_DUNGEON_FLASK_CHECK_MS = 5000;
    /// A member that drinks carries at least this many drinks into a run, topped up to the stack.
    constexpr uint32 BOT_DUNGEON_DRINK_LOW = 5;
    constexpr uint32 BOT_DUNGEON_DRINK_STACK = 20;

    /// The party objects a run's placers put down, and the item
    /// each one gives - the mage's Refreshment Table (190336 in a group -> 167145
    /// -> GO 233282, Data0 167143 = Conjured Mana Bun 113509) and the warlock's
    /// Soulwell (29893 -> GO 303148, Data0 34130 -> Healthstone 5512).
    struct ConjureObject
    {
        uint32 GoEntry;
        uint32 Item;
        uint32 PlaceSpell;
        char const* Name;
    };

    constexpr ConjureObject CONJURE_OBJECTS[] =
    {
        { 233282, 113509, BotIds::CONJURE_REFRESHMENT_SPELL, "Refreshment Table" },
        { 303148, BotIds::HEALTHSTONE_ITEM, BotIds::CREATE_SOULWELL_SPELL, "Soulwell" },
    };

    constexpr uint32 CONJURE_TAKE_WALK_MS = 20000;  // a walk that never arrives is dropped
    constexpr uint32 CONJURE_TAKE_WAIT_MS = 4000;   // after the use, how long the item may take
    constexpr uint32 CONJURE_TAKE_RETRY_MS = 10000; // a walk that ran out is tried again after this

    /// A hold order no longer asked for this long is closed; a closed record stays on the board this long.
    constexpr uint32 HOLD_ASK_GAP_MS = 5000;
    constexpr uint32 KEEP_MS = 60000;

    /// The fight's creatures are sampled this often for what is left of the pack, each needs this many samples of its
    /// health loss, and a leftover alive this long after the puller left is the party's fight again.
    constexpr uint32 LEFTOVER_SAMPLES = 4;
    constexpr uint32 LEFTOVER_SAMPLE_MS = 500;
    constexpr uint32 LEFTOVER_MAX_MS = 10000;
    /// The next pull is asked for beside a fight every OVERLAP_ASK_MS. Once the puller left
    /// for it the pull opens within OVERLAP_PICK_MS and fights within OVERLAP_MAX_MS (a gather's own bound is shorter), else the
    /// creatures left are the party's fight again, and nothing is asked for OVERLAP_RETRY_MS.
    constexpr uint32 OVERLAP_ASK_MS = 1000;
    constexpr uint32 OVERLAP_PICK_MS = 4000;
    /// A boss brought to a fight opens after the walk to it as well, at the yards a second of a run.
    constexpr float OVERLAP_WALK_YD_S = 7.0f;
    /// How long a leftover may outlive the seconds it was projected to die in.
    constexpr uint32 LEFTOVER_SLACK_MS = 6000;
    constexpr uint32 OVERLAP_MAX_MS = 45000;
    constexpr uint32 OVERLAP_RETRY_MS = 10000;

    /// How long the puller waits between pulls for its healers' `ready` (a Conjured Mana Bun takes a healer
    /// from a quarter of its mana to full in about 20 s).
    constexpr uint32 BOT_DUNGEON_HEALER_HOLD_MS = 45000;

    constexpr char const* HOLD_HEALERS = "healers";
    constexpr char const* HOLD_CONJURE = "conjure";
    constexpr char const* HOLD_ENTRY_QUEST = "entry_quest";

    ConjureObject const* FindConjureObject(uint32 goEntry)
    {
        for (ConjureObject const& object : CONJURE_OBJECTS)
            if (object.GoEntry == goEntry)
                return &object;
        return nullptr;
    }
}

Order* BotPrepOrders::OpenOf(BotOrder::Board& board, ObjectGuid bot, PrepStep step, std::string_view hold)
{
    for (Order& order : board.Of(OrderKind::Prep))
        if (order.Bot == bot && order.Prep.Step == step && BotOrder::IsOpen(order.State) && (hold.empty() || order.Prep.Detail == hold))
            return &order;
    return nullptr;
}

Order& BotPrepOrders::Issue(BotOrder::Board& board, Player* bot, ObjectGuid party, PrepStep step, uint32 now, Order order)
{
    order.Kind = OrderKind::Prep;
    order.Bot = bot->GetGUID();
    order.BotName = bot->GetName();
    order.Party = party;
    order.Prep.Step = step;
    Order& issued = board.Issue(std::move(order), now);
    board.SetState(issued, OrderState::Accepted, Reason::None, now);
    return issued;
}

void BotPrepOrders::Close(BotOrder::Board& board, ObjectGuid bot, PrepStep step, OrderState state, Reason why, uint32 now)
{
    if (Order* const order = OpenOf(board, bot, step))
        board.SetState(*order, state, why, now);
}

BotPrepOrders::Party& BotPrepOrders::PartyOf(BotInstanceController& controller, Run const& run)
{
    return controller.PrepState().Parties[run.Group];
}

bool BotPrepOrders::FetchesToFight(BotInstanceController& controller, Run const& run)
{
    return run.Pull.OverlapPull && PartyOf(controller, run).OverlapFetched;
}

void BotPrepOrders::Plan(BotInstanceController& controller, InstanceMap* map)
{
    uint32 const now = getMSTime();
    BotOrder::Board& board = controller.OrderBoard();
    for (ObjectGuid const& groupGuid : controller.RunGroups())
        if (Run* const run = controller.FindRun(groupGuid); run && run->MapId == map->GetId())
        {
            UpdateLeftover(controller, map, *run, now);
            UpdateRest(controller, map, *run, now);
        }
    std::vector<std::pair<uint64, Reason>> over;
    for (Order const& order : std::as_const(board).Of(OrderKind::Prep))
    {
        if (!BotOrder::IsOpen(order.State))
            continue;
        if (!controller.FindRun(order.Party))
            over.emplace_back(order.Id, Reason::WindowClosed);
        else if (order.Prep.Step == PrepStep::Spot)
        {
            // A spot stands for its countdown and the grace after it.
            PrePullState const& prePull = controller.PrepState().Parties[order.Party].PrePull;
            if (!prePull.EndMs || int32(now - prePull.EndMs) > int32(PREPULL_SPOT_GRACE_MS))
                over.emplace_back(order.Id, order.Prep.UsedMs ? Reason::None : Reason::Deadline);
        }
        else if (order.Prep.Step == PrepStep::Hold && BotOrder::Diff(now, order.Prep.AskedMs) > int64(HOLD_ASK_GAP_MS))
            over.emplace_back(order.Id, Reason::NeedGone);
    }
    for (auto const& [id, why] : over)
        if (Order* const order = board.Find(id))
            board.SetState(*order, why == Reason::None ? OrderState::Landed : why == Reason::Deadline ? OrderState::Expired
                : OrderState::Cancelled, why, now);
    board.EraseIf([now](Order const& order)
    {
        return order.Kind == OrderKind::Prep && !BotOrder::IsOpen(order.State) && BotOrder::Diff(now, order.StateMs) > int64(KEEP_MS);
    });
    BotOrder::EmitChanges(board, map);
}

uint32 BotPrepOrders::LootStandMs(Run const& run, Player* bot)
{
    bool fighting = false;
    if (Group const* const group = bot->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMapId() == run.MapId
                && member->IsAlive() && FightsBesidesLeftover(run, member))
                fighting = true;
    return BotDungeonPrepRules::LootStandMs(run.PullRoute.KeyLevel != 0, fighting,
        uint32(std::clamp(sBotConfig->Dungeon.LootSeconds, 0, 300)) * 1000u);
}

bool BotPrepOrders::FightsBesidesLeftover(Run const& run, Player const* member)
{
    if (!member->IsInCombat() || run.Pull.Leftover.empty())
        return member->IsInCombat();
    for (auto const& [guid, reference] : member->GetCombatManager().GetPvECombatRefs())
        if (Unit const* const other = reference->GetOther(member); other && other->IsAlive() && !run.Pull.Leftover.count(guid))
            return true;
    return false;
}

bool BotPrepOrders::BossLimit(Player const* tank)
{
    bool dead = false;
    if (Group const* const group = tank->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const member = reference.GetSource(); member && member->GetMap() == tank->GetMap() && !member->IsAlive())
                dead = true;
    return BotPullApproach::BossLimit(dead, tank->GetHealthPct());
}

bool BotPrepOrders::FightsForErrand(Run const& run, Player const* member)
{
    return run.Pull.OverlapPull ? member->IsInCombat() : FightsBesidesLeftover(run, member);
}

namespace
{
    /// Whether the \a tank can pull \a boss now: no script and no carry holds it.
    template <typename Run>
    bool BossPullable(Player* tank, Run const& run, Creature* boss)
    {
        return boss->IsAlive() && !boss->IsInCombat() && !BotBossFloorOrders::Begun(run, boss) && !boss->IsImmuneToPC() && !boss->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE)
            && !boss->HasUnitFlag(UNIT_FLAG_UNINTERACTIBLE) && IsFightableHostile(tank, boss) && !BotCarryOrders::HoldsBoss(run, boss)
            && !InstanceBotInfo::Of(boss->GetInstanceScript()).GetBossAttackableInMs(boss);
    }

    /// Whether the \a tank may go to \a boss: it can pull it now, or the boss is attackable by the time it is there.
    template <typename Run>
    bool BossTaken(Player* tank, Run& run, Creature* boss, uint32 leadMs = 0)
    {
        return BossPullable(tank, run, boss) || (!BotBossFloorOrders::Begun(run, boss) && !BotCarryOrders::HoldsBoss(run, boss)
            && BotCarryOrders::LeavesForBoss(tank, run, boss, leadMs));
    }

    /// Whether a door that shuts as \a boss is pulled would leave \a tank or a creature of \a fighting outside.
    bool DoorParts(Player const* tank, Creature const* boss, std::vector<Creature*> const& fighting)
    {
        return BotBossFloorOrders::LeavesOutside(boss, tank, tank)
            || std::any_of(fighting.begin(), fighting.end(), [&](Creature const* creature) { return BotBossFloorOrders::LeavesOutside(boss, tank, creature); });
    }
}

namespace
{
    /// What the living creatures of \a fighting summon that is killed first.
    struct Summons
    {
        bool Summoner = false;  // one of them summons
        bool Summoned = false;  // a creature summoned so lives
        int32 NextMs = -1;      // to the next summon; below 0: not known of every summoner
    };

    template <typename Creatures>
    Summons SummonsOf(Creatures const& fighting)
    {
        Summons out;
        bool timed = true;
        for (Creature const* const creature : fighting)
        {
            if (!creature->IsAlive())
                continue;
            out.Summoned = out.Summoned || BotInstanceController::IsKillFirst(creature->GetMapId(), creature->GetEntry());
            int32 const scriptMs = InstanceBotInfo::Of(creature->GetInstanceScript()).GetNextSummonInMs(creature);
            if (scriptMs < 0 && !BotPullApproachOrders::SummonsKillFirst(creature))
                continue;
            int32 const ms = scriptMs >= 0 ? scriptMs : BotPullApproachOrders::NextSummonMs(creature);
            timed = timed && ms >= 0;
            out.NextMs = !out.Summoner ? ms : std::min(out.NextMs, ms);
            out.Summoner = true;
        }
        if (!timed)
            out.NextMs = -1;
        return out;
    }

    /// Whether the \a tank's next walk fetches the pack of a boss that its script makes attackable soon.
    template <typename Run>
    bool FetchesForComingBoss(Player* tank, Run const& run)
    {
        return std::any_of(run.Carry.Ready.begin(), run.Carry.Ready.end(), [&](auto const& ready)
        {
            Creature const* const boss = ready.second.IsEmpty() || run.Carry.Done.count(ready.first) ? nullptr : ObjectAccessor::GetCreature(*tank, ready.second);
            return boss && BotCarryRules::ComesSoon(InstanceBotInfo::Of(boss->GetInstanceScript()).GetBossAttackableInMs(boss));
        });
    }

    /// The seconds until the damage dealers have \a creature dead once the \a tank leaves, by their shares of the \a perSec it takes now
    /// (`BotCarryRules::DownBehindPuller`); below 0 when they do not. One that goes for the tank runs after it, out of the reach of those that stand.
    double DownWithoutTank(Player* tank, Creature const* creature, double perSec)
    {
        bool const follows = creature->GetVictim() == tank && !creature->IsSessile() && !creature->HasUnitState(UNIT_STATE_ROOT);
        std::vector<BotCarryRules::Striker> strikers;
        double all = 0.0;
        float const awayYdS = std::min(creature->GetSpeed(MOVE_RUN), BotPaceOrders::FootSpeed(tank));
        for (GroupReference const& reference : tank->GetGroup()->GetMembers())
        {
            Player* const member = reference.GetSource();
            BotAI const* const ai = member && member->IsInMap(tank) && member->IsAlive() ? dynamic_cast<BotAI const*>(member->GetAI()) : nullptr;
            double const rate = ai ? double(ai->FightDamageRate()) : 0.0;
            all += rate;
            // The healer goes with the tank.
            if (rate <= 0.0 || member == tank || sBotRotationMgr->IsPartyHealer(member))
                continue;
            BotAI::CombatPosture const posture = BotAI::ResolveCombatPosture(member);
            bool const melee = posture == BotAI::CombatPosture::Melee;
            strikers.push_back({ rate, !follows ? std::numeric_limits<double>::infinity() : BotCarryRules::ReachSec(melee, member->GetDistance(creature),
                melee ? NOMINAL_MELEE_RANGE : BotAI::PostureReach(member, posture), BotPaceOrders::FootSpeed(member), awayYdS) });
        }
        if (all <= 0.0)
            return -1.0;
        for (BotCarryRules::Striker& striker : strikers)
            striker.PerSec *= perSec / all;
        return BotCarryRules::DownBehindPuller(double(creature->GetHealth()), std::move(strikers));
    }
}

bool BotPrepOrders::SummonedBeside(Player* tank)
{
    std::vector<Creature const*> fighting;
    for (auto const& [guid, reference] : tank->GetCombatManager().GetPvECombatRefs())
        if (Creature const* const creature = reference->GetOther(tank)->ToCreature())
            fighting.push_back(creature);
    Summons const summons = SummonsOf(fighting);
    return summons.Summoner && summons.Summoned;
}

bool BotPrepOrders::BossHolds(BotInstanceController& controller, Player* tank, Run& run, Creature const* boss, std::vector<Creature*> const& fighting,
    double& killSec, double* chance)
{
    uint32 const key = run.PullRoute.KeyLevel ? run.PullRoute.KeyLevel : 2;
    BotGatherCapacity::BossFit const fit = BotGatherCapacity::FitsBoss(controller, tank, run, fighting, boss, tank->GetExactDist2d(boss) / OVERLAP_WALK_YD_S, false);
    killSec = fit.KillSec;
    if (chance)
        *chance = fit.Chance;
    Summons const summons = SummonsOf(fighting);
    // A pack the guide's plan brings to this boss, and nothing else beside it.
    bool const planned = std::all_of(fighting.begin(), fighting.end(), [&](Creature const* creature)
        { return !creature->IsAlive() || BotCarryOrders::IntoOf(run, creature) == boss->GetEntry(); });
    double const maxChance = planned ? std::max<double>(BotCarryRules::BESIDE_MAX_CHANCE, sBotConfig->Dungeon.CarriedBossMaxChance) : BotCarryRules::BESIDE_MAX_CHANCE;
    if (!fit.Waits && BotCarryRules::BeginsBeside(fit.Fits, summons.Summoner, fit.Chance,
        BotCarryRules::SummonsNoMore(summons.Summoner && summons.Summoned, summons.NextMs, fit.KillSec), maxChance))
        return true;
    if (PartyOf(controller, run).OverlapTooHeavy.insert(boss->GetGUID()).second)
        RunRow("pull", "leftover", tank, run.Group, run.InstanceId).Str("result", "too_heavy").UInt("boss", boss->GetEntry())
            .UInt("key_level", key).UInt("creatures", uint32(fighting.size())).Real("proj_kill_s", fit.KillSec).Real("chance", fit.Chance)
            .Real("tank_chance", fit.TankChance).Real("added_chance", fit.Added).Real("saved_s", fit.SavedSec).Bool("waits", fit.Waits).Real("spare_s", fit.SpareSec).Real("max_chance", maxChance).Bool("summoner", summons.Summoner).Int("next_summon_ms", summons.NextMs).Emit();
    return false;
}

float BotPrepOrders::BossStartSec(BotInstanceController& controller, Player* tank, Run& run)
{
    BotDungeonRoute::Route const* const route = BotPullerOrders::RunRoute(tank, run);
    InstanceScript const* const script = tank->GetInstanceScript();
    if (!route || !run.Guide || !script)
        return 0.0f;
    uint32 startMs = 0;
    bool encounter = false;
    for (BotDungeonRoute::Pull const& pull : route->Pulls)
        for (uint64 const spawn : pull.Spawns)
        {
            auto const range = tank->GetMap()->GetCreatureBySpawnIdStore().equal_range(spawn);
            for (auto it = range.first; it != range.second; ++it)
                if (Creature const* const boss = it->second; boss && boss->IsInWorld() && boss->IsAlive() && !boss->IsInCombat()
                    && tank->GetExactDist2d(boss) <= sBotConfig->Dungeon.OverlapPullYards)
                    if (uint32 const inMs = InstanceBotInfo::Of(script).GetBossAttackableInMs(boss); inMs > startMs)
                    {
                        startMs = inMs;
                        encounter = IsEncounterBoss(boss);
                    }
        }
    if (!startMs)
        return 0.0f;
    // The pull the party fights is none before it. An encounter boss may be brought to that fight (`NextBeside`): it is not walked to meanwhile.
    std::vector<std::vector<Creature*>> pending;
    return BotPullerOrders::PendingRoutePulls(controller, tank, run, *route, pending, /*waiting=*/!encounter).empty() ? startMs / 1000.0f : 0.0f;
}

BotPrepOrders::BesideAnswer BotPrepOrders::NextBeside(BotInstanceController& controller, Player* tank, Run& run,
    std::vector<Creature*> const& fighting, BotDungeonPrepRules::Leftover const& left)
{
    BesideAnswer answer;
    auto const refuse = [&answer](uint32 number, char const* why)
    {
        answer.Why += Trinity::StringFormat("{}{}:{}", answer.Why.empty() ? "" : ",", number, why);
    };
    BotDungeonRoute::Route const* const route = BotPullerOrders::RunRoute(tank, run);
    if (!route || !run.Guide)
        return answer;
    std::vector<std::vector<Creature*>> creatures;
    // A pull the party already fights whole is the fight, not the next pull.
    std::vector<std::size_t> pending = BotPullerOrders::PendingRoutePulls(controller, tank, run, *route, creatures, true);
    if (BotPassageOrders::Cut(controller, tank, run, *route, pending))
    {
        refuse(0, "passage");
        // The passage begins where the party walks once the fight is over: the puller walks there while its last creatures die.
        answer.Yd = BotPassageOrders::DueYd(controller, tank, run);
        answer.Far = answer.Yd > 0.0f;
        return answer;
    }
    float const linkYd = std::max(10.0f, sWorld->getFloatConfig(CONFIG_CREATURE_FAMILY_ASSISTANCE_RADIUS));
    std::vector<Creature*> waiting;
    std::vector<BotDungeonPrepRules::Waiting> spots;
    for (auto const& [spawnId, creature] : tank->GetMap()->GetCreatureBySpawnIdStore())
        if (creature && creature->IsInWorld() && creature->IsAlive() && !creature->IsInCombat() && !creature->IsCritter()
            && IsFightableHostile(tank, creature))
        {
            waiting.push_back(creature);
            spots.push_back({ creature->GetPositionX(), creature->GetPositionY(), reinterpret_cast<std::uintptr_t>(creature->GetFormation()) });
        }

    // Whether the straight way to \a to wakes none of the waiting creatures but those that come along.
    auto const wayClear = [&](Creature const* to, std::vector<bool> const& comes)
    {
        std::vector<BotDungeonRoute::Threat> threats;
        for (std::size_t i = 0; i < waiting.size(); ++i)
            if (!comes[i])
                threats.push_back({ waiting[i]->GetPositionX(), waiting[i]->GetPositionY(), AggroRadius(waiting[i], tank) + BotWayRules::MARGIN_YD, 1 });
        return !BotDungeonRoute::ApproachCost(tank->GetPositionX(), tank->GetPositionY(), to->GetPositionX(), to->GetPositionY(), threats);
    };
    // The boss can be pulled and the party is projected to live with it beside the creatures it fights (\a bossWhy: what refused it).
    char const* bossWhy = "";
    auto const bossFits = [&](Creature* const candidate)
    {
        answer.HealerManaNeed = BotDungeonPrepRules::BossManaNeed(BotGatherCapacity::DemandOf(controller, tank, run, candidate, fighting));
        uint32 carried = 0, others = 0;
        for (Creature const* const creature : fighting)
            if (creature->IsAlive())
                ++(BotCarryOrders::IntoOf(run, creature) == candidate->GetEntry() ? carried : others);
        // The puller walks to the boss while the last ones die, as to any pull; it does not pull him beside them.
        if (BotFinish::BossWaits(carried, others))
        {
            bossWhy = "boss_left";
            answer.Far = true;
            answer.Yd = tank->GetExactDist2d(candidate);
            return false;
        }
        bossWhy = left.HealerManaPct < answer.HealerManaNeed ? "boss_healer" : !BossTaken(tank, run, candidate, BotCarryRules::MEMBERS_LEAD_MS) ? "boss_closed"
            : DoorParts(tank, candidate, fighting) ? "boss_door" : !BossHolds(controller, tank, run, candidate, fighting, answer.KillSec, &answer.Chance) ? "boss_projection" : "";
        // Asked last: the members go to the boss's floor from the first question on.
        if (!*bossWhy)
            switch (BotBossFloorOrders::Ask(tank, run, candidate, getMSTime()))
            {
                case BotBossFloorRules::Answer::Begins:
                    break;
                case BotBossFloorRules::Answer::Waits:
                    bossWhy = "boss_floor";
                    break;
                case BotBossFloorRules::Answer::Refused:
                    bossWhy = "boss_floor_none";
                    break;
            }
        // The members are on their way ahead of the puller, which leaves in its own time.
        if (!*bossWhy && !BossTaken(tank, run, candidate))
            bossWhy = "boss_soon";
        // Every creature is inside the boss's door: a member still out is called in.
        if (!*bossWhy && BotBossFloorOrders::AskDoor(tank, run, candidate, getMSTime()) != BotBossFloorRules::Answer::Begins)
            bossWhy = "boss_door_member";
        return !*bossWhy;
    };

    // The creature whose death ends the hazard is killed with the puller there; dead before the hazard comes again, it meets nobody.
    uint32 untilHazardMs = 0;
    Creature const* const ender = BotShelterOrders::EnderAmong(tank, fighting, untilHazardMs);
    double enderSec = -1.0;
    if (ender)
        if (auto const& samples = PartyOf(controller, run).Fighting; samples.contains(ender->GetGUID()))
            if (Party::LeftoverSample const& sample = samples.at(ender->GetGUID()); sample.Samples >= LEFTOVER_SAMPLES && sample.Rate > 0.0)
                enderSec = double(sample.Health) / sample.Rate;

    // No route pull is left before the guide's kill: its boss itself may come.
    if (pending.empty())
    {
        BotGuideStep const* const step = BotGuideWalkOrders::CurrentGuideStep(run);
        // The gate of a boss that is attackable at a known moment is as good as reached.
        auto const comesFree = [&](uint32 entry)
        {
            Creature* const candidate = tank->FindNearestCreature(entry, sBotConfig->Dungeon.OverlapPullYards);
            return candidate && candidate->IsImmuneToPC() && WaitsHostile(tank, candidate, BotWayRules::WAKES_SOON_MS) && IsEncounterBoss(candidate);
        };
        std::vector<uint32> const bosses = step && step->Action == BotGuideAction::Kill ? step->NpcEntries() : std::vector<uint32>();
        if (!step || step->Action != BotGuideAction::Kill
            || (BotGateOrders::Pending(controller, tank, run, *step) && std::none_of(bosses.begin(), bosses.end(), comesFree)))
        {
            refuse(0, "none_left");
            return answer;
        }
        // A creature that starts its fight once a member comes to it is the next one: the puller walks to it while the last creatures die.
        if (BossStartSec(controller, tank, run) > 0.0f)
        {
            refuse(0, "opener");
            return answer;
        }
        for (uint32 const entry : bosses)
        {
            Creature* const candidate = tank->FindNearestCreature(entry, sBotConfig->Dungeon.OverlapPullYards);
            if (!candidate || !IsEncounterBoss(candidate))
                continue;
            if (candidate->IsImmuneToPC() && comesFree(entry))
            {
                if (!BotCarryOrders::LeavesForBoss(tank, run, candidate, BotCarryRules::MEMBERS_LEAD_MS))
                {
                    refuse(Run::PullState::OVERLAP_BOSS, "boss_wakes");
                    return answer;
                }
                waiting.push_back(candidate);
                spots.push_back({ candidate->GetPositionX(), candidate->GetPositionY(), reinterpret_cast<std::uintptr_t>(candidate->GetFormation()) });
            }
            std::size_t const seed = std::size_t(std::find(waiting.begin(), waiting.end(), candidate) - waiting.begin());
            std::vector<bool> comes(waiting.size());
            for (std::size_t const i : BotDungeonPrepRules::ComesWith(spots, seed, linkYd))
                comes[i] = true;
            char const* const why = seed == waiting.size() ? "boss_closed" : !wayClear(candidate, comes) ? "boss_way"
                : BotPatrolOrders::WalkMeets(tank, run, candidate->GetPositionX(), candidate->GetPositionY()) ? "boss_patrol"
                : ender && !BotShelterPlan::FetchesBesideEnder(enderSec, tank->GetExactDist2d(candidate) / OVERLAP_WALK_YD_S, true) ? "boss_ends_wind"
                : BotShelterOrders::WindMeets(tank, candidate) ? "boss_wind" : bossFits(candidate) ? "" : bossWhy;
            if (*why)
            {
                refuse(Run::PullState::OVERLAP_BOSS, why);
                return answer;
            }
            answer.Yd = tank->GetExactDist2d(candidate);
            answer.Creatures = uint32(std::count(comes.begin(), comes.end(), true));
            answer.Boss = candidate->GetGUID();
            answer.Pull = Run::PullState::OVERLAP_BOSS;
            return answer;
        }
        refuse(0, "none_left");
        return answer;
    }

    BotDungeonRoute::Pull const& pull = route->Pulls[pending.front()];
    std::vector<Creature*> const& pullCreatures = creatures.front();
    auto const ofPull = [&](Creature const* creature) { return std::find(pullCreatures.begin(), pullCreatures.end(), creature) != pullCreatures.end(); };
    BotDungeonPrepRules::NextPull next;
    // A carried pull whose boss can be pulled is fetched to the last creatures of the fight, with every other pull carried into that boss.
    uint32 const into = BotDungeonRoute::CarriedInto(pull, run.PullRoute.KeyLevel);
    next.Carried = into && !BotCarryOrders::ReadyBoss(tank, run, into);
    std::size_t seed = waiting.size();
    for (std::size_t i = 0; i < waiting.size(); ++i)
        if (ofPull(waiting[i]) && (seed == waiting.size() || tank->GetExactDist2d(waiting[i]) < tank->GetExactDist2d(waiting[seed])))
            seed = i;
    next.Living = seed < waiting.size();
    if (!next.Living || next.Carried)
    {
        refuse(pull.Number, next.Carried ? "carried" : "none_waits");
        return answer;
    }
    // The pack of its nearest creature, and the rest of the route pull: the gather that brings it takes it whole.
    std::vector<Creature*> pack;
    std::vector<bool> comes(waiting.size());
    for (std::size_t const i : BotDungeonPrepRules::ComesWith(spots, seed, linkYd))
    {
        pack.push_back(waiting[i]);
        comes[i] = true;
    }
    auto const bossOf = std::find_if(pack.begin(), pack.end(), [](Creature const* creature) { return IsEncounterBoss(creature); });
    Creature* const packBoss = bossOf != pack.end() ? *bossOf : nullptr;
    for (std::size_t i = 0; i < waiting.size(); ++i)
        if (!comes[i] && (ofPull(waiting[i]) || (into && BotCarryOrders::IntoOf(run, waiting[i]) == into)))
            pack.push_back(waiting[i]);

    float const maxYd = sBotConfig->Dungeon.OverlapPullYards;
    next.Boss = packBoss != nullptr;
    next.LustAlone = BotDungeonPrepRules::KeepsLustAlone(pull.Spawns.size(),
        BotInstanceController::KeystoneLustPull(run.MapId, run.PullRoute.RouteId, pack.front()->GetSpawnId()) != 0);
    next.Yd = answer.Yd = tank->GetExactDist2d(pack.front());
    next.BossHolds = packBoss && next.Yd <= maxYd && bossFits(packBoss);
    next.PatrolMeets = next.Yd <= maxYd && BotPatrolOrders::WalkMeets(tank, run, pack.front()->GetPositionX(), pack.front()->GetPositionY());
    if (!BotDungeonPrepRules::ComesBeside(next, maxYd))
    {
        answer.Far = answer.Far || next.Yd > maxYd;
        refuse(pull.Number, next.Yd > maxYd ? "far" : packBoss && !next.BossHolds ? (*bossWhy ? bossWhy : "boss") : next.LustAlone ? "lust_alone" : "patrol");
        return answer;
    }
    answer.Creatures = uint32(pack.size());
    answer.Head = pack.front();
    std::size_t living = 0;
    // The way the puller walks round what it must not wake is measured, not the straight line: a long one leaves the party to the fight without
    // its tank, and a patrol comes to it on the way out or back.
    auto const fetchWhy = [&]() -> char const*
    {
        if (fighting.empty())
            return "";
        std::vector<ObjectGuid> guids;
        for (Creature const* const creature : pack)
            guids.push_back(creature->GetGUID());
        std::vector<BotPatrolRules::Point> const& way = BotPullApproachOrders::WayTo(tank, run, pack.front(), guids);
        return !BotDungeonPrepRules::FetchHolds(BotPatrolRules::LengthOf(way), maxYd, living) ? "way_far"
            : !way.empty() && BotPatrolOrders::FetchMeets(tank, run, way) ? "way_patrol" : "";
    };
    std::string why;
    for (Creature const* const creature : fighting)
        if (creature->IsAlive())
        {
            ++living;
            answer.FoughtHealth += creature->GetHealthPct() / 100.0;
        }
    // The creatures left are dead by the hands of those who stay with them before the pack stands at the party.
    auto const endsBefore = [&]()
    {
        answer.EndSec = BotGatherCapacity::EndSec(tank, fighting);
        return !living || BotFinish::EndsBeforePack(answer.EndSec, answer.ArriveSec) || BotFinish::LeavesLastOne(BotGatherCapacity::EndSec(tank, fighting, true));
    };
    // What the commit would gather is what is asked: the whole of it, or the part the party takes beside this fight. A pack of no chain is asked alone.
    auto const drawnWhy = [&]() -> std::string
    {
        BotGatherCapacity::Asked asked;
        asked.Fighting = fighting;
        if (BotPullApproachOrders::AskGather(controller, tank, run, pack, getMSTime(), asked))
        {
            answer.KillSec = asked.KillSec;
            answer.SurvSec = asked.SurvSec;
            answer.Chance = asked.Chance;
            answer.FoughtSec = asked.FoughtSec;
            answer.ArriveSec = asked.ArriveSec;
            if (asked.Taken.empty())
                return asked.Why.empty() ? "none_waits" : asked.Why;
            if (!endsBefore())
                return "left_lives";
            answer.Creatures = uint32(asked.Taken.size());
            return "";
        }
        bool partySpikes = false;
        BotGatherCapacity::EitherWay together;
        bool const fits = BotGatherCapacity::FitsBeside(controller, tank, run, fighting, pack, answer.KillSec, nullptr, &answer.SurvSec, &partySpikes, &together);
        answer.Chance = together.Chance;
        answer.Added = together.Added;
        answer.SavedSec = together.SavedSec;
        answer.SpareSec = together.SpareSec;
        answer.ShareSec = together.ShareSec;
        answer.FoughtSec = together.FoughtSec;
        answer.ArriveSec = together.ArriveSec;
        bool const carried = BotCarryOrders::IntoOf(run, pack.front()) != 0;
        answer.Fetched = !carried && !BotDungeonPrepRules::FoughtHolds(together.FoughtSec, living, together.ArriveSec, answer.Yd)
            && BotDungeonPrepRules::FetchedToFight(together.Passes, together.ArriveSec, together.SavedSec);
        if (answer.Fetched)
            return together.Waits ? "spare" : "";
        if (!BotDungeonPrepRules::LeavesFought(carried, together.FoughtSec, living, together.ArriveSec, answer.Yd))
            return "fought";
        if (!carried && !endsBefore())
            return "left_lives";
        if (!fits || (!together.Passes
            && !BotDungeonPrepRules::WeighsPastLimit(living, BotDungeonPrepRules::NearlyDead(together.FoughtSec, together.ArriveSec, answer.Yd))))
            return partySpikes ? "party_spikes" : "projection";
        if (carried)
            return "";
        // The key has the seconds to end this fight first, when there is one to end (`BotDungeonPrepRules::MayEndFirst`).
        return together.Waits && BotDungeonPrepRules::MayEndFirst(living, BotDungeonPrepRules::NearlyDead(together.FoughtSec, together.ArriveSec, answer.Yd), together.Passes)
            ? "spare" : "";
    };
    if (ender && !BotShelterPlan::FetchesBesideEnder(enderSec, answer.Yd / OVERLAP_WALK_YD_S, packBoss != nullptr))
        why = "ends_wind";
    else if (!(ender && BotShelterPlan::EndsBefore(enderSec, untilHazardMs)) && BotShelterOrders::WindMeets(tank, pack.front(), 0,
        BotPullApproach::FetchReachYd(run.PullRoute.KeyLevel, BotTankTools::GatherTag(tank).RangeYd)))
        why = "wind";
    else if (packBoss)
        answer.Boss = packBoss->GetGUID();
    else if (!BotDungeonPrepRules::OverlapSizeHolds(BotGatherCapacity::LivingAtArrival(controller, tank, run, fighting, pack.front()), pack.size()))
        why = "too_many";
    else if (char const* const fetch = fetchWhy(); *fetch)
        why = fetch;
    else if (std::string const drawn = drawnWhy(); !drawn.empty())
        why = drawn;
    else if (!BotDungeonPrepRules::HealerLasts(left.HealerManaPct, answer.KillSec))
        why = "healer_mana";
    if (!why.empty())
        refuse(pull.Number, why.c_str());
    else
        answer.Pull = pull.Number;
    return answer;
}

namespace
{
    /// The row of a boss brought to a fight: the creatures of that fight still alive at the boss's first strike, and their health.
    template <typename Run>
    void RowBossJoined(Player* tank, Run const& run, uint32 now)
    {
        uint32 living = 0;
        double health = 0.0, full = 0.0;
        for (ObjectGuid const& guid : run.Pull.Leftover)
            if (Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid); creature && creature->IsAlive())
            {
                ++living;
                health += double(creature->GetHealth());
                full += double(creature->GetMaxHealth());
            }
        Creature const* const boss = ObjectAccessor::GetCreature(*tank, run.Pull.OverlapBoss);
        RunRow("pull", "leftover", tank, run.Group, run.InstanceId).Str("result", "boss_joined").UInt("pull_n", run.Pulls)
            .UInt("entry", boss ? boss->GetEntry() : 0).Str("name", boss ? boss->GetName() : std::string()).UInt("creatures", living)
            .Real("health", health).Real("health_pct", full > 0.0 ? 100.0 * health / full : 0.0)
            .Real("seconds", getMSTimeDiff(run.Pull.LeftoverSinceMs, now) / 1000.0).Real("tank_hp_pct", tank->GetHealthPct()).Emit();
    }
}

namespace
{
    /// Whether the next pull waits for a member a prison holds (`BotHeldMember::KeepsPull`).
    bool KeptByMember(BotPrepOrders::Party& party, Player const* tank, uint32 now)
    {
        bool held = false;
        for (GroupReference const& reference : tank->GetGroup()->GetMembers())
            if (Player const* const member = reference.GetSource(); member && member != tank && member->IsInWorld() && member->IsAlive() && member->GetMap() == tank->GetMap())
                held = held || BotPullApproachOrders::Imprisoned(member);
        if (!held)
            party.LeftSinceMs = 0;
        else if (!party.LeftSinceMs)
            party.LeftSinceMs = now ? now : 1;
        return BotHeldMember::KeepsPull(held, held ? getMSTimeDiff(party.LeftSinceMs, now) : 0);
    }
}

void BotPrepOrders::UpdateLeftover(BotInstanceController& controller, InstanceMap* map, Run& run, uint32 now)
{
    float const withinSec = sBotConfig->Dungeon.WalkOnLeftoverSeconds;
    Party& party = PartyOf(controller, run);
    Player* const tank = ObjectAccessor::GetPlayer(map, run.Tank);
    Group* const group = tank ? tank->GetGroup() : nullptr;

    auto const over = [&](char const* result)
    {
        if (tank)
            RunRow("pull", "leftover", tank, run.Group, run.InstanceId).Str("result", result).UInt("pull_n", run.Pulls)
                .UInt("creatures", run.Pull.Leftover.size()).UInt("route_pull", run.Pull.OverlapPull)
                .Real("seconds", getMSTimeDiff(run.Pull.LeftoverSinceMs, now) / 1000.0)
                .Str("held_by", run.Pull.OverlapPull ? run.Pull.OverlapHeld : std::string())
                .Real("tank_hp_pct", tank->GetHealthPct()).Emit();
        // A boss that was not brought is pulled later as any other: after its countdown.
        if (PrePullState& prePull = party.PrePull; !run.Pull.OverlapBoss.IsEmpty() && prePull.Done == run.Pull.OverlapBoss
            && std::find(run.Pack.begin(), run.Pack.end(), run.Pull.OverlapBoss) == run.Pack.end())
            prePull.Done.Clear();
        run.Pull.OverlapHeld.clear();
        run.Pull.Leftover.clear();
        run.Pull.LeftoverSinceMs = 0;
        run.Pull.OverlapPull = 0;
        run.Pull.OverlapBoss.Clear();
    };
    // The creatures the party still fights and the pull brought to them are one pack: it is cleared when both are dead.
    auto const join = [&]()
    {
        for (ObjectGuid const& guid : BotDungeonPrepRules::JoinsPack(run.Pack, run.Pull.Leftover, [map](ObjectGuid const& other)
            { Creature const* const creature = map->GetCreature(other); return creature && creature->IsAlive(); }))
        {
            run.Pack.push_back(guid);
            run.PackAlive[guid] = true;
            run.Pull.PackHealth[guid] = map->GetCreature(guid)->GetHealth();
        }
    };
    std::erase_if(run.Pull.Finish, [map](ObjectGuid const& guid)
    {
        Creature const* const creature = map->GetCreature(guid);
        return !creature || !creature->IsAlive() || !creature->IsInCombat();
    });
    if (!run.Pull.Leftover.empty())
    {
        if (!tank || !tank->IsAlive() || run.Wipe || run.Ending || run.Recovery.Active)
            over("fight_death");
        else if (std::none_of(run.Pull.Leftover.begin(), run.Pull.Leftover.end(), [map](ObjectGuid const& guid)
            { Creature const* const creature = map->GetCreature(guid); return creature && creature->IsAlive(); }))
            over("dead");
        else if (run.Pull.OverlapPull)
        {
            using BotDungeonPrepRules::Overlap;
            bool const committed = run.Pulls > run.Pull.OverlapPulls && !run.Pack.empty() && !run.Pull.PackClearedLogged;
            bool const drawing = run.Chain.ChainGathering || run.Pull.Walk != Run::PullState::WalkPlanState::None;
            bool const fights = std::any_of(run.Pack.begin(), run.Pack.end(), [&](ObjectGuid const& guid)
                { return !run.Pull.Leftover.count(guid) && BotWakeGate::FightsParty(map->GetCreature(guid), group); });
            switch (BotDungeonPrepRules::OverlapOf(committed, drawing, committed && fights, !run.Pull.OverlapBoss.IsEmpty(), BossLimit(tank), getMSTimeDiff(run.Pull.LeftoverSinceMs, now),
                run.Pull.OverlapPickMs, OVERLAP_MAX_MS))
            {
                case Overlap::Goes:
                    break;
                case Overlap::Joined:
                    join();
                    // The creatures left are carried into the boss: the members strike it and they die to the cleave.
                    if (!run.Pull.OverlapBoss.IsEmpty())
                    {
                        RowBossJoined(tank, run, now);
                        run.Carry.Boss = run.Pull.OverlapBoss;
                        run.Carry.Carried = run.Pull.Leftover;
                        run.Carry.PulledMs = now ? now : 1;
                    }
                    over("joined");
                    break;
                case Overlap::NoPull:
                    party.OverlapRetryMs = now ? now : 1;
                    // The boss that was not reached is no pack in hand: the fight left is.
                    if (committed)
                        BotPullerOrders::LetGo(controller, run, OrderState::Missed, Reason::NoOutcome, now);
                    over("no_pull");
                    break;
                case Overlap::Long:
                    party.OverlapRetryMs = now ? now : 1;
                    if (committed)
                        join();
                    over("overlap_long");
                    break;
            }
        }
        else if (uint32 const leftMs = getMSTimeDiff(run.Pull.LeftoverSinceMs, now); leftMs >= party.LeftoverMaxMs
            && !BotGateOrders::KeepsLeftover(controller, map, run, leftMs))
            over("fight_long");
        return;
    }

    float const overlapYd = sBotConfig->Dungeon.OverlapPullYards;
    if (withinSec <= 0.0f && overlapYd <= 0.0f)
        return;
    BotDungeonPrepRules::AskView view;
    view.Keystone = run.PullRoute.KeyLevel != 0;
    view.Guided = bool(run.Guided);
    view.Ends = run.Wipe || run.Ending;
    view.Enters = bool(run.Entry);
    view.Tank = tank && tank->IsAlive() && group;
    view.Pack = !run.Pack.empty();
    view.Cleared = run.Pull.PackClearedLogged;
    view.Recovers = run.Recovery.Active;
    view.Gathers = run.Chain.ChainGathering;
    view.Walks = run.Pull.Walk != Run::PullState::WalkPlanState::None;
    if (char const* const why = BotDungeonPrepRules::NotAsked(view); *why)
    {
        party.Fighting.clear();
        party.FightingMs = 0;
        // A row at each change of what keeps the question unasked, in a keystone run.
        if (party.OverlapWhy != why && tank && view.Keystone)
            RunRow("pull", "leftover", tank, run.Group, run.InstanceId).Str("result", "not_asked").Str("why", why).UInt("pull_n", run.Pulls).Emit();
        party.OverlapWhy = why;
        return;
    }
    if (!group)
        return;
    uint32 const sinceMs = party.FightingMs ? getMSTimeDiff(party.FightingMs, now) : 0;
    if (party.FightingMs && sinceMs < LEFTOVER_SAMPLE_MS)
        return;
    party.FightingMs = now ? now : 1;

    BotDungeonPrepRules::Leftover left;
    std::set<Creature*> fighting;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMap() != map)
            continue;
        if (!member->IsAlive())
        {
            left.Dead = true;
            continue;
        }
        if (member == tank)
            left.TankPct = member->GetHealthPct();
        else
            left.LowestPct = std::min(left.LowestPct, member->GetHealthPct());
        if (!IsRealPlayer(member) && sBotRotationMgr->IsPartyHealer(member))
        {
            left.HealersReady = left.HealersReady && sBotRotationMgr->IsReadyForCombat(member);
            left.HealerManaPct = std::min(left.HealerManaPct, member->GetPowerPct(POWER_MANA));
        }
        left.RealPlayer = left.RealPlayer || IsRealPlayer(member);
        for (auto const& [guid, combat] : member->GetCombatManager().GetPvECombatRefs())
            if (Creature* const creature = combat->GetOther(member)->ToCreature(); creature && creature->IsAlive()
                && !creature->IsControlledByPlayer() && IsFightableHostile(member, creature) && BotWakeGate::AnswersFight(creature))
                fighting.insert(creature);
    }
    for (ObjectGuid const& guid : run.Pack)
        if (Creature* const creature = map->GetCreature(guid); creature && creature->IsAlive() && !fighting.count(creature)
            && IsFightableHostile(tank, creature))
            ++left.NotFighting;

    // A summon has no spawn: it is its summoner's.
    left.Overrun = BotDungeonPrepRules::Overruns(uint32(std::count_if(fighting.begin(), fighting.end(),
        [&](Creature const* creature) { return creature->GetSpawnId() && run.Pull.AddsSeen.count(creature->GetGUID()); })), run.Deaths - run.Pull.DeathsBefore);

    Summons const summons = SummonsOf(fighting);
    // What the tank leaves for the pack of a boss that comes soon stands far from where it is by then: it has to be dead without its strikes. So has
    // one that summons creatures killed first: alive at its next summon it burns a party that is on its way to the tank.
    bool const withoutTank = summons.Summoner || FetchesForComingBoss(tank, run);
    std::map<ObjectGuid, Party::LeftoverSample> samples;
    double healthSum = 0.0, deathSec = 0.0;
    for (Creature* const creature : fighting)
    {
        ++left.Creatures;
        left.OffTank += BotDungeonPrepRules::OffTank(creature->GetVictim() != nullptr, creature->GetVictim() == tank, creature->IsSessile(),
            creature->GetVictim() && BotCarryOrders::IntoOf(run, creature) && !creature->IsWithinMeleeRange(creature->GetVictim())) ? 1 : 0;
        left.Boss = left.Boss || IsEncounterBoss(creature);
        Party::LeftoverSample sample;
        // A shield is part of what the party still has to strike down: without it a shielded creature seems to lose nothing.
        sample.Health = uint64(BotGatherCapacity::HealthLeft(creature));
        healthSum += double(sample.Health);
        if (auto const it = party.Fighting.find(creature->GetGUID()); it != party.Fighting.end())
        {
            double const lost = it->second.Health > sample.Health ? double(it->second.Health - sample.Health) : 0.0;
            // A shield cast since the last sample hides what was lost in it.
            sample.Rate = sample.Health > it->second.Health && it->second.Samples ? it->second.Rate
                : BotDungeonPrepRules::SmoothedRate(it->second.Rate, it->second.Samples == 0, lost, sinceMs);
            sample.Samples = it->second.Samples + 1;
        }
        if (sample.Samples < LEFTOVER_SAMPLES || sample.Rate <= 0.0)
            deathSec = -1.0;
        else if (deathSec >= 0.0)
        {
            double const sec = withoutTank ? DownWithoutTank(tank, creature, sample.Rate) : double(sample.Health) / sample.Rate;
            deathSec = sec < 0.0 ? -1.0 : std::max(deathSec, sec);
        }
        samples.emplace(creature->GetGUID(), sample);
    }
    left.DeathSec = deathSec;
    party.Fighting = std::move(samples);
    if (KeptByMember(party, tank, now))
    {
        if (party.OverlapWhy != "member_held")
            RunRow("pull", "leftover", tank, run.Group, run.InstanceId).Str("result", "refused").Str("why", "member_held").UInt("pull_n", run.Pulls)
                .UInt("creatures", left.Creatures).Real("lowest_hp_pct", left.LowestPct).Real("tank_hp_pct", left.TankPct).Emit();
        party.OverlapWhy = "member_held";
        return;
    }
    BesideAnswer answer;
    // A boss that turns on the party by a script starts while the last creatures die.
    float walkOnSec = left.DeathSec > double(withinSec) ? BotDungeonPrepRules::WalkOnSec(withinSec, BossStartSec(controller, tank, run)) : withinSec;
    // Whether the puller goes \a yd from what the fight summons and back.
    auto const leavesSummoner = [&](float yd)
    {
        return BotCarryRules::LeavesSummoner(summons.Summoner, summons.Summoned, summons.NextMs, left.DeathSec, yd < 0.0f ? -1.0 : 2.0 * yd / OVERLAP_WALK_YD_S);
    };
    if (!BotDungeonPrepRules::LeavesLeftover(left, walkOnSec) || !leavesSummoner(-1.0f))
    {
        if (overlapYd <= 0.0f || (party.OverlapAskMs && getMSTimeDiff(party.OverlapAskMs, now) < OVERLAP_ASK_MS))
            return;
        // A row at each change of what keeps the next pull from the fight.
        auto const refused = [&](std::string why)
        {
            if (why == party.OverlapWhy)
                return;
            party.OverlapWhy = std::move(why);
            RunRow("pull", "leftover", tank, run.Group, run.InstanceId).Str("result", "refused").Str("why", party.OverlapWhy).UInt("pull_n", run.Pulls)
                .UInt("creatures", left.Creatures).UInt("beside", answer.Creatures).Real("beside_yd", answer.Yd).Real("proj_kill_s", answer.KillSec)
                .Real("proj_survival_s", answer.SurvSec).Real("chance", answer.Chance).Real("added_chance", answer.Added).Real("saved_s", answer.SavedSec).Real("spare_s", answer.SpareSec).Real("spare_share_s", answer.ShareSec).Real("fought_health", answer.FoughtHealth).Real("fought_s", std::isfinite(answer.FoughtSec) ? answer.FoughtSec : -1.0).Real("arrive_s", answer.ArriveSec).Real("end_s", std::isfinite(answer.EndSec) ? answer.EndSec : -1.0).Real("healer_mana_pct", left.HealerManaPct).Real("healer_mana_need", answer.HealerManaNeed).Real("tank_hp_pct", left.TankPct)
                .Real("lowest_hp_pct", left.LowestPct).UInt("off_tank", left.OffTank).UInt("not_fighting", left.NotFighting).Emit();
        };
        if (party.OverlapRetryMs && getMSTimeDiff(party.OverlapRetryMs, now) < OVERLAP_RETRY_MS)
        {
            refused("retry");
            return;
        }
        if (bool const shelters = BotShelterOrders::PartySeeks(tank); shelters || BotCrossOrders::IsCrossing(tank))
        {
            refused(shelters ? "shelter" : "crossing");
            return;
        }
        if (!BotPullJail::DrawsNext(BotPullApproachOrders::JailerHolds(tank)))
        {
            refused("jailer");
            return;
        }
        uint32 const foughtMs = run.Pull.PackStartedMs ? getMSTimeDiff(run.Pull.PackStartedMs, now) : 0;
        if (!BotDungeonPrepRules::AsksOverlap(left, foughtMs))
        {
            refused(BotDungeonPrepRules::OverlapBars(left, foughtMs));
            return;
        }
        party.OverlapAskMs = now ? now : 1;
        party.OverlapRetryMs = 0;
        answer = NextBeside(controller, tank, run, std::vector<Creature*>(fighting.begin(), fighting.end()), left);
        if (!answer.Pull)
        {
            // A pull too far to be brought to the fight is walked to while its last creatures die.
            walkOnSec = BotDungeonPrepRules::FarWalkOnSec(walkOnSec, answer.Yd / OVERLAP_WALK_YD_S, left.Creatures);
            bool const stays = !leavesSummoner(-1.0f);
            if (!answer.Far || stays || !BotDungeonPrepRules::LeavesLeftover(left, walkOnSec))
            {
                refused(answer.Far && stays ? "summoner" : answer.Why);
                return;
            }
        }
        // The puller draws the pull from where its taunt reaches it, not beside it.
        else if (answer.Boss.IsEmpty() && !leavesSummoner(BotCarryRules::DrawnFromYd(answer.Yd, BotPullApproachOrders::TauntReach(tank))))
        {
            refused("summoner");
            return;
        }
        else if (answer.Boss.IsEmpty() && summons.Summoner && answer.Head && BotCarryOrders::IntoOf(run, answer.Head))
        {
            // No boss is begun beside a living summoner (`BeginsBeside`): a pack fetched now for the boss is dead before him.
            refused("carry_summoner");
            return;
        }
    }
    party.OverlapWhy.clear();

    for (Creature* const creature : fighting)
        run.Pull.Leftover.insert(creature->GetGUID());
    run.Pull.Leftover = BotDungeonPrepRules::WithRiders(run.Pull.Leftover, [map](ObjectGuid const& guid)
    {
        std::vector<ObjectGuid> riders;
        Creature const* const mount = map->GetCreature(guid);
        if (Vehicle const* const kit = mount ? mount->GetVehicleKit() : nullptr)
            for (auto const& [index, seat] : kit->Seats)
                if (Creature const* const rider = map->GetCreature(seat.Passenger.Guid); rider && rider->IsAlive())
                    riders.push_back(rider->GetGUID());
        return riders;
    });
    run.Pull.Finish.insert(run.Pull.Leftover.begin(), run.Pull.Leftover.end());
    uint32 letGo = 0;
    if (answer.Pull)
    {
        for (ObjectGuid const& guid : BotDungeonPrepRules::LetGoWith(run.Pack, run.Pull.Leftover))
        {
            Creature const* const creature = map->GetCreature(guid);
            letGo += creature && creature->IsAlive() ? 1 : 0;
            run.Pack.erase(std::find(run.Pack.begin(), run.Pack.end(), guid));
            run.PackAlive.erase(guid);
            run.Pull.PackHealth.erase(guid);
        }
        if (run.Pack.empty())
            run.Chain.ChainFighting = false;
    }
    run.Pull.LeftoverSinceMs = now ? now : 1;
    run.Pull.OverlapPull = answer.Pull;
    party.OverlapFetched = answer.Fetched;
    run.Pull.OverlapBoss = answer.Boss;
    run.Pull.OverlapPickMs = OVERLAP_PICK_MS;
    // The boss's rest of immunity and the puller's walk to it.
    Creature const* const wakes = answer.Boss.IsEmpty() ? nullptr : map->GetCreature(answer.Boss);
    InstanceScript const* const wakeScript = wakes && wakes->IsImmuneToPC() ? wakes->GetInstanceScript() : nullptr;
    party.LeftoverMaxMs = std::max(LEFTOVER_MAX_MS, uint32(walkOnSec * 1000.0f) + LEFTOVER_SLACK_MS);
    run.Pull.OverlapPulls = run.Pulls;
    run.Pull.OverlapHeld = "not_picked";
    party.Fighting.clear();
    party.FightingMs = 0;
    RunRow("pull", "leftover", tank, run.Group, run.InstanceId).Str("result", answer.Pull ? "overlap" : "walk_on").UInt("pull_n", run.Pulls)
        .UInt("route_pull", answer.Pull).Bool("fetched", answer.Fetched).Bool("boss", !answer.Boss.IsEmpty()).UInt("wakes_ms", wakeScript ? InstanceBotInfo::Of(wakeScript).GetBossAttackableInMs(wakes) : 0)
        .Real("wake_walk_yd", wakeScript ? run.Carry.WakeWalkYd : -1.0f).Real("within_s", walkOnSec).UInt("beside", answer.Creatures).Real("beside_yd", answer.Yd)
        .Real("proj_kill_s", answer.KillSec).Real("healer_mana_pct", left.HealerManaPct).Real("healer_mana_need", answer.HealerManaNeed)
        .UInt("creatures", left.Creatures).UInt("let_go", letGo).Real("health", healthSum).Real("death_s", left.DeathSec).Real("chance", answer.Chance).Real("added_chance", answer.Added).Real("saved_s", answer.SavedSec).Real("spare_s", answer.SpareSec).Real("spare_share_s", answer.ShareSec).Real("fought_health", answer.FoughtHealth).Real("fought_s", std::isfinite(answer.FoughtSec) ? answer.FoughtSec : -1.0).Real("arrive_s", answer.ArriveSec).Real("end_s", std::isfinite(answer.EndSec) ? answer.EndSec : -1.0)
        .Real("tank_hp_pct", left.TankPct).Real("lowest_hp_pct", left.LowestPct).Emit();
}

void BotPrepOrders::GiveHold(BotInstanceController& controller, Player* tank, Run const& run, char const* hold, uint32 now)
{
    BotInstanceLog::Because(hold);
    BotOrder::Board& board = controller.OrderBoard();
    if (Order* const open = OpenOf(board, tank->GetGUID(), PrepStep::Hold, hold))
    {
        open->Prep.AskedMs = now;
        return;
    }
    Order fresh;
    fresh.Prep.Detail = hold;
    fresh.Prep.AskedMs = now;
    Issue(board, tank, run.Group, PrepStep::Hold, now, std::move(fresh));
}

void BotPrepOrders::EndHold(BotInstanceController& controller, Player* tank, char const* hold, bool spent, uint32 now)
{
    BotOrder::Board& board = controller.OrderBoard();
    if (Order* const open = OpenOf(board, tank->GetGUID(), PrepStep::Hold, hold))
        board.SetState(*open, spent ? OrderState::Expired : OrderState::Landed, spent ? Reason::Deadline : Reason::None, now);
}

bool BotPrepOrders::Execute(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    if (UpdateEntryQuests(controller, bot, run, now, movementOverridden))
        return true;
    SupplyConsumables(controller, bot, run, now);
    return BotPerf::Timed(BotPerf::Id::DungeonConjure, [&]
    {
        RecordPlacements(controller, bot, run);
        return UpdateTake(controller, bot, run, now, movementOverridden);
    });
}

void BotPrepOrders::SupplyConsumables(BotInstanceController& controller, Player* bot, Run& run, uint32 now)
{
    Party& party = PartyOf(controller, run);
    // A member that drinks for mana comes stocked with drinks for its level, as a player buys water before a dungeon:
    // its first tick on the map out of combat tops up a short stack once.
    if (!bot->IsInCombat() && bot->IsAlive() && party.DrinkChecked.insert(bot->GetGUID()).second
        && (sBotRotationMgr->IsPartyHealer(bot) || bot->GetPowerType() == POWER_MANA))
        BotConsumables::SupplyDrinks(bot, BOT_DUNGEON_DRINK_LOW, BOT_DUNGEON_DRINK_STACK);

    // A carried flask goes on out of combat before a pull, as a player drinks one in the raid; at a keystone start only
    // once the party buffs are out.
    if (!bot->IsInCombat() && !BotKeystoneOrders::HoldsConsumables(run, bot->GetMap()))
    {
        uint32& flaskCheck = party.FlaskCheckMs[bot->GetGUID()];
        if (!flaskCheck || getMSTimeDiff(flaskCheck, now) >= BOT_DUNGEON_FLASK_CHECK_MS)
        {
            flaskCheck = now ? now : 1;
            BotConsumables::UsePrePullConsumables(bot);
        }
    }
}

void BotPrepOrders::RecordPlacements(BotInstanceController& controller, Player* bot, Run& run)
{
    // Only the run's first gather: once the first pull is open (and through a wipe regroup or the ending) nothing is
    // recorded any more.
    Group* const group = bot->GetGroup();
    if (run.Pulls || run.Wipe || run.Ending || !group || !bot->IsAlive())
        return;

    Party& party = PartyOf(controller, run);
    for (ConjureObject const& object : CONJURE_OBJECTS)
    {
        std::list<GameObject*> found;
        bot->GetGameObjectListWithEntryInGrid(found, object.GoEntry, BOT_DUNGEON_CONJURE_RADIUS);
        for (GameObject* const go : found)
        {
            ObjectGuid const owner = go->GetOwnerGUID();
            if (owner.IsEmpty() || party.ConjurePlaced.count(owner))
                continue;

            Player* placer = nullptr;
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (member && member->GetGUID() == owner && member->IsInWorld() && member->GetMapId() == run.MapId)
                    placer = member;
            }
            if (!placer)
                continue;

            Placement& placed = party.ConjurePlaced[owner];
            placed.Object = go->GetGUID();
            placed.Entry = object.GoEntry;
            placed.Item = object.Item;
            placed.PlacerName = placer->GetName();

            RunRow("run", "conjure", placer, run.Group, run.InstanceId).Str("result", "placed").Str("object", object.Name)
                .UInt("go", object.GoEntry).UInt("item", object.Item).Emit();
            BotPullerOrders::Announce(run, "Table", placed.PlacerName + " placed " + object.Name, 4);
        }
    }
}

bool BotPrepOrders::UpdateTake(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    ObjectGuid const guid = bot->GetGUID();
    BotOrder::Board& board = controller.OrderBoard();

    // Only the run's first gather, out of combat; once the tank has left the gather, no take runs or starts: the follower
    // follows.
    if (run.Pulls || run.Wipe || run.Ending || !bot->GetGroup() || !bot->IsAlive() || bot->IsInCombat() || TankLeftGather(bot, run))
    {
        Close(board, guid, PrepStep::Take, OrderState::Cancelled, Reason::WindowClosed, now);
        return false;
    }

    Party& party = PartyOf(controller, run);
    Order* take = OpenOf(board, guid, PrepStep::Take);
    if (!take)
    {
        for (std::pair<ObjectGuid const, Placement> const& entry : party.ConjurePlaced)
        {
            Placement const& placed = entry.second;
            std::pair<ObjectGuid, ObjectGuid> const key(guid, placed.Object);
            if (party.ConjureTaken.count(key))
                continue;

            std::map<std::pair<ObjectGuid, ObjectGuid>, uint32>::const_iterator const retry = party.ConjureRetryMs.find(key);
            if (retry != party.ConjureRetryMs.end() && getMSTimeDiff(retry->second, now) < CONJURE_TAKE_RETRY_MS)
                continue;

            GameObject* const go = bot->GetMap()->GetGameObject(placed.Object);
            if (!go || !go->isSpawned() || bot->GetDistance(go) > BOT_DUNGEON_CONJURE_RADIUS)
                continue;

            // A member that already carries the object's item has nothing to take.
            if (bot->GetItemCount(placed.Item) > 0)
                continue;

            Order fresh;
            fresh.Target = placed.Object;
            fresh.TargetEntry = placed.Entry;
            fresh.Prep.Item = placed.Item;
            fresh.Prep.Baseline = bot->GetItemCount(placed.Item);
            fresh.Prep.Detail = placed.PlacerName;
            take = &Issue(board, bot, run.Group, PrepStep::Take, now, std::move(fresh));
            break;
        }

        if (!take)
            return false;
    }

    std::pair<ObjectGuid, ObjectGuid> const key(guid, take->Target);
    GameObject* const go = bot->GetMap()->GetGameObject(take->Target);
    if (!go || !go->isSpawned())
    {
        board.SetState(*take, OrderState::Cancelled, Reason::TargetGone, now);
        return false;
    }

    bool const used = take->Prep.UsedMs != 0;
    uint32 const count = used ? bot->GetItemCount(take->Prep.Item) : 0;
    switch (BotDungeonPrepRules::TakeStepOf(used, getMSTimeDiff(used ? take->Prep.UsedMs : take->IssuedMs, now), count,
        take->Prep.Baseline, CONJURE_TAKE_WALK_MS, CONJURE_TAKE_WAIT_MS))
    {
        case TakeStep::WalkTimedOut:
            party.ConjureRetryMs[key] = now;
            board.SetState(*take, OrderState::Expired, Reason::Deadline, now);
            return false;
        case TakeStep::Took:
            RunRow("run", "conjure", bot, run.Group, run.InstanceId).Str("result", "took").UInt("item", take->Prep.Item)
                .UInt("count", count - take->Prep.Baseline).UInt("go", take->TargetEntry).Str("owner", take->Prep.Detail).Emit();
            party.ConjureTaken.insert(key);
            party.ConjureRetryMs.erase(key);
            board.SetState(*take, OrderState::Landed, Reason::None, now);
            return false;
        case TakeStep::NoItem:
            // The use gave nothing: stand down, so the bounded hold - not this member - decides when the run moves on.
            RunRow("run", "conjure", bot, run.Group, run.InstanceId).Str("result", "no_item").UInt("item", take->Prep.Item)
                .UInt("go", take->TargetEntry).Str("owner", take->Prep.Detail).UInt("spell", go->GetGOInfo()->spellCaster.spell)
                .UInt("retry_s", CONJURE_TAKE_RETRY_MS / 1000).Emit();
            // A use that gave nothing is not tried again at this gather (a retry walks the healers back to the Refreshment
            // Table while the tank uses the hub's Ethereal Pyre).
            // Nor is another placed object that gives the same item: its use fails the same way (a Guardian druid in Bear
            // Form gets no Conjured Mana Bun from any of a raid's Refreshment Tables), and the conjure hold would wait
            // its bound out on the walks to each one.
            party.ConjureTaken.insert(key);
            for (std::pair<ObjectGuid const, Placement> const& entry : party.ConjurePlaced)
                if (entry.second.Item == take->Prep.Item)
                    party.ConjureTaken.insert(std::make_pair(guid, entry.second.Object));
            board.SetState(*take, OrderState::Missed, Reason::NoOutcome, now);
            return false;
        case TakeStep::Wait:
            return true;
        case TakeStep::Walk:
            break;
    }

    if (!bot->IsWithinDistInMap(go, INTERACTION_DISTANCE - 1.0f))
    {
        if (movementOverridden)
            return false;

        if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE)
        {
            // The leg MovePoint would run (the same PathGenerator query) is walked by the client's
            // ground rules first; a refused leg is not launched - the take waits out CONJURE_TAKE_WALK_MS.
            PathGenerator walkPath(bot);
            walkPath.CalculatePath(go->GetPositionX(), go->GetPositionY(), go->GetPositionZ(), false);
            BotWalkValidator::Mode const walkMode = BotWalkValidator::CurrentMode();
            if (walkMode != BotWalkValidator::Mode::Off && BotWalkValidator::AppliesTo(bot)
                && !(walkPath.GetPathType() & PATHFIND_NOPATH))
            {
                BotWalkValidator::Result const verdict = BotWalkValidator::Validate(bot, walkPath.GetPath());
                if (!verdict.Ok())
                {
                    BotEvent("Group", "run", "conjure").Bot(bot).Str("result", "walk_checked")
                        .Str("verdict", walkMode == BotWalkValidator::Mode::Enforce ? "refused" : "would_refuse").UInt("go", go->GetEntry())
                        .Real("go_x", go->GetPositionX()).Real("go_y", go->GetPositionY()).Real("go_z", go->GetPositionZ())
                        .Str("why", BotWalkValidator::ReasonName(verdict.Why)).UInt("segment", verdict.Segment)
                        .Real("at_x", verdict.X).Real("at_y", verdict.Y).Real("ground_z", verdict.GroundZ).Real("line_z", verdict.LineZ).Emit();
                    if (walkMode == BotWalkValidator::Mode::Enforce)
                        return true;
                }
            }
            if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_conjure"))
                bot->GetMotionMaster()->MovePoint(0, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        }
        return true;
    }

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
    {
        bot->GetMotionMaster()->MoveIdle();
        bot->StopMoving();
    }

    if (bot->IsNonMeleeSpellCast(false))
        return true;

    take->Prep.UsedMs = now ? now : 1;
    board.SetState(*take, OrderState::Fired, Reason::None, now);
    go->Use(bot);
    return true;
}

bool BotPrepOrders::TankLeftGather(Player const* bot, Run const& run)
{
    if (!bot || run.Tank.IsEmpty() || run.Tank == bot->GetGUID())
        return false;
    Player const* const tank = ObjectAccessor::FindConnectedPlayer(run.Tank);
    if (!tank || !tank->IsInWorld())
        return false;
    if (tank->GetMap() != bot->GetMap())
        return true;
    float const radius = std::max(0.0f, sBotConfig->Dungeon.PartyGatherRadius);
    if (bot->GetExactDist2d(tank) > radius)
        return true;
    return BotCrossOrders::IsAtLink(tank);
}

std::vector<std::string> BotPrepOrders::ConjurePending(Player* bot, Run const& run, Party const& party)
{
    std::vector<std::string> pending;
    Group* const group = bot->GetGroup();
    if (!group)
        return pending;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive())
            continue;

        // A placer that has not placed: alive, on the map, knows a place spell.
        if (!party.ConjurePlaced.count(member->GetGUID()))
            for (ConjureObject const& object : CONJURE_OBJECTS)
                if (member->HasSpell(object.PlaceSpell))
                {
                    pending.push_back(Trinity::StringFormat("'{}' has not placed its {}", member->GetName(), object.Name));
                    break;
                }

        // A gathered member that has not taken from a placed object.
        for (std::pair<ObjectGuid const, Placement> const& entry : party.ConjurePlaced)
        {
            Placement const& placed = entry.second;
            if (party.ConjureTaken.count(std::make_pair(member->GetGUID(), placed.Object)))
                continue;

            GameObject* const go = member->GetMap()->GetGameObject(placed.Object);
            if (!go || !go->isSpawned() || member->GetDistance(go) > BOT_DUNGEON_CONJURE_RADIUS)
                continue;

            if (member->GetItemCount(placed.Item) > 0)
                continue;

            ConjureObject const* const object = FindConjureObject(placed.Entry);
            pending.push_back(Trinity::StringFormat("'{}' has not taken item {} from '{}''s {}", member->GetName(),
                placed.Item, placed.PlacerName, object ? object->Name : "object"));
        }
    }

    return pending;
}

bool BotPrepOrders::FirstGatherHolds(BotInstanceController& controller, Player* tank, Run& run, uint32 now, bool movementOverridden)
{
    return !run.Pulls && (ConjureHolds(controller, tank, run, now, movementOverridden)
        || EntryQuestHolds(controller, tank, run, now, movementOverridden));
}

bool BotPrepOrders::ConjureHolds(BotInstanceController& controller, Player* tank, Run& run, uint32 now, bool movementOverridden)
{
    Party& party = PartyOf(controller, run);
    if (run.Pulls || run.Wipe || run.Entry || party.ConjureTimedOut)
        return false;

    std::vector<std::string> const pending = ConjurePending(tank, run, party);
    uint32 const boundMs = uint32(std::max(0, sBotConfig->Dungeon.ConjureHoldSeconds)) * 1000u;
    if (!pending.empty() && boundMs && !party.ConjureHoldSinceMs)
        party.ConjureHoldSinceMs = now ? now : 1;

    switch (BotDungeonPrepRules::BoundedHold(!pending.empty(), party.ConjureHoldSinceMs ? getMSTimeDiff(party.ConjureHoldSinceMs, now) : 0, boundMs))
    {
        case Hold::None:
            EndHold(controller, tank, HOLD_CONJURE, false, now);
            return false;
        case Hold::Holds:
            GiveHold(controller, tank, run, HOLD_CONJURE, now);
            BotGuideWalkOrders::KeepGuideClocks(run, now);
            BotPullerOrders::HoldAnchor(tank, movementOverridden);
            return true;
        case Hold::Spent:
            break;
    }

    party.ConjureTimedOut = true;
    EndHold(controller, tank, HOLD_CONJURE, true, now);
    std::string who;
    for (std::string const& line : pending)
        who += (who.empty() ? "" : "; ") + line;
    RunRow("run", "conjure", tank, run.Group, run.InstanceId).Str("result", "waited").UInt("seconds", boundMs / 1000)
        .Str("pending", who).Emit();
    return false;
}

Creature* BotPrepOrders::PendingEntryQuest(Player* member, Run const& run, uint32& outQuest)
{
    outQuest = 0;
    if (!member || !member->IsInWorld() || !member->IsAlive() || member->GetMapId() != run.MapId)
        return nullptr;

    auto const& entryQuests = g_entryQuests;
    auto const rows = entryQuests.find(run.MapId);
    if (rows == entryQuests.end())
        return nullptr;

    for (auto const& row : rows->second)
    {
        if (member->GetQuestStatus(row.QuestId) == QUEST_STATUS_REWARDED || member->IsQuestRewarded(row.QuestId))
            continue;
        if (!sObjectMgr->GetQuestTemplate(row.QuestId))
            continue;
        Creature* const giver = member->FindNearestCreature(row.GiverEntry, BOT_DUNGEON_ENTRY_QUEST_RADIUS, true);
        if (!giver)
            continue;
        outQuest = row.QuestId;
        return giver;
    }
    return nullptr;
}

bool BotPrepOrders::UpdateEntryQuests(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    ObjectGuid const guid = bot->GetGUID();
    BotOrder::Board& board = controller.OrderBoard();
    Party& party = PartyOf(controller, run);

    if (run.Pulls || run.Wipe || run.Ending || run.Entry || g_entryQuests.empty() || bot->IsInCombat()
        || party.EntryQuestDone.count(guid))
    {
        Close(board, guid, PrepStep::Quest, OrderState::Cancelled, Reason::WindowClosed, now);
        return false;
    }

    uint32 questId = 0;
    Creature* const giver = PendingEntryQuest(bot, run, questId);
    Order* order = OpenOf(board, guid, PrepStep::Quest);
    if (!giver)
    {
        party.EntryQuestDone.insert(guid);
        if (order)
        {
            RunRow("run", "entry_quest", bot, run.Group, run.InstanceId).Str("result", "done")
                .Real("seconds", getMSTimeDiff(order->IssuedMs, now) / 1000.0).Emit();
            board.SetState(*order, OrderState::Landed, Reason::None, now);
        }
        return false;
    }

    if (!order)
    {
        Order fresh;
        fresh.Target = giver->GetGUID();
        fresh.TargetEntry = giver->GetEntry();
        fresh.Prep.Item = questId;
        order = &Issue(board, bot, run.Group, PrepStep::Quest, now, std::move(fresh));
        RunRow("run", "entry_quest", bot, run.Group, run.InstanceId).Str("result", "walk").UInt("quest", questId)
            .UInt("giver", giver->GetEntry()).Real("distance", bot->GetDistance(giver)).Emit();
    }

    if (getMSTimeDiff(order->IssuedMs, now) >= BOT_DUNGEON_ENTRY_QUEST_WALK_MS)
    {
        RunRow("run", "entry_quest", bot, run.Group, run.InstanceId).Str("result", "timeout").UInt("quest", questId)
            .UInt("giver", giver->GetEntry()).Real("distance", bot->GetDistance(giver)).Emit();
        party.EntryQuestDone.insert(guid);
        board.SetState(*order, OrderState::Expired, Reason::Deadline, now);
        return false;
    }

    return CarryOutQuest(bot, run, giver, questId, order->IssuedMs, now, movementOverridden);
}

bool BotPrepOrders::CarryOutQuest(Player* bot, Run const& run, Creature* giver, uint32 questId, uint32 sinceMs, uint32 now, bool movementOverridden)
{
    if (!bot->IsWithinDistInMap(giver, INTERACTION_DISTANCE - 1.0f))
    {
        if (movementOverridden)
            return false;
        if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE)
            if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_entry_quest"))
                bot->GetMotionMaster()->MovePoint(0, giver->GetPositionX(), giver->GetPositionY(), giver->GetPositionZ());
        return true;
    }

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
    {
        bot->GetMotionMaster()->MoveIdle();
        bot->StopMoving();
    }

    QuestStatus const before = bot->GetQuestStatus(questId);
    QuestStatus const after = BotQuestMgr::TakeQuestFromGiver(bot, giver, questId);
    if (before == QUEST_STATUS_NONE && after != QUEST_STATUS_NONE)
        RunRow("run", "entry_quest", bot, run.Group, run.InstanceId).Str("result", "accepted").UInt("quest", questId)
            .UInt("giver", giver->GetEntry()).Real("seconds", getMSTimeDiff(sinceMs, now) / 1000.0).Emit();
    if (after == QUEST_STATUS_REWARDED)
        RunRow("run", "entry_quest", bot, run.Group, run.InstanceId).Str("result", "turned_in").UInt("quest", questId)
            .UInt("giver", giver->GetEntry()).Real("seconds", getMSTimeDiff(sinceMs, now) / 1000.0).Emit();
    return true;
}

bool BotPrepOrders::EntryQuestHolds(BotInstanceController& controller, Player* tank, Run& run, uint32 now, bool movementOverridden)
{
    Party& party = PartyOf(controller, run);
    if (run.Pulls || run.Wipe || run.Entry || party.EntryQuestTimedOut || g_entryQuests.empty())
        return false;

    Group* const group = tank->GetGroup();
    if (!group)
        return false;

    std::string pending;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        uint32 questId = 0;
        if (!member || party.EntryQuestDone.count(member->GetGUID()) || !PendingEntryQuest(member, run, questId))
            continue;
        pending += (pending.empty() ? "" : "; ") + member->GetName();
    }

    if (!pending.empty() && !party.EntryQuestHoldSinceMs)
        party.EntryQuestHoldSinceMs = now ? now : 1;

    switch (BotDungeonPrepRules::BoundedHold(!pending.empty(), party.EntryQuestHoldSinceMs ? getMSTimeDiff(party.EntryQuestHoldSinceMs, now) : 0,
        BOT_DUNGEON_ENTRY_QUEST_HOLD_MS))
    {
        case Hold::None:
            EndHold(controller, tank, HOLD_ENTRY_QUEST, false, now);
            return false;
        case Hold::Holds:
            GiveHold(controller, tank, run, HOLD_ENTRY_QUEST, now);
            BotGuideWalkOrders::KeepGuideClocks(run, now);
            BotPullerOrders::HoldAnchor(tank, movementOverridden);
            return true;
        case Hold::Spent:
            break;
    }

    party.EntryQuestTimedOut = true;
    EndHold(controller, tank, HOLD_ENTRY_QUEST, true, now);
    RunRow("run", "entry_quest", tank, run.Group, run.InstanceId).Str("result", "waited")
        .UInt("seconds", BOT_DUNGEON_ENTRY_QUEST_HOLD_MS / 1000).Str("pending", pending).Emit();
    return false;
}

bool BotPrepOrders::IsFirstGather(Player* bot)
{
    if (!bot || !bot->IsInWorld() || !bot->GetGroup())
        return false;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry)
        return false;

    Run const& run = *entry;
    return run.MapId == bot->GetMapId() && !run.Pulls && !run.Wipe && !run.Ending
        && !PartyOf(*entry.Controller(), run).ConjurePlaced.count(bot->GetGUID());
}

bool BotPrepOrders::OwnsMovement(Player* bot)
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || bot->IsInCombat())
        return false;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry)
        return false;

    Run const& run = *entry;
    // The healer that stays behind drinks where it is.
    if (Party::RestState const& rest = PartyOf(*entry.Controller(), run).Rest; rest.SinceMs && !rest.LeftMs && rest.Healer == bot->GetGUID())
        return true;
    BotOrder::Board& board = entry.Controller()->OrderBoard();
    if (OpenOf(board, bot->GetGUID(), PrepStep::Quest))
        return !run.Pulls && !run.Wipe && !run.Ending;

    // A take ends when the tank leaves the gather (`UpdateTake` closes it on the member's next update).
    if (OpenOf(board, bot->GetGUID(), PrepStep::Take))
        return !TankLeftGather(bot, run);

    // A placer that still owes its object stands still for the cast.
    if (run.MapId != bot->GetMapId() || run.Pulls || run.Wipe || run.Ending)
        return false;
    Party const& party = PartyOf(*entry.Controller(), run);
    if (party.ConjureTimedOut || party.ConjurePlaced.count(bot->GetGUID()))
        return false;

    return bot->HasSpell(BotIds::CONJURE_REFRESHMENT_SPELL) || bot->HasSpell(BotIds::CREATE_SOULWELL_SPELL);
}

float BotPrepOrders::HealerManaFloor(Player* bot, Run const& run, std::string& outName)
{
    float floor = 100.0f;
    outName.clear();
    Group* const group = bot->GetGroup();
    if (!group)
        return floor;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive()
            || !sBotRotationMgr->IsPartyHealer(member) || member->GetMaxPower(POWER_MANA) <= 0)
            continue;
        float const pct = member->GetPowerPct(POWER_MANA);
        if (pct < floor)
        {
            floor = pct;
            outName = member->GetName();
        }
    }
    return floor;
}

bool BotPrepOrders::HealerRegainsNoMana(Player const* healer)
{
    if (!healer || healer->GetMaxPower(POWER_MANA) <= 0)
        return false;
    return BotDungeonPrepRules::HealerRegainsNoMana(healer->GetPowerPct(POWER_MANA), healer->GetHealthPct(),
        sBotQuestMgr->IsDrinking(healer), BotConsumables::Count(healer, BotConsumables::Category::Drink));
}

bool BotPrepOrders::HealersHold(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden,
    bool goesOn)
{
    Party& party = PartyOf(controller, run);
    if (run.Wipe || run.Entry || run.Ending || party.HealerHoldSpentPull == run.Pulls)
        return false;

    Group* const group = bot->GetGroup();
    if (!group)
        return false;

    // A hold cut off before an ask saw the fight starts its clock again; `HealerHoldSpentPull` stands.
    if (party.HealerHoldAskedMs && BotDungeonPrepRules::HoldLapsed(party.HealerHoldSinceMs != 0,
        getMSTimeDiff(party.HealerHoldAskedMs, now), HOLD_ASK_GAP_MS))
        party.HealerHoldSinceMs = 0;
    party.HealerHoldAskedMs = now ? now : 1;

    // Only between fights: any member in combat (a pack still on the party, a patrol) ends the question.
    std::vector<Player*> waiting;
    std::vector<Player*> dry;
    std::vector<Player*> lasts;
    std::size_t healers = 0;
    // The dungeon's hazard has the party stand in its shelters, and a passage is walked together: the healer is not left behind there.
    bool const leaves = goesOn && run.PullRoute.KeyLevel && !group->isRaidGroup() && !BotShelterOrders::Active(bot);
    std::vector<Player*> stay;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive())
            continue;
        if (member->IsInCombat())
        {
            if (party.HealerHoldSinceMs)
                EndHold(controller, bot, HOLD_HEALERS, false, now);
            party.HealerHoldSinceMs = 0;
            return false;
        }
        if (IsRealPlayer(member) || !sBotRotationMgr->IsPartyHealer(member))
            continue;
        ++healers;
        if (RestsBehind(controller, run, member))
            continue;
        if (!sBotRotationMgr->IsReadyForCombat(member))
        {
            // A healer short on mana that carries no drink and is not drinking does not regain it in a hold: the
            // party pulls, as players do with a healer who has nothing to drink.
            if (HealerRegainsNoMana(member))
            {
                dry.push_back(member);
                continue;
            }
            if (BotDungeonPrepRules::HealerPullsOn(run.PullRoute.KeyLevel != 0,
                member->GetMaxPower(POWER_MANA) > 0 ? member->GetPowerPct(POWER_MANA) : 100.0f, member->GetHealthPct()))
            {
                lasts.push_back(member);
                continue;
            }
            // One that is short of health alone heals itself on the way.
            if (leaves)
            {
                if (member->GetMaxPower(POWER_MANA) > 0 && member->GetPowerPct(POWER_MANA) < BotDungeonPrepRules::PULL_HEALER_MANA_PCT)
                    stay.push_back(member);
                continue;
            }
            waiting.push_back(member);
        }
    }
    // A member that the effects left on it kill has the healer beside it until they end: on the way to the next pull it walks out of its reach.
    if (healers && !BotShelterOrders::Active(bot))
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == bot->GetMap() && BotRotationDetail::BleedsOut(member))
            {
                if (!party.HealerHoldSinceMs)
                {
                    party.HealerHoldSinceMs = now ? now : 1;
                    RunRow("pull", "healer_hold", bot, run.Group, run.InstanceId).Str("result", "held").Str("why", "bleeds").UInt("pull_n", run.Pulls)
                        .Str("waiting", member->GetName()).Real("hp_pct", member->GetHealthPct()).Real("loss_pct", BotRotationDetail::PeriodicLossPct(member)).Emit();
                }
                GiveHold(controller, bot, run, HOLD_HEALERS, now);
                BotGuideWalkOrders::KeepGuideClocks(run, now);
                BotPullerOrders::HoldAnchor(bot, movementOverridden);
                return true;
            }
    if (!stay.empty() && !BotPassageOrders::ComesNext(controller, bot, run))
        BeginRest(controller, bot, run, stay.front(), now);
    if (!dry.empty() && party.HealerDryLoggedPull != run.Pulls)
    {
        party.HealerDryLoggedPull = run.Pulls;
        std::string who;
        for (Player* const member : dry)
            who += Trinity::StringFormat("{}{} {:.0f}% mana", who.empty() ? "" : ", ", member->GetName(), member->GetPowerPct(POWER_MANA));
        RunRow("pull", "healer_hold", bot, run.Group, run.InstanceId).Str("result", "not_held").Str("why", "no_drink")
            .UInt("pull_n", run.Pulls).Str("healers", who).Emit();
    }

    if (!lasts.empty() && party.HealerLastsLoggedPull != run.Pulls)
    {
        party.HealerLastsLoggedPull = run.Pulls;
        RunRow("pull", "healer_hold", bot, run.Group, run.InstanceId).Str("result", "not_held").Str("why", "lasts").UInt("pull_n", run.Pulls)
            .Real("mana_pct", lasts.front()->GetPowerPct(POWER_MANA)).Real("hp_pct", lasts.front()->GetHealthPct()).Emit();
    }

    // A raid's healers cover one another: the raid waits only while most of them are not ready, a party for each.
    if (!BotDungeonPrepRules::HealersKeepWaiting(group->isRaidGroup(), waiting.size(), healers))
        waiting.clear();
    if (!waiting.empty() && !BotDungeonPrepRules::HealerRestsHere(false, BotPassageOrders::ComesNext(controller, bot, run)))
    {
        if (party.HealerPassageLoggedPull != run.Pulls)
        {
            party.HealerPassageLoggedPull = run.Pulls;
            RunRow("pull", "healer_hold", bot, run.Group, run.InstanceId).Str("result", "not_held").Str("why", "passage").UInt("pull_n", run.Pulls)
                .Real("mana_pct", waiting.front()->GetPowerPct(POWER_MANA)).Real("hp_pct", waiting.front()->GetHealthPct()).Emit();
        }
        waiting.clear();
    }
    std::size_t const lowMana = waiting.size();

    // A member lacking a raid buff (`BotRaidBuffs`) that a bot beside it can cast holds the pull until it is recast, as after a wipe. With its
    // caster out of reach the gather hold comes first: this one keeps the caster where it stands.
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive())
            continue;
        if (BotRaidBuffs::MissingInReach(group, member) && std::find(waiting.begin(), waiting.end(), member) == waiting.end())
            waiting.push_back(member);
    }

    auto const describe = [&waiting]()
    {
        std::string who;
        for (Player* const member : waiting)
            who += Trinity::StringFormat("{}{} {:.0f}% mana {:.0f}% health", who.empty() ? "" : ", ", member->GetName(),
                member->GetPowerPct(POWER_MANA), member->GetHealthPct());
        return who;
    };

    if (waiting.empty())
    {
        if (party.HealerHoldSinceMs)
        {
            EndHold(controller, bot, HOLD_HEALERS, false, now);
            RunRow("pull", "healer_hold", bot, run.Group, run.InstanceId).Str("result", "ready").UInt("pull_n", run.Pulls)
                .Real("seconds", getMSTimeDiff(party.HealerHoldSinceMs, now) / 1000.0).Emit();
            if (party.HealerAnnouncedPull == run.Pulls && !party.HealerAnnounceEnded)
            {
                BotPullerOrders::Announce(run, "Waiting", "ready", 3, true);
                party.HealerAnnounceEnded = true;
            }
            party.HealerHoldSinceMs = 0;
        }
        return false;
    }

    if (!party.HealerHoldSinceMs)
    {
        std::string drinking;
        for (std::size_t i = 0; i < waiting.size() && i < 3; ++i)
        {
            // A healer past its `ready` row is waited on for whichever of mana and health is lower.
            Player* const member = waiting[i];
            float const mana = member->GetPowerPct(POWER_MANA);
            float const health = member->GetHealthPct();
            if (i >= lowMana)
                drinking += Trinity::StringFormat("{}{} needs a buff", i ? ", " : "", member->GetName());
            else if (mana <= health)
                drinking += Trinity::StringFormat("{}{} low on mana ({:.0f}%)", i ? ", " : "", member->GetName(), mana);
            else
                drinking += Trinity::StringFormat("{}{} low on health ({:.0f}%)", i ? ", " : "", member->GetName(), health);
        }
        if (waiting.size() > 3)
            drinking += Trinity::StringFormat(" (+{} more)", waiting.size() - 3);
        if (party.HealerAnnouncedPull != run.Pulls)
        {
            BotPullerOrders::Announce(run, "Waiting", std::move(drinking), 3, true);
            party.HealerAnnouncedPull = run.Pulls;
            party.HealerAnnounceEnded = false;
        }
        party.HealerHoldSinceMs = now ? now : 1;
        RunRow("pull", "healer_hold", bot, run.Group, run.InstanceId).Str("result", "held").UInt("pull_n", run.Pulls)
            .UInt("healers", waiting.size()).Str("waiting", describe()).Emit();
    }

    if (BotDungeonPrepRules::BoundedHold(true, getMSTimeDiff(party.HealerHoldSinceMs, now), BOT_DUNGEON_HEALER_HOLD_MS) == Hold::Holds)
    {
        GiveHold(controller, bot, run, HOLD_HEALERS, now);
        BotGuideWalkOrders::KeepGuideClocks(run, now);
        BotPullerOrders::HoldAnchor(bot, movementOverridden);
        return true;
    }

    EndHold(controller, bot, HOLD_HEALERS, true, now);
    RunRow("pull", "healer_hold", bot, run.Group, run.InstanceId).Str("result", "gave_up").UInt("pull_n", run.Pulls)
        .UInt("seconds", BOT_DUNGEON_HEALER_HOLD_MS / 1000).Str("waiting", describe()).Emit();
    if (party.HealerAnnouncedPull == run.Pulls && !party.HealerAnnounceEnded)
    {
        BotPullerOrders::Announce(run, "Waiting", "pulling anyway", 3, true);
        party.HealerAnnounceEnded = true;
    }
    party.HealerHoldSinceMs = 0;
    party.HealerHoldSpentPull = run.Pulls;
    return false;
}

namespace
{
    /// How far a healer's way is over the straight line to its end.
    constexpr float REST_WAY_FACTOR = 1.15f;
    /// A healer within this of the tank is back, and heals a member this far from it.
    constexpr float REST_REACH_YD = 30.0f;
    /// A healer that is not back after this long on its way is a straggler like any other.
    constexpr uint32 REST_BACK_MS = 30000;
    /// Its place is looked at this often, for the drink's next seconds.
    constexpr uint32 REST_CHECK_MS = 1000;
    constexpr float REST_SAFE_SEC = 5.0f;
    /// The wait is asked every tick: after this long without one it has ended.
    constexpr uint32 REST_HOLD_GAP_MS = 1000;
    /// With its healer out of reach the puller draws nothing below this health of its own, nor with a member below the second.
    constexpr float REST_TANK_PCT = 70.0f;
    constexpr float REST_MEMBER_PCT = 50.0f;

    bool SafeToSit(Player* healer)
    {
        return BotWayOrders::StandsUnnoticed(healer, healer->GetPositionX(), healer->GetPositionY(), healer->GetPositionZ(), REST_SAFE_SEC, healer->GetCombatReach());
    }

    bool PartyHurt(Player const* tank)
    {
        if (tank->GetHealthPct() < REST_TANK_PCT)
            return true;
        for (GroupReference const& reference : tank->GetGroup()->GetMembers())
            if (Player const* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == tank->GetMap()
                && member->IsAlive() && member->GetHealthPct() < REST_MEMBER_PCT)
                return true;
        return false;
    }

    template <typename Run, typename Rest>
    BotDungeonPrepRules::Rester ResterOf(Player* tank, Run const& run, Rest const& rest, Player* healer)
    {
        BotDungeonPrepRules::Rester rester;
        rester.ManaPct = healer->GetPowerPct(POWER_MANA);
        rester.NeedPct = rest.NeedPct;
        rester.Ready = sBotRotationMgr->IsReadyForCombat(healer);
        rester.Drinking = sBotQuestMgr->IsDrinking(healer);
        rester.Drinks = !BotPrepOrders::HealerRegainsNoMana(healer);
        rester.Safe = rest.Safe;
        rester.Hurt = PartyHurt(tank);
        rester.Wanted = rest.AtOnce;
        rester.BehindYd = healer->GetExactDist2d(tank);
        Position place = tank->GetPosition();
        if (!rest.AtOnce)
            rester.StandSec = BotPullApproachOrders::DrawStandSec(tank, run, place);
        float const yards = healer->GetExactDist2d(place) * REST_WAY_FACTOR - REST_REACH_YD;
        rester.WaySec = yards > 0.0f ? BotPaceOrders::CatchUpSec(healer, yards) : 0.0f;
        return rester;
    }
}

bool BotPrepOrders::RestsBehind(BotInstanceController& controller, Run const& run, Player const* member)
{
    Party::RestState const& rest = PartyOf(controller, run).Rest;
    return rest.SinceMs && rest.Healer == member->GetGUID();
}

bool BotPrepOrders::MayStayToDrink(Run const& run, Player const* healer)
{
    return run.PullRoute.KeyLevel && healer->GetGroup() && !healer->GetGroup()->isRaidGroup() && sBotRotationMgr->IsPartyHealer(healer)
        && !healer->IsInCombat() && sBotQuestMgr->IsDrinking(healer);
}

bool BotPrepOrders::StayToDrink(BotInstanceController& controller, Player* tank, Run& run, Player* healer, uint32 now)
{
    return MayStayToDrink(run, healer) && BeginRest(controller, tank, run, healer, now);
}

bool BotPrepOrders::RestHolding(BotInstanceController& controller, Run const& run, uint32 now)
{
    Party::RestState const& rest = PartyOf(controller, run).Rest;
    return rest.HoldSinceMs && getMSTimeDiff(rest.HoldAskedMs, now) <= REST_HOLD_GAP_MS;
}

bool BotPrepOrders::ResterComes(Player* tank, Run const& run, Player* healer)
{
    BotRunRef const entry = BotRunRef::OfBot(healer->GetGUID());
    if (!entry || !RestsBehind(*entry.Controller(), run, healer))
        return false;
    Party::RestState const& rest = PartyOf(*entry.Controller(), run).Rest;
    return !BotDungeonPrepRules::DrawWaitsForRester(rest.LeftMs != 0, ResterOf(tank, run, rest, healer));
}

uint32 BotPrepOrders::StandMana(Player* healer)
{
    uint32 const mana = uint32(std::max(0, healer->GetPower(POWER_MANA)));
    BotRunRef const entry = BotRunRef::OfBot(healer->GetGUID());
    if (!entry || !RestsBehind(*entry.Controller(), *entry, healer) || HealerRegainsNoMana(healer))
        return mana;
    Party::RestState const& rest = PartyOf(*entry.Controller(), *entry).Rest;
    return rest.LeftMs ? mana : std::max(mana, uint32(healer->GetMaxPower(POWER_MANA) * rest.NeedPct / 100.0f));
}

bool BotPrepOrders::BeginRest(BotInstanceController& controller, Player* tank, Run& run, Player* healer, uint32 now)
{
    Party::RestState& rest = PartyOf(controller, run).Rest;
    // A place that was not safe a moment ago is looked at again later.
    if (rest.SinceMs || (rest.CheckMs && getMSTimeDiff(rest.CheckMs, now) < REST_CHECK_MS) || healer->IsInCombat() || BotCrossOrders::IsCrossing(healer)
        || BotBoonOrders::HoldsBot(healer) || BotGateOrders::HoldsBot(healer) || healer->GetVehicle() || healer->HasUnitState(UNIT_STATE_JUMPING))
        return false;
    rest.CheckMs = now ? now : 1;
    if (!SafeToSit(healer))
        return false;
    rest.Healer = healer->GetGUID();
    rest.SinceMs = now ? now : 1;
    rest.LeftMs = 0;
    rest.Safe = true;
    rest.AtOnce = false;
    rest.NeedPct = BotDungeonPrepRules::PULL_HEALER_MANA_PCT;
    rest.FromPct = healer->GetPowerPct(POWER_MANA);
    if (healer->isMoving() && BotAI::MayMoveBot(healer, MoveOwner::Run, "healer_rest"))
    {
        healer->GetMotionMaster()->MoveIdle();
        healer->StopMoving();
    }
    RunRow("pull", "healer_rest", healer, run.Group, run.InstanceId).Str("result", "stays").UInt("pull_n", run.Pulls).Real("mana_pct", rest.FromPct)
        .Real("tank_yd", healer->GetExactDist2d(tank)).Emit();
    return true;
}

void BotPrepOrders::UpdateRest(BotInstanceController& controller, Map* map, Run& run, uint32 now)
{
    Party::RestState& rest = PartyOf(controller, run).Rest;
    if (!rest.SinceMs)
        return;
    Player* const healer = ObjectAccessor::GetPlayer(map, rest.Healer);
    Player* const tank = ObjectAccessor::GetPlayer(map, run.Tank);
    auto const ends = [&](char const* result)
    {
        if (healer)
            RunRow("pull", "healer_rest", healer, run.Group, run.InstanceId).Str("result", result).UInt("pull_n", run.Pulls)
                .Real("mana_pct", healer->GetPowerPct(POWER_MANA)).Real("from_pct", rest.FromPct).Real("tank_yd", tank ? healer->GetExactDist2d(tank) : -1.0f)
                .Real("seconds", getMSTimeDiff(rest.SinceMs, now) / 1000.0).Real("way_s", rest.LeftMs ? getMSTimeDiff(rest.LeftMs, now) / 1000.0 : 0.0).Emit();
        rest.SinceMs = rest.LeftMs = rest.CheckMs = 0;
        rest.Healer.Clear();
    };
    if (!healer || !healer->IsAlive() || !tank || !tank->IsAlive() || !tank->GetGroup() || run.Wipe || run.Ending || run.Recovery.Active)
        return ends("ended");
    if (healer->IsInCombat())
        return ends("fights");
    if (rest.LeftMs)
    {
        if (healer->GetExactDist2d(tank) <= REST_REACH_YD)
            return ends("back");
        if (getMSTimeDiff(rest.LeftMs, now) > REST_BACK_MS)
            return ends("late");
        return;
    }
    bool passage = false;
    if (getMSTimeDiff(rest.CheckMs, now) >= REST_CHECK_MS)
    {
        rest.CheckMs = now ? now : 1;
        rest.Safe = SafeToSit(healer);
        passage = BotShelterOrders::PartySeeks(tank) || BotPassageOrders::ComesNext(controller, tank, run);
    }
    BotDungeonPrepRules::Rester const rester = ResterOf(tank, run, rest, healer);
    BotDungeonPrepRules::RestStep const step = BotDungeonPrepRules::StepRest(rester);
    if (step == BotDungeonPrepRules::RestStep::Drinks && !passage)
        return;
    rest.LeftMs = now ? now : 1;
    // Standing up ends the drink.
    if (!healer->IsStandState())
        healer->SetStandState(UNIT_STAND_STATE_STAND);
    RunRow("pull", "healer_rest", healer, run.Group, run.InstanceId).Str("result", "leaves").Str("why", passage ? "together" : BotDungeonPrepRules::RestStepName(step))
        .UInt("pull_n", run.Pulls).Real("mana_pct", rester.ManaPct).Real("from_pct", rest.FromPct).Real("need_pct", rest.NeedPct).Real("tank_yd", rester.BehindYd)
        .Real("way_s", rester.WaySec).Real("stand_s", rester.StandSec).Real("seconds", getMSTimeDiff(rest.SinceMs, now) / 1000.0).Emit();
}

bool BotPrepOrders::RestHolds(BotInstanceController& controller, Player* tank, Run& run, RestAt at, uint32 now)
{
    Group* const group = tank->GetGroup();
    if (!group || !run.PullRoute.KeyLevel || group->isRaidGroup() || run.Wipe || run.Entry || run.Ending)
        return false;
    Party::RestState& rest = PartyOf(controller, run).Rest;
    if (rest.HoldPull != run.Pulls)
    {
        rest.HoldPull = run.Pulls;
        rest.HoldSinceMs = rest.HeldMs = 0;
    }
    // A wait nobody asked for a moment has ended.
    if (rest.HoldSinceMs && getMSTimeDiff(rest.HoldAskedMs, now) > REST_HOLD_GAP_MS)
    {
        rest.HeldMs += getMSTimeDiff(rest.HoldSinceMs, rest.HoldAskedMs);
        rest.HoldSinceMs = 0;
    }
    Player* healer = nullptr;
    bool fights = false;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == tank->GetMap() && member->IsAlive())
        {
            fights = fights || member->IsInCombat();
            if (!healer && member != tank && !IsRealPlayer(member) && sBotRotationMgr->IsPartyHealer(member))
                healer = member;
        }
    if (!healer || fights || rest.HeldMs >= BOT_DUNGEON_HEALER_HOLD_MS)
        return false;

    float const need = at == RestAt::Boss ? BotDungeonPrepRules::BOSS_HEALER_MANA_PCT : BotDungeonPrepRules::PULL_HEALER_MANA_PCT;
    bool const lacksMana = healer->GetMaxPower(POWER_MANA) > 0 && healer->GetPowerPct(POWER_MANA) < need && !HealerRegainsNoMana(healer);
    if (lacksMana && !rest.SinceMs)
        BeginRest(controller, tank, run, healer, now);
    bool const behind = RestsBehind(controller, run, healer);
    if (behind)
    {
        rest.NeedPct = std::max(rest.NeedPct, need);
        rest.AtOnce = at != RestAt::Draw;
    }
    BotDungeonPrepRules::Rester const rester = ResterOf(tank, run, rest, healer);
    bool const near = rester.BehindYd <= REST_REACH_YD;
    bool const waits = !behind ? lacksMana || (near && healer->GetHealthPct() < BotDungeonPrepRules::PULL_HEALER_HEALTH_PCT)
        : at != RestAt::Draw || (!near && PartyHurt(tank)) || BotDungeonPrepRules::DrawWaitsForRester(rest.LeftMs != 0, rester);
    auto const row = [&](char const* result, double seconds)
    {
        RunRow("pull", "healer_hold", tank, run.Group, run.InstanceId).Str("result", result).Str("at", at == RestAt::Draw ? "draw" : at == RestAt::Boss ? "boss" : "place")
            .UInt("pull_n", run.Pulls).Real("mana_pct", rester.ManaPct).Real("need_pct", need).Real("hp_pct", healer->GetHealthPct()).Bool("behind", behind)
            .Bool("on_way", rest.LeftMs != 0).Real("healer_yd", rester.BehindYd).Real("way_s", rester.WaySec).Real("stand_s", rester.StandSec)
            .Real("tank_hp_pct", tank->GetHealthPct()).Real("seconds", seconds).Emit();
    };
    uint32 const heldMs = rest.HeldMs + (rest.HoldSinceMs ? getMSTimeDiff(rest.HoldSinceMs, now) : 0);
    if (!waits || heldMs >= BOT_DUNGEON_HEALER_HOLD_MS)
    {
        if (rest.HoldSinceMs)
        {
            EndHold(controller, tank, HOLD_HEALERS, waits, now);
            row(waits ? "gave_up" : "ready", heldMs / 1000.0);
            rest.HoldSinceMs = 0;
        }
        rest.HeldMs = heldMs;
        return false;
    }
    if (!rest.HoldSinceMs)
    {
        rest.HoldSinceMs = now ? now : 1;
        row("held", heldMs / 1000.0);
    }
    rest.HoldAskedMs = now;
    GiveHold(controller, tank, run, HOLD_HEALERS, now);
    BotGuideWalkOrders::KeepGuideClocks(run, now);
    return true;
}

bool BotPrepOrders::ReopenHolds(BotInstanceController& controller, Player* tank, Run& run, uint32 now, bool movementOverridden)
{
    Party& party = PartyOf(controller, run);
    if (!party.HealerHoldReopen)
        return false;
    if (HealersHold(controller, tank, run, now, movementOverridden, /*goesOn=*/false))
        return true;
    party.HealerHoldReopen = false;
    return false;
}

void BotPrepOrders::NoteResume(BotInstanceController& controller, Player const* voice, Run& run)
{
    Party& party = PartyOf(controller, run);
    // A boss the pre-pull phase ran for that stands alive, hostile and out of combat at the resume: the attempt ended
    // without a kill (a wipe, the boss's reset). Its pre-pull starts afresh, and a pull still committed to it is let go,
    // so that the next tick picks the boss again - a re-open of the committed pack has no pre-pull phase.
    if (Creature* const boss = ObjectAccessor::GetCreature(*voice, party.PrePull.Done);
        boss && boss->IsAlive() && !boss->IsInCombat() && !boss->IsFriendlyTo(voice))
    {
        if (std::find(run.Pack.begin(), run.Pack.end(), boss->GetGUID()) != run.Pack.end())
        {
            run.Pack.clear();
            run.PackAlive.clear();
            run.Pull = {};
        }
        party.PrePull = {};
    }
    // Creatures the puller left a fight to (`UpdateLeftover`) are the party's fight again, and no pull is brought to them.
    run.Pull.Leftover.clear();
    run.Pull.LeftoverSinceMs = 0;
    run.Pull.OverlapPull = 0;
    run.Pull.OverlapPulls = 0;
    run.Pull.OverlapBoss.Clear();
    run.Pull.OverlapPickMs = 0;
    party.OverlapTooHeavy.clear();
    party.Fighting.clear();
    party.FightingMs = 0;
    party.OverlapAskMs = 0;
    party.OverlapRetryMs = 0;
    party.HealerHoldSinceMs = 0;
    party.Rest = {};
    party.HealerHoldSpentPull = std::numeric_limits<uint32>::max();
    party.HealerHoldReopen = !run.Pack.empty();
}

bool BotPrepOrders::HealersHolding(BotInstanceController& controller, Run const& run)
{
    return PartyOf(controller, run).HealerHoldSinceMs != 0 || RestHolding(controller, run, getMSTime());
}

bool BotPrepOrders::HealersGaveUp(BotInstanceController& controller, Run const& run)
{
    return PartyOf(controller, run).HealerHoldSpentPull + 1 == run.Pulls;
}

void BotPrepOrders::LoadEntryQuests()
{
    g_entryQuests.clear();

    uint32 rows = 0;
    if (QueryResult result = WorldDatabase.Query("SELECT map_id, quest_id, giver_entry FROM bot_instance_entry_quest ORDER BY map_id, quest_id"))
    {
        do
        {
            Field* const fields = result->Fetch();
            EntryQuest row;
            uint32 const mapId = fields[0].GetUInt32();
            row.QuestId = fields[1].GetUInt32();
            row.GiverEntry = fields[2].GetUInt32();
            if (!row.QuestId || !row.GiverEntry)
                continue;
            g_entryQuests[mapId].push_back(row);
            ++rows;
        } while (result->NextRow());
    }

    BotEvent("Debug", "startup", "entry_quests").By("framework").UInt("rows", rows).UInt("maps", g_entryQuests.size()).Emit();
}

uint32 BotPrepOrders::TakeEntryQuestsAtEntrance(Player* member, std::string& missed)
{
    uint32 rewarded = 0;
    auto const miss = [&](std::string const& text) { missed += (missed.empty() ? "" : ", ") + text; };
    if (!member || !member->IsInWorld())
        return rewarded;

    std::map<uint32, std::vector<EntryQuest>>::const_iterator const rows = g_entryQuests.find(member->GetMapId());
    if (rows == g_entryQuests.end())
        return rewarded;

    for (EntryQuest const& row : rows->second)
    {
        if (member->IsQuestRewarded(row.QuestId))
            continue;
        Quest const* const quest = sObjectMgr->GetQuestTemplate(row.QuestId);
        if (!quest)
        {
            miss(Trinity::StringFormat("{} no quest template", row.QuestId));
            continue;
        }
        Creature* const giver = member->FindNearestCreature(row.GiverEntry, BOT_DUNGEON_ENTRY_QUEST_RADIUS, true);
        if (!giver)
        {
            miss(Trinity::StringFormat("{} no giver {} within {:.0f} yd", row.QuestId, row.GiverEntry, BOT_DUNGEON_ENTRY_QUEST_RADIUS));
            continue;
        }
        if (member->GetQuestStatus(row.QuestId) == QUEST_STATUS_NONE)
        {
            if (!member->CanTakeQuest(quest, false) || !member->CanAddQuest(quest, false))
            {
                miss(Trinity::StringFormat("{} cannot be taken", row.QuestId));
                continue;
            }
            member->AddQuestAndCheckCompletion(quest, giver);
        }
        if (member->GetQuestStatus(row.QuestId) == QUEST_STATUS_COMPLETE && member->CanRewardQuest(quest, false))
            member->RewardQuest(quest, LootItemType::Item, 0, giver, false);
        if (member->IsQuestRewarded(row.QuestId))
            ++rewarded;
        else
            miss(Trinity::StringFormat("{} status {}", row.QuestId, uint32(member->GetQuestStatus(row.QuestId))));
    }
    return rewarded;
}
