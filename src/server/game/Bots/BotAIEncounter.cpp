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

#include "BotAIInternal.h"
#include "BotAI.h"
#include "BotEncounter.h"
#include "BotEventLog.h"
#include "BotGroundCross.h"
#include "BotInstanceController.h"
#include "BotInstanceLog.h"
#include "BotLfgMgr.h"
#include "BotOrderEmit.h"
#include "BotPerf.h"
#include "BotRotationMgr.h"
#include "BotSoakOrders.h"
#include "BotResourcePlanner.h"
#include "BotSoakPlanner.h"
#include "BotTurn.h"
#include "BotSteer.h"
#include "BotWayOrders.h"

namespace
{
    constexpr uint8 EncounterSkull = 7;
    constexpr uint8 EncounterCross = 6;
    // `EncounterShieldedTankPick`'s icon for an unmarked priority add (no raid icon has this index).
    constexpr uint8 EncounterUnmarkedAdd = 0xFF;
    // An add this far above or below the boss's home stands on another floor (fallen under the map): no mark.
    constexpr float EncounterMarkFloorYards = 20.0f;

    // The member that places an encounter's priority marks: the living party tank with the lowest guid on the map, or,
    // with every tank dead, the living member with the lowest guid (the adds still need their marks).
    bool IsEncounterMarker(Player* bot)
    {
        Group* const group = bot->GetGroup();
        if (!group || !bot->IsAlive())
            return false;
        bool const tank = sBotLfgMgr->IsPartyTank(bot);
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || member == bot || !member->IsAlive() || member->GetMap() != bot->GetMap())
                continue;
            bool const memberTank = sBotLfgMgr->IsPartyTank(member);
            if (memberTank && !tank)
                return false;
            if (memberTank == tank && member->GetGUID() < bot->GetGUID())
                return false;
        }
        return true;
    }
    /// The boss's health when a dealer of its fight first asked for the spread split, and when: the raid's damage rate
    /// on the boss since then sizes how many dealers each walking add needs.
    struct SpreadBossSample
    {
        uint32 FirstMs = 0;
        uint64 FirstHealth = 0;
    };
    std::mutex g_spreadBossLock;
    std::unordered_map<ObjectGuid, SpreadBossSample> g_spreadBoss;

    /// The time a walking add was first estimated to reach the boss's home: the order its dealers take the adds in. Two
    /// adds walking at one speed keep their arrival times, so the order holds while they walk; a mirrored pair at the same
    /// distance would swap places at every tick if the order were the distance measured now.
    std::mutex g_spreadArrivalLock;
    std::unordered_map<ObjectGuid, uint32> g_spreadArrival;
    // The soakers are the members nearest the circle, every role but the tanks', up to the rule's count, that reach it
    // before the cast lands: a damage dealer within the circle's radius plus the run it makes in the cast time left (less
    // one turn), and never less than BOT_SOAK_MAX_WALK_YD; a healer within
    // BOT_SOAK_MAX_WALK_YD, as it is not walked across the room and back for it. While fewer than BOT_SOAK_MIN_SOAKERS
    // stand that near, the nearest damage dealers beyond it fill the circle up to that many: fewer leave each soaker a
    // share it does not survive.
    constexpr float BOT_SOAK_MAX_WALK_YD = 30.0f;
    constexpr std::size_t BOT_SOAK_MIN_SOAKERS = 8;

    void TrimSoakers(std::vector<std::pair<float, Player*>>& candidates, std::size_t soakers, int32 remainingMs, float radius)
    {
        float const runSeconds = float(std::max(remainingMs - int32(BotTurn::LengthMs()), 0)) / 1000.0f;
        auto const reaches = [&](std::pair<float, Player*> const& candidate)
        {
            if (candidate.first <= BOT_SOAK_MAX_WALK_YD)
                return true;
            if (sBotRotationMgr->IsPartyHealer(candidate.second))
                return false;
            return candidate.first <= radius + candidate.second->GetSpeed(MOVE_RUN) * runSeconds;
        };
        std::vector<std::pair<float, Player*>> kept;
        for (auto const& candidate : candidates)
            if (kept.size() < soakers && reaches(candidate))
                kept.push_back(candidate);
        for (auto const& candidate : candidates)
            if (kept.size() < std::min(soakers, BOT_SOAK_MIN_SOAKERS) && !reaches(candidate)
                && !sBotRotationMgr->IsPartyHealer(candidate.second))
                kept.push_back(candidate);
        candidates = std::move(kept);
    }
}


void BotAI::UpdateEncounterMarks()
{
    BotPerf::Scope const perfScope(BotPerf::Id::EncounterMarks);
    if (!IsEncounterMarker(me))
        return;

    uint32 const now = getMSTime();
    if (_encounterMarkMs && getMSTimeDiff(_encounterMarkMs, now) < 1000)
        return;
    _encounterMarkMs = now ? now : 1;

    Creature* boss = nullptr;
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me, &boss);
    if (!policy || policy->PriorityAdds.empty())
        return;

    Group* const group = me->GetGroup();
    Position const home = boss->GetHomePosition();

    // The living, fighting adds of the priority entries: list order first, then the nearest the boss's home (a
    // Restless Amani nearest the Soulcoil Well reaches it first).
    struct Candidate
    {
        int Rank;
        float HomeYd;
        Creature* Add;
    };
    // A walking add whose barrier is gone (a broken Restless Amani) stops and fights the players around it: it comes to
    // the raid, where the melee and the area spells hit it beside the boss, and is no mark to chase.
    auto const broken = [policy](Creature const* add)
    {
        return std::find(policy->SpreadAdds.begin(), policy->SpreadAdds.end(), add->GetEntry()) != policy->SpreadAdds.end()
            && add->GetAuraEffectsByType(SPELL_AURA_SCHOOL_ABSORB).empty();
    };
    // A boss whose shield comes from adds (Tether of Awakening from the Echoes of Jawae) still takes damage until the
    // shield lands: the raid keeps on the boss until then, and only the walking adds are marks meanwhile.
    bool const bossBeforeShield = policy->BossShieldAura && boss->IsAlive() && !boss->HasAura(policy->BossShieldAura)
        && me->IsValidAttackTarget(boss);
    auto const walking = [policy](Creature const* add)
    {
        return std::find(policy->SpreadAdds.begin(), policy->SpreadAdds.end(), add->GetEntry()) != policy->SpreadAdds.end();
    };
    std::vector<Candidate> adds;
    uint32 heldForShield = 0;
    for (std::size_t rank = 0; rank < policy->PriorityAdds.size(); ++rank)
    {
        std::list<Creature*> found;
        BotPerf::Timed(BotPerf::Id::EncounterEntryScan, [&] { me->GetCreatureListWithEntryInGrid(found, policy->PriorityAdds[rank], EncounterSearchYards); });
        for (Creature* add : found)
            if (add->IsAlive() && add->IsInCombat() && me->IsValidAttackTarget(add) && !broken(add)
                && std::fabs(add->GetPositionZ() - home.GetPositionZ()) <= EncounterMarkFloorYards && BotEncounter::OnArenaFloor(add))
            {
                if (bossBeforeShield && !walking(add))
                {
                    ++heldForShield;
                    continue;
                }
                adds.push_back({ int(rank), add->GetExactDist(home), add });
            }
    }
    // The held adds' marks go back to the boss.
    if (heldForShield && adds.empty())
    {
        for (uint8 icon : { EncounterSkull, EncounterCross })
            if (Unit* const holder = ObjectAccessor::GetUnit(*me, group->GetTargetIcon(icon)); holder && holder != boss
                && holder->IsCreature() && !walking(holder->ToCreature()))
                group->SetTargetIcon(icon, ObjectGuid::Empty, me->GetGUID());
        if (group->GetTargetIcon(EncounterSkull) != boss->GetGUID())
        {
            group->SetTargetIcon(EncounterSkull, boss->GetGUID(), me->GetGUID());
            BotEvent("Combat", "encounter", "priority_mark").Bot(me).UInt("encounter", policy->DungeonEncounterId)
                .UInt("icon", EncounterSkull).UInt("entry", boss->GetEntry()).Str("target", boss->GetName())
                .Str("target_guid", boss->GetGUID().ToString()).UInt("rank", 0).Real("home_yd", boss->GetExactDist(home))
                .UInt("adds", heldForShield).Str("why", "the boss takes damage until its shield lands").Emit();
        }
        return;
    }
    std::sort(adds.begin(), adds.end(), [](Candidate const& a, Candidate const& b)
    {
        // Adds of one rank standing as far from the home (the two Echoes of Jawae): the first summoned first.
        if (a.Rank != b.Rank)
            return a.Rank < b.Rank;
        if (std::abs(a.HomeYd - b.HomeYd) < 2.0f)
            return a.Add->GetGUID().GetCounter() < b.Add->GetGUID().GetCounter();
        return a.HomeYd < b.HomeYd;
    });

    auto findAdd = [&](ObjectGuid guid) -> Candidate const*
    {
        for (Candidate const& candidate : adds)
            if (candidate.Add->GetGUID() == guid)
                return &candidate;
        return nullptr;
    };

    auto place = [&](uint8 icon, Candidate const& candidate, char const* why)
    {
        group->SetTargetIcon(icon, candidate.Add->GetGUID(), me->GetGUID());
        BotEvent("Combat", "encounter", "priority_mark").Bot(me).UInt("encounter", policy->DungeonEncounterId)
            .UInt("icon", icon).UInt("entry", candidate.Add->GetEntry()).Str("target", candidate.Add->GetName())
            .Str("target_guid", candidate.Add->GetGUID().ToString()).UInt("rank", uint32(candidate.Rank))
            .Real("home_yd", candidate.HomeYd).UInt("adds", uint32(adds.size())).Str("why", why).Emit();
    };

    ObjectGuid const skullHolder = group->GetTargetIcon(EncounterSkull);
    ObjectGuid const crossHolder = group->GetTargetIcon(EncounterCross);

    if (adds.empty())
    {
        // Cross is the encounter's second mark only: a dead holder gives it up. Skull goes back to the tank's own
        // target through `TankPlaceSkull`.
        if (!crossHolder.IsEmpty())
        {
            Unit* const holder = ObjectAccessor::GetUnit(*me, crossHolder);
            if (!holder || !holder->IsAlive() || (holder->IsCreature() && broken(holder->ToCreature())))
                group->SetTargetIcon(EncounterCross, ObjectGuid::Empty, me->GetGUID());
        }
        if (!skullHolder.IsEmpty())
            if (Unit* const holder = ObjectAccessor::GetUnit(*me, skullHolder); holder && holder->IsCreature() && broken(holder->ToCreature()))
                group->SetTargetIcon(EncounterSkull, ObjectGuid::Empty, me->GetGUID());
        return;
    }

    // Skull: the first add, unless the holder is an add of the same rank (a kill already under way is not split).
    Candidate const* skull = findAdd(skullHolder);
    if (!skull || skull->Rank > adds.front().Rank)
    {
        place(EncounterSkull, adds.front(), skull ? "a higher-ranked add" : "no priority add holds Skull");
        skull = &adds.front();
    }

    // Cross: the next add after the Skull one.
    Candidate const* next = nullptr;
    // An add of the first rank is the whole raid's kill: Cross never marks a second one of that rank.
    for (Candidate const& candidate : adds)
        if (candidate.Add != skull->Add && (skull->Rank != 0 || candidate.Rank != 0))
        {
            next = &candidate;
            break;
        }
    Candidate const* cross = findAdd(group->GetTargetIcon(EncounterCross));
    if (next && (!cross || cross->Add == skull->Add || cross->Rank > next->Rank))
        place(EncounterCross, *next, "the next priority add");
}

Unit* BotAI::EncounterShieldedTankPick(uint8* iconOut)
{
    Creature* boss = nullptr;
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me, &boss);
    if (!policy || !policy->BossShieldAura || !boss->HasAura(policy->BossShieldAura))
        return nullptr;

    Group* const group = me->GetGroup();
    if (!group)
        return nullptr;

    // One tank a marked add: an add another party tank already holds leaves this tank the next marked one (each Echo of
    // Jawae has its own tank), and is this tank's only when no other marked add is left.
    Unit* held = nullptr;
    uint8 heldIcon = 0;
    for (uint8 icon : { EncounterSkull, EncounterCross })
    {
        Unit* const unit = ObjectAccessor::GetUnit(*me, group->GetTargetIcon(icon));
        if (unit && BotEncounter::IsPriorityAddInCombat(unit) && IsAssistTargetInReach(unit))
        {
            Unit* const victim = ThreatVictimOf(unit);
            Player* const holder = victim ? victim->ToPlayer() : nullptr;
            if (holder && holder != me && holder->GetGroup() == group && sBotLfgMgr->IsPartyTank(holder))
            {
                if (!held)
                {
                    held = unit;
                    heldIcon = icon;
                }
                continue;
            }
            if (iconOut)
                *iconOut = icon;
            return unit;
        }
    }
    // The marked adds are all held: an unmarked priority add of the fight no tank holds (a second add of the first rank,
    // which no mark names) is this tank's, the nearest first.
    if (held)
    {
        Unit* loose = nullptr;
        for (Unit* const unit : PartyFightEnemies(me))
        {
            if (unit == held || !BotEncounter::IsPriorityAddInCombat(unit) || !IsAssistTargetInReach(unit))
                continue;
            Unit* const victim = ThreatVictimOf(unit);
            Player* const holder = victim ? victim->ToPlayer() : nullptr;
            if (holder && holder != me && holder->GetGroup() == group && sBotLfgMgr->IsPartyTank(holder))
                continue;
            if (!loose || me->GetDistance(unit) < me->GetDistance(loose))
                loose = unit;
        }
        if (loose)
        {
            if (iconOut)
                *iconOut = EncounterUnmarkedAdd;
            return loose;
        }
    }
    if (held && iconOut)
        *iconOut = heldIcon;
    return held;
}

bool BotAI::EncounterUnitOffBossFloor(Unit* target)
{
    // A unit within this height of the boss stands on the boss's floor (a step or a slope the boss's spot reaches).
    constexpr float BossFloorStepYd = 4.0f;
    // The navmesh path from the boss's spot that ends farther than this from the unit does not reach it.
    constexpr float BossFloorPathEndYd = 5.0f;
    // A path longer than this many times the straight distance (plus the slack) is a detour round a ledge, not a way up.
    constexpr float BossFloorDetourFactor = 2.0f;
    constexpr float BossFloorDetourSlackYd = 15.0f;
    constexpr uint32 BossFloorReadMs = 1000;

    Creature* const creature = target ? target->ToCreature() : nullptr;
    if (!creature)
        return false;
    Creature* boss = nullptr;
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me, &boss);
    if (!policy || !boss || creature == boss || creature->GetMap() != boss->GetMap()
        || std::find(policy->BossEntries.begin(), policy->BossEntries.end(), creature->GetEntry()) != policy->BossEntries.end())
        return false;
    float const dz = creature->GetPositionZ() - boss->GetPositionZ();
    if (std::fabs(dz) <= BossFloorStepYd)
        return false;

    uint32 const now = getMSTime();
    if (_offBossFloor.size() > 64)
        _offBossFloor.clear();
    OffFloorRead& read = _offBossFloor[creature->GetGUID()];
    if (read.Ms && getMSTimeDiff(read.Ms, now) < BossFloorReadMs)
        return read.Off;

    PathGenerator path(me);
    bool const ok = path.CalculatePath(boss->GetPositionX(), boss->GetPositionY(), boss->GetPositionZ(),
        creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(), false);
    G3D::Vector3 const end = path.GetPath().empty() ? path.GetActualEndPosition() : path.GetPath().back();
    float const endGap = creature->GetExactDist(end.x, end.y, end.z);
    uint32 const type = uint32(path.GetPathType());
    float const straight = boss->GetExactDist(creature);
    float const length = path.GetPathLength();
    bool const off = !ok || ((type & (PATHFIND_INCOMPLETE | PATHFIND_NOPATH)) && endGap > BossFloorPathEndYd)
        || length > straight * BossFloorDetourFactor + BossFloorDetourSlackYd;
    if (off != read.Off || !read.Ms)
        BotEvent("Combat", "target", "off_boss_floor").Bot(me).Str("unit", creature->GetName()).UInt("entry", creature->GetEntry())
            .Str("unit_guid", creature->GetGUID().ToString()).Bool("off", off).Real("dz", dz).Real("boss_yd", straight)
            .UInt("path_type", type).Real("path_yd", length).Real("end_gap", endGap)
            .Real("unit_x", creature->GetPositionX()).Real("unit_y", creature->GetPositionY()).Real("unit_z", creature->GetPositionZ()).Emit();
    read.Ms = now ? now : 1;
    read.Off = off;
    return off;
}

Unit* BotAI::EncounterSpreadPick()
{
    // The least time an add is sized for (one already at the home still gets a bounded share, not the whole raid).
    constexpr float SpreadMinSeconds = 4.0f;
    // A dealer's share of the boss's damage rate counts this much against an add (the add's own armour and
    // absorb, the dealers' travel and target swaps).
    constexpr float SpreadRateMargin = 1.3f;
    // An add's share before the raid's rate on the boss is known (the first seconds of the fight): a dealer
    // takes 0.02% of the boss's maximum health a second.
    constexpr float SpreadDefaultDealerPctPerSec = 0.02f;
    constexpr uint32 SpreadMinSampleMs = 8000;
    constexpr uint32 SpreadMaxDealersPerAdd = 5;

    _spreadRelease = false;
    Creature* boss = nullptr;
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me, &boss);
    if (!policy || policy->SpreadAdds.empty())
        return nullptr;
    // While the boss is shielded the dealers not needed on a walking add take the shield's adds, not the boss: a ranged
    // dealer the one the Skull marks (`shieldAdd`), a melee dealer the marked one.
    bool const shielded = policy->BossShieldAura && boss->HasAura(policy->BossShieldAura);
    Unit* const rest = shielded ? nullptr : boss;

    Group* const group = me->GetGroup();
    if (!group)
        return nullptr;

    Position const home = boss->GetHomePosition();
    std::vector<std::pair<float, Creature*>> adds;
    for (uint32 entry : policy->SpreadAdds)
    {
        std::list<Creature*> found;
        BotPerf::Timed(BotPerf::Id::EncounterEntryScan, [&] { me->GetCreatureListWithEntryInGrid(found, entry, EncounterSearchYards); });
        for (Creature* add : found)
            if (add->IsAlive() && add->IsInCombat() && me->IsValidAttackTarget(add)
                && !add->GetAuraEffectsByType(SPELL_AURA_SCHOOL_ABSORB).empty() && BotEncounter::OnArenaFloor(add))
                adds.emplace_back(add->GetExactDist2d(home), add);
    }
    // A caster reaches an add from the spot it stands on: the add is within its cast reach (the reach its ranged stand
    // measures a slot by). A caster no add reaches stays on the boss: its ranged stand holds its spot on the ring, and a
    // share it cannot cast at is given back by the stand (`UpdateEncounterRoleStand`) or walked to. An add it already took
    // is kept SpreadHoldSlackYd past that reach, so an add walking along the edge of it does not turn the dealer back
    // and forth.
    constexpr float SpreadHoldSlackYd = 1.5f;
    auto const inCastReach = [&](Player* dealer, Creature* add, float slack = 0.0f)
    {
        return dealer->GetExactDist(add) - add->GetCombatReach() <= PostureReach(dealer, CombatPosture::Ranged) - 1.0f + slack;
    };
    // While the boss is shielded a ranged dealer no walking add takes fights the shield's add the Skull marks (the Echo of
    // Jawae whose Soul Transfer runs first): the shield's adds die one at a time, and the dealer's stand walks it along the
    // ring to a spot that reaches the marked one. With no shield's add under Skull it fights the one it reaches from its
    // spot, else the one nearest it.
    auto const isShieldAdd = [&](Unit const* unit)
    {
        return unit && unit->IsCreature()
            && std::find(policy->PriorityAdds.begin(), policy->PriorityAdds.end(), unit->GetEntry()) != policy->PriorityAdds.end()
            && std::find(policy->SpreadAdds.begin(), policy->SpreadAdds.end(), unit->GetEntry()) == policy->SpreadAdds.end();
    };
    // Once the shield's adds fight, a dealer no walking add takes goes to the one that dies first (the one summoned first,
    // which the Skull takes when the shield lands), before the shield lands: the melee's walk across the room is done by
    // then, and the ranged cast from a stand that reaches both it and the boss (`UpdateEncounterRoleStand`). The first add
    // dies before the second's Soul Transfer and before the Intermission's Restless Amani rise.
    auto const firstShieldAdd = [&]() -> Unit*
    {
        Creature* first = nullptr;
        for (uint32 entry : policy->PriorityAdds)
        {
            if (std::find(policy->SpreadAdds.begin(), policy->SpreadAdds.end(), entry) != policy->SpreadAdds.end())
                continue;
            std::list<Creature*> found;
            BotPerf::Timed(BotPerf::Id::EncounterEntryScan, [&] { me->GetCreatureListWithEntryInGrid(found, entry, EncounterSearchYards); });
            for (Creature* add : found)
                if (BotEncounter::IsPriorityAddInCombat(add) && (!first || add->GetGUID().GetCounter() < first->GetGUID().GetCounter()))
                    first = add;
            if (first)
                break;
        }
        return first && IsAssistTargetInReach(first) && !CarriesNoDamageMark(first) ? first : nullptr;
    };
    auto const shieldAdd = [&]() -> Unit*
    {
        if (!shielded && policy->BossShieldAura)
            return firstShieldAdd();
        if (!shielded || ResolveCombatPosture(me) == CombatPosture::Melee)
            return nullptr;
        if (Unit* const skull = ObjectAccessor::GetUnit(*me, group->GetTargetIcon(EncounterSkull)); isShieldAdd(skull)
            && BotEncounter::IsPriorityAddInCombat(skull) && IsAssistTargetInReach(skull) && !CarriesNoDamageMark(skull))
            return skull;
        Creature* best = nullptr;
        bool bestReach = false;
        float bestYd = 0.0f;
        for (uint32 entry : policy->PriorityAdds)
        {
            if (std::find(policy->SpreadAdds.begin(), policy->SpreadAdds.end(), entry) != policy->SpreadAdds.end())
                continue;
            std::list<Creature*> found;
            BotPerf::Timed(BotPerf::Id::EncounterEntryScan, [&] { me->GetCreatureListWithEntryInGrid(found, entry, EncounterSearchYards); });
            for (Creature* add : found)
            {
                if (!BotEncounter::IsPriorityAddInCombat(add) || !IsAssistTargetInReach(add) || CarriesNoDamageMark(add))
                    continue;
                bool const reach = inCastReach(me, add);
                float const yd = me->GetExactDist(add);
                if (!best || (reach && !bestReach) || (reach == bestReach && yd < bestYd))
                {
                    best = add;
                    bestReach = reach;
                    bestYd = yd;
                }
            }
        }
        return best;
    };
    if (adds.empty())
        return shieldAdd();
    // The adds in order of their arrival at the home, as first estimated (the nearest first when they rise together).
    std::vector<uint32> arrival(adds.size());
    {
        uint32 const at = getMSTime();
        std::lock_guard<std::mutex> guard(g_spreadArrivalLock);
        if (g_spreadArrival.size() > 512)
            g_spreadArrival.clear();
        for (std::size_t i = 0; i < adds.size(); ++i)
        {
            Creature* const add = adds[i].second;
            float const speed = add->GetSpeed(add->IsWalking() ? MOVE_WALK : MOVE_RUN);
            uint32 const eta = !add->movespline->Finalized() && speed > 0.0f ? uint32(adds[i].first / speed * 1000.0f) : 0;
            arrival[i] = g_spreadArrival.try_emplace(add->GetGUID(), at + eta).first->second;
        }
    }
    std::vector<std::size_t> order(adds.size());
    for (std::size_t i = 0; i < order.size(); ++i)
        order[i] = i;
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b)
    {
        return arrival[a] != arrival[b] ? arrival[a] < arrival[b] : adds[a].second->GetGUID() < adds[b].second->GetGUID();
    });
    {
        std::vector<std::pair<float, Creature*>> sorted;
        sorted.reserve(adds.size());
        for (std::size_t i : order)
            sorted.push_back(adds[i]);
        adds.swap(sorted);
    }

    // A walking add's barrier (Gravebound Advance) absorbs magic damage only. The spell casters break it; the melee and
    // the hunters (their pets with them) take its health down beside them, so it dies the moment the barrier breaks. Every
    // dealer computes the same split from the same positions: each add, the first expected at the home first, takes the
    // casters nearest it, and the melee and hunters nearest it within their short reach.
    auto const isCaster = [](Player* member)
    {
        return member->GetClass() != CLASS_HUNTER && ResolveCombatPosture(member) == CombatPosture::Ranged;
    };
    std::vector<Player*> dealers;
    std::vector<Player*> physical;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (member && member->IsAlive() && member->GetMap() == me->GetMap() && !sBotLfgMgr->IsPartyTank(member)
            && !sBotRotationMgr->IsPartyHealer(member))
            (isCaster(member) ? dealers : physical).push_back(member);
    }
    std::sort(dealers.begin(), dealers.end(), [](Player* a, Player* b) { return a->GetGUID() < b->GetGUID(); });
    std::sort(physical.begin(), physical.end(), [](Player* a, Player* b) { return a->GetGUID() < b->GetGUID(); });
    auto const self = std::find(dealers.begin(), dealers.end(), me);
    auto const physicalSelf = std::find(physical.begin(), physical.end(), me);
    bool const meCaster = self != dealers.end();
    if (!meCaster && physicalSelf == physical.end())
        return rest && IsAssistTargetInReach(rest) ? rest : nullptr;

    // An add within a dealer's reach plus this short walk is one the dealer reaches before the add has walked far; an
    // add further away is left to the dealers nearer it. A melee dealer meets an add coming at it on its own side of the
    // home, out where the casters break the barrier, and does not cross the room.
    constexpr float SpreadWalkYd = 12.0f;
    constexpr float SpreadMeleeWalkYd = 30.0f;
    auto const takeYdOf = [&](Player* dealer)
    {
        CombatPosture const posture = ResolveCombatPosture(dealer);
        return PostureReach(dealer, posture) + (posture == CombatPosture::Melee ? SpreadMeleeWalkYd : SpreadWalkYd);
    };
    float const takeYd = takeYdOf(me);
    // A dealer reaches an add: a caster or a hunter from its spot (above), a melee dealer within its short walk.
    auto const inReach = [&](Player* dealer, Creature* add, float slack = 0.0f)
    {
        if (ResolveCombatPosture(dealer) != CombatPosture::Melee)
            return inCastReach(dealer, add, slack);
        return dealer->GetExactDist(add) <= takeYdOf(dealer);
    };
    // Physical damage stops at the add's last point of health while the barrier holds: below this share of its
    // health a melee or hunter dealer leaves it to the casters.
    constexpr float SpreadPhysicalFloorPct = 5.0f;

    // A dealer keeps the walking add it took for SpreadHoldMs while the add still carries its barrier and stands within
    // the dealer's reach plus the short walk, or the dealer's stand walk to it is under way: the split below moves with
    // every step of the adds and every change of the raid's rate, and a dealer that follows each change turns and walks
    // between adds instead of casting at one.
    constexpr uint32 SpreadHoldMs = 5000;
    uint32 const holdNow = getMSTime();
    if (!_spreadHeld.IsEmpty() && holdNow < _spreadHeldUntilMs)
        for (auto const& [distance, add] : adds)
            if (add->GetGUID() == _spreadHeld && IsAssistTargetInReach(add)
                && (meCaster || add->GetHealthPct() > SpreadPhysicalFloorPct)
                && (inReach(me, add, SpreadHoldSlackYd) || (ResolveCombatPosture(me) == CombatPosture::Melee && me->GetVictim() == add && IsStandWalking())))
                return add;
    auto const held = [&](Unit* add, char const* how) -> Unit*
    {
        if (add && add->GetGUID() != _spreadHeld)
        {
            _spreadHeld = add->GetGUID();
            _spreadHeldUntilMs = holdNow + SpreadHoldMs;
            BotEvent("Combat", "target", "spread").Bot(me).Str("how", how).Str("target", add->GetName())
                .Str("target_guid", add->GetGUID().ToString()).Real("victim_yd", me->GetExactDist(add))
                .Real("take_yd", takeYd).UInt("dealers", uint32(dealers.size() + physical.size())).UInt("adds", uint32(adds.size()))
                .Real("add_hp_pct", add->GetHealthPct()).Emit();
        }
        return add;
    };

    // A dealer's damage a second: the raid's rate on the boss since the first ask, over all its damage dealers (the
    // melee and hunters' damage is in that rate).
    uint32 const now = getMSTime();
    float dealerRate = boss->GetMaxHealth() * SpreadDefaultDealerPctPerSec / 100.0f;
    {
        std::lock_guard<std::mutex> guard(g_spreadBossLock);
        auto [it, inserted] = g_spreadBoss.try_emplace(boss->GetGUID());
        if (inserted || !it->second.FirstMs)
            it->second = { now ? now : 1, boss->GetHealth() };
        uint32 const sampleMs = getMSTimeDiff(it->second.FirstMs, now);
        if (sampleMs >= SpreadMinSampleMs && it->second.FirstHealth > boss->GetHealth())
            dealerRate = std::max(dealerRate * 0.25f,
                float(it->second.FirstHealth - boss->GetHealth()) / (sampleMs / 1000.0f) / (dealers.size() + physical.size()));
    }

    // The time an add has left before it reaches the home at its own speed.
    auto const secondsLeft = [&](float distance, Creature* add)
    {
        float const speed = add->GetSpeed(add->IsWalking() ? MOVE_WALK : MOVE_RUN);
        return !add->movespline->Finalized() && speed > 0.0f
            ? std::max(SpreadMinSeconds, distance / speed - BotTurn::LengthSec()) : 30.0f;
    };

    // A melee or hunter dealer: each add in turn, the first expected at the home first, takes the ones it needs to take
    // its health down before it gets home, nearest the add first and only those that reach it (`inReach`).
    // A dealer no add takes fights the boss, and leaves an add whose barrier still holds.
    if (!meCaster)
    {
        constexpr uint32 SpreadMaxPhysicalPerAdd = 3;
        std::size_t const physicalRank = std::size_t(physicalSelf - physical.begin());
        std::vector<bool> taken(physical.size(), false);
        for (auto const& [distance, add] : adds)
        {
            if (add->GetHealthPct() <= SpreadPhysicalFloorPct)
                continue;
            uint32 const need = std::clamp<uint32>(uint32(std::ceil(float(add->GetHealth()) * SpreadRateMargin
                / (dealerRate * secondsLeft(distance, add)))), 1, SpreadMaxPhysicalPerAdd);
            // An add on a ledge no walkable way joins to the boss's floor is the casters' and the hunters' until it comes
            // down: no melee dealer is counted for it.
            bool const offFloor = EncounterUnitOffBossFloor(add);
            std::vector<std::pair<float, std::size_t>> nearest;
            for (std::size_t d = 0; d < physical.size(); ++d)
                if (float const yd = physical[d]->GetExactDist(add); !taken[d] && inReach(physical[d], add)
                    && !(offFloor && ResolveCombatPosture(physical[d]) == CombatPosture::Melee))
                    nearest.emplace_back(yd, d);
            std::sort(nearest.begin(), nearest.end());
            for (std::size_t k = 0; k < nearest.size() && k < need; ++k)
            {
                taken[nearest[k].second] = true;
                if (nearest[k].second == physicalRank && IsAssistTargetInReach(add))
                    return held(add, "physical_share");
            }
        }
        Unit* const victim = me->GetVictim();
        _spreadRelease = victim && std::any_of(adds.begin(), adds.end(), [victim](auto const& entry) { return entry.second == victim; });
        if (Unit* const add = shieldAdd())
            return add;
        return rest && IsAssistTargetInReach(rest) ? rest : nullptr;
    }
    std::size_t const rank = std::size_t(self - dealers.begin());

    // A dealer that cannot reach its add takes the first add it reaches instead, else the boss.
    auto const reachable = [&](std::size_t from) -> Unit*
    {
        for (std::size_t i = 0; i < adds.size(); ++i)
            if (Creature* const add = adds[(from + i) % adds.size()].second; IsAssistTargetInReach(add) && inCastReach(me, add))
                return held(add, "share");
        if (Unit* const add = shieldAdd())
            return add;
        return rest && IsAssistTargetInReach(rest) ? rest : nullptr;
    };

    // Each add in turn, the first expected at the home first, takes the casters it needs to break its barrier before it
    // gets there (the absorb left over the time it has left at its own speed): the dealers not yet given an add, nearest
    // the add first, and only the casters that reach it from their spots.
    std::vector<bool> taken(dealers.size(), false);
    std::size_t next = 0;
    for (std::size_t i = 0; i < adds.size(); ++i)
    {
        if (next >= dealers.size())
            break;
        auto const& [distance, add] = adds[i];
        float effective = 0.0f;
        for (AuraEffect const* absorb : add->GetAuraEffectsByType(SPELL_AURA_SCHOOL_ABSORB))
            effective += float(std::max<int64>(0, int64(absorb->GetAmount())));
        uint32 const need = std::clamp<uint32>(uint32(std::ceil(effective * SpreadRateMargin / (dealerRate * secondsLeft(distance, add)))),
            1, SpreadMaxDealersPerAdd);
        // An add on a ledge no walkable way joins to the boss's floor takes only the casters that already reach it: a
        // caster walking to one climbs the slope after it.
        bool const offFloor = EncounterUnitOffBossFloor(add);
        std::vector<std::pair<float, std::size_t>> nearest;
        for (std::size_t d = 0; d < dealers.size(); ++d)
            if (float const yd = dealers[d]->GetExactDist(add); !taken[d] && inCastReach(dealers[d], add)
                && !(offFloor && yd - add->GetCombatReach() > PostureReach(dealers[d], CombatPosture::Ranged)))
                nearest.emplace_back(yd, d);
        std::sort(nearest.begin(), nearest.end());
        for (std::size_t k = 0; k < nearest.size() && k < need; ++k)
        {
            taken[nearest[k].second] = true;
            ++next;
            if (nearest[k].second == rank)
                return reachable(i);
        }
    }

    // The casters left over join an add too: an add whose own dealers are dead, out of reach or busy with a mechanic
    // still has its barrier broken before it gets home. A leftover caster takes the nearest add it reaches from its spot,
    // else an add it reaches that gets home within SpreadUrgentSeconds with its barrier still up, else the boss: a
    // caster far from every add casts at the boss rather than walk across the room. While the boss is shielded the
    // shield's adds are the kill that ends it: the casters left over stay on them, and join only an urgent add.
    std::size_t leftRank = 0;
    for (std::size_t d = 0; d < rank; ++d)
        leftRank += taken[d] ? 0 : 1;
    constexpr float SpreadUrgentSeconds = 10.0f;
    std::vector<std::size_t> urgent;
    for (std::size_t i = 0; i < adds.size(); ++i)
    {
        Creature* const add = adds[i].second;
        float const speed = add->GetSpeed(add->IsWalking() ? MOVE_WALK : MOVE_RUN);
        if (!add->movespline->Finalized() && speed > 0.0f && adds[i].first / speed <= SpreadUrgentSeconds && inCastReach(me, add))
            urgent.push_back(i);
    }
    if (!shielded)
    {
        Creature* close = nullptr;
        float closeYd = std::numeric_limits<float>::max();
        for (auto const& [distance, add] : adds)
            if (float const yd = me->GetExactDist(add); yd < closeYd && inCastReach(me, add) && IsAssistTargetInReach(add)
                && !(EncounterUnitOffBossFloor(add) && yd - add->GetCombatReach() > PostureReach(me, CombatPosture::Ranged)))
            {
                close = add;
                closeYd = yd;
            }
        if (close)
            return held(close, "leftover_near");
    }
    if (!urgent.empty())
        if (Creature* const add = adds[urgent[leftRank % urgent.size()]].second; IsAssistTargetInReach(add))
            return held(add, "leftover_urgent");

    // No add in reach: the boss (while it is shielded, the shield's add nearest).
    if (Unit* const add = shieldAdd())
        return add;
    return rest && IsAssistTargetInReach(rest) ? rest : nullptr;
}

bool BotAI::UpdateEncounterTankSwap()
{
    BotPerf::Scope const perfScope(BotPerf::Id::EncounterTankSwap);
    if (!me->IsAlive() || !me->IsInCombat() || !sBotLfgMgr->IsPartyTank(me))
        return false;

    uint32 const now = getMSTime();
    if (_encounterSwapMs && getMSTimeDiff(_encounterSwapMs, now) < 1500)
        return false;
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me);
    // The controller's tank lane runs this encounter's tanks: the tank carries out its taunt order.
    if (policy && policy->TankEachBoss)
        return RunTankTaunt(*policy);
    if (!policy || !policy->TankSwap.Aura || !policy->TankSwap.Stacks)
        return false;

    uint32 const ownStacks = me->GetAuraCount(policy->TankSwap.Aura);
    // A tank that carries the policy's carried aura walks it to its drop: it takes no boss, and the other tank takes the
    // boss off it at once (below) while its own stacks are below the swap's, so the boss stays at the stand.
    if (policy->Carried.Aura && me->HasAura(policy->Carried.Aura))
        return false;

    uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(me, BotRotationDsl::DerivedSpell::Taunt);
    SpellInfo const* const tauntInfo = taunt ? sSpellMgr->GetSpellInfo(taunt, me->GetMap()->GetDifficultyID()) : nullptr;
    auto tauntOff = [&](Creature* boss, Player* holder, uint32 holderStacks, char const* why)
    {
        _encounterSwapMs = now ? now : 1;
        if (me->IsNonMeleeSpellCast(false))
            me->InterruptNonMeleeSpells(false);
        FaceForAction(me, boss);
        SpellCastResult const result = me->CastSpell(boss, taunt, CastSpellExtraArgs());
        BotEvent("Combat", "encounter", "tank_swap").Bot(me).UInt("encounter", policy->DungeonEncounterId)
            .Str("boss", boss->GetName()).Str("from", holder->GetName()).Str("why", why).UInt("aura", policy->TankSwap.Aura)
            .UInt("from_stacks", holderStacks).UInt("own_stacks", ownStacks).UInt("taunt", taunt)
            .Str("result", result == SPELL_CAST_OK ? "taunted" : "failed").UInt("cast_result", uint32(result)).Emit();
        if (result != SPELL_CAST_OK)
            return false;
        if (_assistTarget != boss->GetGUID())
        {
            _assistTarget = boss->GetGUID();
            _assistTargetSinceMs = now;
        }
        return true;
    };

    // A walk-out cast at the other tank, which holds the boss: this tank comes back into taunt range of the boss for the
    // cast (off an add it held), so its taunt is there when the cast lands.
    for (Creature* boss : BotEncounter::EngagedBosses(me, *policy))
    {
        Spell const* const spell = boss->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        Unit* const castTarget = spell ? spell->m_targets.GetUnitTarget() : nullptr;
        if (!castTarget || castTarget == me || ThreatVictimOf(boss) != castTarget || !castTarget->IsPlayer()
            || !sBotLfgMgr->IsPartyTank(castTarget->ToPlayer()))
            continue;
        bool walkOutCast = false;
        for (BotEncounter::WalkOutRule const& rule : policy->WalkOuts)
            walkOutCast = walkOutCast || (rule.CasterEntry == boss->GetEntry() && rule.CastSpell == spell->GetSpellInfo()->Id);
        if (!walkOutCast || (me->IsWithinDistInMap(boss, TauntReturnYards) && me->IsWithinLOSInMap(boss)))
            continue;
        float const angle = boss->GetAbsoluteAngle(me);
        float const x = boss->GetPositionX() + std::cos(angle) * (TauntReturnYards - 5.0f);
        float const y = boss->GetPositionY() + std::sin(angle) * (TauntReturnYards - 5.0f);
        if (!_encounterTauntReturn)
            BotEvent("Combat", "encounter", "taunt_return").Bot(me).UInt("encounter", policy->DungeonEncounterId)
                .Str("boss", boss->GetName()).UInt("spell", spell->GetSpellInfo()->Id).Str("target", castTarget->GetName())
                .Real("boss_yd", me->GetExactDist2d(boss)).Real("cast_left_ms", float(std::max(spell->GetTimer(), 0))).Emit();
        _encounterTauntReturn = true;
        _tankSwapWalked = true;
        EncounterMoveTo(x, y, boss->GetPositionZ(), "taunt_return");
        return true;
    }
    _encounterTauntReturn = false;

    // A walk-out cast landed on the tank that holds the boss (the target walked out for the cast): this tank taunts the
    // boss at once, whatever the stacks, so the boss stays at its stand instead of following the target. The taunt
    // waits for the cast to land: a taunt during the cast breaks it.
    if (Player* holder = nullptr; Creature* const boss = WalkOutLandedOnTank(*policy, &holder))
        if (holder != me && tauntInfo && me->GetSpellHistory()->IsReady(tauntInfo) && me->IsWithinDistInMap(boss, TauntRangeYards)
            && me->IsWithinLOSInMap(boss))
            return tauntOff(boss, holder, holder->GetAuraCount(policy->TankSwap.Aura), "walk_out");

    // At half the swap's stacks or more this tank takes the boss only off a tank that carries the carried aura, which it
    // does whatever its own stacks: the boss must not follow the carrier out.
    bool const carrierSwapOnly = ownStacks * 2 >= policy->TankSwap.Stacks;

    // A swap waits for a hold cast to resolve: the cast of a boss, then its aura on a member.
    for (uint32 holdCast : policy->TankSwap.HoldCasts)
    {
        for (Creature* candidate : BotEncounter::EngagedBosses(me, *policy))
            for (CurrentSpellTypes const slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
                if (Spell const* const spell = candidate->GetCurrentSpell(slot); spell && spell->GetSpellInfo()->Id == holdCast)
                    return false;
        if (Group* const group = me->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource(); member && member->IsInMap(me) && member->HasAura(holdCast))
                    return false;
    }

    std::vector<Creature*> const engaged = BotEncounter::EngagedBosses(me, *policy);
    auto const stacksFor = [&](Player const* tank, Creature const* /*boss*/) -> uint32
    {
        return tank->GetAuraCount(policy->TankSwap.Aura);
    };

    // The boss whose tank carries the stacks (an encounter of several bosses: any of them).
    Creature* boss = nullptr;
    Player* holder = nullptr;
    uint32 holderStacks = 0;
    for (Creature* candidate : engaged)
    {
        Unit* const victim = ThreatVictimOf(candidate);
        Player* const tank = victim ? victim->ToPlayer() : nullptr;
        if (!tank || tank == me || !IsPartyMate(tank) || !sBotLfgMgr->IsPartyTank(tank))
            continue;
        uint32 const stacks = stacksFor(tank, candidate);
        bool const carrying = policy->Carried.Aura && tank->HasAura(policy->Carried.Aura);
        if (((stacks >= policy->TankSwap.Stacks && !carrierSwapOnly) || carrying) && stacks >= holderStacks)
        {
            boss = candidate;
            holder = tank;
            holderStacks = stacks;
        }
    }
    if (!boss)
        return false;

    // A taunt on charges (Torment) is ready only with a charge left: HasCooldown does not see a spent charge.
    if (!tauntInfo || !me->GetSpellHistory()->IsReady(tauntInfo) || !me->IsWithinDistInMap(boss, 30.0f) || !me->IsWithinLOSInMap(boss))
        return false;
    return tauntOff(boss, holder, holderStacks, "stacks");
}

Creature* BotAI::WalkOutLandedOnTank(BotEncounter::Policy const& policy, Player** holderOut) const
{
    for (Creature* boss : BotEncounter::EngagedBosses(me, policy))
    {
        Unit* const victim = ThreatVictimOf(boss);
        Player* const holder = victim ? victim->ToPlayer() : nullptr;
        if (!holder || !holder->IsAlive() || !holder->IsInMap(me) || !sBotLfgMgr->IsPartyTank(holder))
            continue;
        for (BotEncounter::WalkOutRule const& rule : policy.WalkOuts)
            if (rule.CasterEntry == boss->GetEntry() && holder->HasAura(rule.CastSpell, boss->GetGUID()))
            {
                if (holderOut)
                    *holderOut = holder;
                return boss;
            }
    }
    return nullptr;
}

bool BotAI::OtherTankCanTaunt(Creature* boss, uint32 withinMs) const
{
    Group* const group = me->GetGroup();
    if (!group)
        return false;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member == me || !member->IsAlive() || !member->IsInMap(me) || !sBotLfgMgr->IsPartyTank(member))
            continue;
        // A tank in taunt range, or one that walks into it before the cast lands (UpdateEncounterTankSwap brings it back
        // from an add); its walk counts at 70% of its run speed for the detours.
        bool const inRange = member->IsWithinDistInMap(boss, TauntRangeYards) && member->IsWithinLOSInMap(boss);
        float const reachYd = member->GetSpeed(MOVE_RUN) * 0.7f * float(withinMs) / 1000.0f;
        if (!inRange && member->GetExactDist2d(boss) > TauntRangeYards + reachYd)
            continue;
        // A tank that carries the encounter's carried aura walks it to its drop and takes no boss (UpdateEncounterTankSwap).
        if (BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(member); policy && policy->Carried.Aura
            && member->HasAura(policy->Carried.Aura))
            continue;
        uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(member, BotRotationDsl::DerivedSpell::Taunt);
        SpellInfo const* const info = taunt ? sSpellMgr->GetSpellInfo(taunt, member->GetMap()->GetDifficultyID()) : nullptr;
        if (info && (member->GetSpellHistory()->IsReady(info) || member->GetSpellHistory()->GetRemainingCooldown(info) <= Milliseconds(withinMs)))
            return true;
    }
    return false;
}

bool BotAI::UpdateEncounterIntercept()
{
    BotPerf::Scope const perfScope(BotPerf::Id::EncounterIntercept);
    auto release = [this]()
    {
        _encounterInterceptAdd.Clear();
        _encounterInterceptMoveMs = 0;
        return false;
    };

    Group* const group = me->GetGroup();
    if (!me->IsAlive() || !group || !me->IsInCombat() || sBotLfgMgr->IsPartyTank(me) || sBotRotationMgr->IsPartyHealer(me))
        return release();

    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me);
    if (!policy || policy->InterceptAdds.empty())
        return release();

    constexpr float InterceptSearchYards = 60.0f;
    std::vector<Creature*> adds;
    for (uint32 entry : policy->InterceptAdds)
    {
        std::list<Creature*> found;
        BotPerf::Timed(BotPerf::Id::EncounterCasterScan, [&] { me->GetCreatureListWithEntryInGrid(found, entry, InterceptSearchYards); });
        for (Creature* add : found)
            if (add->IsAlive())
                adds.push_back(add);
    }
    if (adds.empty())
        return release();
    std::sort(adds.begin(), adds.end(), [](Creature const* a, Creature const* b) { return a->GetGUID() < b->GetGUID(); });

    std::vector<Player*> members;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (member && member->IsAlive() && member->GetMap() == me->GetMap() && !sBotLfgMgr->IsPartyTank(member)
            && !sBotRotationMgr->IsPartyHealer(member))
            members.push_back(member);
    }

    // Every member computes the same assignment: each add, in guid order, takes the nearest member not yet taken.
    Creature* mine = nullptr;
    std::vector<Player*> taken;
    for (Creature* add : adds)
    {
        Player* best = nullptr;
        float bestDistance = 0.0f;
        for (Player* member : members)
        {
            if (std::find(taken.begin(), taken.end(), member) != taken.end())
                continue;
            float const distance = member->GetExactDist2d(add);
            if (!best || distance < bestDistance || (distance == bestDistance && member->GetGUID() < best->GetGUID()))
            {
                best = member;
                bestDistance = distance;
            }
        }
        if (!best)
            break;
        taken.push_back(best);
        if (best == me)
        {
            mine = add;
            break;
        }
    }
    if (!mine)
        return release();

    uint32 const now = getMSTime();
    if (_encounterInterceptAdd != mine->GetGUID())
    {
        _encounterInterceptAdd = mine->GetGUID();
        _encounterInterceptMoveMs = 0;
        BotEvent("Combat", "encounter", "intercept").Bot(me).UInt("encounter", policy->DungeonEncounterId)
            .UInt("entry", mine->GetEntry()).Str("add", mine->GetName()).Real("distance", me->GetExactDist2d(mine)).Emit();
    }
    if (!_encounterInterceptMoveMs || getMSTimeDiff(_encounterInterceptMoveMs, now) >= 300)
    {
        _encounterInterceptMoveMs = now ? now : 1;
        me->GetMotionMaster()->MovePoint(0, mine->GetPositionX(), mine->GetPositionY(), mine->GetPositionZ());
    }
    return true;
}

float BotAI::ArenaLimitAt(BotEncounter::Policy const& policy, float x, float y) const
{
    // A bot fighting an add stands where it reaches it, a few yards past the rim too (`AddArenaLimit`).
    float limit = policy.Arena.Radius;
    if (Unit* const victim = me->GetVictim(); victim && BotEncounter::IsPriorityAddInCombat(victim) && !BotEncounter::IsWalkingSpreadAdd(victim))
    {
        float const victimYd = std::hypot(victim->GetPositionX() - policy.Arena.X, victim->GetPositionY() - policy.Arena.Y);
        limit = BotEncounter::AddArenaLimit(limit, victimYd, victim->GetCombatReach(), me->GetCombatReach());
    }
    // A tank at the spot the guide places it at (`tank_at`), past the rim too, or on its last yards to it.
    if (std::hypot(x - policy.Arena.X, y - policy.Arena.Y) > limit && sBotLfgMgr->IsPartyTank(me))
    {
        constexpr float TankSpotNearYd = 6.0f;
        constexpr float TankSpotSlackYd = 1.5f;
        if (BotTankAt::Rule const* const spot = BotTankAt::SpotNear(policy.TankAts, x, y, TankSpotNearYd))
            limit = std::max(limit, std::hypot(spot->X - policy.Arena.X, spot->Y - policy.Arena.Y) + TankSpotSlackYd);
    }
    return limit;
}

float BotAI::ArenaYardsOf(WorldObject const* place) const
{
    BotEncounter::Policy const* const policy = me->GetGroup() ? BotEncounter::ActiveArena(me) : nullptr;
    return policy ? place->GetExactDist2d(policy->Arena.X, policy->Arena.Y) : 0.0f;
}

bool BotAI::UpdateEncounterArena()
{
    BotPerf::Scope const perfScope(BotPerf::Id::EncounterArena);
    BotEncounter::Policy const* const policy = me->IsAlive() && me->IsInCombat() && me->GetGroup() ? BotEncounter::ActiveArena(me) : nullptr;
    float const yd = policy ? std::hypot(me->GetPositionX() - policy->Arena.X, me->GetPositionY() - policy->Arena.Y) : 0.0f;
    if (!policy || yd <= ArenaLimitAt(*policy, me->GetPositionX(), me->GetPositionY()))
    {
        if (_encounterArenaOut)
            BotEvent("Combat", "encounter", "arena_in").Bot(me).Real("centre_yd", yd).Emit();
        _encounterArenaOut = false;
        return false;
    }

    // Back in on the bot's bearing from the centre, a few yards inside the rim.
    constexpr float InsideYd = 4.0f;
    float const angle = std::atan2(me->GetPositionY() - policy->Arena.Y, me->GetPositionX() - policy->Arena.X);
    float const radius = std::max(policy->Arena.Radius - InsideYd, 0.0f);
    float const x = policy->Arena.X + std::cos(angle) * radius;
    float const y = policy->Arena.Y + std::sin(angle) * radius;
    if (!_encounterArenaOut)
        BotEvent("Combat", "encounter", "arena_walk_in").Bot(me).UInt("encounter", policy->DungeonEncounterId)
            .Real("centre_yd", yd).Real("radius", policy->Arena.Radius).Real("spot_x", x).Real("spot_y", y).Emit();
    _encounterArenaOut = true;
    EncounterMoveTo(x, y, me->GetPositionZ(), "arena");
    return true;
}

/// The area of a creature that strikes at a touch. \a walked: as a walk that starts now meets one that stays about: where it is when the member can be there, with
/// the outer yards that hurt nobody as `Disk::Slack`; otherwise all of its way.
std::optional<BotGroundWalk::Disk> BotAI::TouchArea(BotHazard::Hazard const& hazard, bool walked) const
{
    if (!hazard.Source)
        return {};
    if (BotHazard::StaysAbout(hazard))
    {
        float x = 0.0f;
        float y = 0.0f;
        BotHazard::GetCentre(hazard, x, y);
        float fromYd = 0.0f, toYd = hazard.MoveLeftYd, slackYd = 0.0f;
        if (walked)
        {
            // The member's arrival is known to about this much.
            constexpr float SpreadSec = 0.75f;
            // Its next steps lead it this far at most while the member passes.
            constexpr float StepsYd = 1.0f;
            float const sec = me->GetExactDist2d(x, y) / std::max(1.0f, me->GetSpeed(MOVE_RUN));
            fromYd = std::min(toYd, hazard.MoveSpeed * std::max(0.0f, sec - SpreadSec));
            toYd = std::min(toYd, hazard.MoveSpeed * (sec + SpreadSec));
            slackYd = std::max(0.0f, hazard.SourceReach() + me->GetCombatReach() + BotHazard::COMBAT_TRIGGER_MARGIN - StepsYd);
        }
        float const midYd = (fromYd + toYd) * 0.5f;
        return BotGroundWalk::Disk{ x + hazard.MoveDirX * midYd, y + hazard.MoveDirY * midYd,
            hazard.Radius + hazard.SourceReach() + me->GetCombatReach() + BotHazard::COMBAT_TRIGGER_MARGIN + (toYd - fromYd) * 0.5f, slackYd };
    }
    if (hazard.ReachEntry && !hazard.Moving && !hazard.Frontal)
    {
        BotHazard::EscapeShape const shape = BotHazard::ShapeOf(me, hazard);
        return BotGroundWalk::Disk{ shape.X, shape.Y, shape.Radius + BotHazard::COMBAT_TRIGGER_MARGIN,
            BotHazard::COMBAT_TRIGGER_MARGIN - BotHazard::TOUCH_PASS_YD };
    }
    return {};
}

bool BotAI::InTouchReach(Player* bot, float x, float y)
{
    BotAI const* const ai = bot->IsInWorld() ? dynamic_cast<BotAI const*>(bot->GetAI()) : nullptr;
    if (!ai)
        return false;
    std::vector<BotGroundWalk::Disk> touches;
    for (BotHazard::Hazard const& hazard : BotHazard::CollectShared(bot, BotHazard::SEARCH_RANGE))
        if (std::optional<BotGroundWalk::Disk> const touch = ai->TouchArea(hazard))
            touches.push_back(*touch);
    return BotGroundWalk::Covered(x, y, touches);
}

bool BotAI::PassesTouch(BotHazard::Hazard const& hazard) const
{
    // The walk was planned from an earlier place and by whole corners: it may run this much nearer than planned.
    constexpr float DriftYd = 0.2f;
    std::optional<BotGroundWalk::Disk> touch = hazard.ReachEntry && !hazard.Moving && !BotHazard::StaysAbout(hazard) ? TouchArea(hazard) : std::nullopt;
    if (!touch || !me->isMoving() || !me->IsSplineEnabled() || !me->movespline->Initialized() || me->movespline->Finalized()
        || me->GetMotionMaster()->GetCurrentMovementGeneratorType() == EFFECT_MOTION_TYPE)
        return false;
    touch->Slack += DriftYd;
    std::vector<std::pair<float, float>> path{ { me->GetPositionX(), me->GetPositionY() } };
    auto const& points = me->movespline->_Spline();
    for (int32 i = std::max(me->movespline->_currentSplineIdx() + 1, points.first()); i <= points.last(); ++i)
        path.emplace_back(points.getPoint(i).x, points.getPoint(i).y);
    return BotGroundWalk::PassesBesideTouch(path, *touch);
}

std::optional<BotGroundWalk::Step> BotAI::EscapeBetweenTouches(float x, float y) const
{
    if (!me->GetMap()->IsDungeon())
        return {};
    std::vector<BotHazard::EscapeShape> shapes;
    std::vector<BotGroundWalk::Disk> touches;
    for (BotHazard::Hazard const& hazard : BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE))
        if (hazard.ReachEntry && !hazard.Moving && !BotHazard::StaysAbout(hazard))
            if (std::optional<BotGroundWalk::Disk> const touch = TouchArea(hazard))
            {
                shapes.push_back(BotHazard::ShapeOf(me, hazard));
                // One the bot stands in is left whichever way is the shortest out.
                if (me->GetExactDist2d(touch->X, touch->Y) > touch->Radius - touch->Slack)
                    touches.push_back(*touch);
            }
    if (!BotHazard::WayMeetsTouch(shapes, me->GetPositionX(), me->GetPositionY(), x, y))
        return {};
    std::optional<BotGroundWalk::Step> const way = BotGroundWalk::ClearWay(me->GetPositionX(), me->GetPositionY(), x, y, touches,
        { BotHazard::EDGE_MARGIN }, FloorWay());
    return way && way->Around ? way : std::nullopt;
}

bool BotAI::WalkMeetsGround(Player const* bot, float x, float y)
{
    BotAI const* const ai = bot->IsInWorld() ? dynamic_cast<BotAI const*>(bot->GetAI()) : nullptr;
    return ai && BotGroundWalk::InsideYards(bot->GetPositionX(), bot->GetPositionY(), x, y, ai->LastingGround(nullptr)) > 0.0f;
}

bool BotAI::EndsInGround(Player const* bot, float x, float y)
{
    BotAI const* const ai = bot->IsInWorld() ? dynamic_cast<BotAI const*>(bot->GetAI()) : nullptr;
    return ai && BotGroundWalk::Covered(x, y, ai->LastingGround(nullptr));
}

float BotAI::WayYards(Player const* bot, WorldObject const* centre)
{
    float const straightYd = bot->GetExactDist2d(centre);
    BotAI const* const ai = bot->IsInWorld() ? dynamic_cast<BotAI const*>(bot->GetAI()) : nullptr;
    return !ai ? straightYd : std::max(straightYd, BotGroundWalk::NextStep(bot->GetPositionX(), bot->GetPositionY(), centre->GetPositionX(),
        centre->GetPositionY(), ai->LastingGround(centre)).WayYd);
}

float BotAI::TouchYardsTo(Unit const* target, float bearing) const
{
    std::vector<BotGroundWalk::Disk> touches;
    for (BotHazard::Hazard const& hazard : BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE))
        if (std::optional<BotGroundWalk::Disk> const touch = hazard.Source != target ? TouchArea(hazard) : std::nullopt)
            touches.push_back(*touch);
    if (touches.empty() || BotGroundWalk::Covered(me->GetPositionX(), me->GetPositionY(), touches))
        return 0.0f;
    float const contactYd = target->GetCombatReach() + me->GetCombatReach() + CONTACT_DISTANCE;
    return BotGroundWalk::NextStep(me->GetPositionX(), me->GetPositionY(), target->GetPositionX() + std::cos(bearing) * contactYd,
        target->GetPositionY() + std::sin(bearing) * contactYd, touches).InsideYd;
}

std::optional<BotGroundWalk::Disk> BotAI::PartyCircleOf(Player const* bot)
{
    constexpr uint32 KeepMs = 1000;
    BotAI const* const ai = bot->IsInCombat() ? dynamic_cast<BotAI const*>(bot->GetAI()) : nullptr;
    if (!ai || !ai->_partyCircleMs || getMSTimeDiff(ai->_partyCircleMs, getMSTime()) > KeepMs)
        return {};
    return ai->_partyCircle;
}

std::vector<BotGroundWalk::Disk> BotAI::LastingGround(WorldObject const* except, bool walked) const
{
    std::vector<BotGroundWalk::Disk> ground;
    for (BotHazard::Hazard const& hazard : BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE))
    {
        if (std::optional<BotGroundWalk::Disk> const touch = hazard.Source != except ? TouchArea(hazard, walked) : std::nullopt)
        {
            ground.push_back(*touch);
            continue;
        }
        // An announced impact is ground until it lands, whoever casts it: a walk across it is turned back at its edge again and
        // again, and may stand in it as it lands.
        if (!BotHazard::IsImpactGround(hazard)
            && (!hazard.Source || hazard.Source == except || hazard.Frontal || hazard.Moving || hazard.HalfWidth > 0.0f || hazard.HasPoint
                || hazard.LandsAtMs || (!hazard.Source->IsAreaTrigger() && !hazard.Source->IsDynObject())))
            continue;
        // The area of a circle the whole party stands in is where a walk goes, not ground it goes round.
        if (BotSoakOrders::IsWholePartyCircle(me, hazard.SpellId) || BotSoakOrders::IsWholePartyCircle(me, hazard.TriggerSpellId))
            continue;
        BotHazard::EscapeShape const shape = BotHazard::ShapeOf(me, hazard);
        ground.push_back({ shape.X, shape.Y, shape.Radius });
    }
    return ground;
}

BotGroundWalk::Config BotAI::FloorWay() const
{
    BotGroundWalk::Config way;
    if (BotEncounter::Policy const* const policy = me->IsInCombat() && me->GetGroup() ? BotEncounter::ActiveArena(me) : nullptr)
    {
        way.Bound = { policy->Arena.X, policy->Arena.Y, std::max(1.0f, policy->Arena.Radius - BotGroundWalk::FLOOR_RIM_YD) };
        way.OutsideCostYd = BotGroundWalk::OFF_FLOOR_COST_YD;
    }
    return way;
}

bool BotAI::InLastingGround(float x, float y) const
{
    std::vector<BotGroundWalk::Disk> ground = LastingGround(nullptr);
    for (BotGroundWalk::Disk& disk : ground)
        disk.Radius += BotHazard::CLOSE_RELEASE_MARGIN;
    return BotGroundWalk::Covered(x, y, ground);
}

void BotAI::EndOffGround(float& x, float& y, float& z, float maxYd) const
{
    std::vector<BotGroundWalk::Disk> ground = LastingGround(nullptr);
    for (BotGroundWalk::Disk& disk : ground)
        disk.Radius += BotHazard::CLOSE_RELEASE_MARGIN;
    auto const place = BotGroundWalk::DryPlace(x, y, me->GetPositionX(), me->GetPositionY(), ground, maxYd);
    if (!place || (place->first == x && place->second == y))
        return;
    constexpr float FloorYd = 3.0f;
    float floor = z;
    me->UpdateAllowedPositionZ(place->first, place->second, floor);
    if (std::fabs(floor - z) > FloorYd)
        return;
    x = place->first;
    y = place->second;
    z = floor;
}

/// Whether the straight way from \a me to (\a x, \a y) leads within \a lookYd through what a creature that strikes at a touch hits; none that \a me stands in already.
static bool MeetsTouch(Player const* me, float x, float y, std::vector<BotGroundWalk::Disk> const& ground, float lookYd)
{
    std::vector<BotGroundWalk::Disk> touches;
    for (BotGroundWalk::Disk const& disk : ground)
        if (float const strikeYd = disk.Radius - disk.Slack; disk.Slack > 0.0f && me->GetExactDist2d(disk.X, disk.Y) > strikeYd)
            touches.push_back({ disk.X, disk.Y, strikeYd });
    float const mx = me->GetPositionX(), my = me->GetPositionY(), share = std::min(1.0f, lookYd / std::max(0.1f, me->GetExactDist2d(x, y)));
    return BotGroundWalk::InsideYards(mx, my, mx + (x - mx) * share, my + (y - my) * share, touches) > 0.0f;
}

BotGroundWalk::GroundLeg BotAI::WalkPastGround(float& x, float& y, float& z, char const* caller, uint32 holdMaxMs)
{
    using BotGroundWalk::GroundLeg;
    constexpr float LookYd = BotGroundWalk::LOOK_YD;
    constexpr float LegReachedYd = 1.0f;
    constexpr uint32 LegKeepMs = 3000;
    constexpr float CrossMaxYd = 20.0f;
    constexpr float DetourShare = 1.5f;         // a leg whose own path is this much longer than its line leads round a wall
    constexpr uint32 LogMs = 2000;
    if (!me->GetMap()->IsDungeon())
        return GroundLeg::Clear;
    std::vector<BotGroundWalk::Disk> ground = LastingGround(nullptr, true);
    float const mx = me->GetPositionX(), my = me->GetPositionY();
    std::erase_if(ground, [&](BotGroundWalk::Disk const& disk) { return std::hypot(disk.X - mx, disk.Y - my) > disk.Radius + LookYd; });
    if (ground.empty())
        return GroundLeg::Clear;
    // The escape starts this far off an area's edge.
    std::vector<BotGroundWalk::Disk> rim = ground;
    for (BotGroundWalk::Disk& disk : rim)
        disk.Radius += BotHazard::COMBAT_TRIGGER_MARGIN;
    // Creatures that strike at a touch stand closer together than two such edges: the gap between their reaches is a way too.
    std::vector<BotGroundWalk::Disk> const touchRim = BotGroundWalk::WithoutSlack(ground, BotHazard::COMBAT_TRIGGER_MARGIN);

    uint32 const now = getMSTime();
    float const toX = x, toY = y;
    if (_groundLeg.Ms && getMSTimeDiff(_groundLeg.Ms, now) < LegKeepMs && std::hypot(_groundLeg.ToX - toX, _groundLeg.ToY - toY) <= 1.0f
        && std::hypot(_groundLeg.X - mx, _groundLeg.Y - my) > LegReachedYd
        && BotGroundWalk::InsideYards(mx, my, _groundLeg.X, _groundLeg.Y, _groundLeg.Between ? touchRim : rim) <= 0.0f)
    {
        x = _groundLeg.X;
        y = _groundLeg.Y;
        z = _groundLeg.Z;
        return GroundLeg::Round;
    }
    _groundLeg.Ms = 0;
    if (std::hypot(_groundLeg.ToX - toX, _groundLeg.ToY - toY) > 1.0f)
        _groundLeg.Starts.clear();
    _groundLeg.ToX = toX;
    _groundLeg.ToY = toY;

    PathGenerator path(me);
    if (!path.CalculatePath(x, y, z, false) || (path.GetPathType() & PATHFIND_NOPATH))
        return GroundLeg::Clear;
    auto const cornersOf = [mx, my](PathGenerator const& walked)
    {
        std::vector<std::pair<float, float>> points;
        points.reserve(walked.GetPath().size() + 1);
        points.emplace_back(mx, my);
        for (G3D::Vector3 const& point : walked.GetPath())
            points.emplace_back(point.x, point.y);
        return points;
    };
    BotGroundWalk::PathMeets meets = BotGroundWalk::FirstGround(cornersOf(path), rim, LookYd, BotHazard::CLOSE_RELEASE_MARGIN - BotHazard::COMBAT_TRIGGER_MARGIN);
    if (!meets.Meets)
        return GroundLeg::Clear;
    // The path stops short of an end that lies off the ground: the ground is behind the member there.
    if (!meets.HasExit && !BotGroundWalk::Covered(toX, toY, rim))
    {
        meets.HasExit = true;
        meets.X = toX;
        meets.Y = toY;
    }

    bool hasRound = false;
    bool between = false;
    BotGroundWalk::Step leg;
    // Ground that is crossed before it ticks takes nothing: no way round it is shorter.
    bool const free = meets.HasExit && std::hypot(meets.X - mx, meets.Y - my) <= CrossMaxYd && !MeetsTouch(me, meets.X, meets.Y, ground, LookYd)
        && BotGroundCross::LossPct(me, meets.X, meets.Y, nullptr) <= 0.0f;
    if (meets.HasExit && !free)
    {
        std::vector<BotGroundWalk::Disk> keepOut = ground;
        BotWayOrders::AddStandingReach(me, meets.X, meets.Y, keepOut);
        leg = BotGroundWalk::WalkRound(mx, my, meets.X, meets.Y, keepOut, { BotHazard::CLOSE_RELEASE_MARGIN }, FloorWay());
        between = BotGroundWalk::HasSlack(ground) && BotGroundWalk::InsideYards(mx, my, leg.X, leg.Y, rim) > 0.0f;
        std::vector<BotGroundWalk::Disk> const edge = BotGroundWalk::FromWithinRim(between ? touchRim : rim, ground, mx, my);
        float const legYd = std::hypot(leg.X - mx, leg.Y - my);
        // The start may lie within the wider margin: the leg itself keeps out of the escape's, and one that starts within that comes no nearer.
        if (legYd >= 1.0f && !BotGroundWalk::LeadsBack(_groundLeg.Starts, leg.X, leg.Y)
            && BotGroundWalk::InsideYards(mx, my, leg.X, leg.Y, edge) <= 0.0f)
        {
            // The floor is looked for from the navmesh's own height: from the member's, the one below a rising staircase is found first.
            constexpr float FloorBoxYd = 3.0f;
            float const riseYd = std::max(3.0f, legYd * 0.5f);
            float const meshZ = BotSteer::NavFloorZ(me->GetMap(), me->GetPhaseShift(), leg.X, leg.Y, me->GetPositionZ(), FloorBoxYd, riseYd);
            bool const onMesh = std::isfinite(meshZ);
            float legZ = onMesh ? meshZ : me->GetPositionZ();
            me->UpdateAllowedPositionZ(leg.X, leg.Y, legZ);
            PathGenerator own(me);
            if (onMesh && std::fabs(legZ - meshZ) <= BotSteer::SURFACE_LIFT_YD && std::fabs(legZ - me->GetPositionZ()) <= riseYd && own.CalculatePath(leg.X, leg.Y, legZ, false)
                && !(own.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_SHORTCUT))
                && own.GetPathLength() <= legYd * DetourShare + 1.0f && BotGroundWalk::PathClear(cornersOf(own), edge))
            {
                hasRound = true;
                x = leg.X;
                y = leg.Y;
                z = legZ;
            }
        }
    }
    if (hasRound)
    {
        _groundLeg.Ms = now ? now : 1;
        _groundLeg.Starts.emplace_back(mx, my);
        _groundLeg.X = x;
        _groundLeg.Y = y;
        _groundLeg.Z = z;
        _groundLeg.Between = between;
        _groundLeg.HoldMs = 0;
    }
    else if (free)
        _groundLeg.HoldMs = 0;
    else
    {
        if (!_groundLeg.HoldMs || getMSTimeDiff(_groundLeg.HoldSeenMs, now) > GROUND_HOLD_GAP_MS)
            _groundLeg.HoldMs = now ? now : 1;
        _groundLeg.HoldSeenMs = now;
    }
    float const exitYd = meets.HasExit ? std::hypot(meets.X - mx, meets.Y - my) : -1.0f;
    GroundLeg const answer = free ? GroundLeg::Cross : BotGroundWalk::AtGround(hasRound, _groundLeg.HoldMs ? getMSTimeDiff(_groundLeg.HoldMs, now) : 0, holdMaxMs,
        meets.HasExit && BotGroundWalk::CrossYards(meets.MeetsYd, exitYd) <= CrossMaxYd);
    if (answer == GroundLeg::Cross)
    {
        _groundLeg.Starts.clear();
        _groundLeg.CrossMs = now ? now : 1;
        _groundLeg.CrossX = meets.X;
        _groundLeg.CrossY = meets.Y;
    }
    // Who waits at the rim crosses nothing: the escape takes it out of what it stands in.
    else if (answer == GroundLeg::Hold)
        _groundLeg.CrossMs = 0;
    if (_groundLeg.Logged != answer || !_groundLeg.LogMs || getMSTimeDiff(_groundLeg.LogMs, now) >= LogMs)
    {
        _groundLeg.Logged = answer;
        _groundLeg.LogMs = now ? now : 1;
        BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", answer == GroundLeg::Round ? "walk_round" : answer == GroundLeg::Hold ? "walk_hold" : "walk_cross")
            .Str("caller", caller).UInt("areas", uint32(ground.size())).Real("meets_yd", meets.MeetsYd).Real("exit_yd", exitYd)
            .Real("way_yd", hasRound ? leg.WayYd : -1.0f).UInt("held_ms", _groundLeg.HoldMs ? getMSTimeDiff(_groundLeg.HoldMs, now) : 0)
            .Real("end_x", toX).Real("end_y", toY).Real("leg_x", x).Real("leg_y", y).Emit();
    }
    if (answer == GroundLeg::Hold)
        BotInstanceLog::Because("ground_area");
    return answer;
}

bool BotAI::UpdateMeleeGroundWalk(Unit* target, float bearing)
{
    if (!me->GetMap()->IsDungeon())
        return false;
    uint32 const now = getMSTime();
    bool const walking = _meleeGroundWalkMs && me->isMoving();
    if (walking && getMSTimeDiff(_meleeGroundWalkMs, now) < 300)
        return true;
    std::vector<BotGroundWalk::Disk> ground = LastingGround(target, true);
    if (ground.empty())
        return false;
    bool const inReach = me->IsWithinMeleeRange(target);
    float contactYd = target->GetCombatReach() + me->GetCombatReach() + CONTACT_DISTANCE;
    // The edge of melee reach where the ground covers the place next to the target, as the chase takes it.
    if (float const farYd = me->GetMeleeRange(target) - 0.75f; farYd > contactYd
        && BotGroundWalk::Covered(target->GetPositionX() + std::cos(bearing) * contactYd, target->GetPositionY() + std::sin(bearing) * contactYd, ground)
        && !BotGroundWalk::Covered(target->GetPositionX() + std::cos(bearing) * farYd, target->GetPositionY() + std::sin(bearing) * farYd, ground))
        contactYd = farYd;
    float const x = target->GetPositionX() + std::cos(bearing) * contactYd;
    float const y = target->GetPositionY() + std::sin(bearing) * contactYd;
    // Where every way leads through a creature that strikes at a touch a member other than the tank waits for one to open.
    constexpr uint32 TouchWaitMs = 8000;
    bool const waits = !sBotLfgMgr->IsPartyTank(me);
    auto const holds = [&]()
    {
        if (me->isMoving())
        {
            me->GetMotionMaster()->MoveIdle();
            me->StopMoving();
        }
        _meleeGroundWalkMs = now ? now : 1;
        return true;
    };
    if (!BotGroundWalk::PlansStraight(me->GetExactDist2d(x, y)))
    {
        // The chase goes round ledges and walls on its way there: the leg goes round the ground its navmesh path meets.
        float legX = x, legY = y, legZ = target->GetPositionZ();
        bool const touch = waits && MeetsTouch(me, x, y, ground, BotGroundWalk::LOOK_YD);
        BotGroundWalk::GroundLeg const answer = WalkPastGround(legX, legY, legZ, "chase", touch ? TouchWaitMs : 0);
        if (answer == BotGroundWalk::GroundLeg::Hold && touch && getMSTimeDiff(_groundLeg.HoldMs, now) < TouchWaitMs)
            return holds();
        if (answer != BotGroundWalk::GroundLeg::Round)
            return false;
        _meleeGroundWalkMs = now ? now : 1;
        me->GetMotionMaster()->MovePoint(0, legX, legY, legZ);
        return true;
    }
    bool const touch = MeetsTouch(me, x, y, ground, BotGroundWalk::LOOK_YD);
    float const lossPct = touch ? BotGroundCross::DEADLY_PCT : BotGroundCross::LossPct(me, x, y, target);
    float const straightYd = me->GetExactDist2d(x, y);
    auto const note = [&](char const* what, float wayYd, float insideYd, float straightInsideYd)
    {
        if (_meleeGroundWalkLogMs && getMSTimeDiff(_meleeGroundWalkLogMs, now) < 2000)
            return;
        _meleeGroundWalkLogMs = now ? now : 1;
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", what).Str("target", target->GetName()).UInt("entry", target->GetEntry())
            .Real("way_yd", wayYd).Real("inside_yd", insideYd).Real("straight_inside_yd", straightInsideYd).Real("straight_yd", straightYd)
            .Real("loss_pct", lossPct).Bool("in_reach", inReach).Emit();
    };
    auto const walksTo = [&](float toX, float toY)
    {
        float toZ = me->GetPositionZ();
        me->UpdateAllowedPositionZ(toX, toY, toZ);
        if (std::fabs(toZ - me->GetPositionZ()) > 3.0f)
            return false;
        _meleeGroundWalkMs = now ? now : 1;
        // The walk under way ends there: a new one would only stop it.
        if (!walking || !me->movespline->Initialized() || me->movespline->Finalized()
            || std::hypot(me->movespline->FinalDestination().x - toX, me->movespline->FinalDestination().y - toY) > 0.5f)
            me->GetMotionMaster()->MovePoint(0, toX, toY, toZ);
        return true;
    };
    // Straight through: the escape lets the walk go on (`_groundLeg`).
    auto const crosses = [&](float straightInsideYd)
    {
        if (!walksTo(x, y))
            return false;
        _groundLeg.CrossMs = now ? now : 1;
        _groundLeg.CrossX = x;
        _groundLeg.CrossY = y;
        note("ground_cross", straightYd, straightInsideYd, straightInsideYd);
        return true;
    };
    std::vector<BotGroundWalk::Disk> wide = ground;
    for (BotGroundWalk::Disk& disk : wide)
        disk.Radius += BotHazard::CLOSE_RELEASE_MARGIN;
    bool const endsDry = !BotGroundWalk::Covered(x, y, ground);
    if (float const insideYd = BotGroundWalk::InsideYards(me->GetPositionX(), me->GetPositionY(), x, y, wide); insideYd > 0.0f)
    {
        if (lossPct <= 0.0f && endsDry)
            return crosses(insideYd);
        // One that strikes its target from here takes a better place only along the ring round it: the way round the ground may lead out of
        // the pack, and no place is worth a tick.
        if (inReach)
        {
            if (std::optional<std::pair<float, float>> const ring = BotGroundCross::AlongRing(target->GetPositionX(), target->GetPositionY(), contactYd,
                me->GetPositionX(), me->GetPositionY(), bearing, wide); ring && walksTo(ring->first, ring->second))
            {
                note("ground_ring", me->GetExactDist2d(ring->first, ring->second), 0.0f, insideYd);
                return true;
            }
            note("ground_stay", 0.0f, 0.0f, insideYd);
            return holds();
        }
    }
    BotWayOrders::AddStandingReach(me, x, y, ground);
    // Off the areas' edges, where an escape would take the bot back the way it came; between two areas that lie close, nearer.
    BotGroundWalk::Step const leg = BotGroundWalk::WalkRound(me->GetPositionX(), me->GetPositionY(), x, y, ground,
        { BotHazard::CLOSE_RELEASE_MARGIN, BotHazard::EDGE_MARGIN }, FloorWay());
    if (waits && MeetsTouch(me, leg.X, leg.Y, ground, BotGroundWalk::LOOK_YD))
    {
        if (!_groundLeg.HoldMs || getMSTimeDiff(_groundLeg.HoldSeenMs, now) > GROUND_HOLD_GAP_MS)
            _groundLeg.HoldMs = now ? now : 1;
        _groundLeg.HoldSeenMs = now;
        if (getMSTimeDiff(_groundLeg.HoldMs, now) < TouchWaitMs)
            return holds();
    }
    // A leg shorter than half a yard is no walk; a way that crosses as much as the straight line saves nothing.
    if (!leg.Around || leg.InsideYd >= leg.StraightInsideYd || me->GetExactDist2d(leg.X, leg.Y) < 0.5f)
        return false;
    if (endsDry && BotGroundCross::Through(lossPct, me->GetHealthPct(), leg.WayYd - straightYd))
        return crosses(leg.StraightInsideYd);
    if (!walksTo(leg.X, leg.Y))
        return false;
    note("ground_walk", leg.WayYd, leg.InsideYd, leg.StraightInsideYd);
    return true;
}

void BotAI::MoveIntoSoak(WorldObject const* centre, float offsetYd, float keepYd, float startYd, bool straight, BotGroundWalk::Disk const& bound)
{
    float const centreYd = me->GetExactDist2d(centre);
    if (centreYd <= keepYd || (!_encounterSoakWalking && centreYd <= startYd))
    {
        _encounterSoakWalking = false;
        if (me->isMoving())
            me->StopMoving();
        return;
    }
    uint32 const now = getMSTime();
    // The next leg follows at once when the last one has ended.
    if (_encounterSoakMoveMs && getMSTimeDiff(_encounterSoakMoveMs, now) < (me->isMoving() ? 500u : 100u))
        return;
    _encounterSoakMoveMs = now ? now : 1;
    _encounterSoakWalking = true;
    float const angle = centre->GetAbsoluteAngle(me);
    float const x = centre->GetPositionX() + offsetYd * std::cos(angle);
    float const y = centre->GetPositionY() + offsetYd * std::sin(angle);
    float z = centre->GetPositionZ();
    me->UpdateAllowedPositionZ(x, y, z);
    float dx = x, dy = y, dz = z;
    // The hazard escape waits while a member soaks, so the walk itself goes round the lasting ground areas between it and the circle.
    BotGroundWalk::Config way;
    way.Bound = bound;
    std::vector<BotGroundWalk::Disk> const ground = LastingGround(centre, true);
    // Outside a circle that stands and is the way's bound each second hurts: a touch, which throws the member back, counts for the seconds it
    // costs, and nothing is waited for.
    bool const hurtsOutside = bound.Radius > 0.0f && centre->IsAreaTrigger() && !BotGroundWalk::Covered(me->GetPositionX(), me->GetPositionY(), { bound });
    constexpr float ThrownCostYd = 30.0f;
    if (hurtsOutside)
        way.InsideCostYd = ThrownCostYd;
    BotGroundWalk::Step const leg = BotGroundWalk::WalkRound(me->GetPositionX(), me->GetPositionY(), x, y, ground, { 0.0f }, way);
    // A creature that strikes at a touch and closes every way passes first, for as long as the circle leaves time for the walk.
    if (!straight && !hurtsOutside && MeetsTouch(me, leg.X, leg.Y, ground, BotGroundWalk::LOOK_YD))
    {
        constexpr uint32 PassMs = 1500;
        if (!_groundLeg.HoldMs || getMSTimeDiff(_groundLeg.HoldSeenMs, now) > GROUND_HOLD_GAP_MS)
            _groundLeg.HoldMs = now ? now : 1;
        _groundLeg.HoldSeenMs = now;
        if (getMSTimeDiff(_groundLeg.HoldMs, now) < PassMs)
        {
            if (me->isMoving())
                me->StopMoving();
            return;
        }
    }
    if (leg.Around)
    {
        dx = leg.X;
        dy = leg.Y;
        dz = me->GetPositionZ();
        me->UpdateAllowedPositionZ(dx, dy, dz);
    }
    if (_encounterSoakWalkLogMs != _encounterSoakMoveMs && leg.StraightInsideYd > 0.0f
        && (!_encounterSoakWalkLogMs || getMSTimeDiff(_encounterSoakWalkLogMs, now) >= 2000))
    {
        _encounterSoakWalkLogMs = _encounterSoakMoveMs;
        BotEvent("Combat", "encounter", "soak").Bot(me).Str("role", "walk").Real("distance", me->GetExactDist2d(centre)).Bool("around", leg.Around)
            .Real("way_yd", leg.WayYd).Real("inside_yd", leg.InsideYd).Real("straight_inside_yd", leg.StraightInsideYd).Emit();
    }
    // What strikes at a touch throws the walker away from the circle: the straight way through it is the longer one.
    if (straight && !(leg.Around && MeetsTouch(me, x, y, ground, BotGroundWalk::LOOK_YD)))
    {
        dx = x;
        dy = y;
        dz = z;
    }
    else
        BotEncounter::DetourFor(me, dx, dy, dz, true, ArenaYardsOf(centre));
    // With hardly more time than the walk takes, a cast that holds the feet is given up: the walk starts only as it ends.
    if (straight && me->IsMovementPreventedByCasting())
        me->InterruptNonMeleeSpells(false);
    if (UseWalkAbility(dx, dy, dz, "soak") != 2)
        me->GetMotionMaster()->MovePoint(0, dx, dy, dz);
}

bool BotAI::StandInSoak(WorldObject const* centre, float radius, std::vector<BotHazard::Hazard> const& hazards)
{
    // An area ends this far past its own radius and the member's reach: its areatrigger holds neither then.
    constexpr float GroundMarginYd = 0.5f;
    // Beside a creature that strikes at a touch the member stands this near the centre, as far as it is clear there.
    constexpr float NearShare = 0.75f;
    bool touches = false;
    std::vector<BotSoakPlan::GroundArea> ground;
    for (BotHazard::Hazard const& hazard : hazards)
    {
        // The escape leaves a creature that strikes at a touch: a spot in its reach is walked to and left again and again.
        if (std::optional<BotGroundWalk::Disk> const touch = hazard.Source != centre ? TouchArea(hazard) : std::nullopt)
        {
            ground.push_back({ touch->X, touch->Y, touch->Radius + GroundMarginYd });
            touches = true;
            continue;
        }
        if (!hazard.Source || hazard.HasPoint || hazard.Moving || !BotHazard::IsLastingGround(hazard)
            || BotSoakOrders::IsWholePartyCircle(me, hazard.SpellId) || BotSoakOrders::IsWholePartyCircle(me, hazard.TriggerSpellId))
            continue;
        BotHazard::EscapeShape const shape = BotHazard::ShapeOf(me, hazard);
        ground.push_back({ shape.X, shape.Y, shape.Radius + GroundMarginYd });
    }
    std::vector<BotSoakPlan::GroundArea> holds;
    for (BotHazard::HoldArea const& area : BotHazard::HoldingGround(me, centre, radius))
        holds.push_back({ area.X, area.Y, area.Radius });
    // One a melee member would leave its victim for is no place to fight from.
    if (Unit const* const victim = me->GetVictim(); victim && ResolveCombatPosture(me) == CombatPosture::Melee)
        std::erase_if(holds, [this, victim](BotSoakPlan::GroundArea const& area)
            { return victim->GetExactDist2d(area.X, area.Y) > me->GetMeleeRange(victim) + area.Radius * 0.5f; });
    // The pushes of a storm carry a member this far while it stands in the circle: a spot nearer the rim ends past it.
    constexpr float PushedYd = 3.0f;
    std::optional<BotSoakPlan::GroundArea> floor;
    if (BotEncounter::Policy const* const policy = me->GetGroup() ? BotEncounter::ActiveArena(me) : nullptr)
        floor = BotSoakPlan::GroundArea{ policy->Arena.X, policy->Arena.Y, std::max(policy->Arena.Radius - PushedYd, 0.0f) };
    std::optional<std::pair<float, float>> const stand = BotSoakPlan::CircleStandNear(centre->GetPositionX(), centre->GetPositionY(), radius,
        touches ? radius * NearShare : radius, ground, holds, { me->GetPositionX(), me->GetPositionY() }, _soakStand, floor);
    if (!stand)
    {
        _soakStand.reset();
        return false;
    }
    auto const [spotX, spotY] = *stand;
    bool const walks = me->GetExactDist2d(spotX, spotY) > 0.5f;
    if (walks && (!_soakStand || std::hypot(_soakStand->first - spotX, _soakStand->second - spotY) > 1.0f))
        BotEvent("Combat", "encounter", "soak").Bot(me).Str("role", "stand").Real("distance", me->GetExactDist2d(centre))
            .Real("spot_x", spotX).Real("spot_y", spotY).UInt("areas", uint32(ground.size()))
            .Bool("clear", std::none_of(ground.begin(), ground.end(), [spotX, spotY](BotSoakPlan::GroundArea const& area)
                { return std::hypot(spotX - area.X, spotY - area.Y) <= area.Radius; }))
            .Bool("held", std::any_of(holds.begin(), holds.end(), [spotX, spotY](BotSoakPlan::GroundArea const& area)
                { return std::hypot(spotX - area.X, spotY - area.Y) <= area.Radius; })).Emit();
    _soakStand = stand;
    _encounterSoakWalking = false;
    // The way there goes round what strikes at a touch and stays in the circle; a creature that comes across it passes first.
    BotGroundWalk::Config way;
    way.Bound = { centre->GetPositionX(), centre->GetPositionY(), radius };
    BotGroundWalk::Step const leg = BotGroundWalk::NextStep(me->GetPositionX(), me->GetPositionY(), spotX, spotY, LastingGround(centre), way);
    if (!walks || BotHazard::WalkMeetsWanderer(me, BotHazard::WithoutStayers(hazards), leg.X, leg.Y))
    {
        if (me->isMoving())
            me->StopMoving();
        return true;
    }
    uint32 const now = getMSTime();
    if (_encounterSoakMoveMs && getMSTimeDiff(_encounterSoakMoveMs, now) < (me->isMoving() ? 500u : 100u))
        return true;
    _encounterSoakMoveMs = now ? now : 1;
    float z = me->GetPositionZ();
    me->UpdateAllowedPositionZ(leg.X, leg.Y, z);
    me->GetMotionMaster()->MovePoint(0, leg.X, leg.Y, z);
    return true;
}

bool BotAI::StandOffTouch(WorldObject const* centre, float radius, std::vector<BotHazard::Hazard> const& hazards, bool straight)
{
    std::vector<BotSoakPlan::GroundArea> touches;
    for (BotHazard::Hazard const& hazard : hazards)
        if (std::optional<BotGroundWalk::Disk> const touch = hazard.Source != centre ? TouchArea(hazard) : std::nullopt)
            touches.push_back({ touch->X, touch->Y, touch->Radius });
    std::optional<std::pair<float, float>> const stand = BotSoakPlan::ClearOfTouch(centre->GetPositionX(), centre->GetPositionY(), radius, touches,
        BotHazard::COMBAT_TRIGGER_MARGIN, { me->GetPositionX(), me->GetPositionY() }, _soakStand);
    if (!stand)
    {
        _soakStand.reset();
        return false;
    }
    auto const [spotX, spotY] = *stand;
    BotGroundWalk::Step const leg = BotGroundWalk::NextStep(me->GetPositionX(), me->GetPositionY(), spotX, spotY, LastingGround(centre));
    if (me->GetExactDist2d(spotX, spotY) > 0.5f && (!_soakStand || std::hypot(_soakStand->first - spotX, _soakStand->second - spotY) > 1.0f))
        BotEvent("Combat", "encounter", "soak").Bot(me).Str("role", "off_touch").Real("distance", me->GetExactDist2d(centre)).Real("spot_x", spotX)
            .Real("spot_y", spotY).UInt("areas", uint32(touches.size())).Bool("around", leg.Around).Real("inside_yd", leg.InsideYd)
            .Real("straight_inside_yd", leg.StraightInsideYd).Bool("straight", straight).Emit();
    _soakStand = stand;
    _encounterSoakWalking = false;
    if (me->GetExactDist2d(spotX, spotY) <= 0.5f)
    {
        if (me->isMoving())
            me->StopMoving();
        return true;
    }
    uint32 const now = getMSTime();
    if (_encounterSoakMoveMs && getMSTimeDiff(_encounterSoakMoveMs, now) < (me->isMoving() ? 500u : 100u))
        return true;
    _encounterSoakMoveMs = now ? now : 1;
    float x = straight ? spotX : leg.X;
    float y = straight ? spotY : leg.Y;
    float z = me->GetPositionZ();
    me->UpdateAllowedPositionZ(x, y, z);
    if (!straight)
        BotEncounter::DetourFor(me, x, y, z, true, ArenaYardsOf(centre));
    me->GetMotionMaster()->MovePoint(0, x, y, z);
    return true;
}

Optional<bool> BotAI::ExecuteSoakOrder()
{
    Group const* const group = me->GetGroup();
    if (!group)
        return {};
    struct Mine
    {
        uint64 Id = 0;
        BotOrder::OrderState State = BotOrder::OrderState::Issued;
        ObjectGuid Caster;
        ObjectGuid Centre;
        uint32 Spell = 0;
        uint32 LandMs = 0;
        float Radius = 0.0f;
        uint8 Rank = 0;
        uint8 Planned = 0;
        bool Marked = false;
        bool Side = false;
        float SideX = 0.0f;
        float SideY = 0.0f;
        uint32 Shell = 0;
        float OutsideYd = 0.0f;
        float WholeX = 0.0f;
        float WholeY = 0.0f;
        float WholeYd = 0.0f;
    };
    _shellDue = 0;
    Optional<Mine> mine;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return {};
        BotSoakPlan::Lane lane = controller->SoakLane();
        if (!lane.Planned(group->GetGUID()))
            return {};
        if (BotOrder::Order const* const order = lane.OpenOrderOf(me->GetGUID()))
            mine = Mine{ order->Id, order->State, order->Soak.Caster, order->Target, order->Spell, order->Soak.LandMs,
                order->Soak.Radius, order->Soak.Rank, order->Soak.Planned, order->Soak.Marked, order->Soak.Side, order->Soak.X, order->Soak.Y,
                order->Soak.Shell, order->Soak.OutsideYd, order->Soak.WholeX, order->Soak.WholeY, order->Soak.WholeYd };
    }
    if (!mine)
        return false;

    uint32 const now = getMSTime();
    // The centre is the marked member, the casting creature, or the areatrigger of an areatrigger rule.
    WorldObject* const centre = mine->Marked ? me : ObjectAccessor::GetWorldObject(*me, mine->Centre);
    Unit const* const centreUnit = centre ? centre->ToUnit() : nullptr;
    bool const centreGone = !centre || !centre->IsInWorld() || (centreUnit && !centreUnit->IsAlive())
        || (centre->IsAreaTrigger() && centre->ToAreaTrigger()->IsRemoved());
    float const distance = centre ? me->GetExactDist2d(centre) : 0.0f;

    // The executor's check, on every tick until the bot stands in the circle: the reasons it cannot carry the order out
    // before the cast lands. A soaker still outside the circle that can no longer reach it in the time left refuses, so
    // the controller gives the soak to a member that can.
    bool const inside = mine->Marked || (centre && distance <= mine->Radius);
    BotOrder::Reason refusal = BotOrder::Reason::None;
    BotSoakPlan::Config const soakConfig;
    SpellInfo const* const shell = mine->Side && mine->Shell ? sSpellMgr->GetSpellInfo(mine->Shell, DIFFICULTY_NONE) : nullptr;
    bool const needsShell = shell && !me->HasAura(mine->Shell);
    std::pair<float, float> const shellWait = needsShell
        ? BotSoakPlan::ShellWait(mine->WholeX, mine->WholeY, mine->WholeYd, mine->SideX, mine->SideY, soakConfig) : std::pair<float, float>();
    BotSoakPlan::ShellStep shellStep;
    if (needsShell)
    {
        BotSoakPlan::ShellWay way;
        way.ToWaitYd = me->GetExactDist2d(shellWait.first, shellWait.second);
        way.OutYd = std::hypot(mine->SideX - shellWait.first, mine->SideY - shellWait.second);
        way.OutsideYd = mine->OutsideYd;
        way.RunSpeed = me->GetSpeed(MOVE_RUN);
        way.RemainingMs = int32(BotOrder::Diff(mine->LandMs, now));
        way.ShellMs = uint32(std::max(shell->GetMaxDuration(), 0));
        // Its own cast that has not ended gives its global cooldown back as it is broken off.
        Spell const* const own = me->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        way.BusyMs = own && own->getState() == SPELL_STATE_PREPARING ? 0 : uint32(std::max<int64>(me->GetSpellHistory()->GetRemainingGlobalCooldown(shell).count(), 0));
        way.Ready = me->GetSpellHistory()->IsReady(shell) && !(shell->ExcludeTargetAuraSpell && me->HasAura(shell->ExcludeTargetAuraSpell));
        shellStep = BotSoakPlan::StepOfShell(way, soakConfig);
    }
    if (mine->State != BotOrder::OrderState::Fired)
    {
        if (!me->IsAlive())
            refusal = BotOrder::Reason::Dead;
        else if (centreGone || centre->GetMap() != me->GetMap())
            refusal = BotOrder::Reason::TargetGone;
        else if (shellStep.GivesUp)
            refusal = me->GetSpellHistory()->IsReady(shell) ? BotOrder::Reason::Deadline : BotOrder::Reason::Cooldown;
        else if (!inside)
        {
            float const runSeconds = float(std::max<int64>(BotOrder::Diff(mine->LandMs, now) - int64(BotTurn::LengthMs()), 0)) / 1000.0f;
            if (me->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING | UNIT_STATE_ROOT))
                refusal = BotOrder::Reason::Stunned;
            // Nobody takes a member's place in the whole party's circle: one that comes late walks on into it.
            else if (distance > mine->Radius + me->GetSpeed(MOVE_RUN) * runSeconds && !BotSoakOrders::IsWholePartyCircle(me, mine->Spell))
                refusal = BotOrder::Reason::Range;
        }
    }

    // Accepted while it walks in; fired once it stands in the circle (the marked member at once).
    {
        BotControllerRef const controller = BotControllerRef::OfObject(me);
        if (!controller)
            return {};
        BotOrder::Board& board = controller->OrderBoard();
        if (mine->State == BotOrder::OrderState::Issued || refusal != BotOrder::Reason::None)
            board.Ack(mine->Id, refusal, now);
        if (refusal == BotOrder::Reason::None && mine->State != BotOrder::OrderState::Fired && inside)
            controller->SoakLane().Fire(mine->Id, now);
        BotOrder::EmitChanges(board, me->GetMap());
    }
    // A bot that dies or loses its centre after accepting holds nothing; the controller's sweep closes the order.
    if (refusal != BotOrder::Reason::None || centreGone || !me->IsAlive())
        return false;

    if (_encounterSoakCaster != mine->Caster)
    {
        _encounterSoakCaster = mine->Caster;
        _encounterSoakMarked = mine->Centre;
        _encounterSoakMoveMs = 0;
        _soakStand.reset();
        Unit const* const caster = ObjectAccessor::GetUnit(*me, mine->Caster);
        BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me);
        BotEvent("Combat", "encounter", "soak").Bot(me).UInt("encounter", policy ? policy->DungeonEncounterId : 0)
            .UInt("spell", mine->Spell).Str("caster", caster ? caster->GetName() : "")
            .Str("marked", centre->GetName()).Str("role", mine->Marked ? "marked" : "soaker").UInt("soaker_rank", mine->Rank)
            .Real("distance", distance).Real("radius", mine->Radius).Int("remaining_ms", BotOrder::Diff(mine->LandMs, now))
            .UInt("order_id", mine->Id).UInt("planned", mine->Planned).Emit();
    }

    if (mine->Marked)
    {
        // The marked member holds still so the soakers reach it.
        if (me->isMoving())
            me->StopMoving();
        return true;
    }
    // Beside the whole party's circle the soaker stands on the point the order names: what waits outside that one hits at once,
    // so it goes straight there and stays until the circle ends.
    if (mine->Side)
    {
        // It leaves the whole party's circle only under its immunity: until that stands it waits inside, and starts nothing that would
        // still hold it when the immunity has to go out.
        bool shielded = !needsShell;
        if (needsShell)
        {
            _shellDue = mine->Shell;
            _shellDueMs = now + shellStep.PressInMs;
            _shellReadMs = now;
            constexpr uint32 RetryMs = 100;
            if (!shellStep.PressInMs && (!_soakShellMs || getMSTimeDiff(_soakShellMs, now) >= RetryMs))
            {
                me->InterruptNonMeleeSpells(false);
                if (!me->GetSpellHistory()->HasGlobalCooldown(shell))
                {
                    SpellCastResult const result = me->CastSpell(me, mine->Shell, CastSpellExtraArgs());
                    shielded = result == SPELL_CAST_OK;
                    _soakShellMs = shielded ? 0 : std::max<uint32>(now, 1);
                    BotEvent("Combat", "encounter", "soak_shell").Bot(me).UInt("spell", mine->Shell).UInt("soak", mine->Spell).Real("outside_yd", mine->OutsideYd)
                        .Real("whole_yd", me->GetExactDist2d(mine->WholeX, mine->WholeY)).Int("remaining_ms", BotOrder::Diff(mine->LandMs, now))
                        .Str("result", shielded ? "ok" : "refused").UInt("cast_result", uint32(result)).UInt("order_id", mine->Id).Emit();
                    if (shielded)
                    {
                        _shellDue = 0;
                        _encounterSoakMoveMs = 0;
                    }
                }
            }
        }
        if (!shielded)
        {
            if (me->GetExactDist2d(shellWait.first, shellWait.second) <= 0.5f)
            {
                if (me->isMoving())
                    me->StopMoving();
                return true;
            }
            if (_encounterSoakMoveMs && getMSTimeDiff(_encounterSoakMoveMs, now) < (me->isMoving() ? 500u : 100u))
                return true;
            _encounterSoakMoveMs = std::max<uint32>(now, 1);
            float z = me->GetPositionZ();
            me->UpdateAllowedPositionZ(shellWait.first, shellWait.second, z);
            float x = shellWait.first, y = shellWait.second;
            // The way round what lies between stays in the whole party's circle too.
            if (BotEncounter::DetourFor(me, x, y, z) && std::hypot(x - mine->WholeX, y - mine->WholeY) > mine->WholeYd - 1.0f)
            {
                x = shellWait.first;
                y = shellWait.second;
            }
            me->GetMotionMaster()->MovePoint(0, x, y, z);
            return true;
        }
        if (me->GetExactDist2d(mine->SideX, mine->SideY) <= 0.5f)
        {
            if (me->isMoving())
                me->StopMoving();
            return true;
        }
        if (_encounterSoakMoveMs && getMSTimeDiff(_encounterSoakMoveMs, now) < (me->isMoving() ? 500u : 100u))
            return true;
        _encounterSoakMoveMs = now ? now : 1;
        float z = me->GetPositionZ();
        me->UpdateAllowedPositionZ(mine->SideX, mine->SideY, z);
        float x = mine->SideX, y = mine->SideY;
        // Round what lies on the way, but a detour that ends where the bot stands is no way: the circle ends without its soaker.
        if (BotEncounter::DetourFor(me, x, y, z) && me->GetExactDist2d(x, y) < 1.5f)
        {
            x = mine->SideX;
            y = mine->SideY;
        }
        me->GetMotionMaster()->MovePoint(0, x, y, z);
        return true;
    }
    // In a circle for the whole party each member steps off what else comes at it, as far as the circle goes. In any other
    // circle, and on the way to one, a soaker steps off an area that is about to strike where it stands: within the circle, and
    // out of it when the circle has no room beside the area, to walk in again once it has struck.
    bool const wholeParty = inside && mine->Rank && mine->Planned > 1 && BotSoakOrders::IsWholePartyCircle(me, mine->Spell);
    std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE);
    BotGroundWalk::Disk const partyCircle{ centre->GetPositionX(), centre->GetPositionY(), std::max(1.0f, mine->Radius - 1.5f) };
    if (wholeParty)
    {
        _partyCircle = partyCircle;
        _partyCircleMs = std::max<uint32>(1, now);
    }
    // An area that strikes after the circle's end, with the time to walk out of it between, is left then.
    int64 const circleEndMs = int64(GameTime::GetGameTimeMS()) + BotOrder::Diff(mine->LandMs, now);
    bool const holdsPastStrike = inside && mine->Planned <= 1;
    bool const underStrike = std::any_of(hazards.begin(), hazards.end(), [&](BotHazard::Hazard const& hazard)
    {
        return hazard.Inside && hazard.StrikesAtMs && hazard.HasPoint
            && !(holdsPastStrike && BotSoakPlan::StrikesPast(circleEndMs, hazard.StrikesAtMs,
                hazard.Radius + me->GetCombatReach() - me->GetExactDist2d(hazard.PointX, hazard.PointY), me->GetSpeed(MOVE_RUN)));
    });
    if (wholeParty || underStrike)
    {
        bool stepping = false;
        if (inside)
        {
            float const edgeYd = wholeParty ? 1.5f : 0.5f;
            _soakCircle = SoakCircle{ centre->GetPositionX(), centre->GetPositionY(), std::max(1.0f, mine->Radius - edgeYd), wholeParty };
            stepping = UpdateCombatHazardAvoidance();
            _soakCircle.reset();
        }
        if (!stepping && !wholeParty)
            stepping = UpdateCombatHazardAvoidance();
        if (stepping)
        {
            _encounterSoakWalking = false;
            return true;
        }
    }
    constexpr float OffsetYd = 1.5f;
    // The walk to the centre waits for a strike or a wandering creature it would meet, from outside only while the time left
    // still covers the walk. The area of a circle for the whole party is there while what it keeps off already hits everyone
    // outside, and its time left is its end: no wait there.
    // The walk into the whole party's circle is as long as its way round what lies between.
    float const wayYd = !inside && !hazards.empty() && BotSoakOrders::IsWholePartyCircle(me, mine->Spell) ? WayYards(me, centre) : distance;
    float const walkMs = std::max(wayYd - mine->Radius, 0.0f) / std::max(me->GetSpeed(MOVE_RUN), 1.0f) * 1000.0f;
    int64 const spareMs = BotOrder::Diff(mine->LandMs, now) - int64(BotTurn::LengthMs());
    // With hardly more time than the walk takes, it goes straight in.
    bool const late = !inside && float(spareMs) <= walkMs + 1000.0f;
    bool const hitOutside = !inside && centre->IsAreaTrigger() && BotSoakOrders::IsWholePartyCircle(me, mine->Spell);
    if (!hazards.empty() && !hitOutside && !late)
    {
        float const angle = centre->GetAbsoluteAngle(me);
        // The walk itself goes round a creature that stays about where it is (`MoveIntoSoak`).
        if (BotHazard::WalkMeetsWanderer(me, BotHazard::WithoutStayers(hazards), centre->GetPositionX() + OffsetYd * std::cos(angle),
            centre->GetPositionY() + OffsetYd * std::sin(angle)))
        {
            _encounterSoakWalking = false;
            if (me->isMoving())
                me->StopMoving();
            return true;
        }
    }
    if (wholeParty && StandInSoak(centre, partyCircle.Radius, hazards))
        return true;
    // The strike at a touch throws a lone soaker out of its circle: it stands beside the creature's reach, not at the centre.
    constexpr float CircleEdgeYd = 0.5f;
    if (mine->Planned <= 1 && !hitOutside && StandOffTouch(centre, std::max(mine->Radius - CircleEdgeYd, 0.5f), hazards, late))
        return true;
    if (wholeParty)
        MoveIntoSoak(centre, OffsetYd, mine->Radius * 0.3f, mine->Radius * 0.65f, false, partyCircle);
    else
        MoveIntoSoak(centre, OffsetYd, mine->Radius * 0.4f, 0.0f, late, hitOutside ? partyCircle : BotGroundWalk::Disk());
    return true;
}

bool BotAI::ShellHoldsCast(Player const* bot, SpellInfo const* info)
{
    // Read on every tick the order stands.
    constexpr uint32 FreshMs = 500;
    BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI());
    if (!ai || !ai->_shellDue || !info || info->Id == ai->_shellDue)
        return false;
    uint32 const now = getMSTime();
    SpellInfo const* const shell = sSpellMgr->GetSpellInfo(ai->_shellDue, DIFFICULTY_NONE);
    if (!shell || getMSTimeDiff(ai->_shellReadMs, now) > FreshMs)
        return false;
    uint32 const globalMs = info->StartRecoveryCategory && info->StartRecoveryCategory == shell->StartRecoveryCategory ? info->StartRecoveryTime : 0;
    return BotSoakPlan::HoldsOver(uint32(std::max<int64>(BotOrder::Diff(ai->_shellDueMs, now), 0)), globalMs, info->CalcCastTime());
}

bool BotAI::GlobalCooldownBars(Player const* bot, SpellInfo const* info)
{
    return bot->GetSpellHistory()->HasGlobalCooldown(info) || ShellHoldsCast(bot, info) || OrderHoldsCast(bot, info);
}

void BotAI::KeepFreeForDefensive(Player* bot, uint32 spell, uint32 landMs)
{
    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    if (!ai)
        return;
    ai->_orderedDefensive = spell;
    ai->_orderedLandMs = landMs;
    ai->_orderedReadMs = GameTime::GetGameTimeMS();
}

bool BotAI::OrderHoldsCast(Player const* bot, SpellInfo const* info)
{
    // Read on every tick the order stands.
    constexpr uint32 FreshMs = 500;
    BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI());
    if (!ai || !ai->_orderedDefensive || !info || info->Id == ai->_orderedDefensive)
        return false;
    uint32 const now = GameTime::GetGameTimeMS();
    SpellInfo const* const defensive = sSpellMgr->GetSpellInfo(ai->_orderedDefensive, DIFFICULTY_NONE);
    if (!defensive || getMSTimeDiff(ai->_orderedReadMs, now) > FreshMs)
        return false;
    uint32 const globalMs = info->StartRecoveryCategory && info->StartRecoveryCategory == defensive->StartRecoveryCategory ? info->StartRecoveryTime : 0;
    return BotDefensivePlan::HoldsOrder(ai->_orderedLandMs, now, globalMs, info->CalcCastTime(), BotDefensivePlan::Config().FreeLeadMs);
}

bool BotAI::UpdateEncounterSoak()
{
    BotPerf::Scope const perfScope(BotPerf::Id::EncounterSoakStack);
    auto release = [this]()
    {
        _encounterSoakCaster.Clear();
        _encounterSoakMarked.Clear();
        _encounterSoakMoveMs = 0;
        return false;
    };

    Group* const group = me->GetGroup();
    if (!group)
        return release();
    // The controller's soak order decides, and refuses an order the bot cannot carry out; the bot's own choice below
    // runs only where no controller plans its party.
    if (Optional<bool> const ordered = ExecuteSoakOrder())
        return *ordered ? true : release();
    if (!me->IsAlive() || !me->IsInCombat())
        return release();

    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me);
    if (!policy || policy->Soaks.empty())
        return release();

    for (BotEncounter::SoakRule const& rule : policy->Soaks)
    {
        // An areatrigger rule's circles are the controller's soak lane only.
        if (rule.AtAreaTrigger)
            continue;
        std::list<Creature*> found;
        BotPerf::Timed(BotPerf::Id::EncounterCasterScan, [&] { me->GetCreatureListWithEntryInGrid(found, rule.CasterEntry, EncounterSearchYards); });
        std::vector<std::pair<Creature*, int32>> casters;
        for (Creature* caster : found)
        {
            if (!caster->IsAlive())
                continue;
            if (Spell const* const spell = BotSoakOrders::SoakCastOf(caster, rule.CastSpell))
                casters.emplace_back(caster, spell->GetRemainingCastTime());
        }
        // Circles that overlap in time are soaked in the order they land: a member taken by an earlier circle is not
        // a candidate of a later one, so a second circle rising next to the first does not pull its soakers off it.
        std::sort(casters.begin(), casters.end(), [](auto const& a, auto const& b)
        {
            return a.second != b.second ? a.second < b.second : a.first->GetGUID() < b.first->GetGUID();
        });
        std::vector<Player*> taken;
        for (auto const& [caster, remainingMs] : casters)
        {
            Spell const* const spell = BotSoakOrders::SoakCastOf(caster, rule.CastSpell);
            if (rule.AtCaster)
            {
                // The circle is around the caster: the soakers are the alive non-tank members nearest it that no
                // earlier circle took.
                std::vector<std::pair<float, Player*>> candidates;
                for (GroupReference const& reference : group->GetMembers())
                {
                    Player* const member = reference.GetSource();
                    if (!member || !member->IsAlive() || member->GetMap() != me->GetMap() || sBotLfgMgr->IsPartyTank(member)
                        || std::find(taken.begin(), taken.end(), member) != taken.end())
                        continue;
                    candidates.emplace_back(member->GetExactDist2d(caster), member);
                }
                std::sort(candidates.begin(), candidates.end(), [](auto const& a, auto const& b)
                {
                    return a.first != b.first ? a.first < b.first : a.second->GetGUID() < b.second->GetGUID();
                });
                TrimSoakers(candidates, rule.Soakers, remainingMs, rule.Radius);
                for (auto const& candidate : candidates)
                    taken.push_back(candidate.second);
                auto const it = std::find_if(candidates.begin(), candidates.end(), [this](auto const& c) { return c.second == me; });
                if (it == candidates.end())
                    continue;

                float const distance = me->GetExactDist2d(caster);
                if (_encounterSoakCaster != caster->GetGUID())
                {
                    _encounterSoakCaster = caster->GetGUID();
                    _encounterSoakMarked.Clear();
                    _encounterSoakMoveMs = 0;
                    BotEvent("Combat", "encounter", "soak").Bot(me).UInt("encounter", policy->DungeonEncounterId)
                        .UInt("spell", rule.CastSpell).Str("caster", caster->GetName()).Str("marked", "")
                        .Str("role", "soaker").UInt("soaker_rank", uint32(it - candidates.begin()) + 1)
                        .Real("distance", distance).Real("radius", rule.Radius).UInt("remaining_ms", uint32(std::max(remainingMs, 0)))
                        .UInt("circles", uint32(casters.size())).Emit();
                }

                MoveIntoSoak(caster, 2.0f, rule.Radius * 0.5f);
                return true;
            }

            Unit* const markedUnit = spell->m_targets.GetUnitTarget();
            Player* const marked = markedUnit ? markedUnit->ToPlayer() : nullptr;
            if (!marked || !marked->IsAlive() || marked->GetGroup() != group || marked->GetMap() != me->GetMap())
                continue;

            bool const isMarked = marked == me;
            uint32 rankOfMe = 0;
            if (!isMarked)
            {
                // The soakers: the alive non-tank members nearest the marked member.
                std::vector<std::pair<float, Player*>> candidates;
                for (GroupReference const& reference : group->GetMembers())
                {
                    Player* const member = reference.GetSource();
                    if (!member || member == marked || !member->IsAlive() || member->GetMap() != me->GetMap()
                        || sBotLfgMgr->IsPartyTank(member))
                        continue;
                    candidates.emplace_back(member->GetExactDist2d(marked), member);
                }
                std::sort(candidates.begin(), candidates.end(), [](auto const& a, auto const& b)
                {
                    return a.first != b.first ? a.first < b.first : a.second->GetGUID() < b.second->GetGUID();
                });
                TrimSoakers(candidates, rule.Soakers, remainingMs, rule.Radius);
                auto const it = std::find_if(candidates.begin(), candidates.end(), [this](auto const& c) { return c.second == me; });
                if (it == candidates.end())
                    continue;
                rankOfMe = uint32(it - candidates.begin()) + 1;
            }

            float const distance = me->GetExactDist2d(marked);
            if (_encounterSoakCaster != caster->GetGUID() || _encounterSoakMarked != marked->GetGUID())
            {
                _encounterSoakCaster = caster->GetGUID();
                _encounterSoakMarked = marked->GetGUID();
                _encounterSoakMoveMs = 0;
                BotEvent("Combat", "encounter", "soak").Bot(me).UInt("encounter", policy->DungeonEncounterId)
                    .UInt("spell", rule.CastSpell).Str("caster", caster->GetName()).Str("marked", marked->GetName())
                    .Str("role", isMarked ? "marked" : "soaker").UInt("soaker_rank", rankOfMe)
                    .Real("distance", distance).Real("radius", rule.Radius).Emit();
            }

            if (isMarked)
            {
                // The marked member holds still so the soakers reach it.
                if (me->isMoving())
                    me->StopMoving();
                return true;
            }

            MoveIntoSoak(marked, 1.5f, rule.Radius * 0.4f);
            return true;
        }
    }

    return release();
}
