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


#include "BotRotationMgr.h"
#include "BotDispelPlanner.h"
#include "BotEnrageRules.h"
#include "BotGatherCapacity.h"
#include "BotInstanceController.h"
#include "BotMgr.h"
#include "BotRotationMgrInternal.h"
#include "CombatManager.h"
#include "ConditionMgr.h"
#include "Creature.h"
#include "Group.h"
#include "Player.h"
#include "SmartScriptMgr.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include <algorithm>
#include <map>

using namespace BotRotationDetail;

namespace
{
    // A death this near counts as coming; a creature that lives longer does not hold a removal back.
    constexpr double ENRAGE_HORIZON_SEC = 60.0;

    /// The spells that take an enrage off only with a talent, which their spell script asks for.
    struct TalentedRemoval { uint32 Spell; uint32 Talent; };
    constexpr TalentedRemoval TALENTED_REMOVALS[] = { { 115078, 450432 } };    // Paralysis: Pressure Points

    /// The enrage on \a creature that a dispel takes off: its stacks (0: none).
    double EnrageStacks(Creature* creature)
    {
        if (BotRotationDsl::DoNotDispelAuraOn(creature, DISPEL_ENRAGE))
            return 0.0;
        double stacks = 0.0;
        for (auto const& entry : creature->GetAppliedAuras())
        {
            SpellInfo const* const info = entry.second->GetBase()->GetSpellInfo();
            if (info->Dispel == DISPEL_ENRAGE && BotDispelPlan::DispelOffers(entry.second->IsPositive(), info->IsPassive(), false))
                stacks += std::max<uint8>(1, entry.second->GetBase()->GetStackAmount());
        }
        return stacks;
    }

    /// The share of its damage one stack of \a creature's enrages adds.
    double EnrageBonus(Creature const* creature)
    {
        double bonus = 0.0;
        for (AuraEffect const* const effect : creature->GetAuraEffectsByType(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE))
            if (effect->GetSpellInfo()->Dispel == DISPEL_ENRAGE)
                bonus = std::max(bonus, effect->GetAmount() / 100.0 / std::max<uint8>(1, effect->GetBase()->GetStackAmount()));
        return bonus;
    }

    /// The spells \a member's rotation takes an enrage off with (its `enrage_target` rows).
    std::vector<uint32> EnrageRowsOf(Player* member)
    {
        std::vector<uint32> out;
        BotRotationDsl::Program const* const program = RotationProgramOf(member);
        if (!program)
            return out;
        for (BotRotationDsl::Rule const& rule : program->Rules())
        {
            uint32 const spell = rule.Action.SpellId;
            if (!spell || !rule.Action.TargetExpr || !ExprReferencesGate(*rule.Action.TargetExpr, BotRotationDsl::G_EnrageTarget)
                || !member->HasSpell(spell) || std::find(out.begin(), out.end(), spell) != out.end())
                continue;
            if (std::none_of(std::begin(TALENTED_REMOVALS), std::end(TALENTED_REMOVALS),
                [&](TalentedRemoval const& removal) { return removal.Spell == spell && !member->HasSpell(removal.Talent); }))
                out.push_back(spell);
        }
        return out;
    }

    /// Whose global cooldown costs the party least: a damage dealer whose spell deals damage as well, the tank, a damage dealer, the healer.
    uint32 RemovalOrder(Player* member, SpellInfo const* info)
    {
        if (sBotRotationMgr->IsPartyHealer(member))
            return 3;
        if (member->GetPrimarySpecializationEntry() && member->GetPrimarySpecializationEntry()->GetRole() == ChrSpecializationRole::Tank)
            return 1;
        return info->HasEffect(SPELL_EFFECT_SCHOOL_DAMAGE) ? 0 : 2;
    }

    struct EnrageView
    {
        struct Mine { Player* Member; uint32 Spell; };
        std::vector<Creature*> Units;                   // of Bearers
        std::vector<BotEnrageRules::Bearer> Bearers;
        std::vector<Mine> Spells;                       // of Removers
        std::vector<BotEnrageRules::Remover> Removers;
    };

    /// The enemies in combat with \a bot's party that carry an enrage or get one from a death near them, and who can take it off.
    /// \a carried: nothing is read further while no enemy carries one.
    EnrageView LookAtEnrages(Player* bot, bool carried)
    {
        EnrageView view;
        std::vector<Player*> members;
        if (Group* const group = bot->GetGroup())
        {
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource())
                    if (member->IsInWorld() && member->GetMap() == bot->GetMap() && member->IsAlive())
                        members.push_back(member);
        }
        else
            members.push_back(bot);

        std::vector<Creature*> enemies;
        std::vector<double> stacks;
        bool any = false;
        for (Player* const member : members)
            for (auto const& [guid, reference] : member->GetCombatManager().GetPvECombatRefs())
            {
                Unit* const other = reference->GetOther(member);
                Creature* const creature = other ? other->ToCreature() : nullptr;
                if (!creature || !creature->IsAlive() || creature->IsFriendlyTo(bot) || std::find(enemies.begin(), enemies.end(), creature) != enemies.end())
                    continue;
                enemies.push_back(creature);
                stacks.push_back(EnrageStacks(creature));
                any = any || stacks.back() > 0.0;
            }
        if (enemies.empty() || (carried && !any))
            return view;

        double const perCreature = BotGatherCapacity::DamagePerCreature(bot, members, enemies.size());
        auto const life = [&](Creature const* creature) { return perCreature > 0.0 ? double(creature->GetHealth()) / perCreature : ENRAGE_HORIZON_SEC; };
        std::vector<std::vector<BotEnrageRules::DeathEnrage>> gives;
        for (Creature const* const creature : enemies)
            gives.push_back(sBotRotationMgr->DeathEnrages(creature->GetEntry()));
        for (std::size_t i = 0; i < enemies.size(); ++i)
        {
            BotEnrageRules::Bearer bearer;
            bearer.Stacks = stacks[i];
            bearer.LifeSec = life(enemies[i]);
            bearer.Bonus = stacks[i] > 0.0 ? EnrageBonus(enemies[i]) : 0.0;
            for (std::size_t j = 0; j < enemies.size(); ++j)
                if (j != i)
                    for (BotEnrageRules::DeathEnrage const& enrage : gives[j])
                        if (enrage.Strengthens(enemies[i]->GetEntry()) && enemies[i]->GetExactDist(enemies[j]) <= enrage.RadiusYd && life(enemies[j]) <= ENRAGE_HORIZON_SEC)
                        {
                            bearer.ComingSec.push_back(life(enemies[j]));
                            bearer.Bonus = std::max(bearer.Bonus, enrage.Bonus);
                        }
            if (bearer.Stacks <= 0.0 && bearer.ComingSec.empty())
                continue;
            view.Units.push_back(enemies[i]);
            view.Bearers.push_back(std::move(bearer));
        }
        if (view.Bearers.empty())
            return view;

        for (Player* const member : members)
            for (uint32 const spell : EnrageRowsOf(member))
            {
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
                if (!info)
                    continue;
                BotEnrageRules::Remover remover;
                remover.ReadySec = ReadyInMs(member, info) / 1000.0;
                remover.CooldownSec = SpellRecoveryMs(info, member) / 1000.0;
                remover.Order = RemovalOrder(member, info);
                float const range = info->GetMaxRange(false, member);
                for (std::size_t i = 0; i < view.Units.size(); ++i)
                    if ((range > NOMINAL_MELEE_RANGE ? member->IsWithinCombatRange(view.Units[i], range) : member->IsWithinMeleeRange(view.Units[i]))
                        && member->IsWithinLOSInMap(view.Units[i]))
                        remover.Reach.push_back(i);
                view.Spells.push_back({ member, spell });
                view.Removers.push_back(std::move(remover));
            }
        return view;
    }
}

std::vector<BotEnrageRules::DeathEnrage> BotRotationMgr::DeathEnrages(uint32 entry) const
{
    std::vector<BotEnrageRules::DeathEnrage> out;
    for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE))
    {
        if (holder.event.type != SMART_EVENT_DEATH || holder.action.type != SMART_ACTION_CAST)
            continue;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(holder.action.cast.spell, DIFFICULTY_NONE);
        if (!info || info->Dispel != DISPEL_ENRAGE)
            continue;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsAura(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE) || effect.CalcValue() <= 0)
                continue;
            BotEnrageRules::DeathEnrage enrage;
            enrage.Spell = info->Id;
            enrage.Bonus = effect.CalcValue() / 100.0;
            enrage.RadiusYd = std::max(effect.CalcRadius(nullptr, SpellTargetIndex::TargetA).Max, effect.CalcRadius(nullptr, SpellTargetIndex::TargetB).Max);
            if (effect.ImplicitTargetConditions)
                for (Condition const& condition : *effect.ImplicitTargetConditions)
                    if ((condition.ConditionType == CONDITION_OBJECT_ENTRY_GUID || condition.ConditionType == CONDITION_OBJECT_ENTRY_GUID_LEGACY)
                        && !condition.NegativeCondition && condition.ConditionValue2)
                        enrage.Entries.push_back(condition.ConditionValue2);
            out.push_back(std::move(enrage));
            break;
        }
    }
    return out;
}

std::vector<double> BotRotationMgr::DeathRages(std::vector<Creature*> const& creatures, bool carried) const
{
    std::vector<double> out(creatures.size(), 0.0);
    std::map<uint32, std::vector<BotEnrageRules::DeathEnrage>> gives;
    for (Creature const* const creature : creatures)
        if (auto const [itr, fresh] = gives.try_emplace(creature->GetEntry()); fresh)
            itr->second = DeathEnrages(creature->GetEntry());
    for (std::size_t i = 0; i < creatures.size(); ++i)
    {
        for (Creature const* const giver : creatures)
            if (!carried && giver != creatures[i] && giver->IsAlive())
                for (BotEnrageRules::DeathEnrage const& enrage : gives[giver->GetEntry()])
                    if (enrage.Strengthens(creatures[i]->GetEntry()) && creatures[i]->GetExactDist(giver) <= enrage.RadiusYd)
                        out[i] += enrage.Bonus;
        out[i] += EnrageStacks(creatures[i]) * EnrageBonus(creatures[i]);
    }
    return out;
}

std::vector<BotEnrageRules::Remover> BotRotationMgr::EnrageRemovers(std::vector<Player*> const& members) const
{
    std::vector<BotEnrageRules::Remover> out;
    for (Player* const member : members)
        if (member->IsAlive())
            for (uint32 const spell : EnrageRowsOf(member))
                if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE))
                    out.push_back({ ReadyInMs(member, info) / 1000.0, SpellRecoveryMs(info, member) / 1000.0, RemovalOrder(member, info), {} });
    return out;
}

Unit* BotRotationMgr::EnrageTarget(Player* bot, uint32 spell) const
{
    EnrageView const view = LookAtEnrages(bot, true);
    if (view.Removers.empty())
        return nullptr;
    std::vector<std::size_t> const taken = BotEnrageRules::Assign(view.Bearers, view.Removers);
    for (std::size_t r = 0; r < taken.size(); ++r)
        if (taken[r] != BotEnrageRules::NOBODY && view.Spells[r].Member == bot && view.Spells[r].Spell == spell)
            return view.Units[taken[r]];
    return nullptr;
}

bool BotRotationMgr::KeptForEnrage(Player* bot, uint32 spell) const
{
    std::vector<uint32> const own = EnrageRowsOf(bot);
    if (std::find(own.begin(), own.end(), spell) == own.end())
        return false;
    EnrageView const view = LookAtEnrages(bot, false);
    return BotEnrageRules::Kept(view.Bearers, std::size_t(std::count_if(view.Removers.begin(), view.Removers.end(),
        [](BotEnrageRules::Remover const& remover) { return remover.ReadySec <= 0.0; })));
}

int32 BotRotationMgr::EnrageSurgeMs(Player* bot, float pct) const
{
    EnrageView const view = LookAtEnrages(bot, false);
    std::vector<BotEnrageRules::Bearer> atBot;
    for (std::size_t i = 0; i < view.Units.size(); ++i)
        if (view.Units[i]->GetVictim() == bot)
            atBot.push_back(view.Bearers[i]);
    double const sec = BotEnrageRules::SurgeSec(atBot, pct / 100.0);
    return sec < 0.0 ? -1 : int32(sec * 1000.0);
}
