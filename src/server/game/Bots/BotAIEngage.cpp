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
#include "BotTravelMgr.h"
#include "BotAI.h"
#include "BotCastTiming.h"
#include "BotConfig.h"
#include "BotEncounter.h"
#include "BotEncounterBoss.h"
#include "BotGroundWalk.h"
#include "BotHazardMgr.h"
#include "BotLfgMgr.h"
#include "BotQuestMgr.h"
#include "BotRotationMgr.h"
#include "BotWakeGate.h"

namespace
{

    // The shaman's Ghost Wolf.
    constexpr uint32 BOT_SPELL_GHOST_WOLF = 2645;

    // How long a victim stays out of the bot's sight while the bot stands (moves less than the yards below) before the
    // bot leaves it for a fight enemy it sees, and how long it then leaves it alone.
    constexpr uint32 BOT_SIGHT_BLOCKED_MS = 4000;
    constexpr float BOT_SIGHT_BLOCKED_MOVE_YD = 2.0f;

    // The engage stand-off of a ranged posture. A spell whose
    // reach is melee's is not a ranged spell, one beyond 45 yd is a utility
    // outlier (a pull or a mark), and the bot stands this far inside the
    // longest one that remains so a step of the mob does not take it out of range.
    constexpr float BOT_ENGAGE_MIN_SPELL_RANGE = 5.0f;
    constexpr float BOT_ENGAGE_MAX_SPELL_RANGE = 45.0f;

    /// The posture of a class before it has a specialization.
    /// Every specialization of a Mage, Warlock, Priest and Evoker casts, and two of
    /// a Hunter's three shoot (`SpecFightsInMelee` below); every other class has a
    /// melee specialization and keeps the pre-795 close-in.
    bool InitialClassFightsAtRange(uint8 charClass)
    {
        switch (charClass)
        {
            case CLASS_MAGE:
            case CLASS_WARLOCK:
            case CLASS_PRIEST:
            case CLASS_EVOKER:
            case CLASS_HUNTER:
                return true;
            default:
                return false;
        }
    }

    /// Whether a specialization fights in melee. The client
    /// data cannot answer it: `ChrSpecialization` carries the *role*
    /// (tank/healer/damage) and no attack type at all (`DB2Structure.h:922-945`),
    /// and neither does the Single Button Assistant list the rotation is compiled
    /// from (`AssistedCombat*`). This is the same class+tab approximation the
    /// reference makes (`mod-playerbots`, `PlayerbotAI::IsRanged`,
    /// `src/Bot/PlayerbotAI.cpp:1918-1953`), keyed on the `OrderIndex` each
    /// specialization has in the client's own `ChrSpecialization.db2` - the
    /// class's tab order, so paladin 0/1/2 = Holy/Protection/Retribution and
    /// druid 0..3 = Balance/Feral/Guardian/Restoration.
    bool SpecFightsInMelee(uint8 charClass, int8 orderIndex)
    {
        switch (charClass)
        {
            case CLASS_WARRIOR:       // Arms 0, Fury 1, Protection 2
            case CLASS_ROGUE:         // Assassination 0, Outlaw 1, Subtlety 2
            case CLASS_DEATH_KNIGHT:  // Blood 0, Frost 1, Unholy 2
            case CLASS_DEMON_HUNTER:  // Havoc 0, Vengeance 1, Devourer 2
                return true;
            case CLASS_PALADIN:       // Protection 1, Retribution 2 (Holy 0 casts)
                return orderIndex != 0;
            case CLASS_SHAMAN:        // Enhancement 1 (Elemental 0 and Restoration 2 cast)
                return orderIndex == 1;
            case CLASS_MONK:          // Brewmaster 0, Windwalker 2 (Mistweaver 1 casts)
                return orderIndex != 1;
            case CLASS_DRUID:         // Feral 1, Guardian 2 (Balance 0 and Restoration 3 cast)
                return orderIndex == 1 || orderIndex == 2;
            case CLASS_HUNTER:        // Survival 2 (Beast Mastery 0, Marksmanship 1 shoot)
                return orderIndex == 2;
            default:                  // Priest, Mage, Warlock, Evoker
                return false;
        }
    }
    // How long a creature the bot is in combat with stays un-engaged, out of the bot's sight and off its
    // navmesh path (without the bot getting nearer) before the bot drops it; how often that is read, and how long the
    // bot then leaves the creature alone.
    constexpr uint32 BOT_UNREACHABLE_UNENGAGED_MS = 4000;
    constexpr uint32 BOT_UNREACHABLE_CHECK_MS = 1000;
    constexpr uint32 BOT_UNREACHABLE_FORGET_MS = 120000;
    constexpr float BOT_UNREACHABLE_PROGRESS_YD = 1.0f;
    // A path that ends farther than this from the creature does not reach it.
    constexpr float BOT_UNREACHABLE_PATH_END_YD = 5.0f;
    // A dropped creature that moved this far from where it was dropped is judged afresh.
    constexpr float BOT_UNREACHABLE_MOVED_YD = 5.0f;
    /// A refusal of one owner and caller is written at most this often; the row counts the refusals it stands for.
    constexpr uint32 MOVE_REFUSAL_EMIT_MS = 2000;
}


namespace
{
    /// Whether \a healer, the party's healer, fights in melee. In a boss encounter it takes the healer band (its heal reach, line of sight) whatever
    /// its strategy row's posture: a melee healer stands in every area the boss lands on the tank. A row with
    /// `boss_melee_from <spell>` keeps a healer that knows the spell in melee there too (a build whose rotation spends
    /// its resources on melee-range damage abilities).
    bool HealsInMelee(Player* healer)
    {
        Optional<bool> const rowPosture = sBotRotationMgr->StrategyRangedPosture(healer);
        return rowPosture && !*rowPosture
            && (!BotAI::InBossEncounter(healer, healer->GetVictim()) || sBotRotationMgr->KeepsMeleeInBossEncounter(healer));
    }
}

BotAI::CombatPosture BotAI::ResolveCombatPosture(Player* bot)
{
    // The tank, by the framework's own definition of one - the finder's role for
    // this run, else the specialization's (`BotLfgMgr::IsPartyTank`, which
    // `ResolveThreatReference` and the healer's target picker already read). It is
    // the role that *has* to be in melee range for its own abilities to do
    // anything.
    if (sBotLfgMgr->IsPartyTank(bot))
        return CombatPosture::Melee;

    // The party's healer: it heals from range and has nothing to do in the front
    // arc of the thing being tanked (`BotRotationMgr::IsPartyHealer` - the same
    // role-first, specialization-second lookup). a healer whose strategy
    // row says `posture melee` (Holy Paladin, Mistweaver) fights in melee instead;
    // its heal targeting stays the healer's.
    if (sBotRotationMgr->IsPartyHealer(bot))
        return HealsInMelee(bot) ? CombatPosture::Melee : CombatPosture::Healer;

    // The strategy row's own posture directive (`posture melee|ranged`) outranks the class/spec tables.
    if (Optional<bool> const rowPosture = sBotRotationMgr->StrategyRangedPosture(bot))
        return *rowPosture ? CombatPosture::Ranged : CombatPosture::Melee;

    ChrSpecializationEntry const* const spec = sChrSpecializationStore.LookupEntry(uint32(bot->GetPrimarySpecialization()));

    // A bot with no real specialization - the `Initial` pseudo-spec at
    // `INITIAL_SPECIALIZATION_INDEX` is what every class holds below level 10 -
    // is classified by its class: every specialization of a
    // Mage, Warlock, Priest and Evoker casts, and two of a Hunter's three shoot,
    // so they open from range; every other class has at least one melee
    // specialization and keeps closing in.
    if (!spec || spec->OrderIndex >= INITIAL_SPECIALIZATION_INDEX)
        return InitialClassFightsAtRange(bot->GetClass()) ? CombatPosture::Ranged : CombatPosture::Melee;

    // A damage dealer whose specialization fights in melee closes in like the tank.
    return SpecFightsInMelee(spec->ClassID, spec->OrderIndex) ? CombatPosture::Melee : CombatPosture::Ranged;
}

bool BotAI::IsMeleeHealer(Player* bot)
{
    return sBotRotationMgr->IsPartyHealer(bot) && HealsInMelee(bot);
}

bool BotAI::HoldsHealerPosture(Player* bot)
{
    // A tank's posture is melee; it counts as a healer only when it holds that role too and heals in melee.
    return sBotLfgMgr->IsPartyTank(bot) ? IsMeleeHealer(bot) : sBotRotationMgr->IsPartyHealer(bot);
}

float BotAI::ResolveEngageStandOff(Player* bot, uint32* spellId, float* spellRange)
{
    CombatPosture const posture = ResolveCombatPosture(bot);
    if (posture == CombatPosture::Melee)
    {
        if (spellId)
            *spellId = 0;
        if (spellRange)
            *spellRange = 0.0f;
        return 0.0f;
    }

    // Cached on what the answer depends on: the level (spells learned) and the
    // specialization (the rotation). The posture is in the key too, so a role
    // change (a finder run's healer) is a fresh answer.
    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    uint64 const key = (uint64(bot->GetLevel()) << 40) | (uint64(uint32(bot->GetPrimarySpecialization())) << 8) | uint64(uint8(posture)) | (uint64(1) << 63);
    if (!ai || ai->_engageStandOffKey != key)
    {
        uint32 bestSpell = 0;
        float const bestRange = sBotRotationMgr->LongestRotationSpellRange(bot, BOT_ENGAGE_MIN_SPELL_RANGE, BOT_ENGAGE_MAX_SPELL_RANGE, bestSpell);

        float standOff = bestSpell
            ? std::max(bestRange - BOT_ENGAGE_RANGE_MARGIN, BOT_ENGAGE_MIN_SPELL_RANGE)
            : sBotConfig->Combat.RangedDistance;

        if (!ai)
        {
            // The healer still stands no further out than it heals from.
            if (posture == CombatPosture::Healer)
                standOff = std::min(standOff, sBotRotationMgr->HealRange(bot));
            if (spellId)
                *spellId = bestSpell;
            if (spellRange)
                *spellRange = bestSpell ? bestRange : 0.0f;
            return standOff;
        }

        ai->_engageStandOffKey = key;
        ai->_engageStandOff = standOff;
        ai->_engageStandOffSpell = bestSpell;
        ai->_engageStandOffSpellRange = bestSpell ? bestRange : 0.0f;
    }

    if (spellId)
        *spellId = ai->_engageStandOffSpell;
    if (spellRange)
        *spellRange = ai->_engageStandOffSpellRange;
    // The healer still stands no further out than it heals from (its heal reach follows its talents, so it is not
    // part of the cached answer).
    return posture == CombatPosture::Healer ? std::min(ai->_engageStandOff, sBotRotationMgr->HealRange(bot)) : ai->_engageStandOff;
}

float BotAI::PostureReach(Player* bot, CombatPosture posture)
{
    if (posture == CombatPosture::Melee)
        return 0.0f;
    if (posture == CombatPosture::Healer)
        return sBotRotationMgr->HealRange(bot);
    float range = 0.0f;
    ResolveEngageStandOff(bot, nullptr, &range);
    return range > 0.0f ? range : sBotConfig->Combat.RangedDistance;
}

void BotAI::NoteBotEngage(Player* bot, Unit* target)
{
    if (!bot || !target)
        return;
    if (BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI()))
    {
        ai->_evBotEngageMs = getMSTime();
        ai->_evBotEngageGuid = target->GetGUID();
    }
}


void BotAI::DropSightBlockedVictim(uint32 now)
{
    for (auto itr = _sightBlocked.begin(); itr != _sightBlocked.end();)
    {
        Unit const* const left = ObjectAccessor::GetUnit(*me, itr->first);
        itr = BotCastTiming::SightBars(getMSTimeDiff(itr->second, now), BOT_SIGHT_BLOCKED_FORGET_MS, left && me->IsWithinLOSInMap(left)) ? std::next(itr) : _sightBlocked.erase(itr);
    }

    // A boss is never left: the stand and the chase bring it back into sight.
    Unit* const victim = me->GetVictim();
    Creature const* const victimCreature = victim ? victim->ToCreature() : nullptr;
    if (!victim || !victim->IsAlive() || !me->IsAlive() || !me->GetGroup() || !me->GetMap()->IsDungeon()
        || (victimCreature && (victimCreature->isWorldBoss() || BotDungeonDetail::IsEncounterBoss(victimCreature))) || me->IsWithinLOSInMap(victim))
    {
        _sightWatch = SightWatch();
        return;
    }
    if (_sightWatch.Victim != victim->GetGUID()
        || me->GetExactDist(_sightWatch.X, _sightWatch.Y, _sightWatch.Z) > BOT_SIGHT_BLOCKED_MOVE_YD)
    {
        _sightWatch.Victim = victim->GetGUID();
        _sightWatch.SinceMs = now ? now : 1;
        _sightWatch.X = me->GetPositionX();
        _sightWatch.Y = me->GetPositionY();
        _sightWatch.Z = me->GetPositionZ();
        return;
    }
    uint32 const stallMs = getMSTimeDiff(_sightWatch.SinceMs, now);
    if (stallMs < BOT_SIGHT_BLOCKED_MS)
        return;

    // Only for another enemy of the fight that the bot sees: a lone enemy out of sight is the stand's and the chase's.
    Unit* other = nullptr;
    for (Unit* const enemy : PartyFightEnemies(me))
        if (enemy != victim && enemy->IsAlive() && me->IsWithinLOSInMap(enemy) && IsAssistTargetInReach(enemy))
        {
            other = enemy;
            break;
        }
    if (!other)
        return;

    _sightBlocked[victim->GetGUID()] = now ? now : 1;
    _sightWatch = SightWatch();
    BotEvent("Combat", "target", "sight_blocked").Bot(me).Str("unit", victim->GetName()).UInt("entry", victim->GetEntry())
        .Real("distance", me->GetExactDist(victim)).Real("dz", me->GetPositionZ() - victim->GetPositionZ())
        .UInt("stall_ms", stallMs).Str("next", other->GetName()).UInt("next_entry", other->GetEntry()).Emit();
    if (_assistTarget == victim->GetGUID())
        StopPartyAssist("the bot stands out of its sight and sees another enemy of the fight");
    me->AttackStop();
    if (MotionMaster* const motion = me->GetMotionMaster();
        motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
        motion->Remove(CHASE_MOTION_TYPE);
}

bool BotAI::HoldsUnreachable(Player* bot, ObjectGuid const& guid)
{
    if (!bot)
        return false;
    BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI());
    if (!ai)
        return false;
    auto const itr = ai->_unreachableDropped.find(guid);
    if (itr == ai->_unreachableDropped.end() || getMSTimeDiff(itr->second.Ms, getMSTime()) >= BOT_UNREACHABLE_FORGET_MS)
        return false;
    // A creature that engaged (it fights someone: its chase and the core's evade hold it) or walked off its spot (a
    // patrol, which may walk to the party) is no longer the one the bot dropped.
    if (Creature const* const creature = ObjectAccessor::GetCreature(*bot, guid))
        if (creature->IsEngaged() || creature->GetExactDist(itr->second.X, itr->second.Y, itr->second.Z) > BOT_UNREACHABLE_MOVED_YD)
            return false;
    return true;
}

void BotAI::DropUnreachableUnengaged(uint32 now)
{
    if (_unreachableCheckMs && getMSTimeDiff(_unreachableCheckMs, now) < BOT_UNREACHABLE_CHECK_MS)
        return;
    _unreachableCheckMs = now ? now : 1;

    for (auto itr = _unreachableDropped.begin(); itr != _unreachableDropped.end();)
        itr = getMSTimeDiff(itr->second.Ms, now) >= BOT_UNREACHABLE_FORGET_MS ? _unreachableDropped.erase(itr) : std::next(itr);

    if (!me->IsAlive() || !me->IsInWorld() || me->GetCombatManager().GetPvECombatRefs().empty())
    {
        _unreachableWatch.clear();
        return;
    }

    struct Drop
    {
        ObjectGuid Guid;
        uint32 PathType = 0;
        uint64 DoorSpawn = 0;
        float Dist = 0.0f;
        uint32 StallMs = 0;
    };
    std::vector<Drop> drops;
    std::unordered_set<ObjectGuid> watched;

    for (auto const& [guid, ref] : me->GetCombatManager().GetPvECombatRefs())
    {
        Creature* const creature = ref->GetOther(me)->ToCreature();
        if (!creature || !creature->IsAlive() || !creature->IsInWorld())
            continue;
        // An engaged creature runs its own chase, and the core's no-path evade ends a fight it cannot reach.
        if (creature->IsEngaged() || creature->GetThreatManager().IsThreatenedBy(me, true))
            continue;
        // In sight, the bot's spells reach it, and the first that lands engages it.
        if (me->IsWithinLOSInMap(creature))
            continue;

        PathGenerator path(me);
        bool const built = path.CalculatePath(creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(), false);
        G3D::Vector3 const& end = path.GetActualEndPosition();
        bool const reaches = built && !(path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE)) && !path.GetDoorCut().Cut
            && creature->GetExactDist(end.x, end.y, end.z) <= BOT_UNREACHABLE_PATH_END_YD;
        if (reaches)
            continue;

        watched.insert(guid);
        float const dist = me->GetExactDist(creature);
        auto [watch, fresh] = _unreachableWatch.try_emplace(guid);
        if (fresh || dist < watch->second.BestDist - BOT_UNREACHABLE_PROGRESS_YD)
        {
            watch->second.SinceMs = now ? now : 1;
            watch->second.BestDist = dist;
            continue;
        }

        uint32 const stallMs = getMSTimeDiff(watch->second.SinceMs, now);
        if (stallMs < BOT_UNREACHABLE_UNENGAGED_MS)
            continue;

        Drop drop;
        drop.Guid = guid;
        drop.PathType = built ? uint32(path.GetPathType()) : 0u;
        drop.DoorSpawn = path.GetDoorCut().Cut ? path.GetDoorCut().DoorSpawnId : 0;
        drop.Dist = dist;
        drop.StallMs = stallMs;
        drops.push_back(drop);
    }

    for (auto itr = _unreachableWatch.begin(); itr != _unreachableWatch.end();)
        itr = watched.count(itr->first) ? std::next(itr) : _unreachableWatch.erase(itr);

    for (Drop const& drop : drops)
    {
        _unreachableWatch.erase(drop.Guid);

        Creature* const creature = ObjectAccessor::GetCreature(*me, drop.Guid);
        if (!creature)
            continue;

        UnreachableDrop& dropped = _unreachableDropped[drop.Guid];
        dropped.Ms = now ? now : 1;
        dropped.X = creature->GetPositionX();
        dropped.Y = creature->GetPositionY();
        dropped.Z = creature->GetPositionZ();

        bool const wasVictim = me->GetVictim() == creature;
        if (_assistTarget == drop.Guid)
            StopPartyAssist("it never engaged and the bot can neither see nor walk to it");
        if (me->GetVictim() == creature)
            me->AttackStop();
        if (MotionMaster* const motion = me->GetMotionMaster();
            motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
            if (AbstractFollower const* const chase = dynamic_cast<AbstractFollower const*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE));
                chase && chase->GetTarget() == creature)
                motion->Remove(CHASE_MOTION_TYPE);

        auto const& refs = me->GetCombatManager().GetPvECombatRefs();
        bool ended = false;
        if (auto const ref = refs.find(drop.Guid); ref != refs.end())
        {
            ref->second->EndCombat();
            ended = true;
        }

        BotEvent("Combat", "target", "unreachable").Bot(me).Str("side", "bot").Str("unit", drop.Guid.ToString())
            .UInt("entry", creature->GetEntry()).Str("name", creature->GetName()).UInt("spawn_id", creature->GetSpawnId())
            .UInt("path_type", drop.PathType).UInt("door_spawn", drop.DoorSpawn).Real("dist", drop.Dist).UInt("stall_ms", drop.StallMs)
            .Bool("creature_in_combat", creature->IsInCombat()).Bool("was_victim", wasVictim).Bool("combat_ended", ended)
            .Bool("bot_in_combat", me->IsInCombat()).UInt("combat_refs_left", uint32(refs.size()))
            .Real("unit_x", creature->GetPositionX()).Real("unit_y", creature->GetPositionY()).Real("unit_z", creature->GetPositionZ())
            .Str("reset", "dropped").Emit();
    }
}

bool BotAI::PartyAssistHoldsTarget(Player* bot)
{
    if (!bot)
        return false;
    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    if (!ai || ai->_assistTarget.IsEmpty())
        return false;
    Unit* const target = ObjectAccessor::GetUnit(*bot, ai->_assistTarget);
    return target && target->IsAlive();
}

uint8 MoveOwnerRank(MoveOwner owner)
{
    switch (owner)
    {
        case MoveOwner::Liquid:    return 15;
        case MoveOwner::Breath:    return 14;
        case MoveOwner::Soak:      return 13;
        case MoveOwner::Intercept: return 12;
        case MoveOwner::Arena:     return 11;
        case MoveOwner::WalkOut:   return 10;
        case MoveOwner::Cover:     return 9;
        case MoveOwner::Hazard:    return 8;
        case MoveOwner::Way:       return 7;
        case MoveOwner::Ride:      return 6;
        case MoveOwner::TankSwap:  return 6;
        case MoveOwner::Boon:      return 6;
        case MoveOwner::Kick:      return 5;
        case MoveOwner::Stand:     return 4;
        case MoveOwner::Assist:    return 3;
        case MoveOwner::FaceHold:  return 3;
        case MoveOwner::Run:       return 2;
        case MoveOwner::Follow:    return 1;
        default:                   return 0;
    }
}

char const* MoveOwnerName(MoveOwner owner)
{
    switch (owner)
    {
        case MoveOwner::Liquid:    return "liquid";
        case MoveOwner::Breath:    return "breath";
        case MoveOwner::Soak:      return "soak";
        case MoveOwner::Intercept: return "intercept";
        case MoveOwner::Arena:     return "arena";
        case MoveOwner::WalkOut:   return "walk_out";
        case MoveOwner::Cover:     return "cover";
        case MoveOwner::Hazard:    return "hazard";
        case MoveOwner::TankSwap:  return "tank_swap";
        case MoveOwner::Boon:      return "boon";
        case MoveOwner::Way:       return "way";
        case MoveOwner::Ride:      return "ride";
        case MoveOwner::Kick:      return "kick";
        case MoveOwner::Stand:     return "stand";
        case MoveOwner::Assist:    return "assist";
        case MoveOwner::FaceHold:  return "face_hold";
        case MoveOwner::Run:       return "run";
        case MoveOwner::Follow:    return "follow";
        default:                   return "none";
    }
}

bool MoveOwnerRefuses(MoveOwner owner, MoveOwner asker, bool carriedHold, bool strikeDue)
{
    if (MoveOwnerRank(asker) >= MoveOwnerRank(owner))
        return false;
    // The walk out of a place a strike is due on, and the stand outside it until it lands, give way to no chase, kick, pull walk
    // or follow: each of them would lead the member back in, and it goes on from where the escape ended.
    if (owner == MoveOwner::Hazard && strikeDue)
        return true;
    // A soaker walks to its circle and stands in it: no chase and no move of the run takes it back to its target, which would
    // leave a tank running in and out of the boss's reach until the circle ends. A kick still may.
    if (owner == MoveOwner::Soak && asker != MoveOwner::Kick)
        return true;
    // The kick, the engage chase (the rotation's start_attack, its no-victim engage) and the facing hold's restored
    // chase run outside UpdateInstanceParty's chain and still replace an intercept, arena, hazard or tank swap move (the kick a
    // soak too); only the walk-out and the liquid and breath step-outs refuse them.
    if (asker == MoveOwner::Kick || asker == MoveOwner::Assist || asker == MoveOwner::FaceHold)
        switch (owner)
        {
            case MoveOwner::Soak:
            case MoveOwner::Intercept:
            case MoveOwner::Arena:
            case MoveOwner::TankSwap:
                return false;
            case MoveOwner::Hazard:
                if (!carriedHold)
                    return false;
                break;
            default:
                break;
        }
    // The run's own moves stand down through BotInstanceController::UpdateBot's movementOverridden (hazard, walk-out); a move the run
    // issues outside it (the tank's hold-spot stop) still replaces the mechanic's move, as only the liquid and breath
    // step-outs, which end the tick before the run, refuse it.
    // The way round a creature nobody has pulled refuses them too: they are the walk it leads round. So does a mount's summon, which a step
    // breaks, and the walk to a caster the member is ordered to kick: a gather's walk to its stand turns it back before it is in reach.
    if (asker == MoveOwner::Run)
        return owner == MoveOwner::Liquid || owner == MoveOwner::Breath || owner == MoveOwner::Way || owner == MoveOwner::Ride || owner == MoveOwner::Kick;
    return true;
}

void BotAI::FlushMoveRefusals()
{
    for (auto& [key, refusal] : _moveRefusals)
        if (refusal.Pending)
        {
            std::size_t const bar = key.find('|');
            BotEvent("Movement", "owner", "refused").Bot(me).Str("owner", key.substr(0, bar)).Str("asker", MoveOwnerName(refusal.Asker))
                .Str("caller", key.substr(bar + 1)).UInt("count", refusal.Pending).Bool("flush", true).Emit();
            refusal.Pending = 0;
        }
    _moveRefusals.clear();
}

bool BotAI::ClaimMove(MoveOwner owner, char const* caller, uint32 untilMs)
{
    uint32 const now = getMSTime();
    bool const live = _moveOwner != MoveOwner::None && int32(_moveOwnerUntilMs - now) > 0;
    if (live && _moveOwner == owner)
    {
        _moveOwnerUntilMs = untilMs;
        return true;
    }
    if (live && MoveOwnerRank(_moveOwner) > MoveOwnerRank(owner))
        return false;
    if (_moveOwner != MoveOwner::None)
        ReleaseMove(_moveOwner, live ? "taken_over" : "expired");
    _moveOwner = owner;
    _moveOwnerSinceMs = now ? now : 1;
    _moveOwnerUntilMs = untilMs;
    _moveOwnerCaller = caller;
    _moveOwnerRefusals = 0;
    BotEvent("Movement", "owner", "claim").Bot(me).Str("owner", MoveOwnerName(owner)).Str("caller", caller)
        .UInt("until_ms", getMSTimeDiff(now, untilMs)).Bool("in_combat", me->IsInCombat()).Emit();
    return true;
}

void BotAI::ReleaseMove(MoveOwner owner, char const* why)
{
    if (owner == MoveOwner::None || _moveOwner != owner)
        return;
    FlushMoveRefusals();
    BotEvent("Movement", "owner", "release").Bot(me).Str("owner", MoveOwnerName(owner)).Str("caller", _moveOwnerCaller)
        .Str("why", why).UInt("held_ms", getMSTimeDiff(_moveOwnerSinceMs, getMSTime())).UInt("refused", _moveOwnerRefusals).Emit();
    _moveOwner = MoveOwner::None;
    _moveOwnerSinceMs = 0;
    _moveOwnerUntilMs = 0;
    _moveOwnerCaller.clear();
    _moveOwnerRefusals = 0;
}

MoveOwner BotAI::MoveOwnerLive() const
{
    return _moveOwner != MoveOwner::None && int32(_moveOwnerUntilMs - getMSTime()) > 0 ? _moveOwner : MoveOwner::None;
}

bool BotAI::MayMove(MoveOwner asker, char const* caller)
{
    if (_moveOwner == MoveOwner::None)
        return true;
    uint32 const now = getMSTime();
    if (int32(_moveOwnerUntilMs - now) <= 0)
    {
        ReleaseMove(_moveOwner, "expired");
        return true;
    }
    if (!MoveOwnerRefuses(_moveOwner, asker, _moveOwner == MoveOwner::Hazard && (StrikeHolds() || CarriedKeepsFeet()), EscapesStrike() || Musters()))
        return true;
    ++_moveOwnerRefusals;
    MoveRefusal& refusal = _moveRefusals[std::string(MoveOwnerName(_moveOwner)) + '|' + caller];
    refusal.Asker = asker;
    ++refusal.Pending;
    if (!refusal.LastEmitMs || getMSTimeDiff(refusal.LastEmitMs, now) >= MOVE_REFUSAL_EMIT_MS)
    {
        refusal.LastEmitMs = now ? now : 1;
        MovementGeneratorType const active = me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        BotEvent("Movement", "owner", "refused").Bot(me).Str("owner", MoveOwnerName(_moveOwner)).Str("asker", MoveOwnerName(asker))
            .Str("caller", caller).UInt("count", refusal.Pending).Bool("flush", false).Str("owner_caller", _moveOwnerCaller)
            .UInt("held_ms", getMSTimeDiff(_moveOwnerSinceMs, now)).UInt("active_type", uint32(active)).Emit();
        refusal.Pending = 0;
    }
    return false;
}

bool BotAI::CarriedKeepsFeet() const
{
    if (!_carriedActive || !_carriedHasSpot)
        return false;
    BotEncounter::NoGo noGo;
    return BotEncounter::ActiveNoGo(me, noGo) && noGo.Rule->Carried.Aura == _carriedSpellId && noGo.Rule->Carried.DispelMinYd > 0.0f
        && me->HasAura(_carriedSpellId);
}

bool BotAI::MayMoveBot(Player* bot, MoveOwner asker, char const* caller)
{
    BotAI* const ai = bot ? dynamic_cast<BotAI*>(bot->GetAI()) : nullptr;
    return !ai || ai->MayMove(asker, caller);
}

bool BotAI::WouldMoveBot(Player const* bot, MoveOwner asker)
{
    BotAI const* const ai = bot ? dynamic_cast<BotAI const*>(bot->GetAI()) : nullptr;
    if (!ai)
        return true;
    MoveOwner const owner = ai->MoveOwnerLive();
    return owner == MoveOwner::None || !MoveOwnerRefuses(owner, asker, owner == MoveOwner::Hazard && (ai->StrikeHolds() || ai->CarriedKeepsFeet()), ai->EscapesStrike() || ai->Musters());
}

void BotAI::NoteMover(char const* name, uint32 spell)
{
    uint32 const now = getMSTime();
    _mover = { name, spell, now ? now : 1 };
}

bool BotAI::GroundOnTheWay(std::vector<BotGroundWalk::Disk>& ground) const
{
    ground = LastingGround(nullptr);
    for (BotGroundWalk::Disk& disk : ground)
    {
        float const yd = std::hypot(disk.X - me->GetPositionX(), disk.Y - me->GetPositionY());
        if (yd <= disk.Radius)
            return false;
        // Short of the bot's own distance by less than a step, so the way along the edge or out of it stays clear.
        disk.Radius = std::min(disk.Radius + BotHazard::COMBAT_TRIGGER_MARGIN, std::max(disk.Radius, yd - 0.1f));
    }
    return !ground.empty();
}

bool BotAI::WayEntersGround(float x, float y) const
{
    if (me->GetMap()->IsDungeon())
        return false;
    std::vector<BotGroundWalk::Disk> ground;
    return GroundOnTheWay(ground) && BotGroundWalk::InsideYards(me->GetPositionX(), me->GetPositionY(), x, y, ground) > 0.0f;
}

void BotAI::GuardChaseAtGround()
{
    if (!me->IsInCombat() || me->GetMap()->IsDungeon()
        || me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != CHASE_MOTION_TYPE)
        return;
    Unit* const target = me->GetVictim();
    uint32 const now = getMSTime();
    if (!target || getMSTimeDiff(_chaseGuardMs, now) < CHASE_GUARD_MS)
        return;
    _chaseGuardMs = now;
    HoldsChaseAtGround(target, ResolveEngageStandOff(me), "chase_guard");
}

bool BotAI::HoldsChaseAtGround(Unit* target, float standOff, char const* caller)
{
    if (me->GetMap()->IsDungeon())
        return false;
    // The escape's walk ends before the chase goes on.
    if (MoveOwnerLive() == MoveOwner::Hazard && _hazardAvoidActive)
        return true;
    if (standOff > 0.0f || !me->IsInCombat() || target->GetVictim() != me)
        return false;
    // The bare chase goes on past melee range, to the two hitboxes (`ChaseMovementGenerator`).
    float const reachYd = me->GetMeleeRange(target);
    float const contactYd = std::min(reachYd, me->GetCombatReach() + target->GetCombatReach() + CONTACT_DISTANCE);
    float const targetYd = me->GetExactDist2d(target);
    if (targetYd <= contactYd)
        return false;
    std::vector<BotGroundWalk::Disk> ground;
    if (!GroundOnTheWay(ground))
        return false;
    float const mx = me->GetPositionX(), my = me->GetPositionY();
    // The point of the straight way that lies \a yd from the target, and whether that way there is clear.
    auto const wayTo = [&](float yd, float& x, float& y)
    {
        float const share = (targetYd - yd) / targetYd;
        x = mx + (target->GetPositionX() - mx) * share;
        y = my + (target->GetPositionY() - my) * share;
        return BotGroundWalk::InsideYards(mx, my, x, y, ground) <= 0.0f;
    };
    float x = 0.0f, y = 0.0f;
    if (wayTo(contactYd, x, y))
        return false;

    uint32 const now = getMSTime();
    if (!_groundLeg.HoldMs || getMSTimeDiff(_groundLeg.HoldSeenMs, now) > CHASE_HOLD_GAP_MS)
    {
        _groundLeg.HoldMs = now ? now : 1;
        BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "chase_hold").Str("caller", caller).UInt("entry", target->GetEntry())
            .UInt("areas", uint32(ground.size())).Real("target_yd", targetYd).Real("reach_yd", reachYd).Emit();
    }
    _groundLeg.HoldSeenMs = now;
    MotionMaster* const motion = me->GetMotionMaster();
    bool const inReach = targetYd <= reachYd;
    if (!inReach && getMSTimeDiff(_groundLeg.HoldMs, now) >= CHASE_HOLD_MAX_MS)
        return false;
    if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
    {
        motion->Remove(CHASE_MOTION_TYPE);
        me->StopMoving();
    }
    // Melee range itself lies outside the ground: the bot fights from there. Else it waits half a yard short of the edge on its
    // way to the target, so the target's first steps bring it into reach.
    if (inReach || me->isMoving())
        return true;
    float standYd = std::max(contactYd, reachYd - 0.5f);
    if (!wayTo(standYd, x, y))
    {
        while (standYd < targetYd && !wayTo(standYd, x, y))
            standYd += 0.5f;
        standYd += 0.5f;
        wayTo(standYd, x, y);
    }
    if (standYd < reachYd || standYd <= targetYd - 1.0f)
    {
        float z = me->GetPositionZ();
        me->UpdateAllowedPositionZ(x, y, z);
        motion->MovePoint(0, x, y, z);
    }
    return true;
}

bool BotAI::IsChaseHeldAtGround() const
{
    uint32 const now = getMSTime();
    return _groundLeg.HoldMs && !me->GetMap()->IsDungeon() && getMSTimeDiff(_groundLeg.HoldSeenMs, now) <= CHASE_HOLD_GAP_MS
        && getMSTimeDiff(_groundLeg.HoldMs, now) < CHASE_HOLD_MAX_MS;
}

void BotAI::ChaseForEngage(Player* bot, Unit* target, float standOff, MoveOwner asker, char const* caller)
{
    // A chase toward a target is the bot's own engage (`Combat.rotation.engage` started_by).
    NoteBotEngage(bot, target);
    // A higher movement owner holds the bot's feet: the engage keeps its attack and skips the chase.
    if (!MayMoveBot(bot, asker, caller))
        return;
    if (BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI()); ai && ai->HoldsChaseAtGround(target, standOff, caller))
        return;
    // A facing cast on this target holds the bot's movement (its strafe or its stop) until
    // the cast ends; the quest controller's per-tick re-issue must not put the back-off chase back.
    if (BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI()); ai && ai->_faceHold.Active && ai->_faceHold.Target == target->GetGUID())
    {
        if (ai->_faceHold.Strafe || ai->_faceHold.StandStill)
            return;
        // A chase installed mid-cast (the bot was attacked while travelling and engages now) re-paths
        // away while the target stands inside its band's floor (`ChaseMovementGenerator::Update`:
        // the range's minimum plus both hitboxes, or CONTACT_DISTANCE for the bare chase). That is the away move the hold replaces with a strafe;
        // the engage chase is what the cast's end re-installs.
        // Measured as the core measures it (`PositionOkay`'s `IsInDist`: the 3D centre distance), so a
        // target on a ledge or a ramp over the bot is held exactly when the chase would back off.
        float const floor = standOff > 0.0f ? bot->GetCombatReach() + target->GetCombatReach() : CONTACT_DISTANCE;
        ai->NoteChaseFloorSplit(target, floor, 0.0f, "engage_chase");
        if (bot->GetExactDist(target) < floor)
        {
            ai->_faceHold.RestoreTarget = target->GetGUID();
            ai->_faceHold.RestoreHasAngle = false;
            ai->_faceHold.RestoreHasRange = standOff > 0.0f;
            if (standOff > 0.0f)
            {
                ChaseRange const range(0.0f, standOff);
                ai->_faceHold.RestoreMin = range.MinRange;
                ai->_faceHold.RestoreMinTol = range.MinTolerance;
                ai->_faceHold.RestoreMaxTol = range.MaxTolerance;
                ai->_faceHold.RestoreMax = range.MaxRange;
            }
            ai->BeginFaceHoldStrafe(target, "engage_chase");
            return;
        }
    }
    // Melee keeps the bare chase exactly: its default range is the game's own
    // melee range. A ranged posture approaches until it is inside its stand-off
    // and no further: the minimum of 0 means a mob that walks onto the caster
    // does not walk it back out (the user's decision: stand and cast, no kite).
    if (BotSteer::SteerBeyondHorizon(bot, target, "chase"))
        return;
    if (BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI()))
        ai->NoteMover(caller);
    if (standOff <= 0.0f)
        bot->GetMotionMaster()->MoveChase(target);
    else
        bot->GetMotionMaster()->MoveChase(target, ChaseRange(0.0f, standOff));
}

bool BotAI::HoldsEngageForStealth(Player* bot, Unit* target)
{
    static constexpr uint32 SPELL_ROGUE_STEALTH = 1784;
    static constexpr uint32 HOLD_MS = 2500;
    static std::mutex lock;
    static std::unordered_map<ObjectGuid, std::pair<ObjectGuid, uint32>> holds;
    std::lock_guard<std::mutex> guard(lock);

    if (!bot || !target || bot->GetClass() != CLASS_ROGUE)
        return false;

    // A rogue engages without the hold when it is in combat already, Stealth is not known, or its
    // cooldown is longer than the window (the fight's `Combat.rotation.engage` row is the record).
    auto const decline = [&]()
    {
        holds.erase(bot->GetGUID());
        return false;
    };

    SpellInfo const* stealth = sSpellMgr->GetSpellInfo(SPELL_ROGUE_STEALTH, DIFFICULTY_NONE);
    int64 const cooldownMs = stealth ? int64(std::chrono::duration_cast<Milliseconds>(bot->GetSpellHistory()->GetRemainingCooldown(stealth)).count()) : -1;
    if (bot->HasAuraType(SPELL_AURA_MOD_STEALTH))
    {
        holds.erase(bot->GetGUID());
        return false;
    }
    if (bot->IsInCombat())
        return decline();
    if (!stealth || !bot->HasSpell(SPELL_ROGUE_STEALTH))
        return decline();

    uint32 const now = getMSTime();
    auto it = holds.find(bot->GetGUID());
    if (it == holds.end() || it->second.first != target->GetGUID())
    {
        // A fresh hold only when Stealth can be cast inside the window: its 2 s cooldown starts when
        // the aura goes (a mount removes it), so a short mounted hop dismounts with part of it left.
        // A running hold outlasts the cooldown the cast itself starts: the aura lands a moment after
        // it, and releasing on the cooldown let the engage swing and break the Stealth just cast.
        if (cooldownMs > int64(HOLD_MS - 500))
            return decline();
        holds[bot->GetGUID()] = { target->GetGUID(), now };
        BotEvent("Combat", "target", "stealth_hold").Bot(bot).Str("target", target->GetName()).UInt("entry", target->GetEntry())
            .Real("distance", bot->GetDistance(target)).Int("cooldown_ms", cooldownMs).UInt("hold_ms", HOLD_MS).Emit();
        return true;
    }
    return getMSTimeDiff(it->second.second, now) < HOLD_MS;
}

bool BotAI::StealthHoldsMelee(Player* bot, Unit* target)
{
    static std::mutex lock;
    static std::unordered_map<ObjectGuid, uint32> inRangeSince;
    std::lock_guard<std::mutex> guard(lock);

    if (!bot || bot->GetClass() != CLASS_ROGUE || !bot->HasAuraType(SPELL_AURA_MOD_STEALTH))
    {
        if (bot)
            inRangeSince.erase(bot->GetGUID());
        return false;
    }
    if (!target || !bot->IsWithinMeleeRange(target))
    {
        inRangeSince.erase(bot->GetGUID());
        return true;
    }
    uint32 const now = getMSTime();
    auto it = inRangeSince.emplace(bot->GetGUID(), now).first;
    return getMSTimeDiff(it->second, now) < 2500;
}

bool BotAI::InGhostWolf(Player const* bot)
{
    return bot && bot->HasAura(BOT_SPELL_GHOST_WOLF);
}

void BotAI::LeaveGhostWolf(Player* bot)
{
    if (bot)
        bot->RemoveAurasDueToSpell(BOT_SPELL_GHOST_WOLF);
}

void BotAI::EngageTarget(Player* bot, Unit* target, MoveOwner asker, char const* caller)
{
    // A passenger whose seat cannot attack (VEHICLE_SEAT_FLAG_CAN_ATTACK unset: Crowley's Horse seat 5106)
    // has only the vehicle's spells, as a player there has; `Unit::Attack` does not check the seat, and the melee
    // swing from the horse drew every Bloodfang Stalker on the 14212 ride onto the rider.
    if (Vehicle* const vehicle = bot->GetVehicle())
        if (VehicleSeatEntry const* const seat = vehicle->GetSeatForPassenger(bot); !seat || !seat->HasFlag(VEHICLE_SEAT_FLAG_CAN_ATTACK))
            return;

    // A bot in the air on a flight leg does not drop out of it to fight: a player flying over a creature that aggroes
    // flies on and fights where it lands. The dismount below would drop the bot out of the sky, short of the leg's target.
    if (BotTravelMgr::OnFlightLeg(bot))
        return;

    // A mounted player cannot start an attack at all (`Unit::Attack` returns false
    // while `IsMounted()`); the client dismounts when the player attacks.
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);

    // Only the tank opens in a dungeon run (`BotWakeGate::OpenAllowed`).
    if (!BotWakeGate::OpenAllowed(bot, target, "engage"))
        return;

    // A shaman that commits to a fight leaves Ghost Wolf, as its player does before the first cast: the form refuses
    // every not-while-shapeshifted spell, the opener included. The form stays on while the bot breaks off or retreats.
    if (InGhostWolf(bot) && !sBotQuestMgr->IsRetreating(bot) && !sBotQuestMgr->IsLeaving(bot))
    {
        BotEvent("Combat", "rotation", "cast").Bot(bot).Str("what", "unshift").UInt("form", uint32(bot->GetShapeshiftForm()))
            .Str("by", "engage").Str("target", target->GetName()).UInt("entry", target->GetEntry())
            .Real("distance", bot->GetDistance(target)).Emit();
        LeaveGhostWolf(bot);
    }

    // The bot's own attack (`Combat.rotation.engage` started_by=bot).
    NoteBotEngage(bot, target);

    // A rogue that rode up to its target is out of combat and unstealthed here; the
    // `Attack` below puts it in combat and kills the Stealth rule for the whole fight. Walk in
    // without attacking until the next rotation tick has cast Stealth (bounded, once per target).
    if (HoldsEngageForStealth(bot, target))
    {
        ChaseForEngage(bot, target, 0.0f, asker, caller);
        return;
    }

    float const standOff = ResolveEngageStandOff(bot);

    bot->Attack(target, !StealthHoldsMelee(bot, target));
    ChaseForEngage(bot, target, standOff, asker, caller);
}
