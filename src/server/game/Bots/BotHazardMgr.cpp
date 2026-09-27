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

#include "BotHazardMgr.h"
#include "CellImpl.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "DynamicObject.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Util.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
    /// Searcher predicate that accepts only dynamic objects.
    struct DynamicObjectCheck
    {
        bool operator()(WorldObject* object) const { return object->IsDynObject(); }
    };

    struct AnyCreatureCheck
    {
        bool operator()(Creature* creature) const { return creature != nullptr; }
    };

    /// A cone-selection target that picks *enemies*: a front-arc effect aimed at
    /// the bot. An ally cone (a healer's cone heal) is not a hazard, and
    /// `TARGET_CHECK_DEFAULT` (a rectangular caster cone) counts as one.
    bool IsHostileConeTarget(SpellImplicitTargetInfo const& target)
    {
        if (target.GetSelectionCategory() != TARGET_SELECT_CATEGORY_CONE)
            return false;

        SpellTargetCheckTypes const check = target.GetCheckType();
        return check == TARGET_CHECK_ENEMY || check == TARGET_CHECK_DEFAULT;
    }

    /// The signed bearing from `source` to `object`, wrapped to [-pi, pi].
    float BearingFrom(WorldObject const* source, WorldObject const* object)
    {
        float angle = std::atan2(object->GetPositionY() - source->GetPositionY(),
            object->GetPositionX() - source->GetPositionX());
        while (angle > float(M_PI))
            angle -= float(2.0 * M_PI);
        while (angle < -float(M_PI))
            angle += float(2.0 * M_PI);
        return angle;
    }

    /// Whether `object` sits inside the hazard's front arc. A ground hazard
    /// (`Frontal` false) is directionless and counts everywhere.
    bool IsInsideHazard(WorldObject const* object, BotHazard::Hazard const& hazard)
    {
        if (!hazard.Frontal)
            return true;

        float delta = BearingFrom(hazard.Source, object) - hazard.Facing;
        while (delta > float(M_PI))
            delta -= float(2.0 * M_PI);
        while (delta < -float(M_PI))
            delta += float(2.0 * M_PI);
        return std::fabs(delta) <= hazard.HalfAngle;
    }
}

bool BotHazard::IsHarmfulGroundSpell(SpellInfo const* spell)
{
    if (!spell)
        return false;

    if (!spell->IsPositive())
        return true;

    for (SpellEffectInfo const& effect : spell->GetEffects())
    {
        if (!effect.IsEffect())
            continue;

        switch (effect.Effect)
        {
            case SPELL_EFFECT_SCHOOL_DAMAGE:
            case SPELL_EFFECT_ENVIRONMENTAL_DAMAGE:
            case SPELL_EFFECT_HEALTH_LEECH:
                return true;
            default:
                break;
        }

        switch (effect.ApplyAuraName)
        {
            case SPELL_AURA_PERIODIC_DAMAGE:
            case SPELL_AURA_PERIODIC_DAMAGE_PERCENT:
            case SPELL_AURA_PERIODIC_LEECH:
            case SPELL_AURA_PERIODIC_HEALTH_FUNNEL:
                return true;
            default:
                break;
        }
    }

    return false;
}

bool BotHazard::GetCreatureHazardRadius(Creature* creature, float& radius)
{
    for (auto const& pair : creature->GetAppliedAuras())
    {
        Aura* aura = pair.second->GetBase();
        SpellInfo const* spell = aura->GetSpellInfo();
        if (!spell)
            continue;

        for (SpellEffectInfo const& effect : spell->GetEffects())
        {
            if (!effect.IsEffect())
                continue;
            if (effect.ApplyAuraName != SPELL_AURA_PERIODIC_TRIGGER_SPELL
                && effect.ApplyAuraName != SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE)
                continue;

            SpellInfo const* triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE);
            if (!triggered || !IsHarmfulGroundSpell(triggered))
                continue;

            radius = std::max(radius, std::max(effect.CalcRadius(creature).Max, MIN_RADIUS));
            return true;
        }
    }

    return false;
}

bool BotHazard::GetUnitConeGeometry(Unit* caster, float& radius, float& halfAngle)
{
    if (!caster)
        return false;

    for (CurrentSpellTypes type : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
    {
        Spell* spell = caster->GetCurrentSpell(type);
        if (!spell)
            continue;

        SpellInfo const* info = spell->GetSpellInfo();
        if (!info || info->IsPositive())
            continue;

        bool cone = false;
        float effectRadius = 0.0f;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsEffect())
                continue;
            if (!IsHostileConeTarget(effect.TargetA) && !IsHostileConeTarget(effect.TargetB))
                continue;

            cone = true;
            effectRadius = std::max(effectRadius, effect.CalcRadius(caster, SpellTargetIndex::TargetA).Max);
            effectRadius = std::max(effectRadius, effect.CalcRadius(caster, SpellTargetIndex::TargetB).Max);
        }

        if (!cone)
            continue;

        // The core's own default for a cone-targeted spell whose data carries
        // no angle (`SpellMgr::LoadSpellInfoCustomAttributes`).
        float const degrees = info->ConeAngle > 1.0f ? info->ConeAngle : 90.0f;

        radius = std::max(effectRadius, MIN_RADIUS);
        halfAngle = float(DegToRad(degrees)) * 0.5f;
        return true;
    }

    return false;
}

std::vector<BotHazard::Hazard> BotHazard::Collect(Player* bot, float searchRange)
{
    std::vector<Hazard> hazards;

    // 1) Persistent area auras (dynamic objects): burning ground, Flamestrike,
    //    Blizzard, ...
    std::vector<WorldObject*> objects;
    DynamicObjectCheck check;
    Trinity::WorldObjectListSearcher searcher(bot, objects, check);
    Cell::VisitGridObjects(bot, searcher, searchRange);

    for (WorldObject* object : objects)
    {
        DynamicObject* dynObject = object->ToDynObject();
        if (dynObject && IsHarmfulGroundSpell(dynObject->GetSpellInfo()))
            hazards.push_back({ dynObject, std::max(dynObject->GetRadius(), MIN_RADIUS), false, 0.0f, 0.0f,
                dynObject->GetSpellId() });
    }

    //    creature rather than a dynamic object), and, on the same visit, the
    //    hostile creatures casting a front-arc spell right now.
    std::vector<Creature*> creatures;
    AnyCreatureCheck creatureCheck;
    Trinity::CreatureListSearcher creatureSearcher(bot, creatures, creatureCheck);
    Cell::VisitGridObjects(bot, creatureSearcher, searchRange);

    for (Creature* creature : creatures)
    {
        if (!creature->IsAlive() || creature->IsFriendlyTo(bot))
            continue;

        float radius = 0.0f;
        if (GetCreatureHazardRadius(creature, radius))
            hazards.push_back({ creature, radius, false, 0.0f, 0.0f, 0 });

        //    (a 0 s cast has no window, a cast time has), so the bot can still
        //    leave the arc before it lands. Collected whenever the bot is within
        //    reach of the arc - not only while the bot is inside it, so an
        //    escape already under way is not mistaken for the arc ending.
        float coneRadius = 0.0f;
        float halfAngle = 0.0f;
        if (!GetUnitConeGeometry(creature, coneRadius, halfAngle))
            continue;

        if (bot->GetDistance(creature) > coneRadius + MARGIN)
            continue;

        Hazard cone{ creature, coneRadius, true, halfAngle, creature->GetOrientation() };
        Spell const* const coneSpell = creature->GetCurrentSpell(CURRENT_GENERIC_SPELL)
            ? creature->GetCurrentSpell(CURRENT_GENERIC_SPELL)
            : creature->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        cone.SpellId = coneSpell && coneSpell->GetSpellInfo() ? coneSpell->GetSpellInfo()->Id : 0;
        hazards.push_back(cone);
    }

    //    above did not classify it.
    for (AuraEffect* auraEffect : bot->GetAuraEffectsByType(SPELL_AURA_PERIODIC_DAMAGE))
    {
        Aura* aura = auraEffect->GetBase();
        if (aura->GetType() != DYNOBJ_AURA_TYPE)
            continue;

        if (DynamicObject* dynObject = aura->GetDynobjOwner())
            hazards.push_back({ dynObject, std::max(dynObject->GetRadius(), MIN_RADIUS), false, 0.0f, 0.0f,
                dynObject->GetSpellId() });
    }

    return hazards;
}

BotHazard::Hazard const* BotHazard::Worst(Player* bot, std::vector<Hazard> const& hazards, float margin, float& clearance)
{
    Hazard const* threat = nullptr;
    clearance = std::numeric_limits<float>::max();

    for (Hazard const& hazard : hazards)
    {
        if (!hazard.Source || !IsInsideHazard(bot, hazard))
            continue;

        float const distance = bot->GetDistance(hazard.Source);
        if (distance > hazard.Radius + margin)
            continue;

        float const thisClearance = distance - hazard.Radius;
        if (!threat || thisClearance < clearance)
        {
            threat = &hazard;
            clearance = thisClearance;
        }
    }

    return threat;
}

bool BotHazard::StillThreatens(Player* bot, Hazard const& hazard, float margin)
{
    if (!hazard.Source)
        return false;

    // A front arc is *away* from the bot because the bot stepped out of it;
    // the caster still holding the cast is what keeps the manoeuvre going.
    if (hazard.Frontal)
        return true;

    return bot->GetDistance(hazard.Source) <= hazard.Radius + margin;
}

bool BotHazard::GetEscapePoint(Player* bot, Hazard const& hazard, float margin, float buffer, float& x, float& y)
{
    if (!hazard.Source)
        return false;

    float const sourceX = hazard.Source->GetPositionX();
    float const sourceY = hazard.Source->GetPositionY();
    float dx = bot->GetPositionX() - sourceX;
    float dy = bot->GetPositionY() - sourceY;
    float distance = std::sqrt(dx * dx + dy * dy);

    // A front arc: slide around the caster to the near edge of the arc, at the
    // distance the bot already stands at. Staying inside the radius is safe -
    // only the angle is dangerous - so this repositions beside or behind the
    // caster instead of kiting out of the fight.
    if (hazard.Frontal)
    {
        if (distance < 0.5f)
        {
            dx = std::cos(hazard.Facing);
            dy = std::sin(hazard.Facing);
            distance = 1.0f;
        }

        float delta = std::atan2(dy, dx) - hazard.Facing;
        while (delta > float(M_PI))
            delta -= float(2.0 * M_PI);
        while (delta < -float(M_PI))
            delta += float(2.0 * M_PI);

        float const side = delta >= 0.0f ? 1.0f : -1.0f;
        float const escapeAngle = hazard.Facing + side * (hazard.HalfAngle + CONE_MARGIN);
        float const escapeDistance = std::max(distance, CONE_MIN_DISTANCE);

        x = sourceX + std::cos(escapeAngle) * escapeDistance;
        y = sourceY + std::sin(escapeAngle) * escapeDistance;
        return true;
    }

    // A ground effect: run directly away from its centre.
    float const safeDistance = hazard.Radius + margin + buffer;
    if (distance < 0.5f)
    {
        // Standing on the centre: keep walking the way the bot is facing.
        float const facing = bot->GetOrientation();
        dx = std::cos(facing);
        dy = std::sin(facing);
        distance = 1.0f;
    }

    x = sourceX + dx / distance * safeDistance;
    y = sourceY + dy / distance * safeDistance;
    return true;
}

std::string BotHazard::GetSpellName(uint32 spellId)
{
    if (!spellId)
        return {};

    SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
    if (!info || !info->SpellName)
        return {};

    return (*info->SpellName)[LOCALE_enUS];
}
