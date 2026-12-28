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


#include "Creature.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include <vector>

namespace Scripts::QuelThalas::Harandar::ColorsBornAnew
{
namespace Creatures
{
    static constexpr uint32 WitheredPlant = 255723;
}

// The spell's description: "Pull the vine 11 yards to uproot the plant".
static constexpr float PullDistance = 11.0f;
static constexpr float SearchDistance = 60.0f;

// 1266106 - Uprooting
// The player holds the plant's vine, slowed, and pulls the plant out by walking away from it. Letting go leaves the plant.
class spell_harandar_uprooting : public AuraScript
{
    Creature* FindHeldPlant(Player* player) const
    {
        std::vector<Creature*> plants;
        FindCreatureOptions options;
        options.CreatureId = Creatures::WitheredPlant;
        options.AuraSpellId = GetId();
        player->GetCreatureListWithOptionsInGrid(plants, SearchDistance, options);
        for (Creature* plant : plants)
            if (plant->HasAura(GetId(), GetCasterGUID()))
                return plant;
        return nullptr;
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        PreventDefaultAction();

        Player* player = GetTarget()->ToPlayer();
        Creature* plant = player ? FindHeldPlant(player) : nullptr;
        if (!plant)
        {
            Remove();
            return;
        }

        if (player->GetExactDist2d(plant) < PullDistance)
            return;

        player->KilledMonsterCredit(Creatures::WitheredPlant, plant->GetGUID());
        plant->DespawnOrUnsummon();
        Remove();
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Player* player = GetTarget()->ToPlayer())
            if (Creature* plant = FindHeldPlant(player))
                plant->RemoveAurasDueToSpell(GetId(), GetCasterGUID());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_harandar_uprooting::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_harandar_uprooting::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};
}

void AddSC_harandar_colors_born_anew()
{
    using namespace Scripts::QuelThalas::Harandar::ColorsBornAnew;

    RegisterSpellScript(spell_harandar_uprooting);
}
