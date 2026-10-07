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

#include "ArchaeologyMgr.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "Loot.h"
#include "LootMgr.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellCastRequest.h"
#include "SpellInfo.h"
#include "SpellPackets.h"
#include "SpellScript.h"
#include <any>
#include <optional>
#include <string>
#include <vector>

struct go_archaeology_find : public GameObjectAI
{
    go_archaeology_find(GameObject* gameObject) : GameObjectAI(gameObject) { }

    bool OnGossipHello(Player* player) override
    {
        // Private-object visibility is the first boundary; retain an authoritative owner/token check
        // in case a stale or forced-visible object is used.
        return !player->CanUseArchaeologyFind(me);
    }

    void OnLootStateChanged(uint32 state, Unit* /*unit*/) override
    {
        if (state != GO_JUST_DEACTIVATED)
            return;

        Player* owner = ObjectAccessor::GetPlayer(*me, me->GetOwnerGUID());
        if (!owner)
            return;

        // GO_JUST_DEACTIVATED is not a loot-only signal: GameObject.cpp also sets it when a summoned
        // GO expires (the 2-minute find) or is removed. Only a real loot leaves the find's own loot
        // object behind and emptied; a despawn/expiry has none (or a non-empty one). Reward only the
        // real loot and let the owner release the token + swap a completed site on the others.
        if (Loot* loot = me->GetLootForPlayer(owner); loot && loot->isLooted())
            owner->OnArchaeologyFindLooted(me);
        else
            owner->OnArchaeologyFindExpired(me);
    }
};

// 80451 - Survey
// Archaeology survey: the profession loop lives in Player::HandleArchaeologySurvey; this hook just
// runs it after the survey cast completes for a player caster.
class spell_archaeology_survey : public SpellScript
{
    void HandleAfterCast()
    {
        if (Player* player = GetCaster()->ToPlayer())
            player->HandleArchaeologySurvey();
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_archaeology_survey::HandleAfterCast);
    }
};

// Research project solve spells (one per ResearchProject.db2 entry, bound via spell_script_names)
// Solving = casting the project's own SpellID. The spell's own effect creates the reward item; this
// script validates one DB2-backed resource plan, commits exactly that plan before effects, then
// records the completion and rolls the branch's next project once.
class spell_archaeology_solve : public SpellScript
{
    std::optional<ArchaeologySolvePlan> _solvePlan;
    bool _resourcesConsumed = false;
    bool _completed = false;

    // The instrument a live Solve-button attempt needs (item 361): one line per refusal, naming the
    // exit that refused and every value the request actually carried - each Weight entry, each extra
    // currency cost, each crafting reagent - beside the fragment currency and keystone item this
    // spell's branch expects. Off by default (logger `scripts`, level 2).
    void LogRefusal(char const* gate, Player* player, std::vector<WorldPackets::Spells::SpellWeight> const* weights,
        std::vector<std::pair<int32, int32>> const& currencyCosts, std::vector<std::pair<int32, int32>> const& reagents)
    {
        uint32 fragmentCurrencyId = 0;
        uint32 keystoneItemId = 0;
        sArchaeologyMgr->GetSolveResourceIds(GetSpellInfo()->Id, fragmentCurrencyId, keystoneItemId);

        std::string weightList;
        if (weights)
            for (WorldPackets::Spells::SpellWeight const& weight : *weights)
                weightList += Trinity::StringFormat("[type={} id={} qty={}]", weight.Type, weight.ID, weight.Quantity);

        std::string costList;
        for (std::pair<int32, int32> const& cost : currencyCosts)
            costList += Trinity::StringFormat("[currency={} count={}]", cost.first, cost.second);

        std::string reagentList;
        for (std::pair<int32, int32> const& reagent : reagents)
            reagentList += Trinity::StringFormat("[item={} count={}]", reagent.first, reagent.second);

        TC_LOG_DEBUG("scripts",
            "Spell {}: archaeology solve refused (gate={}, expected fragmentCurrency={} keystoneItem={}, weights={}, currencyCosts={}, reagents={}), player={}",
            GetSpellInfo()->Id, gate, fragmentCurrencyId, keystoneItemId, weightList, costList, reagentList, player->GetGUID().ToString());
    }

    // Item 361 fallback seam: the server-chosen plan, reached only when no plan could be read from
    // the cast at all (a plain /cast, a bot that cannot drive the archaeology UI, or a client plan
    // this port's mapping rejects). It is deliberately one function plus the one call site below, so
    // that reverting it - this function, its call, and ArchaeologyMgr::BuildDefaultSolvePlans -
    // leaves the client payload read untouched, should a live retest show the client path suffices.
    std::optional<ArchaeologySolvePlan> ChooseDefaultPlan(Player* player)
    {
        // The store orders the candidates fragments-first: 45, then 33 + 1 keystone, then
        // 21 + 2 keystones; the first plan the player can actually afford wins.
        for (ArchaeologySolvePlan const& plan : sArchaeologyMgr->BuildDefaultSolvePlans(GetSpellInfo()->Id))
            if (player->CanSolveResearchProject(plan))
                return plan;

        return std::nullopt;
    }

    SpellCastResult CheckCast()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return SPELL_FAILED_DONT_REPORT;

        std::vector<WorldPackets::Spells::SpellWeight> const* weights =
            std::any_cast<std::vector<WorldPackets::Spells::SpellWeight>>(&GetSpell()->m_customArg);

        // The payload a real client's archaeology Solve button sends: it carries no SpellWeight
        // list, only the fragments as an extra currency cost and the keystone as a crafting
        // reagent (item 361).
        std::vector<std::pair<int32, int32>> currencyCosts;
        std::vector<std::pair<int32, int32>> reagents;
        if (SpellCastRequest const* request = player->GetPendingSpellCastRequest())
        {
            for (WorldPackets::Spells::SpellExtraCurrencyCost const& cost : request->CastRequest.ExtraCurrencyCosts)
                if (cost.CurrencyID > 0 && cost.Count > 0)
                    currencyCosts.emplace_back(cost.CurrencyID, cost.Count);

            for (WorldPackets::Spells::SpellCraftingReagent const& reagent : request->CastRequest.CraftingReagents)
            {
                if (reagent.Quantity <= 0)
                    continue;

                if (reagent.Reagent.ItemID && *reagent.Reagent.ItemID > 0)
                    reagents.emplace_back(*reagent.Reagent.ItemID, reagent.Quantity);
                else if (reagent.Reagent.CurrencyID && *reagent.Reagent.CurrencyID > 0)
                    currencyCosts.emplace_back(*reagent.Reagent.CurrencyID, reagent.Quantity);
            }
        }

        if (!_solvePlan)
        {
            // A plan the client sent (item 361: either a SpellWeight list, or the crafting payload
            // the archaeology UI actually sends) is used when the store accepts it. Anything this
            // port's mapping rejects falls through to the server-side choice, so a client that
            // speaks a slightly different dialect still solves instead of refusing silently.
            if (weights)
                _solvePlan = sArchaeologyMgr->BuildSolvePlan(GetSpellInfo()->Id, *weights);

            if (!_solvePlan && (!currencyCosts.empty() || !reagents.empty()))
                _solvePlan = sArchaeologyMgr->BuildSolvePlanFromCraftRequest(GetSpellInfo()->Id, currencyCosts, reagents);

            // Last resort (item 361): only reached when no client plan could be built at all.
            if (!_solvePlan)
                _solvePlan = ChooseDefaultPlan(player);

            if (!_solvePlan)
            {
                bool const clientSentSomething = weights != nullptr || !currencyCosts.empty() || !reagents.empty();
                LogRefusal(clientSentSomething ? "unparseable-rejected" : "empty", player, weights, currencyCosts, reagents);
                return SPELL_FAILED_DONT_REPORT;
            }
        }

        if (!player->CanSolveResearchProject(*_solvePlan))
        {
            LogRefusal("CanSolve-failed", player, weights, currencyCosts, reagents);
            return SPELL_FAILED_DONT_REPORT;
        }

        return SPELL_CAST_OK;
    }

    void HandleOnCast()
    {
        if (_solvePlan)
            if (Player* player = GetCaster()->ToPlayer())
                _resourcesConsumed = player->ConsumeResearchProjectSolveResources(*_solvePlan);
    }

    void GuardEffects(SpellEffIndex effectIndex)
    {
        if (!_resourcesConsumed)
            PreventHitDefaultEffect(effectIndex);
    }

    void HandleAfterCast()
    {
        if (!_resourcesConsumed || _completed || !_solvePlan)
            return;

        if (Player* player = GetCaster()->ToPlayer())
        {
            player->CompleteResearchProjectSolve(*_solvePlan);

            // Rare projects whose client spell carries no create effect (retail grants the
            // reward server-side) draw it from the spell-id-keyed spell_loot_template rows.
            if (!GetSpellInfo()->HasEffect(SPELL_EFFECT_CREATE_ITEM) && !GetSpellInfo()->IsLootCrafting())
                player->AutoStoreLoot(GetSpellInfo()->Id, LootTemplates_Spell, ItemContext::NONE, false, false, true);

            _completed = true;
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_archaeology_solve::CheckCast);
        OnCast += SpellCastFn(spell_archaeology_solve::HandleOnCast);
        OnEffectHitTarget += SpellEffectFn(spell_archaeology_solve::GuardEffects, EFFECT_ALL, SPELL_EFFECT_ANY);
        AfterCast += SpellCastFn(spell_archaeology_solve::HandleAfterCast);
    }
};

void AddSC_archaeology_spell_scripts()
{
    RegisterGameObjectAI(go_archaeology_find);
    RegisterSpellScript(spell_archaeology_survey);
    RegisterSpellScript(spell_archaeology_solve);
}
