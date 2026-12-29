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

#include "BotConsumables.h"
#include "BotAI.h"
#include "BotConfig.h"
#include "BotGroupEvent.h"
#include "BotHazardMgr.h"
#include "BotLfgMgr.h"
#include "BotQuestMgr.h"
#include "BotRotationMgr.h"
#include "BotTurnMemo.h"
#include "BotDefensiveAura.h"
#include "BotEncounterBoss.h"
#include "BotInstanceController.h"
#include "BotPullApproachOrders.h"
#include "BotShelterOrders.h"
#include "BotAIInternal.h"
#include "BotPassageOrders.h"
#include "BotTankFacing.h"
#include "BotTankTools.h"
#include "BotThreatPictures.h"
#include "BotReachTarget.h"
#include "BotTargetMarks.h"
#include "BotWakeGate.h"
#include "GameTime.h"

namespace
{
    /// A member's ledge drop and its climb back (`BotAI::NoteLedgeDrop`, `BotAI::TryClimbBack`). The trail keeps
    /// a point every BOT_CLIMB_TRAIL_STEP_YD (2D) or BOT_CLIMB_TRAIL_STEP_Z_YD (z) for BOT_CLIMB_TRAIL_MS, at most
    /// BOT_CLIMB_TRAIL_POINTS; a 2D jump of more than BOT_CLIMB_TRAIL_JUMP_YD (a teleport) starts it again. A drop is a z
    /// fall of more than BOT_CLIMB_DROP_Z_YD under a trail point of the last BOT_CLIMB_DROP_RECENT_MS within
    /// BOT_CLIMB_DROP_RUN_YD (2D), or under the last update's position within BOT_CLIMB_TRAIL_JUMP_YD (2D). A cut follow path within BOT_CLIMB_DROP_WINDOW_MS of the drop (a fight can stand between
    /// them) jumps back to a pre-drop trail point within BOT_CLIMB_MAX_YD (2D), at least BOT_CLIMB_RISE_YD above the member,
    /// at least BOT_CLIMB_NOT_DROP_YD (2D) from where it landed, on a navmesh polygon within BOT_CLIMB_GROUND_YD of its z
    /// whose server ground agrees within BOT_CLIMB_GROUND_YD, with a complete path to the anchor that steps off no ledge.
    /// At most BOT_CLIMB_PATHS pathfinds per climb; the jump runs at BOT_CLIMB_JUMP_SPEED and owns the follow for at most
    /// BOT_CLIMB_FLIGHT_MS.
    constexpr float BOT_CLIMB_TRAIL_STEP_YD = 0.5f;
    constexpr float BOT_CLIMB_TRAIL_STEP_Z_YD = 0.25f;
    constexpr uint32 BOT_CLIMB_TRAIL_MS = 8000;
    constexpr size_t BOT_CLIMB_TRAIL_POINTS = 48;
    constexpr float BOT_CLIMB_TRAIL_JUMP_YD = 15.0f;
    constexpr float BOT_CLIMB_DROP_Z_YD = 1.5f;
    constexpr uint32 BOT_CLIMB_DROP_RECENT_MS = 3000;
    constexpr float BOT_CLIMB_DROP_RUN_YD = 3.0f;
    constexpr uint32 BOT_CLIMB_DROP_WINDOW_MS = 60000;
    constexpr float BOT_CLIMB_MAX_YD = 12.0f;
    constexpr float BOT_CLIMB_RISE_YD = 1.0f;
    constexpr float BOT_CLIMB_NOT_DROP_YD = 1.0f;
    constexpr float BOT_CLIMB_GROUND_YD = 0.5f;
    constexpr uint32 BOT_CLIMB_PATHS = 6;
    constexpr float BOT_CLIMB_JUMP_SPEED = 10.0f;
    constexpr uint32 BOT_CLIMB_FLIGHT_MS = 3000;
    constexpr uint32 BOT_FACE_HOLD_STRAFE_POINT = 0x46484C44;  // the strafe's point-move id
    constexpr float BOT_FACE_HOLD_ARC_STEP_RAD = float(M_PI) / 90.0f;  // 2 degrees around the target per point
    constexpr size_t BOT_FACE_HOLD_ARC_MAX_POINTS = 250;      // one spline's path; a longer arc is re-launched
    constexpr float BOT_FACE_HOLD_ARC_PROBE_YD = 1.0f;         // yd of arc per collision probe
    constexpr float BOT_FACE_HOLD_ARC_MIN_STEP = 0.15f;        // yd: the shortest segment of the arc's path
    // yd from the target's centre: closer, the 4-degree step would fall under `BOT_FACE_HOLD_ARC_MIN_STEP`
    // and the bot stands for the cast instead.
    constexpr float BOT_FACE_HOLD_ARC_MIN_RADIUS = 0.15f / (float(M_PI) / 45.0f);
    constexpr int32 BOT_FACE_HOLD_ARC_PUSHBACK_MS = 1000;      // two half-second pushbacks
    constexpr uint32 BOT_FACE_HOLD_ARC_MAX_LAUNCHES = 3;       // arcs a cast may launch
    constexpr float BOT_FACE_HOLD_ARC_RECENTRE = 1.0f;         // yd the target may move off the arc's centre
    constexpr float BOT_FACE_HOLD_BACKWARD_DEG = 90.0f;        // a move further off the facing is a backpedal
    constexpr float BOT_FACE_HOLD_ARC_BACKWARD_DEG = 92.0f;    // ... and on the arc, off its centre (90 + half a 4-degree step)
    constexpr float BOT_FACE_HOLD_MIN_SEGMENT = 1.0f;

    BotAI* BotAIOfCaster(Spell const* spell)
    {
        WorldObject* const caster = spell ? spell->GetCaster() : nullptr;
        if (!caster || caster->GetTypeId() != TYPEID_PLAYER)
            return nullptr;
        Player* const bot = caster->ToPlayer();
        if (!bot->GetSession() || !bot->GetSession()->IsBotSession())
            return nullptr;
        return dynamic_cast<BotAI*>(bot->GetAI());
    }
    // A spell's cancelled attack is re-taken within this window: the rotation does not tick while the bot channels
    // (a channel such as Void Torrent or Mind Flay outlasts the cancel), and a fight that moved on longer ago is not the
    // cancelled one's.
    constexpr uint32 BOT_ATTACK_CANCEL_RETAKE_MS = 10000;
    thread_local BotCastSite tlCastSite = BotCastSite::Other;
    constexpr float BOT_COMBAT_FACING_PACKET_DEG = 10.0f;   // observer packet tolerance
    constexpr float BOT_COMBAT_FACING_MAX_DIST = 60.0f;     // a target further off is not faced
    // The victim off the facing a backward move in melee reach is faced at: inside the swing's 120-degree
    // arc (`Unit::getAutoAttackError`'s HasInArc(2pi/3), +/-60) and a facing cast's 180 (+/-90).
    constexpr float BOT_SIDE_FACING_DEG = 50.0f;
    // A cone or line ability counts toward the held pack facing this long after its last cast (`BotAI::PackShapes`).
    constexpr uint32 PACK_SHAPE_MS = 30000;
    // The tank keeps its facing while it scores within this of the best facing's score (one struck enemy weighs at most
    // 1 over all its shapes, an attacker in front 1): a held facing turns for a clear gain only.
    constexpr float PACK_HOLD_SLACK = 0.5f;

    bool StrikesAheadOfCaster(SpellInfo const* info)
    {
        if (!info)
            return false;
        for (SpellEffectInfo const& effect : info->GetEffects())
            for (Targets target : { effect.TargetA.GetTarget(), effect.TargetB.GetTarget() })
                switch (target)
                {
                    case TARGET_UNIT_CONE_ENEMY_24:
                    case TARGET_UNIT_CONE_180_DEG_ENEMY:
                    case TARGET_UNIT_CONE_CASTER_TO_DEST_ENEMY:
                    case TARGET_UNIT_RECT_CASTER_ENEMY:
                    case TARGET_UNIT_RECT_CASTER:
                        return true;
                    default:
                        break;
                }
        return false;
    }

    // A channel whose periodic strike hits the area in front of the caster: the channel's own effects, the spell its
    // periodic trigger effect names, or the tick a spell script casts each period instead (Void Ray 473728 casts
    // 1213649, or 1214595 in Void Metamorphosis, at a rectangle ahead of the demon hunter).
    bool ChannelsFrontStrike(Unit const* caster)
    {
        Spell const* const channel = caster->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        if (!channel || channel->getState() != SPELL_STATE_CHANNELING)
            return false;
        SpellInfo const* const info = channel->GetSpellInfo();
        if (StrikesAheadOfCaster(info))
            return true;
        Difficulty const difficulty = caster->GetMap()->GetDifficultyID();
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL) && effect.TriggerSpell
                && StrikesAheadOfCaster(sSpellMgr->GetSpellInfo(effect.TriggerSpell, difficulty)))
                return true;
        static constexpr std::pair<uint32, uint32> ScriptedTicks[] = { { 473728, 1213649 } };
        for (auto const& [channelId, tickId] : ScriptedTicks)
            if (info->Id == channelId && StrikesAheadOfCaster(sSpellMgr->GetSpellInfo(tickId, difficulty)))
                return true;
        return false;
    }

    char const* BotCastSiteName(BotCastSite site)
    {
        switch (site)
        {
            case BotCastSite::Rotation:  return "rotation";
            case BotCastSite::Quest:     return "quest";
            case BotCastSite::Dungeon:   return "dungeon";
            case BotCastSite::Resurrect: return "resurrect";
            case BotCastSite::Assist:    return "assist";
            default:                     return "other";
        }
    }

    uint32 UnitStateMask(Unit const* unit)
    {
        uint32 mask = 0;
        for (uint32 bit = 0; bit < 32; ++bit)
            if (unit->HasUnitState(1u << bit))
                mask |= 1u << bit;
        return mask;
    }

    BotAI* BotAIOfPlayerUnit(Unit const* unit)
    {
        if (!unit || unit->GetTypeId() != TYPEID_PLAYER)
            return nullptr;
        Player const* const bot = unit->ToPlayer();
        if (!bot->GetSession() || !bot->GetSession()->IsBotSession())
            return nullptr;
        return dynamic_cast<BotAI*>(const_cast<Player*>(bot)->GetAI());
    }
}


void BotAI::NoteFacingCastStart(Spell const* spell)
{
    BotAI* const ai = BotAIOfCaster(spell);
    if (!ai)
        return;
    Player* const bot = ai->me;
    SpellInfo const* const info = spell->GetSpellInfo();
    if (spell->getState() != SPELL_STATE_PREPARING || spell->GetCastTime() <= 0
        || !(info->FacingCasterFlags & SPELL_FACING_FLAG_INFRONT)
        || spell->GetCurrentContainer() != CURRENT_GENERIC_SPELL
        || bot->GetCurrentSpell(CURRENT_GENERIC_SPELL) != spell)
        return;
    Unit* const target = spell->m_targets.GetUnitTarget();
    if (!target || target == bot)
        return;
    if (ai->_faceHold.Active)
        ai->ReleaseFaceHold("replaced");
    ai->StartFaceHold(spell, target);
}

void BotAI::NoteFacingCastCheck(Spell const* spell)
{
    BotAI* const ai = BotAIOfCaster(spell);
    if (!ai || !ai->_faceHold.Active || ai->_faceHold.CastId != spell->m_castId)
        return;
    // A teleport landing in the cast's last tick (the staging loop's `.bots teleport`) sets the
    // destination's orientation after the last AI tick re-faced the target, and this check runs
    // before the next one: the jumped bot is re-faced here, as that AI tick would have.
    Player* const bot = ai->me;
    float const dx = bot->GetPositionX() - ai->_faceHold.LastX, dy = bot->GetPositionY() - ai->_faceHold.LastY;
    if (dx * dx + dy * dy < 4.0f)
        return;
    if (Unit* const target = ObjectAccessor::GetUnit(*bot, ai->_faceHold.Target))
        bot->SetOrientation(bot->GetAbsoluteAngle(target));
    ai->_faceHold.Jumped = true;
}

namespace
{
    // A creature's cast with a cast time begins or ends: the bots of its map look at once.
    void WakeForCast(Spell const* spell)
    {
        Unit const* const caster = spell->GetCaster() ? spell->GetCaster()->ToUnit() : nullptr;
        if (caster && caster->IsCreature() && caster->GetMap() && (spell->GetCastTime() > 0 || spell->GetSpellInfo()->IsChanneled()))
        {
            BotAI::WakeBots(caster->GetMap());
            // The creatures it summons are ordered on in the map update they appear in.
            if (caster->GetMap()->IsDungeon() && BotPullApproachOrders::SummonsKillFirst(caster->ToCreature()))
                if (BotControllerRef const controller = BotControllerRef::OfObject(caster))
                    controller->PlanTargetsNow();
        }
    }
}

void BotAI::NoteFacingCastEnd(Spell const* spell, char const* outcome)
{
    WakeForCast(spell);
    BotAI* const ai = BotAIOfCaster(spell);
    if (!ai || !ai->_faceHold.Active || ai->_faceHold.CastId != spell->m_castId)
        return;
    ai->ReleaseFaceHold(outcome);
}

void BotAI::NoteAttackCancelled(Spell const* spell, Unit* victim, bool melee)
{
    BotAI* const ai = BotAIOfCaster(spell);
    if (!ai || !victim)
        return;
    ai->_attackCancelledVictim = victim->GetGUID();
    ai->_attackCancelledMs = getMSTime();
    ai->_attackCancelledSpell = spell->GetSpellInfo()->Id;
    ai->_attackCancelledMelee = melee;
}

Unit* BotAI::TakeAttackCancelledVictim(Player* bot, bool& melee, uint32& spellId)
{
    BotAI* const ai = bot ? dynamic_cast<BotAI*>(bot->GetAI()) : nullptr;
    if (!ai || ai->_attackCancelledVictim.IsEmpty())
        return nullptr;
    ObjectGuid const guid = ai->_attackCancelledVictim;
    ai->_attackCancelledVictim.Clear();
    if (getMSTimeDiff(ai->_attackCancelledMs, getMSTime()) > BOT_ATTACK_CANCEL_RETAKE_MS)
        return nullptr;
    Unit* const victim = ObjectAccessor::GetUnit(*bot, guid);
    if (!victim || !victim->IsAlive() || !bot->IsInCombatWith(victim) || !BotTurnMemo::MayAttack(bot, victim))
        return nullptr;
    // A spell whose purpose is to drop the attack (Vanish, Feign Death, a crowd control on the victim, an escape
    // while leaving or retreating) keeps it dropped: re-attacking would break the aura or the crowd control. A rogue that
    // is still in combat with its target after Vanish opens on it again; its swing waits for the opener (`StealthHoldsMelee`).
    bool const vanished = bot->GetClass() == CLASS_ROGUE && bot->HasStealthAura();
    if ((bot->HasStealthAura() && !vanished) || bot->HasInvisibilityAura() || bot->HasUnitFlag2(UNIT_FLAG2_FEIGN_DEATH)
        || victim->HasBreakableByDamageCrowdControlAura()
        || sBotQuestMgr->IsLeaving(bot) || sBotQuestMgr->IsRetreating(bot) || BotPassageOrders::HoldsBot(bot))
        return nullptr;
    // The cancelling spell is itself the escape when it grants stealth, invisibility or feign death (its aura may
    // land after the cancel, or be gone again by the retake).
    if (SpellInfo const* const cancelInfo = sSpellMgr->GetSpellInfo(ai->_attackCancelledSpell, bot->GetMap()->GetDifficultyID()))
        if (cancelInfo->HasAura(SPELL_AURA_MOD_STEALTH) || cancelInfo->HasAura(SPELL_AURA_MOD_INVISIBILITY)
            || cancelInfo->HasAura(SPELL_AURA_FEIGN_DEATH))
            return nullptr;
    melee = ai->_attackCancelledMelee && !(vanished && StealthHoldsMelee(bot, victim));
    spellId = ai->_attackCancelledSpell;
    return victim;
}

float BotAI::FaceHoldHeadingDeg(Unit const* target) const
{
    (void)target;
    Movement::MoveSpline const* const spline = me->movespline.get();
    if (!spline || spline->Finalized() || spline->onTransport || !spline->Initialized())
        return -1.0f;
    G3D::Vector3 const& dest = spline->FinalDestination();
    if (me->GetExactDist2d(dest.x, dest.y) < 0.2f)
        return -1.0f;
    // The spline's own direction at the bot's point (`ComputePosition`'s derivative), against the
    // bot's facing - which the hold keeps on the target bearing, re-set once per AI tick. That is the
    // player's movement key relative to the character: above 90 degrees is a backpedal.
    Movement::Location const loc = spline->ComputePosition();
    return AngleOffDeg(loc.orientation, me->GetOrientation());
}

bool BotAI::IssueFaceHoldStrafe(Unit* target)
{
    if (me->HasUnitState(UNIT_STATE_NOT_MOVE | UNIT_STATE_LOST_CONTROL) || me->GetVehicle() || me->IsInFlight())
        return false;

    Spell const* const spell = me->GetCurrentSpell(CURRENT_GENERIC_SPELL);
    int32 const leftMs = spell ? std::max(spell->GetTimer(), 0) : 0;
    // Run speed times the cast's remaining time plus `BOT_FACE_HOLD_ARC_PUSHBACK_MS`: a hit pushes
    // the cast back (Steady Shot held 2.2-2.7 s of its 1.7 s under a melee mob), and an arc that ends
    // first costs a second launch. The cast's end re-installs the chase over whatever is left.
    float const length = me->GetSpeed(MOVE_RUN) * float(leftMs + BOT_FACE_HOLD_ARC_PUSHBACK_MS) / 1000.0f;
    // The arc is centred on the target's current position, starts at the bot's angle around it and
    // its current distance, and turns inward by `BOT_FACE_HOLD_ARC_BIAS_DEG` (the radius shrinks along
    // the path, never below the hitboxes plus CONTACT_DISTANCE, nor below where it starts).
    // The arc starts where `MoveSplineInit::Launch` will start it: the position the running spline
    // computes now (it can be a few centimetres ahead of the unit's last update), else the unit's.
    // `MotionMaster::DirectAdd` only queues the arc's generator: it is initialised, and its spline
    // launched, in the next MotionMaster update - after the next spline update has carried the bot
    // further along the move it is on. From a closing chase that put the launch point a step nearer
    // the target than the arc's first point (a 108-degree first segment), and on a re-launch it can
    // pass that point. So the running move stops here, where the arc is planned from.
    if (me->movespline->Initialized() && !me->movespline->Finalized())
        me->StopMoving();
    Position start = me->GetPosition();
    if (me->movespline->Initialized() && !me->movespline->Finalized() && !me->movespline->onTransport)
    {
        Movement::Location const loc = me->movespline->ComputePosition();
        start.Relocate(loc.x, loc.y, loc.z);
    }
    float const r0 = target->GetExactDist2d(&start);
    if (length < BOT_FACE_HOLD_MIN_SEGMENT || r0 < BOT_FACE_HOLD_ARC_MIN_RADIUS)
        return false;
    float const floor = std::max(BOT_FACE_HOLD_ARC_MIN_RADIUS,
        std::min(r0, me->GetCombatReach() + target->GetCombatReach() + CONTACT_DISTANCE));
    float const theta0 = target->GetAbsoluteAngle(&start);
    float const cx = target->GetPositionX(), cy = target->GetPositionY();
    // Points 2-4 degrees apart around the target. A straight segment between two
    // points at one radius ends heading Δθ/2 outward, so each point's radius is the previous one's
    // times cos(Δθ) (less a hair): every segment then ends at or just under 90 degrees off the bearing
    // to the centre and starts Δθ/2 (1 degree) inward - the arc's whole inward bias. The radius never
    // drops below the hitboxes plus CONTACT_DISTANCE (nor below where it starts).
    // Δθ per point: 2 degrees, widened so a segment stays at least `BOT_FACE_HOLD_ARC_MIN_STEP` long
    // (`MoveSplineInitArgs::_checkPathLengths` refuses a path with a segment under 0.1 yd), at most
    // 4 degrees - so the inward bias Δθ/2 never exceeds 2 degrees.
    auto stepFor = [](float r) { return std::clamp(BOT_FACE_HOLD_ARC_MIN_STEP / std::max(r, 0.1f), BOT_FACE_HOLD_ARC_STEP_RAD, 2.0f * BOT_FACE_HOLD_ARC_STEP_RAD); };

    // The path for one side. The collision walk (`MovePositionToFirstCollision`: the vmap ray and the
    // ground under it) is probed once per `BOT_FACE_HOLD_ARC_PROBE_YD` of arc, from the last probed
    // point to the current one; the points between take their height from the two probes. The path is
    // clipped at the last good probe. Side +1 is the bot's left with the target in front: its angle
    // around the target falls (clockwise); side -1 turns it counter-clockwise.
    uint32 probes = 0;
    auto build = [&](int8 side, Movement::PointsArray& path) -> bool
    {
        path.clear();
        path.emplace_back(start.GetPositionX(), start.GetPositionY(), start.GetPositionZ());
        Position probed = start;                  // the last probed (good) point
        std::vector<G3D::Vector3> pending;        // planned points since it, z not yet known
        float sincePending = 0.0f;
        float theta = theta0, r = r0, walked = 0.0f;
        float px = start.GetPositionX(), py = start.GetPositionY();

        auto flush = [&]() -> bool
        {
            if (pending.empty())
                return true;
            G3D::Vector3 const& last = pending.back();
            float const chord = probed.GetExactDist2d(last.x, last.y);
            Position reached = probed;
            ++probes;
            me->MovePositionToFirstCollision(reached, chord, probed.GetAbsoluteAngle(last.x, last.y) - me->GetOrientation());
            if (reached.GetExactDist2d(last.x, last.y) > 0.1f * chord + 0.05f)
            {
                _faceHold.ArcClipped = true;
                pending.clear();
                return false;
            }
            float const z0 = probed.GetPositionZ(), z1 = reached.GetPositionZ();
            float along = 0.0f;
            float lx = probed.GetPositionX(), ly = probed.GetPositionY();
            for (G3D::Vector3 const& point : pending)
            {
                along += std::hypot(point.x - lx, point.y - ly);
                lx = point.x;
                ly = point.y;
                float const t = sincePending > 0.0f ? std::min(1.0f, along / sincePending) : 1.0f;
                path.emplace_back(point.x, point.y, z0 + (z1 - z0) * t);
            }
            probed.Relocate(last.x, last.y, z1);
            pending.clear();
            sincePending = 0.0f;
            return true;
        };

        while (walked < length && path.size() + pending.size() < BOT_FACE_HOLD_ARC_MAX_POINTS)
        {
            float const dTheta = stepFor(r);
            float const rNext = std::max(floor, r * std::cos(dTheta) * (1.0f - 0.0002f));
            theta -= float(side) * dTheta;
            float const x = cx + rNext * std::cos(theta), y = cy + rNext * std::sin(theta);
            float const segment = std::hypot(x - px, y - py);
            pending.emplace_back(x, y, probed.GetPositionZ());
            sincePending += segment;
            walked += segment;
            px = x;
            py = y;
            r = rNext;
            if (sincePending >= BOT_FACE_HOLD_ARC_PROBE_YD && !flush())
                break;
        }
        flush();
        // Not into an area about to strike.
        if (path.size() >= 2)
        {
            std::vector<std::pair<float, float>> way;
            way.reserve(path.size());
            for (G3D::Vector3 const& point : path)
                way.emplace_back(point.x, point.y);
            if (BotHazard::PathMeetsStrike(me, way))
            {
                _faceHold.StrikeNear = true;
                return false;
            }
        }
        // The arc ends before a closed door it would cross (the server has no collision with a door).
        if (path.size() >= 2 && BotDoorRows::CutBotMove(me, path, "face_hold_arc") == 2)
            return false;
        return path.size() >= 2;
    };

    Movement::PointsArray path;
    _faceHold.ArcClipped = false;
    int8 side = _faceHold.Side;
    if (side == 0)
    {
        // The party slot's side of the target first (`ResolveFollowSlot`'s angle re-centred on the
        // enemy, as `UpdateCombatPosture` uses it), else the side whose first step is clear, left first.
        side = 1;
        if (Group* const group = me->GetGroup())
        {
            Player* const leader = ObjectAccessor::FindConnectedPlayer(group->GetLeaderGUID());
            FollowSlot const slot = ResolveFollowSlot(me, leader && leader != me ? leader : nullptr);
            float d = Position::NormalizeOrientation(target->ToAbsoluteAngle(slot.Angle) - theta0);
            if (d > float(M_PI))
                d -= 2.0f * float(M_PI);
            side = d > 0.0f ? int8(-1) : int8(1);
        }
    }
    if (!build(side, path))
    {
        side = int8(-side);
        if (!build(side, path))
        {
            _faceHold.Probes += probes;
            _faceHold.MaxLaunchProbes = std::max(_faceHold.MaxLaunchProbes, probes);
            return false;
        }
    }

    _faceHold.Side = side;
    ++_faceHold.Segments;
    _faceHold.Probes += probes;
    _faceHold.MaxLaunchProbes = std::max(_faceHold.MaxLaunchProbes, probes);
    _faceHold.ArcCenterX = cx;
    _faceHold.ArcCenterY = cy;
    // One spline per arc, launched with the face-the-target flag so watching clients see the
    // bot strafe with its target in front (`MONSTER_MOVE_FACING_TARGET`, `MovementPackets.cpp`'s
    // `MovementSpline` writer); the server keeps the facing through `UNIT_STATE_FOCUSING`.
    ObjectGuid const targetGuid = target->GetGUID();
    Player* const bot = me;
    me->GetMotionMaster()->LaunchMoveSpline([path = std::move(path), targetGuid, bot](Movement::MoveSplineInit& init)
    {
        // Linear (no `SetSmooth`): a Catmull-Rom spline's first virtual point lies a full yard along
        // the bot's facing (`SplineBase::InitCatmullRom`), and against points this close it loops the
        // first segments outward; the dense straight segments above already bound the heading.
        init.MovebyPath(path);
        // Full-precision points: the packed path is quantised to 0.25 yd, coarser than the arc's step.
        init.SetUncompressed();
        init.SetWalk(false);
        if (Unit* const facing = ObjectAccessor::GetUnit(*bot, targetGuid))
            init.SetFacing(facing);
    }, BOT_FACE_HOLD_STRAFE_POINT, MOTION_PRIORITY_NORMAL, POINT_MOTION_TYPE);
    return true;
}

bool BotAI::FaceHoldChaseAway(Unit const* target, float margin) const
{
    MotionMaster* const motion = me->GetMotionMaster();
    if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != CHASE_MOTION_TYPE)
        return false;
    ChaseMovementGenerator const* const chase = dynamic_cast<ChaseMovementGenerator const*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE));
    if (!chase || chase->GetTarget() != target)
        return false;
    // `ChaseMovementGenerator::Update`'s floor: the range's minimum plus both hitboxes, or
    // CONTACT_DISTANCE for the bare chase. In the core's measure (`PositionOkay`'s `IsInDist`, the 3D
    // centre distance): a target on a ledge over the bot is outside the floor however close in 2D.
    Optional<ChaseRange> const& chaseRange = chase->GetRange();
    float const floor = chaseRange ? chaseRange->MinRange + me->GetCombatReach() + target->GetCombatReach()
        : CONTACT_DISTANCE;
    return me->GetExactDist(target) < floor + margin;
}

void BotAI::NoteActiveChaseSplit(Unit const* target, char const* where)
{
    MotionMaster* const motion = me->GetMotionMaster();
    if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != CHASE_MOTION_TYPE)
        return;
    ChaseMovementGenerator const* const chase = dynamic_cast<ChaseMovementGenerator const*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE));
    if (!chase || chase->GetTarget() != target)
        return;
    Optional<ChaseRange> const& chaseRange = chase->GetRange();
    float const floor = chaseRange ? chaseRange->MinRange + me->GetCombatReach() + target->GetCombatReach()
        : CONTACT_DISTANCE;
    NoteChaseFloorSplit(target, floor, 0.5f, where);
}

void BotAI::NoteChaseFloorSplit(Unit const* target, float floor, float margin, char const* where)
{
    if (!target || _faceHold.SplitLogged)
        return;
    float const d2 = me->GetExactDist2d(target);
    float const d3 = me->GetExactDist(target);
    if ((d2 < floor + margin) == (d3 < floor + margin))
        return;
    _faceHold.SplitLogged = true;
    BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "chase_floor_split").Str("where", where)
        .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Real("d2", d2).Real("d3", d3)
        .Real("dz", me->GetPositionZ() - target->GetPositionZ()).Real("chase_floor", floor).Real("margin", margin)
        .Bool("held", d3 < floor + margin).Emit();
}

void BotAI::SaveFaceHoldChase()
{
    MotionMaster* const motion = me->GetMotionMaster();
    if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != CHASE_MOTION_TYPE)
        return;
    ChaseMovementGenerator const* const chase = dynamic_cast<ChaseMovementGenerator const*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE));
    if (!chase || !chase->GetTarget())
        return;
    _faceHold.RestoreTarget = chase->GetTarget()->GetGUID();
    _faceHold.RestoreHasRange = bool(chase->GetRange());
    if (Optional<ChaseRange> const& range = chase->GetRange())
    {
        _faceHold.RestoreMin = range->MinRange;
        _faceHold.RestoreMinTol = range->MinTolerance;
        _faceHold.RestoreMaxTol = range->MaxTolerance;
        _faceHold.RestoreMax = range->MaxRange;
    }
    _faceHold.RestoreHasAngle = bool(chase->GetAngle());
    if (Optional<ChaseAngle> const& angle = chase->GetAngle())
    {
        _faceHold.RestoreAngle = angle->RelativeAngle;
        _faceHold.RestoreAngleTol = angle->Tolerance;
    }
}

void BotAI::BeginFaceHoldStrafe(Unit* target, char const* why)
{
    // The walk out of a hazard goes on: neither a strafe nor a stop takes its place. At its end the bot stays there until the hazard is over: an arc round
    // the target leads back in.
    if (_hazardAvoidActive || IsHazardEscaping())
    {
        if (!_faceHold.EscapeKept)
            BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "escape_kept").Str("target", target->GetName())
                .UInt("entry", target->GetEntry()).UInt("spell", _faceHold.SpellId).Str("replaced", why).Emit();
        _faceHold.EscapeKept = true;
        return;
    }
    // So does the walk to a shelter from an instance hazard, and the stay in it: a strafe leads out of a shelter a few yards wide.
    if (BotShelterOrders::HoldsMember(me))
    {
        if (!_faceHold.EscapeKept)
            BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "shelter_kept").Str("target", target->GetName())
                .UInt("entry", target->GetEntry()).UInt("spell", _faceHold.SpellId).Str("replaced", why).Emit();
        _faceHold.EscapeKept = true;
        return;
    }
    MotionMaster* const motion = me->GetMotionMaster();
    // The hold's measures - d3 the core chase's (IsInDist), d2 the horizontal one, and the floor of the chase
    // on this target before the strafe replaces it (its range's minimum plus both hitboxes; both hitboxes when no chase
    // holds a range).
    float chaseFloor = me->GetCombatReach() + target->GetCombatReach();
    if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
        if (ChaseMovementGenerator const* const chase = dynamic_cast<ChaseMovementGenerator const*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE)))
            if (chase->GetTarget() == target)
            {
                Optional<ChaseRange> const& chaseRange = chase->GetRange();
                chaseFloor = chaseRange ? chaseRange->MinRange + me->GetCombatReach() + target->GetCombatReach() : CONTACT_DISTANCE;
            }
    if (_faceHold.RestoreTarget.IsEmpty())
        SaveFaceHoldChase();
    // A cast-time spell with the Movement interrupt flag that the bot cannot cast while moving is cancelled by
    // the strafe (`Spell::CheckMovement`, `Unit::CanCastSpellWhileMoving`): the bot stands for it.
    SpellInfo const* const holdSpell = sSpellMgr->GetSpellInfo(_faceHold.SpellId, me->GetMap()->GetDifficultyID());
    bool const movingCast = !holdSpell || me->CanCastSpellWhileMoving(holdSpell)
        || !holdSpell->InterruptFlags.HasFlag(SpellInterruptFlags::Movement);
    _faceHold.MovingCast = movingCast;
    if (movingCast && IssueFaceHoldStrafe(target))
        _faceHold.Strafe = true;
    else
    {
        // Neither side is clear, or the spell cannot be cast while moving: stand and cast.
        _faceHold.StandStill = true;
        motion->Clear(MOTION_PRIORITY_NORMAL);
        me->StopMoving();
    }

    BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "strafe_for_cast").Str("target", target->GetName())
        .UInt("entry", target->GetEntry()).UInt("spell", _faceHold.SpellId).Str("replaced", why)
        .Str("side", _faceHold.Side > 0 ? "left" : (_faceHold.Side < 0 ? "right" : "none"))
        .Bool("stand_still", _faceHold.StandStill).Bool("moving_cast", movingCast).Real("distance", me->GetDistance(target))
        .Real("d2", me->GetExactDist2d(target)).Real("d3", me->GetExactDist(target)).Real("dz", me->GetPositionZ() - target->GetPositionZ())
        .Real("chase_floor", chaseFloor).Bool("strike_near", _faceHold.StrikeNear).Emit();
}

void BotAI::StartFaceHold(Spell const* spell, Unit* target)
{
    _faceHold = FaceHold();
    _faceHold.Active = true;
    _faceHold.CastId = spell->m_castId;
    _faceHold.SpellId = spell->GetSpellInfo()->Id;
    _faceHold.Target = target->GetGUID();
    _faceHold.StartMs = getMSTime();
    _faceHold.CastMs = spell->GetCastTime();
    _faceHold.StartDistance = me->GetDistance(target);
    _faceHold.BotStartX = me->GetPositionX();
    _faceHold.BotStartY = me->GetPositionY();
    _faceHold.TargetStartX = target->GetPositionX();
    _faceHold.TargetStartY = target->GetPositionY();
    _faceHold.LastX = me->GetPositionX();
    _faceHold.LastY = me->GetPositionY();
    if (SpellInfo const* const castInfo = spell->GetSpellInfo())
        _faceHold.MovingCast = me->CanCastSpellWhileMoving(castInfo) || !castInfo->InterruptFlags.HasFlag(SpellInterruptFlags::Movement);

    // The heading of the move under way, against the bearing to the target (not yet the facing).
    float headingDeg = -1.0f;
    {
        Movement::MoveSpline const* const spline = me->movespline.get();
        if (spline && spline->Initialized() && !spline->Finalized() && !spline->onTransport)
        {
            G3D::Vector3 const& dest = spline->FinalDestination();
            if (me->GetExactDist2d(dest.x, dest.y) >= 0.2f)
                headingDeg = AngleOffDeg(spline->ComputePosition().orientation, me->GetAbsoluteAngle(target));
        }
    }
    bool const wasMoving = headingDeg >= 0.0f;

    me->AddUnitState(UNIT_STATE_FOCUSING);
    me->SetOrientation(me->GetAbsoluteAngle(target));

    // An away move: the spline under way heads more than 90 degrees off the target, or the active
    // chase holds a band the target stands inside (it re-paths away on its next update -
    // `ChaseMovementGenerator::Update`'s minRange test, hitboxes included).
    NoteActiveChaseSplit(target, "cast_start");
    bool const chaseAway = FaceHoldChaseAway(target, 0.5f);
    bool const splineAway = headingDeg > 90.0f;
    char const* why = splineAway ? "away_spline" : (chaseAway ? "chase_band" : "none");

    if (splineAway || chaseAway)
    {
        SaveFaceHoldChase();
        BeginFaceHoldStrafe(target, why);
    }

    // `moving` = the bot moves during the held cast: it was moving at cast start, or the hold set it
    // strafing.
    bool const moving = wasMoving || _faceHold.Strafe;
    char const* const side = _faceHold.Side > 0 ? "left" : (_faceHold.Side < 0 ? "right" : "none");
    TC_LOG_INFO("bots", "Bot '{}' face_hold: spell {} target '{}' distance {:.1f} moving {} was_moving {} strafe {} side {} heading_deg {:.0f} replaced {} cast_ms {}",
        me->GetName(), _faceHold.SpellId, target->GetName(), _faceHold.StartDistance, moving ? 1 : 0, wasMoving ? 1 : 0,
        _faceHold.Strafe ? 1 : 0, side, headingDeg, why, _faceHold.CastMs);
    BotEvent("Combat", "rotation", "cast").Bot(me).Str("what", "face_hold").UInt("spell", _faceHold.SpellId).Str("target", target->GetName())
        .Real("distance", _faceHold.StartDistance).Bool("moving", moving).Bool("was_moving", wasMoving).Bool("strafe", _faceHold.Strafe)
        .Bool("moving_cast", _faceHold.MovingCast).Bool("stand_still", _faceHold.StandStill).Str("side", side).Real("heading_deg", headingDeg).Str("replaced", why).Int("cast_ms", _faceHold.CastMs).Emit();
}

bool BotAI::SampleFaceHoldApproach()
{
    float const dx = me->GetPositionX() - _faceHold.LastX;
    float const dy = me->GetPositionY() - _faceHold.LastY;
    // A teleport is not a step: a run at most covers a yard between two AI ticks.
    bool const jumped = dx * dx + dy * dy >= 4.0f;
    if (!jumped)
        _faceHold.SelfApproachYd += dx * std::cos(me->GetOrientation()) + dy * std::sin(me->GetOrientation());
    _faceHold.LastX = me->GetPositionX();
    _faceHold.LastY = me->GetPositionY();
    return jumped;
}

void BotAI::ReleaseFaceHold(char const* outcome)
{
    if (!_faceHold.Active)
        return;
    if (me->IsInWorld())
        SampleFaceHoldApproach();
    _faceHold.Active = false;
    me->ClearUnitState(UNIT_STATE_FOCUSING);

    Unit* const target = me->IsInWorld() ? ObjectAccessor::GetUnit(*me, _faceHold.Target) : nullptr;
    float const endDistance = target ? me->GetDistance(target) : -1.0f;
    // The bot's own move, measured against where the target stood at cast start: how far it walked
    // and how much of that took it toward (negative) or away from (positive) that spot - a strafe
    // stays near 0 whatever the mob does after it.
    float const movedYd = me->GetExactDist2d(_faceHold.BotStartX, _faceHold.BotStartY);
    float const radialYd = me->GetExactDist2d(_faceHold.TargetStartX, _faceHold.TargetStartY)
        - Position(_faceHold.BotStartX, _faceHold.BotStartY).GetExactDist2d(_faceHold.TargetStartX, _faceHold.TargetStartY);
    TC_LOG_INFO("bots", "Bot '{}' face_hold_end: spell {} target '{}' outcome {} distance_start {:.1f} distance_end {:.1f} moved_yd {:.1f} radial_yd {:.1f} self_approach_yd {:.1f} strafe {} segments {} max_heading_deg {:.1f} max_centre_heading_deg {:.1f} jumped {} probes {} probes_max_launch {} held_ms {}",
        me->GetName(), _faceHold.SpellId, target ? target->GetName() : std::string("?"), outcome, _faceHold.StartDistance, endDistance,
        movedYd, radialYd, _faceHold.SelfApproachYd, _faceHold.Strafe ? 1 : 0, _faceHold.Segments, _faceHold.MaxHeadingDeg, _faceHold.MaxCentreHeadingDeg, _faceHold.Jumped ? 1 : 0, _faceHold.Probes, _faceHold.MaxLaunchProbes, getMSTimeDiff(_faceHold.StartMs, getMSTime()));
    BotEvent("Combat", "rotation", "cast").Bot(me).Str("what", "face_hold_end").UInt("spell", _faceHold.SpellId)
        .Str("outcome", outcome).Real("distance_start", _faceHold.StartDistance).Real("distance_end", endDistance)
        .Real("moved_yd", movedYd).Real("radial_yd", radialYd).Real("self_approach_yd", _faceHold.SelfApproachYd)
        .Bool("strafe", _faceHold.Strafe).UInt("segments", _faceHold.Segments).Real("max_heading_deg", _faceHold.MaxHeadingDeg).Real("max_centre_heading_deg", _faceHold.MaxCentreHeadingDeg)
        .Bool("jumped", _faceHold.Jumped).UInt("probes", _faceHold.Probes).UInt("probes_max_launch", _faceHold.MaxLaunchProbes).Emit();

    // The back-off the strafe replaced resumes now: the next cast (often started on the very next
    // AI tick) must find the chase - and its band - back, not the strafe's point move.
    // A cancel runs inside `InterruptNonMeleeSpells` - from a logout's `CleanupBeforeRemoveFromMap`
    // or a teleport among others - where a new movement generator has no business: that restore
    // waits for the next AI tick. The cast-end paths (`_cast`, `finish`) run in the bot's own spell
    // update and restore now, so a cast started on the very next tick finds the band back.
    if ((_faceHold.Strafe || _faceHold.StandStill) && !_faceHold.RestoreTarget.IsEmpty())
    {
        if (!strcmp(outcome, "landed") || !strcmp(outcome, "refused"))
            RestoreFaceHoldChase();
        else
            _faceHold.RestorePending = true;
    }
}

void BotAI::RestoreFaceHoldChase()
{
    if (!me->IsInWorld() || !me->IsAlive() || me->IsBeingTeleported())
        return;
    Unit* const target = ObjectAccessor::GetUnit(*me, _faceHold.RestoreTarget);
    if (!target || !target->IsInWorld() || !target->IsAlive() || target->GetMap() != me->GetMap() || !BotTurnMemo::MayAttack(me, target)
        || me->GetDistance(target) > 40.0f)
        return;
    MotionMaster* const motion = me->GetMotionMaster();
    MovementGeneratorType const type = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    if (type != POINT_MOTION_TYPE && type != IDLE_MOTION_TYPE)
        return;
    Optional<ChaseRange> range;
    if (_faceHold.RestoreHasRange)
        range.emplace(_faceHold.RestoreMin, _faceHold.RestoreMinTol, _faceHold.RestoreMaxTol, _faceHold.RestoreMax);
    Optional<ChaseAngle> angle;
    if (_faceHold.RestoreHasAngle)
        angle.emplace(_faceHold.RestoreAngle, _faceHold.RestoreAngleTol);
    if (!MayMove(MoveOwner::FaceHold, "RestoreFaceHoldChase"))
        return;
    if (!range && HoldsChaseAtGround(target, 0.0f, "RestoreFaceHoldChase"))
        return;
    NoteMover("RestoreFaceHoldChase");
    if (!BotSteer::SteerBeyondHorizon(me, target, "chase"))
        motion->MoveChase(target, range, angle);
    _nextBandRetryMs = 0;
}

void BotAI::UpdateFaceHold()
{
    if (_faceHold.Active)
    {
        Spell const* const current = me->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        Unit* const target = me->IsInWorld() ? ObjectAccessor::GetUnit(*me, _faceHold.Target) : nullptr;
        if (!me->IsInWorld() || !me->IsAlive() || !target || !current || current->m_castId != _faceHold.CastId
            || current->getState() != SPELL_STATE_PREPARING)
        {
            // The target despawned or left the map mid-cast (a summon gone at its hp floor): the
            // hold has nothing to face. Anything else is a cast the core ended without a hook call.
            ReleaseFaceHold(me->IsInWorld() && me->IsAlive() && !target && current && current->m_castId == _faceHold.CastId
                ? "target_gone" : "stale");
        }
        else
        {
            // A chase on the target that the target has walked inside the floor of (it was closing
            // in at cast start) re-paths away on its next update: the strafe takes over first. The
            // chase generator itself stops a focusing player rather than back it off.
            if (!_faceHold.Strafe && !_faceHold.StandStill)
                NoteActiveChaseSplit(target, "mid_cast");
            if (!_faceHold.Strafe && !_faceHold.StandStill && FaceHoldChaseAway(target, 0.5f))
                BeginFaceHoldStrafe(target, "chase_band_mid_cast");

            // A teleport mid-cast (a near one is applied after the bot's update, `IsBeingTeleported`)
            // moves the bot off its arc: no arc is launched from the old position, and the move
            // sampled across the jump is not the arc's.
            // A jump - a teleport - ends the strafe for the rest of the cast: the bot stands where it
            // landed (the cast's end still restores the chase). No arc is launched from the landing.
            bool const jumped = me->IsBeingTeleported() || SampleFaceHoldApproach();
            if (jumped)
            {
                _faceHold.Jumped = true;
                // Once the teleport is applied the bot carries the destination's orientation, and
                // the sample above has moved LastX/LastY to the landing spot, so the cast-end check's
                // own jump test would not see it: re-face here. While the teleport is still pending,
                // LastX/LastY are untouched and `NoteFacingCastCheck` covers it.
                if (!me->IsBeingTeleported())
                    me->SetOrientation(me->GetAbsoluteAngle(target));
                if (_faceHold.Strafe || !_faceHold.StandStill)
                {
                    bool const wasStrafing = _faceHold.Strafe;
                    _faceHold.Strafe = false;
                    _faceHold.StandStill = true;
                    if (wasStrafing && !me->IsBeingTeleported())
                    {
                        me->GetMotionMaster()->Clear(MOTION_PRIORITY_NORMAL);
                        me->StopMoving();
                    }
                }
                return;
            }
            // The movement the last update ran, against the facing the last tick set.
            float const heading = jumped ? -1.0f : FaceHoldHeadingDeg(target);
            if (heading > _faceHold.MaxHeadingDeg)
                _faceHold.MaxHeadingDeg = heading;
            // On the strafe's arc the backward test reads the arc's own geometry: the spline against
            // the bearing to the arc's centre (the target's position at launch, re-centred once the
            // target drifts a yard off it), where a straight segment of the circle ends at most half a
            // step (2 degrees) outward once the radius is at its hitbox floor. Any other move reads
            // against the facing, at 90 degrees.
            float centreHeading = -1.0f;
            if (_faceHold.Strafe && heading >= 0.0f
                && me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
                centreHeading = AngleOffDeg(me->movespline->ComputePosition().orientation,
                    me->GetAbsoluteAngle(_faceHold.ArcCenterX, _faceHold.ArcCenterY));
            if (centreHeading > _faceHold.MaxCentreHeadingDeg)
                _faceHold.MaxCentreHeadingDeg = centreHeading;
            bool const backward = centreHeading >= 0.0f ? centreHeading > BOT_FACE_HOLD_ARC_BACKWARD_DEG
                : heading > BOT_FACE_HOLD_BACKWARD_DEG;
            if (backward && !_faceHold.WarnedBackward)
            {
                _faceHold.WarnedBackward = true;
                MovementGeneratorType const type = me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
                // The same spline direction against the bearing to the arc's centre (where the target
                // stood when the arc was launched) and the target's drift off that centre.
                TC_LOG_WARN("bots", "Bot '{}' face_hold backward_move: spell {} target '{}' heading_deg {:.0f} centre_heading_deg {:.0f} target_drift_yd {:.2f} centre_r {:.2f} distance {:.1f} motion {} strafe {}",
                    me->GetName(), _faceHold.SpellId, target->GetName(), heading, centreHeading,
                    target->GetExactDist2d(_faceHold.ArcCenterX, _faceHold.ArcCenterY), me->GetExactDist2d(_faceHold.ArcCenterX, _faceHold.ArcCenterY),
                    me->GetDistance(target), uint32(type), _faceHold.Strafe ? 1 : 0);
                BotEvent("Combat", "rotation", "cast").Bot(me).Str("what", "face_hold_backward_move").UInt("spell", _faceHold.SpellId)
                    .Str("target", target->GetName()).Real("heading_deg", heading).Real("distance", me->GetDistance(target))
                    .UInt("motion", uint32(type)).Bool("strafe", _faceHold.Strafe).Emit();
            }

            me->SetOrientation(me->GetAbsoluteAngle(target));

            // Re-launch the arc only when the target has moved more than a yard off its centre, or
            // the arc ended (it ran out, or a collision clipped it) or was replaced before the cast.
            if (_faceHold.Strafe)
            {
                bool const ended = me->movespline->Finalized()
                    || me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE;
                bool const recentre = target->GetExactDist2d(_faceHold.ArcCenterX, _faceHold.ArcCenterY) > BOT_FACE_HOLD_ARC_RECENTRE;
                // Not in the cast's last quarter second: its end re-installs the chase anyway.
                bool const castLeft = current->GetTimer() > 250;
                // At most `BOT_FACE_HOLD_ARC_MAX_LAUNCHES` arcs a cast: a target that keeps moving off
                // the centre (one evading home at its hp floor) leaves the bot standing for the rest.
                if ((ended || recentre) && castLeft
                    && (_faceHold.Segments >= BOT_FACE_HOLD_ARC_MAX_LAUNCHES || !IssueFaceHoldStrafe(target)))
                {
                    _faceHold.Strafe = false;
                    _faceHold.StandStill = true;
                    me->GetMotionMaster()->Clear(MOTION_PRIORITY_NORMAL);
                    me->StopMoving();
                }
            }
            else if (heading > 90.0f && !_faceHold.StandStill)
            {
                // Something walked the bot away mid-cast: the same replacement as at cast start - a strafe
                // for a spell castable while moving, a stop for any other.
                BeginFaceHoldStrafe(target, "away_mid_cast");
            }
            return;
        }
    }

    if (_faceHold.RestorePending && !_faceHold.Active)
    {
        _faceHold.RestorePending = false;
        RestoreFaceHoldChase();
    }
}

BotCastSiteScope::BotCastSiteScope(BotCastSite site) : _prev(tlCastSite) { tlCastSite = site; }
BotCastSiteScope::~BotCastSiteScope() { tlCastSite = _prev; }
BotCastSite BotCastSiteScope::Current() { return tlCastSite; }

void BotAI::NoteCastPrepared(Spell const* spell)
{
    WakeForCast(spell);
    BotAI* const ai = BotAIOfCaster(spell);
    if (!ai)
        return;
    if (spell->GetSpellInfo()->StartRecoveryTime)
        ai->_turnGcdSpell = spell->GetSpellInfo()->Id;
    BotCastSite const site = BotCastSiteScope::Current();
    // A client stands (CMSG_STAND_STATE_CHANGE) before it casts from a seat; a bot has no client, so
    // stand here, ahead of cast(), so the Standing-interrupt food aura ends and procs (not while sitting) fire.
    // A cast the bot did not pick itself (a script's cast from an aura of its own, such as Acid Rain from a Healing Rain
    // pulse) does not stand it out of combat while it eats a dish before the dish's Well Fed tick.
    bool const keepsSeat = site == BotCastSite::Other && !ai->me->IsInCombat() && BotConsumables::EatingBeforeTick(ai->me);
    if (!spell->IsTriggered() && !spell->GetSpellInfo()->HasAttribute(SPELL_ATTR0_ALLOW_WHILE_SITTING) && !ai->me->IsStandState()
        && !keepsSeat)
    {
        uint32 const before = uint32(ai->me->GetStandState());
        ai->me->SetStandState(UNIT_STAND_STATE_STAND);
        BotEvent("Combat", "rotation", "stand").Bot(ai->me).UInt("spell", spell->GetSpellInfo()->Id)
            .UInt("stand_before", before).Str("site", BotCastSiteName(site)).Emit();
    }
    if (spell->GetCurrentContainer() == CURRENT_AUTOREPEAT_SPELL || spell->IsAutoRepeat())
    {
        // The repeats `Unit::_UpdateAutoRepeatSpell` prepares run outside any scope: keep the starter's.
        if (site != BotCastSite::Other)
            ai->_autoRepeatSite = site;
    }
    else
    {
        ai->_castSiteCastId = spell->m_castId;
        ai->_castSite = site;
    }
    if (!spell->IsTriggered())
        ai->NoteWalkCast(spell->GetSpellInfo()->Id);
    if (ai->_groupOrderSpell && spell->GetSpellInfo()->Id == ai->_groupOrderSpell && !spell->IsTriggered())
        ai->_groupOrderCastId = spell->m_castId;
    if (spell->GetCastTime() > 0)
        NoteFacingCastStart(spell);
}

void BotAI::SetGroupCooldownOrder(uint32 spellId)
{
    if (_groupOrderSpell == spellId)
        return;
    _groupOrderSpell = spellId;
    _groupOrderCastId.Clear();
}

bool BotAI::ChannelsGroupCooldown() const
{
    Spell const* const channel = me->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
    return _groupOrderSpell && channel && channel->GetSpellInfo()->Id == _groupOrderSpell;
}

bool BotAI::StandsForGroupCooldown() const
{
    SpellInfo const* const info = _groupOrderSpell ? sSpellMgr->GetSpellInfo(_groupOrderSpell, me->GetMap()->GetDifficultyID()) : nullptr;
    if (info && !info->IsMoveAllowedChannel() && ChannelsGroupCooldown())
        return true;
    return info && !me->GetSpellHistory()->HasCooldown(info) && (info->IsChanneled() ? !info->IsMoveAllowedChannel() : info->CalcCastTime() > 0);
}

void BotAI::NoteGroupCooldownHit(WorldObject const* caster, ObjectGuid castId, ObjectGuid originalCastId, uint32 spellId, Unit const* target)
{
    if (!caster || !target || caster->GetTypeId() != TYPEID_PLAYER)
        return;
    Player* const bot = const_cast<Player*>(caster->ToPlayer());
    if (!bot->GetSession() || !bot->GetSession()->IsBotSession())
        return;
    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    if (!ai || !ai->_groupOrderSpell)
        return;
    bool const ours = BotDefensiveAura::Answers(ai->_groupOrderSpell, spellId)
        || (!ai->_groupOrderCastId.IsEmpty() && (castId == ai->_groupOrderCastId || originalCastId == ai->_groupOrderCastId));
    if (ours)
        sBotRotationMgr->NoteGroupCooldownOutcome(bot, target);
}

void BotAI::NoteExternalHit(WorldObject const* caster, uint32 spellId, Unit const* target)
{
    if (!caster || !target || caster->GetTypeId() != TYPEID_PLAYER)
        return;
    Player* const bot = const_cast<Player*>(caster->ToPlayer());
    if (!bot->GetSession() || !bot->GetSession()->IsBotSession())
        return;
    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    if (!ai || !ai->_externalOrderSpell || !BotDefensiveAura::Answers(ai->_externalOrderSpell, spellId))
        return;
    sBotRotationMgr->NoteExternalOutcome(bot, ai->_externalOrderSpell, target);
}

void BotAI::FaceBeforeCast(Spell const* spell)
{
    BotAI* const ai = BotAIOfCaster(spell);
    if (!ai)
        return;
    if (ai->FaceConePack(spell))
        return;
    if (!(spell->GetSpellInfo()->FacingCasterFlags & SPELL_FACING_FLAG_INFRONT))
        return;
    Player* const bot = ai->me;
    Unit* const target = spell->m_targets.GetUnitTarget();
    if (!target || target == bot || bot->HasUnitState(UNIT_STATE_LOST_CONTROL) || bot->HasInArc(float(M_PI), target))
        return;
    bot->SetOrientation(bot->GetAbsoluteAngle(target));
}

void BotAI::NoteFacingRefusal(Spell const* spell, uint32 result, char const* phase)
{
    if (result != SPELL_FAILED_UNIT_NOT_INFRONT && result != SPELL_FAILED_NOT_INFRONT)
        return;
    BotAI* const ai = BotAIOfCaster(spell);
    if (!ai)
        return;
    Player* const bot = ai->me;
    BotCastSite site = BotCastSiteScope::Current();
    if (!strcmp(phase, "autorepeat") || (site == BotCastSite::Other && spell->IsAutoRepeat()))
        site = ai->_autoRepeatSite;
    else if (!strcmp(phase, "end"))
        site = ai->_castSiteCastId == spell->m_castId ? ai->_castSite : BotCastSite::Other;
    Unit* const target = spell->m_targets.GetUnitTarget();
    float const angleDeg = target && target != bot ? AngleOffDeg(bot->GetAbsoluteAngle(target), bot->GetOrientation()) : -1.0f;
    bool const moving = bot->isMoving() || !bot->movespline->Finalized();
    uint32 const motion = uint32(bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE));
    char const* const resultName = result == SPELL_FAILED_UNIT_NOT_INFRONT ? "UNIT_NOT_INFRONT" : "NOT_INFRONT";
    // Crowd control (stunned, feared, confused, charmed, a jump or charge carrying the bot) takes the
    // facing out of the bot's hands: its own outcome, never counted with the controller's.
    bool const cc = bot->HasUnitState(UNIT_STATE_LOST_CONTROL);
    TC_LOG_INFO("bots", "Bot '{}' facing_refused: outcome {} cc {} spell {} result {} phase {} site {} target '{}' entry {} angle_deg {:.0f} distance {:.1f} moving {} motion {} focusing {} face_hold {} controller {} side_facing {} class {} spec {} unit_state 0x{:X}",
        bot->GetName(), cc ? "crowd_control" : "refused", cc ? 1 : 0, spell->GetSpellInfo()->Id, resultName, phase, BotCastSiteName(site), target ? target->GetName() : std::string("-"),
        target ? target->GetEntry() : 0, angleDeg, target ? bot->GetDistance(target) : -1.0f, moving ? 1 : 0, motion,
        bot->HasUnitState(UNIT_STATE_FOCUSING) ? 1 : 0, ai->_faceHold.Active ? 1 : 0, ai->_combatFacing.Engaged ? 1 : 0, ai->_sideFacing.Active ? 1 : 0,
        uint32(bot->GetClass()), uint32(bot->GetPrimarySpecialization()), UnitStateMask(bot));
    BotEvent("Combat", "facing", "cast_refused").Bot(bot).UInt("spell", spell->GetSpellInfo()->Id).Str("result", resultName)
        .Str("outcome", cc ? "crowd_control" : "refused").Bool("cc", cc).UInt("unit_state", UnitStateMask(bot))
        .Str("phase", phase).Str("site", BotCastSiteName(site)).Str("target", target ? target->GetName() : std::string("-"))
        .UInt("entry", target ? target->GetEntry() : 0).Real("angle_deg", angleDeg).Bool("moving", moving).UInt("motion", motion)
        .Bool("controller", ai->_combatFacing.Engaged).UInt("spec", uint32(bot->GetPrimarySpecialization())).Emit();
}

void BotAI::FaceForAction(Player* bot, WorldObject const* target)
{
    if (!bot || !target || target == bot)
        return;
    if (bot->HasUnitState(UNIT_STATE_LOST_CONTROL | UNIT_STATE_ROTATING))
        return;
    if (BotAI* const ai = BotAIOfPlayerUnit(bot))
    {
        // Held cast keeps its own target in front; nothing else turns the bot off it.
        if (ai->_faceHold.Active && ai->_faceHold.Target != target->GetGUID())
            return;
        float orientation = 0.0f;
        if (!ai->CleaveFacing(target, orientation) && !ai->TankPackFacing(target, orientation))
            orientation = bot->GetAbsoluteAngle(target);
        bot->SetOrientation(orientation);
        return;
    }
    bot->SetInFront(target);
}

std::vector<BotPackFacing::Shape> BotAI::PackShapes() const
{
    std::vector<BotPackFacing::Shape> shapes;
    uint32 const now = getMSTime();
    float total = 0.0f;
    for (PackShape const& known : _packShapes)
        if (getMSTimeDiff(known.SeenMs, now) <= PACK_SHAPE_MS)
        {
            shapes.push_back(known.Shape);
            total += known.Shape.Weight;
        }
    if (total > 0.0f)
        for (BotPackFacing::Shape& shape : shapes)
            shape.Weight /= total;
    return shapes;
}

namespace
{
    /// The living units in combat within a range of a bot. Who of them is its enemy is asked of those near enough to count (`IsPackEnemy`).
    class FightingUnitInRangeCheck
    {
    public:
        FightingUnitInRangeCheck(Player const* bot, float range) : _bot(bot), _range(range) { }
        bool operator()(Unit const* unit) const { return unit->IsAlive() && unit->IsInCombat() && _bot->IsWithinDist(unit, _range); }

    private:
        Player const* _bot;
        float _range;
    };

    /// Whether \a bot may attack \a unit. `IsValidAttackTarget` refuses a player's friends itself; the party and its pets are told apart
    /// by that alone, before their visibility is asked.
    bool IsPackEnemy(Player const* bot, Unit const* unit)
    {
        return !(unit->HasUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED) && bot->IsFriendlyTo(unit)) && BotTurnMemo::MayAttack(bot, unit);
    }

    class LivingUnitInRangeCheck
    {
    public:
        LivingUnitInRangeCheck(Player const* bot, float range) : _bot(bot), _range(range) { }
        bool operator()(Unit const* unit) const { return unit->IsAlive() && _bot->IsWithinDist(unit, _range); }

    private:
        Player const* _bot;
        float _range;
    };

    /// The living units round the bot whose turn it is, and which of them it may attack. A turn asks for its pack two or three times from
    /// one place, and the other units of the map do not move within it; who fights and whom it attacks is read at every question.
    /// Dropped with the tick, before a unit that left the map is freed.
    struct PackRound
    {
        struct Near { Unit* Who = nullptr; int8 Enemy = -1; };      // -1: not asked

        ObjectGuid Bot;
        Map const* Where = nullptr;
        int64 TickMs = 0;
        Position From;
        float Range = 0.0f;
        std::vector<Near> Units;
    };

    PackRound& PackRoundOf(Player* bot, float range)
    {
        thread_local PackRound round;
        int64 const now = GameTime::GetGameTimeMS();
        if (round.Bot == bot->GetGUID() && round.Where == bot->GetMap() && round.TickMs == now && round.Range == range
            && round.From.GetPositionX() == bot->GetPositionX() && round.From.GetPositionY() == bot->GetPositionY() && round.From.GetPositionZ() == bot->GetPositionZ())
            return round;
        round.Bot = bot->GetGUID();
        round.Where = bot->GetMap();
        round.TickMs = now;
        round.From = bot->GetPosition();
        round.Range = range;
        round.Units.clear();
        std::vector<Unit*> units;
        LivingUnitInRangeCheck check(bot, range);
        Trinity::UnitListSearcher searcher(bot, units, check);
        Cell::VisitAllObjects(bot, searcher, range);
        for (Unit* unit : units)
            round.Units.push_back({ unit });
        return round;
    }
}

bool BotAI::TankPackFacing(WorldObject const* target, float& orientation) const
{
    // The melee swing's arc (Unit::GetAttackSwingError: 120 degrees) bounds the turn for a target in melee reach; a target
    // outside it is met only by spells, whose front arc is 180 degrees (Spell::CheckCast, HasInArc(M_PI)). Less this margin.
    constexpr float SwingHalfArcRad = float(M_PI) / 3.0f;
    constexpr float SpellHalfArcRad = float(M_PI) / 2.0f;
    constexpr float SwingMarginRad = 0.1f;
    constexpr float FrontWeight = 1.0f;
    constexpr size_t DealerPackMin = 3;
    constexpr float PackSearchYd = 5.0f;
    constexpr uint32 PackHoldLogMs = 1000;
    constexpr float PackHoldLogDeg = 10.0f;

    Unit const* const victim = target->ToUnit();
    if (!victim || !me->IsInCombat() || me->IsFriendlyTo(victim) || !sBotConfig->Combat.TankFrontArc)
        return false;
    bool const tank = sBotLfgMgr->IsPartyTank(me);
    std::vector<BotPackFacing::Shape> const shapes = PackShapes();
    // A damage dealer in melee reach turns for its cones and lines alone
    if (!tank && (shapes.empty() || !me->GetMap()->IsDungeon() || !me->IsWithinMeleeRange(victim)))
        return false;
    float radius = me->GetMeleeRange(victim);
    for (BotPackFacing::Shape const& shape : shapes)
        radius = std::max(radius, shape.Radius);
    std::vector<BotPackFacing::Enemy> enemies;
    uint32 melee = 0;
    for (PackRound::Near& near : PackRoundOf(me, radius + PackSearchYd).Units)
    {
        Unit* const unit = near.Who;
        if (!unit->IsAlive() || !unit->IsInCombat())
            continue;
        float const dist = me->GetExactDist2d(unit);
        bool const attacker = unit->GetVictim() == me && unit->IsWithinMeleeRange(me);
        if ((!attacker && dist > radius + unit->GetCombatReach()))
            continue;
        if (near.Enemy < 0)
            near.Enemy = IsPackEnemy(me, unit) ? 1 : 0;
        if (!near.Enemy)
            continue;
        melee += attacker ? 1 : 0;
        enemies.push_back({ me->GetAbsoluteAngle(unit), dist, unit->GetCombatReach(), attacker });
    }
    if (enemies.size() < (tank ? 2 : DealerPackMin) || (shapes.empty() && melee < 2))
        return false;
    float const frontWeight = tank ? FrontWeight : 0.0f;
    float const targetBearing = me->GetAbsoluteAngle(target);
    // What the bot stands in, as the prison that holds it, is struck whatever way it faces (`Unit::GetAttackSwingError`, `Spell::CheckRange`).
    float const window = me->IsWithinBoundaryRadius(victim) ? float(M_PI) : (me->IsWithinMeleeRange(victim) ? SwingHalfArcRad : SpellHalfArcRad) - SwingMarginRad;
    float const current = me->GetOrientation();
    BotPackFacing::Scorer scorer(enemies, shapes, frontWeight);
    float const currentScore = scorer.At(current);
    bool const allowed = std::fabs(BotTankFacing::AngleDiff(current, targetBearing)) <= window;
    float const highest = BotPackFacing::Highest(enemies, shapes, frontWeight);
    float best = highest;
    float facing = current;
    // The search over every facing is left out while none can beat the one the bot has.
    bool held = allowed && currentScore >= best - PACK_HOLD_SLACK;
    if (!held)
    {
        float const found = BotPackFacing::Best(targetBearing, window, current, scorer, highest, best);
        held = allowed && currentScore >= best - PACK_HOLD_SLACK;
        if (!held)
            facing = found;
    }
    orientation = Position::NormalizeOrientation(facing);
    uint32 const now = getMSTime();
    float const turn = AngleOffDeg(orientation, current);
    if (!held && turn >= PackHoldLogDeg && getMSTimeDiff(_packHoldLogMs, now) >= PackHoldLogMs)
    {
        _packHoldLogMs = now;
        BotPackFacing::Shape const* primary = nullptr;
        for (BotPackFacing::Shape const& shape : shapes)
            if (!primary || shape.Weight > primary->Weight)
                primary = &shape;
        BotEvent("Combat", "facing", "pack_turn").Bot(me).Str("target", target->GetName()).UInt("enemies", uint32(enemies.size()))
            .UInt("melee", melee).UInt("melee_front_before", BotPackFacing::MeleeInFront(current, enemies))
            .UInt("melee_front_after", BotPackFacing::MeleeInFront(orientation, enemies))
            .UInt("shapes", uint32(shapes.size()))
            .UInt("primary_before", primary ? BotPackFacing::Struck(current, enemies, *primary) : 0)
            .UInt("primary_after", primary ? BotPackFacing::Struck(orientation, enemies, *primary) : 0)
            .Real("score_before", currentScore).Real("score_after", best).Real("turn_deg", turn).Emit();
    }
    return true;
}

Unit* BotAI::TankPackTarget(Unit* target)
{
    constexpr float SwingHalfArcRad = float(M_PI) / 3.0f;
    constexpr float SwingMarginRad = 0.1f;

    if (!target || !me->IsInCombat() || !sBotConfig->Combat.TankFrontArc || !me->GetMap()->IsDungeon() || !sBotLfgMgr->IsPartyTank(me))
        return target;
    Creature const* const creature = target->ToCreature();
    if (!creature || target->GetVictim() != me || !target->IsWithinMeleeRange(me) || creature->isWorldBoss()
        || BotDungeonDetail::IsEncounterBoss(creature))
        return target;
    std::vector<Unit*> inReach;
    std::vector<float> bearings;
    for (Unit* attacker : me->getAttackers())
        if (attacker->IsAlive() && attacker->IsWithinMeleeRange(me) && BotTurnMemo::MayAttack(me, attacker))
        {
            inReach.push_back(attacker);
            bearings.push_back(me->GetAbsoluteAngle(attacker));
        }
    if (inReach.size() < 3)
        return target;
    auto const front = [&](Unit const* unit)
    {
        float const facing = BotTankFacing::PackFacing(me->GetAbsoluteAngle(unit), bearings, SwingHalfArcRad - SwingMarginRad);
        return BotTankFacing::InFront(facing, bearings);
    };
    uint32 const current = front(target);
    // The party's damage goes into a summoner it strikes early: the tank's strikes stay on it too, unless that turns its back to the pack.
    if (IsEarlySummoner(creature) && !BotTankFacing::TurnsFromTarget(current, uint32(inReach.size())))
        return target;
    Unit* best = target;
    uint32 bestFront = current + 1;
    for (Unit* unit : inReach)
    {
        Creature const* const other = unit->ToCreature();
        if (unit == target || !other || other->isWorldBoss() || BotDungeonDetail::IsEncounterBoss(other))
            continue;
        if (uint32 const count = front(unit); count > bestFront)
        {
            best = unit;
            bestFront = count;
        }
    }
    if (best != target && me->GetVictim() != best)
        BotEvent("Combat", "target", "tank_pack").Bot(me).Str("from", target->GetName()).UInt("from_entry", target->GetEntry())
            .Str("to", best->GetName()).UInt("to_entry", best->GetEntry()).UInt("in_reach", inReach.size())
            .UInt("front_before", current).UInt("front_after", bestFront).Emit();
    return best;
}

bool BotAI::FaceConePack(Spell const* spell)
{
    constexpr uint32 ConePackMin = 3;
    constexpr float ConeMarginRad = 0.05f;
    constexpr float ConeMinWeight = 0.05f;
    constexpr size_t PackShapesMax = 6;
    constexpr float ConeTankFrontWeight = 0.25f;
    constexpr float ConeTurnGain = 0.75f;

    SpellInfo const* const info = spell->GetSpellInfo();
    Player* const bot = me;
    if (!bot->IsInCombat() || bot->HasUnitState(UNIT_STATE_LOST_CONTROL | UNIT_STATE_ROTATING))
        return false;

    float radius = 0.0f;
    float halfCone = 0.0f;
    float lineWidth = 0.0f;
    char const* shape = "cone";
    auto const readCone = [&](SpellInfo const* striking)
    {
        bool found = false;
        for (SpellEffectInfo const& effect : striking->GetEffects())
        {
            for (SpellTargetIndex index : { SpellTargetIndex::TargetA, SpellTargetIndex::TargetB })
            {
                SpellImplicitTargetInfo const& implicit = index == SpellTargetIndex::TargetA ? effect.TargetA : effect.TargetB;
                if (implicit.GetSelectionCategory() != TARGET_SELECT_CATEGORY_CONE || implicit.GetCheckType() != TARGET_CHECK_ENEMY
                    || implicit.GetReferenceType() != TARGET_REFERENCE_TYPE_CASTER)
                    continue;
                radius = std::max(radius, effect.CalcRadius(bot, index).Max);
                float const cone = striking->ConeAngle != 0.0f ? std::fabs(striking->ConeAngle) : 180.0f;
                halfCone = std::max(halfCone, float(M_PI) / 180.0f * cone * 0.5f);
                found = true;
            }
        }
        return found;
    };
    // An ability with no cone of its own strikes with the spell it triggers from its caster, at once or in the ticks of its channel
    // (Soul Cleave, Fel Devastation).
    SpellInfo const* striking = info;
    if (!readCone(info))
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.TriggerSpell && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL)))
                if (SpellInfo const* const triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, bot->GetMap()->GetDifficultyID());
                    triggered && readCone(triggered))
                {
                    striking = triggered;
                    break;
                }
    if (striking->HasAttribute(SPELL_ATTR0_CU_CONE_BACK))
        return false;
    if (striking->HasAttribute(SPELL_ATTR0_CU_CONE_LINE) && radius > 0.0f)
    {
        lineWidth = striking->Width ? striking->Width : bot->GetCombatReach();
        shape = "line";
    }
    // A line that a script strikes for a talent of the bot, in front of it.
    BotTankTools::ScriptedLine const scripted = BotTankTools::LineOf(bot, info->Id);
    if (radius <= 0.0f && scripted.Talent)
    {
        if (SpellInfo const* const line = sSpellMgr->GetSpellInfo(scripted.DamageSpell, DIFFICULTY_NONE))
            radius = line->GetMaxRange(false) + bot->GetCombatReach();
        lineWidth = bot->GetCombatReach();
        shape = "line";
    }
    BotTankTools::ScriptedBand const band = BotTankTools::BandOf(info->Id);
    if (radius <= 0.0f && band.Length > 0.0f)
    {
        if (SpellInfo const* const strike = sSpellMgr->GetSpellInfo(band.DamageSpell, DIFFICULTY_NONE))
            striking = strike;
        radius = band.Length;
        lineWidth = band.HalfWidth;
        shape = "line";
    }
    if (radius <= 0.0f || (halfCone <= 0.0f && lineWidth <= 0.0f))
        return false;

    // The ability's damage weight for the held facing: its effects' attack and spell power coefficients (a
    // scripted line: its talent's share of the ability that strikes it).
    float weight = 0.0f;
    for (SpellEffectInfo const& effect : striking->GetEffects())
        if (effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE) || effect.IsEffect(SPELL_EFFECT_WEAPON_PERCENT_DAMAGE)
            || effect.IsEffect(SPELL_EFFECT_NORMALIZED_WEAPON_DMG) || effect.IsEffect(SPELL_EFFECT_WEAPON_DAMAGE))
            weight += effect.BonusCoefficientFromAP + effect.BonusCoefficient;
    if (lineWidth > 0.0f && scripted.Talent)
        if (AuraEffect const* talent = bot->GetAuraEffect(scripted.Talent, EFFECT_0))
            weight *= float(talent->GetAmount()) / 100.0f;
    weight = std::max(weight, ConeMinWeight);
    {
        BotPackFacing::Shape const packShape{ lineWidth > 0.0f ? 0.0f : halfCone, lineWidth, radius, weight };
        auto known = std::find_if(_packShapes.begin(), _packShapes.end(), [&](PackShape const& p) { return p.Spell == info->Id; });
        if (known == _packShapes.end())
        {
            if (_packShapes.size() >= PackShapesMax)
                _packShapes.erase(std::min_element(_packShapes.begin(), _packShapes.end(),
                    [](PackShape const& l, PackShape const& r) { return l.SeenMs < r.SeenMs; }));
            _packShapes.push_back({ info->Id, packShape, getMSTime() });
        }
        else
        {
            known->Shape = packShape;
            known->SeenMs = getMSTime();
        }
    }
    // A strike another ability or a proc sets off follows the facing the bot has. A held cast keeps its own target in front.
    if (spell->IsTriggered() || _faceHold.Active)
        return false;

    std::list<Unit*> units;
    FightingUnitInRangeCheck check(bot, radius + 5.0f);
    Trinity::UnitListSearcher searcher(bot, units, check);
    Cell::VisitAllObjects(bot, searcher, radius + 5.0f);
    std::vector<BotPackFacing::Enemy> enemies;
    std::vector<BotConeFacing::Enemy> inShape;
    for (Unit* unit : units)
    {
        float const dist = bot->GetExactDist2d(unit);
        bool const attacker = unit->GetVictim() == bot && unit->IsWithinMeleeRange(bot);
        if ((dist > radius + unit->GetCombatReach() && !attacker) || !IsPackEnemy(bot, unit))
            continue;
        enemies.push_back({ bot->GetAbsoluteAngle(unit), dist, unit->GetCombatReach(), attacker });
        if (dist <= radius + unit->GetCombatReach())
            inShape.push_back({ bot->GetAbsoluteAngle(unit), dist, unit->GetCombatReach() });
    }
    if (inShape.size() < ConePackMin)
        return false;

    // A unit target stays inside the front half the cast needs (Spell::CheckCast, HasInArc(M_PI)); a scripted
    // line strikes its target wherever it points. A cast with no unit target turns
    // freely. A tank's attackers in melee reach in front weigh a quarter of a struck enemy each.
    Unit* const target = spell->m_targets.GetUnitTarget() && spell->m_targets.GetUnitTarget() != bot ? spell->m_targets.GetUnitTarget() : nullptr;
    float const facingBefore = bot->GetOrientation();
    float centre = facingBefore;
    float maxOffset = float(M_PI);
    if (target && target->IsAlive())
    {
        centre = bot->GetAbsoluteAngle(target);
        maxOffset = float(M_PI_2) - ConeMarginRad;
    }
    std::vector<BotPackFacing::Shape> const shapes{ { lineWidth > 0.0f ? 0.0f : halfCone, lineWidth, radius, 1.0f } };
    float const frontWeight = sBotLfgMgr->IsPartyTank(bot) ? ConeTankFrontWeight : 0.0f;
    unsigned const before = BotPackFacing::Struck(facingBefore, enemies, shapes.front());
    BotPackFacing::Scorer scorer(enemies, shapes, frontWeight);
    float const scoreBefore = scorer.At(facingBefore);
    float scoreAfter = 0.0f;
    float const facing = Position::NormalizeOrientation(BotPackFacing::Best(centre, maxOffset, facingBefore, scorer, BotPackFacing::Highest(enemies, shapes, frontWeight), scoreAfter));
    unsigned const after = BotPackFacing::Struck(facing, enemies, shapes.front());
    bool const turned = after > before && scoreAfter >= scoreBefore + ConeTurnGain;
    if (turned)
        bot->SetOrientation(facing);
    unsigned freeBest = 0;
    BotConeFacing::BestFacing(facingBefore, inShape, lineWidth > 0.0f ? 0.0f : halfCone, lineWidth, float(M_PI), freeBest);
    BotEvent("Combat", "facing", "cone").Bot(bot).UInt("spell", info->Id).Str("shape", shape).UInt("enemies", uint32(inShape.size()))
        .UInt("before", before).UInt("after", turned ? after : before).Bool("turned", turned).UInt("free_best", freeBest)
        .UInt("melee_front_before", BotPackFacing::MeleeInFront(facingBefore, enemies))
        .UInt("melee_front_after", BotPackFacing::MeleeInFront(turned ? facing : facingBefore, enemies))
        .Bool("targeted", target != nullptr).Real("weight", weight)
        .Real("turn_deg", turned ? AngleOffDeg(facing, facingBefore) : 0.0f).Real("radius", radius)
        .Real("cone_deg", halfCone * 360.0f / float(M_PI)).Real("line_width", lineWidth).Emit();
    return turned;
}

bool BotAI::CleaveFacing(WorldObject const* target, float& orientation) const
{
    // A frontal cleave's cone (Crash Lightning, Cleave: 120 degrees) and the melee swing's arc (Unit::GetAttackSwingError:
    // 120 degrees) are equal; the pair is faced between when its two bearings fit inside them with this margin.
    constexpr float CleaveConeRad = 2.0f * float(M_PI) / 3.0f;
    constexpr float CleaveConeMarginRad = 0.1f;
    constexpr uint32 CleaveFacingFreshMs = 1500;
    constexpr float CleaveFacingSpotYd = 4.0f;

    if (!_cleaveSpot.Has || !_cleaveSpot.InPlaceMs || getMSTimeDiff(_cleaveSpot.InPlaceMs, getMSTime()) > CleaveFacingFreshMs)
        return false;
    if (target->GetGUID() != _cleaveSpot.Target && target->GetGUID() != _cleaveSpot.Other)
        return false;
    if (me->GetExactDist2d(_cleaveSpot.X, _cleaveSpot.Y) > CleaveFacingSpotYd)
        return false;
    Unit const* const first = ObjectAccessor::GetUnit(*me, _cleaveSpot.Target);
    Unit const* const second = ObjectAccessor::GetUnit(*me, _cleaveSpot.Other);
    if (!first || !second || !first->IsAlive() || !second->IsAlive())
        return false;
    float const a = me->GetAbsoluteAngle(first);
    float const between = Position::NormalizeOrientation(me->GetAbsoluteAngle(second) - a + float(M_PI)) - float(M_PI);
    if (std::fabs(between) > CleaveConeRad - 2.0f * CleaveConeMarginRad)
        return false;
    orientation = Position::NormalizeOrientation(a + between * 0.5f);
    return true;
}

void BotAI::NoteKnockback(Unit* unit, float destX, float destY, float destZ, uint32 flightMs)
{
    BotAI* const ai = BotAIOfPlayerUnit(unit);
    if (!ai)
        return;
    uint32 const now = getMSTime();
    ai->_knockback = { true, false, now + flightMs + 150, now + 2000, destX, destY, destZ };
}

bool BotAI::Thrown() const
{
    if (!_knockback.Active || _knockback.Landed || me->movespline->Finalized())
        return false;
    G3D::Vector3 const& end = me->movespline->FinalDestination();
    return std::hypot(end.x - _knockback.X, end.y - _knockback.Y) < 1.0f;
}

bool BotAI::IsThrown(Player const* bot)
{
    BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI());
    return ai && ai->Thrown();
}

void BotAI::NoteSwingResult(Unit* attacker, uint8 attType, int32 err)
{
    BotAI* const ai = BotAIOfPlayerUnit(attacker);
    if (!ai)
        return;
    Player* const bot = ai->me;
    Unit* const victim = bot->GetVictim();
    SwingFacing& ep = ai->_swingFacing;
    bool const cc = bot->HasUnitState(UNIT_STATE_LOST_CONTROL);
    if (ep.Active && (!victim || victim->GetGUID() != ep.Victim))
        ai->EndSwingFacing("victim_change");
    // A crowd-control edge closes the episode: a CC span never merges with a span outside it.
    if (ep.Active && ep.CrowdControl != cc)
        ai->EndSwingFacing("cc_edge");
    if (err < 0)
    {
        if (ep.Active)
            ai->EndSwingFacing("accepted");
        return;
    }
    if (err != int32(AttackSwingErr::BadFacing) || !victim)
        return;
    float const angleDeg = AngleOffDeg(bot->GetAbsoluteAngle(victim), bot->GetOrientation());
    if (!ep.Active)
    {
        ep = SwingFacing();
        ep.Active = true;
        ep.Victim = victim->GetGUID();
        ep.VictimName = victim->GetName();
        ep.Entry = victim->GetEntry();
        ep.StartMs = getMSTime();
        ep.AngleDeg = angleDeg;
        ep.Moving = bot->isMoving() || !bot->movespline->Finalized();
        MotionMaster* const motion = bot->GetMotionMaster();
        ep.Motion = uint32(motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE));
        ep.Behind = ai->_meleeChaseBehind && ai->_meleeChaseGenerator
            && static_cast<MovementGenerator const*>(ai->_meleeChaseGenerator) == motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
        ep.Controller = ai->_combatFacing.Engaged;
        ep.UnitState = UnitStateMask(bot);
        ep.CrowdControl = cc;
    }
    ++ep.Refused;
    if (attType == OFF_ATTACK)
        ++ep.OffHand;
    if (angleDeg > ep.MaxAngleDeg)
        ep.MaxAngleDeg = angleDeg;
}

Unit* BotAI::ReachTarget(Unit* attacker)
{
    constexpr uint32 BOT_REACH_TARGET_MS = 100;
    BotAI* const ai = BotAIOfPlayerUnit(attacker);
    if (!ai)
        return nullptr;
    Player* const bot = ai->me;
    Unit* const victim = bot->GetVictim();
    Group const* const group = bot->GetGroup();
    if (!victim || !group || !bot->IsInCombat() || !bot->GetMap()->IsDungeon() || bot->IsWithinMeleeRange(victim)
        || ResolveCombatPosture(bot) != CombatPosture::Melee || sBotLfgMgr->IsPartyTank(bot))
        return nullptr;
    // The escort of a distant caster keeps its interrupt for that caster.
    if (ai->EscortsCaster(victim->GetGUID()))
        return nullptr;
    if (InstanceScript const* const script = bot->GetInstanceScript(); script && script->IsEncounterInProgress())
        return nullptr;

    uint32 const now = getMSTime();
    ObjectGuid const last = ai->_reachVictim == victim->GetGUID() ? ai->_reachTarget : ObjectGuid::Empty;
    if (ai->_reachMs && ai->_reachVictim == victim->GetGUID() && getMSTimeDiff(ai->_reachMs, now) < BOT_REACH_TARGET_MS)
    {
        Unit* const kept = last.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*bot, last);
        return kept && kept->IsAlive() && bot->IsWithinMeleeRange(kept) ? kept : nullptr;
    }

    std::vector<Unit*> units;
    float const range = 15.0f;
    Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(bot, bot, range);
    Trinity::UnitListSearcher searcher(bot, units, check);
    Cell::VisitAllObjects(bot, searcher, range);
    // A swing at a creature the tank has barely struck turns it on the bot, as a cast there would.
    std::erase_if(units, [bot, victim](Unit* unit)
    {
        return unit == victim || !unit->IsCreature() || !bot->IsWithinMeleeRange(unit) || !BotTurnMemo::MayAttack(bot, unit)
            || (unit->GetVictim() != bot && BotThreatPictures::Holds(bot, unit, true));
    });
    std::vector<BotReachTarget::Enemy> enemies;
    enemies.reserve(units.size());
    for (Unit* const unit : units)
    {
        Player* const holder = unit->GetVictim() ? unit->GetVictim()->ToPlayer() : nullptr;
        enemies.push_back({ unit->GetHealth(),
            holder && (holder == bot || sBotLfgMgr->IsPartyTank(holder)) && BotWakeGate::FightsParty(unit, group)
                && !unit->HasBreakableByDamageCrowdControlAura(),
            bot->IsWithinBoundaryRadius(unit) || bot->HasInArc(2 * float(M_PI) / 3, unit), unit->GetGUID() == last, BotTargetMarks::On(bot, unit) });
    }
    int const pick = BotReachTarget::Pick(enemies);
    Unit* const target = pick >= 0 ? units[pick] : nullptr;
    if (target && target->GetGUID() != last)
        BotEvent("Combat", "target", "reach").Bot(bot).Str("target", target->GetName()).UInt("entry", target->GetEntry())
            .Str("victim", victim->GetName()).UInt("victim_entry", victim->GetEntry()).Real("victim_yd", bot->GetDistance(victim))
            .UInt("in_reach", units.size()).Bool("hazard_escape", ai->IsHazardEscaping()).Emit();
    ai->_reachVictim = victim->GetGUID();
    ai->_reachTarget = target ? target->GetGUID() : ObjectGuid::Empty;
    ai->_reachMs = now;
    return target;
}

void BotAI::EndSwingFacing(char const* outcome)
{
    if (!_swingFacing.Active)
        return;
    SwingFacing const ep = _swingFacing;
    _swingFacing.Active = false;
    uint32 const durationMs = getMSTimeDiff(ep.StartMs, getMSTime());
    // An episode opened under crowd control is crowd control whatever closed it (`ended` says what).
    char const* const ended = outcome;
    if (ep.CrowdControl)
        outcome = "crowd_control";
    TC_LOG_INFO("bots", "Bot '{}' swing_bad_facing: target '{}' entry {} angle_deg {:.0f} max_angle_deg {:.0f} duration_ms {} refused {} off_hand {} moving {} motion {} melee_behind {} controller {} outcome {} ended {} cc {} side_facing {} class {} spec {} unit_state 0x{:X}",
        me->GetName(), ep.VictimName, ep.Entry, ep.AngleDeg, ep.MaxAngleDeg, durationMs, ep.Refused, ep.OffHand, ep.Moving ? 1 : 0,
        ep.Motion, ep.Behind ? 1 : 0, ep.Controller ? 1 : 0, outcome, ended, ep.CrowdControl ? 1 : 0, _sideFacing.Active ? 1 : 0,
        uint32(me->GetClass()), uint32(me->GetPrimarySpecialization()), ep.UnitState);
    BotEvent("Combat", "facing", "swing_bad_facing").Bot(me).Str("target", ep.VictimName).UInt("entry", ep.Entry)
        .Real("angle_deg", ep.AngleDeg).Real("max_angle_deg", ep.MaxAngleDeg).UInt("duration_ms", durationMs).UInt("refused", ep.Refused)
        .UInt("off_hand", ep.OffHand).Bool("moving", ep.Moving).UInt("motion", ep.Motion).Bool("melee_behind", ep.Behind)
        .Bool("controller", ep.Controller).Str("outcome", outcome).Str("ended", ended).Bool("cc", ep.CrowdControl).UInt("unit_state", ep.UnitState)
        .UInt("spec", uint32(me->GetPrimarySpecialization())).Emit();
}

void BotAI::SendFacingToObservers(float angle)
{
    Movement::MoveSplineInit init(me);
    init.MoveTo(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), false);
    if (me->GetTransport())
        init.DisableTransportPathTransformations();
    init.SetFacing(angle);
    init.Launch();
}

void BotAI::ReleaseCombatFacing(char const* why)
{
    EndSideFacing(why);
    if (_combatFacing.Focusing)
    {
        // Hold may have taken the state over meanwhile: it keeps it.
        if (!_faceHold.Active)
            me->ClearUnitState(UNIT_STATE_FOCUSING);
        _combatFacing.Focusing = false;
    }
    if (!_combatFacing.Engaged)
        return;
    CombatFacing const cf = _combatFacing;
    _combatFacing = CombatFacing();
    TC_LOG_INFO("bots", "Bot '{}' combat_facing_end: why {} held_ms {} packets {} skipped_casting {} stationary_ticks {} forward_ticks {} yields {} side_facings {} hold_ticks {} front_strike_ticks {} targets {} class {} spec {} unit_state 0x{:X}",
        me->GetName(), why, getMSTimeDiff(cf.StartMs, getMSTime()), cf.Packets, cf.SkippedCasting, cf.StationaryTicks, cf.ForwardTicks,
        cf.Yields, cf.SideFacings, cf.HoldTicks, cf.FrontStrikeTicks, cf.Targets, uint32(me->GetClass()), uint32(me->GetPrimarySpecialization()), UnitStateMask(me));
    BotEvent("Combat", "facing", "controller_end").Bot(me).Str("why", why).UInt("held_ms", getMSTimeDiff(cf.StartMs, getMSTime()))
        .UInt("packets", cf.Packets).UInt("skipped_casting", cf.SkippedCasting).UInt("stationary_ticks", cf.StationaryTicks)
        .UInt("forward_ticks", cf.ForwardTicks).UInt("yields", cf.Yields).UInt("side_facings", cf.SideFacings).UInt("hold_ticks", cf.HoldTicks).UInt("front_strike_ticks", cf.FrontStrikeTicks).UInt("targets", cf.Targets)
        .UInt("spec", uint32(me->GetPrimarySpecialization())).Emit();
}

bool BotAI::PackWalkFacing(float& facing) const
{
    // A run goes at most a quarter turn off its path: further round it would be a backpedal, which is slower. A walk no faster than a backpedal is free to be one.
    constexpr float QUARTER = 88.0f * float(M_PI) / 180.0f, STEP = 8.0f * float(M_PI) / 180.0f;
    if (!sBotLfgMgr->IsPartyTank(me))
        return false;
    float const mostOff = me->movespline->Velocity() <= me->GetSpeed(MOVE_RUN_BACK) + 0.1f ? float(M_PI) : QUARTER;
    std::vector<BotPackFacing::Enemy> enemies;
    for (Unit const* const attacker : me->getAttackers())
        if (attacker->IsAlive() && attacker->GetVictim() == me && attacker->IsWithinMeleeRange(me))
            enemies.push_back({ me->GetAbsoluteAngle(attacker), me->GetExactDist2d(attacker), attacker->GetCombatReach(), true });
    if (enemies.size() < 2)
        return false;
    float const move = me->movespline->ComputePosition().orientation, current = me->GetOrientation();
    float best = 0.0f;
    facing = Position::NormalizeOrientation(BotPackFacing::Best(move, mostOff, current, enemies, {}, 1.0f, best, STEP));
    // One attacker more is no reason to turn round.
    if (std::fabs(BotTankFacing::AngleDiff(current, move)) <= mostOff && float(BotPackFacing::MeleeInFront(current, enemies)) + 1.0f >= best)
        facing = current;
    return true;
}

void BotAI::UpdateCombatFacing()
{
    // A crowd-control edge closes an open swing episode between swing checks too.
    if (_swingFacing.Active && _swingFacing.CrowdControl != me->HasUnitState(UNIT_STATE_LOST_CONTROL))
        EndSwingFacing("cc_edge");

    char const* why = nullptr;
    Unit* target = nullptr;
    if (!me->IsInWorld())
        why = "not_in_world";
    else if (!me->IsAlive())
        why = "death";
    else if (!me->IsInCombat())
        why = "combat_end";
    else if (sBotConfig->Combat.FacingController <= 0)
        why = "off";
    else if (me->IsBeingTeleported())
        why = "teleport";
    else if (me->HasUnitState(UNIT_STATE_LOST_CONTROL))
        why = "lost_control";
    else if (me->GetVehicle())
        why = "vehicle";
    else if (me->IsInFlight() || me->HasUnitState(UNIT_STATE_IN_FLIGHT))
        why = "flight";
    else
    {
        target = me->GetVictim();
        if (!target)
        {
            for (CurrentSpellTypes slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
                if (Spell const* const spell = me->GetCurrentSpell(slot))
                    if (spell->GetSpellInfo()->FacingCasterFlags & SPELL_FACING_FLAG_INFRONT)
                        if ((target = spell->m_targets.GetUnitTarget()))
                            break;
        }
        if (!target)
            why = "no_target";
        else if (target == me || !target->IsInWorld() || target->GetMap() != me->GetMap() || !target->IsAlive()
            || me->GetExactDist2d(target) > BOT_COMBAT_FACING_MAX_DIST)
            why = "target_gone";
    }

    // A swing episode open at the combat's end (or the bot's death, a teleport) ends with it.
    if (_swingFacing.Active && (!me->IsInWorld() || !me->IsAlive() || !me->IsInCombat()))
        EndSwingFacing("combat_end");

    if (why)
    {
        ReleaseCombatFacing(why);
        return;
    }

    if (!_combatFacing.Engaged)
    {
        _combatFacing = CombatFacing();
        _combatFacing.Engaged = true;
        _combatFacing.StartMs = getMSTime();
        _combatFacing.Target = target->GetGUID();
    }
    else if (_combatFacing.Target != target->GetGUID())
    {
        _combatFacing.Target = target->GetGUID();
        ++_combatFacing.Targets;
    }

    // Held cast owns the facing and the focus until it ends.
    if (_faceHold.Active)
    {
        EndSideFacing("face_hold");
        _combatFacing.Focusing = false;
        _combatFacing.SentAngle = -100.0f;
        ++_combatFacing.HoldTicks;
        return;
    }

    float const bearing = me->GetAbsoluteAngle(target);

    // A channel that strikes ahead of the bot keeps the target dead ahead for the whole channel, standing or moving:
    // a move turns the bot along its path (`Unit::UpdateSplinePosition`) and the strike off the target.
    if (target == me->GetVictim() && ChannelsFrontStrike(me))
    {
        EndSideFacing("front_strike");
        if (!me->HasUnitState(UNIT_STATE_FOCUSING))
        {
            me->AddUnitState(UNIT_STATE_FOCUSING);
            _combatFacing.Focusing = true;
        }
        _combatFacing.Yielding = false;
        _combatFacing.SentAngle = -100.0f;
        ++_combatFacing.FrontStrikeTicks;
        me->SetOrientation(bearing);
        return;
    }

    float heading = -1.0f;
    {
        Movement::MoveSpline const* const spline = me->movespline.get();
        if (spline && spline->Initialized() && !spline->Finalized() && !spline->onTransport)
        {
            G3D::Vector3 const& dest = spline->FinalDestination();
            if (me->GetExactDist2d(dest.x, dest.y) >= 0.2f)
                heading = AngleOffDeg(spline->ComputePosition().orientation, bearing);
        }
    }

    if (heading < 0.0f)
    {
        EndSideFacing("stopped");
        // Standing: no spline turns the bot, so no focus is needed (and a held focus would stop the
        // chase from backing a ranged bot off - `ChaseMovementGenerator::Update`).
        if (_combatFacing.Focusing)
        {
            me->ClearUnitState(UNIT_STATE_FOCUSING);
            _combatFacing.Focusing = false;
        }
        _combatFacing.Yielding = false;
        ++_combatFacing.StationaryTicks;
        if (me->HasUnitState(UNIT_STATE_ROTATING | UNIT_STATE_FOCUSING))
            return;
        // A standing melee bot holds its pack facing (`TankPackFacing`), and a bot on its cleave spot the bearing between its
        // two bosses (`CleaveFacing`), as `FaceForAction` turns them; anyone else faces the target.
        float facing = bearing;
        if (!CleaveFacing(target, facing) && !TankPackFacing(target, facing))
            facing = bearing;
        me->SetOrientation(facing);
        if (_combatFacing.SentAngle < -10.0f || AngleOffDeg(facing, _combatFacing.SentAngle) > BOT_COMBAT_FACING_PACKET_DEG)
        {
            if (me->HasUnitState(UNIT_STATE_CASTING) || me->GetCurrentSpell(CURRENT_GENERIC_SPELL) || me->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
                ++_combatFacing.SkippedCasting;
            else
            {
                SendFacingToObservers(facing);
                _combatFacing.SentAngle = facing;
                ++_combatFacing.Packets;
            }
        }
        return;
    }

    _combatFacing.SentAngle = -100.0f;
    float packFacing = 0.0f;
    bool const pack = PackWalkFacing(packFacing);
    if (heading <= 90.0f && !pack)
    {
        EndSideFacing("forward");
        if (!me->HasUnitState(UNIT_STATE_FOCUSING))
        {
            me->AddUnitState(UNIT_STATE_FOCUSING);
            _combatFacing.Focusing = true;
        }
        _combatFacing.Yielding = false;
        ++_combatFacing.ForwardTicks;
        me->SetOrientation(bearing);
        return;
    }

    // A backward move. What needs the target in front through it: the swing at the victim in melee
    // reach, or a facing cast pending on it (a channel, an autorepeat shot; a held cast-time
    // spell returned above).
    bool const swing = target == me->GetVictim() && me->HasUnitState(UNIT_STATE_MELEE_ATTACKING) && me->IsWithinMeleeRange(target);
    bool cast = false;
    if (!swing)
        for (CurrentSpellTypes slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL, CURRENT_AUTOREPEAT_SPELL })
            if (Spell const* const spell = me->GetCurrentSpell(slot))
                if ((spell->GetSpellInfo()->FacingCasterFlags & SPELL_FACING_FLAG_INFRONT) && spell->m_targets.GetUnitTarget() == target)
                {
                    cast = true;
                    break;
                }

    if (swing || cast || pack)
    {
        // No backpedal and no turning away: the path stays the move's own (movement and facing are
        // independent), and the bot faces the bearing +/- `BOT_SIDE_FACING_DEG`, turned toward the
        // move, so the move runs as sideways to its facing as the arc allows (a player strafing).
        float const move = me->movespline->ComputePosition().orientation;
        float d = Position::NormalizeOrientation(move - bearing);
        if (d > float(M_PI))
            d -= 2.0f * float(M_PI);
        float const facing = pack ? packFacing : Position::NormalizeOrientation(bearing + (d >= 0.0f ? 1.0f : -1.0f) * BOT_SIDE_FACING_DEG * float(M_PI) / 180.0f);
        float const victimOff = AngleOffDeg(bearing, facing);
        float const moveOff = AngleOffDeg(move, facing);
        if (!me->HasUnitState(UNIT_STATE_FOCUSING))
        {
            me->AddUnitState(UNIT_STATE_FOCUSING);
            _combatFacing.Focusing = true;
        }
        _combatFacing.Yielding = false;
        me->SetOrientation(facing);

        SideFacing& sf = _sideFacing;
        if (sf.Active && sf.Target != target->GetGUID() && !pack)
            EndSideFacing("target_change");
        if (!sf.Active)
        {
            MotionMaster* const motion = me->GetMotionMaster();
            MovementGeneratorType const type = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
            sf = SideFacing();
            sf.Active = true;
            sf.Target = target->GetGUID();
            sf.StartMs = getMSTime();
            sf.For = pack ? "pack" : swing ? "swing" : "cast";
            sf.Reason = type == CHASE_MOTION_TYPE ? "chase" : ((_tankStepActive && type == POINT_MOTION_TYPE) ? "tank_step" : "other");
            sf.Behind = type == CHASE_MOTION_TYPE && _meleeChaseBehind && _meleeChaseGenerator
                && static_cast<MovementGenerator const*>(_meleeChaseGenerator) == motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
            sf.VictimOffDeg = victimOff;
            sf.MoveOffDeg = moveOff;
            sf.UnitState = UnitStateMask(me);
            ++_combatFacing.SideFacings;
        }
        ++sf.Ticks;
        sf.MaxVictimOffDeg = std::max(sf.MaxVictimOffDeg, victimOff);
        sf.MinMoveOffDeg = std::min(sf.MinMoveOffDeg, moveOff);
        sf.MaxMoveOffDeg = std::max(sf.MaxMoveOffDeg, moveOff);

        // Observers: the running spline faces the target or its path. It is re-launched over its own
        // remaining points with the side facing - a new spline from the generator (a chase re-path)
        // or a facing more than `BOT_COMBAT_FACING_PACKET_DEG` off the last one sent.
        if (sf.SplineId != me->movespline->GetId() || sf.SentAngle < -10.0f || AngleOffDeg(facing, sf.SentAngle) > BOT_COMBAT_FACING_PACKET_DEG)
            if (RelaunchSplineWithFacing(facing))
            {
                sf.SplineId = me->movespline->GetId();
                sf.SentAngle = facing;
                ++sf.Relaunches;
            }
        return;
    }
    EndSideFacing("no_swing");

    // A backward move with no swing in reach and no facing cast pending (a ranged bot kiting, a melee
    // bot running to a new target): the bot faces its path, as a player turns and runs.
    if (_combatFacing.Focusing)
    {
        me->ClearUnitState(UNIT_STATE_FOCUSING);
        _combatFacing.Focusing = false;
        me->SetOrientation(me->movespline->ComputePosition().orientation);
    }
    if (!_combatFacing.Yielding)
    {
        _combatFacing.Yielding = true;
        ++_combatFacing.Yields;
    }
}

void BotAI::NoteSplineLift()
{
    if (!sBotEventLog->Enabled())
        return;
    float const z = me->GetPositionZ();
    Movement::MoveSpline const* const spline = me->movespline.get();
    MovementGeneratorType const type = me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    bool const live = spline && spline->Initialized() && !spline->Finalized() && !spline->onTransport;
    if (_liftDiag.Has && me->GetMapId() == _liftDiag.Map && std::fabs(z - _liftDiag.Z) > 1.5f
        && std::hypot(me->GetPositionX() - _liftDiag.X, me->GetPositionY() - _liftDiag.Y) < 10.0f)
        BotEvent("Movement", "z", "jump").Bot(me).Real("from_x", _liftDiag.X).Real("from_y", _liftDiag.Y).Real("from_z", _liftDiag.Z)
            .Real("dz", z - _liftDiag.Z).UInt("motion", uint32(type)).Bool("spline", live).UInt("spline_id", live ? spline->GetId() : 0)
            .Bool("tank_step", _tankStepActive).Bool("falling", me->IsFalling()).Emit();
    _liftDiag.Has = true;
    _liftDiag.Map = me->GetMapId();
    _liftDiag.X = me->GetPositionX();
    _liftDiag.Y = me->GetPositionY();
    _liftDiag.Z = z;
}

void BotAI::NoteLedgeDrop(uint32 now)
{
    float const x = me->GetPositionX(), y = me->GetPositionY(), z = me->GetPositionZ();
    uint32 const map = me->GetMapId();
    if (_drop.Has && (map != _drop.Map || getMSTimeDiff(_drop.Ms, now) > BOT_CLIMB_DROP_WINDOW_MS || z >= _drop.FromZ - 0.5f))
    {
        _drop.Has = false;
        _drop.Before.clear();
    }
    std::vector<DropPoint>& trail = _drop.Trail;
    if (!me->IsAlive() || me->GetTransport() || me->IsFlying() || me->IsInWater() || map != _drop.TrailMap)
    {
        trail.clear();
        _drop.TrailMap = map;
        _drop.LastSet = false;
        return;
    }
    // A jump over an edge is meant: the member does not climb back from it.
    if (me->HasUnitState(UNIT_STATE_JUMPING) && !_drop.UntilMs)
    {
        trail.clear();
        _drop.LastSet = false;
        return;
    }
    while (!trail.empty() && getMSTimeDiff(trail.front().Ms, now) > BOT_CLIMB_TRAIL_MS)
        trail.erase(trail.begin());
    if (!trail.empty() && std::hypot(x - trail.back().X, y - trail.back().Y) > BOT_CLIMB_TRAIL_JUMP_YD)
        trail.clear();

    // A fall under a recent point near by; never the climb's own jump.
    if (!_drop.UntilMs)
    {
        float top = -1.0e9f;
        for (DropPoint const& p : trail)
            if (getMSTimeDiff(p.Ms, now) <= BOT_CLIMB_DROP_RECENT_MS && std::hypot(x - p.X, y - p.Y) <= BOT_CLIMB_DROP_RUN_YD)
                top = std::max(top, p.Z);
        // The z of the last update, however far the member went in it (a spline step, a knockback, a near teleport).
        if (_drop.LastSet && _drop.LastMap == map && std::hypot(x - _drop.LastX, y - _drop.LastY) <= BOT_CLIMB_TRAIL_JUMP_YD)
            top = std::max(top, _drop.LastZ);
        if (top - z > BOT_CLIMB_DROP_Z_YD)
        {
            _drop.Has = true;
            _drop.Used = false;
            _drop.Map = map;
            _drop.Ms = now ? now : 1;
            _drop.X = x;
            _drop.Y = y;
            _drop.Z = z;
            _drop.FromZ = top;
            _drop.Before = trail;
            trail.clear();
        }
    }

    if (trail.empty() || std::hypot(x - trail.back().X, y - trail.back().Y) >= BOT_CLIMB_TRAIL_STEP_YD
        || std::fabs(z - trail.back().Z) >= BOT_CLIMB_TRAIL_STEP_Z_YD)
    {
        trail.push_back({ x, y, z, now });
        if (trail.size() > BOT_CLIMB_TRAIL_POINTS)
            trail.erase(trail.begin());
    }
    _drop.LastSet = true;
    _drop.LastMap = map;
    _drop.LastX = x;
    _drop.LastY = y;
    _drop.LastZ = z;
}

bool BotAI::TryClimbBack(Player* anchor, float ax, float ay, float az, uint32 now)
{
    if (!_drop.Has || _drop.Used || _drop.Map != me->GetMapId() || getMSTimeDiff(_drop.Ms, now) > BOT_CLIMB_DROP_WINDOW_MS)
        return false;
    _drop.Used = true;

    Map* const map = me->GetMap();
    PhaseShift const& phase = me->GetPhaseShift();
    float const mz = me->GetPositionZ();
    std::map<std::string, uint32> fails;
    uint32 tested = 0, paths = 0, pickType = 0;
    bool found = false;
    float px = 0.0f, py = 0.0f, pz = 0.0f, pickGround = 0.0f;
    for (auto it = _drop.Before.rbegin(); it != _drop.Before.rend() && !found; ++it)
    {
        DropPoint const& p = *it;
        ++tested;
        if (p.Z < mz + BOT_CLIMB_RISE_YD)
        {
            ++fails["low"];
            continue;
        }
        if (std::hypot(p.X - _drop.X, p.Y - _drop.Y) < BOT_CLIMB_NOT_DROP_YD)
        {
            ++fails["drop_xy"];
            continue;
        }
        if (me->GetExactDist2d(p.X, p.Y) > BOT_CLIMB_MAX_YD)
        {
            ++fails["far"];
            continue;
        }
        BotSteer::PolyHit const poly = BotSteer::NearestPoly(BotSteer::NavQuery(map, phase, p.X, p.Y), p.X, p.Y, p.Z, { 0.5f }, 1.0f);
        if (!poly.Found || std::fabs(poly.Z - p.Z) > BOT_CLIMB_GROUND_YD)
        {
            ++fails["mesh"];
            continue;
        }
        float const ground = map->GetHeight(phase, poly.X, poly.Y, poly.Z + 2.0f, true, 10.0f);
        if (!(ground > INVALID_HEIGHT) || std::fabs(ground - poly.Z) > BOT_CLIMB_GROUND_YD)
        {
            ++fails["ground"];
            continue;
        }
        if (paths >= BOT_CLIMB_PATHS)
        {
            ++fails["path_cap"];
            continue;
        }
        ++paths;
        PathGenerator path(me);
        path.CalculatePath(poly.X, poly.Y, poly.Z, ax, ay, az, false);
        G3D::Vector3 const end = path.GetActualEndPosition();
        bool const longWay = path.GetPolyLength() >= MAX_PATH_LENGTH;
        if (!longWay && (!(path.GetPathType() & PATHFIND_NORMAL) || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE))
            || std::fabs(end.z - az) > BOT_STOP_Z_YD))
        {
            ++fails["anchor_path"];
            continue;
        }
        float dx, dy, dz, ddz;
        if (PointsLedgeDrop(path.GetPath(), az, dx, dy, dz, ddz))
        {
            ++fails["path_drop"];
            continue;
        }
        found = true;
        px = poly.X, py = poly.Y, pz = poly.Z, pickGround = ground, pickType = uint32(path.GetPathType());
    }

    std::string why;
    for (auto const& f : fails)
        why += Trinity::StringFormat("{}{}:{}", why.empty() ? "" : ",", f.first, f.second);
    Group const* group = me->GetGroup();
    BotEvent ev("Group", "follow", "climb_back");
    ev.Bot(me);
    GroupJoinKey(ev, group ? group->GetGUID() : ObjectGuid::Empty, GroupInstanceIdOf(me));
    ev.Str("what", found ? "jump" : "none").Str("why", "cut").Str("anchor", anchor->GetName())
        .Real("from_x", me->GetPositionX()).Real("from_y", me->GetPositionY()).Real("from_z", mz)
        .Real("drop_x", _drop.X).Real("drop_y", _drop.Y).Real("drop_from_z", _drop.FromZ).UInt("drop_age_ms", getMSTimeDiff(_drop.Ms, now))
        .UInt("tested", tested).UInt("paths", paths).UInt("trail", uint32(_drop.Before.size())).Str("fails", why);
    if (found)
        ev.Real("to_x", px).Real("to_y", py).Real("to_z", pz).Real("dz", pz - mz).Real("to_ground_z", pickGround)
            .Real("jump_yd", me->GetExactDist2d(px, py)).UInt("anchor_path_type", pickType);
    ev.Emit();
    if (!found)
        return false;

    _drop.ToX = px;
    _drop.ToY = py;
    _drop.ToZ = pz;
    _drop.UntilMs = now + BOT_CLIMB_FLIGHT_MS;
    _stop = FollowStop();
    me->GetMotionMaster()->MoveJump(EVENT_JUMP, Position(px, py, pz, me->GetOrientation()), BOT_CLIMB_JUMP_SPEED, 1.0f);
    return true;
}

bool BotAI::RelaunchSplineWithFacing(float angle)
{
    Movement::MoveSpline const* const spline = me->movespline.get();
    if (!spline || !spline->Initialized() || spline->Finalized() || spline->onTransport || spline->isCyclic()
        || spline->isFalling() || me->GetTransport())
        return false;
    // The spline's own points past the segment the bot is on; `Launch` puts the bot's current
    // position in front of them. No point is added or moved: the path is the generator's.
    auto const& points = spline->_Spline();
    int32 const next = spline->_currentSplineIdx() + 1;
    if (next < points.first() || next > points.last())
        return false;
    Movement::PointsArray path;
    path.emplace_back(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
    for (int32 i = next; i <= points.last(); ++i)
    {
        G3D::Vector3 const& p = points.getPoint(i);
        // `MoveSplineInitArgs::_checkPathLengths` refuses a segment under 0.1 yd.
        G3D::Vector3 const& last = path.back();
        if (std::hypot(p.x - last.x, p.y - last.y) < 0.15f && i != points.last())
            continue;
        path.push_back(p);
    }
    if (path.size() < 2 || std::hypot(path[1].x - path[0].x, path[1].y - path[0].y) < 0.15f)
        return false;
    float const velocity = spline->Velocity();
    Movement::MoveSplineInit init(me);
    init.MovebyPath(path);
    if (velocity > 0.0f)
        init.SetVelocity(velocity);
    init.SetFacing(angle);
    return init.Launch() > 0;
}

void BotAI::EndSideFacing(char const* why)
{
    if (!_sideFacing.Active)
        return;
    SideFacing const sf = _sideFacing;
    _sideFacing = SideFacing();
    uint32 const durationMs = getMSTimeDiff(sf.StartMs, getMSTime());
    TC_LOG_INFO("bots", "Bot '{}' melee_side_facing: reason {} for {} melee_behind {} victim_off_facing_deg {:.0f} move_off_facing_deg {:.0f} max_victim_off_facing_deg {:.0f} move_off_facing_range_deg {:.0f}-{:.0f} duration_ms {} ticks {} relaunches {} end {} class {} spec {} unit_state 0x{:X}",
        me->GetName(), sf.Reason, sf.For, sf.Behind ? 1 : 0, sf.VictimOffDeg, sf.MoveOffDeg, sf.MaxVictimOffDeg, sf.MinMoveOffDeg, sf.MaxMoveOffDeg,
        durationMs, sf.Ticks, sf.Relaunches, why, uint32(me->GetClass()), uint32(me->GetPrimarySpecialization()), sf.UnitState);
    BotEvent("Combat", "facing", "melee_side_facing").Bot(me).Str("reason", sf.Reason).Str("for", sf.For).Bool("melee_behind", sf.Behind)
        .Real("victim_off_facing_deg", sf.VictimOffDeg).Real("move_off_facing_deg", sf.MoveOffDeg).Real("max_victim_off_facing_deg", sf.MaxVictimOffDeg)
        .UInt("duration_ms", durationMs).UInt("relaunches", sf.Relaunches).Str("end", why).UInt("unit_state", sf.UnitState)
        .UInt("spec", uint32(me->GetPrimarySpecialization())).Emit();
}
