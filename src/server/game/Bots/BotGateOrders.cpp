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

#include "BotGateOrders.h"
#include "BotGuideWalkOrders.h"
#include "BotPullChainOrders.h"
#include "BotTravelMgr.h"
#include "BotAI.h"
#include "BotGuideMgr.h"
#include "BotInstanceController.h"
#include "BotInstanceLog.h"
#include "BotAfterTankOrders.h"
#include "BotAggroMap.h"
#include "BotCarryOrders.h"
#include "BotCrossOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotDungeonPrepRules.h"
#include "BotGateRules.h"
#include "BotHoldOrders.h"
#include "BotOfferingOrders.h"
#include "BotGatherCapacity.h"
#include "BotKeystoneOrders.h"
#include "BotOrderEmit.h"
#include "BotPaceOrders.h"
#include "BotPatrolOrders.h"
#include "BotPatrolRules.h"
#include "BotPrepOrders.h"
#include "BotPullApproachOrders.h"
#include "BotPullerOrders.h"
#include "BotRotationMgr.h"
#include "BotSpawnIndex.h"
#include "BotSteer.h"
#include "BotWakeGate.h"
#include "BotWayOrders.h"
#include "BotWayRules.h"
#include "ConditionMgr.h"
#include "InstanceBotInfo.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "PathGenerator.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include <algorithm>
#include <optional>
#include <shared_mutex>

namespace
{
    using BotGateRules::Part;
    using BotGateRules::Stall;
    using BotGateRules::Stand;
    using BotGateRules::UseEnd;
    using BotOrder::GateStep;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;

    // How close the puller stands to a spawn before a member uses it, how long a gate may hold its step, and the failed
    // uses after which a spawn is given up.
    constexpr float GATE_ARRIVE_YARDS = 8.0f;
    constexpr uint32 GATE_MAX_MS = 900000;
    constexpr uint32 GATE_SETTLE_MS = 3500;   // a click's cast (Den of Nalorakk's Placing Offering, 2 s) ends before the next use
    // A spawn the puller gets no nearer than a yard to in this long (the approach to a use link ended without a crossing,
    // or the walk cannot reach it) is given up, so the march never walks at an unreachable target for ever.
    constexpr uint32 GATE_STALL_MS = 120000;
    constexpr uint32 GATE_MAX_FAILS = 5;
    // A spawn given up is open again after the first time, longer by it with each time it was given up, and at most after the second.
    constexpr uint32 GATE_ASIDE_MS = 30000;
    constexpr uint32 GATE_ASIDE_MAX_MS = 180000;
    // How often a gate given up is looked at for an unused spawn.
    constexpr uint32 GATE_LOOK_MS = 10000;
    // The gate's clocks run while the gate leads the walk. A gap this long between two evaluations (the party fought, or
    // the route's pull came first) moves the clocks on by the gap; a gap of the second length also drops the chosen
    // spawn, so the next is chosen from where the party stands now.
    constexpr uint32 GATE_GAP_MS = 2000;
    constexpr uint32 GATE_REPICK_GAP_MS = 15000;
    // A held use: a member sent walking to the spawn holds its feet for the walk and is not asked again for this long, so
    // the members already in reach start their channels meanwhile.
    constexpr uint32 GATE_HELD_WALK_MS = 3000;
    constexpr uint32 GATE_MOVE_MS = 2000;     // the puller's walk is issued again after this
    constexpr uint32 GATE_TRY_MS = 250;
    /// A refusal that is not counted against its spawn is written at most this often.
    constexpr uint32 GATE_REFUSED_ROW_MS = 10000;
    /// An order no longer asked for this long is closed; a closed record stays on the board this long.
    constexpr uint32 ASK_GAP_MS = 5000;
    constexpr uint32 KEEP_MS = 60000;

    // The errands: shared out this often; the way off the party's own during the route's pulls (the +24 reference's Berry Bush
    // is 18 yd off its way to the first gather); a use that calls a creature only this near the puller, and the healer
    // gathers only this near it; the time a use itself may take; a wait with nothing to use before the gate is given up.
    constexpr uint32 GATE_SHARE_MS = 500;
    constexpr float GATE_ROUTE_DETOUR_YD = 40.0f;
    // The way off the party's own between two pulls, and how much nearer a free member stands to the puller's spawn to take it.
    constexpr float GATE_BETWEEN_DETOUR_YD = 90.0f;
    constexpr float GATE_LEAVE_YD = 16.0f;
    constexpr float GATE_FINISH_YD = 30.0f;         // a use this near the puller is no way off the creatures it still fights
    // How much longer than the straight one a member's way round a creature may be.
    constexpr float GATE_ROUND_YD = 40.0f;
    // A way over the floor that ends this near a spawn leads to it.
    constexpr float GATE_WAY_ENDS_YD = 5.0f;
    constexpr float GATE_WAKES_YD = 60.0f;
    // The way to a guarded spawn and back from a party that near.
    constexpr float GATE_GUARD_DETOUR_YD = 2.0f * GATE_WAKES_YD;
    constexpr uint32 GATE_ERRAND_USE_MS = 15000;
    // An errand's member that stands this long on its way is stuck, and is sent to no spawn for a while.
    constexpr uint32 GATE_STUCK_MS = 3000;
    constexpr uint32 GATE_STUCK_REST_MS = 15000;
    // The seconds a use that calls a creature takes before the creature comes (the Berry Bush's cast).
    constexpr double GATE_CALL_USE_SEC = 3.0;
    // A guard stands or comes down within this of its spawn (the Berry Bush's perch is 25 yd off); its control is up this long
    // after it was asked (the walk from the draw's reach and the guard's own way), and outlasts the use by the second time.
    constexpr float GATE_GUARD_YD = 40.0f;
    constexpr uint32 GATE_GUARD_BOUND_MS = 20000;
    constexpr uint32 GATE_GUARD_LEAVE_MS = 5000;
    constexpr uint32 GATE_WAIT_MS = 60000;
    constexpr uint32 GATE_ERRAND_WALK_MS = 3000;
    // A member at a spawn leaves it when a patrol notices it there within this long.
    constexpr float GATE_PATROL_SEC = 2.0f;
    constexpr float GATE_CLICK_YARDS = 2.0f;
    /// A place apart from its spawn is this far inside the click's reach and this far outside the creatures' reach; the member clicks this near it.
    constexpr float GATE_APART_SPARE_YARDS = 0.5f;
    constexpr float GATE_APART_CLEAR_YARDS = 1.0f;
    constexpr float GATE_APART_ARRIVE_YARDS = 1.0f;
    /// The place beside lasting ground a member clicks from is at least this far inside its reach, and its walk's waypoint is moved off the ground this far.
    constexpr float GATE_COVERED_SPARE_YARDS = 1.0f;
    constexpr float GATE_WAYPOINT_OFF_YARDS = 8.0f;

    /// Whether \a member's own cast, channel or aura (Bladestorm) refuses its other casts now: a click made meanwhile fails.
    bool HeldByOwnSpell(Player const* member)
    {
        return member->HasUnitState(UNIT_STATE_CASTING) || member->HasAuraType(SPELL_AURA_DISABLE_CASTING_EXCEPT_ABILITIES);
    }

    constexpr uint64 SPAWN_ID_MASK = 0xFFFFFFFFFFFFFFull;

    std::shared_mutex GatesLock;
    std::map<uint32, std::vector<BotGateOrders::Gate>> GatesByMap;   // guarded by GatesLock

    struct Point
    {
        float X = 0.0f;
        float Y = 0.0f;
    };

    /// The gate of \a gates whose boss \a step kills, or null.
    BotGateOrders::Gate const* GateOf(std::vector<BotGateOrders::Gate> const& gates, BotGuideStep const& step)
    {
        if (gates.empty())
            return nullptr;
        std::vector<uint32> const entries = step.NpcEntries();
        for (BotGateOrders::Gate const& gate : gates)
            if (gate.BossEntry == step.NpcId || std::find(entries.begin(), entries.end(), gate.BossEntry) != entries.end())
                return &gate;
        return nullptr;
    }

    /// The channelled click spell of a gate's creature use, 0 for none. A channelled use is held: every member that does not
    /// heal keeps a channel up at the same spawn until the world state is reached (a ritual many players feed at once), where
    /// any other use is spent by one member.
    uint32 HeldClickSpell(BotGateOrders::GateUse const& use)
    {
        if (use.UseType != 2)
            return 0;
        for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(use.Entry))
            if (SpellInfo const* spell = sSpellMgr->GetSpellInfo(info.spellId, DIFFICULTY_NONE))
                if (spell->IsChanneled())
                    return info.spellId;
        return 0;
    }

    /// Whether \a user casts or channels a click spell of the creature \a entry now.
    bool UsesCreature(Player const* user, uint32 entry)
    {
        for (CurrentSpellTypes const type : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
            if (Spell const* const spell = user->GetCurrentSpell(type))
                for (auto const& [clicked, info] : sObjectMgr->GetSpellClickInfoMapBounds(entry))
                    if (info.spellId == spell->GetSpellInfo()->Id)
                        return true;
        return false;
    }

    /// Whether the core refuses the click on \a use in combat.
    bool NeedsPeace(BotGateOrders::GateUse const& use)
    {
        if (use.UseType == 2)
            for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(use.Entry))
                if (SpellInfo const* const spell = sSpellMgr->GetSpellInfo(info.spellId, DIFFICULTY_NONE); spell && spell->HasAttribute(SPELL_ATTR0_NOT_IN_COMBAT_ONLY_PEACEFUL))
                    return true;
        return false;
    }

    /// The shortest range of \a use's click spells from the member's place to the creature's; 0 for none.
    float ClickRange(BotGateOrders::GateUse const& use)
    {
        float yd = 0.0f;
        if (use.UseType == 2)
            for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(use.Entry))
                if (SpellInfo const* const spell = sSpellMgr->GetSpellInfo(info.spellId, DIFFICULTY_NONE))
                    if (float const range = spell->GetMaxRange(false); range > 0.0f && (yd <= 0.0f || range < yd))
                        yd = range;
        return yd;
    }

    /// Whether a click spell of \a use opens an object beside the creature: the core measures its range to the object's place, without the bodies.
    bool OpensObject(BotGateOrders::GateUse const& use)
    {
        if (use.UseType == 2)
            for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(use.Entry))
                if (SpellInfo const* const spell = sSpellMgr->GetSpellInfo(info.spellId, DIFFICULTY_NONE); spell && spell->HasEffect(SPELL_EFFECT_OPEN_LOCK))
                    return true;
        return false;
    }

    /// \a user leaves a shapeshift form that refuses a click spell of the creature \a entry.
    void LeaveForm(Player* user, uint32 entry)
    {
        ShapeshiftForm const form = user->GetShapeshiftForm();
        if (form == FORM_NONE)
            return;
        for (auto const& [clicked, info] : sObjectMgr->GetSpellClickInfoMapBounds(entry))
            if (SpellInfo const* const spell = sSpellMgr->GetSpellInfo(info.spellId, DIFFICULTY_NONE); spell && spell->CheckShapeshift(form) != SPELL_CAST_OK)
            {
                user->RemoveAurasByType(SPELL_AURA_MOD_SHAPESHIFT);
                return;
            }
    }

    /// How long a member stands for \a use: its click spell's length, the longest of several (`ReckonedUseMs`).
    uint32 UseMsOf(BotGateOrders::GateUse const& use)
    {
        uint32 ms = 0;
        if (use.UseType == 2)
            for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(use.Entry))
                if (SpellInfo const* const spell = sSpellMgr->GetSpellInfo(info.spellId, DIFFICULTY_NONE))
                    ms = std::max(ms, BotGateRules::ReckonedUseMs(spell->CalcCastTime(), spell->IsChanneled() ? uint32(std::max(0, spell->GetMaxDuration())) : 0));
        return ms;
    }

    /// How far from the creature \a live a member's click on it reaches: the shortest range of its click spells.
    float ClickReach(Player const* member, Creature const* live)
    {
        float reachYd = 0.0f;
        for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(live->GetEntry()))
            if (SpellInfo const* spell = sSpellMgr->GetSpellInfo(info.spellId, DIFFICULTY_NONE))
                if (float const yd = spell->GetMaxRange(false); !reachYd || yd < reachYd)
                    reachYd = yd;
        return reachYd > 0.0f ? reachYd + member->GetCombatReach() + live->GetCombatReach() : 0.0f;
    }

    /// Whether the spawn of an executed use is spent: gone, or no longer to be clicked.
    bool SpawnSpent(Map* map, uint64 key)
    {
        if ((key >> 56) == 2)
        {
            Creature const* const live = map->GetCreatureBySpawnId(key & SPAWN_ID_MASK);
            return !live || !live->IsAlive() || !live->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        }
        GameObject const* const live = map->GetGameObjectBySpawnId(key & SPAWN_ID_MASK);
        return !live || !live->isSpawned() || live->HasFlag(GO_FLAG_NOT_SELECTABLE);
    }

    char const* UseTypeName(uint8 useType)
    {
        return useType == 1 ? "gameobject" : "creature";
    }
}

// ---- the table --------------------------------------------------------------------------------------------------------

uint32 BotGateOrders::LoadTable()
{
    std::map<uint32, std::vector<Gate>> fresh;
    uint32 rows = 0;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_GATES)))
    {
        do
        {
            Field* const fields = result->Fetch();
            uint32 const mapId = fields[0].GetUInt32();
            uint32 const boss = fields[1].GetUInt32();
            std::string const type = fields[2].GetString();
            GateUse use;
            use.UseType = type == "gameobject" ? 1 : type == "creature" ? 2 : 0;
            use.Entry = fields[3].GetUInt32();
            use.HasGossip = !fields[4].IsNull() && !fields[5].IsNull();
            use.GossipMenu = fields[4].IsNull() ? 0 : fields[4].GetUInt32();
            use.GossipOption = fields[5].IsNull() ? 0 : fields[5].GetUInt32();
            if (!use.UseType || !use.Entry)
                continue;

            std::vector<Gate>& gates = fresh[mapId];
            auto it = std::find_if(gates.begin(), gates.end(), [boss](Gate const& gate) { return gate.BossEntry == boss; });
            if (it == gates.end())
            {
                Gate gate;
                gate.BossEntry = boss;
                gate.WsId = fields[6].GetUInt32();
                gate.WsValue = fields[7].GetInt32();
                gates.push_back(std::move(gate));
                it = gates.end() - 1;
            }
            it->Uses.push_back(use);
            ++rows;
        } while (result->NextRow());
    }

    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_GATE_STAGES)))
    {
        do
        {
            Field* const fields = result->Fetch();
            uint32 const boss = fields[1].GetUInt32();
            uint8 const useType = fields[2].GetString() == "gameobject" ? 1 : 2;
            uint32 const entry = fields[3].GetUInt32();
            auto const gates = fresh.find(fields[0].GetUInt32());
            if (gates == fresh.end())
                continue;
            for (Gate& gate : gates->second)
                for (GateUse& use : gate.Uses)
                    if (gate.BossEntry == boss && use.UseType == useType && use.Entry == entry)
                    {
                        use.Part = fields[4].GetString() == "gathers" ? Part::Gathers : Part::Spends;
                        use.PartWs = fields[5].GetUInt32();
                        use.PartNeeded = fields[6].GetInt32();
                        use.Wakes = fields[7].GetUInt8() != 0;
                        use.CallsEntry = fields[8].GetUInt32();
                        use.GuardEntry = fields[9].GetUInt32();
                    }
        } while (result->NextRow());
    }

    std::unique_lock<std::shared_mutex> guard(GatesLock);
    GatesByMap.swap(fresh);
    return rows;
}

std::vector<BotGateOrders::Gate> BotGateOrders::GatesOf(uint32 mapId)
{
    std::shared_lock<std::shared_mutex> guard(GatesLock);
    auto const it = GatesByMap.find(mapId);
    return it == GatesByMap.end() ? std::vector<Gate>() : it->second;
}

std::vector<uint32> BotGateOrders::GateMaps()
{
    std::shared_lock<std::shared_mutex> guard(GatesLock);
    std::vector<uint32> maps;
    for (auto const& [mapId, gates] : GatesByMap)
        maps.push_back(mapId);
    return maps;
}

// ---- the lane's state and orders --------------------------------------------------------------------------------------

BotGateOrders::Party& BotGateOrders::PartyOf(BotInstanceController& controller, Run const& run)
{
    return controller.GateState().Parties[run.Group];
}

BotGateOrders::Party const* BotGateOrders::FindParty(BotInstanceController& controller, Run const& run)
{
    std::map<ObjectGuid, Party> const& parties = controller.GateState().Parties;
    auto const it = parties.find(run.Group);
    return it == parties.end() ? nullptr : &it->second;
}

uint64 BotGateOrders::Issue(BotOrder::Board& board, Player* bot, Run const& run, GateStep step, Target const& target, uint32 spell, uint32 now)
{
    Order order;
    order.Kind = OrderKind::Gate;
    order.Bot = bot->GetGUID();
    order.BotName = bot->GetName();
    order.Party = run.Group;
    order.TargetEntry = target.Spawn.Entry;
    order.Spell = spell;
    order.Gate.Step = step;
    order.Gate.BossEntry = target.Of.BossEntry;
    order.Gate.UseType = target.Spawn.Type;
    order.Gate.SpawnKey = target.Spawn.Key;
    order.Gate.X = target.Spawn.X;
    order.Gate.Y = target.Spawn.Y;
    order.Gate.Z = target.Spawn.Z;
    order.Gate.WsId = target.Of.WsId;
    order.Gate.AskedMs = now;
    order.Gate.Staged = step == GateStep::Use && target.Of.Uses[target.Spawn.UseIdx].Part != Part::Any;
    order.Gate.Alone = step == GateStep::Use && (!spell || order.Gate.Staged);
    Order& issued = board.Issue(std::move(order), now);
    board.SetState(issued, OrderState::Accepted, Reason::None, now);
    return issued.Id;
}

void BotGateOrders::CloseWalk(BotOrder::Board& board, ObjectGuid party, OrderState state, Reason why, uint32 now)
{
    for (Order& order : board.Of(OrderKind::Gate))
        if (order.Party == party && order.Gate.Step == GateStep::Walk && BotOrder::IsOpen(order.State))
            board.SetState(order, state, why, now);
}

void BotGateOrders::CloseUses(BotOrder::Board& board, ObjectGuid party, Reason why, uint32 now)
{
    for (Order& order : board.Of(OrderKind::Gate))
        if (order.Party == party && order.Gate.Step == GateStep::Use && BotOrder::IsUnfired(order.State))
            board.SetState(order, OrderState::Cancelled, why, now);
}

void BotGateOrders::Plan(BotInstanceController& controller, InstanceMap* map)
{
    uint32 const now = getMSTime();
    BotOrder::Board& board = controller.OrderBoard();

    // The errands of the runs whose gate is short, during the route's pulls too.
    for (ObjectGuid const& groupGuid : controller.RunGroups())
    {
        Run* const run = controller.FindRun(groupGuid);
        if (!run || map->GetId() != run->MapId)
            continue;
        Player* const puller = ObjectAccessor::GetPlayer(map, run->Tank);
        if (puller && puller->IsAlive() && !run->Wipe && !run->Ending)
            TakeUpAgain(controller, puller, *run, now);
        BotGuideStep const* const step = run->Guided ? BotGuideWalkOrders::CurrentGuideStep(*run) : nullptr;
        std::vector<Gate> const gates = GatesOf(run->MapId);
        Gate const* const gate = step && step->Action == BotGuideAction::Kill ? GateOf(gates, *step) : nullptr;
        if (!gate || !puller || !puller->IsAlive() || run->Wipe || run->Ending || BotKeystoneOrders::Starting(*run)
            || !Pending(controller, puller, *run, *step))
        {
            CloseUses(board, run->Group, Reason::NeedGone, now);
            continue;
        }
        Party& party = PartyOf(controller, *run);
        if (party.ShareMs && getMSTimeDiff(party.ShareMs, now) < GATE_SHARE_MS)
            continue;
        if (party.BuiltBoss != gate->BossEntry)
            BuildSpawns(party, *gate, puller, *run);
        ShareErrands(controller, party, puller, *run, *gate, now, party.EvalMs && getMSTimeDiff(party.EvalMs, now) < GATE_GAP_MS);
    }

    for (Order& order : board.Of(OrderKind::Gate))
    {
        if (!BotOrder::IsOpen(order.State))
            continue;
        if (!controller.FindRun(order.Party))
            board.SetState(order, OrderState::Cancelled, Reason::WindowClosed, now);
        else if (order.State == OrderState::Fired)
        {
            Player* const user = ObjectAccessor::GetPlayer(map, order.Bot);
            bool channelling = user && ((order.Spell && user->HasAura(order.Spell)) || UsesCreature(user, order.TargetEntry));
            order.Gate.Begun = order.Gate.Begun || channelling;
            // Another member's use raises the world state too: one with a stage is over when its own spawn is spent.
            bool const effect = SpawnSpent(map, order.Gate.SpawnKey) || (!order.Gate.Staged && WorldStateMgr::GetValue(int32(order.Gate.WsId), map) > order.Gate.WsBefore);
            Run* const userRun = controller.FindRun(order.Party);
            bool const pullers = order.Bot == userRun->Tank;
            // A member that is attacked while it stands at its spawn, or is about to be, breaks off and goes to its party.
            if (channelling && !effect && order.Gate.Errand && !order.Gate.Held
                && (BotGateRules::LossOf(StateOf(controller, *userRun, user)) == BotGateRules::Loss::Beset
                    || BotWayOrders::PatrolComes(user, user->GetPositionX(), user->GetPositionY(), user->GetPositionZ(), 0.0f, GATE_PATROL_SEC)))
            {
                user->InterruptNonMeleeSpells(false);
                PartyOf(controller, *userRun).Spent.erase(order.Gate.SpawnKey);
                RunRow("gate", "broken_off", user, order.Party, userRun->InstanceId).UInt("boss", order.Gate.BossEntry)
                    .UInt("spawn", order.Gate.SpawnKey & SPAWN_ID_MASK).UInt("ms", getMSTimeDiff(order.StateMs, now)).Emit();
                board.SetState(order, OrderState::Cancelled, Reason::Busy, now);
                continue;
            }
            // The puller stands for its own use as long as that takes.
            if (pullers && channelling)
                PartyOf(controller, *userRun).SettleMs = now + GATE_SETTLE_MS;
            // One member's channel has nothing left to give once the spawn is spent.
            if (channelling && order.Gate.Alone && effect)
            {
                if (Player* const caster = ObjectAccessor::GetPlayer(map, order.Bot))
                {
                    caster->InterruptSpell(CURRENT_CHANNELED_SPELL);
                    caster->RemoveAurasDueToSpell(order.Spell);
                }
                channelling = false;
            }
            uint32 const sinceMs = getMSTimeDiff(order.StateMs, now);
            UseEnd const end = BotGateRules::UseEndOf(effect, channelling, sinceMs, GATE_SETTLE_MS, order.Gate.Staged && order.Gate.Begun);
            if (end != UseEnd::Open && order.Gate.Staged)
            {
                if (pullers && order.Gate.Begun)
                    PartyOf(controller, *userRun).SettleMs = now;
                if (user)
                    RunRow("gate", "use_end", user, order.Party, userRun->InstanceId).Str("result", end == UseEnd::Landed ? "landed" : "missed")
                        .UInt("boss", order.Gate.BossEntry).UInt("use_entry", order.TargetEntry).UInt("spawn", order.Gate.SpawnKey & SPAWN_ID_MASK)
                        .UInt("ms", sinceMs).Bool("begun", order.Gate.Begun).Bool("errand", order.Gate.Errand).Emit();
            }
            if (end == UseEnd::Landed)
                board.SetState(order, OrderState::Landed, Reason::None, now);
            else if (end == UseEnd::Missed)
            {
                board.SetState(order, OrderState::Missed, Reason::NoOutcome, now);
                // A cast that broke spent nothing: the spawn is free again, after its last try later.
                if (order.Gate.Staged)
                {
                    Party& party = PartyOf(controller, *controller.FindRun(order.Party));
                    party.Spent.erase(order.Gate.SpawnKey);
                    if (BotGateRules::GivesUpSpawn(false, ++party.Fails[order.Gate.SpawnKey], GATE_MAX_FAILS))
                        SetAside(party, order.Gate.SpawnKey, now);
                }
            }
        }
        else if (order.Gate.Errand)
        {
            Player* const member = ObjectAccessor::GetPlayer(map, order.Bot);
            BotGateRules::Loss const loss = member ? BotGateRules::LossOf(StateOf(controller, *controller.FindRun(order.Party), member))
                : BotGateRules::Loss::NotOrdered;
            if (member && (!order.Gate.StoodMs || member->HasUnitState(UNIT_STATE_CASTING)
                || member->GetExactDist2d(order.Gate.StoodX, order.Gate.StoodY) > 1.0f))
            {
                order.Gate.StoodX = member->GetPositionX();
                order.Gate.StoodY = member->GetPositionY();
                order.Gate.StoodMs = now ? now : 1;
            }
            if (Run const* const run = controller.FindRun(order.Party); run && run->Gates.WalkFight
                && (loss == BotGateRules::Loss::Fighting || loss == BotGateRules::Loss::Beset))
                PartyOf(controller, *run).BrokenOff.insert(order.Gate.SpawnKey);
            if (loss == BotGateRules::Loss::None && BotOrder::IsUnfired(order.State) && order.Bot != controller.FindRun(order.Party)->Tank
                && member->GetExactDist2d(order.Gate.X, order.Gate.Y) > GATE_ARRIVE_YARDS && NeedsHealerAt(member, order.Gate.X, order.Gate.Y))
            {
                board.SetState(order, OrderState::Cancelled, Reason::NeedGone, now);
                if (BotAI* const ai = dynamic_cast<BotAI*>(member->GetAI()))
                    ai->ReleaseMove(MoveOwner::Run, "dungeon_gate_errand");
                Run const& run = *controller.FindRun(order.Party);
                RunRow("gate", "turned_back", member, run.Group, run.InstanceId).UInt("spawn", order.Gate.SpawnKey & SPAWN_ID_MASK).Str("why", "harmed")
                    .Real("yd", member->GetExactDist2d(order.Gate.X, order.Gate.Y)).Real("hp_pct", member->GetHealthPct()).Emit();
            }
            else if (loss != BotGateRules::Loss::None)
                board.SetState(order, OrderState::Cancelled, loss == BotGateRules::Loss::Dead ? Reason::Dead
                    : loss == BotGateRules::Loss::Controlled ? Reason::Stunned : Reason::Busy, now);
            else if (getMSTimeDiff(order.Gate.AskedMs, now) > order.Gate.BoundMs)
            {
                board.SetState(order, OrderState::Expired, Reason::Deadline, now);
                Party& party = PartyOf(controller, *controller.FindRun(order.Party));
                // The members did not get there in time: the spawn itself can still be used, by the puller.
                if (BotGateRules::GivesUpSpawn(false, ++party.ErrandFails[order.Gate.SpawnKey], GATE_MAX_FAILS))
                    party.NoErrand.insert(order.Gate.SpawnKey);
            }
        }
        else if (BotOrder::Diff(now, order.Gate.AskedMs) > int64(ASK_GAP_MS))
            board.SetState(order, OrderState::Cancelled, Reason::NeedGone, now);
    }
    board.EraseIf([now](Order const& order)
    {
        return order.Kind == OrderKind::Gate && !BotOrder::IsOpen(order.State) && BotOrder::Diff(now, order.StateMs) > int64(KEEP_MS);
    });
    BotOrder::EmitChanges(board, map);
}

bool BotGateOrders::HeldAtUse(BotInstanceController& controller, Run const& run, Player const* member)
{
    Party const* const party = FindParty(controller, run);
    if (!party)
        return false;
    auto const held = party->HeldUsers.find(member->GetGUID());
    return held != party->HeldUsers.end() && member->HasAura(held->second);
}

uint64 BotGateOrders::WalkOf(BotInstanceController& controller, Run const& run, Player const* puller)
{
    for (Order const& order : std::as_const(controller.OrderBoard()).Of(OrderKind::Gate))
        if (order.Bot == puller->GetGUID() && order.Party == run.Group && order.Gate.Step == GateStep::Walk && BotOrder::IsOpen(order.State))
            return order.Gate.SpawnKey;
    return 0;
}

uint64 BotGateOrders::ErrandOf(BotInstanceController& controller, Run const& run, Player const* member)
{
    for (Order const& order : std::as_const(controller.OrderBoard()).Of(OrderKind::Gate))
        if (order.Bot == member->GetGUID() && order.Party == run.Group && order.Gate.Errand && BotOrder::IsOpen(order.State))
            return order.Gate.SpawnKey;
    return 0;
}

bool BotGateOrders::OnErrand(BotInstanceController& controller, Run const& run, Player const* member)
{
    return ErrandOf(controller, run, member) != 0;
}

bool BotGateOrders::AttackAllowed(Player const* bot, Unit const* target)
{
    if (!bot->GetMap() || !bot->GetMap()->IsDungeon())
        return true;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return true;
    for (Order const& order : std::as_const(controller->OrderBoard()).Of(OrderKind::Gate))
        if (order.Bot == bot->GetGUID() && order.Gate.Errand && BotOrder::IsOpen(order.State))
        {
            Run const* const run = controller->FindRun(order.Party);
            Player const* const puller = run ? ObjectAccessor::GetPlayer(*bot, run->Tank) : nullptr;
            return !puller || BotGateRules::AttacksOnErrand(true, bot->GetExactDist2d(puller), target->GetVictim() == bot);
        }
    return true;
}

bool BotGateOrders::UsesSpawn(Player const* bot)
{
    if (!bot || !bot->IsAlive() || !bot->GetMap() || !bot->GetMap()->IsDungeon() || !bot->HasUnitState(UNIT_STATE_CASTING))
        return false;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return false;
    for (Order const& order : std::as_const(controller->OrderBoard()).Of(OrderKind::Gate))
        if (order.Bot == bot->GetGUID() && order.State == OrderState::Fired)
            return true;
    return false;
}

bool BotGateOrders::HoldsBot(Player const* bot)
{
    if (!bot || !bot->IsAlive() || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return false;
    for (Order const& order : std::as_const(controller->OrderBoard()).Of(OrderKind::Gate))
        if (order.Bot == bot->GetGUID() && order.Gate.Alone && BotOrder::IsOpen(order.State)
            && (order.State == OrderState::Fired ? bot->HasUnitState(UNIT_STATE_CASTING) : order.Gate.Errand))
            return true;
    return false;
}

// ---- the decision -----------------------------------------------------------------------------------------------------

void BotGateOrders::NoteDone(Party& party, Gate const& gate, Player* puller, Run const& run, int32 have)
{
    if (party.DoneLogged.insert(gate.BossEntry).second)
        RunRow("gate", "done", puller, run.Group, run.InstanceId).UInt("boss", gate.BossEntry).UInt("world_state", gate.WsId)
            .Int("value", have).Int("needed", gate.WsValue).UInt("uses", party.Uses)
            .Real("s", party.StartMs ? getMSTimeDiff(party.StartMs, getMSTime()) / 1000.0 : 0.0).Emit();
}

bool BotGateOrders::Pending(BotInstanceController& controller, Player* puller, Run const& run, BotGuideStep const& step)
{
    if (step.Action != BotGuideAction::Kill || !run.Guided || !puller->GetMap())
        return false;
    std::vector<Gate> const gates = GatesOf(run.MapId);
    Gate const* const gate = GateOf(gates, step);
    if (!gate)
        return false;
    Party const* const party = FindParty(controller, run);
    int32 const have = WorldStateMgr::GetValue(int32(gate->WsId), puller->GetMap());
    Stand const stand = BotGateRules::StandOf(party && party->GaveUp.count(gate->BossEntry), have, gate->WsValue);
    // The guide's walk decides the gate only between fights: the question from a fight sees it reached first.
    if (stand == Stand::Reached && party)
        NoteDone(PartyOf(controller, run), *gate, puller, run, have);
    return stand == Stand::Short;
}

void BotGateOrders::BuildSpawns(Party& party, Gate const& gate, Player* puller, Run const& run)
{
    uint32 const mapId = run.MapId;
    int32 const have = WorldStateMgr::GetValue(int32(gate.WsId), puller->GetMap());
    party.BuiltBoss = gate.BossEntry;
    party.LastWs = have;
    party.Spawns.clear();
    for (uint32 i = 0; i < gate.Uses.size(); ++i)
    {
        GateUse const& use = gate.Uses[i];
        uint8 const type = use.UseType == 2 ? 2 : 1;
        for (BotSpawnIndex::Spawn const& row : (type == 2 ? BotSpawnIndex::Creatures() : BotSpawnIndex::GameObjects()).Of(use.Entry))
            if (row.Map == mapId)
                party.Spawns.push_back({ (uint64(type) << 56) | row.SpawnId, type, use.Entry, i, row.X, row.Y, row.Z });
    }
    RunRow("gate", "open", puller, run.Group, run.InstanceId).UInt("boss", gate.BossEntry).UInt("world_state", gate.WsId)
        .Int("value", have).Int("needed", gate.WsValue).UInt("spawns", party.Spawns.size()).Emit();
}

Creature* BotGateOrders::GuardOf(GateUse const& use, GateSpawn const& spawn, Map* map, Group const* group)
{
    if (!use.GuardEntry)
        return nullptr;
    for (auto const& [spawnId, creature] : map->GetCreatureBySpawnIdStore())
        if (creature && creature->GetEntry() == use.GuardEntry && creature->IsInWorld() && creature->IsAlive()
            && creature->GetExactDist2d(spawn.X, spawn.Y) <= GATE_GUARD_YD && !BotWakeGate::FightsParty(creature, group))
            return creature;
    return nullptr;
}

void BotGateOrders::SetAside(Party& party, uint64 key, uint32 now)
{
    Party::Aside& aside = party.SetAside[key];
    aside.SinceMs = now;
    ++aside.Times;
    party.Fails.erase(key);
    if (party.Chosen == key)
    {
        party.Chosen = 0;
        party.BestMs = 0;
    }
}

bool BotGateOrders::IsAside(Party const& party, uint64 key, uint32 now)
{
    auto const aside = party.SetAside.find(key);
    return aside != party.SetAside.end()
        && getMSTimeDiff(aside->second.SinceMs, now) < BotGateRules::AsideMs(aside->second.Times, GATE_ASIDE_MS, GATE_ASIDE_MAX_MS);
}

uint32 BotGateOrders::OpenUnused(BotInstanceController& controller, Party& party, Run const& run, Gate const& gate, Map* map)
{
    party.SetAside.clear();
    party.Fails.clear();
    party.ErrandFails.clear();
    party.NoErrand.clear();
    // A creature that still offers its click was not used, whatever became of the cast.
    std::erase_if(party.Spent, [map](uint64 key) { return (key >> 56) == 2 && !SpawnSpent(map, key); });
    Wanted const wanted = WantedOf(controller, party, run, gate, map, false);
    return uint32(std::count_if(party.Spawns.begin(), party.Spawns.end(), [&](GateSpawn const& sp)
        { return !wanted.Taken.count(sp.Key) && wanted.Of(gate.Uses[sp.UseIdx].Part) && Usable(party, gate, sp, map); }));
}

void BotGateOrders::TakeUpAgain(BotInstanceController& controller, Player* puller, Run& run, uint32 now)
{
    Party const* const known = FindParty(controller, run);
    if (!known || known->GaveUp.empty() || (known->LookMs && getMSTimeDiff(known->LookMs, now) < GATE_LOOK_MS) || puller->IsInCombat())
        return;
    Party& party = PartyOf(controller, run);
    party.LookMs = now ? now : 1;
    Map* const map = puller->GetMap();
    for (Gate const& gate : GatesOf(run.MapId))
    {
        auto const gaveUp = party.GaveUp.find(gate.BossEntry);
        if (gaveUp == party.GaveUp.end() || party.BuiltBoss != gate.BossEntry
            || WorldStateMgr::GetValue(int32(gate.WsId), map) >= gate.WsValue)
            continue;
        uint32 const unused = OpenUnused(controller, party, run, gate, map);
        if (!unused)
            continue;
        uint32 const order = gaveUp->second;
        party.GaveUp.erase(gaveUp);
        party.StartMs = party.EvalMs = party.WaitMs = 0;
        if (run.Walk.GuideOrder > order)
            BotGuideWalkOrders::ReturnToGuideOrder(puller, run, order, "gate");
        RunRow("gate", "again", puller, run.Group, run.InstanceId).UInt("boss", gate.BossEntry).UInt("unused", unused)
            .Str("reason", "unused_spawn").Emit();
        return;
    }
}

bool BotGateOrders::Usable(Party const& party, Gate const& gate, GateSpawn const& sp, Map* map)
{
    if (party.Spent.count(sp.Key) || IsAside(party, sp.Key, getMSTime()))
        return false;
    if (sp.Type != 2)
        return true;
    // A use in a manual spawn group the instance script has not spawned yet (Den of Nalorakk's Food Offering urns appear with
    // the first offering) is not a candidate.
    if (SpawnGroupTemplateData const* group = sObjectMgr->GetSpawnGroupData(SPAWN_TYPE_CREATURE, sp.Key & SPAWN_ID_MASK))
        if ((group->flags & SPAWNGROUP_FLAG_MANUAL_SPAWN) && !(group->flags & SPAWNGROUP_FLAG_SYSTEM) && !map->IsSpawnGroupActive(group->groupId))
            return false;
    Creature const* const live = map->GetCreatureBySpawnId(sp.Key & SPAWN_ID_MASK);
    if (!live)
        return gate.Uses[sp.UseIdx].Part == Part::Any || !map->IsGridLoaded(sp.X, sp.Y);
    // A spellclick use that has lost its spellclick flag is spent (Den of Nalorakk's Salmon Pool gives its offering once): a
    // held use would otherwise keep the gate on it until the stall clock gives it up.
    return live->IsAlive() && (gate.Uses[sp.UseIdx].HasGossip || live->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK));
}

BotGateOrders::Wanted BotGateOrders::WantedOf(BotInstanceController& controller, Party const& party, Run const& run, Gate const& gate,
    Map* map, bool chosen)
{
    Wanted wanted;
    for (Order const& order : std::as_const(controller.OrderBoard()).Of(OrderKind::Gate))
        if (order.Party == run.Group && order.Gate.Step == GateStep::Use && order.Gate.Alone && BotOrder::IsOpen(order.State)
            && BotGateRules::TakesSpawn(order.Gate.Errand, order.State == OrderState::Fired))
            wanted.Taken.insert(order.Gate.SpawnKey);
    for (Part const part : { Part::Gathers, Part::Spends })
    {
        GateUse const* stage = nullptr;
        uint32 open = 0, spent = 0;
        for (GateSpawn const& sp : party.Spawns)
        {
            if (gate.Uses[sp.UseIdx].Part != part)
                continue;
            stage = &gate.Uses[sp.UseIdx];
            // The world state rises as the spawn is spent: a use whose cast still settles counts there already.
            if (part == Part::Gathers && wanted.Taken.count(sp.Key) && map->IsGridLoaded(sp.X, sp.Y) && SpawnSpent(map, sp.Key))
                continue;
            if (wanted.Taken.count(sp.Key) || (chosen && sp.Key == party.Chosen))
                ++open;
            else if (part == Part::Spends && !Usable(party, gate, sp, map)
                && (party.Spent.count(sp.Key) || !map->GetCreatureBySpawnId(sp.Key & SPAWN_ID_MASK) || SpawnSpent(map, sp.Key)))
            {
                // An urn that never stood is not a used one.
                SpawnGroupTemplateData const* const group = sObjectMgr->GetSpawnGroupData(SPAWN_TYPE_CREATURE, sp.Key & SPAWN_ID_MASK);
                if (!group || !(group->flags & SPAWNGROUP_FLAG_MANUAL_SPAWN) || map->IsSpawnGroupActive(group->groupId))
                    ++spent;
            }
        }
        if (stage)
            (part == Part::Gathers ? wanted.Gathers : wanted.Spends) = BotGateRules::SpawnsWanted(part,
                WorldStateMgr::GetValue(int32(stage->PartWs), map), stage->PartNeeded, spent, open);
    }
    return wanted;
}

bool BotGateOrders::GathersPack(BotInstanceController& controller, Player* puller, Run const& run, uint32 bossEntry)
{
    Party const* const party = FindParty(controller, run);
    Map* const map = puller->GetMap();
    std::vector<Gate> const gates = GatesOf(run.MapId);
    auto const gate = std::find_if(gates.begin(), gates.end(), [bossEntry](Gate const& of) { return of.BossEntry == bossEntry; });
    if (gate == gates.end() || !party || party->BuiltBoss != bossEntry || std::none_of(gate->Uses.begin(), gate->Uses.end(),
        [](GateUse const& use) { return use.Part == Part::Gathers; })
        || BotGateRules::StandOf(party->GaveUp.count(bossEntry), WorldStateMgr::GetValue(int32(gate->WsId), map), gate->WsValue) != Stand::Short)
        return false;
    Wanted const wanted = WantedOf(controller, *party, run, *gate, map, false);
    if (!wanted.Gathers)
        return true;
    // The sleepers `BotOfferingOrders::Threats` counts. Whether the puller may attack one is asked only of those whose place matters.
    struct Sleeper { Creature* Unit; float AggroYd; std::optional<bool> Hostile; };
    std::vector<Sleeper> sleepers;
    auto const hostile = [puller](Sleeper& one)
    {
        if (!one.Hostile)
            one.Hostile = IsFightableHostile(puller, one.Unit);
        return *one.Hostile;
    };
    for (auto const& [spawnId, creature] : map->GetCreatureBySpawnIdStore())
        if (creature && creature->IsInWorld() && creature->IsAlive() && !creature->IsInCombat() && !creature->IsCritter())
            sleepers.push_back({ creature, AggroRadius(creature, puller), std::nullopt });
    uint32 beside = 0;
    for (GateSpawn const& sp : party->Spawns)
    {
        if (gate->Uses[sp.UseIdx].Part != Part::Gathers || wanted.Taken.count(sp.Key) || !Usable(*party, *gate, sp, map))
            continue;
        bool const wakes = std::ranges::any_of(sleepers, [&](Sleeper& one)
        {
            return BotDungeonRoute::ApproachCost(puller->GetPositionX(), puller->GetPositionY(), sp.X, sp.Y,
                { { one.Unit->GetPositionX(), one.Unit->GetPositionY(), one.AggroYd + BotWayRules::MARGIN_YD, 1 } }) != 0 && hostile(one);
        });
        // One spawn the puller reaches without waking anything answers for all.
        if (!wakes)
            return BotGateRules::GathersPack(wanted.Gathers, 1, beside);
        beside += std::ranges::any_of(sleepers, [&](Sleeper& one)
        {
            return one.Unit->GetExactDist2d(sp.X, sp.Y) <= one.AggroYd && BotCarryOrders::IntoOf(run, one.Unit) == bossEntry && hostile(one);
        }) ? 1 : 0;
    }
    return BotGateRules::GathersPack(wanted.Gathers, 0, beside);
}

bool BotGateOrders::LacksPeaceful(BotInstanceController& controller, Player* puller, Run const& run, uint32 bossEntry)
{
    Party const* const party = FindParty(controller, run);
    Map* const map = puller->GetMap();
    std::vector<Gate> const gates = GatesOf(run.MapId);
    auto const gate = std::find_if(gates.begin(), gates.end(), [bossEntry](Gate const& of) { return of.BossEntry == bossEntry; });
    if (gate == gates.end() || !party || party->BuiltBoss != bossEntry
        || BotGateRules::StandOf(party->GaveUp.count(bossEntry), WorldStateMgr::GetValue(int32(gate->WsId), map), gate->WsValue) != Stand::Short)
        return false;
    Wanted const wanted = WantedOf(controller, *party, run, *gate, map, false);
    uint32 inPeace = 0, inCombat = 0;
    for (GateSpawn const& sp : party->Spawns)
        if (GateUse const& use = gate->Uses[sp.UseIdx]; use.Part == Part::Gathers && !wanted.Taken.count(sp.Key) && Usable(*party, *gate, sp, map))
            ++(NeedsPeace(use) ? inPeace : inCombat);
    return BotGateRules::WantsPeace(wanted.Gathers, inPeace, inCombat);
}

std::vector<Position> BotGateOrders::SpendsOpen(BotInstanceController& controller, Player* puller, Run const& run, uint32 bossEntry)
{
    std::vector<Position> places;
    Party const* const party = FindParty(controller, run);
    Map* const map = puller->GetMap();
    std::vector<Gate> const gates = GatesOf(run.MapId);
    auto const gate = std::find_if(gates.begin(), gates.end(), [bossEntry](Gate const& of) { return of.BossEntry == bossEntry; });
    if (gate == gates.end() || !party || party->BuiltBoss != bossEntry)
        return places;
    for (GateSpawn const& sp : party->Spawns)
        if (gate->Uses[sp.UseIdx].Part == Part::Spends && !party->Spent.count(sp.Key) && !(map->IsGridLoaded(sp.X, sp.Y) && SpawnSpent(map, sp.Key)))
            places.emplace_back(sp.X, sp.Y, sp.Z);
    return places;
}

bool BotGateOrders::KeepsLeftover(BotInstanceController& controller, InstanceMap* map, Run const& run, uint32 leftMs)
{
    if (leftMs >= BotGateRules::PEACE_HOLD_MS)
        return false;
    std::vector<Gate> const gates = GatesOf(run.MapId);
    uint32 boss = 0;
    for (Order const& order : std::as_const(controller.OrderBoard()).Of(OrderKind::Gate))
    {
        if (order.Party != run.Group || !order.Gate.Errand || order.Gate.Step != GateStep::Use || !BotOrder::IsUnfired(order.State))
            continue;
        for (Gate const& gate : gates)
            if (gate.BossEntry == order.Gate.BossEntry && std::any_of(gate.Uses.begin(), gate.Uses.end(), [&order](GateUse const& use)
                { return use.UseType == order.Gate.UseType && use.Entry == order.TargetEntry && NeedsPeace(use); }))
                boss = gate.BossEntry;
    }
    if (!boss)
        return false;
    Player const* const puller = ObjectAccessor::GetPlayer(map, run.Tank);
    return puller && std::ranges::none_of(map->GetCreatureBySpawnIdStore(), [&](auto const& spawned)
    {
        Creature* const creature = spawned.second;
        return creature && creature->IsInWorld() && creature->IsAlive() && creature->IsInCombat() && BotCarryOrders::IntoOf(run, creature) == boss
            && BotWakeGate::FightsParty(creature, puller->GetGroup());
    });
}

bool BotGateOrders::CarriedFights(Run const& run, Player const* puller, uint32 bossEntry)
{
    if (!run.Carry.Opening.count(bossEntry))
        return false;
    if (run.Chain.ChainGathering)
        return true;
    for (auto const& [spawnId, creature] : puller->GetMap()->GetCreatureBySpawnIdStore())
        if (creature && creature->IsInWorld() && creature->IsAlive() && creature->IsInCombat() && BotCarryOrders::IntoOf(run, creature) == bossEntry
            && BotWakeGate::FightsParty(creature, puller->GetGroup()))
            return true;
    return false;
}

BotGateOrders::Peace BotGateOrders::PeaceLeft(BotInstanceController& controller, Player* puller, Run const& run, std::vector<Creature*> const& pack, Position const& stand)
{
    std::vector<Gate> const gates = GatesOf(run.MapId);
    uint32 const now = getMSTime();
    Peace peace;
    for (Order const& order : std::as_const(controller.OrderBoard()).Of(OrderKind::Gate))
    {
        if (order.Party != run.Group || order.Gate.Step != GateStep::Use || !BotOrder::IsOpen(order.State) || order.Bot == puller->GetGUID())
            continue;
        Player const* const user = ObjectAccessor::GetPlayer(puller->GetMap(), order.Bot);
        auto const gate = std::find_if(gates.begin(), gates.end(), [&order](Gate const& of) { return of.BossEntry == order.Gate.BossEntry; });
        if (!user || !user->IsAlive() || gate == gates.end())
            continue;
        auto const use = std::find_if(gate->Uses.begin(), gate->Uses.end(),
            [&order](GateUse const& of) { return of.UseType == order.Gate.UseType && of.Entry == order.TargetEntry; });
        if (use == gate->Uses.end() || !NeedsPeace(*use)
            || std::none_of(pack.begin(), pack.end(), [&](Creature const* creature)
            {
                return BotDungeonRoute::ApproachCost(creature->GetPositionX(), creature->GetPositionY(), stand.GetPositionX(), stand.GetPositionY(),
                    { { order.Gate.X, order.Gate.Y, BotGateRules::PEACE_REACH_YD } }) != 0;
            }))
            continue;
        bool const fired = order.State == OrderState::Fired;
        // The instance's script knows when the channel under way ends; of one not begun it knows the shortest.
        Creature const* const spawn = (order.Gate.SpawnKey >> 56) == 2 ? puller->GetMap()->GetCreatureBySpawnId(order.Gate.SpawnKey & SPAWN_ID_MASK) : nullptr;
        Optional<uint32> const knownMs = spawn ? InstanceBotInfo::Of(spawn->GetInstanceScript()).GetUseLeftMs(spawn) : Optional<uint32>();
        SpellInfo const* const channel = knownMs ? nullptr : sSpellMgr->GetSpellInfo(HeldClickSpell(*use), DIFFICULTY_NONE);
        // The way it walks now, a way back from a patrol included; a speed gained for a few seconds does not carry it there.
        std::vector<BotPatrolRules::TrackPoint> walk{ { user->GetPositionX(), user->GetPositionY() } };
        if (!fired)
            for (BotWayRules::Step const& step : BotWayOrders::WalkLeft(user))
                walk.push_back({ step.X, step.Y });
        peace.Known = peace.Known && fired && (!HeldClickSpell(*use) || user->GetCurrentSpell(CURRENT_CHANNELED_SPELL));
        peace.LeftMs = std::max(peace.LeftMs, BotGateRules::PeaceLeftMs(fired ? 0.0f : BotGateRules::PeaceWalkYd(walk, order.Gate.X, order.Gate.Y),
            std::min(BotPaceOrders::FootSpeed(user), BotPaceOrders::SteadySpeed(user)),
            knownMs ? *knownMs : channel ? uint32(std::max(0, channel->GetMaxDuration())) : 0, fired && !knownMs ? getMSTimeDiff(order.StateMs, now) : 0));
    }
    return peace;
}

bool BotGateOrders::FightsAhead(BotInstanceController& controller, Party const& party, Player* puller, Run& run, Gate const& gate)
{
    Map* const map = puller->GetMap();
    Wanted const wanted = WantedOf(controller, party, run, gate, map, false);
    std::vector<GateSpawn const*> open;
    for (GateSpawn const& sp : party.Spawns)
        if (gate.Uses[sp.UseIdx].Part == Part::Gathers && !wanted.Taken.count(sp.Key) && Usable(party, gate, sp, map))
            open.push_back(&sp);
    // A spawn whose way wakes a creature needs a fight as one a creature stands at does.
    std::vector<BotDungeonRoute::Threat> const threats = BotOfferingOrders::Threats(puller, run, nullptr, false);
    std::vector<BotGateRules::Wakes> const wakes = BotOfferingOrders::WakesOf(puller, run, BotPullerOrders::RunRoute(puller, run), open);
    uint32 free = 0, carried = 0, fought = 0;
    for (std::size_t i = 0; i < open.size(); ++i)
        if (wakes[i] == BotGateRules::Wakes::OffRoute && StandOff(puller, gate.Uses[open[i]->UseIdx], *open[i], threats))
            ++free;
        else
            ++(wakes[i] == BotGateRules::Wakes::Carried ? carried : wakes[i] == BotGateRules::Wakes::OffRoute
            || BotDungeonRoute::ApproachCost(puller->GetPositionX(), puller->GetPositionY(), open[i]->X, open[i]->Y, threats) ? fought : free);
    return fought && BotGateRules::FightAhead(wanted.Gathers, free, carried);
}

std::vector<Position> BotGateOrders::PullsLeft(BotInstanceController& controller, Player* puller, Run& run, Gate const& gate)
{
    std::vector<Position> left;
    BotDungeonRoute::Route const* const route = BotPullerOrders::RunRoute(puller, run);
    if (!route || !run.Guide)
        return left;
    std::vector<std::vector<Creature*>> creatures;
    std::vector<std::size_t> const pending = BotPullerOrders::PendingRoutePulls(controller, puller, run, *route, creatures);
    for (std::size_t k = 0; k < pending.size(); ++k)
    {
        BotDungeonRoute::Pull const& pull = route->Pulls[pending[k]];
        if (pull.Added || pull.BossEntry != gate.BossEntry || BotDungeonRoute::CarriedInto(pull, run.PullRoute.KeyLevel) == gate.BossEntry || creatures[k].empty())
            continue;
        auto const nearest = std::min_element(creatures[k].begin(), creatures[k].end(), [puller](Creature const* a, Creature const* b)
            { return puller->GetExactDist2d(a) < puller->GetExactDist2d(b); });
        left.push_back((*nearest)->GetPosition());
    }
    return left;
}

bool BotGateOrders::FreeForUse(Run const& run, Player const* member)
{
    Unit::AttackerSet const& attackers = member->getAttackers();
    bool const attacked = std::any_of(attackers.begin(), attackers.end(), [](Unit const* attacker)
    {
        Creature const* const creature = attacker->ToCreature();
        return BotGateRules::HoldsUser(attacker->IsAlive(), creature && creature->IsSessile());
    });
    return BotGateRules::FreeInFight(BotPrepOrders::FightsForErrand(run, member), !run.Carry.Opening.empty() || run.Gates.WalkFight || run.Gates.FightEnds, attacked);
}

namespace
{
    /// The yards from the living healer of \a member's party, another than \a member, to the place, and its reach; nothing with none.
    std::optional<std::pair<float, float>> HealerTo(Player const* member, float x, float y)
    {
        Group const* const group = member->GetGroup();
        if (!group || sBotRotationMgr->IsPartyHealer(member))
            return std::nullopt;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const healer = reference.GetSource(); healer && healer->IsInWorld() && healer->IsAlive() && healer->GetMap() == member->GetMap()
                && sBotRotationMgr->IsPartyHealer(healer))
                return std::pair(healer->GetExactDist2d(x, y), sBotRotationMgr->HealRange(healer));
        return std::nullopt;
    }
}

bool BotGateOrders::NeedsHealerAt(Player* member, float x, float y)
{
    std::optional<std::pair<float, float>> const healer = HealerTo(member, x, y);
    return healer && healer->first > healer->second && BotGateRules::StaysForHeal(sBotRotationMgr->AuraLossOf(member).LossPct, healer->first, healer->second);
}

bool BotGateOrders::FitForErrand(Player* member, float x, float y)
{
    std::optional<std::pair<float, float>> const healer = HealerTo(member, x, y);
    return BotGateRules::FitForErrand(member->GetHealthPct(), healer && healer->first > healer->second ? sBotRotationMgr->AuraLossOf(member).LossPct : 0.0f,
        healer ? healer->first : 0.0f, healer ? healer->second : 0.0f);
}

BotGateRules::MemberState BotGateOrders::StateOf(BotInstanceController& controller, Run const& run, Player* member)
{
    BotGateRules::MemberState state;
    state.RealPlayer = BotIds::IsRealPlayer(member) || !controller.HasMember(member->GetGUID());
    state.Alive = member->IsAlive();
    state.Fighting = !FreeForUse(run, member);
    // Its own leap or charge is no loss of control.
    state.Controlled = member->HasUnitState(UNIT_STATE_CONTROLLED | UNIT_STATE_POSSESSED);
    state.Beset = BotWayOrders::Beset(member) && BotWayOrders::OutOfHeal(member);
    // A gather's tagger that has drawn nothing yet may first use the spawn whose guard it holds.
    bool const drawsLater = !member->IsInCombat() && !run.Chain.Tags.empty();
    state.Busy = BotCrossOrders::IsCrossing(member) || member->GetVehicle()
        || (run.Chain.ChainGathering && run.Chain.Tagger == member->GetGUID() && !drawsLater);
    for (Order const& order : std::as_const(controller.OrderBoard()).Of(OrderKind::Boon))
        if (order.Bot == member->GetGUID() && BotOrder::IsOpen(order.State))
            state.Busy = true;
    return state;
}

void BotGateOrders::ShareErrands(BotInstanceController& controller, Party& party, Player* puller, Run& run, Gate const& gate, uint32 now, bool leads)
{
    party.ShareMs = now ? now : 1;
    party.ShareWalked = leads;
    if (std::none_of(gate.Uses.begin(), gate.Uses.end(), [](GateUse const& use) { return use.Part != Part::Any; }))
        return;
    BotOrder::Board& board = controller.OrderBoard();
    Map* const map = puller->GetMap();
    Group* const group = puller->GetGroup();
    if (!group)
        return;

    // A guard is held or fought with the pack, by its own rule below: the way to its spawn is judged without it.
    std::set<ObjectGuid> guards;
    for (GateSpawn const& sp : party.Spawns)
        if (Creature const* const guard = GuardOf(gate.Uses[sp.UseIdx], sp, map, group))
            guards.insert(guard->GetGUID());
    std::optional<std::vector<BotDungeonRoute::Threat>> known;
    auto const threats = [&]() -> std::vector<BotDungeonRoute::Threat> const&
    {
        if (!known)
            known = BotOfferingOrders::Threats(puller, run, nullptr, false, guards);
        return *known;
    };

    std::optional<std::vector<BotDungeonRoute::Threat>> knownNear;
    auto const nearThreats = [&]() -> std::vector<BotDungeonRoute::Threat> const&
    {
        if (!knownNear)
            knownNear = BotGateRules::Without(threats(), BotWayRules::MARGIN_YD - GATE_APART_CLEAR_YARDS);
        return *knownNear;
    };

    // The pack carried into the gate's boss leaves its place with the puller that draws it now. A spawn in its reach is free from then on: the member
    // sets out so that it is there as the pack leaves, and its way counts the creatures that stay.
    std::vector<Creature*> drawnOff;
    if (run.Carry.Opening.count(gate.BossEntry) && run.Chain.ChainGathering)
        for (auto const& [spawnId, creature] : map->GetCreatureBySpawnIdStore())
            if (creature && creature->IsInWorld() && creature->IsAlive() && !creature->IsInCombat() && BotCarryOrders::IntoOf(run, creature) == gate.BossEntry)
                drawnOff.push_back(creature);
    // The puller that stands before that pack for a use that needs peace goes on once the use ends before the pack's first blow.
    float standsSec = 0.0f;
    if (run.Carry.PeaceWaits && !drawnOff.empty())
    {
        float nearestYd = std::numeric_limits<float>::max();
        for (Creature const* const creature : drawnOff)
            nearestYd = std::min(nearestYd, puller->GetExactDist2d(creature));
        float const leftSec = float(PeaceLeft(controller, puller, run, drawnOff, run.Chain.StandPos).LeftMs) / 1000.0f;
        standsSec = std::max(0.0f, leftSec - float(BotGateRules::PACK_STRIKES_MS) / 1000.0f - nearestYd / std::max(1.0f, BotPaceOrders::FootSpeed(puller)));
    }
    auto const reachesSpawn = [&](Creature const* creature, float x, float y)
        { return creature->GetExactDist2d(x, y) <= AggroRadius(creature, puller) + BotWayRules::MARGIN_YD; };
    auto const leavesSpawn = [&](float x, float y)
        { return std::any_of(drawnOff.begin(), drawnOff.end(), [&](Creature const* creature) { return reachesSpawn(creature, x, y); }); };
    // The seconds until the puller has drawn the last of them off that spawn.
    auto const drawnOffSec = [&](float x, float y)
    {
        std::vector<std::pair<float, float>> legs;
        std::vector<bool> takes;
        for (std::size_t i = run.Pull.WalkLegIdx; run.Pull.WalkGather && i < run.Pull.WalkLegs.size(); ++i)
        {
            Run::PullState::WalkLeg const& leg = run.Pull.WalkLegs[i];
            Creature const* const target = ObjectAccessor::GetCreature(*puller, leg.Target);
            if (!target)
                continue;
            legs.push_back({ target->GetPositionX(), target->GetPositionY() });
            takes.push_back(std::any_of(drawnOff.begin(), drawnOff.end(), [&](Creature const* creature)
            {
                return reachesSpawn(creature, x, y) && (creature->GetGUID() == leg.Target
                    || std::find(leg.Members.begin(), leg.Members.end(), creature->GetGUID()) != leg.Members.end());
            }));
        }
        return standsSec + BotGateRules::DrawnOffYd({ puller->GetPositionX(), puller->GetPositionY() }, legs, takes, BotPullApproachOrders::TauntReach(puller))
            / std::max(1.0f, BotPaceOrders::FootSpeed(puller));
    };
    std::optional<std::vector<BotDungeonRoute::Threat>> knownStaying;
    auto const staying = [&]() -> std::vector<BotDungeonRoute::Threat> const&
    {
        if (!knownStaying)
        {
            std::set<ObjectGuid> without = guards;
            for (Creature const* const creature : drawnOff)
                without.insert(creature->GetGUID());
            knownStaying = BotOfferingOrders::Threats(puller, run, nullptr, false, without);
        }
        return *knownStaying;
    };

    // The same without the patrols: a member on its way waits for one to pass (`BotWayOrders`).
    std::optional<std::vector<BotDungeonRoute::Threat>> knownStanding;
    auto const standing = [&]() -> std::vector<BotDungeonRoute::Threat> const&
    {
        if (!knownStanding)
        {
            std::set<ObjectGuid> without = guards;
            for (auto const& [spawnId, creature] : map->GetCreatureBySpawnIdStore())
                if (creature && creature->IsInWorld() && BotAggroMap::IsPatrol(creature))
                    without.insert(creature->GetGUID());
            knownStanding = BotOfferingOrders::Threats(puller, run, nullptr, false, without);
        }
        return *knownStanding;
    };

    // Between the route's pulls and while a gather is drawn; not in the fight itself.
    bool const pullerFights = BotPrepOrders::FightsForErrand(run, puller);
    // The pack carried into the gate's boss is on its way: the uses left are spent while the puller holds it.
    bool const carries = run.Carry.Opening.count(gate.BossEntry) != 0;
    // Until that pack is drawn a member fights the last creatures of the pack before, which die while it walks.
    bool const carriedFights = CarriedFights(run, puller, gate.BossEntry);
    bool const drawing = run.Chain.ChainGathering;
    std::vector<Position> const pullsLeft = carries ? std::vector<Position>() : PullsLeft(controller, puller, run, gate);
    bool const walked = leads;
    // The fight the walk to a spawn woke is no pull of the route: the gate leads on, and the members the creature leaves alone use the spawns.
    // So does a pack carried into the boss that is fought where it stands: the members on their way finish, and the last uses are given.
    bool const errandsOut = !run.Gates.FightEnds && std::any_of(board.Of(OrderKind::Gate).begin(), board.Of(OrderKind::Gate).end(), [&](Order const& order)
        { return order.Party == run.Group && order.Gate.Errand && BotOrder::IsOpen(order.State); });
    bool const walkFight = BotGateRules::WalkFight(run.Gates.WalkFight, pullerFights && !carries, party.Chosen != 0 || errandsOut, drawing, pullsLeft.size());
    if (walkFight != run.Gates.WalkFight)
        RunRow("gate", "walk_fight", puller, run.Group, run.InstanceId).UInt("boss", gate.BossEntry).Bool("begins", walkFight)
            .UInt("spawn", party.Chosen & SPAWN_ID_MASK).Emit();
    run.Gates.WalkFight = walkFight;
    if (!walkFight)
        party.BrokenOff.clear();
    // In the last seconds of a fight the members leave for the spawns.
    float const leftSec = BotAfterTankOrders::FightLeftSec(controller, run.Group);
    bool const fightEnds = BotGateRules::FightEnds(run.Gates.FightEnds, pullerFights && !drawing && !carries && !walkFight, leftSec);
    run.Gates.FightEnds = fightEnds;
    if (pullerFights && !drawing && !carries)
        party.FoughtAt = puller->GetPosition();
    // The puller that stands until its healer is ready walks for the gate next: the members leave meanwhile.
    bool const healersHold = !pullerFights && !drawing && BotPrepOrders::HealersHolding(controller, run);
    leads = BotGateRules::GateLeads(walked || walkFight || fightEnds || healersHold, pullsLeft.size()) || carries;
    // The route's pull has taken the puller from the spawn it walked to: that one is the members' too.
    if (!walked && now >= party.SettleMs)
    {
        party.Chosen = 0;
        party.BestMs = 0;
    }

    // The rally point: the spending spawns while the gate leads, the gather's stand or the puller while the route does, and the
    // next pull of the route while the party walks to it.
    float rallyX = puller->GetPositionX(), rallyY = puller->GetPositionY();
    std::optional<Position> const spendsAt = SpendsAt(party, gate);
    if (leads)
    {
        if (spendsAt)
        {
            rallyX = spendsAt->GetPositionX();
            rallyY = spendsAt->GetPositionY();
        }
    }
    else if (drawing && run.Chain.StandKind == BotPullChainOrders::ChainStandKind::Party)
    {
        rallyX = run.Chain.StandPos.GetPositionX();
        rallyY = run.Chain.StandPos.GetPositionY();
    }
    // The tank fights the pack where it brings it: the members follow it there from where it is now.
    else if (drawing && run.Chain.FightChain && run.Chain.FightChain == run.Chain.ChainId)
    {
        rallyX = run.Chain.FightPos.GetPositionX();
        rallyY = run.Chain.FightPos.GetPositionY();
    }
    else if (walked && !drawing && !pullerFights)
    {
        rallyX = pullsLeft.front().GetPositionX();
        rallyY = pullsLeft.front().GetPositionY();
    }

    // The puller's way over the creatures it still draws to where they are fought.
    std::vector<BotPatrolRules::TrackPoint> drawWay;
    if (drawing && !leads)
    {
        drawWay.push_back({ puller->GetPositionX(), puller->GetPositionY() });
        for (std::size_t i = run.Pull.WalkLegIdx; run.Pull.WalkGather && i < run.Pull.WalkLegs.size(); ++i)
            if (Creature const* const drawn = ObjectAccessor::GetCreature(*puller, run.Pull.WalkLegs[i].Target))
                drawWay.push_back({ drawn->GetPositionX(), drawn->GetPositionY() });
        drawWay.push_back({ rallyX, rallyY });
    }

    // The gathering spawns of the stretch the party leaves: they are fetched now, not from further on.
    std::vector<Point> later;
    for (Position const& pull : pullsLeft)
        later.push_back({ pull.GetPositionX(), pull.GetPositionY() });
    if (drawing)
        later.push_back({ rallyX, rallyY });
    auto const due = [&](Part part, float x, float y)
    {
        return part == Part::Gathers && party.FoughtAt
            && BotGateRules::DueHere(x, y, Point{ party.FoughtAt->GetPositionX(), party.FoughtAt->GetPositionY() }, later);
    };
    auto const orderDue = [&](Order const& order)
    {
        auto const spawn = std::find_if(party.Spawns.begin(), party.Spawns.end(), [&](GateSpawn const& sp) { return sp.Key == order.Gate.SpawnKey; });
        return spawn != party.Spawns.end() && due(gate.Uses[spawn->UseIdx].Part, spawn->X, spawn->Y);
    };

    // The route's gather is drawn or fought: a member that is not as good as at its spawn turns back. So does one sent far off in the last
    // seconds of a fight that goes on after all.
    bool const fightDrags = fightEnds && leftSec > BotGateRules::FIGHT_ENDS_SEC;
    if ((!leads && !fightEnds && (drawing || pullerFights)) || fightDrags)
        for (Order& order : board.Of(OrderKind::Gate))
            if (order.Party == run.Group && order.Gate.Errand && BotOrder::IsUnfired(order.State))
                if (Player* const member = ObjectAccessor::GetPlayer(map, order.Bot))
                {
                    BotGateRules::Site site;
                    site.X = order.Gate.X;
                    site.Y = order.Gate.Y;
                    float const detourYd = BotGateRules::DetourOf(member->GetPositionX(), member->GetPositionY(), site, rallyX, rallyY);
                    float const leftYd = member->GetExactDist2d(order.Gate.X, order.Gate.Y);
                    if (fightDrags ? !BotGateRules::ComesBack(leftSec, member->GetExactDist2d(puller), std::hypot(order.Gate.X - puller->GetPositionX(), order.Gate.Y - puller->GetPositionY()))
                        || leftYd <= GATE_ARRIVE_YARDS : !BotGateRules::TurnsBack(drawing, pullerFights, detourYd,
                        BotGateRules::DetourBound(drawing, false, false, GATE_ROUTE_DETOUR_YD, GATE_GUARD_DETOUR_YD, GATE_BETWEEN_DETOUR_YD, orderDue(order)),
                        leftYd, GATE_ARRIVE_YARDS))
                        continue;
                    board.SetState(order, OrderState::Cancelled, Reason::NeedGone, now);
                    if (BotAI* const ai = dynamic_cast<BotAI*>(member->GetAI()))
                        ai->ReleaseMove(MoveOwner::Run, "dungeon_gate_errand");
                    RunRow("gate", "turned_back", member, run.Group, run.InstanceId).UInt("boss", gate.BossEntry)
                        .UInt("spawn", order.Gate.SpawnKey & SPAWN_ID_MASK).Real("yd", leftYd).Real("detour_yd", detourYd)
                        .Real("puller_yd", member->GetExactDist2d(puller)).Bool("drawing", drawing).Emit();
                }

    // Whether the way over the floor to a place wakes nothing, where the straight line and one point beside it do.
    auto const walksClear = [&](Player* member, float x, float y, float z, std::vector<BotDungeonRoute::Threat> const& met)
    {
        Movement::PointsArray way;
        if (!BotSteer::WalkedPath(member, x, y, z, way) || std::hypot(way.back().x - x, way.back().y - y) > GATE_WAY_ENDS_YD)
            return false;
        float walkYd = 0.0f;
        for (std::size_t i = 1; i < way.size(); ++i)
        {
            walkYd += std::hypot(way[i].x - way[i - 1].x, way[i].y - way[i - 1].y);
            if (BotDungeonRoute::ApproachCost(way[i - 1].x, way[i - 1].y, way[i].x, way[i].y, met))
                return false;
        }
        return walkYd <= member->GetExactDist2d(x, y) + GATE_BETWEEN_DETOUR_YD;
    };

    // An errand whose way wakes a creature by now (a patrol) ends before the member gets there. It is asked without the margin
    // the errand was given with: a way that only just clears a creature would end and be given again every other tick. A member the
    // way lane walks (`BotWayOrders`) is led round what the straight line from its place crosses, so it is not asked meanwhile.
    for (Order& order : board.Of(OrderKind::Gate))
        if (order.Party == run.Group && order.Gate.Errand && BotOrder::IsUnfired(order.State))
            if (Player* const member = ObjectAccessor::GetPlayer(map, order.Bot); member && !BotWayOrders::Leads(run, order.Bot)
                && !leavesSpawn(order.Gate.X, order.Gate.Y))
                if (!BotGateRules::ClearWay(member->GetPositionX(), member->GetPositionY(), order.Gate.X, order.Gate.Y,
                    BotGateRules::Without(standing(), BotWayRules::MARGIN_YD), leads || orderDue(order) ? GATE_ROUND_YD : 0.0f)
                    && !BotCarryOrders::OnFoundWay(member, order.Gate.X, order.Gate.Y)
                    && !walksClear(member, order.Gate.X, order.Gate.Y, order.Gate.Z, BotGateRules::Without(standing(), BotWayRules::MARGIN_YD)))
                    board.SetState(order, OrderState::Cancelled, Reason::WindowClosed, now);

    if (pullerFights && !drawing && !carries && !walkFight && !fightEnds)
        return;
    // The puller draws that pack and uses nothing: the spawn it chose before is the members' too.
    if (carries)
    {
        party.Chosen = 0;
        party.BestMs = 0;
    }
    float worstPct = 100.0f;
    for (GroupReference const& reference : group->GetMembers())
        if (Player const* const member = reference.GetSource(); member && member->IsInWorld() && member->IsAlive() && member->GetMap() == map)
            worstPct = std::min(worstPct, member->GetHealthPct());
    // The healer that spends in the fight turns back to a party that needs it.
    if (pullerFights || drawing)
        for (Order& order : board.Of(OrderKind::Gate))
            if (order.Party == run.Group && order.Gate.Errand && BotOrder::IsUnfired(order.State))
                if (Player* const member = ObjectAccessor::GetPlayer(map, order.Bot); member && sBotRotationMgr->IsPartyHealer(member)
                    && !BotGateRules::HealerSpends(carries, drawing, worstPct, true))
                {
                    board.SetState(order, OrderState::Cancelled, Reason::NeedGone, now);
                    if (BotAI* const ai = dynamic_cast<BotAI*>(member->GetAI()))
                        ai->ReleaseMove(MoveOwner::Run, "dungeon_gate_errand");
                }
    std::vector<uint32> forms;
    if (run.Gates.BoonLacking || run.Gates.BoonActive)
        forms.push_back(run.Gates.BoonPick.FormSpell);
    std::erase_if(party.Stuck, [now](auto const& stuck) { return getMSTimeDiff(stuck.second, now) >= GATE_STUCK_REST_MS; });
    std::vector<Player*> members;
    std::vector<BotGateRules::Helper> helpers;
    float healYd = 0.0f;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member == puller || !member->IsInWorld() || member->GetMap() != map || OnErrand(controller, run, member)
            || BotGateRules::LossOf(StateOf(controller, run, member)) != BotGateRules::Loss::None
            || HeldByOwnSpell(member) || party.Stuck.count(member->GetGUID()))
            continue;
        bool const healer = sBotRotationMgr->IsPartyHealer(member);
        // The puller that draws a pack is the healer's to keep alive; one that holds the carried pack in good health lets it spend.
        if (healer && (healersHold || ((pullerFights || drawing) && !BotGateRules::HealerSpends(carries, drawing, worstPct, false))))
            continue;
        if (healer)
            healYd = sBotRotationMgr->HealRange(member);
        members.push_back(member);
        helpers.push_back({ member->GetPositionX(), member->GetPositionY(),
            uint8(healer ? 2 : !forms.empty() && forms.front() && member->HasSpell(forms.front()) ? 1 : 0) });
    }
    if (helpers.empty())
        return;
    // The gather's tagger goes to the spawn whose guard it holds, and to no other.
    std::size_t const tagger = std::size_t(std::find_if(members.begin(), members.end(), [&](Player const* member)
        { return run.Chain.ChainGathering && run.Chain.Tagger == member->GetGUID(); }) - members.begin());

    // The spawn the puller walks to is a free member's that is there sooner: the puller takes the next, or waits where they are spent.
    if (auto const mine = std::find_if(party.Spawns.begin(), party.Spawns.end(), [&](GateSpawn const& sp) { return sp.Key == party.Chosen; });
        leads && party.Chosen && now >= party.SettleMs && mine != party.Spawns.end() && gate.Uses[mine->UseIdx].Part != Part::Any
        && !party.NoErrand.count(mine->Key))
    {
        float const pullerYd = puller->GetExactDist2d(mine->X, mine->Y);
        auto const taker = std::find_if(helpers.begin(), helpers.end(), [&](BotGateRules::Helper const& helper)
        {
            return std::size_t(&helper - helpers.data()) != tagger && (helper.Rank != 2 || gate.Uses[mine->UseIdx].Part == Part::Spends)
                && BotGateRules::LeavesToMember(pullerYd, std::hypot(mine->X - helper.X, mine->Y - helper.Y), GATE_LEAVE_YD)
                && !BotDungeonRoute::ApproachCost(helper.X, helper.Y, mine->X, mine->Y, threats());
        });
        if (taker != helpers.end())
        {
            RunRow("gate", "left", puller, run.Group, run.InstanceId).UInt("boss", gate.BossEntry).UInt("spawn", mine->Key & SPAWN_ID_MASK)
                .Real("puller_yd", pullerYd).Real("member_yd", std::hypot(mine->X - taker->X, mine->Y - taker->Y)).Emit();
            party.Chosen = 0;
            party.BestMs = 0;
        }
    }

    // A spawn a member still walks to is a free member's that is there sooner, the nearest of them: its user takes the next one or goes to its party.
    // One whose user gets no further is any free member's.
    // A guard's spawn stays with the member that holds the guard, and one clicked out of combat with the member that has come out of it.
    if (leads)
    {
        std::set<std::size_t> taking;
        for (Order& order : board.Of(OrderKind::Gate))
        {
            if (order.Party != run.Group || !order.Gate.Errand || order.Gate.Held || !BotOrder::IsUnfired(order.State))
                continue;
            auto const spawn = std::find_if(party.Spawns.begin(), party.Spawns.end(), [&](GateSpawn const& sp) { return sp.Key == order.Gate.SpawnKey; });
            Player* const user = ObjectAccessor::GetPlayer(map, order.Bot);
            if (!user || spawn == party.Spawns.end())
                continue;
            GateUse const& use = gate.Uses[spawn->UseIdx];
            if (use.Part == Part::Any || (use.Part == Part::Gathers && NeedsPeace(use)))
                continue;
            float const userYd = user->GetExactDist2d(spawn->X, spawn->Y);
            bool const stuck = order.Gate.StoodMs && BotGateRules::StuckOnWay(getMSTimeDiff(order.Gate.StoodMs, now), GATE_STUCK_MS,
                user->GetExactDist2d(order.Gate.X, order.Gate.Y), GATE_ARRIVE_YARDS,
                user->HasUnitState(UNIT_STATE_CASTING) || BotWayOrders::Leads(run, user->GetGUID()));
            std::size_t taker = helpers.size();
            float takerYd = 0.0f;
            for (std::size_t h = 0; h < helpers.size(); ++h)
            {
                float const yd = std::hypot(spawn->X - helpers[h].X, spawn->Y - helpers[h].Y);
                if (h == tagger || taking.count(h) || (taker < helpers.size() && yd >= takerYd)
                    || (!stuck && !BotGateRules::LeavesToMember(userYd, yd, GATE_LEAVE_YD))
                    || (helpers[h].Rank == 2 && use.Part != Part::Spends) || !FitForErrand(members[h], spawn->X, spawn->Y)
                    || !BotGateRules::ErrandInReach(helpers[h].Rank == 2, puller->GetExactDist2d(spawn->X, spawn->Y), healYd)
                    || !BotGateRules::ClearWay(helpers[h].X, helpers[h].Y, spawn->X, spawn->Y, threats(), GATE_ROUND_YD))
                    continue;
                taker = h;
                takerYd = yd;
            }
            if (taker == helpers.size())
                continue;
            taking.insert(taker);
            if (stuck)
                party.Stuck[user->GetGUID()] = now;
            board.SetState(order, OrderState::Cancelled, Reason::OtherOrder, now);
            if (BotAI* const ai = dynamic_cast<BotAI*>(user->GetAI()))
                ai->ReleaseMove(MoveOwner::Run, "dungeon_gate_errand");
            RunRow("gate", "handed_over", user, run.Group, run.InstanceId).UInt("boss", gate.BossEntry).UInt("spawn", spawn->Key & SPAWN_ID_MASK)
                .Real("user_yd", userYd).Real("member_yd", takerYd).Bool("stuck", stuck).Str("member", members[taker]->GetName()).Emit();
        }
    }

    Wanted wanted = WantedOf(controller, party, run, gate, map, true);
    // A reserve for a use that needs peace: broken off, it could not be repeated in the next pack's fight.
    if (leads && !wanted.Gathers)
    {
        uint32 peaceOpen = 0, inCombat = 0;
        for (GateSpawn const& sp : party.Spawns)
        {
            GateUse const& use = gate.Uses[sp.UseIdx];
            if (use.Part != Part::Gathers)
                continue;
            if (wanted.Taken.count(sp.Key))
                peaceOpen += NeedsPeace(use) && !(map->IsGridLoaded(sp.X, sp.Y) && SpawnSpent(map, sp.Key)) ? 1 : 0;
            else if (!NeedsPeace(use) && Usable(party, gate, sp, map)
                && BotGateRules::ClearWay(puller->GetPositionX(), puller->GetPositionY(), sp.X, sp.Y, threats(), GATE_ROUND_YD))
                ++inCombat;
        }
        wanted.Gathers = BotGateRules::Reserve(wanted.Gathers, peaceOpen, inCombat);
        if (wanted.Gathers && party.ReserveRow != gate.BossEntry)
        {
            party.ReserveRow = gate.BossEntry;
            RunRow("gate", "reserve", puller, run.Group, run.InstanceId).UInt("boss", gate.BossEntry).UInt("peace_open", peaceOpen).Emit();
        }
    }
    if (leads && !carries && wanted.Spends && FightsAhead(controller, party, puller, run, gate))
        wanted.Spends = 0;
    if (!wanted.Gathers && !wanted.Spends)
        return;

    // A guard is held by the member that uses its spawn: one of the free ones.
    std::set<ObjectGuid> notFree;
    for (GroupReference const& reference : group->GetMembers())
        if (Player const* const member = reference.GetSource(); member && std::find(members.begin(), members.end(), member) == members.end())
            notFree.insert(member->GetGUID());

    // The members on their way to a spending spawn: each may use one more after it.
    std::vector<std::pair<Point, float>> users;     // the spawn, the way left to it
    for (Order const& order : std::as_const(board).Of(OrderKind::Gate))
        if (order.Party == run.Group && order.Gate.Errand && BotOrder::IsOpen(order.State))
            if (Player const* const member = ObjectAccessor::GetPlayer(map, order.Bot); member && member->IsAlive()
                && std::any_of(party.Spawns.begin(), party.Spawns.end(), [&](GateSpawn const& sp)
                    { return sp.Key == order.Gate.SpawnKey && gate.Uses[sp.UseIdx].Part == Part::Spends; }))
                users.push_back({ { order.Gate.X, order.Gate.Y }, member->GetExactDist2d(order.Gate.X, order.Gate.Y) });
    float const footSpeed = BotPaceOrders::FootSpeed(puller);

    // A use refused in combat waits for the last creatures of the pack before: the members not sent to one kill them before they go far.
    bool const finishes = std::any_of(run.Pull.Leftover.begin(), run.Pull.Leftover.end(), [map](ObjectGuid const& guid)
        { Creature const* const creature = map->GetCreature(guid); return creature && creature->IsAlive(); })
        && std::any_of(party.Spawns.begin(), party.Spawns.end(), [&](GateSpawn const& sp)
        {
            GateUse const& use = gate.Uses[sp.UseIdx];
            return use.Part == Part::Gathers && NeedsPeace(use) && (wanted.Taken.count(sp.Key) || (wanted.Gathers && Usable(party, gate, sp, map)));
        });

    struct Hold { Creature* Guard = nullptr; BotHoldOrders::Choice Who; uint32 NeedMs = 0; };
    std::vector<Hold> holds;
    std::vector<GateSpawn const*> spawns;
    std::vector<std::optional<Position>> stands;    // by site: the place apart from the spawn it is clicked from
    std::vector<BotGateRules::Site> sites;
    for (GateSpawn const& sp : party.Spawns)
    {
        GateUse const& use = gate.Uses[sp.UseIdx];
        if (use.Part == Part::Any || sp.Key == party.Chosen || party.NoErrand.count(sp.Key) || wanted.Taken.count(sp.Key)
            || !BotGateRules::GivenInWalkFight(walkFight, party.BrokenOff.count(sp.Key) != 0) || !wanted.Of(use.Part) || !Usable(party, gate, sp, map))
            continue;
        float const pullerYd = std::hypot(sp.X - puller->GetPositionX(), sp.Y - puller->GetPositionY());
        if (use.Wakes && std::min(pullerYd, std::hypot(sp.X - rallyX, sp.Y - rallyY)) > GATE_WAKES_YD)
            continue;
        if (finishes && !NeedsPeace(use) && pullerYd > GATE_FINISH_YD)
            continue;
        Hold hold;
        Creature* const guard = hold.Guard = GuardOf(use, sp, map, group);
        std::optional<BotHoldOrders::Choice> who;
        bool held = false;
        if (hold.Guard)
        {
            hold.NeedMs = BotGateRules::GuardHoldMs(hold.Guard->GetExactDist2d(sp.X, sp.Y), BotPaceOrders::FootSpeed(puller),
                uint32(GATE_CALL_USE_SEC * 1000.0), GATE_GUARD_LEAVE_MS);
            held = BotHoldOrders::StandOf(controller, run, hold.Guard, hold.NeedMs) == BotHoldRules::Stand::Held;
            if (!held)
                who = BotHoldOrders::Choose(controller, run, hold.Guard, hold.NeedMs, GATE_GUARD_BOUND_MS, notFree, now);
            if (who)
                hold.Who = *who;
            else
                hold.Guard = nullptr;
        }
        // The creature that joins the fight with this use: the one it calls, or a guard nobody can hold.
        uint32 const joins = use.CallsEntry ? use.CallsEntry : guard && !who && !held ? use.GuardEntry : 0;
        // A use that calls a creature follows the projection: the fight under way or being drawn, with that creature in it, is one
        // the party lives through at the health and healing it has now.
        bool fits = leads;
        if (joins && !leads)
        {
            float toYd = std::numeric_limits<float>::max();
            for (BotGateRules::Helper const& helper : helpers)
                toYd = std::min(toYd, float(std::hypot(sp.X - helper.X, sp.Y - helper.Y)));
            double const arriveSec = BotGateRules::CalledArriveSec(toYd, GATE_CALL_USE_SEC, std::hypot(sp.X - rallyX, sp.Y - rallyY), BotPaceOrders::FootSpeed(puller));
            double killSec = -1.0, survSec = -1.0;
            fits = BotGatherCapacity::FitsCalled(controller, puller, run, joins, arriveSec, now, killSec, survSec);
            if (party.CallFits != int8(fits))
            {
                party.CallFits = int8(fits);
                RunRow("gate", "called", puller, run.Group, run.InstanceId).Str("result", fits ? "fits" : "waits").UInt("use_entry", sp.Entry)
                    .UInt("spawn", sp.Key & SPAWN_ID_MASK).UInt("calls_entry", joins).Real("arrive_s", arriveSec).Real("proj_kill_s", killSec)
                    .Real("proj_survival_s", survSec).Bool("drawing", run.Chain.ChainGathering).Real("puller_yd", pullerYd).Emit();
            }
        }
        if (!BotGateRules::CallsNow(use.CallsEntry != 0, leads, fits)
            || BotGateRules::GuardStepOf(guard != nullptr, held, who.has_value(), leads, fits) == BotGateRules::GuardStep::Wait)
            continue;
        BotGateRules::Site site;
        bool const dueHere = due(use.Part, sp.X, sp.Y);
        if (!drawWay.empty() && !BotGateRules::InDrawReach(BotPatrolRules::WalkYd(drawWay, { sp.X, sp.Y }), dueHere))
            continue;
        site.MaxDetourYd = leads ? 0.0f : BotGateRules::DetourBound(drawing, guard != nullptr, !pullerFights || fightEnds,
            GATE_ROUTE_DETOUR_YD, GATE_GUARD_DETOUR_YD, GATE_BETWEEN_DETOUR_YD, dueHere);
        if (use.Part == Part::Spends && !users.empty())
        {
            auto const userYd = [&sp](std::pair<Point, float> const& user) { return user.second + std::hypot(user.first.X - sp.X, user.first.Y - sp.Y); };
            auto const user = std::min_element(users.begin(), users.end(), [&](auto const& a, auto const& b) { return userYd(a) < userYd(b); });
            if (std::all_of(helpers.begin(), helpers.end(), [&](BotGateRules::Helper const& helper)
                { return BotGateRules::LeftToUser(std::hypot(sp.X - helper.X, sp.Y - helper.Y), userYd(*user), footSpeed); }))
            {
                users.erase(user);
                --wanted.Spends;
                if (!wanted.Spends && !wanted.Gathers)
                    return;
                continue;
            }
        }
        // While the gate leads the whole party waits for its uses, and nobody comes back for a spawn due here: a member may take the way round.
        float const roundYd = leads || dueHere ? GATE_ROUND_YD : 0.0f;
        site.X = sp.X;
        site.Y = sp.Y;
        site.Of = use.Part;
        uint32 const useMs = UseMsOf(use);
        site.UseYd = footSpeed * float(useMs) / 1000.0f;
        // What is drawn past the spawn finds the member there.
        if (!leads && !guard && BotGateRules::DrawnPast(drawWay, sp.X, sp.Y))
            continue;
        bool const leaves = leads && !guard && leavesSpawn(sp.X, sp.Y);
        std::optional<Position> const apart = leads && !guard ? StandOff(puller, use, sp, leaves ? staying() : threats()) : std::nullopt;
        if (apart)
        {
            site.X = apart->GetPositionX();
            site.Y = apart->GetPositionY();
            site.Apart = true;
        }
        // The place apart is nearer to the creatures' reach than a way may pass them.
        std::vector<BotDungeonRoute::Threat> const met = apart ? leaves ? BotGateRules::Without(staying(), BotWayRules::MARGIN_YD - GATE_APART_CLEAR_YARDS) : nearThreats()
            : leaves ? staying() : threats();
        float const leavesSec = leaves ? drawnOffSec(sp.X, sp.Y) : 0.0f;
        // The member sets out by the length of its walk, which the straight line falls short of where the floor leads round.
        auto const inTime = [&](BotGateRules::Helper const& helper)
        {
            float yd = std::hypot(site.X - helper.X, site.Y - helper.Y);
            Movement::PointsArray way;
            if (Player* const member = members[std::size_t(&helper - helpers.data())]; yd / footSpeed < leavesSec
                && BotSteer::WalkedPath(member, site.X, site.Y, apart ? apart->GetPositionZ() : sp.Z, way))
            {
                float walkYd = 0.0f;
                for (std::size_t i = 1; i < way.size(); ++i)
                    walkYd += (way[i] - way[i - 1]).length();
                yd = std::max(yd, walkYd);
            }
            return yd / footSpeed >= leavesSec;
        };
        for (BotGateRules::Helper const& helper : helpers)
            site.Clear.push_back((leads || BotGateRules::DetourOf(helper.X, helper.Y, site, rallyX, rallyY) <= site.MaxDetourYd)
                && (!leaves || inTime(helper))
                && (helper.Rank != 2 || use.Part == Part::Spends || (!pullerFights && pullerYd <= BotDungeonPrepRules::FETCH_YARDS))
                && BotGateRules::ErrandInReach(helper.Rank == 2, puller->GetExactDist2d(sp.X, sp.Y), healYd)
                && (!fightEnds || (BotGateRules::NearFight(leftSec, pullerYd)
                    && (BotGateRules::UsedInFight(NeedsPeace(use), pullerYd)
                        || BotGateRules::LeavesFightEnd(leftSec, std::hypot(site.X - helper.X, site.Y - helper.Y), footSpeed))))
                && ((BotGateRules::ClearWay(helper.X, helper.Y, site.X, site.Y, met, roundYd)
                    && (BotGateRules::ClearWay(site.X, site.Y, rallyX, rallyY, met, roundYd)
                        || BotGateRules::ClearWay(site.X, site.Y, puller->GetPositionX(), puller->GetPositionY(), met, roundYd)))
                    // The pack waits for the last spawns that need peace, and a party the gate leads for every one it gathers: a member goes
                    // the way the floor leads, and back the same. A patrol on that way it lets pass (`BotWayOrders`).
                    || (BotGateRules::GathersOverFloor(leads, carries, use.Part, NeedsPeace(use)) && !guard && !leaves
                        && walksClear(members[std::size_t(&helper - helpers.data())], site.X, site.Y, apart ? apart->GetPositionZ() : sp.Z,
                            BotGateRules::Without(standing(), apart ? BotWayRules::MARGIN_YD - GATE_APART_CLEAR_YARDS : 0.0f)))));
        for (std::size_t h = 0; h < members.size(); ++h)
            if (site.Clear[h] && !FitForErrand(members[h], site.X, site.Y))
                site.Clear[h] = false;
        site.Peace = NeedsPeace(use);
        if (site.Peace)
            for (std::size_t h = 0; h < members.size(); ++h)
                if (!BotGateRules::PeaceFor(true, members[h]->IsInCombat(), BotGateRules::FightLasts(carriedFights || drawing || walkFight,
                    BotPrepOrders::FightsForErrand(run, members[h]), leftSec, std::hypot(site.X - helpers[h].X, site.Y - helpers[h].Y) / footSpeed,
                    BotGateRules::FIGHT_ENDS_SEC)))
                    site.Clear[h] = false;
        // No patrol notices the member while it stands there.
        if (!guard)
            for (std::size_t h = 0; h < members.size(); ++h)
                if (float const walkSec = std::hypot(site.X - helpers[h].X, site.Y - helpers[h].Y) / footSpeed; site.Clear[h]
                    && BotWayOrders::PatrolComes(members[h], site.X, site.Y, apart ? apart->GetPositionZ() : sp.Z, walkSec, walkSec + float(useMs) / 1000.0f))
                    site.Clear[h] = false;
        if (hold.Guard)
            for (std::size_t h = 0; h < members.size(); ++h)
                if (members[h]->GetGUID() != hold.Who.Member)
                    site.Clear[h] = false;
        if (!hold.Guard && tagger < site.Clear.size())
            site.Clear[tagger] = false;
        spawns.push_back(&sp);
        stands.push_back(apart);
        sites.push_back(std::move(site));
        holds.push_back(std::move(hold));
    }
    // The member that can hold a guard goes to that spawn and to no other.
    for (std::size_t i = 0; i < sites.size(); ++i)
        if (holds[i].Guard)
            for (std::size_t h = 0; h < members.size(); ++h)
                if (sites[i].Clear[h])
                    for (std::size_t j = 0; j < sites.size(); ++j)
                        if (j != i && !holds[j].Guard)
                            sites[j].Clear[h] = false;

    // An errand is walked: a member goes to no spawn it reaches only over a link, but crosses with its party first.
    std::vector<BotGateRules::Errand> errands;
    for (bool settled = false; !settled;)
    {
        settled = true;
        errands = BotGateRules::ShareOut(helpers, sites, rallyX, rallyY, wanted.Gathers, wanted.Spends, leads ? 0.0f : GATE_ROUTE_DETOUR_YD);
        for (BotGateRules::Errand const& errand : errands)
            if (GateSpawn const& sp = *spawns[errand.Site]; BotCrossOrders::NeedsLink(members[errand.Helper], sp.X, sp.Y, sp.Z))
            {
                sites[errand.Site].Clear[errand.Helper] = false;
                settled = false;
            }
    }
    if (fightEnds)
        errands = BotGateRules::AtFightEnd(std::move(errands), helpers, sites, leftSec, !wanted.Taken.empty());
    // The party waits for an offering nobody is sent to: who could go, and which ways are clear (one digit a member).
    if (errands.empty() && leads && !fightEnds && wanted.Gathers && wanted.Taken.empty() && (!party.NoneMs || getMSTimeDiff(party.NoneMs, now) >= GATE_REFUSED_ROW_MS))
    {
        party.NoneMs = now ? now : 1;
        std::string ways;
        for (std::size_t i = 0; i < sites.size(); ++i)
        {
            ways += Trinity::StringFormat("{}{}:", i ? " " : "", spawns[i]->Key & SPAWN_ID_MASK);
            for (bool const clear : sites[i].Clear)
                ways += clear ? '1' : '0';
        }
        RunRow("gate", "none", puller, run.Group, run.InstanceId).UInt("boss", gate.BossEntry).UInt("gathers_left", wanted.Gathers)
            .UInt("helpers", helpers.size()).Str("ways", ways).Emit();
    }
    for (BotGateRules::Errand const& errand : errands)
    {
        Player* const member = members[errand.Helper];
        GateSpawn const& sp = *spawns[errand.Site];
        float const yd = std::hypot(sites[errand.Site].X - member->GetPositionX(), sites[errand.Site].Y - member->GetPositionY());
        std::optional<Position> const& stand = stands[errand.Site];
        Target target;
        target.Of = gate;
        target.Spawn = sp;
        if (Order* const order = board.Find(Issue(board, member, run, GateStep::Use, target, HeldClickSpell(gate.Uses[sp.UseIdx]), now)))
        {
            order->Gate.Errand = true;
            if (stand)
            {
                stand->GetPosition(order->Gate.X, order->Gate.Y, order->Gate.Z);
                order->Gate.Apart = true;
            }
            order->Gate.Held = holds[errand.Site].Guard != nullptr;
            order->Gate.BoundMs = BotGateRules::ErrandBoundMs(yd, BotPaceOrders::FootSpeed(member), GATE_ERRAND_USE_MS)
                + (order->Gate.Held ? GATE_GUARD_BOUND_MS : 0);
            run.Gates.Away[member->GetGUID()] = now;
        }
        if (Hold const& hold = holds[errand.Site]; hold.Guard)
            BotHoldOrders::Issue(controller, run, hold.Who, hold.Guard, hold.NeedMs, GATE_GUARD_BOUND_MS, sp.X, sp.Y, sp.Z, "gate", now);
        RunRow("gate", "errand", member, run.Group, run.InstanceId).UInt("boss", gate.BossEntry).UInt("use_entry", sp.Entry)
            .UInt("spawn", sp.Key & SPAWN_ID_MASK).Real("yd", yd).Real("detour_yd", errand.DetourYd).Bool("leads", leads)
            .Bool("due_here", due(gate.Uses[sp.UseIdx].Part, sp.X, sp.Y)).Real("fight_left_s", fightEnds ? leftSec : -1.0f)
            .Real("puller_yd", member->GetExactDist2d(puller)).UInt("gathers_left", wanted.Gathers).UInt("spends_left", wanted.Spends)
            .UInt("hold_spell", holds[errand.Site].Guard ? holds[errand.Site].Who.Spell : 0).Bool("apart", stand.has_value())
            .Real("stand_x", sites[errand.Site].X).Real("stand_y", sites[errand.Site].Y).Emit();
    }
}

std::optional<Position> BotGateOrders::StandOff(Player* puller, GateUse const& use, GateSpawn const& spawn, std::vector<BotDungeonRoute::Threat> const& threats)
{
    if (use.Part != Part::Gathers || use.UseType != 2 || use.HasGossip)
        return std::nullopt;
    Creature const* const live = puller->GetMap()->GetCreatureBySpawnId(spawn.Key & SPAWN_ID_MASK);
    if (!live)
        return std::nullopt;
    float const reachYd = ClickReach(puller, live) - GATE_APART_SPARE_YARDS;
    if (reachYd <= GATE_CLICK_YARDS)
        return std::nullopt;
    for (auto const& [x, y] : BotGateRules::StandsApart(spawn.X, spawn.Y, reachYd,
        BotGateRules::Without(threats, BotWayRules::MARGIN_YD - GATE_APART_CLEAR_YARDS)))
    {
        float z = spawn.Z;
        puller->UpdateAllowedPositionZ(x, y, z);
        if (live->GetExactDist(x, y, z) > reachYd + GATE_APART_SPARE_YARDS || !live->IsWithinLOS(x, y, z + puller->GetCollisionHeight()))
            continue;
        // A walk leads there from the spawn, no longer than twice the straight one.
        PathGenerator path(puller);
        path.CalculatePath(spawn.X, spawn.Y, spawn.Z, x, y, z);
        if ((path.GetPathType() & PATHFIND_NORMAL) && !(path.GetPathType() & ~(PATHFIND_NORMAL | PATHFIND_FARFROMPOLY)) && path.GetPathLength() <= 2.0f * reachYd)
            return Position(x, y, z);
    }
    return std::nullopt;
}

std::optional<Position> BotGateOrders::SpendsAt(Party const& party, Gate const& gate)
{
    float x = 0.0f, y = 0.0f, z = 0.0f;
    uint32 n = 0;
    for (GateSpawn const& sp : party.Spawns)
        if (gate.Uses[sp.UseIdx].Part == Part::Spends)
        {
            x += sp.X;
            y += sp.Y;
            z += sp.Z;
            ++n;
        }
    if (!n)
        return std::nullopt;
    return Position(x / n, y / n, z / n);
}

BotGateOrders::GateSpawn const* BotGateOrders::ErrandOnWay(BotInstanceController& controller, Party const& party, Player* puller, Run& run, Gate const& gate)
{
    std::set<uint64> errands;
    for (Order const& order : std::as_const(controller.OrderBoard()).Of(OrderKind::Gate))
        if (order.Party == run.Group && order.Gate.Errand && BotOrder::IsOpen(order.State))
            errands.insert(order.Gate.SpawnKey);
    if (errands.empty() || PullsLeft(controller, puller, run, gate).empty())
        return nullptr;
    GateSpawn const* nearest = nullptr;
    for (GateSpawn const& sp : party.Spawns)
        if (errands.count(sp.Key) && (!nearest || puller->GetExactDist2d(sp.X, sp.Y) < puller->GetExactDist2d(nearest->X, nearest->Y)))
            nearest = &sp;
    return nearest;
}

uint32 BotGateOrders::ClearForMembers(BotInstanceController& controller, Party const& party, Player* puller, Run const& run,
    Gate const& gate, std::vector<GateSpawn const*> const& open)
{
    std::vector<BotDungeonRoute::Threat> const threats = BotOfferingOrders::Threats(puller, run, nullptr, false);
    std::vector<BotDungeonRoute::Threat> const nearThreats = BotGateRules::Without(threats, BotWayRules::MARGIN_YD - GATE_APART_CLEAR_YARDS);
    uint32 clear = 0;
    for (GateSpawn const* const spawn : open)
    {
        GateUse const& use = gate.Uses[spawn->UseIdx];
        if (use.Part != Part::Gathers || party.NoErrand.count(spawn->Key))
            continue;
        std::optional<Position> const apart = StandOff(puller, use, *spawn, threats);
        float const x = apart ? apart->GetPositionX() : spawn->X, y = apart ? apart->GetPositionY() : spawn->Y;
        bool reached = false;
        for (GroupReference const& reference : puller->GetGroup()->GetMembers())
        {
            Player* const member = reference.GetSource();
            // A healer gathers only near the puller, so it is not counted on.
            if (reached || !member || member == puller || !member->IsInWorld() || member->GetMap() != puller->GetMap()
                || sBotRotationMgr->IsPartyHealer(member) || (run.Chain.ChainGathering && run.Chain.Tagger == member->GetGUID())
                || BotGateRules::LossOf(StateOf(controller, run, member)) != BotGateRules::Loss::None
                || !BotGateRules::PeaceFor(NeedsPeace(use), member->IsInCombat(), BotPrepOrders::FightsForErrand(run, member)))
                continue;
            reached = BotGateRules::ClearWay(member->GetPositionX(), member->GetPositionY(), x, y, apart ? nearThreats : threats, GATE_ROUND_YD);
        }
        clear += reached ? 1 : 0;
    }
    return clear;
}

BotGateOrders::GateSpawn const* BotGateOrders::ChooseSpawn(BotInstanceController& controller, Party const& party, Player* puller, Run& run, Gate const& gate)
{
    Map* const map = puller->GetMap();
    Wanted const wanted = WantedOf(controller, party, run, gate, map, false);
    uint32 dealers = 0;
    if (Group const* const group = puller->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member != puller && member->IsInWorld() && member->IsAlive() && member->GetMap() == map
                && controller.HasMember(member->GetGUID()) && !BotIds::IsRealPlayer(member) && !sBotRotationMgr->IsPartyHealer(member))
                ++dealers;
    std::vector<GateSpawn const*> open;
    for (GateSpawn const& sp : party.Spawns)
    {
        if (wanted.Taken.count(sp.Key) || !wanted.Of(gate.Uses[sp.UseIdx].Part) || !Usable(party, gate, sp, map))
            continue;
        bool const needsPeace = NeedsPeace(gate.Uses[sp.UseIdx]);
        if (!BotGateRules::PeaceFor(needsPeace, puller->IsInCombat(), true)
            || (sp.Key != party.Chosen && !BotGateRules::PullerUses(needsPeace, dealers, party.WaitMs ? getMSTimeDiff(party.WaitMs, getMSTime()) : 0)))
            continue;
        if (sp.Key == party.Chosen)
            return &sp;
        open.push_back(&sp);
    }
    if (open.empty())
        return nullptr;

    std::vector<Part> parts;
    for (GateSpawn const* const sp : open)
        parts.push_back(gate.Uses[sp->UseIdx].Part);
    BotOfferingOrders::Choice const choice = BotOfferingOrders::Pick(puller, run, BotPullerOrders::RunRoute(puller, run), open, parts, SpendsAt(party, gate));
    GateSpawn const* const pick = open[choice.Index];
    if (choice.FightSec > 0.0 && parts[choice.Index] == Part::Gathers)
    {
        std::vector<BotGateRules::Wakes> const wakes = BotOfferingOrders::WakesOf(puller, run, BotPullerOrders::RunRoute(puller, run), open);
        uint32 carried = 0;
        for (std::size_t i = 0; i < open.size(); ++i)
            carried += parts[i] == Part::Gathers && wakes[i] == BotGateRules::Wakes::Carried ? 1 : 0;
        if (BotGateRules::LeavesFight(choice.FightSec, ClearForMembers(controller, party, puller, run, gate, open), wanted.Gathers, carried))
            return nullptr;
    }
    RunRow("gate", "pick", puller, run.Group, run.InstanceId).UInt("boss", gate.BossEntry).UInt("use_entry", pick->Entry)
        .UInt("spawn", pick->Key & SPAWN_ID_MASK).UInt("cost", choice.Cost)
        .Real("yd", std::hypot(pick->X - puller->GetPositionX(), pick->Y - puller->GetPositionY()))
        .UInt("nearest_spawn", open[choice.Nearest]->Key & SPAWN_ID_MASK).UInt("nearest_cost", choice.NearestCost)
        .UInt("candidates", open.size()).UInt("threats", choice.Threats).Str("costs", choice.Costs).Str("trips", choice.Trips).Emit();
    return pick;
}

bool BotGateOrders::Decide(BotInstanceController& controller, Player* puller, Run& run, BotGuideStep const& step, uint32 now, Target& out)
{
    if (step.Action != BotGuideAction::Kill || !run.Guided)
        return false;
    std::vector<Gate> const gates = GatesOf(run.MapId);
    Gate const* const gate = GateOf(gates, step);
    Map* const map = puller->GetMap();
    if (!gate || !map)
        return false;

    Party& party = PartyOf(controller, run);
    BotOrder::Board& board = controller.OrderBoard();
    int32 const have = WorldStateMgr::GetValue(int32(gate->WsId), map);
    switch (BotGateRules::StandOf(party.GaveUp.count(gate->BossEntry), have, gate->WsValue))
    {
        case Stand::GivenUp:
            return false;
        case Stand::Reached:
            NoteDone(party, *gate, puller, run, have);
            CloseWalk(board, run.Group, OrderState::Cancelled, Reason::NeedGone, now);
            CloseUses(board, run.Group, Reason::NeedGone, now);
            return false;
        case Stand::Short:
            break;
    }

    auto const giveUp = [&](char const* why)
    {
        party.GaveUp[gate->BossEntry] = step.Order;
        party.LookMs = now ? now : 1;
        RunRow("gate", "failed", puller, run.Group, run.InstanceId).UInt("boss", gate->BossEntry).UInt("world_state", gate->WsId)
            .Int("value", have).Int("needed", gate->WsValue).UInt("uses", party.Uses).Str("reason", why).Emit();
        CloseWalk(board, run.Group, OrderState::Expired, Reason::Deadline, now);
        CloseUses(board, run.Group, Reason::Deadline, now);
        return false;
    };

    // Another round over the spawns nobody used.
    auto const again = [&](char const* why, uint32 unused)
    {
        party.StartMs = party.WaitMs = now ? now : 1;
        party.Chosen = 0;
        party.BestMs = 0;
        RunRow("gate", "again", puller, run.Group, run.InstanceId).UInt("boss", gate->BossEntry).UInt("unused", unused).Str("reason", why).Emit();
    };

    if (!party.StartMs)
        party.StartMs = now ? now : 1;
    else if (party.EvalMs)
    {
        uint32 const gap = getMSTimeDiff(party.EvalMs, now);
        BotGateRules::GapStep const moved = BotGateRules::GapStepOf(gap, GATE_GAP_MS, GATE_REPICK_GAP_MS, party.Chosen != 0, now >= party.SettleMs);
        if (moved.Shift)
        {
            party.StartMs += gap;
            if (party.BestMs)
                party.BestMs += gap;
        }
        if (moved.Repick)
        {
            party.Chosen = 0;
            party.BestMs = 0;
        }
    }
    party.EvalMs = now ? now : 1;
    if (party.BuiltBoss != gate->BossEntry)
        BuildSpawns(party, *gate, puller, run);
    if (uint32 const ranMs = getMSTimeDiff(party.StartMs, now); ranMs > GATE_MAX_MS)
    {
        uint32 const unused = OpenUnused(controller, party, run, *gate, map);
        if (BotGateRules::OutOf(ranMs, GATE_MAX_MS, unused) == BotGateRules::Out::Fails)
            return giveUp("timeout");
        again("timeout", unused);
    }
    // The members choose before the puller: it takes what they leave.
    if (BotGateRules::MembersFirst(party.Chosen != 0, party.ShareWalked, getMSTimeDiff(party.ShareMs, now), GATE_SHARE_MS))
        ShareErrands(controller, party, puller, run, *gate, now, true);

    // While a member goes to a spawn on the way to the route's next pull, the puller walks that way and uses nothing.
    if (GateSpawn const* const beside = ErrandOnWay(controller, party, puller, run, *gate))
    {
        party.Chosen = 0;
        party.BestMs = 0;
        party.WaitMs = 0;
        run.Walk.GuideProgressMs = now;
        run.Walk.GuideStepMs = now;
        out.Of = *gate;
        out.Spawn = *beside;
        out.Arrived = puller->GetExactDist2d(beside->X, beside->Y) <= GATE_ARRIVE_YARDS;
        out.Wait = true;
        return true;
    }

    GateSpawn const* const pick = ChooseSpawn(controller, party, puller, run, *gate);
    if (!pick)
    {
        // Nothing left for the puller: it leads the party to the nearest spending spawn and waits there while the errands and
        // the instance's script finish.
        GateSpawn const* rally = nullptr;
        for (GateSpawn const& sp : party.Spawns)
            if (gate->Uses[sp.UseIdx].Part == Part::Spends
                && (!rally || puller->GetExactDist2d(sp.X, sp.Y) < puller->GetExactDist2d(rally->X, rally->Y)))
                rally = &sp;
        // Without spending spawns the puller waits at the nearest one that is set aside.
        if (!rally)
            for (GateSpawn const& sp : party.Spawns)
                if (IsAside(party, sp.Key, now) && (!rally || puller->GetExactDist2d(sp.X, sp.Y) < puller->GetExactDist2d(rally->X, rally->Y)))
                    rally = &sp;
        bool const errands = !WantedOf(controller, party, run, *gate, map, false).Taken.empty();
        bool const there = rally && puller->GetExactDist2d(rally->X, rally->Y) <= GATE_ARRIVE_YARDS;
        if (!party.WaitMs || errands || !there)
            party.WaitMs = now ? now : 1;
        if (!rally)
            return giveUp("no_spawn_left");
        if (uint32 const waitedMs = getMSTimeDiff(party.WaitMs, now); waitedMs > GATE_WAIT_MS)
        {
            uint32 const unused = OpenUnused(controller, party, run, *gate, map);
            if (BotGateRules::OutOf(waitedMs, GATE_WAIT_MS, unused) == BotGateRules::Out::Fails)
                return giveUp("no_spawn_left");
            again("no_spawn_left", unused);
        }
        party.Chosen = 0;
        party.BestMs = 0;
        run.Walk.GuideProgressMs = now;
        run.Walk.GuideStepMs = now;
        out.Of = *gate;
        out.Spawn = *rally;
        out.Arrived = there;
        out.Wait = true;
        return true;
    }
    party.WaitMs = 0;

    bool const same = party.Chosen == pick->Key;
    // A puller crossing a pyre (or walking to its mouth) makes no yard toward a spawn on the far side: the stall clock
    // is refreshed, not spent, while a use link is being approached or crossed.
    bool const pyreWork = BotCrossOrders::IsCrossing(puller) || BotCrossOrders::IsApproaching(puller);
    // A held use stands still at its spawn: the world state's rise is its progress.
    bool const rose = have > party.LastWs;
    if (rose)
        party.LastWs = have;
    if ((pyreWork || rose) && same && party.BestMs)
        party.BestMs = now ? now : 1;

    float const yd = std::hypot(pick->X - puller->GetPositionX(), pick->Y - puller->GetPositionY());
    switch (BotGateRules::StallOf(same, party.BestMs != 0, yd, party.BestYd, getMSTimeDiff(party.BestMs, now), GATE_STALL_MS))
    {
        case Stall::Restart:
            party.BestYd = yd;
            party.BestMs = now ? now : 1;
            break;
        case Stall::Waits:
            break;
        case Stall::GiveUp:
            SetAside(party, pick->Key, now);
            RunRow("gate", "use", puller, run.Group, run.InstanceId).Str("result", "gave_up").Str("reason", "stalled")
                .UInt("boss", gate->BossEntry).UInt("use_entry", pick->Entry).UInt("spawn", pick->Key & SPAWN_ID_MASK)
                .Real("best_yd", party.BestYd).Emit();
            CloseWalk(board, run.Group, OrderState::Expired, Reason::Deadline, now);
            return Decide(controller, puller, run, step, now, out);
    }
    party.Chosen = pick->Key;
    // The gate holds the guide step: its give-up clocks do not run while the gate works.
    run.Walk.GuideProgressMs = now;
    run.Walk.GuideStepMs = now;
    out.Of = *gate;
    out.Spawn = *pick;
    out.Arrived = yd <= GATE_ARRIVE_YARDS;
    return true;
}

// ---- the acts ---------------------------------------------------------------------------------------------------------

bool BotGateOrders::CarryOut(BotInstanceController& controller, Player* puller, Run& run, Target const& target, uint32 now, bool movementOverridden)
{
    Party& party = PartyOf(controller, run);
    BotOrder::Board& board = controller.OrderBoard();
    for (Order& order : board.Of(OrderKind::Gate))
        if (order.Party == run.Group && order.Gate.Step == GateStep::Walk && BotOrder::IsOpen(order.State))
        {
            if (order.Bot != puller->GetGUID() || order.Gate.SpawnKey != target.Spawn.Key)
                board.SetState(order, OrderState::Cancelled, Reason::OtherOrder, now);
            else
                order.Gate.AskedMs = now;
        }

    if (BotCrossOrders::IsCrossing(puller))
        return true;
    if (now < party.SettleMs)
    {
        // The click's cast (Placing Offering) breaks on movement: the user stands until it ends.
        if (!movementOverridden && !BotPrepOrders::FightsForErrand(run, puller) && puller->HasUnitState(UNIT_STATE_CASTING))
        {
            puller->GetMotionMaster()->MoveIdle();
            puller->StopMoving();
        }
        return true;
    }

    if (!target.Arrived)
    {
        CarryOutWalk(controller, party, puller, run, target, now, movementOverridden);
        return true;
    }

    // Arrived: the puller stands, the member nearest the spawn uses it.
    CloseWalk(board, run.Group, OrderState::Landed, Reason::None, now);
    BotPullerOrders::HoldAnchor(puller, movementOverridden);
    BotInstanceLog::Else("gate_uses");
    if (target.Wait)
        return true;
    if (party.TryMs && getMSTimeDiff(party.TryMs, now) < GATE_TRY_MS)
        return true;
    party.TryMs = now ? now : 1;

    uint32 const heldSpell = HeldClickSpell(target.Of.Uses[target.Spawn.UseIdx]);
    if (Player* const user = ChooseUser(controller, party, puller, run, target.Spawn,
        target.Of.Uses[target.Spawn.UseIdx].Part == Part::Any ? heldSpell : 0, heldSpell, now))
        CarryOutUse(controller, party, user, run, target, heldSpell, now, movementOverridden);
    return true;
}

void BotGateOrders::CarryOutWalk(BotInstanceController& controller, Party& party, Player* puller, Run const& run, Target const& target,
    uint32 now, bool movementOverridden)
{
    BotOrder::Board& board = controller.OrderBoard();
    bool ordered = false;
    for (Order const& order : std::as_const(board).Of(OrderKind::Gate))
        if (order.Party == run.Group && order.Gate.Step == GateStep::Walk && BotOrder::IsOpen(order.State))
            ordered = true;
    if (!ordered)
        Issue(board, puller, run, GateStep::Walk, target, 0, now);

    if (movementOverridden)
        return;
    GateSpawn const& sp = target.Spawn;
    if (BotCrossOrders::TryCross(puller, sp.X, sp.Y, sp.Z, "gate"))
        return;
    if (BotCrossOrders::TryApproach(puller, sp.X, sp.Y, sp.Z, "gate"))
        return;
    if (BotPatrolOrders::WalkHolds(controller, puller, run, sp.X, sp.Y, sp.Z, "gate", true))
    {
        BotPullerOrders::HoldAnchor(puller, movementOverridden);
        party.MoveMs = 0;
        return;
    }
    if (!DungeonMoveNeedsIssue(puller) && party.MoveMs && getMSTimeDiff(party.MoveMs, now) < GATE_MOVE_MS)
        return;
    party.MoveMs = now ? now : 1;
    if (!BotAI::MayMoveBot(puller, MoveOwner::Run, "dungeon_gate"))
        return;
    // Round the creatures nobody has pulled (`BotCarryOrders`): the walk to the object is no pull.
    float wx = sp.X, wy = sp.Y, wz = sp.Z;
    BotCarryOrders::WaypointRound(puller, sp.X, sp.Y, sp.Z, wx, wy, wz, "dungeon_gate", true);
    BotSteer::MoveTo(puller, wx, wy, wz, "dungeon_gate");
}

Player* BotGateOrders::ChooseUser(BotInstanceController& controller, Party const& party, Player* puller, Run const& run, GateSpawn const& spawn, uint32 heldSpell, uint32 channel, uint32 now)
{
    Group* const group = puller->GetGroup();
    if (!group)
        return nullptr;
    std::vector<Player*> members;
    std::vector<BotGateRules::Candidate> candidates;
    SpellInfo const* const clickSpell = channel ? sSpellMgr->GetSpellInfo(channel, DIFFICULTY_NONE) : nullptr;
    bool const needsPeace = clickSpell && clickSpell->HasAttribute(SPELL_ATTR0_NOT_IN_COMBAT_ONLY_PEACEFUL);
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != puller->GetMapId() || !member->IsAlive() || BotCrossOrders::IsCrossing(member))
            continue;
        if (!BotRunRef::OfBot(member->GetGUID()).Member() || BotIds::IsRealPlayer(member) || OnErrand(controller, run, member))
            continue;
        // A member that casts (an earlier use's click among them) is not taken from it.
        if (!heldSpell && member->HasUnitState(UNIT_STATE_CASTING))
            continue;
        if (needsPeace && member->IsInCombat())
            continue;
        // A held use: the healers heal the channellers, and a member already channelling holds its channel.
        if (heldSpell && (sBotRotationMgr->IsPartyHealer(member) || BotPrepOrders::FightsForErrand(run, member)
            || member->HasAura(heldSpell)
            || member->GetCurrentSpell(CURRENT_CHANNELED_SPELL)))
            continue;
        auto const walked = party.HeldWalkMs.find(member->GetGUID());
        members.push_back(member);
        candidates.push_back({ std::hypot(spawn.X - member->GetPositionX(), spawn.Y - member->GetPositionY()),
            member->GetGUID() == run.Tank,
            walked != party.HeldWalkMs.end() && getMSTimeDiff(walked->second, now) < GATE_HELD_WALK_MS });
    }
    std::size_t const user = BotGateRules::PickUser(candidates, heldSpell != 0);
    return user < members.size() ? members[user] : nullptr;
}

void BotGateOrders::CarryOutUse(BotInstanceController& controller, Party& party, Player* user, Run const& run, Target const& target,
    uint32 heldSpell, uint32 now, bool movementOverridden)
{
    GateSpawn const& sp = target.Spawn;
    GateUse const& use = target.Of.Uses[sp.UseIdx];
    Map* const map = user->GetMap();
    // A channel is held by the whole party only where the use has no stage: one that gathers is one member's.
    bool const held = heldSpell && use.Part == Part::Any;
    float const clickYd = BotGateRules::ClickWithin(ClickRange(use), GATE_ARRIVE_YARDS, GATE_APART_SPARE_YARDS);
    int32 const wsBefore = WorldStateMgr::GetValue(int32(target.Of.WsId), map);

    // One open use at a time beside the errands; a held use has one for each member that channels.
    BotOrder::Board& board = controller.OrderBoard();
    uint64 orderId = 0;
    for (Order& order : board.Of(OrderKind::Gate))
    {
        if (order.Party != run.Group || order.Gate.Step != GateStep::Use || !BotOrder::IsUnfired(order.State))
            continue;
        if (order.Bot == user->GetGUID() && order.Gate.SpawnKey == sp.Key)
            orderId = order.Id;
        else if (!held && !order.Gate.Errand)
            board.SetState(order, OrderState::Cancelled, Reason::OtherOrder, now);
    }
    if (!orderId)
        orderId = Issue(board, user, run, GateStep::Use, target, heldSpell, now);
    bool errand = false;
    std::optional<Position> stand;
    if (Order* const order = board.Find(orderId))
    {
        errand = order->Gate.Errand;
        if (order->Gate.Apart)
            stand = Position(order->Gate.X, order->Gate.Y, order->Gate.Z);
        if (!errand)
            order->Gate.AskedMs = now;
        order->Gate.WsBefore = wsBefore;
    }
    // The click's scripts may add orders: the record is looked up again after it.
    auto const close = [&](OrderState state, Reason why)
    {
        if (Order* const order = board.Find(orderId))
            board.SetState(*order, state, why, now);
    };

    Creature* const live = sp.Type == 2 ? map->GetCreatureBySpawnId(sp.Key & SPAWN_ID_MASK) : nullptr;
    // The fight reached the member before its use, which the core refuses in combat: it is another member's, or this one's after the fight.
    if (errand && NeedsPeace(use) && user->IsInCombat())
    {
        // The time left moves with the damage seen: a member on its way is called back by twice the spare it was sent with.
        if (!BotGateRules::PeaceFor(true, true, BotGateRules::FightLasts(run.Chain.ChainGathering || run.Gates.WalkFight
            || CarriedFights(run, user, target.Of.BossEntry), BotPrepOrders::FightsForErrand(run, user), BotAfterTankOrders::FightLeftSec(controller, run.Group),
            user->GetExactDist2d(sp.X, sp.Y) / std::max(1.0f, BotPaceOrders::FootSpeed(user)), 2.0f * BotGateRules::FIGHT_ENDS_SEC)))
        {
            close(OrderState::Cancelled, Reason::Busy);
            return;
        }
        if (user->GetExactDist2d(stand ? stand->GetPositionX() : sp.X, stand ? stand->GetPositionY() : sp.Y) <= (stand ? GATE_APART_ARRIVE_YARDS : clickYd))
            return;
    }
    // A cast begun in a leap is broken by the landing: the member clicks once it stands.
    if (user->GetMotionMaster()->GetCurrentMovementGeneratorType() == EFFECT_MOTION_TYPE && !user->movespline->Finalized())
        return;
    if (live && user->GetExactDist2d(live) <= (stand ? ClickReach(user, live) : clickYd))
        LeaveForm(user, use.Entry);

    BotTravelMgr::PlanHop plan;
    plan.Kind = use.HasGossip ? 4 : (use.UseType == 1 ? 1 : 2);
    plan.HasSrc = true;
    plan.Src = WorldLocation(run.MapId, sp.X, sp.Y, sp.Z, 0.0f);
    plan.RefType = use.UseType == 1 ? 2 : 1;
    plan.RefId = use.Entry;
    plan.SpawnId = sp.Key & SPAWN_ID_MASK;
    plan.HasGossip = use.HasGossip;
    plan.GossipMenuId = use.GossipMenu;
    plan.GossipOptionId = use.GossipOption;
    plan.Title = "dungeon gate use";
    WorldLocation walkTo;
    float walkArrive = 0.0f;
    std::string summary;
    BotTravelMgr::HopFailReason reason = BotTravelMgr::HopFailReason::None;
    BotTravelMgr::HopOutcome outcome = BotTravelMgr::HopOutcome::Failed;
    // While the member is in combat and free for the use (`FreeForUse`), the click is the core's spellclick on the creature (the
    // travel hop's use refuses any fight). So is a click from a place apart from the spawn.
    if (((user->IsInCombat() && FreeForUse(run, user)) || stand) && live && !use.HasGossip)
    {
        BotAI const* const ai = dynamic_cast<BotAI const*>(user->GetAI());
        bool const covered = ai && ai->InLastingGround(live->GetPositionX(), live->GetPositionY());
        // With lasting ground under the object the member clicks from beside it, as far off as the client lets a player.
        float const reachYd = BotGateRules::CoveredReach(INTERACTION_DISTANCE, ClickRange(use), OpensObject(use) ? 0.0f : user->GetCombatReach() + live->GetCombatReach());
        float const yd = user->GetExactDist2d(live);
        bool const reached = stand ? user->GetExactDist2d(*stand) <= GATE_APART_ARRIVE_YARDS : yd <= GATE_CLICK_YARDS || (covered && yd <= reachYd && !ai->InLastingGround(user->GetPositionX(), user->GetPositionY()));
        if (!reached)
        {
            outcome = BotTravelMgr::HopOutcome::Walk;
            float x = live->GetPositionX(), y = live->GetPositionY(), z = live->GetPositionZ();
            if (stand)
                stand->GetPosition(x, y, z);
            else if (covered)
                ai->EndOffGround(x, y, z, reachYd - GATE_COVERED_SPARE_YARDS);
            walkTo = WorldLocation(run.MapId, x, y, z);
        }
        else if (user->isMoving())
        {
            user->StopMoving();
            return;
        }
        else
        {
            bool handled = false;
            for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(live->GetEntry()))
                if (info.IsFitToRequirements(user, live) && sConditionMgr->IsObjectMeetingSpellClickConditions(live->GetEntry(), info.spellId, user, live))
                    handled = live->HandleSpellClick(user, -1, info.spellId, TRIGGERED_NONE, &info) || handled;
            if (live->IsAIEnabled())
                live->AI()->OnSpellClick(user, handled);
            summary = stand ? "spellclicked from a place apart" : "spellclicked in combat";
            reason = BotTravelMgr::HopFailReason::CastResult;
            if (handled)
                outcome = BotTravelMgr::HopOutcome::Executed;
        }
    }
    else if (live && !held && user->GetExactDist2d(live) > clickYd)
    {
        // The member walks to the creature of its own spawn before the travel hop, which finds that spawn only within its search
        // range of the member.
        outcome = BotTravelMgr::HopOutcome::Walk;
        walkTo = WorldLocation(run.MapId, live->GetPosition());
    }
    else
        outcome = sBotTravelMgr->ExecutePlanHop(user, plan, walkTo, walkArrive, summary, reason);
    if (outcome == BotTravelMgr::HopOutcome::Wait)
        return;
    // A use is judged by its effect: the world state rose, or the creature lost its spellclick flag. A refused
    // spellclick whose script still gathered (Barrel of Apples) is a use.
    if (outcome != BotTravelMgr::HopOutcome::Walk && outcome != BotTravelMgr::HopOutcome::Executed)
    {
        bool effect = WorldStateMgr::GetValue(int32(target.Of.WsId), map) > wsBefore;
        if (!effect && sp.Type == 2)
            if (Creature* const clicked = map->GetCreatureBySpawnId(sp.Key & SPAWN_ID_MASK))
                effect = !clicked->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) || UsesCreature(user, use.Entry);
        if (effect)
            outcome = BotTravelMgr::HopOutcome::Executed;
    }
    auto const row = [&](char const* result)
    {
        BotEvent ev = RunRow("gate", "use", user, run.Group, run.InstanceId);
        ev.Str("result", result).UInt("boss", target.Of.BossEntry).Str("use_type", UseTypeName(use.UseType))
            .UInt("use_entry", use.Entry).UInt("spawn", sp.Key & SPAWN_ID_MASK).Real("x", sp.X).Real("y", sp.Y).Real("z", sp.Z)
            .Str("summary", summary);
        return ev;
    };
    if (outcome == BotTravelMgr::HopOutcome::Walk)
    {
        if (!FreeForUse(run, user) || (errand && movementOverridden))
            return;
        if (errand)
        {
            if (BotAI* const ai = dynamic_cast<BotAI*>(user->GetAI()))
                ai->ClaimMove(MoveOwner::Run, "dungeon_gate_errand", getMSTime() + GATE_ERRAND_WALK_MS);
        }
        else if (held)
        {
            // The member's follow would take it back to its place in the formation: the walk holds its feet.
            party.HeldWalkMs[user->GetGUID()] = now ? now : 1;
            if (BotAI* const ai = dynamic_cast<BotAI*>(user->GetAI()))
                ai->ClaimMove(MoveOwner::Run, "dungeon_gate_held_use", getMSTime() + GATE_HELD_WALK_MS);
        }
        else if (!DungeonMoveNeedsIssue(user))
            return;
        float wx = walkTo.GetPositionX(), wy = walkTo.GetPositionY(), wz = walkTo.GetPositionZ();
        BotCarryOrders::WaypointRound(user, walkTo.GetPositionX(), walkTo.GetPositionY(), walkTo.GetPositionZ(), wx, wy, wz, "dungeon_gate_use", true);
        // A waypoint in lasting ground has no way out behind it to cross to.
        if (wx != walkTo.GetPositionX() || wy != walkTo.GetPositionY())
            if (BotAI const* const ai = dynamic_cast<BotAI const*>(user->GetAI()))
                ai->EndOffGround(wx, wy, wz, GATE_WAYPOINT_OFF_YARDS);
        // Lasting ground on the way is gone round, or waited for at its rim: the escape would lead the member out and the walk in again.
        // In a fight the wait is short: the pack lays new ground before the last is gone.
        if (BotAI* const ai = dynamic_cast<BotAI*>(user->GetAI()); ai && ai->WalkPastGround(wx, wy, wz, "dungeon_gate_use",
            user->IsInCombat() ? BotAI::GROUND_HOLD_FIGHT_MS : BotAI::GROUND_HOLD_MAX_MS) == BotGroundWalk::GroundLeg::Hold)
        {
            if (user->isMoving())
                user->StopMoving();
            return;
        }
        BotSteer::MoveTo(user, wx, wy, wz, "dungeon_gate_use");
    }
    else if (outcome == BotTravelMgr::HopOutcome::Executed)
    {
        ++party.Uses;
        party.UsedMs = now ? now : 1;
        // A held use stays the gate's spawn: the next member starts its own channel on the next try.
        if (held)
            party.HeldUsers[user->GetGUID()] = heldSpell;
        else
        {
            party.Spent.insert(sp.Key);
            if (party.Chosen == sp.Key)
                party.Chosen = 0;
            // Another member stands for its cast by its own order (`Execute`): only the puller's own cast holds the puller.
            if (user->GetGUID() == run.Tank)
                party.SettleMs = now + GATE_SETTLE_MS;
        }
        row("used").UInt("held_spell", heldSpell).Bool("errand", errand).Emit();
        close(OrderState::Fired, Reason::None);
        // A cast that is broken before the next look at the order had begun all the same.
        if (Order* const order = board.Find(orderId))
            order->Gate.Begun = order->Gate.Begun || UsesCreature(user, use.Entry);
    }
    else
    {
        // A refusal in the fight, or while the member's own spell refuses its casts, is not one of the spawn's.
        uint32 fails = party.Fails[sp.Key];
        bool const counted = reason != BotTravelMgr::HopFailReason::Combat && !HeldByOwnSpell(user);
        if (counted)
            fails = ++party.Fails[sp.Key];
        if (BotGateRules::GivesUpSpawn(BotTravelMgr::IsDeterministic(reason), fails, GATE_MAX_FAILS))
        {
            SetAside(party, sp.Key, now);
            row("gave_up").Str("reason", BotTravelMgr::HopFailReasonName(reason)).UInt("fails", fails).Emit();
            close(OrderState::Missed, Reason::NoOutcome);
        }
        else if (counted ? fails == 1 : BotGateRules::RefusalRow(party.RefusedKey == sp.Key, getMSTimeDiff(party.RefusedMs, now), GATE_REFUSED_ROW_MS))
        {
            BotEvent refused = row("refused");
            refused.Str("reason", BotTravelMgr::HopFailReasonName(reason)).Bool("counted", counted).Bool("errand", errand);
            if (!counted)
            {
                party.RefusedKey = sp.Key;
                party.RefusedMs = now ? now : 1;
                // The creature that holds the member in combat, one that does not answer before one that does.
                Creature const* holder = nullptr;
                for (auto const& [guid, combat] : user->GetCombatManager().GetPvECombatRefs())
                    if (Creature const* const creature = combat->GetOther(user)->ToCreature(); creature && creature->IsAlive()
                        && (!holder || !BotWakeGate::AnswersFight(creature)))
                        holder = creature;
                if (holder)
                    refused.UInt("combat_entry", holder->GetEntry()).UInt("combat_spawn", uint32(holder->GetSpawnId()))
                        .Real("combat_yd", user->GetExactDist2d(holder)).Bool("combat_answers", BotWakeGate::AnswersFight(holder));
            }
            refused.Emit();
        }
    }
}

bool BotGateOrders::Execute(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    BotOrder::Board& board = controller.OrderBoard();
    Order* order = nullptr;
    for (Order const& view : std::as_const(board).Of(OrderKind::Gate))
        if (view.Bot == bot->GetGUID() && view.Party == run.Group && view.Gate.Alone && BotOrder::IsOpen(view.State)
            && (view.Gate.Errand || view.State == OrderState::Fired))
            order = board.Find(view.Id);
    if (!order || bot->GetGUID() == run.Tank)
        return false;

    // The click's cast breaks on movement: the user stands until it ends.
    if (order->State == OrderState::Fired)
    {
        if (!bot->HasUnitState(UNIT_STATE_CASTING) || movementOverridden)
            return false;
        if (BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI()))
            ai->ClaimMove(MoveOwner::Run, "dungeon_gate_cast", getMSTime() + 1000);
        bot->GetMotionMaster()->MoveIdle();
        bot->StopMoving();
        return true;
    }

    if (BotGateRules::LossOf(StateOf(controller, run, bot)) != BotGateRules::Loss::None)
        return false;
    // A leap or charge under way ends before the walk goes on.
    if (bot->HasUnitState(UNIT_STATE_JUMPING | UNIT_STATE_CHARGING))
        return true;
    if (order->Gate.TryMs && getMSTimeDiff(order->Gate.TryMs, now) < GATE_TRY_MS)
        return true;
    order->Gate.TryMs = now ? now : 1;

    Party& party = PartyOf(controller, run);
    std::vector<Gate> const gates = GatesOf(run.MapId);
    auto const gate = std::find_if(gates.begin(), gates.end(), [&](Gate const& g) { return g.BossEntry == order->Gate.BossEntry; });
    auto const spawn = std::find_if(party.Spawns.begin(), party.Spawns.end(), [&](GateSpawn const& sp) { return sp.Key == order->Gate.SpawnKey; });
    if (gate == gates.end() || spawn == party.Spawns.end() || spawn->UseIdx >= gate->Uses.size() || !Usable(party, *gate, *spawn, bot->GetMap()))
    {
        board.SetState(*order, OrderState::Cancelled, Reason::TargetGone, now);
        return false;
    }
    // The guard's control stands before the use; when it is over the uses are shared out again.
    if (order->Gate.Held)
        if (Creature const* const guard = GuardOf(gate->Uses[spawn->UseIdx], *spawn, bot->GetMap(), bot->GetGroup()))
        {
            float const yd = bot->GetExactDist2d(spawn->X, spawn->Y);
            switch (BotHoldOrders::StandOf(controller, run, guard, BotGateRules::GuardHoldMs(yd, BotPaceOrders::FootSpeed(bot),
                uint32(GATE_CALL_USE_SEC * 1000.0), 0)))
            {
                case BotHoldRules::Stand::Coming:
                    return true;
                case BotHoldRules::Stand::Over:
                    board.SetState(*order, OrderState::Cancelled, Reason::NeedGone, now);
                    return false;
                case BotHoldRules::Stand::Held:
                    break;
            }
        }
    Target target;
    target.Of = *gate;
    target.Spawn = *spawn;
    CarryOutUse(controller, party, bot, run, target, order->Spell, now, movementOverridden);
    return true;
}
