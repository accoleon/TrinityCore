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

// The Hard and Nightmare hunts: their unlock and the abilities only their targets have.

#include "ScriptMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "Containers.h"
#include "EventProcessor.h"
#include "Log.h"
#include "Player.h"
#include "Spell.h"
#include "SpellScript.h"

namespace Scripts::QuelThalas::PreyDifficulties
{
enum PreyDifficultyData
{
    ELEMENT_ACCOUNT_UNLOCKED_DIFFICULTY     = 188,
    QUEST_TO_THE_SANCTUM                    = 93086,
    LEVEL_HARD_AND_NIGHTMARE                = 90,

    SPELL_UNLOCK                            = 1271453,  // sets the element to Nightmare
    SPELL_SUPER_SHRINK_RAY                  = 1253183,
    SPELL_VOID_STAR_DAMAGE                  = 1253763,
    SPELL_RADIANT_DAWN_DAMAGE               = 1255627,
    SPELL_UNHOLY_RUPTURE_GROUND             = 1256327
};

constexpr int64 DIFFICULTY_NORMAL = 1;
constexpr int64 DIFFICULTY_NIGHTMARE = 3;

// To the Sanctum! unlocks Normal for the account (its reward spell). Hard and Nightmare come with it at level 90.
class player_prey_difficulties : public PlayerScript
{
public:
    player_prey_difficulties() : PlayerScript("player_prey_difficulties") { }

    void OnLogin(Player* player, bool /*firstLogin*/) override { Unlock(player); }

    void OnLevelChanged(Player* player, uint8 /*oldLevel*/) override { Unlock(player); }

    void OnQuestStatusChange(Player* player, uint32 questId) override
    {
        // the reward spell sets the element to Normal after this call
        if (questId == QUEST_TO_THE_SANCTUM)
            player->m_Events.AddEventAtOffset([player] { Unlock(player); }, 1s);
    }

private:
    static void Unlock(Player* player)
    {
        if (player->GetLevel() < LEVEL_HARD_AND_NIGHTMARE)
            return;

        std::variant<int64, float> const element = player->GetDataElementAccount(ELEMENT_ACCOUNT_UNLOCKED_DIFFICULTY);
        int64 const* unlocked = std::get_if<int64>(&element);
        if (!unlocked || *unlocked < DIFFICULTY_NORMAL || *unlocked >= DIFFICULTY_NIGHTMARE)
            return;

        player->CastSpell(player, SPELL_UNLOCK, true);
        TC_LOG_INFO("server.prey", "Prey hunt: {} unlocks the Hard and Nightmare hunts", player->GetName());
    }
};

// 1253301 - Mini Masher 9000: the second blow lands only on shrunken enemies
class spell_prey_mini_masher_crush : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SUPER_SHRINK_RAY });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        targets.remove_if(Trinity::UnitAuraCheck(false, SPELL_SUPER_SHRINK_RAY));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_prey_mini_masher_crush::FilterTargets, EFFECT_ALL, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 1256267 - Unholy Rupture: the ground around the caster stays corrupted
class spell_prey_unholy_rupture : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_UNHOLY_RUPTURE_GROUND });
    }

    void HandleAfterCast() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_UNHOLY_RUPTURE_GROUND, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_prey_unholy_rupture::HandleAfterCast);
    }
};

// 1253761 - Void Star: its area trigger effect targets enemies and has no destination, the star starts at the caster
class spell_prey_void_star : public SpellScript
{
    static constexpr AreaTriggerCreatePropertiesId VOID_STAR = { 39549, false };

    void HandleAfterCast() const
    {
        AreaTrigger::CreateAreaTrigger(VOID_STAR, GetCaster()->GetPosition(), -1, GetCaster(), nullptr, GetSpell()->m_SpellVisual, GetSpellInfo(), GetSpell());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_prey_void_star::HandleAfterCast);
    }
};

// 1253761 - Void Star (areatrigger 39549): flies out in front of the caster and returns
struct at_prey_void_star : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    static constexpr float DISTANCE = 30.0f;
    static constexpr float SPEED = 12.0f;

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        Unit* caster = at->GetCaster();
        if (!caster)
            return;

        Position const end = caster->GetFirstCollisionPosition(DISTANCE, 0.0f);
        G3D::Vector3 const start(caster->GetPositionX(), caster->GetPositionY(), caster->GetPositionZ());
        G3D::Vector3 const turn(end.GetPositionX(), end.GetPositionY(), end.GetPositionZ());
        if ((turn - start).length() <= 1.0f)
            return;

        std::array<G3D::Vector3, 5> const points = { start, start, turn, start, start };
        at->InitSplines(points, SPEED, false);
    }

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (caster && caster->IsValidAttackTarget(unit))
            caster->CastSpell(unit, SPELL_VOID_STAR_DAMAGE, TRIGGERED_FULL_MASK);
    }

    void OnDestinationReached() override { at->Remove(); }
};

// 1255623 - Radiant Dawn (areatrigger 39751): a wave of light that rolls away in front of the caster
struct at_prey_radiant_dawn : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    static constexpr float DISTANCE = 40.0f;
    static constexpr float SPEED = 6.0f;

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        Unit const* caster = at->GetCaster();
        if (!caster)
            return;

        float const angle = caster->GetOrientation();
        G3D::Vector3 const start(at->GetPositionX(), at->GetPositionY(), at->GetPositionZ());
        G3D::Vector3 const end(start.x + DISTANCE * std::cos(angle), start.y + DISTANCE * std::sin(angle), start.z);
        std::array<G3D::Vector3, 4> const points = { start, start, end, end };
        at->InitSplines(points, SPEED, false);
    }

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (caster && caster->IsValidAttackTarget(unit))
            caster->CastSpell(unit, SPELL_RADIANT_DAWN_DAMAGE, TRIGGERED_FULL_MASK);
    }

    void OnDestinationReached() override { at->Remove(); }
};
}

void AddSC_quel_thalas_prey_difficulties()
{
    using namespace Scripts::QuelThalas::PreyDifficulties;

    new player_prey_difficulties();
    RegisterSpellScript(spell_prey_mini_masher_crush);
    RegisterSpellScript(spell_prey_unholy_rupture);
    RegisterSpellScript(spell_prey_void_star);
    RegisterAreaTriggerAI(at_prey_void_star);
    RegisterAreaTriggerAI(at_prey_radiant_dawn);
}
