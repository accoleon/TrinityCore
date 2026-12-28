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

#include "BotKeystoneOrders.h"
#include "BotDungeonMgr.h"
#include "BotDungeonRun.h"
#include "BotStageMgr.h"
#include "BotAI.h"
#include "BotConsumables.h"
#include "BotDungeonPrepRules.h"
#include "BotEventLog.h"
#include "BotGroupEvent.h"
#include "BotIds.h"
#include "BotInstanceController.h"
#include "BotNavLinks.h"
#include "BotOrderEmit.h"
#include "BotPullApproachOrders.h"
#include "BotQuestMgr.h"
#include "BotRaidBuffs.h"
#include "BotRotationMgr.h"
#include "BotSteer.h"
#include "ChallengeModeRun.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Item.h"
#include "Log.h"
#include "Map.h"
#include "MiscPackets.h"
#include "MotionMaster.h"
#include "MythicPlusMgr.h"
#include "MythicPlusPackets.h"
#include "ObjectAccessor.h"
#include "PathGenerator.h"
#include "PartyPackets.h"
#include "Player.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "Timer.h"
#include "WorldSession.h"
#include <array>
#include <cmath>
#include <set>
#include <vector>

namespace
{
    using BotDungeonPrepRules::KeystonePrep;
    using BotOrder::KeystoneStep;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;
    using Run = BotInstanceController::Run;

    /// The Font of Power is searched this far from the member the start is decided at (the party stands at the entrance,
    /// where the Font stands); the holder stands this close to it, the puller this close; the party is gathered when every
    /// living member stands this close; the leader's countdown before the insert; the bound of each phase before the run
    /// goes on without the keystone; the throttle of the gathering row.
    constexpr float KEYSTONE_FONT_SEARCH_YD = 150.0f;
    constexpr float KEYSTONE_HOLDER_YD = 1.5f;
    constexpr float KEYSTONE_PULLER_YD = 4.0f;
    constexpr float KEYSTONE_GATHER_YD = 12.0f;
    constexpr uint32 KEYSTONE_COUNTDOWN_S = 5;
    constexpr uint32 KEYSTONE_PHASE_MS = 90000;
    constexpr uint32 KEYSTONE_LOG_MS = 5000;
    /// The longest the gathered party waits at the Font for its healers to drink before the ready check.
    constexpr uint32 KEYSTONE_DRINK_MS = 40000;
    /// The longest the gathered party prepares at the Font (party buffs, consumables, health and mana) before the ready
    /// check goes on without what is still missing.
    constexpr uint32 KEYSTONE_PREP_MS = 75000;
    /// A ready check that ends with a member not ready sends the party back to prepare this many times at most.
    constexpr uint8 KEYSTONE_REGATHERS = 2;
    /// An issued order not acknowledged within this is refused{unknown}; a refused or expired one is issued again after
    /// the gap; a member's buff cast and consumable use are tried this often.
    constexpr uint32 ORDER_ACK_MS = 2000;
    constexpr uint32 ORDER_REISSUE_MS = 1500;
    constexpr uint32 BUFF_TRY_MS = 1500;
    constexpr uint32 CONSUME_TRY_MS = 5000;
    constexpr uint32 TOP_UP_TRY_MS = 1000;
    /// A drink or a meal used and not sat down to within this is missed.
    constexpr uint32 SIT_MS = 3000;
    /// A closed record stays this long.
    constexpr uint32 KEEP_MS = 60000;

    enum KeystonePhase : uint8
    {
        KEYSTONE_NONE      = 0,     // not decided yet
        KEYSTONE_GATHER    = 1,     // the puller and the holder walk to the Font of Power, the party follows and prepares
        KEYSTONE_READY     = 2,     // the leader's ready check runs
        KEYSTONE_COUNTDOWN = 3,     // the leader's countdown runs; the holder inserts at its end
        KEYSTONE_INSERTED  = 4,     // the challenge mode's own countdown runs
        KEYSTONE_DONE      = 5,     // the challenge mode's timer runs
        KEYSTONE_SKIPPED   = 6      // no keystone start in this run
    };
    char const* const PhaseNames[] = { "none", "gather", "ready_check", "countdown", "inserted", "done", "skipped" };

    using BotRaidBuffs::Castable;
    using BotRaidBuffs::RaidBuff;
    constexpr auto const& RAID_BUFFS = BotRaidBuffs::ALL;

    BotEvent KeyRow(Player const* actor, Run const& run)
    {
        BotEvent ev("Group", "run", "keystone");
        ev.Bot(actor).By("   ");
        GroupJoinKey(ev, run.Group, run.InstanceId);
        return ev;
    }

    bool IsBot(Player* member)
    {
        return member && !BotIds::IsRealPlayer(member);
    }

    /// The members of \a group on \a map (in the world), alive or not.
    std::vector<Player*> MembersOn(Group* group, Map const* map)
    {
        std::vector<Player*> out;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == map)
                out.push_back(member);
        return out;
    }

    /// \a member's keystone preparation stage (`BotDungeonPrepRules::KeystonePrepStage`), what it lacks in \a detail.
    KeystonePrep MemberKeystonePrep(Castable const& castable, Player* member, std::string& detail)
    {
        std::string buffs;
        uint32 const buffsMissing = BotRaidBuffs::Missing(castable, member, buffs);
        std::string consumables;
        uint32 const consumablesMissing = IsBot(member) ? BotConsumables::PrePullBuffsMissing(member, consumables) : 0;
        bool const eating = BotConsumables::EatingBeforeTick(member);
        float const mana = member->GetMaxPower(POWER_MANA) > 0 ? member->GetPowerPct(POWER_MANA) : 100.0f;
        KeystonePrep const stage = BotDungeonPrepRules::KeystonePrepStage(buffsMissing, consumablesMissing, eating,
            member->GetHealthPct(), mana);
        switch (stage)
        {
            case KeystonePrep::Buffs:
                detail = member->GetName() + " lacks " + buffs;
                break;
            case KeystonePrep::Consumables:
                detail = member->GetName() + (eating ? std::string(" eating") : std::string()) + (consumables.empty() ? std::string() : " lacks " + consumables);
                break;
            case KeystonePrep::Resources:
                detail = Trinity::StringFormat("{} {:.0f}% health {:.0f}% mana", member->GetName(), member->GetHealthPct(), mana);
                break;
            default:
                break;
        }
        return stage;
    }

    /// The party's keystone orders of one run: the open ones by member and step, issued, settled and swept here.
    class Lane
    {
    public:
        Lane(BotInstanceController& controller, Map const* map, Run const& run, uint32 now)
            : _board(controller.OrderBoard()), _map(map), _party(run.Group), _now(now) { }

        /// The open order of \a bot for \a step (and \a spell, 0: any), or null.
        Order* Open(ObjectGuid bot, KeystoneStep step, uint32 spell = 0)
        {
            for (Order const& order : std::as_const(_board).Of(OrderKind::Keystone))
                if (order.Party == _party && order.Bot == bot && order.Key.Step == step && (!spell || order.Spell == spell)
                    && BotOrder::IsOpen(order.State))
                    return _board.Find(order.Id);
            return nullptr;
        }
        /// The open order of any member for \a step (and \a spell), or null.
        Order* OpenAny(KeystoneStep step, uint32 spell = 0)
        {
            for (Order const& order : std::as_const(_board).Of(OrderKind::Keystone))
                if (order.Party == _party && order.Key.Step == step && (!spell || order.Spell == spell) && BotOrder::IsOpen(order.State))
                    return _board.Find(order.Id);
            return nullptr;
        }
        /// \a bot failed an order for \a step and \a spell within the re-issue gap (it is not asked again yet), or within
        /// \a sinceMs for a buff (another caster is asked first).
        bool FailedRecently(ObjectGuid bot, KeystoneStep step, uint32 spell, uint32 withinMs)
        {
            for (Order const& order : std::as_const(_board).Of(OrderKind::Keystone))
                if (order.Party == _party && order.Bot == bot && order.Key.Step == step && order.Spell == spell
                    && BotOrder::IsFailed(order.State) && BotOrder::Diff(_now, order.StateMs) < int64(withinMs))
                    return true;
            return false;
        }

        /// Issues \a bot's order for \a step; \a fill sets the step's own fields before the issue is recorded.
        template <typename Fill>
        Order& Issue(Player* bot, KeystoneStep step, uint32 spell, std::string detail, Fill&& fill)
        {
            Order order;
            order.Kind = OrderKind::Keystone;
            order.Bot = bot->GetGUID();
            order.BotName = bot->GetName();
            order.Party = _party;
            order.Spell = spell;
            order.Key.Step = step;
            order.Key.Detail = std::move(detail);
            fill(order);
            return _board.Issue(std::move(order), _now);
        }
        Order& Issue(Player* bot, KeystoneStep step, uint32 spell, std::string detail)
        {
            return Issue(bot, step, spell, std::move(detail), [](Order&) { });
        }

        void Set(Order& order, OrderState state, Reason why) { _board.SetState(order, state, why, _now); }

        /// Every open order of the party: cancelled with \a why (the phase moved on, the start was skipped).
        void CancelAll(Reason why, bool keepWalks = false)
        {
            std::vector<uint64> ids;
            for (Order const& order : std::as_const(_board).Of(OrderKind::Keystone))
                if (order.Party == _party && BotOrder::IsOpen(order.State) && !(keepWalks && order.Key.Step == KeystoneStep::Walk))
                    ids.push_back(order.Id);
            for (uint64 const id : ids)
                if (Order* const order = _board.Find(id))
                    Set(*order, OrderState::Cancelled, why);
        }

        /// Issued orders not acknowledged in time are refused{unknown}.
        void Sweep()
        {
            std::vector<uint64> ids;
            for (Order const& order : std::as_const(_board).Of(OrderKind::Keystone))
                if (order.Party == _party && order.State == OrderState::Issued && BotOrder::Diff(_now, order.IssuedMs) > int64(ORDER_ACK_MS))
                    ids.push_back(order.Id);
            for (uint64 const id : ids)
                if (Order* const order = _board.Find(id))
                    Set(*order, OrderState::Refused, Reason::Unknown);
        }

        std::vector<uint64> OpenIds(KeystoneStep step)
        {
            std::vector<uint64> ids;
            for (Order const& order : std::as_const(_board).Of(OrderKind::Keystone))
                if (order.Party == _party && order.Key.Step == step && BotOrder::IsOpen(order.State))
                    ids.push_back(order.Id);
            return ids;
        }

        Order* Find(uint64 id) { return _board.Find(id); }
        void Emit() { BotOrder::EmitChanges(_board, _map); }

    private:
        BotOrder::Board& _board;
        Map const* _map;
        ObjectGuid _party;
        uint32 _now;
    };

    /// The open keystone order of \a bot for \a step on \a controller's board, or null.
    Order* OpenOf(BotInstanceController& controller, ObjectGuid bot, KeystoneStep step)
    {
        for (Order const& order : std::as_const(controller.OrderBoard()).Of(OrderKind::Keystone))
            if (order.Bot == bot && order.Key.Step == step && BotOrder::IsOpen(order.State))
                return controller.OrderBoard().Find(order.Id);
        return nullptr;
    }

    /// The newest walk order of \a bot that was not cancelled or refused (open or landed: the walker stands by the Font).
    Order* WalkOf(BotInstanceController& controller, ObjectGuid bot)
    {
        Order const* found = nullptr;
        for (Order const& order : std::as_const(controller.OrderBoard()).Of(OrderKind::Keystone))
            if (order.Bot == bot && order.Key.Step == KeystoneStep::Walk
                && (BotOrder::IsOpen(order.State) || order.State == OrderState::Landed))
                found = &order;
        return found ? controller.OrderBoard().Find(found->Id) : nullptr;
    }
}

bool BotKeystoneOrders::HoldsConsumables(Run const& run, Map const* map)
{
    if (!map || map->GetId() != run.MapId || map->GetDifficultyID() != DIFFICULTY_MYTHIC || run.Pulls || run.Wipe || run.Ending)
        return false;
    if (run.Keystone.KeyPhase == KEYSTONE_NONE)
        return true;
    return run.Keystone.KeyPhase == KEYSTONE_GATHER && !run.Keystone.KeyPrepGaveUp;
}

bool BotKeystoneOrders::Starting(Run const& run)
{
    return run.Keystone.KeyPhase >= KEYSTONE_GATHER && run.Keystone.KeyPhase <= KEYSTONE_INSERTED;
}

void BotKeystoneOrders::Plan(BotInstanceController& controller, InstanceMap* map)
{
    uint32 const now = getMSTime();
    // The parties whose start is under way keep their walkers' landed walk orders: the walker stands by the Font on them.
    std::set<ObjectGuid> starting;
    for (ObjectGuid const& groupGuid : controller.RunGroups())
    {
        Run* const runPtr = controller.FindRun(groupGuid);
        if (!runPtr)
            continue;
        Run& run = *runPtr;
        if (Starting(run))
            starting.insert(run.Group);
        Lane lane(controller, map, run, now);
        lane.Sweep();

        if (run.Keystone.KeyPhase == KEYSTONE_DONE || run.Keystone.KeyPhase == KEYSTONE_SKIPPED || run.Entry || run.Ending
            || map->GetId() != run.MapId)
        {
            lane.CancelAll(Reason::WindowClosed);
            lane.Emit();
            continue;
        }
        Group* const group = sGroupMgr->GetGroupByGUID(run.Group);
        if (!group)
            continue;
        std::vector<Player*> const members = MembersOn(group, map);
        if (members.empty())
            continue;

        // The member the party's decisions are written as: the group leader on the map, else the puller, else any member.
        Player* const leader = ObjectAccessor::GetPlayer(map, group->GetLeaderGUID());
        Player* const tank = ObjectAccessor::GetPlayer(map, run.Tank);
        Player* const driver = leader ? leader : tank;
        Player* const voice = driver ? driver : members.front();

        auto const skip = [&](char const* why, std::string const& detail)
        {
            run.Keystone.KeyPhase = KEYSTONE_SKIPPED;
            KeyRow(voice, run).Str("result", "skipped").Str("why", why).Str("detail", detail).Emit();
            TC_LOG_INFO("bots", "Bot '{}' keystone: no keystone start in this run ({}): {}", voice->GetName(), why, detail);
            lane.CancelAll(Reason::WindowClosed);
        };

        // The keystone is in: the challenge mode's own countdown holds the party at the start, and the run goes on once
        // its timer runs.
        if (ChallengeModeRun const* const challenge = map->GetChallengeModeRun())
        {
            for (uint64 const id : lane.OpenIds(KeystoneStep::Insert))
                if (Order* const order = lane.Find(id))
                    lane.Set(*order, OrderState::Landed, Reason::None);
            lane.CancelAll(Reason::WindowClosed);
            if (challenge->GetState() == ChallengeModeRunState::Countdown)
            {
                if (run.Keystone.KeyPhase != KEYSTONE_INSERTED)
                {
                    run.Keystone.KeyPhase = KEYSTONE_INSERTED;
                    run.Keystone.KeyPhaseMs = now ? now : 1;
                }
                sBotDungeonMgr->KeepGuideClocks(run, now);
                lane.Emit();
                continue;
            }

            run.Keystone.KeyPhase = KEYSTONE_DONE;
            KeystoneAffixes const& affixes = challenge->GetAffixes();
            std::string const affixText = Trinity::StringFormat("{} {} {} {}", affixes[0], affixes[1], affixes[2], affixes[3]);
            Player const* const holder = ObjectAccessor::GetPlayer(map, challenge->GetKeystoneOwner());
            KeyRow(voice, run).Str("result", "running")
                .UInt("challenge_mode", challenge->GetChallengeMode()->ID).UInt("level", challenge->GetLevel()).Str("affixes", affixText)
                .UInt("elapsed_ms", challenge->GetElapsedMs()).UInt("limit_s", challenge->GetTimeLimitMs() / IN_MILLISECONDS)
                .UInt("difficulty", uint32(map->GetDifficultyID())).Str("holder", holder ? holder->GetName() : challenge->GetKeystoneOwner().ToString())
                .Real("seconds", run.Keystone.KeyPhaseMs ? getMSTimeDiff(run.Keystone.KeyPhaseMs, now) / 1000.0 : 0.0).Emit();
            TC_LOG_INFO("bots", "Bot '{}' keystone: challenge mode {} +{} running (affixes {}), elapsed {} ms of {} s, difficulty {}; the run goes on to its first pull",
                voice->GetName(), challenge->GetChallengeMode()->ID, challenge->GetLevel(), affixText, challenge->GetElapsedMs(),
                challenge->GetTimeLimitMs() / IN_MILLISECONDS, uint32(map->GetDifficultyID()));
            lane.Emit();
            continue;
        }

        // An insert the Font refused: the challenge mode did not start.
        for (uint64 const id : lane.OpenIds(KeystoneStep::Insert))
            if (Order* const order = lane.Find(id); order && order->State == OrderState::Fired)
            {
                lane.Set(*order, OrderState::Missed, Reason::NoOutcome);
                skip("refused", "the Font of Power refused the keystone (the server.mythicplus line gives the reason)");
            }
        if (run.Keystone.KeyPhase == KEYSTONE_SKIPPED)
        {
            lane.Emit();
            continue;
        }

        if (run.Keystone.KeyPhase == KEYSTONE_INSERTED)
        {
            skip("challenge_gone", "the instance holds no keystone run after the insert");
            lane.Emit();
            continue;
        }

        if (map->GetDifficultyID() != DIFFICULTY_MYTHIC)
        {
            run.Keystone.KeyPhase = KEYSTONE_SKIPPED;
            continue;
        }

        if (run.Pulls || run.Wipe)
        {
            skip("pulled", Trinity::StringFormat("pulls {}, wipe {}", run.Pulls, run.Wipe ? 1 : 0));
            lane.Emit();
            continue;
        }

        if (run.Keystone.KeyPhase == KEYSTONE_NONE)
        {
            // The holder: the member whose keystone is for this dungeon, the highest level when several are.
            Player* holder = nullptr;
            uint32 holderLevel = 0;
            uint32 holderChallengeMode = 0;
            std::string keys;
            for (Player* const member : members)
            {
                Item const* const keystone = member->GetItemByEntry(MYTHIC_KEYSTONE_ITEM_ID);
                if (!keystone)
                    continue;
                uint32 const challengeModeId = keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_MAP_CHALLENGE_MODE_ID);
                uint32 const level = keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_LEVEL);
                keys += Trinity::StringFormat("{}{} {} +{}", keys.empty() ? "" : "; ", member->GetName(), challengeModeId, level);
                MapChallengeModeEntry const* const challengeMode = sMapChallengeModeStore.LookupEntry(challengeModeId);
                if (!challengeMode || uint32(challengeMode->MapID) != map->GetId() || level < 2 || level <= holderLevel)
                    continue;
                holder = member;
                holderLevel = level;
                holderChallengeMode = challengeModeId;
            }
            if (!holder)
            {
                skip("no_keystone", keys.empty() ? std::string("no member holds a Mythic Keystone") : "keystones: " + keys);
                lane.Emit();
                continue;
            }

            GameObject* const font = voice->FindNearestGameObjectOfType(GAMEOBJECT_TYPE_KEYSTONE_RECEPTACLE, KEYSTONE_FONT_SEARCH_YD);
            if (!font)
            {
                skip("no_font", Trinity::StringFormat("no Font of Power (gameobject type {}) within {:.0f} yd of {:.1f} {:.1f} {:.1f}",
                    uint32(GAMEOBJECT_TYPE_KEYSTONE_RECEPTACLE), KEYSTONE_FONT_SEARCH_YD, voice->GetPositionX(), voice->GetPositionY(), voice->GetPositionZ()));
                lane.Emit();
                continue;
            }

            run.Keystone.KeyPhase = KEYSTONE_GATHER;
            run.Keystone.KeyHolder = holder->GetGUID();
            run.Keystone.KeyFont = font->GetGUID();
            run.Keystone.KeyChallengeMode = holderChallengeMode;
            run.Keystone.KeyLevel = holderLevel;
            run.Keystone.KeyPhaseMs = now ? now : 1;
            run.Keystone.KeyReady.clear();
            run.Keystone.KeyAnswered.clear();
            run.Keystone.KeyDrinkSinceMs = 0;
            run.Keystone.KeyPrepStage = uint8(KeystonePrep::Buffs);
            run.Keystone.KeyPrepSinceMs = 0;
            run.Keystone.KeyPrepStageMs = 0;
            run.Keystone.KeyPrepGaveUp = false;
            KeyRow(voice, run).Str("result", "holder").Str("holder", holder->GetName())
                .UInt("challenge_mode", holderChallengeMode).UInt("level", holderLevel).UInt("font", font->GetEntry())
                .Str("font_guid", font->GetGUID().ToString()).Real("font_yd", voice->GetExactDist2d(font)).Str("keys", keys).Emit();
            TC_LOG_INFO("bots", "Bot '{}' keystone: holder '{}' with keystone {} +{} (keys: {}); Font of Power {} at {:.1f} {:.1f} {:.1f}, {:.1f} yd away",
                voice->GetName(), holder->GetName(), holderChallengeMode, holderLevel, keys, font->GetEntry(), font->GetPositionX(),
                font->GetPositionY(), font->GetPositionZ(), voice->GetExactDist2d(font));
            if (MapChallengeModeEntry const* const challengeMode = sMapChallengeModeStore.LookupEntry(holderChallengeMode))
                controller.NoteAnnouncement(run.Group, "Key", Trinity::StringFormat("{} has the key: {} +{}", holder->GetName(),
                    challengeMode->Name[DEFAULT_LOCALE], holderLevel), 2, false);
        }

        // The gathered party's preparation has its own bound on top of the phase's.
        uint32 const phaseBoundMs = KEYSTONE_PHASE_MS
            + (run.Keystone.KeyPhase == KEYSTONE_GATHER && run.Keystone.KeyPrepSinceMs ? KEYSTONE_PREP_MS : 0);
        if (getMSTimeDiff(run.Keystone.KeyPhaseMs, now) >= phaseBoundMs)
        {
            skip("timeout", Trinity::StringFormat("phase {} took {} s", PhaseNames[run.Keystone.KeyPhase], phaseBoundMs / IN_MILLISECONDS));
            lane.Emit();
            continue;
        }

        Player* const holder = ObjectAccessor::GetPlayer(map, run.Keystone.KeyHolder);
        GameObject* const font = map->GetGameObject(run.Keystone.KeyFont);
        if (!holder || holder->GetMap() != map || !font)
        {
            skip("holder_gone", !font ? std::string("the Font of Power is gone") : std::string("the holder left the instance"));
            lane.Emit();
            continue;
        }

        sBotDungeonMgr->KeepGuideClocks(run, now);

        // The puller and the holder walk to the Font and stand by it; the rest of the party follows the puller.
        for (Player* const walker : { holder, tank })
        {
            if (!walker || !walker->IsAlive() || !IsBot(walker) || WalkOf(controller, walker->GetGUID())
                || lane.FailedRecently(walker->GetGUID(), KeystoneStep::Walk, 0, ORDER_REISSUE_MS))
                continue;
            float const want = walker == holder ? KEYSTONE_HOLDER_YD : KEYSTONE_PULLER_YD;
            float const angle = font->GetAbsoluteAngle(walker);
            lane.Issue(walker, KeystoneStep::Walk, 0, walker == holder ? "holder" : "puller", [&](Order& order)
            {
                order.Target = font->GetGUID();
                order.TargetEntry = font->GetEntry();
                order.Key.X = font->GetPositionX() + want * std::cos(angle);
                order.Key.Y = font->GetPositionY() + want * std::sin(angle);
                order.Key.Z = font->GetPositionZ();
                order.Key.ReachYd = want;
            });
        }
        // A walker within reach of the Font has arrived; it stands there until the keystone is in.
        for (uint64 const id : lane.OpenIds(KeystoneStep::Walk))
            if (Order* const order = lane.Find(id); order && order->State != OrderState::Issued)
                if (Player* const walker = ObjectAccessor::GetPlayer(map, order->Bot);
                    walker && walker->GetExactDist2d(font) <= order->Key.ReachYd + 1.0f)
                    lane.Set(*order, OrderState::Landed, Reason::None);

        Castable const castable = BotRaidBuffs::CastableBy(group, map);

        // The answers to the ready check: each fired answer is recorded and its order landed.
        for (uint64 const id : lane.OpenIds(KeystoneStep::Answer))
        {
            Order* const order = lane.Find(id);
            if (!order || order->State != OrderState::Fired)
                continue;
            run.Keystone.KeyAnswered.insert(order->Bot);
            if (order->Key.Ready)
                run.Keystone.KeyReady.insert(order->Bot);
            if (Player* const member = ObjectAccessor::GetPlayer(map, order->Bot))
                KeyRow(member, run).Str("result", order->Key.Ready ? "ready" : "not_ready").Str("lacking", order->Key.Detail)
                    .Real("font_yd", member->GetExactDist2d(font)).Emit();
            lane.Set(*order, OrderState::Landed, Reason::None);
        }

        if (run.Keystone.KeyPhase == KEYSTONE_GATHER)
        {
            std::string waiting;
            for (Player* const member : members)
            {
                if (!member->IsAlive())
                    continue;
                if (member->IsInCombat())
                    waiting = member->GetName() + " in combat";
                else if (member->GetExactDist2d(font) > KEYSTONE_GATHER_YD)
                    waiting = Trinity::StringFormat("{} {:.1f} yd from the Font", member->GetName(), member->GetExactDist2d(font));
                if (!waiting.empty())
                    break;
            }
            if (waiting.empty() && !holder->GetGameObjectIfCanInteractWith(font->GetGUID(), GAMEOBJECT_TYPE_KEYSTONE_RECEPTACLE))
                waiting = Trinity::StringFormat("{} cannot use the Font yet ({:.1f} yd)", holder->GetName(), holder->GetExactDist2d(font));

            // A player party is ready before the keystone goes in: the party buffs first, then each member's carried
            // consumables (a dish eaten to its Well Fed tick), then full health and mana. The party's stage is its lowest
            // member's; each change is a row, and each stage orders the members' part of it.
            if (waiting.empty() && !run.Keystone.KeyPrepGaveUp)
            {
                if (!run.Keystone.KeyPrepSinceMs)
                {
                    run.Keystone.KeyPrepSinceMs = now ? now : 1;
                    run.Keystone.KeyPrepStageMs = run.Keystone.KeyPrepSinceMs;
                    run.Keystone.KeyPrepStage = uint8(KeystonePrep::Buffs);
                    KeyRow(voice, run).Str("result", "prep").Str("stage", "buffs")
                        .Real("seconds", getMSTimeDiff(run.Keystone.KeyPhaseMs, now) / 1000.0).Emit();
                }
                KeystonePrep party = KeystonePrep::Ready;
                std::string lacking;
                for (Player* const member : members)
                {
                    if (!member->IsAlive())
                        continue;
                    std::string detail;
                    KeystonePrep const stage = MemberKeystonePrep(castable, member, detail);
                    if (stage == KeystonePrep::Ready)
                        continue;
                    if (stage < party)
                    {
                        party = stage;
                        lacking.clear();
                    }
                    if (stage == party)
                        lacking += (lacking.empty() ? "" : "; ") + detail;
                }
                if (uint8(party) != run.Keystone.KeyPrepStage)
                {
                    KeyRow(voice, run).Str("result", "prep")
                        .Str("stage", BotDungeonPrepRules::KeystonePrepName(party))
                        .Str("from", BotDungeonPrepRules::KeystonePrepName(KeystonePrep(run.Keystone.KeyPrepStage)))
                        .Real("stage_seconds", getMSTimeDiff(run.Keystone.KeyPrepStageMs, now) / 1000.0)
                        .Real("seconds", getMSTimeDiff(run.Keystone.KeyPrepSinceMs, now) / 1000.0).Str("lacking", lacking).Emit();
                    TC_LOG_INFO("bots", "Bot '{}' keystone: party preparation {} -> {} after {:.1f} s{}", voice->GetName(),
                        BotDungeonPrepRules::KeystonePrepName(KeystonePrep(run.Keystone.KeyPrepStage)), BotDungeonPrepRules::KeystonePrepName(party),
                        getMSTimeDiff(run.Keystone.KeyPrepSinceMs, now) / 1000.0, lacking.empty() ? std::string() : " (" + lacking + ")");
                    run.Keystone.KeyPrepStage = uint8(party);
                    run.Keystone.KeyPrepStageMs = now ? now : 1;
                }
                if (party != KeystonePrep::Ready)
                {
                    if (getMSTimeDiff(run.Keystone.KeyPrepSinceMs, now) >= KEYSTONE_PREP_MS)
                    {
                        run.Keystone.KeyPrepGaveUp = true;
                        KeyRow(voice, run).Str("result", "prep_gave_up")
                            .Str("stage", BotDungeonPrepRules::KeystonePrepName(party)).Str("lacking", lacking)
                            .UInt("seconds", KEYSTONE_PREP_MS / IN_MILLISECONDS).Emit();
                    }
                    else
                        waiting = Trinity::StringFormat("{}: {}", BotDungeonPrepRules::KeystonePrepName(party), lacking);
                }

                // The members' part of the stage: who casts which party buff, who uses its consumables, who drinks or eats.
                if (!run.Keystone.KeyPrepGaveUp)
                {
                    for (std::size_t i = 0; i < std::size(RAID_BUFFS); ++i)
                    {
                        RaidBuff const& buff = RAID_BUFFS[i];
                        Order* const open = lane.OpenAny(KeystoneStep::Buff, buff.Cast);
                        std::string without;
                        for (Player* const member : members)
                            if (member->IsAlive() && castable[i] && !member->HasAura(buff.Aura))
                                without += (without.empty() ? "" : ", ") + member->GetName();
                        if (without.empty())
                        {
                            if (open)
                                lane.Set(*open, open->State == OrderState::Issued ? OrderState::Cancelled : OrderState::Landed,
                                    open->State == OrderState::Issued ? Reason::NeedGone : Reason::None);
                            continue;
                        }
                        if (open)
                            continue;
                        // The caster: a living bot that knows the buff and did not just fail it.
                        Player* caster = nullptr;
                        for (Player* const member : members)
                            if (member->IsAlive() && IsBot(member) && member->HasSpell(buff.Cast)
                                && !lane.FailedRecently(member->GetGUID(), KeystoneStep::Buff, buff.Cast, BUFF_TRY_MS * 4))
                            {
                                caster = member;
                                break;
                            }
                        if (caster)
                            lane.Issue(caster, KeystoneStep::Buff, buff.Cast, "for " + without);
                    }

                    bool const consumablesOpen = BotDungeonPrepRules::KeystoneConsumablesOpen(KeystonePrep(run.Keystone.KeyPrepStage));
                    bool const resourcesOpen = run.Keystone.KeyPrepStage >= uint8(KeystonePrep::Resources);
                    for (Player* const member : members)
                    {
                        if (!member->IsAlive() || !IsBot(member))
                            continue;
                        ObjectGuid const guid = member->GetGUID();

                        std::string consumables;
                        bool const fed = BotConsumables::PrePullBuffsMissing(member, consumables) == 0 && !BotConsumables::EatingBeforeTick(member);
                        if (Order* const open = lane.Open(guid, KeystoneStep::Consume))
                        {
                            if (fed)
                                lane.Set(*open, open->State == OrderState::Issued ? OrderState::Cancelled : OrderState::Landed,
                                    open->State == OrderState::Issued ? Reason::NeedGone : Reason::None);
                        }
                        else if (consumablesOpen && !fed && !consumables.empty()
                            && !lane.FailedRecently(guid, KeystoneStep::Consume, 0, ORDER_REISSUE_MS))
                            lane.Issue(member, KeystoneStep::Consume, 0, "lacks " + consumables);

                        float const mana = member->GetMaxPower(POWER_MANA) > 0 ? member->GetPowerPct(POWER_MANA) : 100.0f;
                        BotDungeonPrepRules::KeystoneTopUp const topUp = BotDungeonPrepRules::KeystoneTopUpOf(
                            member->GetMaxPower(POWER_MANA) > 0, mana, sBotQuestMgr->IsDrinking(member),
                            BotConsumables::Count(member, BotConsumables::Category::Drink), member->GetHealthPct(),
                            sBotQuestMgr->IsEating(member), BotConsumables::Count(member, BotConsumables::Category::Food));
                        for (KeystoneStep const step : { KeystoneStep::Drink, KeystoneStep::Eat })
                        {
                            bool const wanted = resourcesOpen && ((step == KeystoneStep::Drink && topUp == BotDungeonPrepRules::KeystoneTopUp::Drink)
                                || (step == KeystoneStep::Eat && topUp == BotDungeonPrepRules::KeystoneTopUp::Eat));
                            Order* const open = lane.Open(guid, step);
                            // Sitting down to it is the order's outcome: the next need is read afresh.
                            bool const sitting = step == KeystoneStep::Drink ? sBotQuestMgr->IsDrinking(member) : sBotQuestMgr->IsEating(member);
                            if (open && open->State != OrderState::Issued && (sitting || !wanted))
                                lane.Set(*open, sitting ? OrderState::Landed : OrderState::Cancelled, sitting ? Reason::None : Reason::NeedGone);
                            else if (open && open->State == OrderState::Fired && BotOrder::Diff(now, open->StateMs) > int64(SIT_MS))
                                lane.Set(*open, OrderState::Missed, Reason::NoOutcome);
                            else if (!open && wanted && !lane.FailedRecently(guid, step, 0, ORDER_REISSUE_MS))
                                lane.Issue(member, step, 0, Trinity::StringFormat("{:.0f}% health {:.0f}% mana", member->GetHealthPct(), mana));
                        }
                    }
                }
            }

            // A player party fills its healer's mana before the timer starts: a healer that is drinking, or that is
            // below its ready line with a drink to drink, is waited for (bounded) once the party stands at the Font.
            if (waiting.empty())
            {
                std::string drinking;
                for (Player* const member : members)
                {
                    if (!member->IsAlive() || !IsBot(member) || !sBotRotationMgr->IsPartyHealer(member) || member->GetMaxPower(POWER_MANA) <= 0)
                        continue;
                    bool const drinkingNow = sBotQuestMgr->IsDrinking(member);
                    bool const sipping = drinkingNow && member->GetPowerPct(POWER_MANA) < 100.0f;
                    if (BotDungeonPrepRules::KeystoneWaitsForDrink(drinkingNow, member->GetPowerPct(POWER_MANA), member->GetHealthPct(),
                        sBotRotationMgr->IsReadyForCombat(member), BotConsumables::Count(member, BotConsumables::Category::Drink)))
                        drinking += Trinity::StringFormat("{}{} {} ({:.0f}% mana)", drinking.empty() ? "" : ", ", member->GetName(),
                            sipping ? "drinking" : "to drink", member->GetPowerPct(POWER_MANA));
                }
                if (drinking.empty())
                {
                    // 1 marks a wait already given up: it is not started again.
                    if (run.Keystone.KeyDrinkSinceMs > 1u)
                    {
                        KeyRow(voice, run).Str("result", "drunk")
                            .Real("seconds", getMSTimeDiff(run.Keystone.KeyDrinkSinceMs, now) / 1000.0).Emit();
                        run.Keystone.KeyDrinkSinceMs = 1u;
                    }
                }
                else
                {
                    if (!run.Keystone.KeyDrinkSinceMs)
                    {
                        run.Keystone.KeyDrinkSinceMs = now > 1u ? now : 2u;
                        KeyRow(voice, run).Str("result", "drink").Str("healers", drinking).Emit();
                        controller.NoteAnnouncement(run.Group, "Key", "Drinking before the key", 2, false);
                    }
                    if (run.Keystone.KeyDrinkSinceMs > 1u && getMSTimeDiff(run.Keystone.KeyDrinkSinceMs, now) < KEYSTONE_DRINK_MS)
                        waiting = "drinking: " + drinking;
                    else if (run.Keystone.KeyDrinkSinceMs > 1u)
                    {
                        KeyRow(voice, run).Str("result", "drink_gave_up")
                            .UInt("seconds", KEYSTONE_DRINK_MS / IN_MILLISECONDS).Str("healers", drinking).Emit();
                        run.Keystone.KeyDrinkSinceMs = 1u;
                    }
                }
            }

            // A staged party's key goes in once the stage has placed every party and the client has its camera.
            if (waiting.empty() && sBotStageMgr->HoldsKeys())
                waiting = "the stage to place the other parties or the client to take the camera";

            // The leader's ready check: ordered once the party is gathered and prepared; started when its order fired.
            for (uint64 const id : lane.OpenIds(KeystoneStep::ReadyCheck))
            {
                Order* const order = lane.Find(id);
                if (!order || order->State != OrderState::Fired)
                    continue;
                if (!group->IsReadyCheckStarted())
                {
                    lane.Set(*order, OrderState::Missed, Reason::NoOutcome);
                    continue;
                }
                lane.Set(*order, OrderState::Landed, Reason::None);
                run.Keystone.KeyReady.insert(order->Bot);  // the starter is checked ready by the ready check itself
                run.Keystone.KeyPhase = KEYSTONE_READY;
                run.Keystone.KeyPhaseMs = now ? now : 1;
                KeyRow(driver ? driver : voice, run).Str("result", "ready_check").Str("leader", order->BotName).Emit();
                TC_LOG_INFO("bots", "Bot '{}' keystone: the party is gathered at the Font of Power, ready check started", order->BotName);
            }

            if (run.Keystone.KeyPhase == KEYSTONE_GATHER)
            {
                if (!waiting.empty())
                {
                    if (!run.Keystone.KeyLogMs || getMSTimeDiff(run.Keystone.KeyLogMs, now) >= KEYSTONE_LOG_MS)
                    {
                        run.Keystone.KeyLogMs = now ? now : 1;
                        KeyRow(voice, run).Str("result", "gathering").Str("waiting", waiting)
                            .Real("seconds", getMSTimeDiff(run.Keystone.KeyPhaseMs, now) / 1000.0).Emit();
                    }
                }
                else if (driver && IsBot(driver) && group->IsLeader(driver->GetGUID()))
                {
                    if (!group->IsReadyCheckStarted() && !lane.OpenAny(KeystoneStep::ReadyCheck)
                        && !lane.FailedRecently(driver->GetGUID(), KeystoneStep::ReadyCheck, 0, ORDER_REISSUE_MS))
                        lane.Issue(driver, KeystoneStep::ReadyCheck, 0, "");
                }
                else if (!driver || !group->IsLeader(driver->GetGUID()))
                {
                    // A leader that is not on the map cannot start the ready check: the puller goes on to the countdown.
                    run.Keystone.KeyPhase = KEYSTONE_READY;
                    run.Keystone.KeyPhaseMs = now ? now : 1;
                }
            }
        }
        else if (run.Keystone.KeyPhase == KEYSTONE_READY && group->IsReadyCheckStarted())
        {
            // Each member answers the leader's ready check: ready when it has every party buff the group can give, its
            // carried consumables' buffs and full health and mana (or the preparation's bound ran out).
            for (Player* const member : members)
            {
                ObjectGuid const guid = member->GetGUID();
                if (!IsBot(member) || !member->IsAlive() || member->IsInCombat() || run.Keystone.KeyReady.count(guid)
                    || run.Keystone.KeyAnswered.count(guid) || lane.Open(guid, KeystoneStep::Answer)
                    || lane.FailedRecently(guid, KeystoneStep::Answer, 0, ORDER_REISSUE_MS))
                    continue;
                std::string lacking;
                bool const ready = MemberKeystonePrep(castable, member, lacking) == KeystonePrep::Ready || run.Keystone.KeyPrepGaveUp;
                lane.Issue(member, KeystoneStep::Answer, 0, lacking, [ready](Order& order) { order.Key.Ready = ready; });
            }
        }
        else if (run.Keystone.KeyPhase == KEYSTONE_READY)
        {
            // The ready check ended (every member answered, or its own timer ran out).
            for (uint64 const id : lane.OpenIds(KeystoneStep::Answer))
                if (Order* const order = lane.Find(id))
                    lane.Set(*order, OrderState::Expired, Reason::WindowClosed);

            Order* const countdown = lane.OpenAny(KeystoneStep::Countdown);
            if (countdown && countdown->State == OrderState::Fired)
            {
                lane.Set(*countdown, OrderState::Landed, Reason::None);
                run.Keystone.KeyPhase = KEYSTONE_COUNTDOWN;
                run.Keystone.KeyPhaseMs = now ? now : 1;
                run.Keystone.KeyCountdownEndMs = run.Keystone.KeyPhaseMs + KEYSTONE_COUNTDOWN_S * IN_MILLISECONDS;
                KeyRow(driver ? driver : voice, run).Str("result", "countdown").Str("leader", countdown->BotName)
                    .UInt("countdown_s", KEYSTONE_COUNTDOWN_S).UInt("ready", uint32(run.Keystone.KeyReady.size())).Emit();
                TC_LOG_INFO("bots", "Bot '{}' keystone: all {} members ready, countdown {} s before '{}' inserts the keystone",
                    countdown->BotName, run.Keystone.KeyReady.size(), KEYSTONE_COUNTDOWN_S, holder->GetName());
                controller.NoteAnnouncement(run.Group, "Key", Trinity::StringFormat("Key in {}", KEYSTONE_COUNTDOWN_S), 2, false);
                // The holder inserts the keystone at the countdown's end.
                if (IsBot(holder))
                {
                    uint32 const fireAtMs = run.Keystone.KeyCountdownEndMs;
                    lane.Issue(holder, KeystoneStep::Insert, 0, "", [&](Order& insert)
                    {
                        insert.Target = font->GetGUID();
                        insert.TargetEntry = font->GetEntry();
                        insert.Key.FireAtMs = fireAtMs;
                    });
                }
            }
            else if (!countdown)
            {
                std::string notReady;
                for (Player* const member : members)
                    if (member->IsAlive() && !run.Keystone.KeyReady.count(member->GetGUID()))
                        notReady += (notReady.empty() ? "" : ", ") + member->GetName();
                if (!notReady.empty())
                {
                    if (run.Keystone.KeyRegathers >= KEYSTONE_REGATHERS)
                        skip("not_ready", "the ready check ended without: " + notReady);
                    else
                    {
                        // A member answered not ready: the party prepares again, as players do after a failed ready check.
                        ++run.Keystone.KeyRegathers;
                        run.Keystone.KeyPhase = KEYSTONE_GATHER;
                        run.Keystone.KeyPhaseMs = now ? now : 1;
                        run.Keystone.KeyReady.clear();
                        run.Keystone.KeyAnswered.clear();
                        run.Keystone.KeyPrepSinceMs = 0;
                        lane.CancelAll(Reason::WindowClosed, /*keepWalks=*/true);
                        KeyRow(voice, run).Str("result", "regather").Str("not_ready", notReady)
                            .UInt("regathers", run.Keystone.KeyRegathers).Emit();
                    }
                }
                else if (Player* const counter = driver && IsBot(driver) ? driver : (tank && IsBot(tank) ? tank : nullptr);
                    counter && !lane.FailedRecently(counter->GetGUID(), KeystoneStep::Countdown, 0, ORDER_REISSUE_MS))
                    lane.Issue(counter, KeystoneStep::Countdown, 0, "");
            }
        }

        // The keystone orders of the countdown: the holder's insert falls through to the skip when the holder never acts.
        if (run.Keystone.KeyPhase == KEYSTONE_COUNTDOWN)
            for (uint64 const id : lane.OpenIds(KeystoneStep::Insert))
                if (Order* const order = lane.Find(id); order && order->State == OrderState::Refused)
                    skip("no_keystone", order->BotName + " no longer holds a Mythic Keystone");

        lane.Emit();
    }

    // Closed records of runs long past are dropped.
    controller.OrderBoard().EraseIf([now, &starting](Order const& order)
    {
        return order.Kind == OrderKind::Keystone && !BotOrder::IsOpen(order.State) && BotOrder::Diff(now, order.StateMs) > int64(KEEP_MS)
            && !(order.Key.Step == KeystoneStep::Walk && order.State == OrderState::Landed && starting.count(order.Party));
    });
}

namespace
{
    /// The start's walk during the challenge mode's own countdown, where the way out of the start area is a use link's object:
    /// toward it as far as a player party gets before the timer runs (\a START_WALK_YD from the Font: the start area's edge in
    /// the +24 reference of Den of Nalorakk), and no nearer than START_DOOR_YD to the start door that closes the way. A member
    /// stops START_STOP_YD before that point. True while \a bot walks.
    constexpr float START_WALK_YD = 44.0f;
    constexpr float START_STOP_YD = 3.0f;
    constexpr float START_DOOR_YD = 2.5f;
    constexpr float START_LINK_YD = 90.0f;
    constexpr float START_SPREAD_YD = 1.5f;

    bool StartWalk(Player* bot, Run const& run)
    {
        GameObject* const font = bot->GetMap()->GetGameObject(run.Keystone.KeyFont);
        if (!font || !bot->IsAlive() || bot->IsInCombat())
            return false;
        BotNavLinks::Link const* exit = nullptr;
        std::shared_ptr<BotNavLinks::Links const> const links = BotNavLinks::Of(bot->GetMapId());
        for (BotNavLinks::Link const& link : *links)
            if (link.UseType && font->GetExactDist(link.Ax, link.Ay, link.Az) <= START_LINK_YD
                && (!exit || font->GetExactDist(link.Ax, link.Ay, link.Az) < font->GetExactDist(exit->Ax, exit->Ay, exit->Az)))
                exit = &link;
        if (!exit)
            return false;
        float doorYd = 0.0f;
        bool const door = bot->GetMap()->GetClosedDoorOnSegment(bot->GetPhaseShift(), G3D::Vector3(font->GetPositionX(), font->GetPositionY(), font->GetPositionZ()),
            G3D::Vector3(exit->Ax, exit->Ay, exit->Az), &doorYd) != nullptr;
        float const walkYd = door ? std::min(START_WALK_YD, doorYd - START_DOOR_YD + START_STOP_YD) : START_WALK_YD;
        // Its walk is under way, or it stands at the edge.
        if (bot->GetExactDist2d(font) >= walkYd - START_STOP_YD)
            return false;
        if (bot->isMoving() && bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
            return true;
        BotDungeonPrepRules::Point2 const start{ font->GetPositionX(), font->GetPositionY() };
        BotDungeonPrepRules::Point2 edge;
        if (door)
        {
            // No path leads through the closed door: the member stands on the straight line to the link, before the door.
            float const share = (walkYd - START_STOP_YD + 1.0f) / font->GetExactDist2d(exit->Ax, exit->Ay);
            edge = { start.X + (exit->Ax - start.X) * share, start.Y + (exit->Ay - start.Y) * share };
        }
        else
        {
            PathGenerator path(bot);
            if (!path.CalculatePath(exit->Ax, exit->Ay, exit->Az, false) || path.GetPathType() != PATHFIND_NORMAL)
                return false;
            std::vector<BotDungeonPrepRules::Point2> way;
            for (G3D::Vector3 const& point : path.GetPath())
                way.push_back({ point.x, point.y });
            edge = BotDungeonPrepRules::EdgeOnWay(way, start, START_WALK_YD);
        }
        // The members stand beside each other across the way, not on one point.
        uint32 const place = uint32(bot->GetGUID().GetCounter() % 5);
        float const across = std::atan2(exit->Ay - edge.Y, exit->Ax - edge.X) + float(M_PI) / 2.0f;
        float const side = (float(place) - 2.0f) * START_SPREAD_YD;
        float x = edge.X + std::cos(across) * side, y = edge.Y + std::sin(across) * side, z = bot->GetPositionZ();
        bot->UpdateGroundPositionZ(x, y, z);
        if (BotPullApproachOrders::WalkGuard(bot, x, y, z) || !BotAI::MayMoveBot(bot, MoveOwner::Run, "keystone_start"))
            return false;
        BotSteer::MoveTo(bot, x, y, z, "keystone_start");
        return true;
    }
}

bool BotKeystoneOrders::Execute(BotInstanceController& controller, Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    if (run.Keystone.KeyPhase == KEYSTONE_NONE || run.Keystone.KeyPhase == KEYSTONE_DONE || run.Keystone.KeyPhase == KEYSTONE_SKIPPED)
        return false;
    Map* const map = bot->GetMap();
    ObjectGuid const guid = bot->GetGUID();
    BotOrder::Board& board = controller.OrderBoard();
    bool changed = false;
    auto const set = [&](Order& order, OrderState state, Reason why)
    {
        board.SetState(order, state, why, now);
        changed = true;
    };
    auto const ack = [&](Order& order, Reason refusal)
    {
        if (order.State != OrderState::Issued)
            return order.State == OrderState::Accepted || order.State == OrderState::Fired;
        board.Ack(order.Id, refusal, now);
        changed = true;
        return refusal == Reason::None;
    };

    // The challenge mode's own countdown: every member stands at the start; a rotation may drink its damage potion in it.
    if (run.Keystone.KeyPhase == KEYSTONE_INSERTED)
    {
        if (bot->IsAlive() && !bot->IsInCombat())
            sBotRotationMgr->UsePreStartPotion(bot);
        if (!movementOverridden && StartWalk(bot, run))
            return true;
        sBotDungeonMgr->HoldAnchor(bot, movementOverridden);
        return true;
    }

    bool const idle = bot->IsAlive() && !bot->IsInCombat();
    bool const seated = sBotQuestMgr->IsDrinking(bot) || sBotQuestMgr->IsEating(bot) || BotConsumables::EatingBeforeTick(bot);

    // A party buff: cast while a member lacks it (a seated member is not stood up for it).
    if (Order* const order = OpenOf(controller, guid, KeystoneStep::Buff))
    {
        if (ack(*order, !bot->IsAlive() ? Reason::Dead : !bot->HasSpell(order->Spell) ? Reason::NotKnown : Reason::None)
            && idle && !seated && !bot->IsNonMeleeSpellCast(false)
            && (!order->Key.TryMs || getMSTimeDiff(order->Key.TryMs, now) >= BUFF_TRY_MS))
        {
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(order->Spell, DIFFICULTY_NONE);
            if (info && bot->GetSpellHistory()->IsReady(info) && !bot->GetSpellHistory()->HasGlobalCooldown(info))
            {
                order->Key.TryMs = now ? now : 1;
                ++order->Key.Tries;
                SpellCastResult const result = bot->CastSpell(bot, order->Spell, CastSpellExtraArgs(TRIGGERED_NONE));
                if (result == SPELL_CAST_OK && order->State == OrderState::Accepted)
                    set(*order, OrderState::Fired, Reason::None);
            }
        }
    }

    // The carried consumables: the augment rune, the dish and the flask, one at a time.
    if (Order* const order = OpenOf(controller, guid, KeystoneStep::Consume))
        if (ack(*order, !bot->IsAlive() ? Reason::Dead : Reason::None) && idle
            && (!order->Key.TryMs || getMSTimeDiff(order->Key.TryMs, now) >= CONSUME_TRY_MS))
        {
            order->Key.TryMs = now ? now : 1;
            ++order->Key.Tries;
            if (BotConsumables::UsePrePullConsumables(bot) && order->State == OrderState::Accepted)
                set(*order, OrderState::Fired, Reason::None);
        }

    // A member short of health or mana tops it up from its bags.
    for (KeystoneStep const step : { KeystoneStep::Drink, KeystoneStep::Eat })
    {
        Order* const order = OpenOf(controller, guid, step);
        if (!order)
            continue;
        BotConsumables::Category const category = step == KeystoneStep::Drink ? BotConsumables::Category::Drink : BotConsumables::Category::Food;
        if (!ack(*order, !bot->IsAlive() ? Reason::Dead : !BotConsumables::Count(bot, category) ? Reason::Resource : Reason::None)
            || !idle || !bot->IsStandState() || bot->IsNonMeleeSpellCast(false) || order->State != OrderState::Accepted
            || (order->Key.TryMs && getMSTimeDiff(order->Key.TryMs, now) < TOP_UP_TRY_MS))
            continue;
        uint32 itemEntry = 0;
        uint32 spellId = 0;
        order->Key.TryMs = now ? now : 1;
        ++order->Key.Tries;
        BotConsumables::Use(bot, category, false, itemEntry, spellId);
        if (itemEntry)
            set(*order, OrderState::Fired, Reason::None);
    }

    // The leader starts the ready check, then the countdown.
    if (Order* const order = OpenOf(controller, guid, KeystoneStep::ReadyCheck))
        if (ack(*order, !bot->IsAlive() ? Reason::Dead : Reason::None) && order->State == OrderState::Accepted)
        {
            if (Group* const group = bot->GetGroup(); group && !group->IsReadyCheckStarted())
            {
                WorldPackets::Party::DoReadyCheck readyCheck((WorldPacket(CMSG_DO_READY_CHECK)));
                bot->GetSession()->HandleDoReadyCheckOpcode(readyCheck);
            }
            set(*order, OrderState::Fired, Reason::None);
        }
    if (Order* const order = OpenOf(controller, guid, KeystoneStep::Countdown))
        if (ack(*order, !bot->IsAlive() ? Reason::Dead : Reason::None) && order->State == OrderState::Accepted)
            if (Group* const group = bot->GetGroup())
            {
                // The group countdown a player starts (`/countdown`), as the pre-pull's.
                group->StartCountdown(CountdownTimerType::PlayerCountdown, Seconds(KEYSTONE_COUNTDOWN_S));
                WorldPackets::Misc::StartTimer timer;
                timer.Type = CountdownTimerType::PlayerCountdown;
                timer.TotalTime = Seconds(KEYSTONE_COUNTDOWN_S);
                timer.TimeLeft = Seconds(KEYSTONE_COUNTDOWN_S);
                timer.PlayerGuid = guid;
                group->BroadcastPacket(timer.Write(), false);
                set(*order, OrderState::Fired, Reason::None);
            }

    // The member's answer to the ready check, as the controller read its readiness.
    if (Order* const order = OpenOf(controller, guid, KeystoneStep::Answer))
        if (ack(*order, !bot->IsAlive() ? Reason::Dead : bot->IsInCombat() ? Reason::Busy : Reason::None)
            && order->State == OrderState::Accepted)
        {
            WorldPackets::Party::ReadyCheckResponseClient response((WorldPacket(CMSG_READY_CHECK_RESPONSE)));
            response.IsReady = order->Key.Ready;
            bot->GetSession()->HandleReadyCheckResponseOpcode(response);
            set(*order, OrderState::Fired, Reason::None);
        }

    // The holder inserts the keystone at the countdown's end, through the handler a player's client calls.
    if (Order* const order = OpenOf(controller, guid, KeystoneStep::Insert))
    {
        Item const* const keystone = bot->GetItemByEntry(MYTHIC_KEYSTONE_ITEM_ID);
        GameObject* const font = map ? map->GetGameObject(order->Target) : nullptr;
        if (ack(*order, !keystone ? Reason::Resource : !font ? Reason::TargetGone : Reason::None) && order->State == OrderState::Accepted
            && int32(now - order->Key.FireAtMs) >= 0 && keystone && font)
        {
            WorldPackets::MythicPlus::StartChallengeMode insert((WorldPacket(CMSG_START_CHALLENGE_MODE)));
            insert.Bag = keystone->GetBagSlot();
            insert.Slot = keystone->GetSlot();
            insert.GameObjectGUID = font->GetGUID();
            KeyRow(bot, run).Str("result", "insert").UInt("bag", insert.Bag).Int("slot", insert.Slot)
                .Str("keystone", keystone->GetGUID().ToString()).Str("font_guid", font->GetGUID().ToString()).Real("font_yd", bot->GetExactDist2d(font)).Emit();
            TC_LOG_INFO("bots", "Bot '{}' keystone: inserts keystone {} (bag {} slot {}) into Font of Power {}", bot->GetName(),
                keystone->GetGUID().ToString(), uint32(insert.Bag), insert.Slot, font->GetGUID().ToString());
            // Each member's auras as the keystone goes in, with its health and mana: what the party starts the timer with.
            if (Group* const group = bot->GetGroup())
                for (Player* const member : MembersOn(group, map))
                {
                    std::string auras;
                    for (auto const& [auraId, application] : member->GetAppliedAuras())
                    {
                        SpellInfo const* const info = application->GetBase()->GetSpellInfo();
                        if (info->IsPassive())
                            continue;
                        auras += Trinity::StringFormat("{}{} {}", auras.empty() ? "" : "; ", auraId, info->SpellName->Str[DEFAULT_LOCALE]);
                    }
                    KeyRow(bot, run).Str("result", "member_at_insert").Str("member", member->GetName())
                        .Real("health_pct", member->GetHealthPct()).Real("mana_pct", member->GetMaxPower(POWER_MANA) > 0 ? member->GetPowerPct(POWER_MANA) : 100.0f)
                        .Str("auras", auras).Emit();
                    TC_LOG_INFO("bots", "Bot '{}' keystone: at the insert {:.0f}% health, auras: {}", member->GetName(), member->GetHealthPct(), auras);
                }
            bot->GetSession()->HandleStartChallengeMode(insert);
            set(*order, OrderState::Fired, Reason::None);
        }
    }

    // A walker walks to its spot by the Font, then stands there until the keystone is in.
    bool owns = false;
    if (Order* const order = WalkOf(controller, guid))
    {
        GameObject* const font = map ? map->GetGameObject(order->Target) : nullptr;
        if (BotOrder::IsOpen(order->State))
            ack(*order, !bot->IsAlive() ? Reason::Dead : !font ? Reason::TargetGone : Reason::None);
        if (font && bot->IsAlive() && order->State != OrderState::Refused)
        {
            owns = true;
            if (bot->GetExactDist2d(font) > order->Key.ReachYd + 1.0f)
            {
                if (movementOverridden)
                    owns = false;
                else if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE
                    && BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_keystone"))
                {
                    bot->GetMotionMaster()->MovePoint(0, order->Key.X, order->Key.Y, order->Key.Z);
                    if (order->State == OrderState::Accepted)
                        set(*order, OrderState::Fired, Reason::None);
                }
            }
            else
                sBotDungeonMgr->HoldAnchor(bot, movementOverridden);
        }
    }

    if (changed)
        BotOrder::EmitChanges(board, map);
    return owns;
}
