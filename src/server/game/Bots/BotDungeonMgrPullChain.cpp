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
#include "SpellInfo.h"
#include "SpellMgr.h"

namespace
{
    /// The members' wait radius round a chained pull's wait point.
    constexpr float BOT_DUNGEON_CHAIN_MEMBER_YD = 6.0f;
    // The gather's trail: a point every 3 yd of the tank's walk; the members wait at the newest point at least 12 yd
    // behind the tank, re-chosen every 500 ms, and walk up the trail in steps of 8 yd.
    constexpr float BOT_DUNGEON_CHAIN_TRAIL_STEP_YD = 3.0f;
    constexpr float BOT_DUNGEON_CHAIN_TRAIL_BACK_YD = 12.0f;
    constexpr uint32 BOT_DUNGEON_CHAIN_WAIT_PICK_MS = 500;
    constexpr float BOT_DUNGEON_CHAIN_WALK_STEP_YD = 8.0f;
    // The members keep their wait point while the tank stands within this of it and the point stays clear: they stand
    // (a healer casts) while the tank draws nearby, and walk up the trail only when it leaves their reach.
    constexpr float BOT_DUNGEON_CHAIN_WAIT_KEEP_YD = 24.0f;
    // A creature fighting the party within this of the wait point is in the members' fight: the melee members walk to it
    // and fight it while the tank draws the next legs (the tank fights within `BOT_DUNGEON_CHAIN_WAIT_KEEP_YD` of the point).
    constexpr float BOT_DUNGEON_CHAIN_FIGHT_YD = 26.0f;
    // The gather's stand at the puller: the members stand at a trail point this far behind it (a healer in reach, the melee
    // members a step from the pack the puller holds).
    constexpr float BOT_DUNGEON_CHAIN_STAND_BACK_YD = 8.0f;
    // A `Party` stand's members walking up the tank's trail keep this far from the stand's own pack not yet drawn and
    // from the creatures the tank draws: the healer's heals reach the tank at the stand from there (a healer that heals
    // on its way stands to cast and reaches the stand seconds after the tank).
    constexpr float BOT_DUNGEON_CHAIN_OWN_KEEP_YD = 28.0f;
    constexpr float BOT_DUNGEON_CHAIN_DRAWN_KEEP_YD = 25.0f;

    // A tagger gives a tag creature up when it has walked to it this long without drawing it.
    constexpr uint32 BOT_DUNGEON_CHAIN_TAG_MS = 15000;
    // A tagger with a ranged tag (`ChainRangedTag`) stands this far inside the spell's range of the tag creature to cast it.
    constexpr float BOT_DUNGEON_CHAIN_TAG_RANGE_MARGIN_YD = 4.0f;
    // A ranged tagger the creatures it drew already attack tags the next pack while its health is at least this.
    constexpr float BOT_DUNGEON_CHAIN_TAG_ATTACKED_HP_PCT = 50.0f;

    template <typename RunT>
    Position ChainWaitOf(RunT const& run)
    {
        if (run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Party)
            return run.Chain.ChainWait;
        return run.Chain.ChainTrail.empty() ? Position(run.Chain.ChainStopX, run.Chain.ChainStopY, run.Chain.ChainStopZ) : run.Chain.ChainWait;
    }
}

bool BotDungeonMgr::ChainFightReach(Player* bot, Unit* creature)
{
    if (!bot || !creature || !creature->IsAlive() || !creature->IsInCombat() || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || entry->MapId != bot->GetMapId())
        return false;
    Run const& run = *entry;
    if (!run.Chain.ChainGathering || run.Wipe || run.Ending)
        return false;
    Unit* const victim = creature->GetVictim();
    Player* const player = victim ? victim->ToPlayer() : nullptr;
    if (!player || !bot->GetGroup() || player->GetGroup() != bot->GetGroup())
        return false;
    return creature->GetExactDist2d(ChainWaitOf(run)) <= BOT_DUNGEON_CHAIN_FIGHT_YD;
}


bool BotDungeonMgr::ChainPointClear(Player* bot, Run const& run, float x, float y, float z) const
{
    Group* const group = bot->GetGroup();
    for (ObjectGuid const& guid : run.Pack)
    {
        Creature* const creature = ObjectAccessor::GetCreature(*bot, guid);
        if (!creature || !creature->IsAlive() || FightsParty(creature, group))
            continue;
        if (creature->GetExactDist2d(x, y) <= AggroRadius(creature, bot) + BOT_DUNGEON_CLEAR_SPOT_MARGIN)
            return false;
    }
    Creature* nearest = nullptr;
    float margin = 0.0f;
    return ClearOfUnengaged(bot, run, x, y, z, nearest, margin);
}

void BotDungeonMgr::ChainTrailStep(Player* bot, Run& run, uint32 now)
{
    if (run.Chain.ChainTrail.empty())
    {
        run.Chain.ChainTrail.emplace_back(run.Chain.ChainStopX, run.Chain.ChainStopY, run.Chain.ChainStopZ);
        run.Chain.ChainWait = run.Chain.ChainTrail.front();
        run.Chain.ChainWaitIdx = 0;
        run.Chain.ChainWaitMs = 0;
    }
    if (bot->GetExactDist2d(run.Chain.ChainTrail.back()) >= BOT_DUNGEON_CHAIN_TRAIL_STEP_YD)
        run.Chain.ChainTrail.emplace_back(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());

    if (run.Chain.ChainWaitMs && getMSTimeDiff(run.Chain.ChainWaitMs, now) < BOT_DUNGEON_CHAIN_WAIT_PICK_MS)
        return;
    run.Chain.ChainWaitMs = now ? now : 1;
    if (bot->GetExactDist2d(run.Chain.ChainWait) <= BOT_DUNGEON_CHAIN_WAIT_KEEP_YD
        && ChainPointClear(bot, run, run.Chain.ChainWait.GetPositionX(), run.Chain.ChainWait.GetPositionY(), run.Chain.ChainWait.GetPositionZ()))
        return;
    for (size_t i = run.Chain.ChainTrail.size(); i-- > run.Chain.ChainWaitIdx + 1;)
    {
        Position const& point = run.Chain.ChainTrail[i];
        if (bot->GetExactDist2d(point) < BOT_DUNGEON_CHAIN_TRAIL_BACK_YD)
            continue;
        if (!ChainPointClear(bot, run, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ()))
            continue;
        run.Chain.ChainWait = point;
        run.Chain.ChainWaitIdx = uint32(i);
        break;
    }
}

float BotDungeonMgr::ChainStandAt(Player* bot, Run& run)
{
    if (run.Chain.ChainTrail.empty())
    {
        run.Chain.ChainTrail.emplace_back(run.Chain.ChainStopX, run.Chain.ChainStopY, run.Chain.ChainStopZ);
        run.Chain.ChainWaitIdx = 0;
    }
    if (bot->GetExactDist2d(run.Chain.ChainTrail.back()) >= BOT_DUNGEON_CHAIN_TRAIL_STEP_YD)
        run.Chain.ChainTrail.emplace_back(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    uint32 chosen = uint32(run.Chain.ChainTrail.size() - 1);
    for (size_t i = run.Chain.ChainTrail.size(); i-- > run.Chain.ChainWaitIdx;)
    {
        Position const& point = run.Chain.ChainTrail[i];
        if (bot->GetExactDist2d(point) < BOT_DUNGEON_CHAIN_STAND_BACK_YD)
            continue;
        if (!ChainPointClear(bot, run, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ()))
            continue;
        chosen = uint32(i);
        break;
    }
    run.Chain.ChainWait = run.Chain.ChainTrail[chosen];
    run.Chain.ChainWaitIdx = chosen;
    run.Chain.ChainWaitMs = getMSTime() ? getMSTime() : 1;
    return bot->GetExactDist2d(run.Chain.ChainWait);
}

void BotDungeonMgr::ChainPartyWait(Player* bot, Run& run)
{
    if (run.Chain.ChainWait.GetExactDist2d(run.Chain.StandPos) < 0.5f)
        return;
    if (!ChainPointClear(bot, run, run.Chain.StandPos.GetPositionX(), run.Chain.StandPos.GetPositionY(), run.Chain.StandPos.GetPositionZ()))
        return;
    run.Chain.ChainWait = run.Chain.StandPos;
    RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "stand_clear").UInt("chain", run.Chain.ChainId)
        .Real("x", run.Chain.StandPos.GetPositionX()).Real("y", run.Chain.StandPos.GetPositionY())
        .Real("tank_yd", bot->GetExactDist2d(run.Chain.StandPos)).Real("tank_hp_pct", bot->GetHealthPct())
        .Real("seconds", run.Chain.ChainStartMs ? getMSTimeDiff(run.Chain.ChainStartMs, getMSTime()) / 1000.0 : 0.0).Emit();
}

void BotDungeonMgr::ChainPartyApproach(Player* bot, Run& run, uint32 now)
{
    if (run.Chain.ChainTrail.empty())
    {
        run.Chain.ChainTrail.emplace_back(run.Chain.ChainStopX, run.Chain.ChainStopY, run.Chain.ChainStopZ);
        run.Chain.ChainWaitIdx = 0;
        run.Chain.ChainWaitMs = 0;
    }
    if (bot->GetExactDist2d(run.Chain.ChainTrail.back()) >= BOT_DUNGEON_CHAIN_TRAIL_STEP_YD)
        run.Chain.ChainTrail.emplace_back(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    if (run.Chain.ChainWaitMs && getMSTimeDiff(run.Chain.ChainWaitMs, now) < BOT_DUNGEON_CHAIN_WAIT_PICK_MS)
        return;
    run.Chain.ChainWaitMs = now ? now : 1;
    if (run.Chain.ChainWait.GetExactDist2d(run.Chain.StandPos) < 0.5f)
        return;

    Group* const group = bot->GetGroup();
    // The stand's own pack (the puller's last legs, `StandOwn`): the members take the stand once the puller turns back to
    // draw it; until then they keep out of its reach.
    std::vector<Creature const*> ownLeft;
    bool turning = false;
    for (std::size_t i = 0; i < run.Pull.WalkLegs.size(); ++i)
    {
        auto const& leg = run.Pull.WalkLegs[i];
        if (!leg.StandOwn)
            continue;
        turning = turning || i == run.Pull.WalkLegIdx;
        auto const note = [&](ObjectGuid const& guid)
        {
            if (Creature const* const creature = ObjectAccessor::GetCreature(*bot, guid); creature && creature->IsAlive()
                && !FightsParty(creature, group))
                ownLeft.push_back(creature);
        };
        note(leg.Target);
        for (ObjectGuid const& guid : leg.Members)
            note(guid);
    }
    if (turning)
    {
        run.Chain.ChainWait = run.Chain.StandPos;
        RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "stand_turn").UInt("chain", run.Chain.ChainId)
            .Real("tank_yd", bot->GetExactDist2d(run.Chain.StandPos)).UInt("own_left", uint32(ownLeft.size()))
            .Real("tank_hp_pct", bot->GetHealthPct())
            .Real("seconds", run.Chain.ChainStartMs ? getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0 : 0.0).Emit();
        return;
    }

    // The creatures the puller draws chase it along its trail: the members' point keeps out of their reach.
    std::vector<Creature const*> drawn;
    for (ObjectGuid const& guid : run.Pack)
        if (Creature const* const creature = ObjectAccessor::GetCreature(*bot, guid); creature && creature->IsAlive()
            && FightsParty(creature, group))
            drawn.push_back(creature);
    auto const keeps = [&](Position const& point)
    {
        for (Creature const* const creature : ownLeft)
            if (creature->GetExactDist2d(point) < BOT_DUNGEON_CHAIN_OWN_KEEP_YD)
                return false;
        for (Creature const* const creature : drawn)
            if (creature->GetExactDist2d(point) < BOT_DUNGEON_CHAIN_DRAWN_KEEP_YD)
                return false;
        return ChainPointClear(bot, run, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ());
    };
    float best = run.Chain.ChainWait.GetExactDist2d(run.Chain.StandPos) - BOT_DUNGEON_CHAIN_TRAIL_STEP_YD;
    int32 chosen = -1;
    for (size_t i = run.Chain.ChainWaitIdx + 1; i < run.Chain.ChainTrail.size(); ++i)
    {
        Position const& point = run.Chain.ChainTrail[i];
        float const standYd = point.GetExactDist2d(run.Chain.StandPos);
        if (standYd >= best || bot->GetExactDist2d(point) < BOT_DUNGEON_CHAIN_TRAIL_BACK_YD || !keeps(point))
            continue;
        best = standYd;
        chosen = int32(i);
    }
    if (chosen < 0)
        return;
    run.Chain.ChainWait = run.Chain.ChainTrail[chosen];
    run.Chain.ChainWaitIdx = uint32(chosen);
    RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "party_approach").UInt("chain", run.Chain.ChainId)
        .Real("x", run.Chain.ChainWait.GetPositionX()).Real("y", run.Chain.ChainWait.GetPositionY()).Real("stand_yd", best)
        .Real("tank_yd", bot->GetExactDist2d(run.Chain.ChainWait)).UInt("trail_idx", uint32(chosen))
        .UInt("own_left", uint32(ownLeft.size())).UInt("drawn", uint32(drawn.size()))
        .Real("seconds", run.Chain.ChainStartMs ? getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0 : 0.0).Emit();
}

namespace
{
    /// A tagger's ranged pulls, the preferred first: Pistol Shot (the rogue draws packs alone and brings them back under
    /// Sprint, Feint and Evasion; the +24 reference party's tagger is its Outlaw), Heroic Throw, Moonfire (Lunar
    /// Inspiration, castable in Cat Form).
    constexpr uint32 CHAIN_RANGED_TAGS[] = { 185763u, 57755u, 155625u };
}

SpellInfo const* BotDungeonMgr::ChainRangedTag(Player* bot)
{
    uint32 const rank = ChainRangedTagRank(bot);
    return rank < std::size(CHAIN_RANGED_TAGS) ? sSpellMgr->GetSpellInfo(CHAIN_RANGED_TAGS[rank], DIFFICULTY_NONE) : nullptr;
}

uint32 BotDungeonMgr::ChainRangedTagRank(Player* bot)
{
    for (uint32 i = 0; i < std::size(CHAIN_RANGED_TAGS); ++i)
        if (bot->HasSpell(CHAIN_RANGED_TAGS[i]))
            if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(CHAIN_RANGED_TAGS[i], DIFFICULTY_NONE); info && info->GetMaxRange(false, bot) > 10.0f)
                return i;
    return std::size(CHAIN_RANGED_TAGS);
}

bool BotDungeonMgr::ChainTagStep(Player* bot, Run& run)
{
    Group* const group = bot->GetGroup();
    uint32 const now = getMSTime();
    Creature* target = nullptr;
    for (ObjectGuid const& guid : run.Chain.Tags)
    {
        Creature* const creature = ObjectAccessor::GetCreature(*bot, guid);
        if (!creature || !creature->IsAlive() || FightsParty(creature, group) || run.Chain.ChainSkipped.count(guid))
            continue;
        target = creature;
        break;
    }
    if (!target)
    {
        if (!run.Chain.TagTarget.IsEmpty())
        {
            RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "tag_done").UInt("chain", run.Chain.ChainId)
                .Real("stand_yd", bot->GetExactDist2d(ChainWaitOf(run))).Real("hp_pct", bot->GetHealthPct())
                .Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
            run.Chain.TagTarget = ObjectGuid::Empty;
            // Its walk to the tag creature ends here: the wait-point walk takes it to the stand.
            if (bot->isMoving() && BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_tag_done"))
            {
                bot->GetMotionMaster()->MoveIdle();
                bot->StopMoving();
            }
        }
        return false;
    }
    // A tagger the creatures it drew already attack walks into no further pack: the rest go back to the puller's legs, and
    // it brings what it drew to the stand. A ranged tagger tags the next pack from range while its health holds.
    SpellInfo const* const rangedTag = ChainRangedTag(bot);
    if (run.Chain.TagTarget != target->GetGUID() && !run.Chain.TagTarget.IsEmpty() && !bot->getAttackers().empty()
        && (!rangedTag || bot->GetHealthPct() < BOT_DUNGEON_CHAIN_TAG_ATTACKED_HP_PCT))
    {
        for (ObjectGuid const& guid : run.Chain.Tags)
            if (Creature* const creature = ObjectAccessor::GetCreature(*bot, guid); creature && creature->IsAlive() && !FightsParty(creature, group))
                run.Chain.TagsHandback.push_back(guid);
        RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "tag_handback").UInt("chain", run.Chain.ChainId)
            .UInt("creatures", run.Chain.TagsHandback.size()).UInt("attackers", bot->getAttackers().size()).Real("hp_pct", bot->GetHealthPct())
            .Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
        run.Chain.Tags.clear();
        run.Chain.TagTarget = ObjectGuid::Empty;
        if (bot->isMoving() && BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_tag_done"))
        {
            bot->GetMotionMaster()->MoveIdle();
            bot->StopMoving();
        }
        return false;
    }
    if (run.Chain.TagTarget != target->GetGUID())
    {
        if (Creature const* const previous = run.Chain.TagTarget.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*bot, run.Chain.TagTarget))
            RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "tagged").UInt("chain", run.Chain.ChainId)
                .UInt("entry", previous->GetEntry()).Str("name", previous->GetName()).UInt("spawn_id", uint32(previous->GetSpawnId()))
                .Real("distance", bot->GetExactDist(previous)).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
        run.Chain.TagTarget = target->GetGUID();
        run.Chain.TagSinceMs = now ? now : 1;
        RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "tag").UInt("chain", run.Chain.ChainId)
            .UInt("entry", target->GetEntry()).Str("name", target->GetName()).UInt("spawn_id", uint32(target->GetSpawnId()))
            .Real("distance", bot->GetExactDist(target)).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
    }
    else if (getMSTimeDiff(run.Chain.TagSinceMs, now) >= BOT_DUNGEON_CHAIN_TAG_MS)
    {
        run.Chain.ChainSkipped.insert(target->GetGUID());
        RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "tag_skip").UInt("chain", run.Chain.ChainId)
            .UInt("entry", target->GetEntry()).Str("name", target->GetName()).UInt("spawn_id", uint32(target->GetSpawnId()))
            .Real("distance", bot->GetExactDist(target)).Emit();
        return true;
    }
    MotionMaster* const motion = bot->GetMotionMaster();
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    // A ranged tag (the reference Outlaw's Pistol Shot): the tagger walks within the spell's range of the creature, casts it
    // there and the pack follows it to the stand.
    if (rangedTag)
    {
        float const range = std::max(5.0f, rangedTag->GetMaxRange(false, bot) - BOT_DUNGEON_CHAIN_TAG_RANGE_MARGIN_YD);
        float const yd = bot->GetExactDist(target);
        if (yd <= range && bot->IsWithinLOSInMap(target))
        {
            if (bot->isMoving() && BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_tag"))
            {
                motion->MoveIdle();
                bot->StopMoving();
            }
            if (!bot->IsNonMeleeSpellCast(false) && !bot->GetSpellHistory()->HasGlobalCooldown(rangedTag)
                && bot->GetSpellHistory()->IsReady(rangedTag))
            {
                bot->SetFacingToObject(target);
                SpellCastResult const result = bot->CastSpell(target, rangedTag->Id);
                RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", result == SPELL_CAST_OK ? "tag_cast" : "tag_cast_failed")
                    .UInt("chain", run.Chain.ChainId).UInt("spell", rangedTag->Id).UInt("cast_result", uint32(result))
                    .UInt("entry", target->GetEntry()).UInt("spawn_id", uint32(target->GetSpawnId())).Real("distance", yd)
                    .Real("hp_pct", bot->GetHealthPct()).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
            }
            return true;
        }
        float const angle = target->GetAbsoluteAngle(bot);
        float const x = target->GetPositionX() + std::cos(angle) * (range - 1.0f);
        float const y = target->GetPositionY() + std::sin(angle) * (range - 1.0f);
        float z = target->GetPositionZ();
        bot->UpdateAllowedPositionZ(x, y, z);
        bool const pointing = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE && bot->isMoving();
        if ((!pointing || run.Chain.TagSinceMs == now) && BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_tag"))
            motion->MovePoint(0, yd <= range ? target->GetPositionX() : x, yd <= range ? target->GetPositionY() : y,
                yd <= range ? target->GetPositionZ() : z, true);
        return true;
    }
    // Without one the tag is the tagger's walk into the creature's aggro radius (a body pull): the pack follows it back to
    // the stand.
    bool const pointing = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE && bot->isMoving();
    if ((!pointing || run.Chain.TagSinceMs == now) && BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_tag"))
        motion->MovePoint(0, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), true);
    return true;
}

bool BotDungeonMgr::ChainTagging(Player* bot)
{
    if (!bot || !bot->IsAlive() || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || !entry.Member() || entry->MapId != bot->GetMapId())
        return false;
    Run const& run = *entry;
    return run.Chain.ChainGathering && run.Chain.Tagger == bot->GetGUID() && !run.Wipe && !run.Ending
        && bot->GetExactDist2d(ChainWaitOf(run)) > BOT_DUNGEON_CHAIN_MEMBER_YD;
}

bool BotDungeonMgr::IsChainTagger(Player* bot) const
{
    if (!bot || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || !entry.Member() || entry->MapId != bot->GetMapId())
        return false;
    return entry->Chain.ChainGathering && entry->Chain.Tagger == bot->GetGUID();
}

void BotDungeonMgr::ChainEnd(Player* bot, Run& run, uint32 now, char const* reason)
{
    run.Chain.ChainGathering = false;
    run.Chain.ChainFighting = !run.Wipe && !run.Ending && bot->IsAlive();
    Group* const group = bot->GetGroup();

    // The pack is what the party fights now: the chain creatures that never joined leave it (a later pull takes them)
    // and every creature fighting a member joins it.
    std::vector<ObjectGuid> kept;
    uint32 dropped = 0;
    for (ObjectGuid const& guid : run.Pack)
    {
        Creature* const creature = ObjectAccessor::GetCreature(*bot, guid);
        if (creature && creature->IsAlive() && !FightsParty(creature, group))
        {
            run.PackAlive.erase(guid);
            run.Pull.PackHealth.erase(guid);
            ++dropped;
            continue;
        }
        kept.push_back(guid);
    }
    uint32 joined = 0;
    if (group)
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || member->GetMap() != bot->GetMap())
                continue;
            for (Unit* attacker : member->getAttackers())
            {
                Creature* const creature = attacker ? attacker->ToCreature() : nullptr;
                if (!creature || creature->IsControlledByPlayer() || !creature->IsAlive()
                    || std::find(kept.begin(), kept.end(), creature->GetGUID()) != kept.end())
                    continue;
                kept.push_back(creature->GetGUID());
                run.PackAlive[creature->GetGUID()] = true;
                run.Pull.PackHealth[creature->GetGUID()] = creature->GetHealth();
                ++joined;
            }
        }
    run.Pack = std::move(kept);
    uint32 alive = 0;
    for (auto const& [guid, a] : run.PackAlive)
        alive += a ? 1 : 0;

    // The hold spot's give-up is judged from here, where the gathered pull first fights the whole party.
    run.Spot.HoldOpenedMs = 0;
    RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", reason).UInt("chain", run.Chain.ChainId).UInt("pull_n", run.Pulls)
        .Real("seconds", run.Chain.ChainStartMs ? getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0 : 0.0).UInt("pack", run.Pack.size())
        .UInt("alive", alive).UInt("dropped", dropped).UInt("joined", joined).UInt("skipped", run.Chain.ChainSkipped.size())
        .Real("tank_hp_pct", bot->GetHealthPct()).Real("stop_yd", bot->GetExactDist2d(run.Chain.ChainStopX, run.Chain.ChainStopY))
        .Real("wait_yd", run.Chain.ChainTrail.empty() ? -1.0f : bot->GetExactDist2d(run.Chain.ChainWait)).UInt("trail", uint32(run.Chain.ChainTrail.size()))
        .UInt("wait_idx", run.Chain.ChainWaitIdx).Emit();
    run.Chain.ChainTarget = ObjectGuid::Empty;
    run.Chain.ChainSkipped.clear();
    run.Chain.ChainOrder.clear();
    run.Chain.ChainTrail.clear();
    run.Chain.ChainWaitIdx = 0;
    run.Chain.ChainWaitMs = 0;
    run.Chain.StandKind = ChainStandKind::None;
    run.Chain.Tags.clear();
    run.Chain.Tagger = ObjectGuid::Empty;
    run.Chain.TagTarget = ObjectGuid::Empty;
    run.Chain.TagSinceMs = 0;
    run.Chain.TagsHandback.clear();
}

bool BotDungeonMgr::ChainPullFocus(Player* bot)
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || !entry.Member() || entry->MapId != bot->GetMapId())
        return false;
    Run const& run = *entry;
    return (run.Chain.ChainGathering || run.Chain.ChainFighting) && run.Tank != bot->GetGUID() && !run.Wipe && !run.Ending && !run.Pack.empty();
}

bool BotDungeonMgr::ChainStackAnchor(Player* bot, Position& anchor) const
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || !entry.Member() || entry->MapId != bot->GetMapId())
        return false;
    Run const& run = *entry;
    if (!run.Chain.StandAtMs || (!run.Chain.ChainGathering && !run.Chain.ChainFighting) || run.Wipe || run.Ending)
        return false;
    Player* const tank = ObjectAccessor::GetPlayer(*bot, run.Tank);
    if (!tank || !tank->IsAlive() || tank->GetMap() != bot->GetMap())
        return false;
    anchor = tank->GetPosition();
    return true;
}

bool BotDungeonMgr::ChainGatherOwnsMovement(Player* bot)
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || !entry.Member() || entry->MapId != bot->GetMapId())
        return false;
    Run& run = *entry;
    if (!run.Chain.ChainGathering || run.Tank == bot->GetGUID() || run.Wipe || run.Ending || run.Pack.empty()
        || getMSTimeDiff(run.Chain.ChainStartMs, getMSTime())
            > (run.Pull.WalkCarryBoss.IsEmpty() ? BOT_DUNGEON_CHAIN_GATHER_MS : BOT_DUNGEON_CARRY_GATHER_MS) + 5000)
        return false;

    MotionMaster* const motion = bot->GetMotionMaster();
    MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    // The tagger of a `Party` stand tags its packs first, then walks to the stand with them at its heels.
    if (run.Chain.Tagger == bot->GetGUID() && ChainTagStep(bot, run))
        return true;
    // Until the tank's trail has its first point the wait point is the stop point.
    Position const wait = ChainWaitOf(run);
    // A melee member fighting a creature of the party's fight within the fight reach of the wait point: its combat
    // posture places it (UpdateChainGatherAssist). The tagger walks to the stand first.
    if (Unit* const victim = bot->GetVictim(); victim && BotAI::ResolveCombatPosture(bot) == BotAI::CombatPosture::Melee
        && ChainFightReach(bot, victim) && (run.Chain.Tagger != bot->GetGUID() || bot->GetExactDist2d(wait) <= BOT_DUNGEON_CHAIN_MEMBER_YD))
        return true;
    if (bot->GetExactDist2d(wait) > BOT_DUNGEON_CHAIN_MEMBER_YD)
    {
        // The member walks up the tank's trail, a step at a time from the trail point nearest it, so its walk stays on
        // ground the tank has cleared.
        Position step = wait;
        if (!run.Chain.ChainTrail.empty())
        {
            uint32 const last = std::min<uint32>(run.Chain.ChainWaitIdx, uint32(run.Chain.ChainTrail.size() - 1));
            uint32 nearest = 0;
            float best = std::numeric_limits<float>::max();
            for (uint32 i = 0; i <= last; ++i)
                if (float const d = bot->GetExactDist2d(run.Chain.ChainTrail[i]); d < best)
                {
                    best = d;
                    nearest = i;
                }
            uint32 k = nearest;
            while (k < last && bot->GetExactDist2d(run.Chain.ChainTrail[k]) < BOT_DUNGEON_CHAIN_WALK_STEP_YD)
                ++k;
            step = run.Chain.ChainTrail[k];
            // A wait point off the trail (a `Party` stand's spot): from the trail's last point the member walks to it.
            if (k == last && bot->GetExactDist2d(step) < BOT_DUNGEON_CHAIN_WALK_STEP_YD)
                step = wait;
        }
        if ((active != POINT_MOTION_TYPE || !bot->isMoving()) && BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_wait"))
            motion->MovePoint(0, step.GetPositionX(), step.GetPositionY(), step.GetPositionZ(), true);
    }
    else if (active == CHASE_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
    {
        if (BotAI::MayMoveBot(bot, MoveOwner::Run, "chain_wait_idle"))
        {
            motion->MoveIdle();
            bot->StopMoving();
        }
    }
    return true;
}
