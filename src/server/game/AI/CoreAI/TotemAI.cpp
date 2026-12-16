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

#include "TotemAI.h"
#include "BotDungeonMgr.h"
#include "BotEventLog.h"
#include "CellImpl.h"
#include "Creature.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "ObjectAccessor.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Totem.h"
#include <algorithm>

int32 TotemAI::Permissible(Creature const* creature)
{
    if (creature->IsTotem())
        return PERMIT_BASE_PROACTIVE;

    return PERMIT_BASE_NO;
}

TotemAI::TotemAI(Creature* creature, uint32 scriptId) noexcept : NullCreatureAI(creature, scriptId), _victimGUID()
{
    ASSERT(creature->IsTotem(), "TotemAI: AI assigned to a non-totem creature (%s)!", creature->GetGUID().ToString().c_str());
}

void TotemAI::UpdateAI(uint32 diff)
{
    if (me->ToTotem()->GetTotemType() != TOTEM_ACTIVE)
        return;

    _castCooldown = _castCooldown > diff ? _castCooldown - diff : 0;
    if (_castCooldown)
        return;

    if (!me->IsAlive() || me->IsNonMeleeSpellCast(false))
        return;

    // Search spell
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(me->ToTotem()->GetSpell(), me->GetMap()->GetDifficultyID());
    if (!spellInfo)
        return;

    // Get spell range
    float max_range = spellInfo->GetMaxRange(false);

    // SpellModOp::Range not applied in this place just because not existence range mods for attacking totems

    // pointer to appropriate target if found any
    Unit* victim = !_victimGUID.IsEmpty() ? ObjectAccessor::GetUnit(*me, _victimGUID) : nullptr;

    // Search victim if no, not attackable, or out of range, or friendly (possible in case duel end)
    CanSeeOrDetectExtraArgs const& canSeeOrDetectExtraArgs = CanSeeOrDetectExtraArgs{
        .IgnorePhaseShift = spellInfo->HasAttribute(SPELL_ATTR6_IGNORE_PHASE_SHIFT),
        .IncludeHiddenBySpawnTracking = spellInfo->HasAttribute(SPELL_ATTR8_ALLOW_TARGETS_HIDDEN_BY_SPAWN_TRACKING),
        .IncludeAnyPrivateObject = spellInfo->HasAttribute(SPELL_ATTR0_CU_CAN_TARGET_ANY_PRIVATE_OBJECT)
    };
    if (!victim || !victim->isTargetableForAttack() || !me->IsWithinDistInMap(victim, max_range) || me->IsFriendlyTo(victim) || !me->CanSeeOrDetect(victim, canSeeOrDetectExtraArgs))
    {
        victim = nullptr;
        float extraSearchRadius = max_range > 0.0f ? EXTRA_CELL_SEARCH_RADIUS : 0.0f;
        Trinity::NearestAttackableUnitInObjectRangeCheck u_check(me, me->GetCharmerOrOwnerOrSelf(), max_range);
        // A bot's totem in a dungeon run opens on nothing its owner may not open on (`BotDungeonMgr::OpenAllowed`):
        // the nearest creature the party is not fighting (a boss beside the pack) is passed over.
        Player* const botOwner = me->GetOwner() && BotDoorRows::AsBot(me->GetOwner()) ? me->GetOwner()->ToPlayer() : nullptr;
        if (botOwner)
        {
            auto const check = [&](Unit* unit) { return sBotDungeonMgr->OpenAllowed(botOwner, unit, "totem") && u_check(unit); };
            Trinity::UnitLastSearcher<decltype(check)> checker(me, victim, check);
            Cell::VisitAllObjects(me, checker, max_range + extraSearchRadius);
        }
        else
        {
            Trinity::UnitLastSearcher<Trinity::NearestAttackableUnitInObjectRangeCheck> checker(me, victim, u_check);
            Cell::VisitAllObjects(me, checker, max_range + extraSearchRadius);
        }
    }

    // If have target
    // A bot's totem whose spell is an area that reaches a creature the party is not fighting does not cast it
    // (`BotDungeonMgr::PetAreaAllowed`); it searches again on the next update.
    if (victim && me->GetOwner() && BotDoorRows::AsBot(me->GetOwner()) && !sBotDungeonMgr->PetAreaAllowed(me, spellInfo, victim))
    {
        _victimGUID.Clear();
        victim = nullptr;
    }

    if (victim)
    {
        // remember
        _victimGUID = victim->GetGUID();

        // attack: the totem casts at its owner's casting speed (its haste), and the next cast waits the spell's base
        // cast time at that speed, also when the owner's cast time modifiers (which the totem's casts take through
        // its spell mod owner) make this one instant
        float castingSpeed = 1.0f;
        if (Unit const* owner = me->GetOwner())
            castingSpeed = std::clamp(*owner->m_unitData->ModCastingSpeed, 0.01f, 1.0f);
        me->SetModCastingSpeed(castingSpeed);
        me->CastSpell(victim, me->ToTotem()->GetSpell());
        _castCooldown = spellInfo->CastTimeEntry ? uint32(std::max(0, spellInfo->CastTimeEntry->Base) * castingSpeed) : 0;
    }
    else
        _victimGUID.Clear();
}

void TotemAI::AttackStart(Unit* /*victim*/)
{
}
