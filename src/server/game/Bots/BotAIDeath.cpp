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
#include "BotRecoveryOrders.h"
#include "BotRecoveryRules.h"
#include "BotWalkValidator.h"

namespace
{

    // How long a bot stays dead before it is resurrected. Short, because a bot
    // has nobody to run back to its corpse; it simply comes back and resumes.
    constexpr uint32 BOT_CORPSE_RECOVERY_DELAY_MS = 4000;

    // Voidspark's `dead:reclaim_offset_from_camp`: a bot
    // that comes back at full health *inside* the pack that just killed it is
    // re-aggroed on the tick it stands up and dies again at the same spot. A *live hostile* this close to the corpse moves the
    // revive point `Bot.Dungeon.WipeReviveOffsetYards` further along the
    // corpse-to-threat line, so the bot stands up outside the camp instead of in
    // it. A dead or pacified creature is not a reason to move.
    constexpr float BOT_WIPE_REVIVE_THREAT_YARDS = 20.0f;

    // A bot that already died at its current step without progress is revived at the closest graveyard
    // (the spirit-healer revive a player takes) instead of beside its corpse: a corpse in a pit full of packs (the
    // Gol'Bolar Quarry Mine, indoors, no mount) otherwise stands back up in the same pit three times and the step stops
    // with step_kills_bot. A graveyard this close to the corpse buys nothing over the offset revive.
    constexpr uint32 BOT_GRAVEYARD_REVIVE_AFTER_DEATHS = 1;
    constexpr float BOT_GRAVEYARD_REVIVE_MIN_YARDS = 40.0f;

    // A revive point in the open world stands this far outside every hostile creature's aggro radius
    // (`Creature::GetAttackDistance`, at most BOT_REVIVE_MAX_AGGRO_YD); when no point within the offset is clear the
    // search reaches out to two and three times the offset.
    constexpr float BOT_REVIVE_AGGRO_MARGIN_YD = 5.0f;
    constexpr float BOT_REVIVE_MAX_AGGRO_YD = 45.0f;

    constexpr uint32 BOT_DUNGEON_DEATH_JITTER_MIN_MS = 3000;
    // A dead bot sent to its dungeon's entrance stands up once it is this near the entrance (its teleport has landed).
    constexpr float BOT_DUNGEON_ENTRANCE_LANDED_YD = 5.0f;
}


/// Whether the bot can walk from `from` to `to` by the rules its own legs are judged with: a complete navmesh path the
/// walk validator does not refuse. The path is searched from `from`, as a leg launched there is: the path to `from`
/// turned around has other points where the navmesh joins two floors, and a rise is judged unlike a drop.
static bool WalksOutOf(Player* me, G3D::Vector3 const& from, G3D::Vector3 const& to)
{
    PathGenerator path(me);
    path.CalculatePath(from.x, from.y, from.z, to.x, to.y, to.z, false);
    if (path.GetPathType() != PATHFIND_NORMAL)
        return false;
    BotWalkValidator::Options options;
    options.FromPath = true;
    BotWalkValidator::Result const result = BotWalkValidator::Validate(me, path.GetPath(), options);
    return !result.Validated || result.Ok();
}

/// Move a corpse's revive point out of the camp that killed
/// it. The point is `offset` yards from the corpse, along the corpse-to-nearest-live-
/// hostile line - the reference's "human ghost-walks to the EDGE of aggro range and
/// rezzes there, mirror that". The bot is still a corpse here, so `NearTeleportTo` is
/// the only way to move it (and the only one the reference uses either) - and that
/// teleport is *finished* by `BotMgr::AcknowledgeTeleport` on the bot's own session
/// tick, so this reports the point it asked for (`outX/Y/Z`) rather than reading the
/// position back in the same tick. Returns true when the point moved.
struct ReviveSearch
{
    uint32 Tried = 0;
    uint32 NotClear = 0;
    uint32 NoFloor = 0;
    uint32 NoWalk = 0;
};

static bool ReviveAwayFromCamp(Player* me, float offset, float& outX, float& outY, float& outZ, ReviveSearch& search)
{
    struct ThreatCheck
    {
        Player* Bot;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            return creature && creature->IsAlive() && Bot->IsValidAttackTarget(creature);
        }
    } check{ me };

    std::vector<Unit*> nearby;
    Trinity::UnitListSearcher searcher(me->GetPhaseShift(), nearby, check);
    Cell::VisitAllObjects(me->GetPositionX(), me->GetPositionY(), me->GetMap(), searcher,
        BOT_WIPE_REVIVE_THREAT_YARDS);

    Creature* nearest = nullptr;
    float nearestDistance = 0.0f;
    for (Unit* unit : nearby)
    {
        Creature* const creature = unit->ToCreature();
        float const distance = me->GetDistance(creature);
        if (!nearest || distance < nearestDistance)
        {
            nearest = creature;
            nearestDistance = distance;
        }
    }

    if (!nearest)
        return false;

    float const corpseX = me->GetPositionX();
    float const corpseY = me->GetPositionY();
    float const corpseZ = me->GetPositionZ();

    float dx = corpseX - nearest->GetPositionX();
    float dy = corpseY - nearest->GetPositionY();
    float const length = std::sqrt(dx * dx + dy * dy);
    if (length < 0.01f)
    {
        // The corpse and the threat share a point (an AoE that killed it in melee):
        // any direction is as good as another, and one has to be picked.
        dx = 1.0f;
        dy = 0.0f;
    }
    else
    {
        dx /= length;
        dy /= length;
    }
    float const awayAngle = std::atan2(dy, dx);

    // The live hostiles a candidate point must stand clear of: the camp around the corpse and any other camp
    // within the offset's reach (a point straight away from one camp can land in the next one - a Gilneas
    // hunter revived among the Bloodfang Stalkers 30 yd behind the Frenzied Stalkers that killed it, and
    // fought them 60 yd from its own step until the step's budget ran out).
    bool const openWorld = !me->GetMap()->Instanceable();
    std::vector<Unit*> around;
    Trinity::UnitListSearcher aroundSearcher(me->GetPhaseShift(), around, check);
    Cell::VisitAllObjects(me->GetPositionX(), me->GetPositionY(), me->GetMap(), aroundSearcher,
        openWorld ? offset * 3.0f + BOT_REVIVE_MAX_AGGRO_YD : offset + BOT_WIPE_REVIVE_THREAT_YARDS);

    // In the open world a point is clear when it stands outside the aggro radius of every hostile creature around
    // it: a point merely further from the camp than the corpse can still stand inside the next creature's reach,
    // and a point far out in a populated zone is never further than the corpse from every creature by half the
    // radius.
    auto const outsideAggro = [&around, me](float px, float py)
    {
        for (Unit* unit : around)
        {
            Creature* const creature = unit->ToCreature();
            if (!creature->IsHostileTo(me))
                continue;
            float const reach = std::min(creature->GetAttackDistance(me), BOT_REVIVE_MAX_AGGRO_YD) + BOT_REVIVE_AGGRO_MARGIN_YD;
            if (std::hypot(creature->GetPositionX() - px, creature->GetPositionY() - py) < reach)
                return false;
        }
        return true;
    };

    // The nearest live hostile's distance from a point (2D): a candidate point must stand clear of every camp,
    // not just of the one creature the bearing was taken from.
    auto const nearestHostileDistance = [&around](float px, float py)
    {
        float best = std::numeric_limits<float>::max();
        for (Unit* unit : around)
            best = std::min(best, std::hypot(unit->GetPositionX() - px, unit->GetPositionY() - py));
        return best;
    };
    float const corpseClearance = nearestHostileDistance(corpseX, corpseY);

    // One bearing straight away from the threat is not enough on a terrace or a ledge - the point
    // there falls off the edge to the floor below (the Gilneas cathedral square, 18 yd under a z 29 corpse),
    // which is no walk from the corpse, and the bot revived beside the creature that killed it. So the search
    // fans out: the full offset first on bearings turning away from straight-back (0, +-30, +-60, +-90,
    // +-120 deg), then the same bearings at shorter radii. A candidate holds when its floor is on the corpse's
    // level (searched down from just above the corpse, with the vmaps, so a cave revive stays on the cave
    // floor - from MAX_HEIGHT the search found the terrain above the cave), the bot walks to it from the corpse
    // (a pathed, complete walk no longer than 2.5x the radius), the bot walks out of it again (the walk validator
    // accepts the path from it back to the corpse) and it stands further from every live hostile
    // (within the offset's reach) than the corpse by at least half the radius - in the open world, outside every
    // hostile creature's aggro radius instead. No candidate keeps the corpse's own spot.
    static constexpr float BEARINGS_DEG[] = { 0.0f, 30.0f, -30.0f, 60.0f, -60.0f, 90.0f, -90.0f, 120.0f, -120.0f,
        150.0f, -150.0f, 180.0f };
    static constexpr float RADIUS_SHARES[] = { 1.0f, 0.66f, 0.4f, 2.0f, 3.0f };
    // A candidate's floor lies within REVIVE_MESH_VERT_YD of a navmesh polygon within REVIVE_MESH_BOX_YD of it.
    static constexpr float REVIVE_MESH_BOX_YD = 1.5f;
    static constexpr float REVIVE_MESH_VERT_YD = 2.0f;
    uint32& tried = search.Tried;
    uint32& noFloor = search.NoFloor;
    uint32& noWalk = search.NoWalk;
    uint32& notClear = search.NotClear;
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    bool found = false;
    // In a dungeon run the first pass also keeps the point out of every un-engaged hostile's aggro radius
    // (`BotDungeonMgr::MemberMoveAllowed`, kind `revive`); the second is the search as it was.
    bool const gated = sBotDungeonMgr->InRunOnMap(me);
    // The walk out of a candidate is judged only where the walk validator refuses the bot's own legs.
    bool const judgeWalkOut = BotWalkValidator::CurrentMode() == BotWalkValidator::Mode::Enforce && !me->GetTransport();
    for (int pass = gated ? 0 : 1; pass < 2 && !found; ++pass)
    for (float share : RADIUS_SHARES)
    {
        float const r = offset * share;
        if (share > 1.0f && !openWorld)
            break;
        if (r < 6.0f && share < 1.0f)
            continue;
        for (float bearingDeg : BEARINGS_DEG)
        {
            ++tried;
            float const angle = awayAngle + bearingDeg * float(M_PI) / 180.0f;
            float const cx = corpseX + std::cos(angle) * r;
            float const cy = corpseY + std::sin(angle) * r;
            if ((openWorld ? !outsideAggro(cx, cy) : nearestHostileDistance(cx, cy) < corpseClearance + r * 0.5f)
                || (pass == 0 && !sBotDungeonMgr->MemberMoveAllowed(me, cx, cy, corpseZ, "revive", 0.0f, false)))
            {
                ++notClear;
                continue;
            }
            float const height = me->GetMap()->GetHeight(me->GetPhaseShift(), cx, cy, corpseZ + 5.0f, true, 30.0f);
            if (!std::isfinite(height) || height <= INVALID_HEIGHT || std::fabs(height - corpseZ) > std::max(6.0f, r * 0.5f))
            {
                ++noFloor;
                continue;
            }
            // The floor must be one the bot stands on, on the navmesh. The probe from over the corpse reads the
            // underside of a slab as a floor (Hrdruid revived at (-11058.65, -3488.50, 69.81) under a slab of the Okril'lon
            // camp, Blasted Lands, 4.86 yd over the navmesh), and a model's top the navmesh does not cover the same way; the
            // path check below accepts either, its end lifted onto that surface.
            if (!BotSteer::HasHeadroom(me->GetMap(), me->GetPhaseShift(), cx, cy, height)
                || std::isnan(BotSteer::NavFloorZ(me->GetMap(), me->GetPhaseShift(), cx, cy, height, REVIVE_MESH_BOX_YD, REVIVE_MESH_VERT_YD)))
            {
                ++noFloor;
                continue;
            }
            // A revive point in magma or slime is a death by environmental damage on the first tick.
            bool swims = false;
            {
                LiquidData liquid;
                ZLiquidStatus const liquidStatus = me->GetMap()->GetLiquidStatus(me->GetPhaseShift(), cx, cy, height, {}, &liquid,
                    me->GetCollisionHeight());
                if (liquidStatus != LIQUID_MAP_NO_WATER
                    && liquid.type_flags.HasFlag(map_liquidHeaderTypeFlags::Magma | map_liquidHeaderTypeFlags::Slime))
                {
                    ++notClear;
                    continue;
                }
                swims = (liquidStatus & (LIQUID_MAP_IN_WATER | LIQUID_MAP_UNDER_WATER)) != 0;
            }
            // The point must be one the bot walks to from the corpse: a floor found below a terrace's edge is a
            // pocket the bot never walks out of.
            PathGenerator path(me);
            path.CalculatePath(cx, cy, height, false);
            Movement::PointsArray const& points = path.GetPath();
            float const walk = path.GetPathType() == PATHFIND_NORMAL && !points.empty() ? path.GetPathLength() : 0.0f;
            if (!walk || (points.back() - G3D::Vector3(cx, cy, height)).length() > 3.0f || walk > r * 2.5f)
            {
                ++noWalk;
                continue;
            }
            // Last, on the few candidates everything else accepts: a second path search and the validator's walk of it.
            // A point in water deep enough to swim is left without a walk.
            if (judgeWalkOut && !swims && !WalksOutOf(me, G3D::Vector3(cx, cy, height), G3D::Vector3(corpseX, corpseY, corpseZ)))
            {
                ++noWalk;
                continue;
            }
            x = cx;
            y = cy;
            z = height;
            found = true;
            break;
        }
        if (found)
            break;
    }

    if (!found)
        return false;

    me->NearTeleportTo(x, y, z, me->GetOrientation());

    outX = x;
    outY = y;
    outZ = z;
    return true;
}

/// Release jitter ("instant release was a robot tell") - and
/// here it matters twice over: a wiped party whose five members stand up on the
/// same server tick is the loudest robot tell of all. Deterministic per bot (its
/// guid), so the same death reproduces.
static uint32 DungeonReleaseJitter(Player* me)
{
    uint32 const spanMs = uint32(std::max(0, sBotConfig->CorpseRecovery.ReleaseJitterMs));

    return spanMs
        ? BOT_DUNGEON_DEATH_JITTER_MIN_MS
            + uint32((me->GetGUID().GetCounter() * 2654435761ull) % (spanMs + 1))
        : 0;
}

bool BotAI::HandleDungeonDeath(uint32 now)
{
    if (!_dungeonDeathSinceMs)
    {
        _dungeonDeathSinceMs = now ? now : 1;

        // Release-vs-wait tree - "a corpse waits only while a
        // resurrection is actually possible". The reference's split was a class
        // list (`group_can_rez`: an alive healer-class groupmate within 80 yd of the
        // corpse is worth `Bot.CorpseRecovery.GroupRezWaitMs`, its
        // `kGroupRezWaitMs`; anybody else is worth only the
        // `Bot.CorpseRecovery.ReleaseStallMs` stall, `kPreReleaseStallMs`) - and it
        // held corpses nobody could raise for 90 s while it would *not* have waited
        // for the one resurrection a death knight brings. `ResolveRezWait` asks the
        // capability instead, through the same spellbook-by-effect scan the resurrection
        // assistant casts from.
        RezWait const rez = ResolveRezWait(me);
        uint32 const stallMs = uint32(std::max(0, sBotConfig->CorpseRecovery.ReleaseStallMs));
        uint32 const rezWaitMs = uint32(std::max(0, sBotConfig->CorpseRecovery.GroupRezWaitMs));
        _dungeonDeathHoldMs = (rez.Waits() ? rezWaitMs : stallMs) + DungeonReleaseJitter(me);

        // The wait names the carrier it is waiting on: which member, with which
        // spell, at what distance is the whole of the evidence for the decision.
        // Each release names the half that failed instead.
        std::string why;
        switch (rez.Reason)
        {
            case RezWait::Shape::Carrier:
                why = Trinity::StringFormat(
                    "because '{}' carries resurrection {} and stands {:.1f} yd away (Bot.CorpseRecovery.RezReachYards = {:.0f})",
                    rez.Carrier->GetName(), rez.SpellId, rez.Distance, rez.ReachYards);
                break;
            case RezWait::Shape::CarrierTooFar:
                why = Trinity::StringFormat(
                    "with no resurrection in sight: the nearest carrier '{}' (resurrection {}) stands {:.1f} yd away, past Bot.CorpseRecovery.RezReachYards = {:.0f}, and a carrier that cannot reach the corpse is not worth waiting for",
                    rez.Carrier->GetName(), rez.SpellId, rez.Distance, rez.ReachYards);
                break;
            case RezWait::Shape::OtherInstance:
                why = Trinity::StringFormat(
                    "with no resurrection in sight: its carrier '{}' (resurrection {}) stands in another instance of map {} (instance {} vs this corpse's {}), so its resurrection cannot reach this corpse however near it reads",
                    rez.Carrier->GetName(), rez.SpellId, me->GetMapId(),
                    rez.Carrier->GetMap()->GetInstanceId(), me->GetMap()->GetInstanceId());
                break;
            case RezWait::Shape::NoCarrier:
                why = Trinity::StringFormat(
                    "with no resurrection in sight: no alive party member carries a resurrection spell at all (Bot.CorpseRecovery.RezReachYards = {:.0f})",
                    rez.ReachYards);
                break;
        }

        // The hold as a row, once per rule/reason change (here, and where the wipe latches).
        char const* const rule = rez.Reason == RezWait::Shape::Carrier ? "Carrier"
            : rez.Reason == RezWait::Shape::CarrierTooFar ? "CarrierTooFar"
            : rez.Reason == RezWait::Shape::OtherInstance ? "OtherInstance" : "NoCarrier";
        auto const ctx = sBotQuestMgr->GetCombatContext(me);
        BotEvent("Combat", "death", "held").Bot(me).Span(ctx.Attempt, ctx.Trip)
            .Str("rule", rule).Str("reason", why).UInt("held_ms", now - _dungeonDeathSinceMs)
            .UInt("hold_ms", _dungeonDeathHoldMs).Emit();
    }

    // The run's call, re-read every tick (`BotRecoveryOrders`, the controller's recovery lane): a wait for a battle
    // resurrection or a resurrection holds the corpse for as long as the call stands (the controller bounds it); a release
    // stands the corpse up at the entrance after its own jitter, whatever was left of the hold above. A corpse no run
    // decides keeps the hold above.
    if (std::optional<uint8> const call = BotRecoveryOrders::DeathCallOf(me))
    {
        if (*call != uint8(BotRecoveryRules::DeathCall::Release))
        {
            _dungeonDeathWipeMs = 0;
            return true;
        }
        if (!_dungeonDeathWipeMs)
        {
            _dungeonDeathWipeMs = now ? now : 1;
            uint32 const elapsedMs = _dungeonDeathWipeMs - _dungeonDeathSinceMs;
            _dungeonDeathWipeHoldMs = DungeonReleaseJitter(me);
            auto const ctx = sBotQuestMgr->GetCombatContext(me);
            BotEvent("Combat", "death", "held").Bot(me).Span(ctx.Attempt, ctx.Trip)
                .Str("rule", "RecoveryRelease").Str("reason", "the run's recovery releases this corpse: it runs back from the entrance")
                .UInt("held_ms", elapsedMs).UInt("hold_ms", _dungeonDeathWipeHoldMs).UInt("own_hold_ms", _dungeonDeathHoldMs).Emit();
        }
    }

    uint32 const sinceMs = _dungeonDeathWipeMs ? _dungeonDeathWipeMs : _dungeonDeathSinceMs;
    uint32 const holdMs = _dungeonDeathWipeMs ? _dungeonDeathWipeHoldMs : _dungeonDeathHoldMs;
    if (now - sinceMs < holdMs)
        return true;

    // A boss encounter in progress in a raid holds the release until the encounter ends (the boss dies, or the raid wipes and
    // the boss resets): a player cannot zone in during an encounter, and the release puts the player back at the
    // entrance inside the instance - the same rule `WorldSession::HandleRepopRequest` applies to a human. A battle
    // resurrection still lands (the request is answered before this hold); a wipe latched meanwhile releases with
    // its short jitter once the encounter has ended.
    if (me->IsDungeonReleaseHeldByEncounter())
    {
        if (!_dungeonDeathEncounterLogged)
        {
            _dungeonDeathEncounterLogged = true;
            auto const ctx = sBotQuestMgr->GetCombatContext(me);
            BotEvent("Combat", "death", "held").Bot(me).Span(ctx.Attempt, ctx.Trip)
                .Str("rule", "EncounterInProgress").Str("reason", "a boss encounter of this instance is in progress: the corpse waits for a battle resurrection or the encounter's end")
                .UInt("held_ms", now - _dungeonDeathSinceMs).UInt("hold_ms", holdMs).Emit();
        }
        return true;
    }

    // A resurrection already being cast at this corpse outlasts the hold: releasing now would put the bot at the
    // entrance a moment before the cast lands (a carrier's out-of-combat resurrection starts only when the fight ends,
    // which can be seconds before the hold runs out).
    if (Player* const caster = ResurrectionCastAt(me))
    {
        if (_dungeonDeathRezCastLogged != caster->GetGUID())
        {
            _dungeonDeathRezCastLogged = caster->GetGUID();
            auto const ctx = sBotQuestMgr->GetCombatContext(me);
            BotEvent("Combat", "death", "held").Bot(me).Span(ctx.Attempt, ctx.Trip)
                .Str("rule", "RezCasting").Str("reason", Trinity::StringFormat("'{}' is casting a resurrection at this corpse", caster->GetName()))
                .UInt("held_ms", now - _dungeonDeathSinceMs).UInt("hold_ms", holdMs).Emit();
        }
        return true;
    }

    return !ReviveAtDungeonEntrance(now);
}

Player* BotAI::ResurrectionCastAt(Player* corpse)
{
    Group const* const group = corpse->GetGroup();
    if (!group)
        return nullptr;
    for (GroupReference const& ref : group->GetMembers())
    {
        Player* const member = ref.GetSource();
        if (!member || member == corpse || !member->IsAlive() || !member->IsInMap(corpse))
            continue;
        Spell const* const spell = member->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        if (!spell || spell->getState() != SPELL_STATE_PREPARING)
            continue;
        Corpse const* const corpseTarget = spell->m_targets.GetCorpseTarget();
        if (spell->m_targets.GetUnitTargetGUID() != corpse->GetGUID()
            && !(corpseTarget && corpseTarget->GetOwnerGUID() == corpse->GetGUID()))
            continue;
        if (spell->GetSpellInfo()->HasEffect(SPELL_EFFECT_RESURRECT) || spell->GetSpellInfo()->HasEffect(SPELL_EFFECT_RESURRECT_WITH_AURA))
            return member;
    }
    return nullptr;
}

void BotAI::ResetDungeonDeath()
{
    _dungeonDeathRezCastLogged.Clear();
    _dungeonDeathEncounterLogged = false;
    _dungeonDeathSinceMs = 0;
    _dungeonDeathHoldMs = 0;
    _dungeonDeathWipeMs = 0;
    _dungeonDeathWipeHoldMs = 0;
}

bool BotAI::ReviveAtDungeonEntrance(uint32 now)
{
    // Where the dungeon death puts the bot back: the dungeon's own entrance, the
    // same resolve a human's release uses (`Player::GetDungeonEntrance`: the
    // dungeon's checkpoint, else the dungeon finder run's port-in point, else the areatrigger that teleports into the map, else the instance
    // lock's entrance).
    // No entrance - the map is not one this tree can resolve - means the rule does
    // not apply and the caller keeps the old behaviour.
    Optional<TeleportLocation> const entrance = me->GetDungeonEntrance();
    if (!entrance)
    {
        auto const ctx = sBotQuestMgr->GetCombatContext(me);
        BotEvent("Combat", "death", "no_entrance").Bot(me).Span(ctx.Attempt, ctx.Trip)
            .UInt("map", me->GetMapId()).UInt("instance_id", me->GetMap() ? me->GetMap()->GetInstanceId() : 0)
            .Str("reason", "no areatrigger or instance-lock entrance resolves for this map; the bot keeps the framework revive").Emit();
        ResetDungeonDeath();
        return false;
    }

    me->CombatStop(true);

    float const x = entrance->Location.GetPositionX();
    float const y = entrance->Location.GetPositionY();
    float const z = entrance->Location.GetPositionZ();

    // The bot is dead or a ghost here, so the move is a teleport and the revive
    // follows it - the same near teleport `ReviveAwayFromCamp` uses, finished by
    // `BotMgr::AcknowledgeTeleport` on the bot's own session tick. The bot stands up
    // only once that tick has landed it: resurrected before, it stands alive at its
    // corpse until the ack, and a boss that reset beside the corpse engages it there.
    if (me->IsBeingTeleported() || me->GetExactDist(x, y, z) > BOT_DUNGEON_ENTRANCE_LANDED_YD)
    {
        if (!me->IsBeingTeleported())
            me->NearTeleportTo(x, y, z, entrance->Location.GetOrientation());
        return false;
    }
    me->ResurrectPlayer(1.0f);
    me->SpawnCorpseBones();
    me->RemovePlayerFlag(PLAYER_FLAGS_GHOST);
    me->SetStandState(UNIT_STAND_STATE_STAND);
    me->GetMotionMaster()->Clear();

    ResetDungeonDeath();
    sBotLootMgr->RepairEquipment(me);
    sBotQuestMgr->OnBotResurrected(me);
    WriteRevived("dungeon_entrance", 0.0f, now, &entrance->Location);
    return true;
}

BotAI::RezWait BotAI::ResolveRezWait(Player* corpse) const
{
    RezWait rez;
    rez.ReachYards = std::max(0.0f,
        sBotConfig->CorpseRecovery.RezReachYards);

    if (!corpse || !corpse->IsInWorld())
        return rez;

    Group* const group = corpse->GetGroup();
    if (!group)
        return rez;

    // A map *id* is equal across two instances of the same map,
    // so the old `GetMapId()` test let a carrier in the *other* instance through -
    // and because two instances of a map share their landing point, that carrier's
    // 2-D distance to the corpse reads ~0, passing the reach bound too. The corpse
    // would then sit out the full `GroupRezWaitMs` for a resurrection that can
    // never arrive, which is this item's whole point inverted. The identity test is
    // `ResolvePartyAnchor`'s (`GetMap()`, not the id); the carrier it rejects is
    // remembered so the release names the instance instead of a distance of ~0 yd.
    Player* elsewhere = nullptr;
    uint32 elsewhereSpellId = 0;

    float nearest = 0.0f;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member == corpse || !member->IsInWorld() || !member->IsAlive())
            continue;

        // The capability, not a class list: `ResurrectSpellOf` is the
        // spellbook-by-effect scan, and it answers exactly the user's rule - "does
        // this member have the ability to resurrect others" - with the id of
        // either its class's out-of-combat resurrection or the battle res it
        // brings. A member that carries none (a hunter, or a healer class whose
        // ability it never learned) is not a carrier, while a death knight's Raise
        // Ally is. It is also the *same* query that decides whether the
        // assistant can actually raise the corpse, so the wait cannot promise
        // something the cast path will not deliver.
        uint32 const spellId = sBotRotationMgr->ResurrectSpellOf(member);
        if (!spellId)
            continue;

        // Identity, before the distance test: a carrier in another instance of this
        // map is not a carrier for *this* corpse, whatever its coordinates read.
        if (member->GetMap() != corpse->GetMap())
        {
            if (!elsewhere)
            {
                elsewhere = member;
                elsewhereSpellId = spellId;
            }
            continue;
        }

        float const dx = member->GetPositionX() - corpse->GetPositionX();
        float const dy = member->GetPositionY() - corpse->GetPositionY();
        float const distance = std::sqrt(dx * dx + dy * dy);

        // The nearest carrier is the one the decision log names, and the one the
        // bound is measured against: a carrier that can reach the corpse is worth
        // the wait even when a second carrier stands further off.
        if (rez.Carrier && distance >= nearest)
            continue;

        rez.Carrier = member;
        rez.SpellId = spellId;
        rez.Distance = distance;
        nearest = distance;
    }

    if (!rez.Carrier)
    {
        // A carrier exists, but only in another instance of this map: nothing about
        // it can reach this corpse, so it is a release like any other - named as the
        // instance mismatch it is rather than as a distance of ~0 yd.
        if (elsewhere)
        {
            rez.Reason = RezWait::Shape::OtherInstance;
            rez.Carrier = elsewhere;
            rez.SpellId = elsewhereSpellId;
            return rez;
        }

        rez.Reason = RezWait::Shape::NoCarrier;
        return rez;
    }

    // Reach bound: a carrier that is alive but cannot reach the
    // corpse buys nothing. This is *not* a bare distance - a carrier that can walk
    // over is worth the wait, which is why the bound is the instance's own scale
    // (`Bot.CorpseRecovery.RezReachYards`) rather than the assistant's cast range.
    if (rez.Distance > rez.ReachYards)
    {
        rez.Reason = RezWait::Shape::CarrierTooFar;
        return rez;
    }

    rez.Reason = RezWait::Shape::Carrier;
    return rez;
}

bool BotAI::HandleCorpseRecovery(uint32 /*diff*/)
{
    if (me->IsAlive() && !me->HasPlayerFlag(PLAYER_FLAGS_GHOST))
    {
        _corpseRecoveryStartMs = 0;
        _graveyardRevive.reset();
        ResetDungeonDeath();
        return false;
    }

    // A resurrect request outranks the corpse rules below. The
    // framework answers it on the bot's own session tick (`BotMgr::
    // AcceptResurrectRequest`), which runs *before* this AI tick in the same world
    // update, so a request can still be pending here only when the cast landed
    // later in the previous update - precisely the window in which the entrance
    // rule must not put the bot back at the dungeon's door or the four-second
    // recovery must not stand it up somewhere else: either would race the
    // resurrect and leave the request unanswered (a stale request the next death
    // clears). Holding costs nothing when the request is answered: the bot is then
    // alive and the early return above resets both timers.
    if (me->IsResurrectRequested())
        return true;

    uint32 const now = getMSTime();

    // Second half: the server-wide dungeon death rule. A player
    // who dies on a dungeon map is put back at the dungeon's *entrance* - a human by
    // her own release (`Player::RepopAtGraveyard`), a bot here, because it has no
    // client to release with. The rule is deliberately not under
    // `Bot.CorpseRecovery.*`: it is about where a dungeon death puts a player back,
    // and it applies to a human exactly as to a bot, so a bot whose own revive is
    // off (`Bot.CorpseRecovery.Enabled = 0`, or `InDungeons = 0`) still comes back.
    if (me->GetMap()->IsDungeon() && sConfigMgr->GetBoolDefault("Death.DungeonReviveAtEntrance", true))
    {
        if (HandleDungeonDeath(now))
            return true;

        // The rule did not apply (no entrance could be resolved for this map):
        // fall through to the bot's own revive, exactly as before.
        if (me->IsAlive())
            return false;
    }

    if (!sBotConfig->CorpseRecovery.Enabled)
        return true;

    // The recovery is a *survival* strategy: open-world questing depends on it (a
    // dead questing bot would hold its route forever with nothing to bring it
    // back). In a dungeon it defeats the run's own wipe detection: it
    // stands the dead party back up four seconds later, so the several
    // *simultaneously* dead members `Bot.Dungeon.WipeDeaths` counts essentially
    // never exist. The gate is dungeon-scoped on purpose - the open world keeps
    // the revive.
    if (me->GetMap()->IsDungeon() && !sBotConfig->CorpseRecovery.InDungeons)
        return true;

    if (!_corpseRecoveryStartMs)
    {
        _corpseRecoveryStartMs = now;
    }

    if (now - _corpseRecoveryStartMs < BOT_CORPSE_RECOVERY_DELAY_MS)
        return true;

    // Come back at full health, clear the corpse and the ghost flag, drop
    // combat and reset movement so the next behaviour tick starts clean.
    // *where* it comes back is part of that - a revive
    // inside the camp that killed the bot re-aggroes on the tick it stands up
    // (the same-two-coordinates death loop), so a live hostile within
    // BOT_WIPE_REVIVE_THREAT_YARDS of the corpse moves the point away from it
    // first. 0 keeps the old in-place revive.
    me->CombatStop(true);

    float const corpseX = me->GetPositionX();
    float const corpseY = me->GetPositionY();
    float reviveX = me->GetPositionX();
    float reviveY = me->GetPositionY();
    float reviveZ = me->GetPositionZ();

    // The repeat death at a step in the open world - the spirit healer's revive at the closest graveyard.
    // `DeathsAtStep` is the step's earlier deaths (`OnBotResurrected` counts this one after the revive), so 1 is the
    // second death at the step. The bot is still dead here, so the move is the near teleport and the revive follows it
    // (the order `ReviveAwayFromCamp` and `ReviveAtDungeonEntrance` use); `TeleportToSafeSpot` also drops the steering
    // state, and the teleport's acknowledgement (`BotMgr::AcknowledgeTeleport` -> `NoteTeleport`) ends an open routed
    // trip `teleported`, so the step plans its travel again from the graveyard. `DeathCount` is not reset: the
    // step's three-death give-up stays.
    // The bot stands up only once the teleport has landed it at the graveyard: resurrected before, it stands alive at
    // its corpse until the acknowledgement, and the creature that killed it engages it there and keeps that combat
    // across the teleport (no mount, the walk back fights it).
    if (_graveyardRevive && _graveyardRevive->GetMapId() != me->GetMapId())
        _graveyardRevive.reset();
    if (_graveyardRevive)
    {
        WorldLocation const graveyard = *_graveyardRevive;
        if (!me->IsBeingTeleported()
            && me->GetExactDist(graveyard.GetPositionX(), graveyard.GetPositionY(), graveyard.GetPositionZ()) > BOT_DUNGEON_ENTRANCE_LANDED_YD)
        {
            // The teleport did not land at the graveyard: send it again.
            if (!BotSteer::TeleportToSafeSpot(me, graveyard))
                _graveyardRevive.reset();
            return true;
        }
        if (me->IsBeingTeleported())
            return true;
    }

    if (!_graveyardRevive && !me->GetMap()->Instanceable()
        && sBotQuestMgr->GetCombatContext(me).DeathsAtStep >= BOT_GRAVEYARD_REVIVE_AFTER_DEATHS)
    {
        char const* method = "none";
        WorldLocation const graveyard = BotSteer::SafeSpot(me, method);
        float const graveyardYd = std::hypot(graveyard.GetPositionX() - corpseX, graveyard.GetPositionY() - corpseY);
        if (std::strcmp(method, "graveyard") == 0 && graveyard.GetMapId() == me->GetMapId()
            && graveyardYd > BOT_GRAVEYARD_REVIVE_MIN_YARDS && BotSteer::TeleportToSafeSpot(me, graveyard))
        {
            _graveyardRevive = graveyard;
            _graveyardReviveYd = graveyardYd;
            return true;
        }
    }

    if (_graveyardRevive)
    {
        float const graveyardYd = _graveyardReviveYd;
        _graveyardRevive.reset();
        // Combat that reached the bot while it lay dead ends with the revive.
        me->CombatStop(true);
        me->ResurrectPlayer(1.0f);
        me->SpawnCorpseBones();
        me->RemovePlayerFlag(PLAYER_FLAGS_GHOST);
        me->SetStandState(UNIT_STAND_STATE_STAND);
        me->GetMotionMaster()->Clear();

        _corpseRecoveryStartMs = 0;
        sBotLootMgr->RepairEquipment(me);
        sBotQuestMgr->OnBotResurrected(me);
        WriteRevived("graveyard", graveyardYd, now);
        sBotArchaeologyMgr->OnBotResurrected(me);
        return false;
    }

    float const reviveOffset = std::max(0.0f,
        sBotConfig->Dungeon.WipeReviveOffsetYards);
    ReviveSearch search;
    bool const moved = reviveOffset > 0.0f && ReviveAwayFromCamp(me, reviveOffset, reviveX, reviveY, reviveZ, search);
    _evOffsetTried = search.Tried;
    _evOffsetNotClear = search.NotClear;
    _evOffsetNoFloor = search.NoFloor;
    _evOffsetNoWalk = search.NoWalk;

    me->ResurrectPlayer(1.0f);
    me->SpawnCorpseBones();
    me->RemovePlayerFlag(PLAYER_FLAGS_GHOST);
    me->SetStandState(UNIT_STAND_STATE_STAND);
    me->GetMotionMaster()->Clear();

    // The position is the point the revive puts the bot at: without the reclaim-offset move
    // that is where it fell, and with it, the point the near teleport lands on
    // (`BotMgr::AcknowledgeTeleport`, the same tick).
    _corpseRecoveryStartMs = 0;
    sBotLootMgr->RepairEquipment(me);
    sBotQuestMgr->OnBotResurrected(me);
    WriteRevived(moved ? "offset" : "in_place", moved ? std::hypot(reviveX - corpseX, reviveY - corpseY) : 0.0f, now);
    sBotArchaeologyMgr->OnBotResurrected(me);
    return false;
}
