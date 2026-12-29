/*
 * Player bots (local/out-of-tree), the threat map.
 *
 * The one aggro-reach test every bot module asks: which hostile creature would start a fight with the bot at a
 * point, along a straight leg or along a navmesh path (the reach `Creature::CanStartAttack` tests: the aggro radius,
 * both combat reaches and its height rule for a creature that cannot fly), and which of them the bot may pull on its
 * own (`Pullable`) or must wait out (`Avoid`: an elite while solo, a creature above its level, a pack, a patrol).
 * BotTravelMgr's walk-line test (whether the bot flies over a camp) and the target layer's approach lane
 * (BotTargetMgr: what the bot clears on its way to a guide step's action point) both read it.
 */
#ifndef BOT_AGGRO_MAP_H
#define BOT_AGGRO_MAP_H

#include "Creature.h"
#include "G3D/Vector3.h"
#include "Map.h"
#include "MotionMaster.h"
#include "Player.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace BotAggroMap
{
    /// A creature that starts a fight on its own: alive, hostile, attackable and aggressive. \a evading: one evading home
    /// counts too (it is a threat again once it is back at its home position).
    inline bool IsThreat(Creature const* c, Player const* bot, bool evading = false)
    {
        return c && c->IsAlive() && c->IsInWorld() && (evading || !c->IsInEvadeMode()) && !c->IsCivilian() && c->IsVisible()
            && !c->IsImmuneToPC() && !c->HasUnitFlag(UnitFlags(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_UNINTERACTIBLE))
            && c->IsHostileTo(bot) && !c->IsNeutralToAll() && c->HasReactState(REACT_AGGRESSIVE)
            && !c->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) && !c->IsVehicle() && !c->HasInvisibleModel()
            && c->CheckPrivateObjectOwnerVisibility(bot);
    }

    /// The yards past a creature's body that the bot's own area and cleave strikes land at.
    constexpr float STRIKE_SPLASH_YD = 8.0f;

    /// The yards at which \a c starts a fight with \a who (CanStartAttack's IsWithinDistInMap). A creature that is not
    /// hostile to \a who never starts one: its fight starts when the bot's strikes land on its body, so its reach is that
    /// body (both combat reaches) and the splash of the bot's area strikes.
    inline float Reach(Creature const* c, Unit const* who)
    {
        if (!c->IsHostileTo(who))
            return c->GetCombatReach() + who->GetCombatReach() + STRIKE_SPLASH_YD;
        return c->GetAttackDistance(who) + c->GetCombatReach() + who->GetCombatReach();
    }

    /// Whether the creature's reach covers the walk from \a a to \a b: the walk's nearest point to it (2D), on the
    /// floor under the straight line there, and the creature's height rule. \a lineYd: that point's distance.
    /// CoversSegment with the creature standing at \a at instead of its current position (an evading creature at home).
    inline bool CoversSegmentFrom(Creature const* c, Position const& at, Unit const* who, G3D::Vector3 const& a, G3D::Vector3 const& b,
        float& lineYd, float* along = nullptr, float extraYd = 0.0f)
    {
        float const reach = Reach(c, who) + extraYd;
        if (reach <= 0.0f)
            return false;
        float const cx = at.GetPositionX(), cy = at.GetPositionY(), cz = at.GetPositionZ();
        float const dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z;
        float const len2 = dx * dx + dy * dy;
        float t = len2 > 0.0f ? ((cx - a.x) * dx + (cy - a.y) * dy) / len2 : 0.0f;
        t = std::clamp(t, 0.0f, 1.0f);
        float const px = a.x + dx * t, py = a.y + dy * t;
        float const flat = std::hypot(cx - px, cy - py);
        lineYd = flat;
        if (along)
            *along = t * std::sqrt(len2);
        if (flat > reach)
            return false;
        float pz = a.z + dz * t;
        float const floor = c->GetMap()->GetHeight(who->GetPhaseShift(), px, py, pz + 5.0f, true, 50.0f);
        if (floor > INVALID_HEIGHT)
            pz = floor;
        lineYd = std::sqrt(flat * flat + (cz - pz) * (cz - pz));
        if (!c->CanFly() && std::fabs(cz - pz) - (c->GetCombatReach() + who->GetCombatReach()) > CREATURE_Z_ATTACK_RANGE)
            return false;
        return lineYd <= reach;
    }

    inline bool CoversSegment(Creature const* c, Unit const* who, G3D::Vector3 const& a, G3D::Vector3 const& b, float& lineYd,
        float* along = nullptr, float extraYd = 0.0f)
    {
        return CoversSegmentFrom(c, c->GetPosition(), who, a, b, lineYd, along, extraYd);
    }

    /// Whether the reach of the creature standing at \a at covers the point \a p: CoversSegment on a walk of no length,
    /// its height rule included. \a yd: the point's distance.
    inline bool CoversPoint(Creature const* c, Position const& at, Unit const* who, G3D::Vector3 const& p, float& yd)
    {
        return CoversSegmentFrom(c, at, who, p, p, yd);
    }

    /// Whether the creature's reach covers \a path from point \a from on. \a lineYd: the nearest covered distance;
    /// \a alongYd: the path yards walked from point \a from to the first covered spot.
    inline bool CoversPath(Creature const* c, Unit const* who, std::vector<G3D::Vector3> const& path, size_t from, float& lineYd,
        float* alongYd = nullptr, float extraYd = 0.0f)
    {
        float walked = 0.0f;
        for (size_t i = from; i + 1 < path.size(); ++i)
        {
            float along = 0.0f;
            if (CoversSegment(c, who, path[i], path[i + 1], lineYd, &along, extraYd))
            {
                if (alongYd)
                    *alongYd = walked + along;
                return true;
            }
            walked += (path[i + 1] - path[i]).length();
        }
        if (path.size() == 1 && from == 0)
            return c->GetExactDist(path[0].x, path[0].y, path[0].z) <= Reach(c, who) + extraYd;
        return false;
    }

    /// The creature walks a path of its own (a waypoint patrol, a random wander).
    inline bool IsPatrol(Creature const* c)
    {
        MovementGeneratorType const type = c->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_DEFAULT);
        return c->GetWaypointPathId() != 0 || type == WAYPOINT_MOTION_TYPE;
    }

    enum class Kind : uint8 { Pullable, Avoid };

    /// More than \a maxAbove levels above the bot, at the level the core computes for this bot (GetLevelForTarget):
    /// Classify's "level" rule.
    inline bool IsAboveLevel(Creature const* c, Player const* bot, int32 maxAbove)
    {
        return int32(c->GetLevelForTarget(bot)) > int32(bot->GetLevel()) + maxAbove;
    }

    /// Pullable: at most \a maxAbove levels above the bot, not elite while solo, no patrol. Avoid: everything else, and
    /// (with \a packAvoid) a creature with \a packAvoid or more other threats within \a assistYd of it.
    inline Kind Classify(Creature const* c, Player const* bot, int32 maxAbove, char const*& why)
    {
        bool const grouped = bot->GetGroup() != nullptr;
        if (c->IsElite() && !grouped)
        {
            why = "elite";
            return Kind::Avoid;
        }
        if (IsAboveLevel(c, bot, maxAbove))
        {
            why = "level";
            return Kind::Avoid;
        }
        if (c->isWorldBoss())
        {
            why = "boss";
            return Kind::Avoid;
        }
        why = "pullable";
        return Kind::Pullable;
    }

    /// A creature that is not hostile to the bot, out of any fight, that the bot may hit and must not fight (Classify's
    /// Avoid): its fight starts only when the bot's own strikes land on it, so the bot fights nothing within its Reach.
    inline bool IsStrikeHazard(Creature const* c, Player const* bot, int32 maxAbove)
    {
        char const* why = "";
        return c && c->IsAlive() && c->IsInWorld() && c->IsVisible() && !c->IsInCombat() && !c->IsHostileTo(bot)
            && bot->IsValidAttackTarget(c) && Classify(c, bot, maxAbove, why) == Kind::Avoid;
    }
}

#endif
