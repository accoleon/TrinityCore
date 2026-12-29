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
/*
 * The open-world hunt of a solo questing bot: which creature of a kill row it goes for, how it gets there, and where it
 * waits. The danger of a pull is BotHuntDanger's; the pull itself is the target layer's (BotTargetHints::HuntTarget).
 */
#include "BotQuestMgr.h"
#include "BotGuideMgr.h"
#include "BotAggroMap.h"
#include "BotAI.h"
#include "BotConfig.h"
#include "BotEventLog.h"
#include "BotHuntDanger.h"
#include "BotLootMgr.h"
#include "BotPerf.h"
#include "BotTravelMgr.h"
#include "Creature.h"
#include "CreatureData.h"
#include "GameObject.h"
#include "Group.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "Timer.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <unordered_set>
#include "BotQuestMgrInternal.h"

using namespace BotQuestDetail;
using Phase = BotHunt::State::Phase;

namespace
{
    constexpr float FOOT_START_YD = 150.0f;     // without a flying mount the row's own trip brings the bot this near first
    constexpr float FULL_WALK_YD = 200.0f;      // a longer navmesh walk is not planned in one path
    constexpr float RUN_YD_SEC = 7.0f;
    constexpr float FLIGHT_FIXED_SEC = 10.0f;   // mounting, the climb and the landing
    constexpr float MELEE_OPEN_YD = 25.0f;
    constexpr float MOVED_OFF_YD = 15.0f;
    constexpr uint32 ACTIVE_CHECK_MS = 3000;
    constexpr float WALK_RECHECK_YD = 80.0f;    // on foot the danger at the creature is looked at again from here on
    constexpr uint32 NOTHING_ALIVE_MS = 30000;  // a sticky row with nothing alive is hunted again after this long
    constexpr uint32 TRAVEL_MAX_MS = 90000;
    constexpr uint32 FLY_RETRY_MS = 1500;
    constexpr uint32 FLY_TRIES = 6;
    constexpr uint32 LEG_REFUSED_TRIES = 2;
    constexpr uint32 LANDING_SKIP_MS = 10000;
    constexpr uint32 CROSS_MAX = 2;             // a walk through more reaches than this waits like a dangerous pull
    constexpr uint32 NO_FLY_MS = 120000;
    constexpr uint32 NO_PULL_MS = 8000;         // the target layer took no pull for this long
    constexpr uint32 RESOLVE_MAX = 5;           // candidates whose way in is planned per choice
    constexpr float PATROL_REST_SEC = 45.0f;
    constexpr uint32 ENTRANCE_KEEP_MS = 120000; // the search plans many flights: its answer is kept this long
    constexpr float ENTRANCE_AT_YD = 10.0f;     // the bot stands at the entrance already

    char const* PhaseName(Phase p)
    {
        switch (p)
        {
            case Phase::Choose: return "choose";
            case Phase::Fly:    return "fly";
            case Phase::Walk:   return "walk";
            case Phase::Engage: return "engage";
            case Phase::Wait:   return "wait";
        }
        return "";
    }

    G3D::Vector3 Vec(WorldObject const* o) { return G3D::Vector3(o->GetPositionX(), o->GetPositionY(), o->GetPositionZ()); }
    uint64 KeyOf(Creature const* c) { return c->GetSpawnId() ? uint64(c->GetSpawnId()) : (uint64(1) << 63) | c->GetGUID().GetCounter(); }

    bool Huntable(Player* bot, Creature* c)
    {
        if (!c || !c->IsAlive() || c->IsInEvadeMode() || !bot->IsValidAttackTarget(c) || !bot->CanSeeOrDetect(c))
            return false;
        if (BotHunt::Joinable(c))
            return true;
        if (c->hasLootRecipient() && !c->isTappedBy(bot))
            return false;
        Unit const* const victim = c->GetVictim();
        return !victim || victim == bot || !victim->GetCharmerOrOwnerPlayerOrPlayerItself();
    }

    /// No spell of the bot's with a recovery time of one to five minutes is on cooldown.
    bool CooldownsReady(Player* bot)
    {
        for (auto const& [id, spell] : bot->GetSpellMap())
        {
            if (spell.state == PLAYERSPELL_REMOVED || spell.disabled || !spell.active)
                continue;
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(id, DIFFICULTY_NONE);
            if (!info || info->IsPassive())
                continue;
            uint32 const recovery = std::max(info->RecoveryTime, info->CategoryRecoveryTime);
            if (recovery >= 60000 && recovery <= 300000 && bot->GetSpellHistory()->HasCooldown(info))
                return false;
        }
        return true;
    }

    template <class S>
    BotEvent HuntEv(char const* type, Player const* bot, S const& state)
    {
        BotEvent ev("Combat", "hunt", type);
        ev.Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Int("step", int64(state.Step));
        return ev;
    }
}

void BotQuestMgr::HuntAgain(State& state, char const* why, uint32 skipMs) const
{
    BotHunt::State& h = state.Hunt;
    if (skipMs && h.Key)
        h.SkipUntilMs[h.Key] = getMSTime() + skipMs;
    h.Target.Clear();
    h.Key = 0;
    h.Now = Phase::Choose;
    h.Why = why;
    h.NextRankMs = 0;
    h.FightMs = 0;
    h.YieldSinceMs = 0;
    h.HasSafe = false;
}

void BotQuestMgr::DropHunt(Player* bot, State& state, char const* why)
{
    BotHunt::State& h = state.Hunt;
    if (!h.Active)
        return;
    if (h.Now == Phase::Fly)
        sBotTravelMgr->ReleaseFlightLeg(bot, why);
    h.Active = false;
    h.NoLeg.clear();
    HuntAgain(state, why);
    BotTargetHints& hints = state.LayerHints;
    hints.Hunt = false;
    hints.HuntTarget.Clear();
    hints.HuntPrey.Clear();
    hints.HasPoint = hints.PointTried = hints.SpawnTried = hints.GrabChecked = false;
    state.Layer.LaneActed = false;
}

bool BotQuestMgr::HuntOwns(Player* bot, State& state, BotGuideStep const* step, uint32 now)
{
    BotHunt::State& h = state.Hunt;
    BotTargetHints const& hints = state.LayerHints;
    auto const no = [&](char const* why) { DropHunt(bot, state, why); return false; };
    if (!sBotConfig->Target.Hunt.Enabled || !step || state.Goal
        || (step->Action != BotGuideAction::Kill && step->Action != BotGuideAction::Mob))
        return no("step");
    if (bot->GetGroup() || bot->GetMap()->Instanceable() || bot->GetVehicleBase() || bot->GetTransport() || step->InVehicle)
        return no("not_solo_outdoors");
    if (state.Trip.Mode && state.Trip.Stranded)
        return no("stranded");
    if (hints.Grinding || hints.HoldPosition || !hints.EntryGuids.empty() || !hints.EventActors.empty() || step->HasScriptedEvent()
        || hints.Entries.empty())
        return no("own_rules");
    if (step->Sticky && StickyKillsGoAlong(*state.Route, state.Step))
        return no("goes_along");
    uint32 const questId = ResolveStepQuest(state, *step);
    if (!questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE || StepOwnObjectiveFull(bot, *step, questId))
        return no("objective_done");

    if (h.Step != hints.Step || h.Map != bot->GetMapId())
    {
        DropHunt(bot, state, "new_step");
        float const rate = h.DamagePerSec;
        h = BotHunt::State();
        h.DamagePerSec = rate;
        h.Step = hints.Step;
        h.Map = bot->GetMapId();
    }
    if (h.Row != state.Step)
    {
        h.Row = state.Step;
        h.ActiveCheckMs = 0;
        h.OffUntilMs = 0;
        if (h.Now != Phase::Engage)
            HuntAgain(state, "row");
    }
    if (h.OffUntilMs && int32(h.OffUntilMs - now) > 0)
        return false;
    bool const waitsForNone = h.Active && h.Now == Phase::Wait && h.NoneAlive;
    if ((h.Active && !waitsForNone) || (h.ActiveCheckMs && getMSTimeDiff(h.ActiveCheckMs, now) < ACTIVE_CHECK_MS))
        return h.Active;
    h.ActiveCheckMs = now;

    // The hunt starts within reach of the row's creatures: from the air anywhere in range, on foot where a walk is short.
    std::vector<uint32> entries;
    StepKillObjectiveEntries(bot, state, *step, entries);
    bool const flies = BotTravelMgr::CanFlyByTravel(bot);
    float range = flies ? sBotConfig->Target.Hunt.RangeYd : std::min(FOOT_START_YD, sBotConfig->Target.Hunt.RangeYd);
    // A running one goes on over the whole area it looks at.
    if (h.Active)
        range = std::max(range, sBotConfig->Target.Hunt.AreaYd);
    bool near = false, friendly = false;
    for (uint32 entry : entries)
    {
        for (BotCreatureSpawnPoint const& p : GetCreatureSpawnPoints(entry))
            near |= p.Map == bot->GetMapId() && bot->GetExactDist(p.X, p.Y, p.Z) <= range;
        if (Creature* const c = bot->FindNearestCreature(entry, range, true))
        {
            near = true;
            friendly |= !bot->IsValidAttackTarget(c) && !c->IsInEvadeMode();
        }
        else
            friendly |= SpellClickIsTheCredit(entry) || IsFriendlyCreditStandIn(bot, entry);
    }
    // A creature the bot may not attack is credited another way: the row's own action knows how.
    if (h.Active && friendly)
        return no("credited_another_way");
    // Revived far away (a graveyard), it has nothing to wait for there: the row's own walk leads back.
    if (h.Active)
        return near ? true : no("too_far");
    if (!near || friendly)
        return false;
    h.Active = true;
    h.Now = Phase::Choose;
    h.Why = "start";
    if (state.Trip.Mode != 0)
    {
        CloseTripEvent(bot, state, "hunt", "the hunt goes to its creatures itself");
        ClearTravelPlan(state);
    }
    state.HasMoveTarget = false;
    return true;
}

bool BotQuestMgr::HuntEntrance(Player* bot, State& state, uint64 key, G3D::Vector3 const& at, uint32 now, G3D::Vector3& out, std::string& why)
{
    G3D::Vector3 const here = Vec(bot);
    BotHunt::State::Entrance& entrance = state.Hunt.Entrances[key];
    if (!entrance.Ms || getMSTimeDiff(entrance.Ms, now) >= ENTRANCE_KEEP_MS || (entrance.Of - at).length() > MOVED_OFF_YD)
    {
        entrance = BotHunt::State::Entrance();
        entrance.Of = at;
        entrance.Ms = std::max<uint32>(now, 1);
        std::string none;
        entrance.Found = sBotTravelMgr->FindFlightGate(bot, at, here, /*wayOut*/ false, entrance.At, none);
        BotGuideStep const& step = state.Route->Steps[state.Step];
        if (float x = 0.0f, y = 0.0f, z = 0.0f; !entrance.Found && step.HasCoordinate() && sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z)
            && (here - G3D::Vector3(x, y, z)).length() > ENTRANCE_AT_YD && sBotTravelMgr->PlanFlightLine(bot, x, y, z, /*covered*/ true).Ok)
        {
            entrance.Found = true;
            entrance.At = G3D::Vector3(x, y, z);
        }
        HuntEv("entrance", bot, state).UInt("spawn", key).Bool("found", entrance.Found).Str("why", none)
            .Real("x", entrance.At.x).Real("y", entrance.At.y).Real("z", entrance.At.z).Emit();
    }
    if (!entrance.Found)
        why += ", no entrance";
    else if ((entrance.At - here).length() <= ENTRANCE_AT_YD)
        why += ", at the entrance";
    else
    {
        out = entrance.At;
        return true;
    }
    return false;
}

bool BotQuestMgr::ChooseHunt(Player* bot, State& state, uint32 now)
{
    BotPerf::Scope const perfScope(BotPerf::Id::HuntChoose);
    auto const started = std::chrono::steady_clock::now();
    auto const& cfg = sBotConfig->Target.Hunt;
    BotHunt::State& h = state.Hunt;
    BotGuideStep const& step = state.Route->Steps[state.Step];
    std::vector<uint32> entries;
    StepKillObjectiveEntries(bot, state, step, entries);

    struct Candidate { Creature* C = nullptr; G3D::Vector3 At; uint64 Key = 0; BotHunt::Danger Risk; };
    std::vector<Candidate> found;
    std::vector<BotHuntRules::Choice> choices;
    std::unordered_set<uint64> spawns;          // every known creature, dead ones too
    BotHunt::Surroundings around = BotHunt::Look(bot, cfg.RangeYd);
    float const standOff = BotAI::ResolveEngageStandOff(bot);
    bool const flies = BotTravelMgr::CanFlyByTravel(bot) && int32(h.NoFlyUntilMs - now) <= 0 && (bot->IsOutdoors() || bot->IsFlying());
    auto const travelSec = [&](G3D::Vector3 const& p)
    {
        float const d = bot->GetExactDist(p.x, p.y, p.z);
        float const walk = d / RUN_YD_SEC;
        return flies ? std::min(walk, FLIGHT_FIXED_SEC + d / std::max(1.0f, sBotConfig->Travel.Flight.Speed)) : walk;
    };
    auto const add = [&](Creature* c, G3D::Vector3 const& at, uint64 key, BotHunt::Danger risk)
    {
        BotHuntRules::Choice choice;
        choice.Danger = risk.Loss;
        choice.Blocked = risk.Blocked;
        choice.TravelSec = travelSec(at);
        auto const skip = h.SkipUntilMs.find(key);
        choice.Skipped = skip != h.SkipUntilMs.end() && int32(skip->second - now) > 0;
        choice.Killer = std::ranges::find(h.Killers, key) != h.Killers.end();
        found.push_back({ c, at, key, std::move(risk) });
        choices.push_back(choice);
    };
    // Where a ranged bot opens from: the least dangerous of four sides; a melee bot fights at the creature.
    auto const dangerOf = [&](Creature* c)
    {
        G3D::Vector3 const at = Vec(c);
        if (standOff <= 0.0f)
            return BotHunt::Of(bot, around, c, at, h.DamagePerSec, travelSec(at));
        BotHunt::Danger best;
        float const base = std::atan2(bot->GetPositionY() - at.y, bot->GetPositionX() - at.x);
        for (uint32 k = 0; k < 4; ++k)
        {
            float const a = base + float(k) * float(M_PI) / 2.0f;
            BotHunt::Danger one = BotHunt::Of(bot, around, c, at + G3D::Vector3(std::cos(a), std::sin(a), 0.0f) * (standOff - 3.0f),
                h.DamagePerSec, travelSec(at));
            if (!k || (one.Blocked != best.Blocked ? best.Blocked : one.Loss < best.Loss))
                best = std::move(one);
        }
        return best;
    };

    auto const addLiving = [&]
    {
        for (Creature* c : around.All)
            if (std::ranges::find(entries, c->GetEntry()) != entries.end() && Huntable(bot, c) && !state.Layer.Excluded.count(c->GetGUID()))
            {
                spawns.insert(KeyOf(c));
                add(c, Vec(c), KeyOf(c), dangerOf(c));
            }
    };
    addLiving();
    Map* const map = bot->GetMap();
    for (uint32 entry : entries)
        for (BotCreatureSpawnPoint const& p : GetCreatureSpawnPoints(entry))
        {
            if (p.Map != map->GetId() || bot->GetExactDist2d(p.X, p.Y) > cfg.AreaYd)
                continue;
            CreatureData const* const data = sObjectMgr->GetCreatureData(p.SpawnId);
            if (data && data->phaseId && !bot->GetPhaseShift().HasPhase(data->phaseId))
                continue;
            if (!spawns.insert(p.SpawnId).second || map->IsGridLoaded(p.X, p.Y))
                continue;
            G3D::Vector3 const at(p.X, p.Y, p.Z);
            add(nullptr, at, p.SpawnId, BotHunt::OfSpawn(bot, h.Spawns, at));
        }

    // Nothing of the row's own is alive: the creatures the quest's other open kill objectives count are hunted meanwhile.
    if (found.empty())
        if (Quest const* const quest = sObjectMgr->GetQuestTemplate(ResolveStepQuest(state, step)))
        {
            std::vector<uint32> others;
            for (QuestObjective const& objective : quest->GetObjectives())
                if (objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0 && std::ranges::find(entries, uint32(objective.ObjectID)) == entries.end()
                    && !bot->IsQuestObjectiveComplete(quest->GetQuestId(), objective.ID) && bot->IsQuestObjectiveCompletable(quest->GetQuestId(), objective.ID))
                    others.push_back(uint32(objective.ObjectID));
            if (!others.empty())
            {
                std::unordered_set<uint64> const own = spawns;
                entries = std::move(others);
                addLiving();
                spawns = own;
            }
        }
    bool const none = found.empty();
    bool const onlyOne = spawns.size() <= 1;
    uint32 const alive = uint32(found.size());
    if (none)
        h.DangerSinceMs = 0;
    uint32 const waited = h.DangerSinceMs ? getMSTimeDiff(h.DangerSinceMs, now) : 0;
    bool const desperate = h.DangerSinceMs && waited >= uint32(cfg.WaitMs) && (CooldownsReady(bot) || waited >= 4 * uint32(cfg.WaitMs));

    std::size_t const own = found.size();
    bool clearing = false;
    std::string refused;
    std::size_t pick = BotHuntRules::NONE;
    G3D::Vector3 stand;
    bool byAir = false, outside = false;
    BotHunt::Danger risk;
    std::size_t crossing = BotHuntRules::NONE;      // the one whose walk crosses the fewest reaches, which the lane has to clear
    uint32 crossingCount = std::numeric_limits<uint32>::max();
    G3D::Vector3 crossingStand;
    for (uint32 tries = 0; tries < RESOLVE_MAX; ++tries)
    {
        std::size_t i = BotHuntRules::Pick(choices, cfg.DangerLimit, cfg.DangerStep, false, onlyOne);
        if (i == BotHuntRules::NONE && !clearing && !none)
        {
            // Nothing of the row's own is safe: the creatures around the least dangerous one are taken from the outside in.
            clearing = true;
            std::size_t const least = BotHuntRules::Pick(choices, cfg.DangerLimit, cfg.DangerStep, true, true);
            if (least != BotHuntRules::NONE && found[least].C)
            {
                std::vector<Creature*> const members = found[least].Risk.Members;
                for (Creature* c : members)
                    if (Huntable(bot, c) && !state.Layer.Excluded.count(c->GetGUID()))
                    {
                        char const* why = "";
                        BotHunt::Danger one = dangerOf(c);
                        one.Blocked |= BotAggroMap::Classify(c, bot, sBotConfig->Target.MaxLevelAbove, why) == BotAggroMap::Kind::Avoid;
                        add(c, Vec(c), KeyOf(c), std::move(one));
                    }
                i = BotHuntRules::Pick(choices, cfg.DangerLimit, cfg.DangerStep, false, onlyOne);
            }
        }
        if (i == BotHuntRules::NONE && desperate && crossing == BotHuntRules::NONE)
        {
            std::vector<BotHuntRules::Choice> const mine(choices.begin(), choices.begin() + std::ptrdiff_t(own));
            i = BotHuntRules::Pick(mine, cfg.DangerLimit, cfg.DangerStep, true, onlyOne);
        }
        if (i == BotHuntRules::NONE)
            break;

        Candidate& c = found[i];
        std::string why;
        float const d = bot->GetExactDist(c.At.x, c.At.y, c.At.z);
        if (!c.C)
        {
            // Known by its spawn only: go there, and choose again once its grid is loaded.
            pick = i;
            stand = c.At;
            byAir = flies;
            risk = c.Risk;
            break;
        }
        float const trackSec = travelSec(c.At) + c.Risk.KillSec;
        bool const air = flies && std::ranges::find(h.NoLeg, c.Key) == h.NoLeg.end();
        // On foot when it is near and nothing stands in between, or when nothing else works.
        G3D::Vector3 foot = c.At;
        if (standOff > 0.0f)
            BotHunt::FindLanding(bot, around, c.C, standOff, trackSec, false, foot, why);
        std::vector<G3D::Vector3> path;
        uint32 avoid = 0, crossed = 0;
        bool walks = !bot->IsFlying() && d <= FULL_WALK_YD && BotHunt::Walk(bot, Vec(bot), foot, path);
        // No walk leads to the stand (a shelf beside the creature): the bot walks to the creature and opens once it is in range.
        if (!walks && !bot->IsFlying() && d <= FULL_WALK_YD && foot != c.At && BotHunt::Walk(bot, Vec(bot), c.At, path))
        {
            walks = true;
            foot = c.At;
        }
        if (walks)
            crossed = BotHunt::CoveringPath(bot, around, path, 0.0f, c.C, avoid);
        bool const farWalk = !bot->IsFlying() && d > FULL_WALK_YD;
        if (walks && !crossed && (d <= cfg.WalkYd || !air))
        {
            pick = i;
            stand = foot;
            risk = c.Risk;
            break;
        }
        if (air && BotHunt::FindLanding(bot, around, c.C, standOff, trackSec, true, stand, why))
        {
            pick = i;
            byAir = true;
            risk = standOff > 0.0f ? BotHunt::Of(bot, around, c.C, stand, h.DamagePerSec, travelSec(c.At)) : c.Risk;
            break;
        }
        // No short path and no landing (a cave past the polygon cap or behind a navmesh seam): the way the steering takes there.
        if (!walks && !farWalk && !bot->IsFlying() && BotHunt::LongWalk(bot, Vec(bot), foot, path))
        {
            walks = true;
            crossed = BotHunt::CoveringPath(bot, around, path, 0.0f, c.C, avoid);
            if (!crossed)
            {
                pick = i;
                stand = foot;
                risk = c.Risk;
                break;
            }
        }
        // Nothing beside it is open to the sky: the bot lands where a walk leads in, and chooses again there.
        if (air && !walks)
        {
            G3D::Vector3 entrance;
            if (HuntEntrance(bot, state, c.Key, c.At, now, entrance, why))
            {
                if (BotHunt::Threat const* const by = BotHunt::Covering(bot, around, entrance, 0.0f, travelSec(entrance), c.C))
                    why += Trinity::StringFormat(", entrance covered by {}", by->C->GetEntry());
                else
                {
                    pick = i;
                    stand = entrance;
                    byAir = outside = true;
                    risk = standOff > 0.0f ? BotHunt::Of(bot, around, c.C, stand, h.DamagePerSec, travelSec(c.At)) : c.Risk;
                    break;
                }
            }
        }
        // No way found at all (a bot on a piece of navmesh of its own): after the wait the steering tries, which can leave such a place.
        bool const noWay = !walks && !farWalk;
        uint32 const count = farWalk ? CROSS_MAX : noWay ? CROSS_MAX + 1 : crossed;
        if (((walks && !avoid) || (farWalk && (!air || desperate)) || (noWay && desperate)) && count < crossingCount && (count <= CROSS_MAX || desperate))
        {
            crossing = i;
            crossingCount = count;
            crossingStand = foot;
        }
        if (refused.size() < 300)
            refused += Trinity::StringFormat("{}{}@{:.0f}: {}", refused.empty() ? "" : "; ", c.C->GetEntry(), d,
                walks ? Trinity::StringFormat("walk crosses {} ({} to avoid) {}", crossed, avoid, why) : "no walk " + why);
        choices[i].Skipped = true;
    }
    // From the air no creature is walked to: the bot chooses again where it lands.
    if (pick == BotHuntRules::NONE && crossing != BotHuntRules::NONE && !BotTravelMgr::FliesLeg(bot))
    {
        pick = crossing;
        stand = crossingStand;
        risk = found[pick].Risk;
    }

    uint32 const us = uint32(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - started).count());
    if (pick == BotHuntRules::NONE)
    {
        h.NoneAlive = none;
        if (!none && !h.DangerSinceMs)
            h.DangerSinceMs = now;
        h.NextRankMs = now + uint32(std::max(1000, cfg.RankMs));
        if (h.Now != Phase::Wait || !h.WaitLogged)
        {
            h.WaitLogged = true;
            float least = -1.0f;
            for (std::size_t i = 0; i < own; ++i)
                if (least < 0.0f || choices[i].Danger < least)
                    least = choices[i].Danger;
            HuntEv("wait", bot, state).Str("why", none ? "respawn" : "danger").Str("after", h.Why).UInt("candidates", alive)
                .UInt("known", uint32(spawns.size())).Real("least_danger", least).Str("refused", refused).UInt("threats", uint32(around.Threats.size()))
                .UInt("us", us).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Emit();
        }
        if (h.Now != Phase::Wait)
        {
            h.PhaseMs = now;
            h.HasSafe = false;
        }
        h.Now = Phase::Wait;
        return false;
    }

    BotPerf::CountActed(BotPerf::Id::HuntChoose);
    h.DangerSinceMs = 0;
    Candidate const& chosen = found[pick];
    bool const newStand = (stand - h.Stand).length() > 3.0f;
    if (h.Now != Phase::Fly || newStand || !byAir)
        sBotTravelMgr->ReleaseFlightLeg(bot, "hunt chose another creature");
    else
        stand = h.Stand;        // the running leg lands beside this creature too
    h.Target = chosen.C ? chosen.C->GetGUID() : ObjectGuid::Empty;
    h.Key = chosen.Key;
    h.TargetAt = chosen.At;
    h.Stand = stand;
    h.Loss = risk.Loss;
    h.Blocked = risk.Blocked;
    h.ByAir = byAir;
    h.Outside = outside;
    h.Clearing = pick >= own;
    h.TargetHealth = chosen.C ? BotHunt::HealthForBot(bot, chosen.C) : 0.0;
    h.ChosenMs = h.PhaseMs = h.CheckedMs = now;
    h.FightMs = h.YieldSinceMs = h.FlyTryMs = h.FlyTries = 0;
    h.WaitLogged = h.HasSafe = false;
    h.Now = byAir ? Phase::Fly : Phase::Walk;
    // A new way in: the lane planner starts over.
    state.Layer.LaneStep = UINT32_MAX;
    state.Layer.LaneActed = false;
    state.Layer.LaneTrail.clear();
    state.HasMoveTarget = false;
    state.QuestWalkBest = 0.0f;     // the walk watchdog starts over
    HuntEv("choice", bot, state).UInt("entry", chosen.C ? chosen.C->GetEntry() : 0).UInt("spawn", chosen.Key)
        .Str("guid", h.Target.ToString()).Real("danger", risk.Loss).Bool("blocked", risk.Blocked).UInt("joins", risk.Joins).Str("who", risk.Who)
        .UInt("candidates", alive).UInt("known", uint32(spawns.size())).UInt("threats", uint32(around.Threats.size())).Str("how", outside ? "air_outside" : byAir ? "air" : "foot")
        .Bool("clearing", h.Clearing).Bool("desperate", desperate && (risk.Blocked || risk.Loss > cfg.DangerLimit)).Str("why", h.Why)
        .Real("yards", bot->GetExactDist(chosen.At.x, chosen.At.y, chosen.At.z)).Real("kill_sec", risk.KillSec).Real("dps", h.DamagePerSec)
        .Real("x", stand.x).Real("y", stand.y).Real("z", stand.z).Str("refused", refused).UInt("us", us).Emit();
    return true;
}

bool BotQuestMgr::HuntSpotRose(Player* bot, State& state, uint32 now)
{
    auto const& cfg = sBotConfig->Target.Hunt;
    BotHunt::State& h = state.Hunt;
    if (h.Target.IsEmpty())
    {
        if (bot->GetMap()->IsGridLoaded(h.Stand.x, h.Stand.y))
        {
            HuntAgain(state, "grid_loaded");
            return true;
        }
        return false;
    }
    Creature* const target = ObjectAccessor::GetCreature(*bot, h.Target);
    if (!Huntable(bot, target))
    {
        HuntAgain(state, "target_gone");
        return true;
    }
    if (getMSTimeDiff(h.CheckedMs, now) < uint32(std::max(250, cfg.RecheckMs)))
        return false;
    h.CheckedMs = now;
    // Who wanders beside a creature that is still a long walk away says nothing about the arrival, and a new choice turns the bot around.
    if (h.Now == Phase::Walk && bot->GetExactDist(h.Stand.x, h.Stand.y, h.Stand.z) > WALK_RECHECK_YD)
    {
        if (BotAI::ResolveEngageStandOff(bot) <= 0.0f)
            h.Stand = Vec(target);
        return false;
    }
    BotPerf::Scope const perfScope(BotPerf::Id::HuntCheck);
    BotHunt::Surroundings around = BotHunt::LookAt(bot, target->GetPositionX(), target->GetPositionY(), 130.0f);
    float const standOff = BotAI::ResolveEngageStandOff(bot);
    G3D::Vector3 const at = Vec(target);
    // A walk's stand is where the bot opens from once it is near; a landing point is fixed.
    G3D::Vector3 const spot = standOff > 0.0f ? h.Stand : at;
    float const left = h.Now == Phase::Engage ? 0.0f : bot->GetExactDist(h.Stand.x, h.Stand.y, h.Stand.z)
        / (h.Now == Phase::Fly ? std::max(1.0f, sBotConfig->Travel.Flight.Speed) : RUN_YD_SEC);
    BotHunt::Danger const risk = BotHunt::Of(bot, around, target, spot, h.DamagePerSec, left);
    char const* why = nullptr;
    std::string who = risk.Who;
    if (BotHuntRules::DangerRose(h.Loss, h.Blocked, risk.Loss, risk.Blocked, cfg.DangerLimit, cfg.DangerStep))
        why = "danger_rose";
    else if (h.Now == Phase::Fly || (h.Now == Phase::Walk && standOff > 0.0f))
    {
        if ((at - h.TargetAt).length() > MOVED_OFF_YD)
            why = "target_moved";
        else if (h.Now == Phase::Fly)
            if (BotHunt::Threat const* const t = BotHunt::Covering(bot, around, h.Stand, 0.0f, left, target))
            {
                why = "landing_covered";
                who = Trinity::StringFormat("{}@{:.0f}", t->C->GetEntry(), t->C->GetExactDist2d(h.Stand.x, h.Stand.y));
            }
    }
    if (h.Now == Phase::Walk && standOff <= 0.0f)
        h.Stand = at;
    if (!why)
        return false;
    BotPerf::CountActed(BotPerf::Id::HuntCheck);
    HuntEv("abandon", bot, state).UInt("entry", target->GetEntry()).UInt("spawn", h.Key).Str("why", why).Str("phase", PhaseName(h.Now))
        .Real("danger_was", h.Loss).Real("danger", risk.Loss).Bool("blocked", risk.Blocked).UInt("joins", risk.Joins).Str("who", who)
        .Real("yards", bot->GetExactDist(target)).UInt("ms", getMSTimeDiff(h.ChosenMs, now)).Emit();
    Phase const was = h.Now;
    // A creature whose surroundings keep moving over the landing point is left for another one.
    HuntAgain(state, why, std::strcmp(why, "landing_covered") ? 0 : LANDING_SKIP_MS);
    // The next choice keeps the flight when it lands at the same place.
    if (was == Phase::Fly)
        h.Now = Phase::Fly;
    return true;
}

void BotQuestMgr::HuntLanded(Player* bot, State& state, uint32 now)
{
    BotHunt::State& h = state.Hunt;
    BotTravelMgr::Dismount(bot);
    Creature* const target = h.Target.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*bot, h.Target);
    BotHunt::Surroundings around = BotHunt::LookAt(bot, bot->GetPositionX(), bot->GetPositionY(), 100.0f);
    uint32 inReach = 0;
    std::string who;
    for (BotHunt::Threat const& t : around.Threats)
    {
        BotHunt::Surroundings one;
        one.Threats.push_back(t);
        if (t.C == target || !BotHunt::Covering(bot, one, Vec(bot), 0.0f, 0.0f, target, true))
            continue;
        if (++inReach <= 4)
            who += Trinity::StringFormat("{}{}@{:.0f}/{:.0f}", who.empty() ? "" : ",", t.C->GetEntry(), t.C->GetExactDist(bot), t.Reach);
    }
    HuntEv("land", bot, state).UInt("entry", target ? target->GetEntry() : 0).UInt("spawn", h.Key).UInt("others_in_reach", inReach).Str("who", who)
        .Real("target_yd", target ? target->GetExactDist(bot) : -1.0f).Real("stand_yd", bot->GetExactDist(h.Stand.x, h.Stand.y, h.Stand.z))
        .UInt("attackers", uint32(bot->getAttackers().size())).UInt("ms", getMSTimeDiff(h.ChosenMs, now))
        .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Emit();
    h.Now = target ? Phase::Engage : Phase::Choose;
    h.PhaseMs = now;
    h.CheckedMs = 0;
    if (h.Outside)
        HuntAgain(state, "landed_outside");
    state.HasMoveTarget = false;
    state.Layer.LastFullDecisionMs = 0;
    state.Layer.SituationSinceMs = 0;
}

bool BotQuestMgr::HuntInAir(Player* bot, State& state, uint32 now)
{
    BotHunt::State& h = state.Hunt;
    state.LayerFightOrRest = true;
    if (!h.Active || !state.Route || state.Step >= state.Route->Steps.size())
        return false;
    // The guide went on while the bot was in the air: the hunt is the new row's, or none.
    if (h.Row != state.Step)
    {
        BotGuideStep const* const row = &state.Route->Steps[state.Step];
        BuildTargetHints(bot, state, row);
        if (!HuntOwns(bot, state, row, now))
            return false;
    }
    // A leg that has come down is settled before the next one is planned, whoever it was for.
    if (float lx = 0.0f, ly = 0.0f; !BotTravelMgr::FliesLeg(bot) && sBotTravelMgr->LaunchedFlightTarget(bot, lx, ly))
        sBotTravelMgr->TryFlyTo(bot, lx, ly, bot->GetPositionZ(), "hunt");
    if (h.Now == Phase::Wait)
    {
        if (now >= h.NextRankMs && ChooseHunt(bot, state, now))
            return HuntInAir(bot, state, now);
        return HuntToSafety(bot, state, now, "wait");
    }
    if (h.Now == Phase::Fly && !h.Key)
        h.Why = h.Why ? h.Why : "start";
    else if (h.Now == Phase::Fly)
        HuntSpotRose(bot, state, now);
    if (!h.Key && now >= h.NextRankMs && !ChooseHunt(bot, state, now))
        return HuntToSafety(bot, state, now, "wait");
    if (h.Now != Phase::Fly || !h.Key)
        return (h.Now == Phase::Wait && HuntToSafety(bot, state, now, "wait")) || BotTravelMgr::FliesLeg(bot);
    if (sBotTravelMgr->TryFlyTo(bot, h.Stand.x, h.Stand.y, h.Stand.z, "hunt"))
    {
        // The bot flies on to where the last leg goes; the creature no leg leads to from here is left for another one.
        if (BotTravelMgr::ReplacementRefused(bot, h.Stand.x, h.Stand.y))
        {
            HuntEv("no_flight", bot, state).Str("why", "leg_refused_in_air").UInt("spawn", h.Key).Real("x", h.Stand.x).Real("y", h.Stand.y).Emit();
            HuntAgain(state, "leg_refused_in_air", uint32(sBotConfig->Target.Hunt.SkipMs));
            h.Now = Phase::Fly;
            h.NextRankMs = now + FLY_RETRY_MS;
        }
        return true;
    }
    if (sBotTravelMgr->LandedAtFlightEnd(bot, h.Stand.x, h.Stand.y))
        HuntLanded(bot, state, now);
    else if (++h.FlyTries > FLY_TRIES)
    {
        h.NoFlyUntilMs = now + NO_FLY_MS;
        HuntAgain(state, "flight_refused");
        return false;
    }
    return true;
}

void BotQuestMgr::HuntHints(Player* bot, State& state, uint32 now)
{
    BotHunt::State& h = state.Hunt;
    BotTargetHints& hints = state.LayerHints;
    hints.Hunt = true;
    hints.GrabAndGo = false;
    hints.HuntTarget.Clear();
    hints.HuntPrey = h.Target;
    hints.Approach = false;

    if (!h.Target.IsEmpty())
    {
        Creature* const target = ObjectAccessor::GetCreature(*bot, h.Target);
        if (target && target->IsAlive() && !h.FightMs && target->IsInCombatWith(bot))
        {
            h.FightMs = now;
            HuntEv("fight", bot, state).UInt("entry", target->GetEntry()).UInt("spawn", h.Key).UInt("attackers", uint32(bot->getAttackers().size()))
                .Real("danger", h.Loss).UInt("ms", getMSTimeDiff(h.ChosenMs, now)).Emit();
        }
        if (!target || !target->IsAlive())
        {
            if (h.FightMs && target)
            {
                ++h.Kills;
                float const sec = std::max(1.0f, float(getMSTimeDiff(h.FightMs, now)) / 1000.0f);
                float const rate = float(h.TargetHealth / sec);
                h.DamagePerSec = h.DamagePerSec > 0.0f ? h.DamagePerSec * 0.6f + rate * 0.4f : rate;
            }
            HuntAgain(state, h.FightMs ? "killed" : "target_gone");
        }
    }
    if (h.Now == Phase::Engage)
    {
        hints.HuntTarget = h.Target;
        hints.HasPoint = true;
        hints.X = h.TargetAt.x;
        hints.Y = h.TargetAt.y;
        hints.Z = h.TargetAt.z;
        hints.PointTried = false;
        // The last look before the pull.
        if (!h.FightMs && !bot->IsInCombat() && HuntSpotRose(bot, state, now))
            hints.HuntTarget.Clear();
    }
    else if (h.Now == Phase::Walk)
    {
        hints.Approach = true;
        hints.HasPoint = true;
        hints.X = h.Stand.x;
        hints.Y = h.Stand.y;
        hints.Z = h.Stand.z;
        hints.PointTried = false;
        hints.ApproachTargets.clear();
        hints.ApproachVehicle = false;
        hints.ApproachTargetsMs = 0;
        hints.HasExit = false;
    }
}

bool BotQuestMgr::HuntToSafety(Player* bot, State& state, uint32 now, char const* why)
{
    BotHunt::State& h = state.Hunt;
    G3D::Vector3 const here = Vec(bot);
    bool const air = BotTravelMgr::InAir(bot);
    if (!h.HasSafe && ((air && !BotTravelMgr::FliesLeg(bot)) || !h.SafeCheckMs || getMSTimeDiff(h.SafeCheckMs, now) >= 2000))
    {
        h.SafeCheckMs = now;
        BotHunt::Surroundings around = BotHunt::Look(bot, 200.0f);
        float const margin = sBotConfig->Target.Hunt.MarginYd;
        BotHunt::Threat const* const by = air ? nullptr : BotHunt::Covering(bot, around, here, margin, PATROL_REST_SEC, nullptr);
        if (!air && !by)
            return false;
        G3D::Vector3 from = here;
        if (air)
            from.z = bot->GetMap()->GetHeight(bot->GetPhaseShift(), here.x, here.y, here.z, true, 400.0f);
        bool crosses = false;
        if (!BotHunt::FindSafePoint(bot, around, from, PATROL_REST_SEC, h.Safe, crosses) || (crosses && !air))
            return BotTravelMgr::FliesLeg(bot);
        h.HasSafe = true;
        h.PhaseMs = now;
        HuntEv("safe", bot, state).Str("why", why).UInt("covered_by", by ? by->C->GetEntry() : 0).Bool("air", air)
            .Real("yards", (h.Safe - here).length()).Real("x", h.Safe.x).Real("y", h.Safe.y).Real("z", h.Safe.z).Emit();
        sBotTravelMgr->ReleaseFlightLeg(bot, "hunt waits");
        state.HasMoveTarget = false;
    }
    if (!h.HasSafe)
        return BotTravelMgr::FliesLeg(bot);
    if (air && sBotTravelMgr->TryFlyTo(bot, h.Safe.x, h.Safe.y, h.Safe.z, "hunt"))
    {
        // No leg leads to the safe place from here: the bot flies on, and another place is looked for a little later.
        if (BotTravelMgr::ReplacementRefused(bot, h.Safe.x, h.Safe.y))
        {
            h.HasSafe = false;
            h.SafeCheckMs = now;
        }
        return true;
    }
    if ((h.Safe - here).length() <= 3.0f || getMSTimeDiff(h.PhaseMs, now) > 30000)
    {
        h.HasSafe = false;
        h.SafeCheckMs = now;
        return false;
    }
    MoveToArriving(bot, state, h.Safe.x, h.Safe.y, h.Safe.z, 2.0f, /*allowFly*/ false, "hunt");
    return true;
}

bool BotQuestMgr::HuntLeavesCorpse(Player* bot, State& state, Creature* corpse)
{
    BotHunt::State& h = state.Hunt;
    if (!h.Active || BotLootMgr::HoldsNeededQuestItem(bot, corpse, state.LayerHints.ItemId))
        return false;
    uint32 const now = getMSTime();
    if (std::ranges::find(h.CoveredCorpses, corpse->GetGUID()) != h.CoveredCorpses.end())
        return true;
    if (bot->IsWithinDist(corpse, INTERACTION_DISTANCE) || (h.LootCheckMs && getMSTimeDiff(h.LootCheckMs, now) < 500))
        return false;
    h.LootCheckMs = now;
    BotHunt::Surroundings around = BotHunt::LookAt(bot, corpse->GetPositionX(), corpse->GetPositionY(), 70.0f);
    if (!BotHunt::Covering(bot, around, Vec(corpse), 0.0f, 0.0f, nullptr, /*nowOnly*/ true))
        return false;
    if (h.CoveredCorpses.size() >= 16)
        h.CoveredCorpses.erase(h.CoveredCorpses.begin());
    h.CoveredCorpses.push_back(corpse->GetGUID());
    return true;
}

bool BotQuestMgr::LeaveStrandedPlace(Player* bot, State& state, BotGuideStep const& step)
{
    constexpr float TRIP_MIN_YD = 10.0f;        // a trip to a point beside the bot would arrive at once
    // The way out is once per visit of a step, as every island recovery.
    if (state.IslandRecoverStep == state.Step || state.Trip.Mode || !sBotTravelMgr->Stranded(bot))
        return false;
    BotHunt::State const& h = state.Hunt;
    WorldLocation dest(bot->GetMapId(), step.WorldX, step.WorldY, 0.0f);
    if (h.Key)
        dest = WorldLocation(bot->GetMapId(), h.TargetAt.x, h.TargetAt.y, h.TargetAt.z);
    else if (!step.HasWorldCoordinate)
        return false;
    if (bot->GetExactDist2d(dest) < TRIP_MIN_YD)
        return false;
    DropHunt(bot, state, "stranded");
    BotRouterResult const r = PlanRoute(bot, state, dest);
    TravelHost host(*this, bot, state);
    state.TravelStartedStep = state.Step;
    sBotTravelMgr->StartStallTrip(bot, state.Trip, host, dest, step.LocUiMap, step.TravelCfg, RowNoTravelTo(bot, state, step, dest), r);
    state.Trip.Stranded = true;
    return true;
}

bool BotQuestMgr::AdvanceHunt(Player* bot, State& state, BotGuideStep const& step, uint32 now)
{
    BotHunt::State& h = state.Hunt;
    if (LeaveStrandedPlace(bot, state, step))
        return false;
    state.LayerFightOrRest = true;
    if (h.Now == Phase::Choose && !ChooseHunt(bot, state, now))
        state.HasMoveTarget = false;
    if ((h.Now == Phase::Fly || h.Now == Phase::Walk) && (HuntSpotRose(bot, state, now) || !h.Key))
    {
        h.Now = Phase::Choose;
        return true;
    }

    switch (h.Now)
    {
        case Phase::Fly:
        {
            if (sBotTravelMgr->LandedAtFlightEnd(bot, h.Stand.x, h.Stand.y) || (bot->GetExactDist(h.Stand.x, h.Stand.y, h.Stand.z) <= 4.0f && !BotTravelMgr::InAir(bot)))
            {
                HuntLanded(bot, state, now);
                return true;
            }
            if (h.FlyTryMs && getMSTimeDiff(h.FlyTryMs, now) < FLY_RETRY_MS)
                return true;
            h.FlyTryMs = now;
            char const* refusal = nullptr;
            if (!bot->IsMounted())
            {
                if (bot->isMoving())
                    bot->StopMoving();
                std::string summary;
                bool indoors = false;
                sBotTravelMgr->TryStartMount(bot, bot->GetExactDist(h.Stand.x, h.Stand.y, h.Stand.z), summary, &indoors, /*walkBlocked*/ true);
                refusal = indoors ? "indoors" : "no_mount";
            }
            else if (!sBotTravelMgr->MountFlies(bot))
                refusal = "mount_cannot_fly";
            else if (sBotTravelMgr->TryFlyTo(bot, h.Stand.x, h.Stand.y, h.Stand.z, "hunt"))
                return true;
            else
            {
                // The leg starts from a point the climb is clear from: walk there first.
                float lx = 0.0f, ly = 0.0f, lz = 0.0f;
                if (getMSTimeDiff(h.PhaseMs, now) < TRAVEL_MAX_MS && sBotTravelMgr->LaunchWalk(bot, h.Stand.x, h.Stand.y, lx, ly, lz))
                {
                    BotSteer::Issue walk;
                    MoveToArriving(bot, state, lx, ly, lz, 1.0f, /*allowFly*/ false, "hunt", &walk);
                    if (walk.Blocked)
                        BotTravelMgr::NoteFlightRefused(bot, h.Stand.x, h.Stand.y);
                    return true;
                }
                refusal = "leg_refused";
            }
            if (++h.FlyTries > (std::strcmp(refusal, "leg_refused") ? FLY_TRIES : LEG_REFUSED_TRIES) || !std::strcmp(refusal, "indoors") || !std::strcmp(refusal, "mount_cannot_fly"))
            {
                // One refused leg is that creature's, which is walked to; a mount that cannot fly here ends the flying for a while.
                bool const legOnly = !std::strcmp(refusal, "leg_refused");
                HuntEv("no_flight", bot, state).Str("why", refusal).UInt("spawn", h.Key).Real("x", h.Stand.x).Real("y", h.Stand.y).Emit();
                if (!legOnly)
                    h.NoFlyUntilMs = now + NO_FLY_MS;
                if (legOnly && std::ranges::find(h.NoLeg, h.Key) == h.NoLeg.end())
                    h.NoLeg.push_back(h.Key);
                HuntAgain(state, refusal);
            }
            return true;
        }
        case Phase::Walk:
        {
            Creature* const target = h.Target.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*bot, h.Target);
            float const standOff = BotAI::ResolveEngageStandOff(bot);
            float const open = standOff > 0.0f ? standOff : MELEE_OPEN_YD;
            bool const ready = target && bot->GetExactDist(target) <= open && bot->IsWithinLOSInMap(target)
                && (standOff <= 0.0f || (h.Stand - Vec(bot)).length() <= 4.0f || (h.Stand - Vec(target)).length() < 2.0f);
            if (ready)
            {
                h.Now = Phase::Engage;
                h.PhaseMs = now;
                h.CheckedMs = 0;
                state.HasMoveTarget = false;
                state.Layer.LaneActed = false;
                state.Layer.LastFullDecisionMs = 0;
                state.Layer.SituationSinceMs = 0;
                return true;
            }
            // At its stand without the creature in range or in sight: on toward the creature.
            if (target && (h.Stand - Vec(bot)).length() <= 3.0f)
                h.Stand = Vec(target);
            if (getMSTimeDiff(h.PhaseMs, now) > TRAVEL_MAX_MS)
            {
                HuntEv("abandon", bot, state).UInt("spawn", h.Key).Str("why", "walk_too_long").Str("phase", "walk")
                    .UInt("ms", getMSTimeDiff(h.ChosenMs, now)).Emit();
                HuntAgain(state, "walk_too_long", uint32(sBotConfig->Target.Hunt.SkipMs));
                return true;
            }
            BotSteer::Issue steer;
            MoveToArriving(bot, state, h.Stand.x, h.Stand.y, h.Stand.z, 2.0f, /*allowFly*/ false, "hunt", &steer);
            // A walk that is refused or gets nowhere becomes a trip to the creature, as the row's own walk does: its stall
            // handling flies there or leaves the place. A creature that wanders to and fro is no change of target.
            state.QuestWalkHasPrev = false;
            if (WatchQuestWalk(bot, state, h.Stand.x, h.Stand.y, h.Stand.z, steer) && state.Trip.Mode)
            {
                HuntEv("abandon", bot, state).UInt("spawn", h.Key).Str("why", "walk_no_progress").Str("phase", "walk")
                    .UInt("ms", getMSTimeDiff(h.ChosenMs, now)).Emit();
                state.Trip.Stranded = true;
                DropHunt(bot, state, "walk_no_progress");
            }
            return true;
        }
        case Phase::Engage:
            if (!h.YieldSinceMs)
                h.YieldSinceMs = now;
            else if (getMSTimeDiff(h.YieldSinceMs, now) > NO_PULL_MS)
            {
                HuntEv("abandon", bot, state).UInt("spawn", h.Key).Str("why", "no_pull").Str("phase", "engage")
                    .UInt("ms", getMSTimeDiff(h.ChosenMs, now)).Emit();
                HuntAgain(state, "no_pull", uint32(sBotConfig->Target.Hunt.SkipMs));
            }
            return true;
        case Phase::Wait:
        {
            if (HuntToSafety(bot, state, now, "wait"))
                return true;
            if (bot->isMoving())
                bot->StopMoving();
            state.HasMoveTarget = false;
            if (now >= h.NextRankMs && ChooseHunt(bot, state, now))
                return true;
            // A sticky row is not waited on, and a bound group's other rows act while this one has nothing alive.
            if (h.NoneAlive && step.Sticky)
            {
                DropHunt(bot, state, "nothing_alive");
                h.OffUntilMs = now + NOTHING_ALIVE_MS;
                return false;
            }
            uint32 first = 0, end = 0;
            BoundGroupRange(state, state.Step, first, end);
            if (h.NoneAlive && end - first > 1 && getMSTimeDiff(h.PhaseMs, now) >= uint32(std::max(1000, sBotConfig->Target.Hunt.HoldMs)))
            {
                h.PhaseMs = now;
                NextBoundRow(bot, state);
            }
            return true;
        }
        default:
            return true;
    }
}
