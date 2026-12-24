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

#include "ScriptMgr.h"
#include "SpellScript.h"
#include "Unit.h"

namespace Scripts::QuelThalas::Harandar::TheFrenziedMarch
{
static constexpr uint32 MapHarandar = 2694;
static constexpr float RootwayRange = 50.0f;

// The Emergency Rootway in The Den
static constexpr Position RootwayInTheDen = { -281.0f, -458.0f, 934.1f };
// Beside Orweyna and Halduron Brightwing at the edge of Lightbloom Lash'ra
static constexpr Position LightbloomLashra = { 6431.6f, -5731.9f, 256.9f, 1.8598f };

// 1234985 - Teleport
// Both Eversong Rootways cast this spell. The one in The Den leads to Lightbloom Lash'ra, the other one to the destination in the database.
class spell_harandar_eversong_rootway : public SpellScript
{
    void SetDest(SpellDestination& dest)
    {
        Unit const* caster = GetCaster();
        if (caster->GetMapId() == MapHarandar && caster->IsInDist(RootwayInTheDen, RootwayRange))
            dest.Relocate(LightbloomLashra);
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_harandar_eversong_rootway::SetDest, EFFECT_0, TARGET_DEST_DB);
    }
};
}

void AddSC_harandar_the_frenzied_march()
{
    using namespace Scripts::QuelThalas::Harandar::TheFrenziedMarch;

    RegisterSpellScript(spell_harandar_eversong_rootway);
}
