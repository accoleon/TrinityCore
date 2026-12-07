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

#include "Player.h"
#include "ScriptMgr.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"

enum ArcanePruning
{
    SPELL_SEARCHING_THROUGH_BAG         = 371692, // client data: DESTROY_ITEM 191953 Bag of Helpful Goods + CREATE_ITEM 191952 Ley Scepter
};

// 377942 - Searching Through Bag (DNT) (Bag of Helpful Goods 191953, force-cast by 396627)
// A 5 s channel whose periodic dummy only scatters visuals; when the channel runs its full duration the searcher
// finds the Ley Scepter: Searching Through Bag 371692 takes the bag and creates the scepter. DB2 has no effect that
// links the channel to 371692.
class spell_azure_span_searching_through_bag : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SEARCHING_THROUGH_BAG });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        GetTarget()->CastSpell(GetTarget(), SPELL_SEARCHING_THROUGH_BAG, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringAura(GetEffect(EFFECT_0)));
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_azure_span_searching_through_bag::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 371689 - Ley Scepter (Ley Scepter 191952)
// The scepter channels 5 s into an Arcane Distortation (North 188858, East 192721); a channel that runs its full
// duration repairs that field and credits the caster with the distortion's own entry, the creature its quest
// objective names. DB2 has no kill credit effect on the scepter's spells.
class spell_azure_span_ley_scepter : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Player* player = Object::ToPlayer(GetCaster());
        Creature* distortion = GetTarget()->ToCreature();
        if (!player || !distortion)
            return;

        player->KilledMonsterCredit(distortion->GetEntry(), distortion->GetGUID());
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_azure_span_ley_scepter::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_zone_the_azure_span()
{
    RegisterSpellScript(spell_azure_span_searching_through_bag);
    RegisterSpellScript(spell_azure_span_ley_scepter);
}
