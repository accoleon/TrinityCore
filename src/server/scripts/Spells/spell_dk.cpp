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

/*
 * Scripts for spells with SPELLFAMILY_DEATHKNIGHT and SPELLFAMILY_GENERIC spells used by deathknight players.
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "spell_dk_".
 */

#include "ScriptMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "CellImpl.h"
#include "Containers.h"
#include "FrostDeathKnightRules.h"
#include "GatheredHitRules.h"
#include "GridNotifiersImpl.h"
#include "BloodDeathKnightRules.h"
#include "GameTime.h"
#include "Item.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "Pet.h"
#include "ScriptedCreature.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include <algorithm>
#include <array>
#include <numeric>

enum DeathKnightSpells
{
    SPELL_DK_ANTI_MAGIC_BARRIER                 = 205727,
    SPELL_DK_ARMY_FLESH_BEAST_TRANSFORM         = 127533,
    SPELL_DK_ARMY_GEIST_TRANSFORM               = 127534,
    SPELL_DK_ARMY_NORTHREND_SKELETON_TRANSFORM  = 127528,
    SPELL_DK_ARMY_SKELETON_TRANSFORM            = 127527,
    SPELL_DK_ARMY_SPIKED_GHOUL_TRANSFORM        = 127525,
    SPELL_DK_ARMY_SUPER_ZOMBIE_TRANSFORM        = 127526,
    SPELL_DK_BLINDING_SLEET_SLOW                = 317898,
    SPELL_DK_BLOOD                              = 137008,
    SPELL_DK_BLOODDRINKER_DEBUFF                = 458687,
    SPELL_DK_BLOOD_BOND_PERIODIC                = 1267044,
    SPELL_DK_BLOOD_BOND_TALENT                  = 1267028,
    SPELL_DK_BLOOD_BOND_GHOUL_HEALTH_PCT        = 1267032,
    SPELL_DK_BLOOD_BOND_PLAYER_HEAL_PCT         = 1277365,
    SPELL_DK_BLOOD_DRAW_DEBUFF                  = 374609,
    SPELL_DK_BLOOD_PLAGUE                       = 55078,
    SPELL_DK_BLOOD_SHIELD_ABSORB                = 77535,
    SPELL_DK_BLOOD_SOAKED_GROUND                = 434033,
    SPELL_DK_BLOOD_SOAKED_GROUND_BUFF           = 434034,
    SPELL_DK_BLOOD_SHIELD_MASTERY               = 77513,
    SPELL_DK_BLOODY_FORTITUDE                   = 434136,
    SPELL_DK_BONE_COLLECTOR                     = 458572,
    SPELL_DK_BONE_SHIELD                        = 195181,
    SPELL_DK_BREATH_OF_SINDRAGOSA               = 152279,
    SPELL_DK_BRITTLE_DEBUFF                     = 374557,
    SPELL_DK_CLEAVING_STRIKES                   = 316916,
    SPELL_DK_CORPSE_EXPLOSION_TRIGGERED         = 43999,
    SPELL_DK_CRIMSON_SCOURGE_BUFF               = 81141,
    SPELL_DK_DARK_SIMULACRUM_BUFF               = 77616,
    SPELL_DK_DARK_SIMULACRUM_SPELLPOWER_BUFF    = 94984,
    SPELL_DK_DEATH_AND_DECAY                    = 43265,
    SPELL_DK_DEATH_AND_DECAY_DAMAGE             = 52212,
    SPELL_DK_DEATH_AND_DECAY_INCREASE_TARGETS   = 188290,
    SPELL_DK_DEATH_COIL_DAMAGE                  = 47632,
    SPELL_DK_DEATH_GRIP_DUMMY                   = 243912,
    SPELL_DK_DEATH_GRIP_JUMP                    = 49575,
    SPELL_DK_DEATH_GRIP_TAUNT                   = 51399,
    SPELL_DK_DEATH_STRIKE_ENABLER               = 89832, // Server Side
    SPELL_DK_DEATH_STRIKE_HEAL                  = 45470,
    SPELL_DK_DEATH_STRIKE_OFFHAND               = 66188,
    SPELL_DK_FROST                              = 137006,
    SPELL_DK_FROST_FEVER                        = 55095,
    SPELL_DK_FROST_SCYTHE                       = 207230,
    SPELL_DK_FROST_SHIELD                       = 207203,
    SPELL_DK_GHOUL_BIRTH                        = 1217759,
    SPELL_DK_GLYPH_OF_FOUL_MENAGERIE            = 58642,
    SPELL_DK_GLYPH_OF_THE_GEIST                 = 58640,
    SPELL_DK_GLYPH_OF_THE_SKELETON              = 146652,
    SPELL_DK_GOREFIENDS_GRASP                   = 108199,
    SPELL_DK_GRIP_OF_THE_DEAD_TALENT            = 273952,
    SPELL_DK_GRIP_OF_THE_DEAD_PERIODIC          = 273980,
    SPELL_DK_GRIP_OF_THE_DEAD_SNARE_AMOUNT      = 273984,
    SPELL_DK_GRIP_OF_THE_DEAD_SNARE             = 273977,
    SPELL_DK_HEARTBREAKER_ENERGIZE              = 210738,
    SPELL_DK_HEARTBREAKER_TALENT                = 221536,
    SPELL_DK_HEMOSTASIS                         = 273947,
    SPELL_DK_ICE_PRISON_ROOT                    = 454787,
    SPELL_DK_ICE_PRISON_TALENT                  = 454786,
    SPELL_DK_ICEBOUND_FORTITUDE                 = 48792,
    SPELL_DK_KILLING_MACHINE_PROC               = 51124,
    SPELL_DK_LESSER_GHOUL_BUFF                  = 1254252,
    SPELL_DK_LESSER_GHOUL_SUMMON                = 275430,
    SPELL_DK_MARK_OF_BLOOD_HEAL                 = 206945,
    SPELL_DK_NECROSIS_EFFECT                    = 216974,
    SPELL_DK_OBLITERATION                       = 281238,
    SPELL_DK_OBLITERATION_RUNE_ENERGIZE         = 281327,
    SPELL_DK_PILLAR_OF_FROST                    = 51271,
    SPELL_DK_RAISE_DEAD_SUMMON                  = 52150,
    SPELL_DK_RAISE_DEAD_MARKER                  = 1242866,
    SPELL_DK_REAPER_OF_SOULS_PROC               = 469172,
    SPELL_DK_RECENTLY_USED_DEATH_STRIKE         = 180612,
    SPELL_DK_RUNE_OF_SANGUINATION               = 326801,
    SPELL_DK_RUNE_OF_SANGUINATION_SATIATED      = 326809,
    SPELL_DK_RUNIC_CORRUPTION                   = 51460,
    SPELL_DK_RUNIC_POWER_ENERGIZE               = 49088,
    SPELL_DK_RUNIC_RETURN                       = 61258,
    SPELL_DK_SANGUINE_GROUND_TALENT             = 391458,
    SPELL_DK_SANGUINE_GROUND                    = 391459,
    SPELL_DK_SLUDGE_BELCHER                     = 207313,
    SPELL_DK_SLUDGE_BELCHER_SUMMON              = 212027,
    SPELL_DK_SMOTHERING_OFFENSE                 = 435005,
    SPELL_DK_SOUL_REAPER                        = 343294,
    SPELL_DK_SOUL_REAPER_DAMAGE                 = 343295,
    SPELL_DK_SUBDUING_GRASP_DEBUFF              = 454824,
    SPELL_DK_SUBDUING_GRASP_TALENT              = 454822,
    SPELL_DK_UNHOLY                             = 137007,
    SPELL_DK_UNHOLY_VIGOR                       = 196263,
    SPELL_DK_UNHOLY_BOND                        = 374261,
    SPELL_DK_VAMPIRIC_BLOOD                     = 55233,
    SPELL_DK_VESTIGIAL_SHELL_TALENT             = 454851,
    SPELL_DK_VESTIGIAL_SHELL                    = 454863,
    SPELL_DH_VORACIOUS_LEECH                    = 274009,
    SPELL_DH_VORACIOUS_TALENT                   = 273953
};

enum Misc
{
    NPC_DK_DANCING_RUNE_WEAPON                  = 27893,
    NPC_DK_LESSER_GHOUL                         = 237409
};

// 70656 - Advantage (T10 4P Melee Bonus)
class spell_dk_advantage_t10_4p : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        if (Unit* caster = eventInfo.GetActor())
        {
            Player* player = caster->ToPlayer();
            if (!player  || caster->GetClass() != CLASS_DEATH_KNIGHT)
                return false;

            return !player->GetRunesState();
        }

        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_advantage_t10_4p::CheckProc);
    }
};

// 48707 - Anti-Magic Shell
class spell_dk_anti_magic_shell : public AuraScript
{
public:
    spell_dk_anti_magic_shell()
    {
        absorbPct = 0;
        maxHealth = 0;
        absorbedAmount = 0;
    }

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DK_RUNIC_POWER_ENERGIZE })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 }, { SPELL_DK_ANTI_MAGIC_BARRIER, EFFECT_2 } });
    }

    bool Load() override
    {
        absorbPct = GetEffectInfo(EFFECT_1).CalcValue(GetCaster());
        maxHealth = GetCaster()->GetMaxHealth();
        absorbedAmount = 0;
        return true;
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        amount = CalculatePct(maxHealth, absorbPct);

        if (AuraEffect* const antiMagicBarrier = GetCaster()->GetAuraEffect(SPELL_DK_ANTI_MAGIC_BARRIER, EFFECT_2))
            AddPct(amount, antiMagicBarrier->GetAmount());

        if (Player const* player = GetUnitOwner()->ToPlayer())
            AddPct(amount, player->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_DONE) + player->GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY));
    }

    // The shell absorbs what a spell deals and keeps harmful auras off; it sends no spell back.
    void CalculateReflect(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated)
    {
        amount = 0;
        canBeRecalculated = false;
    }

    void Trigger(AuraEffect* aurEff, DamageInfo& /*dmgInfo*/, uint32& absorbAmount)
    {
        absorbedAmount += absorbAmount;

        CastSpellExtraArgs args(aurEff);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, CalculatePct(absorbAmount, UI64LIT(2) * absorbAmount * 100 / maxHealth));
        GetTarget()->CastSpell(GetTarget(), SPELL_DK_RUNIC_POWER_ENERGIZE, args);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_anti_magic_shell::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_anti_magic_shell::CalculateReflect, EFFECT_4, SPELL_AURA_REFLECT_SPELLS);
        AfterEffectAbsorb += AuraEffectAbsorbFn(spell_dk_anti_magic_shell::Trigger, EFFECT_0);
    }

private:
    SpellEffectValue absorbPct;
    uint64 maxHealth;
    uint32 absorbedAmount;
};

// 195182 - Marrowrend
// 195292 - Death's Caress
class spell_dk_apply_bone_shield : public SpellScript
{
public:
    explicit spell_dk_apply_bone_shield(SpellEffIndex effIndex) : _effIndex(effIndex) { }

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DK_BONE_SHIELD })
            && ValidateSpellEffect({ { spellInfo->Id, _effIndex } })
            && spellInfo->GetEffect(_effIndex).CalcBaseValue(nullptr, nullptr, 0, 0) <= SpellEffectValue(sSpellMgr->AssertSpellInfo(SPELL_DK_BONE_SHIELD, DIFFICULTY_NONE)->StackAmount);
    }

    void HandleHitTarget(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        for (int32 i = 0; i < GetEffectValueAsInt(); ++i)
            caster->CastSpell(caster, SPELL_DK_BONE_SHIELD, CastSpellExtraArgs()
                .SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
                .SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_dk_apply_bone_shield::HandleHitTarget, _effIndex, SPELL_EFFECT_DUMMY);
    }

private:
    SpellEffIndex _effIndex;
};

static uint32 const ArmyTransforms[]
{
    SPELL_DK_ARMY_FLESH_BEAST_TRANSFORM,
    SPELL_DK_ARMY_GEIST_TRANSFORM,
    SPELL_DK_ARMY_NORTHREND_SKELETON_TRANSFORM,
    SPELL_DK_ARMY_SKELETON_TRANSFORM,
    SPELL_DK_ARMY_SPIKED_GHOUL_TRANSFORM,
    SPELL_DK_ARMY_SUPER_ZOMBIE_TRANSFORM
};

// One Lesser Ghoul 1294026 of the Army of the Dead 42650 cast, queued on the caster's own event queue
class DKArmyGhoulEvent : public BasicEvent
{
    static constexpr uint32 SPELL_LESSER_GHOUL = 1294026;

public:
    DKArmyGhoulEvent(Unit* caster, uint32 index, uint32 total) : _caster(caster), _index(index), _total(total) { }

    bool Execute(uint64 /*time*/, uint32 /*diff*/) override
    {
        if (!_index)
        {
            if (sLog->ShouldLog("spells.dk", LOG_LEVEL_DEBUG))
            {
                std::list<TempSummon*> ghouls;
                _caster->GetAllMinionsByEntry(ghouls, NPC_DK_LESSER_GHOUL);
                uint32 attacking = 0;
                std::string victims;
                for (TempSummon* ghoul : ghouls)
                    if (Unit* target = ghoul->GetVictim())
                    {
                        ++attacking;
                        if (victims.find(target->GetName()) == std::string::npos)
                            victims += target->GetName() + ";";
                    }
                TC_LOG_DEBUG("spells.dk", "Army of the Dead: {} {} creature {} out, {} attacking: {}", _caster->GetName(), ghouls.size(),
                    uint32(NPC_DK_LESSER_GHOUL), attacking, victims);
            }
            return true;
        }

        if (!_caster->IsAlive())
            return true;

        SpellCastResult result = _caster->CastSpell(_caster, SPELL_LESSER_GHOUL, CastSpellExtraArgs(TRIGGERED_FULL_MASK));

        // The ghoul is a defensive guardian: PetAI gives it a target only when the owner next deals damage (PetAI::OwnerAttacked),
        // so every idle ghoul is sent at the caster's victim, or at its selected hostile target when it is not swinging.
        Unit* victim = _caster->GetVictim();
        if (!victim)
            if (Player* player = _caster->ToPlayer())
                if (Unit* selected = player->GetSelectedUnit())
                    if (selected->IsAlive() && _caster->IsValidAttackTarget(selected))
                        victim = selected;

        std::list<TempSummon*> ghouls;
        _caster->GetAllMinionsByEntry(ghouls, NPC_DK_LESSER_GHOUL);
        uint32 sent = 0;
        if (victim)
            for (TempSummon* ghoul : ghouls)
                if (ghoul->IsAlive() && !ghoul->GetVictim() && ghoul->IsAIEnabled())
                {
                    ghoul->AI()->AttackStart(victim);
                    ++sent;
                }

        TC_LOG_DEBUG("spells.dk", "Army of the Dead: {} summoned {}/{} {} result {}, {} creature {} out, victim {}, {} sent", _caster->GetName(),
            _index, _total, SPELL_LESSER_GHOUL, uint32(result), ghouls.size(), uint32(NPC_DK_LESSER_GHOUL), victim ? victim->GetName() : "none", sent);
        return true;
    }

private:
    Unit* _caster;
    uint32 _index;
    uint32 _total;
};

// 42650 - Army of the Dead: with the Forbidden Knowledge talent 1242158 known, the cast opens the Forbidden Knowledge window 1242223 (its effects link
// 1242218, Epidemic 207317 -> Graveyard 383269, and 1242175, Death Coil 47541 -> Necrotic Coil 1242174). No DB2 effect triggers 1242223.
class spell_dk_army_of_the_dead : public SpellScript
{
    static constexpr uint32 SPELL_FORBIDDEN_KNOWLEDGE_TALENT = 1242158;
    static constexpr uint32 SPELL_FORBIDDEN_KNOWLEDGE_BUFF = 1242223;
    static constexpr uint32 SPELL_LESSER_GHOUL = 1294026;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FORBIDDEN_KNOWLEDGE_TALENT, SPELL_FORBIDDEN_KNOWLEDGE_BUFF, SPELL_LESSER_GHOUL });
    }

    // Effect 0 base value Lesser Ghouls, one every 500 ms
    void HandleSummonGhouls()
    {
        Unit* caster = GetCaster();
        int32 count = GetEffectInfo(EFFECT_0).CalcValue(caster);
        for (int32 i = 1; i <= count; ++i)
            caster->m_Events.AddEventAtOffset(new DKArmyGhoulEvent(caster, i, count), std::chrono::milliseconds(500 * (i - 1)));
        // Index 0: one report line 3 s after the last summon, of the ghouls that attack
        caster->m_Events.AddEventAtOffset(new DKArmyGhoulEvent(caster, 0, count), std::chrono::milliseconds(500 * count + 3000));
    }

    void HandleForbiddenKnowledge()
    {
        Unit* caster = GetCaster();
        if (!caster->HasAura(SPELL_FORBIDDEN_KNOWLEDGE_TALENT))
            return;

        caster->CastSpell(caster, SPELL_FORBIDDEN_KNOWLEDGE_BUFF, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
        TC_LOG_DEBUG("spells.dk", "Army of the Dead: {} spell {} Forbidden Knowledge {} applied {}",
            caster->GetName(), GetSpellInfo()->Id, SPELL_FORBIDDEN_KNOWLEDGE_BUFF, caster->HasAura(SPELL_FORBIDDEN_KNOWLEDGE_BUFF) ? 1 : 0);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_army_of_the_dead::HandleSummonGhouls);
        AfterCast += SpellCastFn(spell_dk_army_of_the_dead::HandleForbiddenKnowledge);
    }
};

// 127517 - Army Transform
/// 6.x, does this belong here or in spell_generic? where do we cast this? sniffs say this is only cast when caster has glyph of foul menagerie.
class spell_dk_army_transform : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_GLYPH_OF_FOUL_MENAGERIE });
    }

    bool Load() override
    {
        return GetCaster()->IsGuardian();
    }

    SpellCastResult CheckCast()
    {
        if (Unit* owner = GetCaster()->GetOwner())
            if (owner->HasAura(SPELL_DK_GLYPH_OF_FOUL_MENAGERIE))
                return SPELL_CAST_OK;

        return SPELL_FAILED_SPELL_UNAVAILABLE;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetCaster(), Trinity::Containers::SelectRandomContainerElement(ArmyTransforms), true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dk_army_transform::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_dk_army_transform::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1217740 - Birth (used by ghoul on spawn)
class spell_dk_birth : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_GHOUL_BIRTH, SPELL_DK_BLOOD_BOND_TALENT, SPELL_DK_BLOOD_BOND_PERIODIC });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* owner = GetCaster()->GetOwner();

        CastSpellExtraArgs args;
        args.TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR;
        args.TriggeringSpell = GetSpell();

        caster->CastSpell(caster, SPELL_DK_GHOUL_BIRTH, args);

        if (owner->HasAura(SPELL_DK_BLOOD_BOND_TALENT))
            caster->CastSpell(caster, SPELL_DK_BLOOD_BOND_PERIODIC, args);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_birth::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 207167 - Blinding Sleet
class spell_dk_blinding_sleet : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_BLINDING_SLEET_SLOW });
    }

    void HandleOnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE)
            GetTarget()->CastSpell(GetTarget(), SPELL_DK_BLINDING_SLEET_SLOW, true);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_blinding_sleet::HandleOnRemove, EFFECT_0, SPELL_AURA_MOD_CONFUSE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 206931 - Blooddrinker
class spell_dk_blooddrinker : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_BLOODDRINKER_DEBUFF });
    }

    void AfterRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        if (Unit* caster = GetCaster())
            caster->CastSpell(GetTarget(), SPELL_DK_BLOODDRINKER_DEBUFF, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = aurEff
            });
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_blooddrinker::AfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_LEECH, AURA_EFFECT_HANDLE_REAL);
    }
};

static std::vector<Unit*> DancingRuneWeapons(Unit const* owner, uint32 summonSpell);
static void RuneWeaponsRepeat(Unit* caster, Spell* spell, Unit* struck, double hit);

// 50842 - Blood Boil
class spell_dk_blood_boil : public SpellScript
{
    static constexpr uint32 SPELL_HEMOSTASIS_TALENT = 273946;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_BLOOD_PLAGUE, SPELL_DK_HEMOSTASIS });
    }

    void HandleEffect()
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DK_BLOOD_PLAGUE, true);
    }

    // The echo is a triggered cast, which procs nothing: Hemostasis and the rune weapons answer it here as they do the cast.
    void HandleEcho()
    {
        if (!IsEcho())
            return;
        Unit* caster = GetCaster();
        if (caster->HasAura(SPELL_HEMOSTASIS_TALENT))
            caster->CastSpell(caster, SPELL_DK_HEMOSTASIS, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        if (GetHitDamage() > 0)
            RuneWeaponsRepeat(caster, GetSpell(), GetHitUnit(), GetHitDamage());
    }

    bool IsEcho() const { return GetSpell()->m_customArg.has_value(); }

    void RememberBoilingPoint()
    {
        _empowered = GetCaster()->HasAura(SPELL_BOILING_POINT);
    }

    // An empowered Blood Boil spends the buff and leaves the echo behind; an echo still waiting strikes now. An echo that finds a new buff spends it
    // the same way, so echoes follow each other while Heart Strikes keep granting the buff.
    void HandleBoilingPoint()
    {
        if (!_empowered)
            return;
        Unit* caster = GetCaster();
        caster->RemoveAurasDueToSpell(SPELL_BOILING_POINT);
        caster->RemoveAurasDueToSpell(SPELL_BOILING_POINT_ECHO);
        caster->CastSpell(caster, SPELL_BOILING_POINT_ECHO, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    // The buff is gone when the echo strikes.
    void CalcEchoDamage(SpellEffectInfo const& /*effectInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (IsEcho() && !GetCaster()->HasAura(SPELL_BOILING_POINT))
            AddPct(pctMod, sSpellMgr->AssertSpellInfo(SPELL_BOILING_POINT, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValue(GetCaster()));
    }

    static constexpr uint32 SPELL_BOILING_POINT = 1265968;
    static constexpr uint32 SPELL_BOILING_POINT_ECHO = 1265982;
    bool _empowered = false;

    void Register() override
    {
        OnHit += SpellHitFn(spell_dk_blood_boil::HandleEffect);
        AfterHit += SpellHitFn(spell_dk_blood_boil::HandleEcho);
        BeforeCast += SpellCastFn(spell_dk_blood_boil::RememberBoilingPoint);
        AfterCast += SpellCastFn(spell_dk_blood_boil::HandleBoilingPoint);
        CalcDamage += SpellCalcDamageFn(spell_dk_blood_boil::CalcEchoDamage);
    }
};

// 1267044 - Blood Bond
class spell_dk_blood_bond_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_BLOOD_BOND_TALENT, SPELL_DK_BLOOD_BOND_PLAYER_HEAL_PCT, SPELL_DK_BLOOD_BOND_GHOUL_HEALTH_PCT });
    }

    void HandleDummyTick(AuraEffect const* aurEff) const
    {
        Unit* owner = GetTarget()->GetOwner();
        Unit* target = GetTarget();
        SpellInfo const* bloodBondTalent = sSpellMgr->AssertSpellInfo(SPELL_DK_BLOOD_BOND_TALENT, GetCastDifficulty());
        if (owner->GetHealthPct() >= bloodBondTalent->GetEffect(EFFECT_0).CalcValueAsInt(owner))
            return;

        CastSpellExtraArgs args;
        args.TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR;
        args.TriggeringAura = aurEff;
        target->CastSpell(target, SPELL_DK_BLOOD_BOND_GHOUL_HEALTH_PCT, args);
        owner->CastSpell(owner, SPELL_DK_BLOOD_BOND_PLAYER_HEAL_PCT, args);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dk_blood_bond_periodic::HandleDummyTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1271967 - Blightfall: "Consume 100% of your plagues around you and deal 100% of their remaining damage instantly. Grants 1 charge of Putrefy."
// The Blightfall talent 1271974 (EFFECT_0 = remaining-duration %, EFFECT_1 = damage %) turns Dark Transformation into this spell through buff
// 1271975; the cast spends that buff.
class spell_dk_blightfall : public SpellScript
{
    static constexpr uint32 SPELL_TALENT = 1271974;
    static constexpr uint32 SPELL_AVAILABLE = 1271975;
    static constexpr uint32 SPELL_PUTREFY = 1247378;
    static constexpr uint32 SPELL_VIRULENT_PLAGUE = 191587;
    static constexpr uint32 SPELL_VIRULENT_ERUPT = 1241167;
    static constexpr uint32 SPELL_DREAD_PLAGUE = 1240996;
    static constexpr uint32 SPELL_DREAD_ERUPT = 1241171;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TALENT, SPELL_AVAILABLE, SPELL_PUTREFY, SPELL_VIRULENT_PLAGUE, SPELL_VIRULENT_ERUPT,
            SPELL_DREAD_PLAGUE, SPELL_DREAD_ERUPT });
    }

    // Consumes `plague` of the caster on `target`, erupting its remaining periodic damage (x talent percentages) through `erupt`.
    void Consume(Unit* caster, Unit* target, uint32 plague, uint32 erupt, int32 durationPct, int32 damagePct)
    {
        Aura* aura = target->GetAura(plague, caster->GetGUID());
        if (!aura)
            return;
        ++_plagues;
        if (AuraEffect const* tickEff = aura->GetEffect(EFFECT_0))
        {
            int32 const tick = target->SpellDamageBonusTaken(caster, aura->GetSpellInfo(),
                caster->SpellDamageBonusDone(target, aura->GetSpellInfo(), std::max(tickEff->GetAmountAsInt(), 0), DOT, tickEff->GetSpellEffectInfo(), 1, nullptr, tickEff), DOT);
            int64 const remaining = int64(tick) * tickEff->GetRemainingTicks();
            int32 const damage = int32(CalculatePct(CalculatePct(remaining, damagePct), durationPct));
            if (damage > 0)
            {
                _damage += damage;
                caster->CastSpell(target, erupt, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_FULL_MASK,
                    .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, damage } }
                });
            }
        }
        target->RemoveAurasDueToSpell(plague, caster->GetGUID());
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;
        ++_targets;
        AuraEffect const* duration = caster->GetAuraEffect(SPELL_TALENT, EFFECT_0);
        AuraEffect const* damage = caster->GetAuraEffect(SPELL_TALENT, EFFECT_1);
        int32 const durationPct = duration ? duration->GetAmountAsInt() : 100;
        int32 const damagePct = damage ? damage->GetAmountAsInt() : 100;
        Consume(caster, target, SPELL_VIRULENT_PLAGUE, SPELL_VIRULENT_ERUPT, durationPct, damagePct);
        Consume(caster, target, SPELL_DREAD_PLAGUE, SPELL_DREAD_ERUPT, durationPct, damagePct);
    }

    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        caster->RemoveAurasDueToSpell(SPELL_AVAILABLE);
        caster->GetSpellHistory()->RestoreCharge(sSpellMgr->AssertSpellInfo(SPELL_PUTREFY, DIFFICULTY_NONE)->ChargeCategoryId);
        TC_LOG_DEBUG("spells.dk", "Blightfall: {} consumed {} plagues on {} targets, damage {}, {} removed, Putrefy charge restored",
            caster->GetName(), _plagues, _targets, _damage, SPELL_AVAILABLE);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_blightfall::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_dk_blightfall::HandleAfterCast);
    }

    uint32 _plagues = 0;
    uint32 _targets = 0;
    int64 _damage = 0;
};

// 374606 - Blood Draw
// 454871 - Blood Draw
class spell_dk_blood_draw : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_BLOOD_DRAW_DEBUFF });
    }

    SpellCastResult CheckDebuff() const
    {
        if (GetCaster()->HasAura(SPELL_DK_BLOOD_DRAW_DEBUFF))
            return SPELL_FAILED_DONT_REPORT;

        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dk_blood_draw::CheckDebuff);
    }
};

// 374504 - Brittle
class spell_dk_brittle : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_BRITTLE_DEBUFF });
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo) const
    {
        GetTarget()->CastSpell(eventInfo.GetActionTarget(), SPELL_DK_BRITTLE_DEBUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
        });
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dk_brittle::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 81136 - Crimson Scourge
class spell_dk_crimson_scourge : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_BLOOD_PLAGUE, SPELL_DK_CRIMSON_SCOURGE_BUFF, SPELL_DK_DEATH_AND_DECAY });
    }

    static bool CheckProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& procInfo)
    {
        // no proc while a Death and Decay of the death knight's own is out: the logged swings of its 10 sec have none, those after it one in four
        return procInfo.GetActionTarget()->HasAura(SPELL_DK_BLOOD_PLAGUE, procInfo.GetActor()->GetGUID())
            && procInfo.GetActor()->GetAreaTriggers(SPELL_DK_DEATH_AND_DECAY).empty();
    }

    static void HandleProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
    {
        Unit* actor = eventInfo.GetActor();
        actor->GetSpellHistory()->RestoreCharge(sSpellMgr->AssertSpellInfo(SPELL_DK_DEATH_AND_DECAY, DIFFICULTY_NONE)->ChargeCategoryId);
        actor->CastSpell(actor, SPELL_DK_CRIMSON_SCOURGE_BUFF, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dk_crimson_scourge::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_dk_crimson_scourge::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// The living rune weapons of \a owner that \a summonSpell summoned.
static std::vector<Unit*> DancingRuneWeapons(Unit const* owner, uint32 summonSpell)
{
    std::vector<Unit*> weapons;
    for (Unit* controlled : owner->m_Controlled)
        if (controlled->GetEntry() == NPC_DK_DANCING_RUNE_WEAPON && controlled->IsAlive() && uint32(*controlled->m_unitData->CreatedBySpell) == summonSpell)
            weapons.push_back(controlled);
    return weapons;
}

// The buffs one Dancing Rune Weapon gives its death knight: the parry buff 81256 and, with Dance of Midnight rank 2 (1264405, whose trait
// rank sets the values), one stack of 1264407 per rune weapon alive, refreshed to the weapon's duration.
static uint32 CountDancingRuneWeapons(Unit const* owner)
{
    uint32 count = 0;
    for (Unit const* controlled : owner->m_Controlled)
        if (controlled->GetEntry() == NPC_DK_DANCING_RUNE_WEAPON && controlled->IsAlive())
            ++count;
    return count;
}

// A rune weapon that leaves takes its stack of 1264407 along; the last one's ends with the buff's duration.
static void DancingRuneWeaponLeaves(Unit* owner)
{
    uint32 const left = CountDancingRuneWeapons(owner);
    if (Aura* dance = owner->GetAura(1264407); dance && left && left < dance->GetStackAmount())
        dance->SetStackAmount(uint8(left));
}

static void DancingRuneWeaponBuffs(Unit* target, int32 duration)
{
    target->CastSpell(target, 81256, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    if (!target->HasAura(1264405))
        return;

    target->CastSpell(target, 1264407, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    if (Aura* dance = target->GetAura(1264407))
    {
        uint32 const maxStacks = dance->GetSpellInfo()->StackAmount ? dance->GetSpellInfo()->StackAmount : 1;
        dance->SetStackAmount(uint8(std::clamp<uint32>(CountDancingRuneWeapons(target), 1, maxStacks)));
        int32 const remaining = std::max(dance->GetDuration(), duration);
        dance->SetMaxDuration(remaining);
        dance->SetDuration(remaining);
        TC_LOG_DEBUG("spells.dk", "Dance of Midnight: {} 1264407 x{}, effect 0 amount {}", target->GetName(), dance->GetStackAmount(),
            dance->GetEffect(EFFECT_0) ? dance->GetEffect(EFFECT_0)->GetAmount() : 0);
    }
}

// What Rune of Sanguination 326801 makes of the main hand's Death Strike on \a victim.
double DeathStrikeRuneforgeFactor(Unit const* caster, Unit const* victim)
{
    if (!caster->HasAura(SPELL_DK_RUNE_OF_SANGUINATION))
        return 1.0;
    AuraEffect const* unholyBond = caster->GetAuraEffect(SPELL_DK_UNHOLY_BOND, EFFECT_0);
    return BloodDeathKnightRules::SanguinationFactor(victim->GetHealthPct(), unholyBond ? unholyBond->GetAmount() : 0.0);
}

static void SummonBloodBeast(Unit* owner);

// 49028 - Dancing Rune Weapon
// 1264353 - Dancing Rune Weapon (summoned by Dance of Midnight 1264351)
// Both put the same proc aura on the death knight. Each one mirrors the damage of the death knight's abilities through the rune
// weapons its own spell summoned. The cast Dancing Rune Weapon also grants
// the rune weapon buffs (DancingRuneWeaponBuffs), a Blood Beast and Gift of the San'layn 434153 (Vampiric Strike replaces Heart Strike) for its duration.
class spell_dk_dancing_rune_weapon : public AuraScript
{
    static constexpr uint32 SPELL_DANCING_RUNE_WEAPON = 49028;
    static constexpr uint32 SPELL_GIFT_OF_THE_SANLAYN_TALENT = 434152;
    static constexpr uint32 SPELL_GIFT_OF_THE_SANLAYN = 434153;
    static constexpr uint32 SPELL_INSATIABLE_BLADE = 377637;
    static constexpr uint32 SPELL_TRANSFUSION_BUFF = 1265577;
    static constexpr uint32 SPELL_DEATH_STRIKE = 49998;
    static constexpr uint32 SPELL_DK_VAMPIRIC_STRIKE = 433895;
    static constexpr uint32 CRIT_PROBE = 100000;
    static constexpr uint32 SPELL_HEART_STRIKE = 206930;
    static constexpr uint32 SPELL_RUNE_WEAPON_HEART_STRIKE = 228645;

    /// The abilities a rune weapon repeats: not the damage over time, the area on the ground or what a talent adds to a strike.
    static bool IsMirrored(uint32 spellId)
    {
        switch (spellId)
        {
            case SPELL_DEATH_STRIKE:
            case 50842:  // Blood Boil
            case 195182: // Marrowrend
            case 195292: // Death's Caress
            case 206930: // Heart Strike
            case 433895: // Vampiric Strike
            case 460501: // Heart Strike (Bloodied Blade)
                return true;
            default:
                return false;
        }
    }

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        if (!sObjectMgr->GetCreatureTemplate(NPC_DK_DANCING_RUNE_WEAPON))
            return false;
        return ValidateSpellInfo({ 81256, 1264407, SPELL_GIFT_OF_THE_SANLAYN, SPELL_DK_BONE_SHIELD, SPELL_RUNE_WEAPON_HEART_STRIKE })
            && ValidateSpellEffect({ { SPELL_INSATIABLE_BLADE, EFFECT_1 }, { SPELL_TRANSFUSION_BUFF, EFFECT_2 }, { SPELL_DK_VAMPIRIC_STRIKE, EFFECT_4 } });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // a second Dance of Midnight weapon refreshes the 1264353 aura without applying it again: spell_dk_dance_of_midnight_summon
        // grants those buffs per summon
        if (GetId() != SPELL_DANCING_RUNE_WEAPON)
            return;
        Unit* target = GetTarget();
        int32 const duration = GetDuration();
        DancingRuneWeaponBuffs(target, duration);
        SummonBloodBeast(target);

        // Insatiable Blade 377637: the cast generates effect 1 charges of Bone Shield
        if (SpellInfo const* insatiable = target->HasAura(SPELL_INSATIABLE_BLADE) ? sSpellMgr->GetSpellInfo(SPELL_INSATIABLE_BLADE, DIFFICULTY_NONE) : nullptr)
            for (int32 i = 0; i < insatiable->GetEffect(EFFECT_1).CalcValueAsInt(target); ++i)
                target->CastSpell(target, SPELL_DK_BONE_SHIELD, CastSpellExtraArgs(TRIGGERED_FULL_MASK));

        if (target->HasAura(SPELL_GIFT_OF_THE_SANLAYN_TALENT))
        {
            target->RemoveAurasDueToSpell(SPELL_GIFT_OF_THE_SANLAYN);
            target->CastSpell(target, SPELL_GIFT_OF_THE_SANLAYN, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
            if (Aura* gift = target->GetAura(SPELL_GIFT_OF_THE_SANLAYN))
            {
                gift->SetMaxDuration(duration);
                gift->SetDuration(duration);
            }
            TC_LOG_DEBUG("spells.dk", "Gift of the San'layn: {} 434153 applied for {} ms (Dancing Rune Weapon)", target->GetName(), duration);
        }
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetId() == SPELL_DANCING_RUNE_WEAPON)
            GetTarget()->RemoveAurasDueToSpell(SPELL_GIFT_OF_THE_SANLAYN);
    }

    // Each rune weapon repeats the hit on the enemy it struck (BloodDeathKnightRules::RuneWeaponShare) with a critical strike roll of its own.
    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* caster = GetCaster();
        if (!caster)
            return;

        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || !IsMirrored(spellInfo->Id))
            return;

        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage())
            return;

        Unit* struck = damageInfo->GetVictim();
        if (!struck)
            return;

        // the weapon rolls its own critical strike: its hit is a share of what the death knight's is without one
        double hit = damageInfo->GetDamage() + damageInfo->GetAbsorb();
        if (eventInfo.GetHitMask() & PROC_HIT_CRITICAL)
            hit = BloodDeathKnightRules::WithoutCrit(hit, Unit::SpellCriticalDamageBonus(caster, spellInfo, CRIT_PROBE, struck) / double(CRIT_PROBE));
        Repeat(caster, GetId(), const_cast<Spell*>(eventInfo.GetProcSpell()), spellInfo, struck, hit);
    }

public:
    // The rune weapons \a summonSpell summoned repeat a strike of \a spellInfo on \a struck; \a hit is its damage without a critical bonus.
    static void Repeat(Unit* caster, uint32 summonSpell, Spell* spell, SpellInfo const* spellInfo, Unit* struck, double hit)
    {
        std::vector<Unit*> const weapons = DancingRuneWeapons(caster, summonSpell);
        if (weapons.empty())
            return;

        std::vector<Unit*> victims = { struck };
        if (spellInfo->Id == SPELL_DK_VAMPIRIC_STRIKE)
        {
            // the weapon strikes around the death knight's target by itself (effect 4), whatever else the death knight's own strike hit
            if (spell && spell->m_targets.GetUnitTarget() && spell->m_targets.GetUnitTarget() != struck)
                return;
            AddVampiricStrikeVictims(caster, struck, spellInfo->GetEffect(EFFECT_4).CalcRadius(caster, SpellTargetIndex::TargetB).Max, victims);
        }

        SpellSchoolMask const schoolMask = spellInfo->GetSchoolMask();
        WeaponAttackType const attackType = spellInfo->GetAttackType();
        float const critDone = spell ? caster->SpellCritChanceDone(spell, nullptr, schoolMask, attackType) : 0.0f;
        double const runeforge = spellInfo->Id == SPELL_DEATH_STRIKE ? DeathStrikeRuneforgeFactor(caster, struck) : 1.0;

        // a rune weapon's Heart Strike is a spell of its own
        SpellInfo const* const weaponSpell = spellInfo->Id == SPELL_HEART_STRIKE ? sSpellMgr->AssertSpellInfo(SPELL_RUNE_WEAPON_HEART_STRIKE, DIFFICULTY_NONE) : spellInfo;

        for (Unit* drw : weapons)
        {
            Aura const* transfusion = drw->GetAura(SPELL_TRANSFUSION_BUFF);
            double const transfusionPct = transfusion && transfusion->GetEffect(EFFECT_2) ? transfusion->GetSpellInfo()->GetEffect(EFFECT_2).CalcValue(drw) : 0.0;
            uint32 const amount = uint32(hit * BloodDeathKnightRules::RuneWeaponShare(runeforge, transfusion ? transfusion->GetStackAmount() : 0, transfusionPct));

            for (Unit* victim : victims)
            {
                if (!victim->IsAlive())
                    continue;

                SpellNonMeleeDamage log(drw, victim, weaponSpell, { weaponSpell->GetSpellXSpellVisualId(drw), 0 }, schoolMask);
                log.damage = amount;
                if (spell && roll_chance(victim->SpellCritChanceTaken(caster, spell, nullptr, schoolMask, critDone, attackType)))
                {
                    log.damage = Unit::SpellCriticalDamageBonus(caster, spellInfo, amount, victim);
                    log.HitInfo |= SPELL_HIT_TYPE_CRIT;
                }
                log.originalDamage = log.damage;
                drw->DealSpellDamage(&log, true);
                drw->SendSpellNonMeleeDamageLog(&log);

                // the weapon's Blood Boil and Death's Caress leave a Blood Plague of its own
                if ((spellInfo->Id == 50842 || spellInfo->Id == 195292) && victim->IsAlive())
                    drw->CastSpell(victim, SPELL_DK_BLOOD_PLAGUE, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
            }
        }
    }

private:
    // The nearest enemies fighting \a caster within \a radius of \a struck, up to the number a rune weapon's Vampiric Strike is logged to hit.
    static void AddVampiricStrikeVictims(Unit* caster, Unit* struck, float radius, std::vector<Unit*>& victims)
    {
        std::vector<Unit*> near;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(struck, caster, radius);
        Trinity::UnitListSearcher<Trinity::AnyUnfriendlyUnitInObjectRangeCheck> searcher(struck, near, check);
        Cell::VisitAllObjects(struck, searcher, radius);
        std::erase_if(near, [&](Unit const* unit) { return unit == struck || !caster->IsValidAttackTarget(unit) || !unit->IsInCombatWith(caster); });
        std::sort(near.begin(), near.end(), [&](Unit const* left, Unit const* right) { return struck->GetExactDistSq(left) < struck->GetExactDistSq(right); });
        if (near.size() > BloodDeathKnightRules::VAMPIRIC_STRIKE_WEAPON_EXTRA_TARGETS)
            near.resize(BloodDeathKnightRules::VAMPIRIC_STRIKE_WEAPON_EXTRA_TARGETS);
        victims.insert(victims.end(), near.begin(), near.end());
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dk_dancing_rune_weapon::HandleApply, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_dancing_rune_weapon::HandleRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectProc += AuraEffectProcFn(spell_dk_dancing_rune_weapon::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// Every rune weapon of \a caster repeats the strike of \a spell on \a struck, for a strike that procs nothing itself.
static void RuneWeaponsRepeat(Unit* caster, Spell* spell, Unit* struck, double hit)
{
    for (uint32 summonSpell : { 49028u, 1264353u })
        spell_dk_dancing_rune_weapon::Repeat(caster, summonSpell, spell, spell->GetSpellInfo(), struck, hit);
}

// Whether a cast of \a spellInfo costs Runes before any buff makes it free.
static bool CostsRunes(SpellInfo const* spellInfo)
{
    return std::ranges::any_of(spellInfo->PowerCosts, [](SpellPowerEntry const* cost)
    {
        return cost && cost->PowerType == POWER_RUNES && cost->ManaCost > 0;
    });
}

// 1264351 - Dance of Midnight (rank 3): "When you consume a Rune you have a chance to call a Dancing Rune Weapon to your aid." The chance is
// not in the spell data; SimulationCraft uses 12.5%, rolled once per cast of an ability that costs Runes, however many it costs and also when a
// buff makes it free, which the logged weapons agree with. Proc on cast successful (spell_proc).
class spell_dk_dance_of_midnight_summon : public AuraScript
{
    static constexpr uint32 SPELL_DANCE_OF_MIDNIGHT_SUMMON = 1264353;
    static constexpr float CHANCE_PER_CAST = 12.5f;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DANCE_OF_MIDNIGHT_SUMMON });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Spell const* spell = eventInfo.GetProcSpell();
        return spell && !spell->IsTriggered() && CostsRunes(spell->GetSpellInfo()) && roll_chance(CHANCE_PER_CAST);
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* target = GetTarget();
        // one weapon of the talent at a time: the new one takes the place of the last
        for (Unit* weapon : DancingRuneWeapons(target, SPELL_DANCE_OF_MIDNIGHT_SUMMON))
            if (TempSummon* summon = weapon->ToTempSummon())
                summon->UnSummon();
        target->CastSpell(target, SPELL_DANCE_OF_MIDNIGHT_SUMMON, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        DancingRuneWeaponBuffs(target, sSpellMgr->AssertSpellInfo(SPELL_DANCE_OF_MIDNIGHT_SUMMON, DIFFICULTY_NONE)->GetDuration());
        TC_LOG_DEBUG("spells.dk", "Dance of Midnight: {} summoned a rune weapon ({})", target->GetName(), eventInfo.GetSpellInfo()->Id);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_dance_of_midnight_summon::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dk_dance_of_midnight_summon::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1264506 - Dance of Midnight (rank 1): while Dancing Rune Weapon 81256 is up, a parried attack grants 1264568 (the next Heart Strike is
// free and deals 150% more damage). The 3 sec internal cooldown is the DB2 ProcCategoryRecovery.
class spell_dk_dance_of_midnight_parry : public AuraScript
{
    static constexpr uint32 SPELL_DANCING_RUNE_WEAPON_PARRY = 81256;
    static constexpr uint32 SPELL_DANCE_OF_MIDNIGHT_HEART_STRIKE = 1264568;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DANCING_RUNE_WEAPON_PARRY, SPELL_DANCE_OF_MIDNIGHT_HEART_STRIKE });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return (eventInfo.GetHitMask() & PROC_HIT_PARRY) && GetTarget()->HasAura(SPELL_DANCING_RUNE_WEAPON_PARRY);
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(GetTarget(), SPELL_DANCE_OF_MIDNIGHT_HEART_STRIKE, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_dance_of_midnight_parry::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dk_dance_of_midnight_parry::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 77606 - Dark Simulacrum
class spell_dk_dark_simulacrum : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_DARK_SIMULACRUM_BUFF, SPELL_DK_DARK_SIMULACRUM_SPELLPOWER_BUFF });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo) const
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        if (!procSpell)
            return false;

        if (!GetTarget()->IsPlayer())
            return procSpell->GetSpellInfo()->HasAttribute(SPELL_ATTR9_ALLOW_DARK_SIMULACRUM);

        if (!procSpell->HasPowerTypeCost(POWER_MANA))
            return false;

        // filter out spells not castable by mind controlled players (teleports, summons, item creations (healthstones))
        if (procSpell->GetSpellInfo()->HasAttribute(SPELL_ATTR1_NO_AUTOCAST_AI))
            return false;

        return true;
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        caster->CastSpell(caster, SPELL_DK_DARK_SIMULACRUM_BUFF, CastSpellExtraArgs()
            .SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
            .SetTriggeringSpell(eventInfo.GetProcSpell())
            .AddSpellMod(SPELLVALUE_BASE_POINT0, eventInfo.GetSpellInfo()->Id));

        caster->CastSpell(caster, SPELL_DK_DARK_SIMULACRUM_SPELLPOWER_BUFF, CastSpellExtraArgs()
            .SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR)
            .SetTriggeringSpell(eventInfo.GetProcSpell())
            .AddSpellMod(SPELLVALUE_BASE_POINT0, GetTarget()->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_MAGIC))
            .AddSpellMod(SPELLVALUE_BASE_POINT1, GetTarget()->SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_MAGIC)));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dk_dark_simulacrum::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_dk_dark_simulacrum::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 77616 - Dark Simulacrum
class spell_dk_dark_simulacrum_buff : public AuraScript
{
    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        return uint32(aurEff->GetAmountAsInt()) == eventInfo.GetSpellInfo()->Id;
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dk_dark_simulacrum_buff::CheckProc, EFFECT_0, SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS_TRIGGERED);
    }
};

// 43265 - Death and Decay (Aura)
class spell_dk_death_and_decay : public AuraScript
{
    void HandleDummyTick(AuraEffect const* aurEff)
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(GetAura()->GetDst(), SPELL_DK_DEATH_AND_DECAY_DAMAGE, aurEff);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dk_death_and_decay::HandleDummyTick, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 47541 - Death Coil
class spell_dk_death_coil : public SpellScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_DEATH_COIL_DAMAGE, SPELL_DK_UNHOLY, SPELL_DK_UNHOLY_VIGOR });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->CastSpell(GetHitUnit(), SPELL_DK_DEATH_COIL_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
        if (AuraEffect const* unholyAura = caster->GetAuraEffect(SPELL_DK_UNHOLY, EFFECT_6)) // can be any effect, just here to send SPELL_FAILED_DONT_REPORT on failure
            caster->CastSpell(caster, SPELL_DK_UNHOLY_VIGOR, unholyAura);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_death_coil::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 52751 - Death Gate
class spell_dk_death_gate : public SpellScript
{
    SpellCastResult CheckClass()
    {
        if (GetCaster()->GetClass() != CLASS_DEATH_KNIGHT)
        {
            SetCustomCastResultMessage(SPELL_CUSTOM_ERROR_MUST_BE_DEATH_KNIGHT);
            return SPELL_FAILED_CUSTOM_ERROR;
        }

        return SPELL_CAST_OK;
    }

    void HandleScript(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        if (Unit* target = GetHitUnit())
            target->CastSpell(target, GetEffectValueAsInt(), false);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dk_death_gate::CheckClass);
        OnEffectHitTarget += SpellEffectFn(spell_dk_death_gate::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 49576 - Death Grip Initial
class spell_dk_death_grip_initial : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_DK_DEATH_GRIP_DUMMY,
            SPELL_DK_DEATH_GRIP_JUMP,
            SPELL_DK_BLOOD,
            SPELL_DK_DEATH_GRIP_TAUNT
        });
    }

    SpellCastResult CheckCast()
    {
        Unit* caster = GetCaster();
        // Death Grip should not be castable while jumping/falling
        if (caster->HasUnitState(UNIT_STATE_JUMPING) || caster->HasUnitMovementFlag(MOVEMENTFLAG_FALLING))
            return SPELL_FAILED_MOVING;

        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DK_DEATH_GRIP_DUMMY, true);
        GetHitUnit()->CastSpell(GetCaster(), SPELL_DK_DEATH_GRIP_JUMP, true);
    }

    // A creature immune to the pull is taunted all the same: it takes no hit, so the taunt belongs to the cast.
    void HandleTaunt()
    {
        if (Unit* target = GetExplTargetUnit(); target && GetCaster()->HasAura(SPELL_DK_BLOOD))
            GetCaster()->CastSpell(target, SPELL_DK_DEATH_GRIP_TAUNT, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dk_death_grip_initial::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_dk_death_grip_initial::HandleDummy, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
        AfterCast += SpellCastFn(spell_dk_death_grip_initial::HandleTaunt);
    }
};

// 48743 - Death Pact
class spell_dk_death_pact : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void HandleCalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        if (Unit* caster = GetCaster())
            amount = caster->CountPctFromMaxHealth(GetEffectInfo(EFFECT_2).CalcValue(caster));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_death_pact::HandleCalcAmount, EFFECT_1, SPELL_AURA_SCHOOL_HEAL_ABSORB);
    }
};

// 89832 - Death Strike Enabler - SPELL_DK_DEATH_STRIKE_ENABLER
// The damage taken in the last 5 sec, shown to the player by Coagulating Blood 463730: a stack for each percent of maximum health.
class spell_dk_death_strike_enabler : public AuraScript
{
    // Amount of seconds we calculate damage over
    constexpr static uint8 LAST_SECONDS = 5;
    constexpr static uint32 SPELL_COAGULATING_BLOOD = 463730;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_COAGULATING_BLOOD });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetDamageInfo() != nullptr;
    }

    void Update(AuraEffect* /*aurEff*/)
    {
        // Move backwards all datas by one from [23][0][0][0][0] -> [0][23][0][0][0]
        std::move_backward(_damagePerSecond.begin(), std::next(_damagePerSecond.begin(), LAST_SECONDS - 1), _damagePerSecond.end());
        _damagePerSecond[0] = 0;
        Show();
    }

    void HandleCalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = true;
        amount = BloodDeathKnightRules::DeathStrikeDamage(_damagePerSecond);
    }

    // "All damage taken" is what the other absorbs prevented too; the own Blood Shield takes its part back through DiscountShield.
    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        _damagePerSecond[0] += int64(eventInfo.GetDamageInfo()->GetDamage()) + eventInfo.GetDamageInfo()->GetAbsorb();
        Show();
    }

    void Show()
    {
        Unit* target = GetUnitOwner();
        double const damage = BloodDeathKnightRules::DeathStrikeDamage(_damagePerSecond);
        if (damage <= 0.0 || !target->IsAlive())
        {
            target->RemoveAurasDueToSpell(SPELL_COAGULATING_BLOOD);
            return;
        }

        Aura* shown = target->GetAura(SPELL_COAGULATING_BLOOD, target->GetGUID());
        if (!shown)
        {
            target->CastSpell(target, SPELL_COAGULATING_BLOOD, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
            shown = target->GetAura(SPELL_COAGULATING_BLOOD, target->GetGUID());
        }
        if (!shown)
            return;
        uint8 const stacks = uint8(std::clamp(damage * 100.0 / double(std::max<uint64>(target->GetMaxHealth(), 1)), 1.0, 255.0));
        if (shown->GetStackAmount() != stacks)
            shown->SetStackAmount(stacks);
        if (AuraEffect* amount = shown->GetEffect(EFFECT_0))
            amount->ChangeAmount(damage);
    }

public:
    void DiscountShield(uint32 absorbed) { _damagePerSecond[0] -= absorbed; }

    // A Death Strike that heals from the damage taken uses it up.
    void Spend()
    {
        _damagePerSecond.fill(0);
        Show();
    }

private:
    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_death_strike_enabler::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dk_death_strike_enabler::HandleProc, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_death_strike_enabler::HandleCalcAmount, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        OnEffectUpdatePeriodic += AuraEffectUpdatePeriodicFn(spell_dk_death_strike_enabler::Update, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }

    std::array<int64, LAST_SECONDS> _damagePerSecond = { };
};

// 49998 - Death Strike
class spell_dk_death_strike : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo(
        {
            SPELL_DK_DEATH_STRIKE_ENABLER,
            SPELL_DK_DEATH_STRIKE_HEAL,
            SPELL_DK_FROST,
            SPELL_DK_DEATH_STRIKE_OFFHAND
        })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();

        if (AuraEffect* enabler = caster->GetAuraEffect(SPELL_DK_DEATH_STRIKE_ENABLER, EFFECT_0, GetCaster()->GetGUID()))
        {
            // Heals you for 25% of all damage taken in the last 5 sec,
            SpellEffectValue heal = CalculatePct(enabler->CalculateAmount(GetCaster()), GetEffectInfo(EFFECT_1).CalcValue(GetCaster()));
            // minimum 7.0% of maximum health.
            SpellEffectValue pctOfMaxHealth = CalculatePct(GetEffectInfo(EFFECT_2).CalcValue(GetCaster()), caster->GetMaxHealth());
            // the minimum heal leaves the damage taken to the next Death Strike
            if (heal >= pctOfMaxHealth)
                if (spell_dk_death_strike_enabler* taken = enabler->GetBase()->GetScript<spell_dk_death_strike_enabler>())
                    taken->Spend();
            heal = std::max(heal, pctOfMaxHealth);

            caster->CastSpell(caster, SPELL_DK_DEATH_STRIKE_HEAL, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, heal));

            if (caster->HasAura(SPELL_DK_FROST))
                caster->CastSpell(GetHitUnit(), SPELL_DK_DEATH_STRIKE_OFFHAND, true);
        }
    }

    void CalcRuneforge(SpellEffectInfo const& effectInfo, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= DeathStrikeRuneforgeFactor(GetCaster(), victim);
        // Deadly Reach: every additional enemy takes the same share, where the spell's chain would lower it again from one to the next.
        if (victim != GetExplTargetUnit())
            pctMod *= BloodDeathKnightRules::ChainUndo(effectInfo.ChainAmplitude, _additional++);
    }

    void TriggerRecentlyUsedDeathStrike()
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_DK_RECENTLY_USED_DEATH_STRIKE, true);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_dk_death_strike::HandleDummy, EFFECT_1, SPELL_EFFECT_DUMMY);
        CalcDamage += SpellCalcDamageFn(spell_dk_death_strike::CalcRuneforge);
        AfterCast += SpellCastFn(spell_dk_death_strike::TriggerRecentlyUsedDeathStrike);
    }

private:
    mutable int32 _additional = 0;
};

// 85948 - Festering Strike
// Midnight: the strike grants $s3-$s4 Lesser Ghoul 1254252 stacks to the caster (effects 2 and 3 are the bounds).
class spell_dk_festering_strike : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DK_LESSER_GHOUL_BUFF })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } });
    }

    void HandleLesserGhoul(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        int32 minStacks = GetEffectInfo(EFFECT_2).CalcValue(caster);
        int32 maxStacks = GetEffectInfo(EFFECT_3).CalcValue(caster);
        if (maxStacks < minStacks)
            std::swap(minStacks, maxStacks);

        int32 stacks = irand(std::max(minStacks, 1), std::max(maxStacks, 1));
        // the aura's own CumulativeAura (8) caps the total in Aura::ModStackAmount
        caster->CastSpell(caster, SPELL_DK_LESSER_GHOUL_BUFF, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .SetTriggeringSpell(GetSpell())
            .AddSpellMod(SPELLVALUE_AURA_STACK, stacks));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_festering_strike::HandleLesserGhoul, EFFECT_2, SPELL_EFFECT_DUMMY);
    }
};

// 195621 - Frost Fever
class spell_dk_frost_fever_proc : public AuraScript
{
    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/) const
    {
        return roll_chance(aurEff->GetAmount());
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dk_frost_fever_proc::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 47496 - Explode, Ghoul spell for Corpse Explosion
class spell_dk_ghoul_explode : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DK_CORPSE_EXPLOSION_TRIGGERED }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        SetHitDamage(GetCaster()->CountPctFromMaxHealth(GetEffectInfo(EFFECT_2).CalcValue(GetCaster())));
    }

    void Suicide(SpellEffIndex /*effIndex*/)
    {
        if (Unit* unitTarget = GetHitUnit())
        {
            // Corpse Explosion (Suicide)
            unitTarget->CastSpell(unitTarget, SPELL_DK_CORPSE_EXPLOSION_TRIGGERED, true);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_ghoul_explode::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        OnEffectHitTarget += SpellEffectFn(spell_dk_ghoul_explode::Suicide, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 69961 - Glyph of Scourge Strike
class spell_dk_glyph_of_scourge_strike_script : public SpellScript
{
    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        Unit::AuraEffectList const& mPeriodic = target->GetAuraEffectsByType(SPELL_AURA_PERIODIC_DAMAGE);
        for (Unit::AuraEffectList::const_iterator i = mPeriodic.begin(); i != mPeriodic.end(); ++i)
        {
            AuraEffect const* aurEff = *i;
            SpellInfo const* spellInfo = aurEff->GetSpellInfo();
            // search our Blood Plague and Frost Fever on target
            if (spellInfo->SpellFamilyName == SPELLFAMILY_DEATHKNIGHT && spellInfo->SpellFamilyFlags[2] & 0x2 &&
                aurEff->GetCasterGUID() == caster->GetGUID())
            {
                uint32 countMin = aurEff->GetBase()->GetMaxDuration();
                uint32 countMax = spellInfo->GetMaxDuration();

                // this Glyph
                countMax += 9000;

                if (countMin < countMax)
                {
                    aurEff->GetBase()->SetDuration(aurEff->GetBase()->GetDuration() + 3000);
                    aurEff->GetBase()->SetMaxDuration(countMin + 3000);
                }
            }
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_glyph_of_scourge_strike_script::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 273952 - Grip of the Dead (attached to 43265 - Death and Decay)
class spell_dk_grip_of_the_dead : public SpellScript
{
    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_GRIP_OF_THE_DEAD_TALENT, SPELL_DK_GRIP_OF_THE_DEAD_PERIODIC });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DK_GRIP_OF_THE_DEAD_TALENT);
    }

    void HandleOnHit() const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_DK_GRIP_OF_THE_DEAD_PERIODIC, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_dk_grip_of_the_dead::HandleOnHit);
    }
};

// 273980 - Grip of the Dead
class spell_dk_grip_of_the_dead_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_GRIP_OF_THE_DEAD_SNARE_AMOUNT });
    }

    void HandleDummyTick(AuraEffect const* /*aurEff*/) const
    {
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, SPELL_DK_GRIP_OF_THE_DEAD_SNARE_AMOUNT, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dk_grip_of_the_dead_periodic::HandleDummyTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 273977 - Grip of the Dead (attached to 52212 - Death and Decay)
class spell_dk_grip_of_the_dead_snare : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_GRIP_OF_THE_DEAD_TALENT, SPELL_DK_GRIP_OF_THE_DEAD_SNARE });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DK_GRIP_OF_THE_DEAD_TALENT);
    }

    void HandleGrip(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DK_GRIP_OF_THE_DEAD_SNARE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_grip_of_the_dead_snare::HandleGrip, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// Called by 206930 - Heart Strike, 433895 - Vampiric Strike, which replaces it: Runic Power for each enemy struck
class spell_dk_heartbreaker : public SpellScript
{
    static constexpr uint32 SPELL_VAMPIRIC_STRIKE = 433895;

    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_HEARTBREAKER_TALENT, SPELL_DK_HEARTBREAKER_ENERGIZE });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DK_HEARTBREAKER_TALENT);
    }

    void HandleEnergize(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_DK_HEARTBREAKER_ENERGIZE, CastSpellExtraArgs()
            .SetTriggeringSpell(GetSpell())
            .SetTriggerFlags(TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR));
    }

    void Register() override
    {
        if (m_scriptSpellId == SPELL_VAMPIRIC_STRIKE)
            OnEffectHitTarget += SpellEffectFn(spell_dk_heartbreaker::HandleEnergize, EFFECT_4, SPELL_EFFECT_SCHOOL_DAMAGE);
        else
            OnEffectHitTarget += SpellEffectFn(spell_dk_heartbreaker::HandleEnergize, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Breath of Sindragosa 1249658: "Consuming Killing Machine or Rime increases the duration by" effect 2 milliseconds.
static void ExtendBreathOfSindragosa(Unit* caster, int32 consumed)
{
    static constexpr uint32 BreathOfSindragosa = 1249658;
    Aura* breath = caster->GetAura(BreathOfSindragosa, caster->GetGUID());
    AuraEffect const* extension = breath ? breath->GetEffect(EFFECT_2) : nullptr;
    if (!extension)
        return;
    int32 const ms = extension->GetAmountAsInt() * consumed;
    breath->SetMaxDuration(breath->GetMaxDuration() + ms);
    breath->SetDuration(breath->GetDuration() + ms);
}

// 49184 - Howling Blast
class spell_dk_howling_blast : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_FROST_FEVER });
    }

    static constexpr uint32 Rime       = 59052;
    static constexpr uint32 Icebreaker = 392950;
    static constexpr uint32 BindInDarkness = 440031;
    static constexpr uint32 FrostboundWill = 1238680;
    static constexpr uint32 EmpowerRuneWeapon = 47568;
    static constexpr uint32 Everfrost = 376938;
    static constexpr uint32 CryogenicChamber = 456237;
    static constexpr uint32 CryogenicChamberBuff = 456370;
    static constexpr uint32 Northwinds = 1230284;

    // The primary target takes the whole damage (the diminishing starts after the first target), and with Northwinds the enemy nearest to it
    // does too
    void OrderTargets(std::list<WorldObject*>& targets)
    {
        Unit* primary = GetExplTargetUnit();
        if (!primary)
            return;
        targets.sort(Trinity::ObjectDistanceOrderPred(primary));
        targets.remove(primary);
        if (!targets.empty() && GetCaster()->HasAura(Northwinds))
            _second = targets.front()->GetGUID();
        targets.push_front(primary);
    }

    void GatherDamage()
    {
        if (!_rime)
            return;
        if (AuraEffect const* times = GetCaster()->GetAuraEffect(CryogenicChamber, EFFECT_1))
        {
            Aura const* buff = GetCaster()->GetAura(CryogenicChamberBuff, GetCaster()->GetGUID());
            if (!GatheredHitRules::GathersHit(buff ? buff->GetCharges() : 0, _gathered, times->GetAmountAsInt()))
                return;
            ++_gathered;
            _dealt += GetHitDamage();
        }
    }

    // Cryogenic Chamber: effect 0 percent of a Rime empowered Howling Blast's hit goes into the next Remorseless Winter, for up to effect 1
    // hits (the buff's charges count them)
    void HandleRimeConsumed() const
    {
        if (!_rime)
            return;
        Unit* caster = GetCaster();
        ExtendBreathOfSindragosa(caster, 1);

        AuraEffect const* pct = caster->GetAuraEffect(CryogenicChamber, EFFECT_0);
        if (!pct)
            return;
        Aura* buff = caster->GetAura(CryogenicChamberBuff, caster->GetGUID());
        if (!_gathered)
        {
            if (buff)
                buff->RefreshDuration();
            return;
        }
        uint8 const gatheredBefore = buff ? buff->GetCharges() : 0;
        if (!buff)
        {
            caster->CastSpell(caster, CryogenicChamberBuff, TRIGGERED_FULL_MASK);
            buff = caster->GetAura(CryogenicChamberBuff, caster->GetGUID());
        }
        AuraEffect* gathered = buff ? buff->GetEffect(EFFECT_0) : nullptr;
        if (!gathered)
            return;
        buff->SetCharges(uint8(gatheredBefore + _gathered));
        gathered->ChangeAmount(gathered->GetAmount() + CalculatePct(_dealt, pct->GetAmount()));
        buff->RefreshDuration();
    }

    void HandleFrostFever(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DK_FROST_FEVER);
    }

    // Rime is consumed by the cast-phase proc, after this
    void CheckRime()
    {
        _rime = GetCaster()->HasAura(Rime);
    }

    // Icebreaker and Bind in Darkness (Frost, effect 3): a Rime empowered Howling Blast deals more damage to its primary target and to the
    // second one Northwinds strikes with maximum effectiveness
    void CalculateDamage(SpellEffectInfo const& spellEffectInfo, Unit* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        bool const second = victim->GetGUID() == _second;
        if (second)
            pctMod *= GatheredHitRules::FullDamageFactor(GetSpellInfo()->SqrtDamageAndHealingDiminishing.MaxTargets,
                GetUnitTargetCountForEffect(spellEffectInfo.EffectIndex), AOE_DAMAGE_TARGET_CAP);
        if (!_rime)
            return;
        if (victim != GetExplTargetUnit() && !second)
        {
            // Everfrost: a Rime empowered Howling Blast deals more damage to its secondary targets
            if (AuraEffect const* everfrost = GetCaster()->GetAuraEffect(Everfrost, EFFECT_1))
                AddPct(pctMod, everfrost->GetAmount());
            return;
        }
        if (AuraEffect const* icebreaker = GetCaster()->GetAuraEffect(Icebreaker, EFFECT_0))
            AddPct(pctMod, icebreaker->GetAmount());
        if (!GetCaster()->HasAura(SPELL_DK_BLOOD))
            if (AuraEffect const* bindInDarkness = GetCaster()->GetAuraEffect(BindInDarkness, EFFECT_3))
                AddPct(pctMod, bindInDarkness->GetAmount());
    }

    // Frostbound Will: consuming Rime takes effect 0 (milliseconds, negative) off Empower Rune Weapon's charge recovery
    void HandleFrostboundWill() const
    {
        if (!_rime)
            return;
        Unit* caster = GetCaster();
        AuraEffect const* frostboundWill = caster->GetAuraEffect(FrostboundWill, EFFECT_0);
        SpellInfo const* empowerRuneWeapon = sSpellMgr->GetSpellInfo(EmpowerRuneWeapon, GetCastDifficulty());
        if (!frostboundWill || !empowerRuneWeapon || !empowerRuneWeapon->ChargeCategoryId)
            return;
        caster->GetSpellHistory()->ModifyChargeRecoveryTime(empowerRuneWeapon->ChargeCategoryId,
            Milliseconds(frostboundWill->GetAmountAsInt()));
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_dk_howling_blast::GatherDamage);
        AfterCast += SpellCastFn(spell_dk_howling_blast::HandleRimeConsumed);
        AfterCast += SpellCastFn(spell_dk_howling_blast::HandleFrostboundWill);
        BeforeCast += SpellCastFn(spell_dk_howling_blast::CheckRime);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_howling_blast::OrderTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        CalcDamage += SpellCalcDamageFn(spell_dk_howling_blast::CalculateDamage);
        OnEffectHitTarget += SpellEffectFn(spell_dk_howling_blast::HandleFrostFever, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }

    bool _rime = false;
    int64 _dealt = 0;
    uint32 _gathered = 0;
    ObjectGuid _second;
};

// Called by 45524 - Chains of Ice
// 454786 - Ice Prison
class spell_dk_ice_prison : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_ICE_PRISON_TALENT, SPELL_DK_ICE_PRISON_ROOT });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DK_ICE_PRISON_TALENT);
    }

    void HandleOnHit() const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DK_ICE_PRISON_ROOT, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_dk_ice_prison::HandleOnHit);
    }
};

// 194878 - Icy Talons
class spell_dk_icy_talons : public AuraScript
{
    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo) const
    {
        if (Spell const* procSpell = eventInfo.GetProcSpell())
            return procSpell->GetPowerTypeCostAmount(POWER_RUNIC_POWER) > 0;

        return false;
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dk_icy_talons::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL_WITH_VALUE);
    }
};

// 194879 - Icy Talons
class spell_dk_icy_talons_buff : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_SMOTHERING_OFFENSE });
    }

    void HandleSmotheringOffense(WorldObject*& target) const
    {
        if (!GetCaster()->HasAura(SPELL_DK_SMOTHERING_OFFENSE))
            target = nullptr;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_dk_icy_talons_buff::HandleSmotheringOffense, EFFECT_1, TARGET_UNIT_CASTER);
    }
};

// 374277 - Improved Death Strike
class spell_dk_improved_death_strike : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DK_BLOOD })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_4 } });
    }

    void CalcHealIncrease(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        if (GetUnitOwner()->HasAura(SPELL_DK_BLOOD))
            amount = GetEffectInfo(EFFECT_3).CalcValue(GetCaster());
    }

    void CalcPowerCostReduction(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        if (GetUnitOwner()->HasAura(SPELL_DK_BLOOD))
            amount = GetEffectInfo(EFFECT_4).CalcValue(GetCaster());
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_improved_death_strike::CalcHealIncrease, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_improved_death_strike::CalcHealIncrease, EFFECT_1, SPELL_AURA_ADD_PCT_MODIFIER);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_improved_death_strike::CalcPowerCostReduction, EFFECT_2, SPELL_AURA_ADD_FLAT_MODIFIER);
    }
};

// 206940 - Mark of Blood
class spell_dk_mark_of_blood : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_MARK_OF_BLOOD_HEAL });
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        if (Unit* caster = GetCaster())
            caster->CastSpell(eventInfo.GetActionTarget(), SPELL_DK_MARK_OF_BLOOD_HEAL, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dk_mark_of_blood::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 207346 - Necrosis
class spell_dk_necrosis : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_NECROSIS_EFFECT });
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(eventInfo.GetActor(), SPELL_DK_NECROSIS_EFFECT, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dk_necrosis::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

static constexpr uint32 SPELL_DK_GLACIAL_ADVANCE = 194913;
static constexpr uint32 SPELL_DK_HOWLING_BLAST = 49184;

static bool IsFrostStrike(uint32 spellId)
{
    static constexpr uint32 FrostStrike = 49143;
    static constexpr uint32 Frostbane = 1228433;    // Frost Strike's override
    return spellId == FrostStrike || spellId == Frostbane;
}

// 207256 - Obliteration
class spell_dk_obliteration : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_OBLITERATION, SPELL_DK_OBLITERATION_RUNE_ENERGIZE, SPELL_DK_KILLING_MACHINE_PROC })
            && ValidateSpellEffect({ { SPELL_DK_OBLITERATION, EFFECT_1 } });
    }

    // Each cast of Frost Strike, Glacial Advance and Howling Blast grants Killing Machine, only during Pillar of Frost
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* cast = eventInfo.GetSpellInfo();
        return cast && (IsFrostStrike(cast->Id) || cast->Id == SPELL_DK_GLACIAL_ADVANCE || cast->Id == SPELL_DK_HOWLING_BLAST)
            && GetTarget()->HasAura(SPELL_DK_PILLAR_OF_FROST, GetTarget()->GetGUID());
    }

    void HandleProc(ProcEventInfo& /*eventInfo*/)
    {
        Unit* target = GetTarget();
        target->CastSpell(target, SPELL_DK_KILLING_MACHINE_PROC, TRIGGERED_FULL_MASK);

        if (AuraEffect const* oblitaration = target->GetAuraEffect(SPELL_DK_OBLITERATION, EFFECT_1))
            if (roll_chance(oblitaration->GetAmount()))
                target->CastSpell(target, SPELL_DK_OBLITERATION_RUNE_ENERGIZE, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_obliteration::CheckProc);
        AfterProc += AuraProcFn(spell_dk_obliteration::HandleProc);
    }
};

// 207200 - Permafrost
class spell_dk_permafrost : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_FROST_SHIELD });
    }

    void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        CastSpellExtraArgs args(aurEff);
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), aurEff->GetAmount()));
        GetTarget()->CastSpell(GetTarget(), SPELL_DK_FROST_SHIELD, args);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dk_permafrost::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 121916 - Glyph of the Geist (Unholy)
/// 6.x, does this belong here or in spell_generic? apply this in creature_template_addon? sniffs say this is always cast on raise dead.
class spell_dk_pet_geist_transform : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_GLYPH_OF_THE_GEIST });
    }

    bool Load() override
    {
        return GetCaster()->IsPet();
    }

    SpellCastResult CheckCast()
    {
        if (Unit* owner = GetCaster()->GetOwner())
            if (owner->HasAura(SPELL_DK_GLYPH_OF_THE_GEIST))
                return SPELL_CAST_OK;

        return SPELL_FAILED_SPELL_UNAVAILABLE;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dk_pet_geist_transform::CheckCast);
    }
};

// 147157 Glyph of the Skeleton (Unholy)
/// 6.x, does this belong here or in spell_generic? apply this in creature_template_addon? sniffs say this is always cast on raise dead.
class spell_dk_pet_skeleton_transform : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_GLYPH_OF_THE_SKELETON });
    }

    SpellCastResult CheckCast()
    {
        if (Unit* owner = GetCaster()->GetOwner())
            if (owner->HasAura(SPELL_DK_GLYPH_OF_THE_SKELETON))
                return SPELL_CAST_OK;

        return SPELL_FAILED_SPELL_UNAVAILABLE;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_dk_pet_skeleton_transform::CheckCast);
    }
};

// 61257 - Runic Power Back on Snare/Root
/// 7.1.5
class spell_dk_pvp_4p_bonus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_RUNIC_RETURN });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;

        return (spellInfo->GetAllEffectsMechanicMask() & ((1 << MECHANIC_ROOT) | (1 << MECHANIC_SNARE))) != 0;
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        eventInfo.GetActionTarget()->CastSpell(nullptr, SPELL_DK_RUNIC_RETURN, true);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_pvp_4p_bonus::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dk_pvp_4p_bonus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 46584 - Raise Dead
// Midnight: effect 0 triggers 1242866, an infinite dummy aura that is also the spell's ExcludeCasterAuraSpell
// (Raise Dead cannot be cast while the ghoul is up) and carries SPELL_ATTR1_DISMISS_PET_FIRST. The default
// trigger is prevented and 1242866 is cast here first, then the ghoul 52150, so the marker's pet dismissal never
// removes the new ghoul;
// spell_dk_raise_dead_marker removes 1242866 once the ghoul is gone.
class spell_dk_raise_dead : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_RAISE_DEAD_SUMMON, SPELL_DK_RAISE_DEAD_MARKER });
    }

    // the default TRIGGER_SPELL handler runs at launch and casts 1242866 on the next update, after the summon
    void PreventDefaultTrigger(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
    }

    void HandleSummon(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_DK_RAISE_DEAD_MARKER, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .SetTriggeringSpell(GetSpell()));

        SpellCastResult result = caster->CastSpell(nullptr, SPELL_DK_RAISE_DEAD_SUMMON, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .SetTriggeringSpell(GetSpell()));

        if (sLog->ShouldLog("spells.dk", LOG_LEVEL_DEBUG))
        {
            Player* player = caster->ToPlayer();
            Pet* pet = player ? player->GetPet() : nullptr;
            TC_LOG_DEBUG("spells.dk", "Raise Dead: {} 52150 cast result {}, pet {} entry {} alive {}",
                caster->GetName(), uint32(result), pet ? pet->GetGUID().ToString() : "none", pet ? pet->GetEntry() : 0, pet ? pet->IsAlive() : false);
        }
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_dk_raise_dead::PreventDefaultTrigger, EFFECT_0, SPELL_EFFECT_TRIGGER_SPELL);
        OnEffectLaunchTarget += SpellEffectFn(spell_dk_raise_dead::PreventDefaultTrigger, EFFECT_0, SPELL_EFFECT_TRIGGER_SPELL);
        OnEffectHitTarget += SpellEffectFn(spell_dk_raise_dead::HandleSummon, EFFECT_0, SPELL_EFFECT_TRIGGER_SPELL);
    }
};

// 55090 - Scourge Strike
// 207311 - Clawing Shadows
// 433895 - Vampiric Strike
// Lesser Ghoul 1254252 effect 1 names Vampiric Strike 433895; the aura guard below keeps Blood's Vampiric Strike (no 1254252) unaffected.
// Lesser Ghoul 1254252 has ProcTypeMask2 PROC_FLAG_2_CAST_SUCCESSFUL but only SPELL_AURA_SET_ACTION_BUTTON_SPELL_COUNT
// effects, so the core generates no proc entry for it: the successful strike consumes one stack here and summons a
// Lesser Ghoul 275430 (creature 237409).
class spell_dk_scourge_strike_lesser_ghoul : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_LESSER_GHOUL_BUFF, SPELL_DK_LESSER_GHOUL_SUMMON });
    }

    void HandleLesserGhoul()
    {
        Unit* caster = GetCaster();
        TC_LOG_DEBUG("spells.dk", "Vampiric Strike: {} cast {}, 433899 {}, 434153 {}", caster->GetName(), GetSpellInfo()->Id,
            caster->HasAura(433899) ? "present" : "absent", caster->HasAura(434153) ? "present" : "absent");
        Aura* lesserGhoul = caster->GetAura(SPELL_DK_LESSER_GHOUL_BUFF);
        if (!lesserGhoul)
            return;

        SpellCastResult result = caster->CastSpell(caster, SPELL_DK_LESSER_GHOUL_SUMMON, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .SetTriggeringSpell(GetSpell()));
        uint8 stacksLeft = lesserGhoul->GetStackAmount() - 1;
        lesserGhoul->ModStackAmount(-1, AURA_REMOVE_BY_EXPIRE);

        if (sLog->ShouldLog("spells.dk", LOG_LEVEL_DEBUG))
        {
            std::list<TempSummon*> lesserGhouls;
            caster->GetAllMinionsByEntry(lesserGhouls, NPC_DK_LESSER_GHOUL);
            TC_LOG_DEBUG("spells.dk", "Lesser Ghoul: {} spell {} consumed a 1254252 stack ({} left), 275430 cast result {}, {} creature {} out",
                caster->GetName(), GetSpellInfo()->Id, stacksLeft, uint32(result), lesserGhouls.size(), uint32(NPC_DK_LESSER_GHOUL));
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_scourge_strike_lesser_ghoul::HandleLesserGhoul);
    }
};

// 77575 - Outbreak: Virulent Plague 191587 and Dread Plague 1240996 land on the cast target only (every DB2 effect has ImplicitTarget 6). The cast target's hit
// casts Outbreak 196780 on it, whose area (8 yd around the target) spreads Virulent Plague to every enemy around it.
class spell_dk_outbreak : public SpellScript
{
    static constexpr uint32 SPELL_OUTBREAK_AOE = 196780;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_OUTBREAK_AOE });
    }

    void HandleSpread(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        if (!target)
            return;
        SpellCastResult const result = GetCaster()->CastSpell(target, SPELL_OUTBREAK_AOE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
        TC_LOG_DEBUG("spells.dk", "Outbreak: {} spell {} spread cast {} on {} result {}", GetCaster()->GetName(), GetSpellInfo()->Id, SPELL_OUTBREAK_AOE, target->GetName(), uint32(result));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_outbreak::HandleSpread, EFFECT_1, SPELL_EFFECT_TRIGGER_SPELL);
    }
};

// 196780 - Outbreak (spread): the dummy effect hits every enemy around the cast target; each other than the target gets Virulent Plague 191587 from the DK.
class spell_dk_outbreak_aoe : public SpellScript
{
    static constexpr uint32 SPELL_VIRULENT_PLAGUE = 191587;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_VIRULENT_PLAGUE });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        if (!target)
            return;
        ++_hit;
        if (target == GetExplTargetUnit())
            return;
        GetCaster()->CastSpell(target, SPELL_VIRULENT_PLAGUE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
        ++_spread;
        _guids += target->GetGUID().ToString() + " ";
    }

    void HandleAfterCast()
    {
        TC_LOG_DEBUG("spells.dk", "Outbreak: {} spread Virulent Plague to {} targets (area hit {}, besides the cast target): {}",
            GetCaster()->GetName(), _spread + 1, _hit, _guids);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_outbreak_aoe::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_dk_outbreak_aoe::HandleAfterCast);
    }

    uint32 _hit = 0;
    uint32 _spread = 0;
    std::string _guids;
};

// 207317 - Epidemic / 383269 - Graveyard: the dummy effect hits every enemy around the caster; only those carrying the caster's Virulent Plague or Dread Plague
// take the damage spell (212739 / 383313). Epidemic also extends the plagues by Outbreak's effect 2 amount (milliseconds).
class spell_dk_epidemic_graveyard : public SpellScript
{
    static constexpr uint32 SPELL_EPIDEMIC = 207317;
    static constexpr uint32 SPELL_EPIDEMIC_DAMAGE = 212739;
    static constexpr uint32 SPELL_GRAVEYARD_DAMAGE = 383313;
    static constexpr uint32 SPELL_OUTBREAK = 77575;
    static constexpr std::array<uint32, 3> Plagues = { 191587, 251966, 1240996 };

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EPIDEMIC_DAMAGE, SPELL_GRAVEYARD_DAMAGE, SPELL_OUTBREAK });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        targets.remove_if([&](WorldObject* obj)
        {
            Unit* unit = obj->ToUnit();
            if (!unit)
                return true;
            for (uint32 plague : Plagues)
                if (unit->HasAura(plague, caster->GetGUID()))
                    return false;
            return true;
        });
        _plagued = uint32(targets.size());
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;
        bool const epidemic = GetSpellInfo()->Id == SPELL_EPIDEMIC;
        SpellCastResult const result = caster->CastSpell(target, epidemic ? SPELL_EPIDEMIC_DAMAGE : SPELL_GRAVEYARD_DAMAGE,
            CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
        TC_LOG_DEBUG("spells.dk", "Epidemic/Graveyard: {} spell {} damage cast on {} result {}", caster->GetName(), GetSpellInfo()->Id, target->GetName(), uint32(result));
        ++_casts;
        if (epidemic)
        {
            int32 const extend = sSpellMgr->AssertSpellInfo(SPELL_OUTBREAK, DIFFICULTY_NONE)->GetEffect(EFFECT_2).CalcValue();
            for (uint32 plague : Plagues)
                if (Aura* aura = target->GetAura(plague, caster->GetGUID()))
                    if (!aura->IsPermanent() && extend > 0)
                    {
                        aura->SetMaxDuration(std::max(aura->GetMaxDuration(), aura->GetDuration() + extend));
                        aura->SetDuration(aura->GetDuration() + extend);
                    }
        }
    }

    void HandleAfterCast()
    {
        TC_LOG_DEBUG("spells.dk", "Epidemic/Graveyard: {} spell {} plagued targets {} damage casts {}",
            GetCaster()->GetName(), GetSpellInfo()->Id, _plagued, _casts);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_epidemic_graveyard::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_dk_epidemic_graveyard::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_dk_epidemic_graveyard::HandleAfterCast);
    }

    uint32 _plagued = 0;
    uint32 _casts = 0;
};

// 212739 - Epidemic damage / 383313 - Graveyard damage: effect 1 is the splash around the target; the infected enemy takes only effect 0
class spell_dk_epidemic_graveyard_damage : public SpellScript
{
    void FilterSplash(std::list<WorldObject*>& targets)
    {
        if (Unit* explicitTarget = GetExplTargetUnit())
            targets.remove(explicitTarget);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_epidemic_graveyard_damage::FilterSplash, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 1242174 - Necrotic Coil: the DB2 effects 0 and 2 create area triggers that have no create-properties rows. The hit on the cast target (effect 1) casts
// Shadowstrike 1242172 on the target and up to (Forbidden Knowledge effect 1 amount - 1) enemies in the band from the caster through the target, and
// Shadow 1242178 on every enemy in that band.
class spell_dk_necrotic_coil : public SpellScript
{
    static constexpr uint32 SPELL_SHADOWSTRIKE = 1242172;
    static constexpr uint32 SPELL_SHADOW = 1242178;
    static constexpr uint32 SPELL_FORBIDDEN_KNOWLEDGE = 1242158;
    static constexpr float BAND_WIDTH = 5.0f;
    static constexpr float BAND_PAST_TARGET = 5.0f;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHADOWSTRIKE, SPELL_SHADOW, SPELL_FORBIDDEN_KNOWLEDGE });
    }

    void SkipAreaTrigger(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;

        float const dist = caster->GetExactDist2d(target);
        float const dx = dist > 0.01f ? (target->GetPositionX() - caster->GetPositionX()) / dist : std::cos(caster->GetOrientation());
        float const dy = dist > 0.01f ? (target->GetPositionY() - caster->GetPositionY()) / dist : std::sin(caster->GetOrientation());
        float const maxAlong = dist + BAND_PAST_TARGET;

        std::list<Unit*> units;
        auto check = [&](Unit* unit)
        {
            if (unit == target || !unit->IsAlive() || !caster->IsValidAttackTarget(unit))
                return false;
            float const vx = unit->GetPositionX() - caster->GetPositionX();
            float const vy = unit->GetPositionY() - caster->GetPositionY();
            float const along = vx * dx + vy * dy;
            float const perp = std::fabs(vx * dy - vy * dx);
            return along >= 0.0f && along <= maxAlong && perp <= BAND_WIDTH;
        };
        Trinity::UnitListSearcher searcher(caster, units, check);
        Cell::VisitAllObjects(caster, searcher, maxAlong + BAND_WIDTH);

        units.sort([&](Unit const* a, Unit const* b) { return target->GetExactDist2d(a) < target->GetExactDist2d(b); });

        AuraEffect const* knowledge = caster->GetAuraEffect(SPELL_FORBIDDEN_KNOWLEDGE, EFFECT_1);
        uint32 const maxStrikes = knowledge ? uint32(std::max(knowledge->GetAmountAsInt(), 1)) : 3;

        CastSpellExtraArgs args = CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell());
        uint32 strikes = 0;
        uint32 shadows = 0;
        caster->CastSpell(target, SPELL_SHADOWSTRIKE, args);
        ++strikes;
        caster->CastSpell(target, SPELL_SHADOW, args);
        ++shadows;
        for (Unit* unit : units)
        {
            if (strikes < maxStrikes)
            {
                caster->CastSpell(unit, SPELL_SHADOWSTRIKE, args);
                ++strikes;
            }
            caster->CastSpell(unit, SPELL_SHADOW, args);
            ++shadows;
        }
        TC_LOG_DEBUG("spells.dk", "Necrotic Coil: {} spell {} band targets {} (incl. cast target) {} 1242172 casts, {} 1242178 casts",
            caster->GetName(), GetSpellInfo()->Id, units.size() + 1, strikes, shadows);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_dk_necrotic_coil::SkipAreaTrigger, EFFECT_0, SPELL_EFFECT_CREATE_AREATRIGGER);
        OnEffectHit += SpellEffectFn(spell_dk_necrotic_coil::SkipAreaTrigger, EFFECT_2, SPELL_EFFECT_CREATE_AREATRIGGER);
        OnEffectHitTarget += SpellEffectFn(spell_dk_necrotic_coil::HandleHit, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// 433901 - Vampiric Strike (San'layn passive): "Your Death Coil, Epidemic and Death Strike have a 25% chance to make your next Scourge Strike/Clawing Shadows
// become Vampiric Strike." The DB2 effect is a proc-trigger with no trigger spell, so the proc is cast here: 25% (EFFECT_0 amount) grants 433899, an infinite
// OVERRIDE_ACTIONBAR_SPELLS buff that spell_dk_vampiric_strike spends. Nothing is rolled while Gift of the San'layn 434153 replaces the strike anyway. Matching by spell id, not family mask: Death Strike and Necrotic Coil share mask bits with 433895.
class spell_dk_vampiric_strike_passive : public AuraScript
{
    static constexpr uint32 SPELL_PROC_BUFF = 433899;
    static constexpr uint32 SPELL_DEATH_STRIKE = 49998;
    static constexpr uint32 SPELL_EPIDEMIC_DAMAGE = 212739;
    static constexpr uint32 SPELL_GRAVEYARD_DAMAGE = 383313;
    static constexpr uint32 SPELL_SHADOWSTRIKE = 1242172;
    static constexpr uint32 SPELL_SHADOW = 1242178;
    static constexpr uint32 SPELL_GIFT_OF_THE_SANLAYN = 434153;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PROC_BUFF, SPELL_DK_UNHOLY });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || GetTarget()->HasAura(SPELL_GIFT_OF_THE_SANLAYN))
            return false;
        switch (spellInfo->Id)
        {
            case SPELL_DK_DEATH_COIL_DAMAGE:
            case SPELL_SHADOWSTRIKE:
            case SPELL_SHADOW:
            case SPELL_DEATH_STRIKE:
                break;
            case SPELL_EPIDEMIC_DAMAGE:
            case SPELL_GRAVEYARD_DAMAGE:
                if (!GetTarget()->HasAura(SPELL_DK_UNHOLY))
                    return false;
                break;
            default:
                return false;
        }
        // one roll per player cast: the damage spells of one Epidemic / Graveyard / Necrotic Coil / Death Coil are separate Spells with the cast's id as original cast id
        if (Spell const* spell = eventInfo.GetProcSpell())
        {
            ObjectGuid const key = spell->m_originalCastId.IsEmpty() ? spell->m_castId : spell->m_originalCastId;
            if (key == _lastCast)
                return false;
            _lastCast = key;
        }
        return true;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* target = GetTarget();
        double chance = aurEff->GetAmount();
        // Blood-Soaked Ground 434033: effect 1 more percent inside Death and Decay
        if (AuraEffect const* soaked = target->HasAura(SPELL_DK_BLOOD_SOAKED_GROUND_BUFF) ? target->GetAuraEffect(SPELL_DK_BLOOD_SOAKED_GROUND, EFFECT_1) : nullptr)
            chance += soaked->GetAmount();
        bool const rolled = roll_chance(float(chance));
        TC_LOG_DEBUG("spells.dk", "Vampiric Strike: {} {} proc roll {}", target->GetName(), eventInfo.GetSpellInfo()->Id, rolled ? "hit" : "miss");
        if (rolled)
            target->CastSpell(target, SPELL_PROC_BUFF, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_vampiric_strike_passive::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dk_vampiric_strike_passive::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }

    ObjectGuid _lastCast;
};

// 433899 - Vampiric Strike (proc buff): trace line for each apply and removal
class spell_dk_vampiric_strike_buff : public AuraScript
{
    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        TC_LOG_DEBUG("spells.dk", "Vampiric Strike: {} 433899 applied", GetTarget()->GetName());
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        TC_LOG_DEBUG("spells.dk", "Vampiric Strike: {} 433899 removed", GetTarget()->GetName());
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dk_vampiric_strike_buff::HandleApply, EFFECT_0, SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_vampiric_strike_buff::HandleRemove, EFFECT_0, SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS, AURA_EFFECT_HANDLE_REAL);
    }
};

// 433895 - Vampiric Strike: the cast spends the 433899 proc buff, except while Gift of the San'layn 434153 already turns every
// Heart Strike / Scourge Strike into Vampiric Strike. A script rather than a spell_proc Charges entry because 433895's class mask
// (mask2 0x08000800, mask4 0x80000000) overlaps Death Strike and Necrotic Coil, which would spend the buff they grant.
class spell_dk_vampiric_strike : public SpellScript
{
    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        TC_LOG_DEBUG("spells.dk", "Vampiric Strike: {} cast 433895, 433899 {}, 434153 {}", caster->GetName(),
            caster->HasAura(433899) ? "present" : "absent", caster->HasAura(434153) ? "present" : "absent");
        // Transfusion 1265574: every rune weapon out gets a stack of 1265577
        if (caster->HasAura(1265574))
            for (Unit* controlled : std::vector<Unit*>(caster->m_Controlled.begin(), caster->m_Controlled.end()))
                if (controlled->GetEntry() == NPC_DK_DANCING_RUNE_WEAPON && controlled->IsAlive())
                    // effect 0 is the ghoul's percent; a rune weapon takes effect 2's
                    controlled->CastSpell(controlled, 1265577, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, 0));
        if (caster->HasAura(433899) && !caster->HasAura(434153))
        {
            caster->RemoveAurasDueToSpell(433899);
            TC_LOG_DEBUG("spells.dk", "Vampiric Strike: {} 433895 cast consumed 433899", caster->GetName());
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_vampiric_strike::HandleAfterCast);
    }
};

// 433895 - Vampiric Strike, with Infliction of Sorrow 434143 (Blood): a Vampiric Strike that hits an enemy carrying the death knight's
// Blood Plague 55078 extends it by EFFECT_2 ms and deals EFFECT_1 % of the plague's remaining damage as 434144.
class spell_dk_infliction_of_sorrow : public SpellScript
{
    static constexpr uint32 SPELL_INFLICTION_OF_SORROW = 434143;
    static constexpr uint32 SPELL_INFLICTION_OF_SORROW_DAMAGE = 434144;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_INFLICTION_OF_SORROW, EFFECT_2 } }) && ValidateSpellInfo({ SPELL_INFLICTION_OF_SORROW_DAMAGE, SPELL_DK_BLOOD_PLAGUE });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_INFLICTION_OF_SORROW) && GetCaster()->HasAura(SPELL_DK_BLOOD);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        Aura* plague = target->GetAura(SPELL_DK_BLOOD_PLAGUE, caster->GetGUID());
        if (!plague)
            return;
        AuraEffect* tick = plague->GetEffect(EFFECT_0);
        if (!tick || !tick->GetPeriod())
            return;

        // Blood Plague's tick has no base points, only an attack power coefficient: the tick amount with the caster's damage bonuses is
        // the estimated amount, the raw amount is 0.
        AuraEffect const* talent = caster->GetAuraEffect(SPELL_INFLICTION_OF_SORROW, EFFECT_1);
        AuraEffect const* extend = caster->GetAuraEffect(SPELL_INFLICTION_OF_SORROW, EFFECT_2);
        int32 const remainingTicks = tick->GetRemainingTicks();
        float const tickAmount = tick->GetEstimatedAmount().value_or(tick->GetAmount());
        int32 const damage = talent ? int32(CalculatePct(tickAmount * remainingTicks, talent->GetAmount())) : 0;
        TC_LOG_DEBUG("spells.dk", "Infliction of Sorrow: {} on {}: plague tick {:.0f} x {} remaining ticks, {}% = {}", caster->GetName(),
            target->GetName(), tickAmount, remainingTicks, talent ? talent->GetAmount() : 0, damage);

        if (extend)
        {
            int32 const duration = plague->GetDuration() + extend->GetAmount();
            plague->SetMaxDuration(std::max(plague->GetMaxDuration(), duration));
            plague->SetDuration(duration);
        }

        if (damage > 0)
            caster->CastSpell(target, SPELL_INFLICTION_OF_SORROW_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, damage));
    }

    void Register() override
    {
        // EFFECT_4 is Blood's damage effect (spell_dk_vampiric_strike_spec_damage)
        OnEffectHitTarget += SpellEffectFn(spell_dk_infliction_of_sorrow::HandleHit, EFFECT_4, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 433895 - Vampiric Strike: the tooltip deals $?a137007[$s1][$s5]. EFFECT_0 (single target) is Unholy's damage, EFFECT_4 (the target and
// enemies near it) every other spec's, Blood's included; a rune weapon (no spec aura) strikes with EFFECT_4 like its Blood owner.
class spell_dk_vampiric_strike_spec_damage : public SpellScript
{
    static constexpr uint32 SPELL_HEART_STRIKE = 206930;

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_4 }, { SPELL_HEART_STRIKE, EFFECT_1 } }) && ValidateSpellInfo({ SPELL_DK_UNHOLY });
    }

    void PreventUnholyEffect(SpellEffIndex effIndex)
    {
        if (!GetCaster()->HasAura(SPELL_DK_UNHOLY))
            PreventHitDefaultEffect(effIndex);
    }

    void PreventOtherSpecEffect(SpellEffIndex effIndex)
    {
        if (GetCaster()->HasAura(SPELL_DK_UNHOLY))
            PreventHitDefaultEffect(effIndex);
    }

    // Blood strikes as many enemies as its Heart Strike, one more than its target and Cleaving Strikes' in Death and Decay.
    void LimitTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        if (caster->HasAura(SPELL_DK_UNHOLY))
            return;

        SpellInfo const* heartStrike = sSpellMgr->AssertSpellInfo(SPELL_HEART_STRIKE, DIFFICULTY_NONE);
        int32 count = heartStrike->GetEffect(EFFECT_1).ChainTargets;
        // the modifiers that match only this spell are Unholy's
        if (Player* modOwner = caster->GetSpellModOwner())
            modOwner->ApplySpellMod(heartStrike, SpellModOp::ChainTargets, count);

        Unit* struck = GetExplTargetUnit();
        size_t const listed = targets.size();
        std::erase(targets, struck);
        bool const hasStruck = targets.size() != listed;
        targets.sort(Trinity::ObjectDistanceOrderPred(struck ? static_cast<WorldObject const*>(struck) : caster));
        size_t const others = size_t(std::max(count - int32(hasStruck), 0));
        if (targets.size() > others)
            targets.resize(others);
        if (hasStruck)
            targets.push_front(struck);
    }

    // Cleaving Strikes raises Unholy's strikes only; its modifier matches this spell for every specialization.
    void RemoveUnholyBonus(SpellEffectInfo const& effectInfo, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (effectInfo.EffectIndex != EFFECT_4)
            return;
        if (AuraEffect const* cleavingStrikes = GetCaster()->GetAuraEffect(SPELL_DK_CLEAVING_STRIKES, EFFECT_3))
            pctMod /= 1.0f + float(cleavingStrikes->GetAmount()) / 100.0f;
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_vampiric_strike_spec_damage::LimitTargets, EFFECT_4, TARGET_UNIT_DEST_AREA_ENEMY);
        CalcDamage += SpellCalcDamageFn(spell_dk_vampiric_strike_spec_damage::RemoveUnholyBonus);
        OnEffectLaunchTarget += SpellEffectFn(spell_dk_vampiric_strike_spec_damage::PreventUnholyEffect, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        OnEffectLaunchTarget += SpellEffectFn(spell_dk_vampiric_strike_spec_damage::PreventOtherSpecEffect, EFFECT_4, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 434422 - Vampiric Strike (heal): EFFECT_0 (heal pct) has no base points, the percent of maximum health is EFFECT_1 for Blood and EFFECT_2
// for Unholy (SimulationCraft; Blood's logged heals are 1 percent).
class spell_dk_vampiric_strike_heal : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } }) && ValidateSpellInfo({ SPELL_DK_UNHOLY });
    }

    void HandleHeal(SpellEffIndex /*effIndex*/)
    {
        SpellEffIndex const pctIndex = GetCaster()->HasAura(SPELL_DK_UNHOLY) ? EFFECT_2 : EFFECT_1;
        SetEffectValue(GetEffectInfo(pctIndex).CalcValue(GetCaster()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_vampiric_strike_heal::HandleHeal, EFFECT_0, SPELL_EFFECT_HEAL_PCT);
    }
};

// 49998 - Death Strike, 195182 - Marrowrend: Death Knight Blood 12.1 Class Set 2pc 1296650 - each Death Strike adds a stack of Blood Debt
// 1310372 (up to 10); a Marrowrend at full stacks consumes it for Relentless Rider's Strength 1300369. With the 4pc 1296651 that Marrowrend
// also generates effect 0 charges of Bone Shield and strikes with Bloody Demise 1310571.
class spell_dk_blood_12_1_class_set_2pc : public SpellScript
{
    static constexpr uint32 SPELL_SET_2PC = 1296650;
    static constexpr uint32 SPELL_SET_4PC = 1296651;
    static constexpr uint32 SPELL_BLOODY_DEMISE = 1310571;
    static constexpr uint32 SPELL_BLOOD_DEBT = 1310372;
    static constexpr uint32 SPELL_RELENTLESS_RIDERS_STRENGTH = 1300369;
    static constexpr uint32 SPELL_DEATH_STRIKE = 49998;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SET_2PC, SPELL_SET_4PC, SPELL_BLOODY_DEMISE, SPELL_BLOOD_DEBT, SPELL_RELENTLESS_RIDERS_STRENGTH });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_SET_2PC);
    }

    void HandleAfterCast()
    {
        Unit* caster = GetCaster();
        if (GetSpellInfo()->Id == SPELL_DEATH_STRIKE)
        {
            caster->CastSpell(caster, SPELL_BLOOD_DEBT, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
            return;
        }

        Aura* debt = caster->GetAura(SPELL_BLOOD_DEBT);
        if (!debt || debt->GetStackAmount() < debt->GetSpellInfo()->StackAmount)
            return;
        caster->RemoveAura(debt);
        caster->CastSpell(caster, SPELL_RELENTLESS_RIDERS_STRENGTH, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
        TC_LOG_DEBUG("spells.dk", "Blood Debt: {} Marrowrend consumed 10 stacks for 1300369", caster->GetName());

        AuraEffect const* fourPieces = caster->GetAuraEffect(SPELL_SET_4PC, EFFECT_0);
        if (!fourPieces)
            return;
        for (int32 i = 0; i < fourPieces->GetAmountAsInt(); ++i)
            caster->CastSpell(caster, SPELL_DK_BONE_SHIELD, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
        if (Unit* target = GetExplTargetUnit(); target && target->IsAlive())
            caster->CastSpell(target, SPELL_BLOODY_DEMISE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_blood_12_1_class_set_2pc::HandleAfterCast);
    }
};

// 1310372 - Blood Debt: Strength by $s1/10 % per stack; the effect's points are tenths of a percent.
class spell_dk_blood_debt : public AuraScript
{
    void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        amount /= 10;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_blood_debt::CalcAmount, EFFECT_0, SPELL_AURA_MOD_TOTAL_STAT_PERCENTAGE);
    }
};

// 433925 - Essence of the Blood Queen: "increasing your Haste by ${$s1/10}.1%" per stack. Effect 0 holds the haste in tenths of a
// percent (10 = 1%), so the amount is divided by 10 after the spell modifiers (Gift of the San'layn 434153) and before the stack count.
class spell_dk_essence_of_the_blood_queen : public AuraScript
{
    void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        amount /= 10;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_essence_of_the_blood_queen::CalcAmount, EFFECT_0, SPELL_AURA_MOD_MELEE_RANGED_CASTING_HASTE);
    }
};

// 434153 - Gift of the San'layn: increases Essence of the Blood Queen's effectiveness by $?a137007[$434153s1][$434153s4]%. EFFECT_0, 1, 6
// and 8 (80%) are Unholy's modifiers, EFFECT_3, 4 and 7 (200%) every other spec's; the other spec's set is zeroed so they do not multiply.
class spell_dk_gift_of_the_sanlayn_spec : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_8 } }) && ValidateSpellInfo({ SPELL_DK_UNHOLY });
    }

    void ZeroUnlessUnholy(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        if (!GetUnitOwner()->HasAura(SPELL_DK_UNHOLY))
            amount = 0;
    }

    void ZeroIfUnholy(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        if (GetUnitOwner()->HasAura(SPELL_DK_UNHOLY))
            amount = 0;
    }

    void Register() override
    {
        for (SpellEffIndex unholy : { EFFECT_0, EFFECT_1, EFFECT_6, EFFECT_8 })
            DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_gift_of_the_sanlayn_spec::ZeroUnlessUnholy, unholy, SPELL_AURA_ADD_PCT_MODIFIER_BY_SPELL_LABEL);
        for (SpellEffIndex other : { EFFECT_3, EFFECT_4, EFFECT_7 })
            DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_gift_of_the_sanlayn_spec::ZeroIfUnholy, other, SPELL_AURA_ADD_PCT_MODIFIER_BY_SPELL_LABEL);
    }
};

// 1233448 - Dark Transformation (aura on the pet): with Gift of the San'layn 434152 the owner gets 434153 (Vampiric Strike replaces Scourge Strike /
// Clawing Shadows) for the aura's remaining duration; any removal of the aura (expiry, Blightfall, pet gone) removes it.
class spell_dk_dark_transformation_gift : public AuraScript
{
    static constexpr uint32 SPELL_GIFT_TALENT = 434152;
    static constexpr uint32 SPELL_GIFT_BUFF = 434153;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_GIFT_TALENT, SPELL_GIFT_BUFF });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* owner = GetTarget()->GetOwner();
        if (!owner || !owner->HasAura(SPELL_GIFT_TALENT))
            return;
        owner->RemoveAurasDueToSpell(SPELL_GIFT_BUFF);
        owner->CastSpell(owner, SPELL_GIFT_BUFF, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        if (Aura* gift = owner->GetAura(SPELL_GIFT_BUFF))
        {
            gift->SetMaxDuration(GetDuration());
            gift->SetDuration(GetDuration());
        }
        TC_LOG_DEBUG("spells.dk", "Gift of the San'layn: {} 434153 applied for {} ms", owner->GetName(), GetDuration());
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* owner = GetTarget()->GetOwner();
        if (owner && owner->HasAura(SPELL_GIFT_BUFF))
        {
            owner->RemoveAurasDueToSpell(SPELL_GIFT_BUFF);
            TC_LOG_DEBUG("spells.dk", "Gift of the San'layn: {} 434153 removed", owner->GetName());
        }
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dk_dark_transformation_gift::HandleApply, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_dark_transformation_gift::HandleRemove, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1242866 - Raise Dead (the marker aura Raise Dead 46584 applies and excludes itself on)
// Nothing in the DB2 removes it when the ghoul dies or is dismissed, so it would lock Raise Dead until the
// owner dies: check once a second and drop it while the owner has no pet (a pet unsummoned for a mount keeps it).
class spell_dk_raise_dead_marker : public AuraScript
{
    static void CalcPeriodic(AuraScript const&, AuraEffect const* /*aurEff*/, bool& isPeriodic, int32& amplitude)
    {
        isPeriodic = true;
        amplitude = 1 * IN_MILLISECONDS;
    }

    void HandleTick(AuraEffect const* /*aurEff*/)
    {
        Player* owner = GetTarget()->ToPlayer();
        if (!owner)
            return;

        if (owner->GetPet() || owner->GetTemporaryUnsummonedPetNumber())
            return;

        Remove();
    }

    void Register() override
    {
        DoEffectCalcPeriodic += AuraEffectCalcPeriodicFn(spell_dk_raise_dead_marker::CalcPeriodic, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dk_raise_dead_marker::HandleTick, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 440002 - Reaper of Souls (attached to 343294 - Soul Reaper)
class spell_dk_reaper_of_souls : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_REAPER_OF_SOULS_PROC });
    }

    bool IsAffectedByReaperOfSouls() const
    {
        if (Aura* reaperOfSouls = GetCaster()->GetAura(SPELL_DK_REAPER_OF_SOULS_PROC))
            return GetSpell()->m_appliedMods.contains(reaperOfSouls);
        return false;
    }

    void HandleDefault(WorldObject*& target) const
    {
        if (IsAffectedByReaperOfSouls())
            target = nullptr;
    }

    void HandleReaperOfSouls(SpellEffIndex effIndex)
    {
        if (!IsAffectedByReaperOfSouls())
            PreventHitDefaultEffect(effIndex);
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_dk_reaper_of_souls::HandleDefault, EFFECT_1, TARGET_UNIT_TARGET_ENEMY);
        OnEffectLaunch += SpellEffectFn(spell_dk_reaper_of_souls::HandleReaperOfSouls, EFFECT_3, SPELL_EFFECT_TRIGGER_SPELL);
    }
};

// 59057 - Rime
class spell_dk_rime : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    // "Frost Strike and Glacial Advance have a $s2% chance": one roll per cast, whatever it strikes
    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        SpellInfo const* cast = eventInfo.GetSpellInfo();
        if (!cast || !(IsFrostStrike(cast->Id) || cast->Id == SPELL_DK_GLACIAL_ADVANCE))
            return false;

        return roll_chance(GetSpellInfo()->GetEffect(EFFECT_1).CalcValue(GetTarget()));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dk_rime::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 326801 - Rune of Sanguination
class spell_dk_rune_of_sanguination : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_RUNE_OF_SANGUINATION_SATIATED });
    }

    // The heal 326808 applies Satiated 326809 through a 0 ms trigger event, and Satiated is a harmful
    // spell taken by the death knight: without these checks each Satiated hit procs the rune again and
    // the caster's EventProcessor::Update never runs out of due events.
    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage())
            return false;

        Unit const* target = GetTarget();
        if (target->HasAura(SPELL_DK_RUNE_OF_SANGUINATION_SATIATED))
            return false;

        return target->HealthBelowPct(aurEff->GetAmount());
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dk_rune_of_sanguination::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 343294 - Soul Reaper
// 469180 - Soul Reaper
class spell_dk_soul_reaper : public AuraScript
{
public:
    explicit spell_dk_soul_reaper(SpellEffIndex auraEffectIndex, Optional<SpellEffIndex> healthLimitEffectIndex)
        : _auraEffectIndex(auraEffectIndex), _healthLimitEffectIndex(healthLimitEffectIndex) { }

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_SOUL_REAPER, SPELL_DK_SOUL_REAPER_DAMAGE, SPELL_DK_RUNIC_CORRUPTION });
    }

    void HandleOnTick(AuraEffect const* aurEff) const
    {
        Unit* target = GetTarget();
        Unit* caster = GetCaster();
        if (!caster)
            return;

        if (!_healthLimitEffectIndex || target->GetHealthPct() < GetEffectInfo(*_healthLimitEffectIndex).CalcValue(caster))
            caster->CastSpell(target, SPELL_DK_SOUL_REAPER_DAMAGE, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = aurEff
            });
    }

    void RemoveEffect(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_DEATH)
            return;

        Player* caster = Object::ToPlayer(GetCaster());
        if (!caster)
            return;

        if (caster->isHonorOrXPTarget(GetTarget()))
            caster->CastSpell(caster, SPELL_DK_RUNIC_CORRUPTION, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = aurEff
            });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dk_soul_reaper::HandleOnTick, _auraEffectIndex, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_soul_reaper::RemoveEffect, _auraEffectIndex, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

private:
    SpellEffIndex _auraEffectIndex;
    Optional<SpellEffIndex> _healthLimitEffectIndex;
};

// Called by 383312 Abomination Limb and 49576 - Death Grip
// 454822 - Subduing Grasp
class spell_dk_subduing_grasp : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_SUBDUING_GRASP_TALENT, SPELL_DK_SUBDUING_GRASP_DEBUFF });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DK_SUBDUING_GRASP_TALENT);
    }

    void HandleSubduingGrasp(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_DK_SUBDUING_GRASP_DEBUFF, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        if (m_scriptSpellId == SPELL_DK_GOREFIENDS_GRASP)
            OnEffectHitTarget += SpellEffectFn(spell_dk_subduing_grasp::HandleSubduingGrasp, EFFECT_1, SPELL_EFFECT_SCRIPT_EFFECT);
        else
            OnEffectHitTarget += SpellEffectFn(spell_dk_subduing_grasp::HandleSubduingGrasp, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 374049 - Suppression
class spell_dk_suppression : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;

        return (spellInfo->GetAllEffectsMechanicMask() & MECHANIC_LOSS_CONTROL_MASK) != 0;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_suppression::CheckProc);
    }
};

// 242057 - Rune Empowered
class spell_dk_t20_2p_rune_empowered : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_PILLAR_OF_FROST, SPELL_DK_BREATH_OF_SINDRAGOSA });
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& procInfo)
    {
        Spell const* procSpell = procInfo.GetProcSpell();
        if (!procSpell)
            return;

        Aura* pillarOfFrost = GetTarget()->GetAura(SPELL_DK_PILLAR_OF_FROST);
        if (!pillarOfFrost)
            return;

        _runicPowerSpent += procSpell->GetPowerTypeCostAmount(POWER_RUNIC_POWER).value_or(0);
        // Breath of Sindragosa special case
        SpellInfo const* breathOfSindragosa = sSpellMgr->AssertSpellInfo(SPELL_DK_BREATH_OF_SINDRAGOSA, DIFFICULTY_NONE);
        if (procSpell->IsTriggeredByAura(breathOfSindragosa))
        {
            auto powerItr = std::find_if(breathOfSindragosa->PowerCosts.begin(), breathOfSindragosa->PowerCosts.end(),
                [](SpellPowerEntry const* power) { return power->PowerType == POWER_RUNIC_POWER && power->PowerPctPerSecond > 0.0f; });
            if (powerItr != breathOfSindragosa->PowerCosts.end())
                _runicPowerSpent += CalculatePct(GetTarget()->GetMaxPower(POWER_RUNIC_POWER), (*powerItr)->PowerPctPerSecond);
        }

        if (_runicPowerSpent >= 600)
        {
            pillarOfFrost->SetDuration(pillarOfFrost->GetDuration() + 1000);
            _runicPowerSpent -= 600;
        }
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dk_t20_2p_rune_empowered::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    int32 _runicPowerSpent = 0;
};

// 55233 - Vampiric Blood
class spell_dk_vampiric_blood : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated) const
    {
        canBeRecalculated = false;
        amount = CalculatePct(SpellEffectValue(GetUnitOwner()->GetMaxHealth()), GetEffectInfo(EFFECT_3).CalcValue(GetCaster()));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_vampiric_blood::CalculateAmount, EFFECT_1, SPELL_AURA_MOD_INCREASE_HEALTH);
    }
};

// 454851 - Vestigial Shell (attached to 48707 - Anti-Magic Shell)
class spell_dk_vestigial_shell : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_VESTIGIAL_SHELL_TALENT, SPELL_DK_VESTIGIAL_SHELL });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DK_VESTIGIAL_SHELL_TALENT);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_DK_VESTIGIAL_SHELL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_vestigial_shell::HandleAfterCast);
    }
};

// 273953 - Voracious (attached to 49998 - Death Strike)
class spell_dk_voracious : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DH_VORACIOUS_TALENT, SPELL_DH_VORACIOUS_LEECH });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DH_VORACIOUS_TALENT);
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_DH_VORACIOUS_LEECH, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_voracious::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 206967 - Will of the Necropolis: reduces the part of each hit that is taken below effect 2 percent of maximum health.
class spell_dk_will_of_the_necropolis : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    static void CalculateAmount(AuraScript const&, AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1;
    }

    void HandleAbsorb(AuraEffect const* /*aurEff*/, DamageInfo const& dmgInfo, uint32& absorbAmount) const
    {
        AuraEffect const* damageReduction = GetEffect(EFFECT_1);
        AuraEffect const* healthLimit = GetEffect(EFFECT_2);
        if (!damageReduction || !healthLimit)
            return;

        Unit const* target = GetTarget();
        absorbAmount = uint32(CalculatePct(BloodDeathKnightRules::DamageBelow(dmgInfo.GetDamage(), target->GetHealth(), target->GetMaxHealth(), healthLimit->GetAmount()),
            damageReduction->GetAmount()));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_will_of_the_necropolis::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_dk_will_of_the_necropolis::HandleAbsorb, EFFECT_0);
    }
};

// 45470 - Death Strike (heal): Mastery: Blood Shield 77513 turns a percent of the whole heal, overhealing included, into Blood Shield 77535.
class spell_dk_death_strike_heal : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_BLOOD_SHIELD_MASTERY, SPELL_DK_BLOOD_SHIELD_ABSORB, SPELL_DK_HEMOSTASIS });
    }

    void HandleHit()
    {
        Unit* caster = GetCaster();
        AuraEffect const* mastery = caster->GetAuraEffect(SPELL_DK_BLOOD_SHIELD_MASTERY, EFFECT_0);
        if (!mastery)
            return;
        double notCounted = 1.0;
        if (AuraEffect const* hemostasis = caster->GetAuraEffect(SPELL_DK_HEMOSTASIS, EFFECT_0))
            AddPct(notCounted, hemostasis->GetAmount());
        for (AuraEffect const* received : caster->GetAuraEffectsByType(SPELL_AURA_MOD_HEALING_PCT))
            if (received->GetAmount() > 0)
                AddPct(notCounted, received->GetAmount());
        double const shield = BloodDeathKnightRules::BloodShield(GetHitHeal(), mastery->GetAmount(), notCounted);
        auto held = [caster] { AuraEffect const* absorb = caster->GetAuraEffect(SPELL_DK_BLOOD_SHIELD_ABSORB, EFFECT_0); return absorb ? absorb->GetAmount() : 0.0; };
        double const before = held();
        caster->CastSpell(caster, SPELL_DK_BLOOD_SHIELD_ABSORB, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, shield));
        TC_LOG_DEBUG("spells.dk", "Death Strike: {} heal {} mastery {:.1f} not counted {:.2f} shield {:.0f}, held {:.0f} -> {:.0f}, max health {}", caster->GetName(),
            GetHitHeal(), mastery->GetAmount(), notCounted, shield, before, held(), caster->GetMaxHealth());
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_dk_death_strike_heal::HandleHit);
    }
};

// 77535 - Blood Shield: with what is left of the last one it holds up to effect 2 of the mastery, in percent of maximum health. The damage it
// absorbs does not count for the next Death Strike.
class spell_dk_blood_shield : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_DK_BLOOD_SHIELD_MASTERY, EFFECT_2 } });
    }

    void CapAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        if (AuraEffect const* cap = GetUnitOwner()->GetAuraEffect(SPELL_DK_BLOOD_SHIELD_MASTERY, EFFECT_2))
            amount = BloodDeathKnightRules::CapShield(amount, GetUnitOwner()->GetMaxHealth(), cap->GetSpellEffectInfo().CalcValue(GetCaster()));
    }

    void HandleAfterAbsorb(AuraEffect const* /*aurEff*/, DamageInfo& /*dmgInfo*/, uint32& absorbAmount)
    {
        if (Aura* taken = GetTarget()->GetAura(SPELL_DK_DEATH_STRIKE_ENABLER))
            if (spell_dk_death_strike_enabler* script = taken->GetScript<spell_dk_death_strike_enabler>())
                script->DiscountShield(absorbAmount);
    }

    void Register() override
    {
        AfterEffectAbsorb += AuraEffectAbsorbFn(spell_dk_blood_shield::HandleAfterAbsorb, EFFECT_0);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_blood_shield::CapAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
    }
};

// 195181 - Bone Shield: Ossuary 219788 while it has at least effect 0 of the talent 219786 charges.
class spell_dk_bone_shield : public AuraScript
{
    static constexpr uint32 SPELL_OSSUARY_TALENT = 219786;
    static constexpr uint32 SPELL_OSSUARY = 219788;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_OSSUARY }) && ValidateSpellEffect({ { SPELL_OSSUARY_TALENT, EFFECT_0 } });
    }

    void HandleStacks(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        AuraEffect const* talent = target->GetAuraEffect(SPELL_OSSUARY_TALENT, EFFECT_0);
        if (!talent || GetStackAmount() < talent->GetAmount())
            target->RemoveAurasDueToSpell(SPELL_OSSUARY);
        else if (!target->HasAura(SPELL_OSSUARY))
            target->CastSpell(target, SPELL_OSSUARY, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_OSSUARY);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dk_bone_shield::HandleStacks, EFFECT_0, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_bone_shield::HandleRemove, EFFECT_0, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 205723 - Red Thirst: each 10 Runic Power a cast spends takes 2 sec off Vampiric Blood's cooldown.
class spell_dk_red_thirst : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DK_VAMPIRIC_BLOOD }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Spell const* spell = eventInfo.GetProcSpell();
        return spell && spell->GetPowerTypeCostAmount(POWER_RUNIC_POWER).value_or(0) > 0;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        int32 const spent = eventInfo.GetProcSpell()->GetPowerTypeCostAmount(POWER_RUNIC_POWER).value_or(0);
        int32 const reduction = BloodDeathKnightRules::RedThirstMs(spent, aurEff->GetAmountAsInt(), GetEffect(EFFECT_1)->GetAmountAsInt());
        GetTarget()->GetSpellHistory()->ModifyCooldown(SPELL_DK_VAMPIRIC_BLOOD, -Milliseconds(reduction));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_red_thirst::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dk_red_thirst::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 391517 - Umbilicus Eternus (talent): the client data's proc flags cover every helpful cast and periodic hit; only Vampiric Blood starts it.
class spell_dk_umbilicus_eternus_talent : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_DK_VAMPIRIC_BLOOD;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_umbilicus_eternus_talent::CheckProc);
    }
};

// 391519 - Umbilicus Eternus (beside Vampiric Blood): counts the death knight's own Blood Plague damage and turns it into the absorb 391527 as it ends.
class spell_dk_umbilicus_eternus : public AuraScript
{
    static constexpr uint32 SPELL_UMBILICUS_TALENT = 391517;
    static constexpr uint32 SPELL_UMBILICUS_ABSORB = 391527;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_UMBILICUS_ABSORB, SPELL_DK_BLOOD_PLAGUE }) && ValidateSpellEffect({ { SPELL_UMBILICUS_TALENT, EFFECT_0 } });
    }

    // Vampiric Blood's duration has talents of its own
    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Aura const* vampiricBlood = GetTarget()->GetAura(SPELL_DK_VAMPIRIC_BLOOD))
        {
            SetMaxDuration(vampiricBlood->GetMaxDuration());
            SetDuration(vampiricBlood->GetDuration());
        }
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_DK_BLOOD_PLAGUE && eventInfo.GetDamageInfo();
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        _damage += double(eventInfo.GetDamageInfo()->GetDamage()) + eventInfo.GetDamageInfo()->GetAbsorb();
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_DEATH || _damage <= 0.0)
            return;
        double const factor = sSpellMgr->AssertSpellInfo(SPELL_UMBILICUS_TALENT, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValue(target);
        // Vampiric Blood ends with this aura: its share of maximum health does not raise the limit
        AuraEffect const* vampiricHealth = target->GetAuraEffect(SPELL_DK_VAMPIRIC_BLOOD, EFFECT_1);
        double const maxHealth = double(target->GetMaxHealth()) - (vampiricHealth ? vampiricHealth->GetAmount() : 0.0);
        double const shield = BloodDeathKnightRules::UmbilicusShield(_damage, factor, maxHealth);
        TC_LOG_DEBUG("spells.dk", "Umbilicus Eternus: {} plague damage {:.0f} shield {:.0f} max health {:.0f}", target->GetName(), _damage, shield, maxHealth);
        target->CastSpell(target, SPELL_UMBILICUS_ABSORB, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, shield));
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dk_umbilicus_eternus::HandleApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        DoCheckProc += AuraCheckProcFn(spell_dk_umbilicus_eternus::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dk_umbilicus_eternus::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_umbilicus_eternus::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

    double _damage = 0.0;
};

// 114556 - Purgatory: a fatal hit leaves one health; what it had beyond is absorbed and Shroud of Purgatory 116888 takes that much healing. Not
// while Perdition 123981 runs, except that further fatal hits during the Shroud add to it.
class spell_dk_purgatory : public AuraScript
{
    static constexpr uint32 SPELL_SHROUD_OF_PURGATORY = 116888;
    static constexpr uint32 SPELL_PERDITION = 123981;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SHROUD_OF_PURGATORY, SPELL_PERDITION });
    }

    void HandleAbsorb(AuraEffect const* /*aurEff*/, DamageInfo const& dmgInfo, uint32& absorbAmount)
    {
        Unit* target = GetTarget();
        if (AuraEffect* shroud = target->GetAuraEffect(SPELL_SHROUD_OF_PURGATORY, EFFECT_0))
        {
            PreventDefaultAction();
            absorbAmount = BloodDeathKnightRules::PurgatoryTakes(dmgInfo.GetDamage(), target->GetHealth());
            shroud->ChangeAmount(shroud->GetAmount() + absorbAmount);
            return;
        }
        if (target->HasAura(SPELL_PERDITION))
        {
            absorbAmount = 0;
            return;
        }

        PreventDefaultAction();
        absorbAmount = BloodDeathKnightRules::PurgatoryTakes(dmgInfo.GetDamage(), target->GetHealth());
        target->CastSpell(target, SPELL_PERDITION, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        target->CastSpell(target, SPELL_SHROUD_OF_PURGATORY, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, absorbAmount));
        TC_LOG_DEBUG("spells.dk", "Purgatory: {} fatal hit {}, {} absorbed", target->GetName(), dmgInfo.GetDamage(), absorbAmount);
    }

    void Register() override
    {
        OnEffectAbsorb += AuraEffectAbsorbOverkillFn(spell_dk_purgatory::HandleAbsorb, EFFECT_0);
    }
};

// 116888 - Shroud of Purgatory: the death knight dies when it ends with healing still to absorb.
class spell_dk_shroud_of_purgatory : public AuraScript
{
    void HandleRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE || aurEff->GetAmount() <= 0 || !target->IsAlive())
            return;
        TC_LOG_DEBUG("spells.dk", "Shroud of Purgatory: {} dies with {:.0f} healing unabsorbed", target->GetName(), aurEff->GetAmount());
        target->KillSelf();
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_shroud_of_purgatory::HandleRemove, EFFECT_0, SPELL_AURA_SCHOOL_HEAL_ABSORB, AURA_EFFECT_HANDLE_REAL);
    }
};

// 434029 - Vampiric Speed: up to effect 1 nearby allies, never the death knight.
class spell_dk_vampiric_speed : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        targets.remove(GetCaster());
        Trinity::Containers::RandomResize(targets, GetEffectInfo(EFFECT_1).CalcValue(GetCaster()));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_vampiric_speed::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 458753 - Bloodied Blade: a parry grants a stack of 460499; a parry at full stacks spends them on the Heart Strike 460501 and the Strength
// buff 460500, during which no stack is granted.
class spell_dk_bloodied_blade : public AuraScript
{
    static constexpr uint32 SPELL_STACKS = 460499;
    static constexpr uint32 SPELL_FINAL = 460500;
    static constexpr uint32 SPELL_HEART_STRIKE = 460501;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_STACKS, SPELL_FINAL, SPELL_HEART_STRIKE });
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        Unit* target = GetTarget();
        if (target->HasAura(SPELL_FINAL))
            return;
        CastSpellExtraArgs const args(TRIGGERED_FULL_MASK);
        Aura const* stacks = target->GetAura(SPELL_STACKS);
        if (!stacks || stacks->GetStackAmount() < stacks->GetSpellInfo()->StackAmount)
        {
            target->CastSpell(target, SPELL_STACKS, args);
            return;
        }
        target->RemoveAurasDueToSpell(SPELL_STACKS);
        target->CastSpell(target, SPELL_FINAL, args);
        if (Unit* attacker = eventInfo.GetActor(); attacker && attacker != target)
            target->CastSpell(attacker, SPELL_HEART_STRIKE, args);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dk_bloodied_blade::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1265790 - Boiling Point: each enemy a Heart Strike or Vampiric Strike hits has a chance (15 percent in SimulationCraft, not in the client data)
// to empower the next Blood Boil 1265968.
class spell_dk_boiling_point : public AuraScript
{
    static constexpr uint32 SPELL_EMPOWERED = 1265968;
    static constexpr float CHANCE_PER_ENEMY = 15.0f;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EMPOWERED });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == 206930 || spellInfo->Id == 433895 || spellInfo->Id == 460501) && roll_chance(CHANCE_PER_ENEMY);
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_EMPOWERED, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_boiling_point::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dk_boiling_point::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1265982 - Boiling Point (echo): the Blood Boil it was left by strikes again as it ends, with the same bonus.
class spell_dk_boiling_point_echo : public AuraScript
{
    static constexpr uint32 SPELL_EMPOWERED = 1265968;
    static constexpr uint32 SPELL_BLOOD_BOIL = 50842;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EMPOWERED, SPELL_BLOOD_BOIL });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_DEATH)
            target->CastSpell(target, SPELL_BLOOD_BOIL, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetCustomArg(true));
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_boiling_point_echo::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 81141 - Crimson Scourge: Visceral Strength 434157 grants 461130 when it is spent.
class spell_dk_crimson_scourge_buff : public AuraScript
{
    static constexpr uint32 SPELL_VISCERAL_STRENGTH_TALENT = 434157;
    static constexpr uint32 SPELL_VISCERAL_STRENGTH = 461130;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_VISCERAL_STRENGTH });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        AuraRemoveMode const mode = GetTargetApplication()->GetRemoveMode();
        if (mode != AURA_REMOVE_BY_EXPIRE && mode != AURA_REMOVE_BY_DEATH && GetDuration() > 0 && GetTarget()->HasAura(SPELL_VISCERAL_STRENGTH_TALENT))
            GetTarget()->CastSpell(GetTarget(), SPELL_VISCERAL_STRENGTH, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_crimson_scourge_buff::HandleRemove, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
    }
};

// 48792 - Icebound Fortitude: Bloody Fortitude 434136 adds up to its effect 0 percent less damage taken, by missing health.
class spell_dk_icebound_fortitude : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 }, { SPELL_DK_BLOODY_FORTITUDE, EFFECT_1 } });
    }

    bool Load() override
    {
        return GetCaster() && GetCaster()->HasAura(SPELL_DK_BLOODY_FORTITUDE);
    }

    void CalcPeriodic(AuraEffect const* /*aurEff*/, bool& isPeriodic, int32& amplitude)
    {
        isPeriodic = true;
        amplitude = 250;
    }

    void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        Unit* owner = GetUnitOwner();
        if (AuraEffect const* talent = owner->GetAuraEffect(SPELL_DK_BLOODY_FORTITUDE, EFFECT_0))
            amount -= CalculatePct(talent->GetAmount(), 100.0 - owner->GetHealthPct());
    }

    void HandleTick(AuraEffect const* /*aurEff*/)
    {
        if (AuraEffect* reduction = GetEffect(EFFECT_2))
            reduction->RecalculateAmount();
    }

    void Register() override
    {
        DoEffectCalcPeriodic += AuraEffectCalcPeriodicFn(spell_dk_icebound_fortitude::CalcPeriodic, EFFECT_1, SPELL_AURA_DUMMY);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dk_icebound_fortitude::HandleTick, EFFECT_1, SPELL_AURA_DUMMY);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_icebound_fortitude::CalcAmount, EFFECT_2, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN);
    }
};

// 434136 - Bloody Fortitude: a kill takes effect 1 sec off Icebound Fortitude's cooldown.
class spell_dk_bloody_fortitude : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_DK_ICEBOUND_FORTITUDE }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& /*eventInfo*/)
    {
        GetTarget()->GetSpellHistory()->ModifyCooldown(SPELL_DK_ICEBOUND_FORTITUDE, -Seconds(aurEff->GetAmountAsInt()));
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_dk_bloody_fortitude::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 374574 - Rune Mastery: a cast of an ability that costs Runes has a chance (15 percent in SimulationCraft, not in the client data) to grant 374585,
// also when a buff makes it free, as in the logged keys. Pseudo-random: the chance grows by the same step with every such cast since the last one and
// averages 15 percent.
class spell_dk_rune_mastery : public AuraScript
{
    static constexpr uint32 SPELL_RUNE_MASTERY_BUFF = 374585;
    static constexpr float CHANCE = 15.0f;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_RUNE_MASTERY_BUFF });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Spell const* spell = eventInfo.GetProcSpell();
        return spell && !spell->IsTriggered() && CostsRunes(spell->GetSpellInfo()) && roll_chance(CHANCE, _chance);
    }

    void HandleProc(ProcEventInfo& /*eventInfo*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_RUNE_MASTERY_BUFF, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_rune_mastery::CheckProc);
        OnProc += AuraProcFn(spell_dk_rune_mastery::HandleProc);
    }

    PseudoRandomDistributionState _chance;
};

// 55078 - Blood Plague: Inevitable 1280658 raises its damage by the target's missing health; a rune weapon's plague takes its owner's stats and
// goes on ticking after the weapon has left, dealt by its owner.
class spell_dk_blood_plague : public AuraScript
{
    static constexpr uint32 SPELL_INEVITABLE = 1280658;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_INEVITABLE, EFFECT_1 } });
    }

    static int32 WeaponPlagueTick(Player const* owner, AuraEffect const* aurEff)
    {
        return int32(owner->GetTotalAttackPowerValue(BASE_ATTACK) * aurEff->GetSpellEffectInfo().BonusCoefficientFromAP
            * (1.0 + (owner->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_DONE) + owner->GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY)) / 100.0));
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit const* caster = GetCaster(); caster && caster->GetEntry() == NPC_DK_DANCING_RUNE_WEAPON)
            _weaponOwner = caster->GetOwnerGUID();
    }

    // a tick with no caster in the world has nobody to take its damage from
    void HandleTick(AuraEffect const* aurEff)
    {
        if (_weaponOwner.IsEmpty() || GetCaster())
            return;
        PreventDefaultAction();
        Unit* target = GetTarget();
        Player* owner = ObjectAccessor::GetPlayer(*target, _weaponOwner);
        if (!owner || !target->IsAlive() || !owner->IsValidAttackTarget(target))
            return;

        SpellSchoolMask const schoolMask = GetSpellInfo()->GetSchoolMask();
        int32 const base = int32(WeaponPlagueTick(owner, aurEff) * owner->GetTotalAuraMultiplier(SPELL_AURA_MOD_DAMAGE_PCT_DONE_SUMMON));
        SpellNonMeleeDamage log(owner, target, GetSpellInfo(), GetAura()->GetSpellVisual(), schoolMask, GetAura()->GetCastId());
        log.damage = std::max(target->SpellDamageBonusTaken(owner, GetSpellInfo(), base, DOT), 0);
        if (roll_chance(target->SpellCritChanceTaken(owner, nullptr, aurEff, schoolMask, owner->SpellCritChanceDone(nullptr, aurEff, schoolMask))))
        {
            log.damage = Unit::SpellCriticalDamageBonus(owner, GetSpellInfo(), log.damage, target);
            log.HitInfo |= SPELL_HIT_TYPE_CRIT;
        }
        log.originalDamage = log.damage;
        log.periodicLog = true;
        CleanDamage const cleanDamage(0, 0, BASE_ATTACK, (log.HitInfo & SPELL_HIT_TYPE_CRIT) ? MELEE_HIT_CRIT : MELEE_HIT_NORMAL);
        Unit::DealDamage(owner, target, log.damage, &cleanDamage, DOT, schoolMask, GetSpellInfo(), true);
        owner->SendSpellNonMeleeDamageLog(&log);
    }

    void CalcTick(AuraEffect const* aurEff, Unit* victim, int32& damage, int32& flatMod, float& pctMod) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;
        // A Dancing Rune Weapon's plague: its owner's attack power and versatility, none of the owner's talents
        if (caster->GetEntry() == NPC_DK_DANCING_RUNE_WEAPON)
        {
            if (Player* owner = caster->GetOwner() ? caster->GetOwner()->ToPlayer() : nullptr)
            {
                damage = WeaponPlagueTick(owner, aurEff);
                flatMod = 0;
                // the bonus code applies the owner's spell modifiers to a summon's spell after this
                float ownerMods = 1.0f;
                owner->ApplySpellMod(GetSpellInfo(), SpellModOp::PeriodicHealingAndDamage, ownerMods);
                pctMod = ownerMods > 0.0f ? 1.0f / ownerMods : 1.0f;
            }
            return;
        }
        if (AuraEffect const* inevitable = caster->GetAuraEffect(SPELL_INEVITABLE, EFFECT_1))
            AddPct(pctMod, BloodDeathKnightRules::InevitablePct(victim->GetHealthPct(), inevitable->GetAmount()));
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dk_blood_plague::HandleApply, EFFECT_0, SPELL_AURA_PERIODIC_LEECH, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dk_blood_plague::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_LEECH);
        DoEffectCalcDamageAndHealing += AuraEffectCalcDamageFn(spell_dk_blood_plague::CalcTick, EFFECT_0, SPELL_AURA_PERIODIC_LEECH);
    }

    ObjectGuid _weaponOwner;
};

// 49576 - Death Grip, 108199 - Gorefiend's Grasp: Bone Collector 458572 grants a charge of Bone Shield for each enemy it would pull.
class spell_dk_bone_collector : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_BONE_COLLECTOR, SPELL_DK_BONE_SHIELD });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DK_BONE_COLLECTOR);
    }

    void HandleAfterHit()
    {
        Unit* caster = GetCaster();
        if (Unit* target = GetHitUnit(); target && caster->IsHostileTo(target))
            caster->CastSpell(caster, SPELL_DK_BONE_SHIELD, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_dk_bone_collector::HandleAfterHit);
    }
};

// 1310571 - Bloody Demise: effect 1 strikes the enemies near the target of effect 0, not that target.
class spell_dk_bloody_demise : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove(GetExplTargetUnit());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_bloody_demise::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 433925 - Essence of the Blood Queen: Thrill of Blood 1265547 adds mastery, in tenths, by specialization.
class spell_dk_thrill_of_blood : public AuraScript
{
    static constexpr uint32 SPELL_THRILL_OF_BLOOD = 1265547;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_THRILL_OF_BLOOD, EFFECT_1 } });
    }

    void CalcMastery(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        Unit* owner = GetUnitOwner();
        if (AuraEffect const* talent = owner->GetAuraEffect(SPELL_THRILL_OF_BLOOD, owner->HasAura(SPELL_DK_UNHOLY) ? EFFECT_0 : EFFECT_1))
            amount = talent->GetAmount() / 10.0; // Gift of the San'layn multiplies it
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_thrill_of_blood::CalcMastery, EFFECT_2, SPELL_AURA_MASTERY);
    }
};

// 276079 - Death's Reach: killing an enemy that yields experience or honor (spell_proc) resets the cooldown of Death Grip.
class spell_dk_deaths_reach : public AuraScript
{
    static constexpr uint32 SPELL_DEATH_GRIP = 49576;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DEATH_GRIP });
    }

    void HandleProc(ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
        GetTarget()->GetSpellHistory()->ResetCharges(sSpellMgr->AssertSpellInfo(SPELL_DEATH_GRIP, DIFFICULTY_NONE)->ChargeCategoryId);
        TC_LOG_DEBUG("spells.dk", "Death's Reach: {} Death Grip reset", GetTarget()->GetName());
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_dk_deaths_reach::HandleProc);
    }
};

// 49039 - Lichborne: with Vampiric Aura 434100, 434105 for as long as it lasts, which doubles the talent's Leech and shares it with nearby allies.
class spell_dk_lichborne_vampiric_aura : public AuraScript
{
    static constexpr uint32 SPELL_VAMPIRIC_AURA_TALENT = 434100;
    static constexpr uint32 SPELL_VAMPIRIC_AURA = 434105;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_VAMPIRIC_AURA });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (target->HasAura(SPELL_VAMPIRIC_AURA_TALENT))
            target->CastSpell(target, SPELL_VAMPIRIC_AURA, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_VAMPIRIC_AURA);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dk_lichborne_vampiric_aura::HandleApply, EFFECT_0, SPELL_AURA_MOD_LEECH, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_lichborne_vampiric_aura::HandleRemove, EFFECT_0, SPELL_AURA_MOD_LEECH, AURA_EFFECT_HANDLE_REAL);
    }
};

// 434105 - Vampiric Aura
//  31915 - AreaTriggerCreatePropertiesId: up to effect 1 allies inside have the death knight's Leech from the talent as 434107.
struct at_dk_vampiric_aura : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    static constexpr uint32 SPELL_VAMPIRIC_AURA_TALENT = 434100;
    static constexpr uint32 SPELL_VAMPIRIC_AURA = 434105;
    static constexpr uint32 SPELL_VAMPIRIC_AURA_ALLY = 434107;

    void OnUnitEnter(Unit* /*unit*/) override { Share(); }

    void OnUnitExit(Unit* unit, AreaTriggerExitReason reason) override
    {
        unit->RemoveAurasDueToSpell(SPELL_VAMPIRIC_AURA_ALLY, at->GetCasterGuid());
        if (reason != AreaTriggerExitReason::ByExpire)
            Share();
    }

    void Share() const
    {
        Unit* deathKnight = at->GetCaster();
        AuraEffect const* talent = deathKnight ? deathKnight->GetAuraEffect(SPELL_VAMPIRIC_AURA_TALENT, EFFECT_0) : nullptr;
        AuraEffect const* allies = deathKnight ? deathKnight->GetAuraEffect(SPELL_VAMPIRIC_AURA, EFFECT_1) : nullptr;
        if (!talent || !allies)
            return;

        int32 room = allies->GetSpellEffectInfo().CalcValueAsInt(deathKnight);
        std::vector<Unit*> waiting;
        for (ObjectGuid const& guid : at->GetInsideUnits())
        {
            Unit* ally = ObjectAccessor::GetUnit(*at, guid);
            if (!ally || !ally->IsPlayer() || ally == deathKnight || !ally->IsInRaidWith(deathKnight))
                continue;
            if (ally->HasAura(SPELL_VAMPIRIC_AURA_ALLY, deathKnight->GetGUID()))
                --room;
            else if (ally->IsAlive())
                waiting.push_back(ally);
        }
        for (Unit* ally : waiting)
            if (room-- > 0)
                deathKnight->CastSpell(ally, SPELL_VAMPIRIC_AURA_ALLY, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                    .AddSpellMod(SPELLVALUE_BASE_POINT0, talent->GetSpellEffectInfo().CalcValue(deathKnight)));
    }
};

// 43265 - Death and Decay
struct at_dk_death_and_decay : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (unit->GetGUID() != at->GetCasterGuid())
            return;

        if (unit->HasAura(SPELL_DK_CLEAVING_STRIKES))
            unit->CastSpell(unit, SPELL_DK_DEATH_AND_DECAY_INCREASE_TARGETS, TRIGGERED_DONT_REPORT_CAST_ERROR);

        if (unit->HasAura(SPELL_DK_SANGUINE_GROUND_TALENT))
            unit->CastSpell(unit, SPELL_DK_SANGUINE_GROUND);

        if (unit->HasAura(SPELL_DK_BLOOD_SOAKED_GROUND))
            unit->CastSpell(unit, SPELL_DK_BLOOD_SOAKED_GROUND_BUFF, TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    // The death knight keeps its bonuses while it stands in another Death and Decay of its own, and for Cleaving Strikes' effect 1 after the last.
    void OnUnitExit(Unit* unit, AreaTriggerExitReason /*reason*/) override
    {
        if (unit->GetGUID() == at->GetCasterGuid())
        {
            bool const inAnother = std::ranges::any_of(unit->GetAreaTriggers(SPELL_DK_DEATH_AND_DECAY),
                [&](AreaTrigger const* other) { return other != at && other->GetInsideUnits().contains(unit->GetGUID()); });
            if (!inAnother)
            {
                AuraEffect const* cleavingStrikes = unit->GetAuraEffect(SPELL_DK_CLEAVING_STRIKES, EFFECT_1);
                for (uint32 spellId : { SPELL_DK_DEATH_AND_DECAY_INCREASE_TARGETS, SPELL_DK_SANGUINE_GROUND, SPELL_DK_BLOOD_SOAKED_GROUND_BUFF })
                    if (Aura* bonus = unit->GetAura(spellId))
                    {
                        if (cleavingStrikes)
                            bonus->SetDuration(cleavingStrikes->GetAmountAsInt());
                        else
                            bonus->Remove();
                    }
            }
        }

        unit->RemoveOwnedAura(SPELL_DK_GRIP_OF_THE_DEAD_SNARE, at->GetCasterGuid());
    }
};

// The enemies in the fight within a band in front of `caster`: `length` yards long, `halfWidth` yards to each side.
static std::vector<Unit*> EnemiesInBand(Unit* caster, float length, float halfWidth)
{
    float const dx = std::cos(caster->GetOrientation());
    float const dy = std::sin(caster->GetOrientation());
    std::vector<Unit*> enemies;
    auto check = [&](Unit* unit)
    {
        if (!unit->IsAlive() || !caster->IsValidAttackTarget(unit) || !unit->IsInCombatWith(caster))
            return false;
        float const vx = unit->GetPositionX() - caster->GetPositionX();
        float const vy = unit->GetPositionY() - caster->GetPositionY();
        float const along = vx * dx + vy * dy;
        return along >= -unit->GetCombatReach() && along <= length + unit->GetCombatReach()
            && std::fabs(vx * dy - vy * dx) <= halfWidth + unit->GetCombatReach();
    };
    Trinity::UnitListSearcher searcher(caster, enemies, check);
    Cell::VisitAllObjects(caster, searcher, length + halfWidth);
    return enemies;
}

// The enemy a spell without a unit target is used on: its explicit target, else the caster's attack target, else the selected one.
static Unit* AimedEnemy(Unit* caster, Unit* explicitTarget)
{
    if (explicitTarget)
        return explicitTarget;
    if (Unit* victim = caster->GetVictim())
        return victim;
    Player const* player = caster->ToPlayer();
    Unit* selected = player ? player->GetSelectedUnit() : nullptr;
    return selected && caster->IsValidAttackTarget(selected) ? selected : nullptr;
}

// Puts `first` ahead of the other targets of an area, when it is one of them.
static void MoveToFront(std::list<WorldObject*>& targets, WorldObject* first)
{
    auto itr = std::ranges::find(targets, first);
    if (itr != targets.end())
        targets.splice(targets.begin(), targets, itr);
}

namespace DeathbringerReapersMark
{
    static constexpr uint32 Explosion          = 436304;
    static constexpr uint32 ExterminateTalent  = 441378; // effect 2: Obliterates empowered after the mark explodes
    static constexpr uint32 ExterminateBuff    = 441416;
    static constexpr uint32 ExterminateFirst   = 441424;
    static constexpr uint32 ExterminateSecond  = 441426;
    static constexpr uint32 MarkGrantsSet      = 1265855; // effect 0: Exterminate stacks from casting Reaper's Mark
    static constexpr uint32 BindInDarkness     = 440031;  // Shadowfrost hits add 2 stacks to the mark, 4 when critical
    static constexpr uint32 GrimReaper         = 434905;  // effect 0: explosion damage bonus at 0 % target health

    static void GrantExterminate(Unit* caster, int32 stacks)
    {
        if (stacks <= 0)
            return;
        if (Aura* buff = caster->GetAura(ExterminateBuff, caster->GetGUID()))
        {
            buff->ModStackAmount(stacks);
            return;
        }
        caster->CastSpell(caster, ExterminateBuff, TRIGGERED_FULL_MASK);
        if (Aura* buff = caster->GetAura(ExterminateBuff, caster->GetGUID()))
            buff->SetStackAmount(uint8(std::min<int32>(stacks, buff->GetSpellInfo()->StackAmount)));
    }
}

// 434765 - Reaper's Mark (on the marked enemy)
// Each Shadow or Frost hit of the death knight who marked the enemy adds a stack (with Bind in Darkness a Shadowfrost hit
// adds 2, or 4 when it is a critical strike); at max stacks or when the mark expires it explodes for 436304 per stack
// (effect 0 for Blood, effect 1 otherwise).
class spell_dk_reapers_mark_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ DeathbringerReapersMark::Explosion });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        if (_exploded || eventInfo.GetActor()->GetGUID() != GetCasterGUID())
            return false;
        DamageInfo const* damage = eventInfo.GetDamageInfo();
        if (!damage || !damage->GetDamage())
            return false;
        // Death Strike is physical but counts as Shadowfrost while Dark Talons is active
        bool const deathStrike = damage->GetSpellInfo() && damage->GetSpellInfo()->Id == DeathStrike
            && DarkTalonsActive(eventInfo.GetActor());
        if (!deathStrike && !(damage->GetSchoolMask() & (SPELL_SCHOOL_MASK_SHADOW | SPELL_SCHOOL_MASK_FROST)))
            return false;
        // The off-hand Obliterate hits, Hyperpyrexia and Icy Death Torrent add no stack
        static constexpr uint32 NoStack[] = { 66198, 1264083, 458169, 439539 };
        SpellInfo const* spell = damage->GetSpellInfo();
        return !spell || std::find(std::begin(NoStack), std::end(NoStack), spell->Id) == std::end(NoStack);
    }

    static constexpr uint32 DeathStrike = 49998;

    // Dark Talons: while Icy Talons is active every Shadow or Frost hit, and Death Strike, counts as Shadowfrost
    // (SimulationCraft's Dark Talons model; the reference kills add 2 or 4 stacks on Obliterate, Howling Blast and
    // Frost Fever hits as well as on the Runic Power spenders)
    static bool DarkTalonsActive(Unit const* caster)
    {
        static constexpr uint32 DarkTalons = 436687;
        static constexpr uint32 IcyTalonsBuff = 194879;
        return caster && caster->HasAura(DarkTalons) && caster->HasAura(IcyTalonsBuff, caster->GetGUID());
    }

    int32 StacksFor(ProcEventInfo const& eventInfo) const
    {
        DamageInfo const* damage = eventInfo.GetDamageInfo();
        uint32 const shadowfrost = SPELL_SCHOOL_MASK_SHADOW | SPELL_SCHOOL_MASK_FROST;
        Unit* caster = GetCaster();
        if (!damage || !caster || !caster->HasAura(DeathbringerReapersMark::BindInDarkness))
            return 1;
        if ((damage->GetSchoolMask() & shadowfrost) != shadowfrost && !DarkTalonsActive(caster))
            return 1;
        return (eventInfo.GetHitMask() & PROC_HIT_CRITICAL) ? 4 : 2;
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        int32 const maxStacks = int32(GetSpellInfo()->StackAmount);
        int32 const stacks = StacksFor(eventInfo);
        TC_LOG_DEBUG("spells.dk", "Reaper's Mark: {} on {} +{} from {} ({} -> {})", eventInfo.GetActor()->GetName(),
            GetTarget()->GetName(), stacks, eventInfo.GetSpellInfo() ? eventInfo.GetSpellInfo()->Id : 0, GetStackAmount(),
            std::min<int32>(GetStackAmount() + stacks, maxStacks));
        if (GetStackAmount() + stacks >= maxStacks)
        {
            ModStackAmount(maxStacks - GetStackAmount());
            Explode();
            Remove();
            return;
        }
        // A stack does not refresh the mark: it explodes 12 s after it was applied
        int32 const left = GetDuration();
        ModStackAmount(stacks);
        SetDuration(left);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        AuraRemoveMode const mode = GetTargetApplication()->GetRemoveMode();
        TC_LOG_DEBUG("spells.dk", "Reaper's Mark: removed from {} at {} stacks, mode {}, {} ms left", GetTarget()->GetName(),
            GetStackAmount(), uint32(mode), GetDuration());
        if (mode == AURA_REMOVE_BY_EXPIRE)
            Explode();
        else if (mode == AURA_REMOVE_BY_DEATH && !_exploded)
            Travel();
    }

    // "Reaper's Mark travels to an unmarked enemy nearby if the target dies": the stacks and the time left go with it.
    // DB2 gives no radius; TravelRadius is chosen.
    void Travel()
    {
        static constexpr float TravelRadius = 20.0f;
        Unit* caster = GetCaster();
        Unit* dead = GetTarget();
        int32 const stacks = GetStackAmount();
        int32 const left = GetDuration();
        if (!caster || !caster->IsAlive() || left <= 0)
            return;

        std::list<Unit*> nearby;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(dead, caster, TravelRadius);
        Trinity::UnitListSearcher searcher(dead, nearby, check);
        Cell::VisitAllObjects(dead, searcher, TravelRadius);
        Unit* next = nullptr;
        for (Unit* unit : nearby)
        {
            if (unit == dead || !unit->IsAlive() || !unit->IsInCombat() || !caster->IsValidAttackTarget(unit)
                || unit->HasAura(GetId(), caster->GetGUID()))
                continue;
            if (!next || dead->GetExactDist2dSq(unit) < dead->GetExactDist2dSq(next))
                next = unit;
        }
        if (!next)
            return;

        caster->CastSpell(next, GetId(), CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        if (Aura* mark = next->GetAura(GetId(), caster->GetGUID()))
        {
            mark->SetStackAmount(uint8(std::max(1, stacks)));
            mark->SetDuration(left);
        }
        TC_LOG_DEBUG("spells.dk", "Reaper's Mark: {} died, the mark travels to {} with {} stacks, {} ms left", dead->GetName(),
            next->GetName(), stacks, left);
    }

    void Explode()
    {
        if (_exploded)
            return;
        _exploded = true;
        Unit* caster = GetCaster();
        Unit* target = GetTarget();
        if (!caster || !target->IsAlive())
            return;
        SpellCastResult const result = caster->CastSpell(target, DeathbringerReapersMark::Explosion, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .CustomArg = int32(GetStackAmount())
        });
        TC_LOG_DEBUG("spells.dk", "Reaper's Mark: {} explodes on {} at {} stacks, cast result {}", caster->GetName(),
            target->GetName(), GetStackAmount(), uint32(result));
        if (AuraEffect const* exterminate = caster->GetAuraEffect(DeathbringerReapersMark::ExterminateTalent, EFFECT_2))
            DeathbringerReapersMark::GrantExterminate(caster, exterminate->GetAmountAsInt());
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_reapers_mark_aura::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dk_reapers_mark_aura::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_reapers_mark_aura::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

    bool _exploded = false;
};

// 441424 - Exterminate, 441426 - Exterminate: effect 0 is Blood's damage, effect 1 the other specs'
class spell_dk_deathbringer_spec_damage : public SpellScript
{
    void FilterEffect(SpellEffIndex effIndex)
    {
        bool const blood = GetCaster()->HasAura(SPELL_DK_BLOOD);
        if ((effIndex == EFFECT_0) != blood)
            PreventHitDefaultEffect(effIndex);
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_dk_deathbringer_spec_damage::FilterEffect, EFFECT_ALL, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 441424 - Exterminate (first scythe): for Frost it grants Killing Machine at the Exterminate talent's effect 5 chance
class spell_dk_exterminate_killing_machine : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_KILLING_MACHINE_PROC })
            && ValidateSpellEffect({ { DeathbringerReapersMark::ExterminateTalent, EFFECT_5 } });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        Player const* player = caster->ToPlayer();
        if (!player || player->GetPrimarySpecialization() != ChrSpecialization::DeathKnightFrost)
            return;
        AuraEffect const* chance = caster->GetAuraEffect(DeathbringerReapersMark::ExterminateTalent, EFFECT_5);
        if (!chance || !roll_chance(chance->GetAmount()))
            return;
        caster->CastSpell(caster, SPELL_DK_KILLING_MACHINE_PROC, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_exterminate_killing_machine::HandleAfterCast);
    }
};

// 436304 - Reaper's Mark (explosion): the spec's effect, times the mark's stacks; Grim Reaper adds up to its effect 0
// percent in proportion to the target's missing health
class spell_dk_reapers_mark_explosion : public SpellScript
{
    void FilterEffect(SpellEffIndex effIndex)
    {
        bool const blood = GetCaster()->HasAura(SPELL_DK_BLOOD);
        if ((effIndex == EFFECT_0) != blood)
            PreventHitDefaultEffect(effIndex);
    }

    void ScaleDamage(SpellEffIndex effIndex)
    {
        bool const blood = GetCaster()->HasAura(SPELL_DK_BLOOD);
        if ((effIndex == EFFECT_0) != blood)
            return;
        int32 damage = GetHitDamage();
        if (int32 const* stacks = std::any_cast<int32>(&GetSpell()->m_customArg))
            damage *= std::max(1, *stacks);
        if (AuraEffect const* grimReaper = GetCaster()->GetAuraEffect(DeathbringerReapersMark::GrimReaper, EFFECT_0))
            if (Unit* target = GetHitUnit())
                AddPct(damage, grimReaper->GetAmount() * (100.0f - target->GetHealthPct()) / 100.0f);
        SetHitDamage(damage);
    }

    // Soul Rupture 437161: "When Reaper's Mark explodes, it deals" effect 0 (Blood) or 1 percent "of the damage dealt to nearby enemies"
    void HandleSoulRupture() const
    {
        static constexpr uint32 SoulRupture = 437161;
        static constexpr uint32 SoulRuptureDamage = 439594;

        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        AuraEffect const* pct = caster->GetAuraEffect(SoulRupture, caster->HasAura(SPELL_DK_BLOOD) ? EFFECT_0 : EFFECT_1);
        if (!pct || !target || GetHitDamage() <= 0)
            return;
        caster->CastSpell(target, SoulRuptureDamage, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell(),
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, int32(CalculatePct(GetHitDamage(), pct->GetAmount())) } },
            .CustomArg = target->GetGUID()
        });
    }

    // Swift and Painful: when Soul Rupture strikes no enemy (none near the marked target), the explosion grants Strength
    void HandleSwiftAndPainful() const
    {
        static constexpr uint32 SoulRupture          = 437161;
        static constexpr uint32 SwiftAndPainful      = 443560;
        static constexpr uint32 SwiftAndPainfulBuff  = 469169;
        static constexpr float SoulRuptureRadius     = 8.0f;

        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        if (!caster || !target || !caster->HasAura(SoulRupture) || !caster->HasAura(SwiftAndPainful))
            return;

        std::list<Unit*> nearby;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(target, caster, SoulRuptureRadius);
        Trinity::UnitListSearcher searcher(target, nearby, check);
        Cell::VisitAllObjects(target, searcher, SoulRuptureRadius);
        nearby.remove_if([target](Unit const* unit) { return unit == target || !unit->IsAlive() || !unit->IsInCombat(); });
        if (!nearby.empty())
            return;

        caster->CastSpell(caster, SwiftAndPainfulBuff, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_dk_reapers_mark_explosion::FilterEffect, EFFECT_ALL, SPELL_EFFECT_SCHOOL_DAMAGE);
        OnEffectHitTarget += SpellEffectFn(spell_dk_reapers_mark_explosion::ScaleDamage, EFFECT_ALL, SPELL_EFFECT_SCHOOL_DAMAGE);
        AfterHit += SpellHitFn(spell_dk_reapers_mark_explosion::HandleSoulRupture);
        AfterCast += SpellCastFn(spell_dk_reapers_mark_explosion::HandleSwiftAndPainful);
    }
};

// 439843 - Reaper's Mark: the initial strike deals effect 0 for Blood and effect 3 for the other specs; the class set grants
// Exterminate stacks on cast
class spell_dk_reapers_mark_exterminate : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ DeathbringerReapersMark::ExterminateBuff }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_3 } });
    }

    void FilterEffect(SpellEffIndex effIndex)
    {
        bool const blood = GetCaster()->HasAura(SPELL_DK_BLOOD);
        if (effIndex != (blood ? EFFECT_0 : EFFECT_3))
            PreventHitDefaultEffect(effIndex);
    }

    void HandleAfterCast() const
    {
        if (AuraEffect const* set = GetCaster()->GetAuraEffect(DeathbringerReapersMark::MarkGrantsSet, EFFECT_0))
            DeathbringerReapersMark::GrantExterminate(GetCaster(), set->GetAmountAsInt());
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_dk_reapers_mark_exterminate::FilterEffect, EFFECT_ALL, SPELL_EFFECT_SCHOOL_DAMAGE);
        AfterCast += SpellCastFn(spell_dk_reapers_mark_exterminate::HandleAfterCast);
    }
};

// 49020 - Obliterate, 207230 - Frostscythe: an Exterminate stack calls the two scythes on the target
class spell_dk_obliterate_exterminate : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ DeathbringerReapersMark::ExterminateBuff, DeathbringerReapersMark::ExterminateFirst,
            DeathbringerReapersMark::ExterminateSecond });
    }

    // The first scythe strikes 500 ms after the Obliterate and the second 500 ms after the first, so the Killing Machine
    // the first scythe grants comes after the Obliterate has consumed its own stacks.
    static constexpr Milliseconds ScytheDelay = 500ms;

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        Aura* buff = caster->GetAura(DeathbringerReapersMark::ExterminateBuff, caster->GetGUID());
        Unit* target = AimedEnemy(caster, GetExplTargetUnit());
        if (!buff || !target)
            return;
        ObjectGuid const targetGuid = target->GetGUID();
        Milliseconds delay = ScytheDelay;
        for (uint32 scythe : { DeathbringerReapersMark::ExterminateFirst, DeathbringerReapersMark::ExterminateSecond })
        {
            caster->m_Events.AddEventAtOffset([caster, targetGuid, scythe]()
            {
                Unit* victim = ObjectAccessor::GetUnit(*caster, targetGuid);
                if (!victim || !victim->IsAlive())
                    return;
                caster->CastSpell(victim, scythe, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
            }, delay);
            delay += ScytheDelay;
        }
        buff->ModStackAmount(-1);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_obliterate_exterminate::HandleAfterCast);
    }
};

// 441416 - Exterminate (buff): Obliterate consumes the stacks (spell_dk_obliterate_exterminate), not the aura's own proc
class spell_dk_exterminate_buff : public AuraScript
{
    bool CheckProc(ProcEventInfo& /*eventInfo*/)
    {
        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_exterminate_buff::CheckProc);
    }
};

namespace FrostKillingMachine
{
    static constexpr uint32 KillingMachine          = 51124;
    static constexpr uint32 KillingStreakTalent     = 1230153;
    static constexpr uint32 KillingStreakHaste      = 1230916;
    static constexpr uint32 BonegrinderTalent       = 377098;
    static constexpr uint32 BonegrinderCrit         = 377101;
    static constexpr uint32 BonegrinderFrost        = 377103;
    static constexpr uint32 MurderousEfficiency     = 207061;
    static constexpr uint32 MurderousEfficiencyRune = 207062;

    // Obliterate's hits are trigger effects with a 10-20 ms delay: the stacks are consumed after them, so
    // Killing Machine's crit, school and crit damage modifiers reach every hit of the cast.
    static constexpr Milliseconds ConsumeDelay = 50ms;

    static constexpr uint32 PillarOfFrost           = 51271;
    static constexpr uint32 EnduringStrengthTracker = 377192;

    // Bonegrinder: one stack of Critical Strike chance; at its cap the stacks go into the Frost damage buff.
    static void BonegrinderStep(Unit* caster)
    {
        if (!caster->HasAura(BonegrinderTalent))
            return;
        CastSpellExtraArgs const args(TRIGGERED_FULL_MASK);
        SpellInfo const* critInfo = sSpellMgr->GetSpellInfo(BonegrinderCrit, DIFFICULTY_NONE);
        uint32 const capStacks = critInfo && critInfo->StackAmount > 1 ? critInfo->StackAmount - 1 : 0;
        Aura* crit = caster->GetAura(BonegrinderCrit, caster->GetGUID());
        if (crit && capStacks && crit->GetStackAmount() >= capStacks)
        {
            crit->Remove();
            caster->CastSpell(caster, BonegrinderFrost, args);
        }
        else
            caster->CastSpell(caster, BonegrinderCrit, args);
    }

    static constexpr uint32 ArcticAssault           = 456230;
    static constexpr uint32 GlacialAdvanceDamage    = 195975;
    // Arctic Assault fires its Glacial Advance 500 ms after the stacks are consumed (SimulationCraft consume_killing_machine)
    static constexpr Milliseconds ArcticAssaultDelay = 500ms;

    // Arctic Assault: a Glacial Advance at effect 0 percent effectiveness for each stack consumed
    static void FireArcticAssault(Unit* caster, uint8 stacks)
    {
        AuraEffect const* arcticAssault = caster->GetAuraEffect(ArcticAssault, EFFECT_0);
        if (!arcticAssault)
            return;
        float const effectiveness = arcticAssault->GetAmount() / 100.0f * stacks;
        caster->m_Events.AddEventAtOffset([caster, effectiveness]()
        {
            caster->CastSpell(caster->GetPosition(), GlacialAdvanceDamage, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .CustomArg = effectiveness
            });
        }, ArcticAssaultDelay);
    }

    // Every stack goes at once (Killing Streak); one Bonegrinder step and one Murderous Efficiency roll per stack.
    static void Consume(Unit* caster)
    {
        Aura* killingMachine = caster->GetAura(KillingMachine, caster->GetGUID());
        if (!killingMachine)
            return;
        uint8 const stacks = killingMachine->GetStackAmount();
        killingMachine->Remove();

        FireArcticAssault(caster, stacks);
        ExtendBreathOfSindragosa(caster, stacks);

        CastSpellExtraArgs const args(TRIGGERED_FULL_MASK);
        if (caster->HasAura(KillingStreakTalent))
            for (uint8 i = 0; i < stacks; ++i)
                caster->CastSpell(caster, KillingStreakHaste, args);

        for (uint8 i = 0; i < stacks; ++i)
            BonegrinderStep(caster);

        // Enduring Strength: each Obliterate critical strike during Pillar of Frost lengthens the Strength buff that
        // follows it; a Killing Machine Obliterate is always a critical strike. The count rides on the tracker's dummy.
        if (caster->HasAura(PillarOfFrost, caster->GetGUID()))
            if (AuraEffect* tracker = caster->GetAuraEffect(EnduringStrengthTracker, EFFECT_1, caster->GetGUID()))
                tracker->ChangeAmount(tracker->GetAmount() + 1);

        if (AuraEffect const* efficiency = caster->GetAuraEffect(MurderousEfficiency, EFFECT_0))
            for (uint8 i = 0; i < stacks; ++i)
                if (roll_chance(efficiency->GetAmount()))
                    caster->CastSpell(caster, MurderousEfficiencyRune, args);
    }
}

// 81229 - Runic Empowerment: each Runic Power a spell spends has effect 0 / 10 percent chance to grant a Rune
class spell_dk_runic_empowerment : public AuraScript
{
    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        if (!procSpell)
            return false;
        // Runic Power costs are stored x10: one Runic Power is 10.
        int32 const spent = procSpell->GetPowerTypeCostAmount(POWER_RUNIC_POWER).value_or(0) / 10;
        return spent > 0 && roll_chance(aurEff->GetAmount() / 10.0 * spent);
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/) const
    {
        Unit* caster = GetTarget();
        caster->EnergizeBySpell(caster, GetSpellInfo(), 1, POWER_RUNES);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_dk_runic_empowerment::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_dk_runic_empowerment::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1230916 - Killing Streak (haste): effect 0 holds tenths of a percent (Killing Streak 1230153: "${$1230916s1/10}.1% Haste
// for each stack consumed"), 1.5% Haste per stack.
class spell_dk_killing_streak_haste : public AuraScript
{
    void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        amount /= 10;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_killing_streak_haste::CalcAmount, EFFECT_0, SPELL_AURA_MOD_MELEE_RANGED_HASTE);
    }
};

// 49020 - Obliterate, 207230 - Frostscythe: consume all Killing Machine stacks
class spell_dk_killing_machine_consume : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ FrostKillingMachine::KillingMachine, FrostKillingMachine::KillingStreakHaste,
            FrostKillingMachine::BonegrinderCrit, FrostKillingMachine::BonegrinderFrost, FrostKillingMachine::MurderousEfficiencyRune });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (!caster->HasAura(FrostKillingMachine::KillingMachine, caster->GetGUID()))
            return;
        caster->m_Events.AddEventAtOffset([caster]() { FrostKillingMachine::Consume(caster); }, FrostKillingMachine::ConsumeDelay);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_killing_machine_consume::HandleAfterCast);
    }
};

// 194913 - Glacial Advance: a dummy; its spikes are one 195975 in front of the caster
class spell_dk_glacial_advance : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ FrostKillingMachine::GlacialAdvanceDamage });
    }

    void HandleAfterCast() const
    {
        GetCaster()->CastSpell(GetCaster()->GetPosition(), FrostKillingMachine::GlacialAdvanceDamage, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_glacial_advance::HandleAfterCast);
    }
};

// 195975 - Glacial Advance (damage): strikes each enemy the spikes pass once and applies Razorice to it; fired by Arctic Assault it
// deals the effectiveness passed as the cast's custom argument
class spell_dk_glacial_advance_damage : public SpellScript
{
    // the spikes' way: no client data holds it (the damage's own radius is one spike's)
    static constexpr float SpikesLength = 30.0f;
    static constexpr float SpikesHalfWidth = 8.0f;

    void SelectAdvance(std::list<WorldObject*>& targets) const
    {
        targets.clear();
        for (Unit* enemy : EnemiesInBand(GetCaster(), SpikesLength, SpikesHalfWidth))
            targets.push_back(enemy);
    }

    static constexpr uint32 Razorice = 51714;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ Razorice });
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (float const* effectiveness = std::any_cast<float>(&GetSpell()->m_customArg))
            pctMod *= *effectiveness;
    }

    void HandleRazorice(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), Razorice, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_glacial_advance_damage::SelectAdvance, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        CalcDamage += SpellCalcDamageFn(spell_dk_glacial_advance_damage::CalculateDamage);
        OnEffectHitTarget += SpellEffectFn(spell_dk_glacial_advance_damage::HandleRazorice, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 47568 - Empower Rune Weapon: grants Killing Machine; its target takes the whole damage, the enemies near it less
class spell_dk_empower_rune_weapon_killing_machine : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ FrostKillingMachine::KillingMachine });
    }

    void OrderTargets(std::list<WorldObject*>& targets) const
    {
        MoveToFront(targets, GetExplTargetUnit());
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, FrostKillingMachine::KillingMachine, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_empower_rune_weapon_killing_machine::OrderTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
        AfterCast += SpellCastFn(spell_dk_empower_rune_weapon_killing_machine::HandleAfterCast);
    }
};

// 51128 - Killing Machine (talent): an auto attack critical strike grants it; under Might of the Frozen Wastes each one does, with
// one-handed weapons the chance grows with every critical strike since the last grant (`FrostDeathKnightRules::KillingMachineChance`)
class spell_dk_killing_machine_talent : public AuraScript
{
    static constexpr uint32 MightOfTheFrozenWastes = 81333;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ FrostKillingMachine::KillingMachine });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        if (!(eventInfo.GetHitMask() & PROC_HIT_CRITICAL))
            return false;
        if (!GetTarget()->HasAura(MightOfTheFrozenWastes) && !roll_chance(FrostDeathKnightRules::KillingMachineChance(++_criticalStrikes)))
            return false;
        _criticalStrikes = 0;
        return true;
    }

    void HandleProc(ProcEventInfo& /*eventInfo*/) const
    {
        GetTarget()->CastSpell(GetTarget(), FrostKillingMachine::KillingMachine, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_killing_machine_talent::CheckProc);
        OnProc += AuraProcFn(spell_dk_killing_machine_talent::HandleProc);
    }

    uint32 _criticalStrikes = 0;
};

// 1296652 - Death Knight Frost 12.1 Class Set 2pc: "Each time Remorseless Winter damages at least 1 enemy, gain Freezing Tempest"
class spell_dk_freezing_tempest : public AuraScript
{
    static constexpr uint32 RemorselessWinterDamage = 196771;

    bool CheckProc(ProcEventInfo const& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id == RemorselessWinterDamage;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_freezing_tempest::CheckProc);
    }
};

// 435010 - Icy Death Torrent: an auto attack critical strike sends the torrent 439539 at the enemies in front; with a
// two-handed weapon every such critical strike does, with one-handed weapons one in (effect 0 / 10)
class spell_dk_icy_death_torrent : public AuraScript
{
    static constexpr uint32 IcyDeathTorrentDamage = 439539;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ IcyDeathTorrentDamage });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        if (!(eventInfo.GetHitMask() & PROC_HIT_CRITICAL) || !eventInfo.GetActionTarget())
            return false;
        Player const* player = GetTarget()->ToPlayer();
        if (!player)
            return false;
        Item const* mainHand = player->GetWeaponForAttack(BASE_ATTACK, true);
        if (mainHand && mainHand->GetTemplate()->GetInventoryType() == INVTYPE_2HWEAPON)
            return true;
        AuraEffect const* chance = GetEffect(EFFECT_0);
        return chance && chance->GetAmount() > 0 && roll_chance(1000.0f / float(chance->GetAmount()));
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(eventInfo.GetActionTarget(), IcyDeathTorrentDamage, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_icy_death_torrent::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dk_icy_death_torrent::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 51271 - Pillar of Frost: with Frozen Dominion it summons the longer Remorseless Winter
class spell_dk_pillar_of_frost_frozen_dominion : public SpellScript
{
    static constexpr uint32 FrozenDominion           = 377226;
    static constexpr uint32 FrozenDominionWinter     = 1233152;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ FrozenDominionWinter });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (!caster->HasAura(FrozenDominion))
            return;
        caster->CastSpell(caster, FrozenDominionWinter, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_pillar_of_frost_frozen_dominion::HandleAfterCast);
    }
};

// 1233152 - Remorseless Winter (Frozen Dominion): the enemies its damage has struck
class spell_dk_frozen_dominion_winter : public AuraScript
{
public:
    // True the first time an enemy is struck by this Winter.
    bool MarkStruck(ObjectGuid const& guid) { return _struck.insert(guid).second; }

private:
    void Register() override { }

    GuidUnorderedSet _struck;
};

// 196771 - Remorseless Winter (damage): each enemy the Frozen Dominion Winter 1233152 damages grants one stack of Frozen
// Dominion's Mastery 377253, once per enemy for each Winter
class spell_dk_remorseless_winter_frozen_dominion : public SpellScript
{
    static constexpr uint32 FrozenDominionTalent  = 377226;
    static constexpr uint32 FrozenDominionWinter  = 1233152;
    static constexpr uint32 FrozenDominionMastery = 377253;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ FrozenDominionWinter, FrozenDominionMastery });
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target || !caster->HasAura(FrozenDominionTalent))
            return;
        SpellInfo const* triggering = GetTriggeringSpell();
        if (!triggering || triggering->Id != FrozenDominionWinter)
            return;
        Aura* winter = caster->GetAura(FrozenDominionWinter, caster->GetGUID());
        if (!winter)
            return;
        spell_dk_frozen_dominion_winter* struck = winter->GetScript<spell_dk_frozen_dominion_winter>();
        if (!struck || !struck->MarkStruck(target->GetGUID()))
            return;
        caster->CastSpell(caster, FrozenDominionMastery, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_remorseless_winter_frozen_dominion::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 51271 - Pillar of Frost: with Enduring Strength its expiry grants the Strength buff, 2 sec longer for each Obliterate
// critical strike during it (counted on the tracker 377192's dummy), up to 20 sec
class spell_dk_pillar_of_frost_enduring_strength : public AuraScript
{
    static constexpr uint32 EnduringStrengthTalent  = 377190;
    static constexpr uint32 EnduringStrengthTracker = 377192;
    static constexpr uint32 EnduringStrengthBuff    = 377195;
    static constexpr uint32 ObliterationPillarAura  = 207256;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { EnduringStrengthTalent, EFFECT_3 }, { EnduringStrengthTracker, EFFECT_1 } })
            && ValidateSpellInfo({ EnduringStrengthBuff });
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        // Obliteration's Pillar of Frost aura (infinite duration in DB2) ends with the Pillar
        GetTarget()->RemoveAurasDueToSpell(ObliterationPillarAura, GetTarget()->GetGUID());
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;
        Unit* target = GetTarget();
        if (!target->HasAura(EnduringStrengthTalent))
            return;
        SpellInfo const* talentInfo = sSpellMgr->AssertSpellInfo(EnduringStrengthTalent, DIFFICULTY_NONE);
        SpellInfo const* trackerInfo = sSpellMgr->AssertSpellInfo(EnduringStrengthTracker, DIFFICULTY_NONE);
        SpellInfo const* buffInfo = sSpellMgr->AssertSpellInfo(EnduringStrengthBuff, DIFFICULTY_NONE);
        int32 crits = 0;
        if (Aura* tracker = target->GetAura(EnduringStrengthTracker, target->GetGUID()))
        {
            if (AuraEffect const* count = tracker->GetEffect(EFFECT_1))
                crits = std::max(0, int32(count->GetAmount()) - int32(trackerInfo->GetEffect(EFFECT_1).CalcValue()));
            tracker->Remove();
        }
        int32 const perCrit = int32(talentInfo->GetEffect(EFFECT_1).CalcValue());
        int32 const cap = int32(talentInfo->GetEffect(EFFECT_3).CalcValue());
        int32 const duration = std::min(buffInfo->GetMaxDuration() + crits * perCrit, cap);
        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.AddSpellMod(SPELLVALUE_DURATION, duration);
        target->CastSpell(target, EnduringStrengthBuff, args);
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_pillar_of_frost_enduring_strength::AfterRemove, EFFECT_0, SPELL_AURA_MOD_TOTAL_STAT_PERCENTAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 439843 - Reaper's Mark: with Grim Reaper the initial strike grants Killing Machine (Frost); with Deathly Blows it grants
// Bonegrinder charges
class spell_dk_grim_reaper_killing_machine : public SpellScript
{
    static constexpr uint32 GrimReaper = 434905;
    static constexpr uint32 DeathlyBlows = 1265932;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ FrostKillingMachine::KillingMachine });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        Player const* player = caster->ToPlayer();
        if (!player || player->GetPrimarySpecialization() != ChrSpecialization::DeathKnightFrost)
            return;

        // Deathly Blows (effect 3): Reaper's Mark grants charges of Bonegrinder
        if (AuraEffect const* deathlyBlows = caster->GetAuraEffect(DeathlyBlows, EFFECT_3))
            for (int32 i = 0; i < int32(deathlyBlows->GetAmount()); ++i)
                FrostKillingMachine::BonegrinderStep(caster);

        if (!caster->HasAura(GrimReaper))
            return;
        caster->CastSpell(caster, FrostKillingMachine::KillingMachine, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_grim_reaper_killing_machine::HandleAfterCast);
    }
};

// 222024, 66198, 325461 - Obliterate (Physical hits): while Killing Machine turns them to Frost they take Mastery: Frozen
// Heart, whose class mask holds only the Frost hits (SimulationCraft obliterate_strike_t::composite_da_multiplier). The other
// Frost-hit modifiers (Chosen of Frostbrood, Razorice) stay off them: in the reference log the Frost hit 1264084 deals 10%
// more than 325461 before target modifiers, and only 1264084's target factor rises with the Razorice stacks.
class spell_dk_obliterate_physical_frost : public SpellScript
{
    static constexpr uint32 MasteryFrozenHeart = 77514;

    static uint32 FrostCounterpart(uint32 spellId)
    {
        switch (spellId)
        {
            case 222024: return 1264082;
            case 66198:  return 1264083;
            case 325461: return 1264084;
            default:     return 0;
        }
    }

    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ FrostCounterpart(spellInfo->Id) });
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit* caster = GetCaster();
        if (!caster->HasAuraTypeWithAffectMask(SPELL_AURA_MOD_ABILITY_SCHOOL_MASK, GetSpellInfo()))
            return;
        SpellInfo const* frost = sSpellMgr->GetSpellInfo(FrostCounterpart(GetSpellInfo()->Id), GetCastDifficulty());
        AuraEffect const* mastery = caster->GetAuraEffect(MasteryFrozenHeart, EFFECT_0);
        if (!frost || !mastery || mastery->IsAffectingSpell(GetSpellInfo()) || !mastery->IsAffectingSpell(frost))
            return;
        AddPct(pctMod, mastery->GetAmount());
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dk_obliterate_physical_frost::CalculateDamage);
    }
};

// 279302 Frostwyrm's Fury: the frostwyrm's area trigger (14881) has no create properties; the cast instead strikes every
// enemy in a band in front of the Death Knight, effect 0's value in yards long, with Frostwyrm's Fury 279303.
class spell_dk_frostwyrms_fury : public SpellScript
{
    static constexpr uint32 SPELL_DK_FROSTWYRMS_FURY_DAMAGE = 279303;
    static constexpr uint32 SPELL_DK_FROSTWYRMS_FURY_RECALL = 1265384;
    static constexpr uint32 SPELL_DK_CHOSEN_OF_FROSTBROOD = 1265637;
    static constexpr uint32 SPELL_DK_CHOSEN_OF_FROSTBROOD_HASTE = 1265630;
    static constexpr uint32 SPELL_DK_CHOSEN_OF_FROSTBROOD_RECALL = 1265639;
    static constexpr uint32 SPELL_DK_CHOSEN_OF_FROSTBROOD_DELAY = 1265640;
    static constexpr uint32 SPELL_DK_CHOSEN_OF_FROSTBROOD_FIRST = 1265632;     // effect 0: percent more damage to the first enemy it hits
    static constexpr uint32 SPELL_DK_CHOSEN_OF_FROSTBROOD_PILLAR = 1265633;    // effect 0: milliseconds on an active Pillar of Frost
    static constexpr float BAND_WIDTH = 8.0f;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DK_FROSTWYRMS_FURY_DAMAGE, SPELL_DK_CHOSEN_OF_FROSTBROOD_HASTE, SPELL_DK_CHOSEN_OF_FROSTBROOD_RECALL,
            SPELL_DK_CHOSEN_OF_FROSTBROOD_DELAY });
    }

    void Breathe(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);

        Unit* caster = GetCaster();
        float const length = std::max(float(GetEffectInfo(effIndex).CalcValue(caster)), 10.0f);
        float const dx = std::cos(caster->GetOrientation());
        float const dy = std::sin(caster->GetOrientation());

        std::list<Unit*> units;
        auto check = [&](Unit* unit)
        {
            if (!unit->IsAlive() || !caster->IsValidAttackTarget(unit))
                return false;
            float const vx = unit->GetPositionX() - caster->GetPositionX();
            float const vy = unit->GetPositionY() - caster->GetPositionY();
            float const along = vx * dx + vy * dy;
            float const perp = std::fabs(vx * dy - vy * dx);
            return along >= -unit->GetCombatReach() && along <= length + unit->GetCombatReach() && perp <= BAND_WIDTH + unit->GetCombatReach();
        };
        Trinity::UnitListSearcher searcher(caster, units, check);
        Cell::VisitAllObjects(caster, searcher, length + BAND_WIDTH);

        // Chosen of Frostbrood 1265637: the recalled frostwyrm 1265384 breathes at effect 1 percent, and the first one can be recalled
        AuraEffect const* recall = caster->GetAuraEffect(SPELL_DK_CHOSEN_OF_FROSTBROOD, EFFECT_1);
        bool const recalled = GetSpellInfo()->Id == SPELL_DK_FROSTWYRMS_FURY_RECALL;
        float const effectiveness = recalled && recall ? recall->GetAmount() / 100.0f : 1.0f;
        // The frostwyrm flies away from the Death Knight: the nearest enemy is the first it hits
        units.sort(Trinity::ObjectDistanceOrderPred(caster));
        AuraEffect const* first = caster->GetAuraEffect(SPELL_DK_CHOSEN_OF_FROSTBROOD_FIRST, EFFECT_0);
        for (Unit* unit : units)
        {
            float const firstHit = first && unit == units.front() ? 1.0f + first->GetAmount() / 100.0f : 1.0f;
            caster->CastSpell(unit, SPELL_DK_FROSTWYRMS_FURY_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()).SetCustomArg(effectiveness * firstHit));
        }

        if (AuraEffect const* extension = caster->GetAuraEffect(SPELL_DK_CHOSEN_OF_FROSTBROOD_PILLAR, EFFECT_0))
            if (Aura* pillar = caster->GetAura(SPELL_DK_PILLAR_OF_FROST, caster->GetGUID()))
            {
                int32 const added = int32(extension->GetAmount() * effectiveness);
                pillar->SetMaxDuration(pillar->GetMaxDuration() + added);
                pillar->SetDuration(pillar->GetDuration() + added);
            }

        if (!recall)
            return;
        // the recalled frostwyrm's Haste joins what the first one's has left
        Aura const* running = caster->GetAura(SPELL_DK_CHOSEN_OF_FROSTBROOD_HASTE, caster->GetGUID());
        CastSpellExtraArgs haste(TRIGGERED_FULL_MASK);
        haste.AddSpellMod(SPELLVALUE_DURATION, int32(sSpellMgr->AssertSpellInfo(SPELL_DK_CHOSEN_OF_FROSTBROOD_HASTE, GetCastDifficulty())->GetMaxDuration() * effectiveness)
            + (running ? running->GetDuration() : 0));
        caster->CastSpell(caster, SPELL_DK_CHOSEN_OF_FROSTBROOD_HASTE, haste);
        if (recalled)
            caster->RemoveAurasDueToSpell(SPELL_DK_CHOSEN_OF_FROSTBROOD_RECALL, caster->GetGUID());
        else
            caster->m_Events.AddEventAtOffset([caster]() { caster->CastSpell(caster, SPELL_DK_CHOSEN_OF_FROSTBROOD_RECALL, TRIGGERED_FULL_MASK); },
                Milliseconds(sSpellMgr->AssertSpellInfo(SPELL_DK_CHOSEN_OF_FROSTBROOD_DELAY, GetCastDifficulty())->GetMaxDuration()));
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_dk_frostwyrms_fury::Breathe, EFFECT_0, SPELL_EFFECT_CREATE_AREATRIGGER);
    }
};

// 279303 - Frostwyrm's Fury (damage): the effectiveness of the frostwyrm that breathes, the cast's custom argument
class spell_dk_frostwyrms_fury_damage : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (float const* effectiveness = std::any_cast<float>(&GetSpell()->m_customArg))
            pctMod *= *effectiveness;
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dk_frostwyrms_fury_damage::CalculateDamage);
    }
};

// 51271 - Pillar of Frost: effects 4 to 7 (Remorseless Winter's damage and radius, the slower movement) are the PvP talent Death's Cold
// Embrace 1218603's
class spell_dk_pillar_of_frost_cold_embrace : public AuraScript
{
    static constexpr uint32 DeathsColdEmbrace = 1218603;

    void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        Unit const* owner = GetUnitOwner();
        if (!owner || !owner->HasAura(DeathsColdEmbrace))
            amount = 0;
    }

    void Register() override
    {
        for (SpellEffIndex effIndex : { EFFECT_4, EFFECT_5, EFFECT_6, EFFECT_7 })
            DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_pillar_of_frost_cold_embrace::CalcAmount, effIndex, SPELL_AURA_ANY);
    }
};

// 194912 - Gathering Storm: "Each Rune spent during Remorseless Winter increases its damage by $211805s1%, and extends its duration by
// ${$m1/10}.1 sec."
class spell_dk_gathering_storm : public AuraScript
{
    static constexpr uint32 GatheringStormBuff = 211805;
    static constexpr uint32 RemorselessWinter = 196770;
    static constexpr uint32 FrozenDominionWinter = 1233152;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ GatheringStormBuff });
    }

    // The Runes the spell costs, whatever the cast paid: a Rime empowered Howling Blast counts one, a free Frostscythe two
    static int32 RunesSpent(ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || !eventInfo.GetProcSpell())
            return 0;
        int32 runes = 0;
        for (SpellPowerEntry const* cost : spellInfo->PowerCosts)
            if (cost && cost->PowerType == POWER_RUNES)
                runes += cost->ManaCost;
        return runes;
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        Unit const* caster = GetTarget();
        return RunesSpent(eventInfo) > 0 && (caster->HasAura(RemorselessWinter, caster->GetGUID()) || caster->HasAura(FrozenDominionWinter, caster->GetGUID()));
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        Unit* caster = GetTarget();
        int32 const runes = RunesSpent(eventInfo);
        int32 left = 0;
        for (uint32 winterId : { RemorselessWinter, FrozenDominionWinter })
        {
            Aura* winter = caster->GetAura(winterId, caster->GetGUID());
            if (!winter)
                continue;
            int32 const ms = int32(aurEff->GetAmount() * 100.0f) * runes;
            winter->SetMaxDuration(winter->GetMaxDuration() + ms);
            winter->SetDuration(winter->GetDuration() + ms);
            left = std::max(left, winter->GetDuration());
        }
        for (int32 rune = 0; rune < runes; ++rune)
            caster->CastSpell(caster, GatheringStormBuff, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringAura(aurEff));
        if (Aura* storm = caster->GetAura(GatheringStormBuff, caster->GetGUID()))
        {
            storm->SetMaxDuration(std::max(storm->GetMaxDuration(), left));
            storm->SetDuration(left);
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_gathering_storm::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dk_gathering_storm::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 456238 - Hyperpyrexia: "Your Runic Power spending abilities have a chance to additionally deal $s1% of the damage dealt over 4 sec."
// Frost Strike's, Glacial Advance's and Breath of Sindragosa's hits roll the talent's proc chance (SimulationCraft hypopyrexia).
class spell_dk_hyperpyrexia : public AuraScript
{
    static constexpr uint32 HyperpyrexiaDamage = 458169;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ HyperpyrexiaDamage });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        static constexpr uint32 Spenders[] = { 49143, 222026, 66196, 325464, 195975, 155166 };
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && std::ranges::find(Spenders, spellInfo->Id) != std::ranges::end(Spenders)
            && eventInfo.GetDamageInfo() && eventInfo.GetDamageInfo()->GetDamage() && eventInfo.GetActionTarget();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
    {
        SpellInfo const* burn = sSpellMgr->AssertSpellInfo(HyperpyrexiaDamage, GetCastDifficulty());
        int32 const ticks = std::max<int32>(burn->GetMaxDuration() / std::max<int32>(burn->GetEffect(EFFECT_0).ApplyAuraPeriod, 1), 1);
        // The burn is a rolling periodic aura: the aura effect itself carries what the running one still holds
        int32 const amount = int32(CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), aurEff->GetAmount()) / ticks);
        GetTarget()->CastSpell(eventInfo.GetActionTarget(), HyperpyrexiaDamage, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, amount } }
        });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_hyperpyrexia::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dk_hyperpyrexia::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 155166 - Breath of Sindragosa (tick): a secondary target takes 20% less than the first (SimulationCraft breath_of_sindragosa_tick_t)
class spell_dk_breath_of_sindragosa_tick : public SpellScript
{
    static constexpr float SecondaryTarget = 0.8f;

    // The diminishing starts after the first target: the aimed enemy
    void OrderTargets(std::list<WorldObject*>& targets) const
    {
        MoveToFront(targets, AimedEnemy(GetCaster(), GetExplTargetUnit()));
    }

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (victim != AimedEnemy(GetCaster(), GetExplTargetUnit()))
            pctMod *= SecondaryTarget;
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_breath_of_sindragosa_tick::OrderTargets, EFFECT_ALL, TARGET_UNIT_CONE_CASTER_TO_DEST_ENEMY);
        CalcDamage += SpellCalcDamageFn(spell_dk_breath_of_sindragosa_tick::CalculateDamage);
    }
};

// 439843 - Reaper's Mark
// Wave of Souls 439851: "Reaper's Mark sends forth bursts of Shadowfrost energy and back, dealing Shadowfrost damage both ways to all enemies
// caught in its path."
class spell_dk_reapers_mark_wave_of_souls : public SpellScript
{
    static constexpr uint32 WaveOfSouls = 439851;
    static constexpr uint32 WaveOfSoulsDamage = 435802;
    // no client data holds the wave's way
    static constexpr float WaveLength = 20.0f;
    static constexpr float WaveHalfWidth = 8.0f;
    static constexpr Milliseconds ReturnDelay = 1s;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ WaveOfSoulsDamage });
    }

    static void Strike(Unit* caster, bool back)
    {
        for (Unit* enemy : EnemiesInBand(caster, WaveLength, WaveHalfWidth))
            caster->CastSpell(enemy, WaveOfSoulsDamage, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK, .CustomArg = back });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (!caster->HasAura(WaveOfSouls))
            return;
        Strike(caster, false);
        caster->m_Events.AddEventAtOffset([caster]() { Strike(caster, true); }, ReturnDelay);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_reapers_mark_wave_of_souls::HandleAfterCast);
    }
};

// 435802 - Wave of Souls: "critical strikes cause enemies to take $443404s1% increased Shadowfrost damage, and it is always a critical
// strike on its way back"
class spell_dk_wave_of_souls_damage : public SpellScript
{
    static constexpr uint32 WaveOfSoulsDebuff = 443404;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ WaveOfSoulsDebuff });
    }

    void CalcCritChance(Unit const* /*victim*/, float& critChance) const
    {
        if (bool const* back = std::any_cast<bool>(&GetSpell()->m_customArg); back && *back)
            critChance = 100.0f;
    }

    void HandleHit() const
    {
        if (IsHitCrit() && GetHitUnit()->IsAlive())
            GetCaster()->CastSpell(GetHitUnit(), WaveOfSoulsDebuff, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        OnCalcCritChance += SpellOnCalcCritChanceFn(spell_dk_wave_of_souls_damage::CalcCritChance);
        AfterHit += SpellHitFn(spell_dk_wave_of_souls_damage::HandleHit);
    }
};

// 439594 - Soul Rupture: the marked target took the explosion
class spell_dk_soul_rupture : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        if (ObjectGuid const* marked = std::any_cast<ObjectGuid>(&GetSpell()->m_customArg))
            targets.remove_if([marked](WorldObject const* target) { return target->GetGUID() == *marked; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_dk_soul_rupture::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 196770, 1233152 - Remorseless Winter
// Biting Cold 377056: "The first time Remorseless Winter deals damage to $s1 different enemies, you gain Rime."
class spell_dk_remorseless_winter_biting_cold : public AuraScript
{
    static constexpr uint32 BitingCold = 377056;
    static constexpr uint32 Rime = 59052;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ Rime }) && ValidateSpellEffect({ { BitingCold, EFFECT_0 } });
    }

    bool Load() override
    {
        return GetUnitOwner()->HasAura(BitingCold);
    }

    void Register() override { }

    GuidSet _struck;
    bool _granted = false;

public:
    void NoteHit(Unit const* enemy)
    {
        if (_granted)
            return;
        _struck.insert(enemy->GetGUID());
        if (int32(_struck.size()) < sSpellMgr->AssertSpellInfo(BitingCold, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValueAsInt(GetUnitOwner()))
            return;
        _granted = true;
        GetUnitOwner()->CastSpell(GetUnitOwner(), Rime, TRIGGERED_FULL_MASK);
    }
};

// 196771 - Remorseless Winter (damage)
class spell_dk_remorseless_winter_biting_cold_hit : public SpellScript
{
    void HandleHit() const
    {
        static constexpr uint32 Winters[] = { 196770, 1233152 };
        for (uint32 winterId : Winters)
            if (Aura* winter = GetCaster()->GetAura(winterId, GetCaster()->GetGUID()))
                if (spell_dk_remorseless_winter_biting_cold* script = winter->GetScript<spell_dk_remorseless_winter_biting_cold>())
                    script->NoteHit(GetHitUnit());
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_dk_remorseless_winter_biting_cold_hit::HandleHit);
    }
};

// 196770, 1233152 - Remorseless Winter: Cryogenic Chamber 456237 releases what the Howling Blasts gathered
class spell_dk_remorseless_winter_cryogenic_chamber : public SpellScript
{
    static constexpr uint32 CryogenicChamberBuff = 456370;
    static constexpr uint32 CryogenicChamberDamage = 456371;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ CryogenicChamberBuff, CryogenicChamberDamage });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* gathered = caster->GetAuraEffect(CryogenicChamberBuff, EFFECT_0, caster->GetGUID());
        if (!gathered || gathered->GetAmountAsInt() <= 0)
            return;
        int32 const damage = gathered->GetAmountAsInt();
        caster->RemoveAurasDueToSpell(CryogenicChamberBuff, caster->GetGUID());
        caster->CastSpell(caster, CryogenicChamberDamage, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, damage));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_remorseless_winter_cryogenic_chamber::HandleAfterCast);
    }
};

namespace spell_dk_lord_of_the_dead_impl
{
static constexpr uint32 SPELL_PUTREFY_STRIKE = 1277016;
static constexpr uint32 SPELL_PUTREFY_EXPLOSION = 390220;
static constexpr uint32 SPELL_PUTRID_ECHOES = 377580;
static constexpr uint32 SPELL_LORD_OF_THE_DEAD = 1256813;
static constexpr uint32 SPELL_SUMMON_MAGUS = 1242294;
static constexpr uint32 SPELL_SUMMON_LORD = 1292072;
static constexpr uint32 SPELL_UNHOLY_12_1_CLASS_SET_2PC = 1296654;
static constexpr uint32 SPELL_UNHOLY_12_1_CLASS_SET_4PC = 1296655;
static constexpr uint32 SPELL_MAGUS_SHADOW_BOLT = 317791;
static constexpr uint32 SPELL_MAGUS_FROSTBOLT = 317792;
static constexpr uint32 SPELL_MAGUS_NECROTIC_BOLT = 1297055;
static constexpr uint32 SPELL_MAGUS_WITHERING_GRASP = 1297091;
static constexpr uint32 SPELL_LORD_FROSTBOLT = 1292107;
static constexpr uint32 SPELL_LORD_NECROTIC_BOLT = 1297086;
static constexpr uint32 NPC_MAGUS_OF_THE_DEAD = 163366;
static constexpr uint32 NPC_LORD_OF_THE_DEAD = 264321;
static constexpr uint32 SPELL_MAGUS_OF_THE_DEAD_TALENT = 390196;
static constexpr uint32 SPELL_FORBIDDEN_KNOWLEDGE_SACRIFICE = 1256565;
static constexpr uint32 SPELL_FORBIDDEN_KNOWLEDGE_ROUSE = 1256566;
static constexpr uint32 SPELL_FORBIDDEN_SACRIFICE = 1256576;
static constexpr uint32 SPELL_BLIGHTBURST = 1254552;
static constexpr uint32 SPELL_LESSER_GHOUL_STACKS = 1254252;
static constexpr uint32 SPELL_LESSER_GHOUL_SUMMON = 275430;
static constexpr uint32 SPELL_REAPING_TALENT = 377514;
static constexpr uint32 SPELL_REAPING_BUFF = 1242654;
static constexpr uint32 SPELL_VIRULENT_PLAGUE = 191587;
static constexpr uint32 SPELL_VIRULENT_ERUPT = 1241167;
static constexpr uint32 SPELL_DREAD_PLAGUE = 1240996;
static constexpr uint32 SPELL_DREAD_ERUPT = 1241171;
static constexpr uint32 SPELL_UNHOLY_AURA_TALENT = 377440;
static constexpr uint32 SPELL_UNHOLY_AURA_HASTE = 1268917;
static constexpr uint32 SPELL_FESTERING_STRIKE = 85948;
static constexpr uint32 SPELL_FESTERING_SCYTHE_TALENT = 455397;
static constexpr uint32 SPELL_FESTERING_SCYTHE_READY = 458123;
static constexpr uint32 SPELL_FESTERING_SCYTHE_HASTE = 1241077;
static constexpr uint32 SPELL_VAMPIRIC_STRIKE = 433895;
static constexpr uint32 SPELL_INFLICTION_OF_SORROW = 434143;
static constexpr uint32 DATA_LORD_MAGUS_SECONDS = 1;
static constexpr uint32 SPELL_THE_BLOOD_IS_LIFE = 434260;
static constexpr uint32 SPELL_SUMMON_BLOOD_BEAST = 434237;
static constexpr uint32 SPELL_BLOOD_ERUPTION = 434246;
static constexpr uint32 SPELL_BLOOD_ERUPTION_HEAL = 434273;
static constexpr uint32 SPELL_CORRUPTED_BLOOD = 434574;
static constexpr uint32 NPC_BLOOD_BEAST = 217228;
static constexpr uint32 SPELL_RAISE_ABOMINATION_TALENT = 1242608;
static constexpr uint32 SPELL_SUMMON_ABOMINATION = 288853;
static constexpr uint32 SPELL_DISEASE_CLOUD = 1244347;
static constexpr uint32 NPC_ABOMINATION = 149555;
static constexpr uint32 DATA_BLOOD_BEAST_STORE = 2;
static constexpr uint32 SPELL_COMMANDER_OF_THE_DEAD_TALENT = 390259;
static constexpr uint32 SPELL_COMMANDER_OF_THE_DEAD_BUFF = 390260;
static constexpr uint32 SPELL_COMMANDER_OF_THE_DEAD_PET = 390264;
static constexpr uint32 SPELL_MASTERY_DREADBLADE = 77515;
static constexpr uint32 SPELL_MASTERY_DREADBLADE_PET_CRIT = 1250728;
static constexpr uint32 SPELL_GRAVE_MASTERY_TALENT = 1238900;
static constexpr uint32 SPELL_GRAVE_MASTERY_PET = 1238902;

// The owner's attack power share a summon's spells use (SimulationCraft midnight magus_base_pet_t ap_from_ap 0.4664,
// lord_of_the_dead_pet_t 0.7, blood_beast_pet_t 3.0, abomination_pet_t 2.34).
float OwnerAttackPowerShare(Creature const* summon)
{
    switch (summon->GetEntry())
    {
        case NPC_LORD_OF_THE_DEAD: return 0.7f;
        case NPC_BLOOD_BEAST: return 3.0f;
        case NPC_ABOMINATION: return 2.34f;
        default: return 0.4664f;
    }
}

// Death Knight Unholy 12.1 Class Set 4pc 1296655: Necrotic Bolt (effect 0) and Withering Grasp (effect 1) deal that much more
// damage to an enemy below effect 2 percent health.
void ApplyClassSet4pc(Unit const* owner, Unit const* victim, SpellEffIndex bonusEffect, float& pctMod)
{
    Aura const* setBonus = owner->GetAura(SPELL_UNHOLY_12_1_CLASS_SET_4PC);
    if (!setBonus || !victim)
        return;
    SpellInfo const* info = setBonus->GetSpellInfo();
    if (victim->GetHealthPct() < float(info->GetEffect(EFFECT_2).CalcValue(owner)))
        AddPct(pctMod, float(info->GetEffect(bonusEffect).CalcValue(owner)));
}

Unit* SummonOwner(Unit const* summon)
{
    if (TempSummon const* tempSummon = summon->ToTempSummon())
        return tempSummon->GetSummonerUnit();
    return nullptr;
}

std::vector<TempSummon*> OwnedSummons(Unit* owner, uint32 entry)
{
    std::list<Creature*> creatures;
    owner->GetCreatureListWithEntryInGrid(creatures, entry, 100.0f);
    std::vector<TempSummon*> owned;
    for (Creature* creature : creatures)
        if (TempSummon* summon = creature->ToTempSummon())
            if (summon->IsAlive() && summon->GetSummonerGUID() == owner->GetGUID())
                owned.push_back(summon);
    return owned;
}

// Commander of the Dead 390259: while its owner's buff 390260 (from Dark Transformation) is up a Magus, Lord of the Dead,
// Abomination or Lesser Ghoul deals the talent's effect 1 percent more damage (390264 for the buff's remaining time;
// SimulationCraft midnight death_knight_pet_t::composite_player_multiplier).
void ApplyCommanderOfTheDead(Unit* owner, Unit* summon)
{
    AuraEffect const* talent = owner->GetAuraEffect(SPELL_COMMANDER_OF_THE_DEAD_TALENT, EFFECT_1);
    Aura const* buff = owner->GetAura(SPELL_COMMANDER_OF_THE_DEAD_BUFF);
    if (!talent || !buff || !summon->IsAlive())
        return;
    owner->CastSpell(summon, SPELL_COMMANDER_OF_THE_DEAD_PET, CastSpellExtraArgsInit{
        .TriggerFlags = TRIGGERED_FULL_MASK,
        .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, talent->GetAmountAsInt() } }
    });
    if (Aura* empowered = summon->GetAura(SPELL_COMMANDER_OF_THE_DEAD_PET, owner->GetGUID()))
        empowered->SetDuration(buff->GetDuration());
}

// Mastery: Dreadblade 77515 raises the critical strike damage of its owner's summons by the mastery's effect 5 percent
// (1250728) and Grave Mastery 1238900 by 1238902's percent; the summon holds both for its lifetime (SimulationCraft midnight
// death_knight_pet_t::arise, mastery_dreadblade_crit, grave_mastery).
void ApplyPetCritMastery(Unit* owner, Unit* summon)
{
    if (!summon->IsAlive())
        return;
    if (AuraEffect const* mastery = owner->GetAuraEffect(SPELL_MASTERY_DREADBLADE, EFFECT_5); mastery && !summon->HasAura(SPELL_MASTERY_DREADBLADE_PET_CRIT))
    {
        // 1250728 has no points of its own: the owner's Dreadblade effect 5 (flat points to spell label 5503) gives them through
        // the summon's spell modifier owner. A summon without one takes the effect's amount directly.
        summon->CastSpell(summon, SPELL_MASTERY_DREADBLADE_PET_CRIT, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        if (AuraEffect* petCrit = summon->GetAuraEffect(SPELL_MASTERY_DREADBLADE_PET_CRIT, EFFECT_0); petCrit && petCrit->GetAmount() < 0.5f)
            petCrit->ChangeAmount(mastery->GetAmount());
    }
    if (owner->HasAura(SPELL_GRAVE_MASTERY_TALENT) && !summon->HasAura(SPELL_GRAVE_MASTERY_PET))
        summon->CastSpell(summon, SPELL_GRAVE_MASTERY_PET, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
}

// The percent damage factors a summon's spell takes in Unit::SpellDamagePctDone, each with the auras that make it.
void LogSummonDamageFactors(Unit const* summon, Unit const* owner, SpellInfo const* spellInfo, Unit const* victim, int32 damage, float pctMod)
{
    if (!sLog->ShouldLog("spells.dk", LOG_LEVEL_DEBUG))
        return;
    auto describe = [](Unit const* unit, AuraType type)
    {
        std::string text;
        for (AuraEffect const* aurEff : unit->GetAuraEffectsByType(type))
            text += Trinity::StringFormat("{}:{:.2f} ", aurEff->GetId(), aurEff->GetAmount());
        return text;
    };
    float vers = 0.0f;
    if (Player const* player = owner->ToPlayer())
        vers = player->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_DONE) + player->GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY);
    TC_LOG_DEBUG("spells.dk", "Summon damage: {} {} spell {} owner ap {:.0f} base {} scriptPct {:.4f} ownerSummon {:.4f} [{}] ownerPet [{}] summonSchool {:.4f} [{}] vers {:.2f} versus {:.4f} crit auras [{}]",
        summon->GetEntry(), summon->GetGUID().GetCounter(), spellInfo->Id, owner->GetTotalAttackPowerValue(BASE_ATTACK), damage, pctMod,
        owner->GetTotalAuraMultiplier(SPELL_AURA_MOD_DAMAGE_PCT_DONE_SUMMON), describe(owner, SPELL_AURA_MOD_DAMAGE_PCT_DONE_SUMMON),
        describe(owner, SPELL_AURA_MOD_DAMAGE_PCT_DONE_PET),
        summon->GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, spellInfo->GetSchoolMask()), describe(summon, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE),
        vers, victim ? summon->GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_DAMAGE_DONE_VERSUS, victim->GetCreatureTypeMask()) : 1.0f,
        describe(summon, SPELL_AURA_MOD_CRIT_DAMAGE_BONUS));
    if (Player const* player = owner->ToPlayer())
        TC_LOG_DEBUG("spells.dk", "Summon damage owner: {} str {:.0f} mastery {:.2f} rating {:.2f} auras [{}]", player->GetName(), player->GetStat(STAT_STRENGTH),
            *player->m_activePlayerData->Mastery, player->GetRatingBonusValue(CR_MASTERY), describe(player, SPELL_AURA_MASTERY));
}

// A new summon takes its owner's pet critical strike auras and, while Dark Transformation's buff is up, Commander of the Dead.
void EmpowerSummon(Unit* owner, Unit* summon)
{
    ApplyPetCritMastery(owner, summon);
    ApplyCommanderOfTheDead(owner, summon);
}

// Lord of the Dead: once effect 4 magi of any source (Lord of the Dead, Magus of the Dead) are up, the oldest of them are
// sacrificed for a Lord of the Dead (effect 5 milliseconds) that deals 1% more damage per second the magi had left
// (SimulationCraft midnight magus_pet_t::arise).
void SummonLordIfReady(Unit* caster)
{
    Aura const* lordOfTheDead = caster->GetAura(SPELL_LORD_OF_THE_DEAD);
    if (!lordOfTheDead)
        return;
    SpellInfo const* talent = lordOfTheDead->GetSpellInfo();
    std::vector<TempSummon*> magi = OwnedSummons(caster, NPC_MAGUS_OF_THE_DEAD);
    size_t const required = size_t(std::max(int32(talent->GetEffect(EFFECT_4).CalcValue(caster)), 1));
    if (magi.size() < required)
        return;

    std::ranges::sort(magi, [](TempSummon const* a, TempSummon const* b) { return a->GetTimer() < b->GetTimer(); });
    Milliseconds remaining = 0ms;
    for (size_t i = 0; i < required; ++i)
    {
        remaining += magi[i]->GetTimer();
        magi[i]->UnSummon();
    }

    caster->CastSpell(caster->GetPosition(), SPELL_SUMMON_LORD, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    Milliseconds const lordDuration(int64(talent->GetEffect(EFFECT_5).CalcValue(caster)));
    TempSummon* lord = nullptr;
    for (TempSummon* summon : OwnedSummons(caster, NPC_LORD_OF_THE_DEAD))
        if (!lord || summon->GetTimer() > lord->GetTimer())
            lord = summon;
    if (!lord)
        return;
    lord->ModifyTimer(lordDuration - lord->GetTimer());
    EmpowerSummon(caster, lord);
    if (lord->AI())
        lord->AI()->SetData(DATA_LORD_MAGUS_SECONDS, uint32(remaining.count() / 1000));
    Aura const* unholyAura = caster->GetAura(SPELL_UNHOLY_AURA_HASTE);
    TC_LOG_DEBUG("spells.dk", "Lord of the Dead: {} sacrificed {} magi ({} s left) for a Lord of the Dead {}, owner cast speed {:.3f} Unholy Aura stacks {}",
        caster->GetName(), required, remaining.count() / 1000, lord->GetGUID().GetCounter(), *caster->m_unitData->ModCastingSpeed,
        unholyAura ? unholyAura->GetStackAmount() : 0);
}

// Unholy Aura 1268917 holds the talent's effect 0 percent Haste per stack: a stack change recalculates the amount from the
// buff's own base points, so it is set again from the talent.
void SetUnholyAuraAmount(Unit* caster, Aura* buff)
{
    AuraEffect const* talent = caster->GetAuraEffect(SPELL_UNHOLY_AURA_TALENT, EFFECT_0);
    AuraEffect* haste = buff->GetEffect(EFFECT_0);
    if (talent && haste)
        haste->ChangeAmount(talent->GetAmount() * buff->GetStackAmount());
}

// Unholy Aura 377440: each Magus of the Dead grants the talent's effect 0 percent Haste for the buff's duration; applications
// overlap, so each one adds a stack and takes it back when its own duration ends.
void AddUnholyAura(Unit* caster)
{
    AuraEffect const* talent = caster->GetAuraEffect(SPELL_UNHOLY_AURA_TALENT, EFFECT_0);
    if (!talent)
        return;
    SpellInfo const* buffInfo = sSpellMgr->AssertSpellInfo(SPELL_UNHOLY_AURA_HASTE, DIFFICULTY_NONE);
    if (Aura* buff = caster->GetAura(SPELL_UNHOLY_AURA_HASTE))
    {
        buff->ModStackAmount(1);
        buff->RefreshDuration();
        SetUnholyAuraAmount(caster, buff);
    }
    else
        caster->CastSpell(caster, SPELL_UNHOLY_AURA_HASTE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, talent->GetAmount() } }
        });

    caster->m_Events.AddEventAtOffset([caster]()
    {
        if (Aura* buff = caster->GetAura(SPELL_UNHOLY_AURA_HASTE))
            if (buff->GetStackAmount() > 1)
            {
                buff->ModStackAmount(-1);
                SetUnholyAuraAmount(caster, buff);
            }
    }, Milliseconds(buffInfo->GetMaxDuration()));
}

// A Magus of the Dead 163366 for `duration`, then the Lord of the Dead check.
void SummonMagus(Unit* caster, Milliseconds duration, char const* source)
{
    std::vector<TempSummon*> const before = OwnedSummons(caster, NPC_MAGUS_OF_THE_DEAD);
    caster->CastSpell(caster->GetPosition(), SPELL_SUMMON_MAGUS, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    std::vector<TempSummon*> const magi = OwnedSummons(caster, NPC_MAGUS_OF_THE_DEAD);
    for (TempSummon* magus : magi)
        if (std::ranges::find(before, magus) == before.end())
        {
            magus->ModifyTimer(duration - magus->GetTimer());
            EmpowerSummon(caster, magus);
        }
    TC_LOG_DEBUG("spells.dk", "Magus of the Dead: {} raised a magus ({}) for {} ms, {} magi up",
        caster->GetName(), source, duration.count(), magi.size());
    AddUnholyAura(caster);
    SummonLordIfReady(caster);
}

// Forbidden Sacrifice 1256576: `masteryPercent` of Mastery for its duration per application; applications overlap, so each
// one adds its points and takes them back when its own duration ends.
void AddForbiddenSacrifice(Unit* caster, float masteryPercent)
{
    SpellInfo const* buffInfo = sSpellMgr->AssertSpellInfo(SPELL_FORBIDDEN_SACRIFICE, DIFFICULTY_NONE);
    // The talent grants percent of the displayed Mastery; the buff holds Mastery points, the percent over Dreadblade's points
    // per Mastery (effect 0 bonus coefficient).
    float const pointsPerPercent = sSpellMgr->AssertSpellInfo(SPELL_MASTERY_DREADBLADE, DIFFICULTY_NONE)->GetEffect(EFFECT_0).BonusCoefficient;
    float const points = pointsPerPercent > 0.0f ? masteryPercent / pointsPerPercent : masteryPercent;
    if (AuraEffect* buff = caster->GetAuraEffect(SPELL_FORBIDDEN_SACRIFICE, EFFECT_0))
    {
        buff->ChangeAmount(buff->GetAmount() + points);
        buff->GetBase()->RefreshDuration();
    }
    else
        caster->CastSpell(caster, SPELL_FORBIDDEN_SACRIFICE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, points } }
        });

    caster->m_Events.AddEventAtOffset([caster, points]()
    {
        if (AuraEffect* buff = caster->GetAuraEffect(SPELL_FORBIDDEN_SACRIFICE, EFFECT_0))
            if (buff->GetAmount() > points + 0.001f)
                buff->ChangeAmount(buff->GetAmount() - points);
    }, Milliseconds(buffInfo->GetMaxDuration()));
}

// One Lesser Ghoul putrefying on the target: the strike on it and the explosion around it (Blightburst rides on both hits,
// spell_dk_putrefy_blightburst), then the Lord of the Dead roll and Forbidden Knowledge 1256565: effect 1 Lesser Ghoul
// stacks and effect 0 Mastery through Forbidden Sacrifice (SimulationCraft midnight lesser_ghoul_pet_t::putrefy_ghoul).
void Putrefy(Unit* caster, Unit* target, char const* source)
{
    caster->CastSpell(target, SPELL_PUTREFY_STRIKE, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    caster->CastSpell(target->GetPosition(), SPELL_PUTREFY_EXPLOSION, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    if (AuraEffect const* lordOfTheDead = caster->GetAuraEffect(SPELL_LORD_OF_THE_DEAD, EFFECT_0))
        if (roll_chance(lordOfTheDead->GetAmount()))
            SummonMagus(caster, Milliseconds(int64(lordOfTheDead->GetSpellInfo()->GetEffect(EFFECT_1).CalcValue(caster))), source);

    if (Aura const* sacrifice = caster->GetAura(SPELL_FORBIDDEN_KNOWLEDGE_SACRIFICE))
    {
        int32 const stacks = int32(sacrifice->GetSpellInfo()->GetEffect(EFFECT_1).CalcValue(caster));
        if (stacks > 0)
            caster->CastSpell(caster, SPELL_LESSER_GHOUL_STACKS, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
                .AddSpellMod(SPELLVALUE_AURA_STACK, stacks));
        AddForbiddenSacrifice(caster, sacrifice->GetSpellInfo()->GetEffect(EFFECT_0).CalcValue(caster));
    }
}

// One tick of `tickEff` from `caster` on `target` with the caster's done bonuses, divided by the percent modifiers `erupt` gets
// itself, so the erupt lands at the tick's amount before the target's taken modifiers.
float PlagueTickForErupt(Unit* caster, Unit* target, AuraEffect const* tickEff, uint32 erupt)
{
    SpellInfo const* plagueInfo = tickEff->GetSpellInfo();
    SpellInfo const* eruptInfo = sSpellMgr->AssertSpellInfo(erupt, DIFFICULTY_NONE);
    float const eruptPctDone = caster->SpellDamagePctDone(target, eruptInfo, SPELL_DIRECT_DAMAGE, eruptInfo->GetEffect(EFFECT_0));
    return float(caster->SpellDamageBonusDone(target, plagueInfo, std::max(tickEff->GetAmountAsInt(), 0), DOT, tickEff->GetSpellEffectInfo(), 1, nullptr, tickEff))
        / (eruptPctDone > 0.0f ? eruptPctDone : 1.0f);
}

// The caster's `plague` on `target` erupts: `erupt` deals `pct` percent of one tick of the plague at its current amount (the
// plague's damage dealt one more time).
void ErruptPlague(Unit* caster, Unit* target, uint32 plague, uint32 erupt, float pct)
{
    Aura const* aura = target->GetAura(plague, caster->GetGUID());
    AuraEffect const* tickEff = aura ? aura->GetEffect(EFFECT_0) : nullptr;
    if (!tickEff || tickEff->GetPeriod() <= 0)
        return;
    int32 const damage = int32(PlagueTickForErupt(caster, target, tickEff, erupt) * pct / 100.0f);
    if (damage > 0)
        caster->CastSpell(target, erupt, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, damage } }
        });
}

// Blightburst 1254552 on one hit of Putrefy: the caster's `plague` on the target lasts effect 0 milliseconds longer and
// `erupt` deals effect 1 percent of the damage the plague deals over that time; a target without the plague gets it.
void Blightburst(Unit* caster, Unit* target, uint32 plague, uint32 erupt)
{
    AuraEffect const* extension = caster->GetAuraEffect(SPELL_BLIGHTBURST, EFFECT_0);
    AuraEffect const* share = caster->GetAuraEffect(SPELL_BLIGHTBURST, EFFECT_1);
    if (!extension || !share)
        return;

    Aura* aura = target->GetAura(plague, caster->GetGUID());
    if (!aura)
    {
        caster->CastSpell(target, plague, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        return;
    }

    int32 const extendMs = extension->GetAmountAsInt();
    int32 damage = 0;
    if (AuraEffect const* tickEff = aura->GetEffect(EFFECT_0); tickEff && tickEff->GetPeriod() > 0)
    {
        float const tick = PlagueTickForErupt(caster, target, tickEff, erupt);
        damage = int32(tick * float(extendMs) / float(tickEff->GetPeriod()) * float(share->GetAmount()) / 100.0f);
        if (damage > 0)
            caster->CastSpell(target, erupt, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, damage } }
            });
    }

    int32 const duration = aura->GetDuration() + extendMs;
    if (duration > aura->GetMaxDuration())
        aura->SetMaxDuration(duration);
    aura->SetDuration(duration);
    TC_LOG_DEBUG("spells.dk", "Blightburst: {} {} on {} +{} ms ({} ms left), {} for {}",
        caster->GetName(), plague, target->GetName(), extendMs, duration, erupt, damage);
}
}

// 1247378 - Putrefy: "Summon a Lesser Ghoul to strike the enemy for 1277016 and have them explode for 390220 to nearby enemies."
// The DB2 spell is a dummy on the target. Putrid Echoes 377580 effect 2 consumes up to that many charges, one ghoul each
// (SimulationCraft midnight putrefy_t); each ghoul putrefies after its leap (0.5 s).
class spell_dk_putrefy : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        return ValidateSpellInfo({ SPELL_PUTREFY_STRIKE, SPELL_PUTREFY_EXPLOSION, SPELL_SUMMON_MAGUS, SPELL_SUMMON_LORD });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;

        int32 ghouls = 1;
        if (AuraEffect const* putridEchoes = caster->GetAuraEffect(SPELL_PUTRID_ECHOES, EFFECT_2))
        {
            uint32 const chargeCategory = GetSpellInfo()->ChargeCategoryId;
            while (chargeCategory && ghouls < putridEchoes->GetAmount() && caster->GetSpellHistory()->HasCharge(chargeCategory))
            {
                caster->GetSpellHistory()->ConsumeCharge(chargeCategory);
                ++ghouls;
            }
        }

        ObjectGuid const targetGuid = target->GetGUID();
        for (int32 i = 0; i < ghouls; ++i)
            caster->m_Events.AddEventAtOffset([caster, targetGuid]()
            {
                if (Unit* victim = ObjectAccessor::GetUnit(*caster, targetGuid))
                    if (victim->IsAlive() && caster->IsAlive())
                        Putrefy(caster, victim, "Putrefy");
            }, Milliseconds(500 + 150 * i));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_putrefy::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1277016 - Putrefy (strike): Blightburst on the caster's Dread Plague; 390220 - Putrefy (explosion): on its Virulent Plague.
class spell_dk_putrefy_blightburst : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        return ValidateSpellInfo({ SPELL_BLIGHTBURST, SPELL_DREAD_PLAGUE, SPELL_DREAD_ERUPT, SPELL_VIRULENT_PLAGUE, SPELL_VIRULENT_ERUPT });
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || !caster->HasAura(SPELL_BLIGHTBURST))
            return;
        if (GetSpellInfo()->Id == SPELL_PUTREFY_STRIKE)
            Blightburst(caster, target, SPELL_DREAD_PLAGUE, SPELL_DREAD_ERUPT);
        else
            Blightburst(caster, target, SPELL_VIRULENT_PLAGUE, SPELL_VIRULENT_ERUPT);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_putrefy_blightburst::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 1240996 - Dread Plague: with Forbidden Knowledge 1256566 each tick has an effect 2 percent chance to rouse a Lesser Ghoul
// that leaps at the host (0.5 s) and putrefies on it (SimulationCraft midnight dread_plague_t::tick, fk_ghoul).
class spell_dk_dread_plague_forbidden_knowledge : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        return ValidateSpellInfo({ SPELL_FORBIDDEN_KNOWLEDGE_ROUSE, SPELL_PUTREFY_STRIKE, SPELL_PUTREFY_EXPLOSION })
            && ValidateSpellEffect({ { SPELL_FORBIDDEN_KNOWLEDGE_ROUSE, EFFECT_2 } });
    }

    void HandleTick(AuraEffect const* /*aurEff*/) const
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        Unit* caster = GetCaster();
        if (!caster)
            return;
        Aura const* rouse = caster->GetAura(SPELL_FORBIDDEN_KNOWLEDGE_ROUSE);
        if (!rouse || !roll_chance(float(rouse->GetSpellInfo()->GetEffect(EFFECT_2).CalcValue(caster))))
            return;

        ObjectGuid const targetGuid = GetTarget()->GetGUID();
        caster->m_Events.AddEventAtOffset([caster, targetGuid]()
        {
            if (Unit* victim = ObjectAccessor::GetUnit(*caster, targetGuid))
                if (victim->IsAlive() && caster->IsAlive())
                    Putrefy(caster, victim, "Forbidden Knowledge");
        }, 500ms);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dk_dread_plague_forbidden_knowledge::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 85948 - Festering Strike: with Festering Scythe 455397 the strike grants Festering Scythe 458123, which turns the next Festering
// Strike into Festering Scythe 458128 (SimulationCraft midnight festering_strike_t::execute).
class spell_dk_festering_strike_scythe : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        return ValidateSpellInfo({ SPELL_FESTERING_SCYTHE_TALENT, SPELL_FESTERING_SCYTHE_READY });
    }

    void HandleAfterCast() const
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        Unit* caster = GetCaster();
        if (caster->HasAura(SPELL_FESTERING_SCYTHE_TALENT))
            caster->CastSpell(caster, SPELL_FESTERING_SCYTHE_READY, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_festering_strike_scythe::HandleAfterCast);
    }
};

// 458128 - Festering Scythe: the cast grants Festering Scythe 1241077 (a Period modifier on the caster's plagues, applied to the
// running ones by spell_dk_festering_scythe_haste), spends Festering Scythe 458123 and grants Lesser Ghoul 1254252 stacks between
// Festering Strike's effect 2 and effect 3 values, as Festering Strike does (SimulationCraft midnight festering_base_t::execute).
class spell_dk_festering_scythe : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        return ValidateSpellInfo({ SPELL_FESTERING_SCYTHE_READY, SPELL_FESTERING_SCYTHE_HASTE, SPELL_LESSER_GHOUL_STACKS })
            && ValidateSpellEffect({ { SPELL_FESTERING_STRIKE, EFFECT_3 } });
    }

    void HandleAfterCast() const
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        Unit* caster = GetCaster();
        caster->RemoveAurasDueToSpell(SPELL_FESTERING_SCYTHE_READY);
        caster->CastSpell(caster, SPELL_FESTERING_SCYTHE_HASTE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
        SpellInfo const* strike = sSpellMgr->AssertSpellInfo(SPELL_FESTERING_STRIKE, DIFFICULTY_NONE);
        int32 minStacks = strike->GetEffect(EFFECT_2).CalcValue(caster);
        int32 maxStacks = strike->GetEffect(EFFECT_3).CalcValue(caster);
        if (maxStacks < minStacks)
            std::swap(minStacks, maxStacks);
        int32 const stacks = irand(std::max(minStacks, 1), std::max(maxStacks, 1));
        caster->CastSpell(caster, SPELL_LESSER_GHOUL_STACKS, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .SetTriggeringSpell(GetSpell())
            .AddSpellMod(SPELLVALUE_AURA_STACK, stacks));
        TC_LOG_DEBUG("spells.dk", "Festering Scythe: {} cast 458128, {} Lesser Ghoul stacks", caster->GetName(), stacks);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_festering_scythe::HandleAfterCast);
    }
};

// 1241077 - Festering Scythe (on the caster): effect 0 shortens the Period of Virulent Plague and Dread Plague; the core applies a
// Period modifier when a periodic aura is applied or refreshed, so the caster's running plagues on the enemies in combat with it
// recalculate their period when the buff lands or leaves.
class spell_dk_festering_scythe_haste : public AuraScript
{
    void Recalculate() const
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        Unit* caster = GetTarget();
        std::list<Unit*> enemies;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(caster, caster, 100.0f);
        Trinity::UnitListSearcher searcher(caster, enemies, check);
        Cell::VisitAllObjects(caster, searcher, 100.0f);
        for (Unit* enemy : enemies)
            for (uint32 plague : { SPELL_VIRULENT_PLAGUE, SPELL_DREAD_PLAGUE })
                if (Aura* aura = enemy->GetAura(plague, caster->GetGUID()))
                    if (AuraEffect* tickEff = aura->GetEffect(EFFECT_0))
                    {
                        int32 const before = tickEff->GetPeriod();
                        tickEff->CalculatePeriodic(caster, false);
                        TC_LOG_DEBUG("spells.dk", "Festering Scythe: {} {} on {} period {} -> {} ms", caster->GetName(), plague,
                            enemy->GetName(), before, tickEff->GetPeriod());
                    }
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const { Recalculate(); }
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const { Recalculate(); }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dk_festering_scythe_haste::HandleApply, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_dk_festering_scythe_haste::HandleRemove, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
    }
};

// 55090 - Scourge Strike, 207311 - Clawing Shadows, 433895 - Vampiric Strike (Unholy): the caster's plagues on the target erupt
// for one tick each (Virulent Plague 1241167, Dread Plague 1241171, ErruptPlague); Virulent Plague spreads
// to an enemy near the target that lacks it, and lands on the target when it has none (SimulationCraft midnight
// scourge_strike_base_t::impact). With Infliction of Sorrow 434143 a Vampiric Strike erupts them effect 5 percent harder and
// extends both by effect 4 milliseconds (death_knight_t::trigger_infliction_of_sorrow).
class spell_dk_scourge_strike_plagues : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        return ValidateSpellInfo({ SPELL_VIRULENT_PLAGUE, SPELL_VIRULENT_ERUPT, SPELL_DREAD_PLAGUE, SPELL_DREAD_ERUPT, SPELL_DK_UNHOLY })
            && ValidateSpellEffect({ { SPELL_INFLICTION_OF_SORROW, EFFECT_5 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_DK_UNHOLY);
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || !target->IsAlive())
            return;

        float pct = 100.0f;
        int32 extendMs = 0;
        if (GetSpellInfo()->Id == SPELL_VAMPIRIC_STRIKE)
            if (Aura const* infliction = caster->GetAura(SPELL_INFLICTION_OF_SORROW))
            {
                AddPct(pct, float(infliction->GetSpellInfo()->GetEffect(EFFECT_5).CalcValue(caster)));
                extendMs = infliction->GetSpellInfo()->GetEffect(EFFECT_4).CalcValue(caster);
            }

        ErruptPlague(caster, target, SPELL_VIRULENT_PLAGUE, SPELL_VIRULENT_ERUPT, pct);
        if (target->HasAura(SPELL_VIRULENT_PLAGUE, caster->GetGUID()))
            SpreadVirulentPlague(caster, target);
        ErruptPlague(caster, target, SPELL_DREAD_PLAGUE, SPELL_DREAD_ERUPT, pct);
        if (!target->HasAura(SPELL_VIRULENT_PLAGUE, caster->GetGUID()))
            caster->CastSpell(target, SPELL_VIRULENT_PLAGUE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));

        if (extendMs > 0)
            for (uint32 plague : { SPELL_VIRULENT_PLAGUE, SPELL_DREAD_PLAGUE })
                if (Aura* aura = target->GetAura(plague, caster->GetGUID()))
                {
                    int32 const duration = aura->GetDuration() + extendMs;
                    if (duration > aura->GetMaxDuration())
                        aura->SetMaxDuration(duration);
                    aura->SetDuration(duration);
                }

        TC_LOG_DEBUG("spells.dk", "Scourge Strike plagues: {} spell {} on {}, erupt {:.0f}%, extend {} ms", caster->GetName(),
            GetSpellInfo()->Id, target->GetName(), pct, extendMs);
    }

    static void SpreadVirulentPlague(Unit* caster, Unit* target)
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        std::list<Unit*> enemies;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(target, caster, 30.0f);
        Trinity::UnitListSearcher searcher(target, enemies, check);
        Cell::VisitAllObjects(target, searcher, 30.0f);
        enemies.sort(Trinity::ObjectDistanceOrderPred(target));
        for (Unit* enemy : enemies)
        {
            if (enemy == target || !enemy->IsAlive() || !enemy->IsInCombatWith(caster) || !caster->IsValidAttackTarget(enemy)
                || enemy->HasAura(SPELL_VIRULENT_PLAGUE, caster->GetGUID()))
                continue;
            caster->CastSpell(enemy, SPELL_VIRULENT_PLAGUE, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
            return;
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_scourge_strike_plagues::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// The Blood is Life 434260: Dark Transformation, or a Blood death knight's Dancing Rune Weapon, summons a Blood Beast 434237; one at a time (the
// spell's description).
static void SummonBloodBeast(Unit* owner)
{
    static constexpr uint32 SPELL_BLOOD_BEAST_SHOWN = 460605;
    using namespace spell_dk_lord_of_the_dead_impl;
    if (!owner->HasAura(SPELL_THE_BLOOD_IS_LIFE))
        return;
    for (TempSummon* beast : OwnedSummons(owner, NPC_BLOOD_BEAST))
        beast->UnSummon();
    SpellCastResult const result = owner->CastSpell(owner->GetPosition(), SPELL_SUMMON_BLOOD_BEAST, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    // shows the player how long the beast stays
    owner->CastSpell(owner, SPELL_BLOOD_BEAST_SHOWN, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    for (TempSummon* beast : OwnedSummons(owner, NPC_BLOOD_BEAST))
        ApplyPetCritMastery(owner, beast);
    TC_LOG_DEBUG("spells.dk", "The Blood is Life: {} summoned a Blood Beast, result {}", owner->GetName(), uint32(result));
}

// 1233448 - Dark Transformation (aura on the pet): Magus of the Dead 390196 raises a Magus of the Dead for its effect 0
// milliseconds; Commander of the Dead 390259 applies its buff 390260 and empowers the summons up; The Blood is Life 434260
// summons a Blood Beast 434237; Reaping 377514 grants Reaping 1242654 (Soul Reaper on any
// target, its cooldown reset by the buff's effect 1).
class spell_dk_dark_transformation_magus : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        return ValidateSpellInfo({ SPELL_MAGUS_OF_THE_DEAD_TALENT, SPELL_SUMMON_MAGUS, SPELL_REAPING_TALENT, SPELL_REAPING_BUFF,
            SPELL_THE_BLOOD_IS_LIFE, SPELL_SUMMON_BLOOD_BEAST, SPELL_COMMANDER_OF_THE_DEAD_TALENT, SPELL_COMMANDER_OF_THE_DEAD_BUFF,
            SPELL_COMMANDER_OF_THE_DEAD_PET });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        Unit* owner = GetTarget()->GetOwner();
        if (!owner)
            return;
        if (owner->HasAura(SPELL_COMMANDER_OF_THE_DEAD_TALENT))
        {
            owner->CastSpell(owner, SPELL_COMMANDER_OF_THE_DEAD_BUFF, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
            uint32 empowered = 0;
            for (uint32 entry : { NPC_MAGUS_OF_THE_DEAD, NPC_LORD_OF_THE_DEAD, NPC_ABOMINATION, uint32(NPC_DK_LESSER_GHOUL) })
                for (TempSummon* summon : OwnedSummons(owner, entry))
                {
                    ApplyCommanderOfTheDead(owner, summon);
                    ++empowered;
                }
            TC_LOG_DEBUG("spells.dk", "Commander of the Dead: {} buff {} empowered {} summons", owner->GetName(),
                owner->HasAura(SPELL_COMMANDER_OF_THE_DEAD_BUFF) ? 1 : 0, empowered);
        }
        if (AuraEffect const* magus = owner->GetAuraEffect(SPELL_MAGUS_OF_THE_DEAD_TALENT, EFFECT_0))
            SummonMagus(owner, Milliseconds(magus->GetAmountAsInt()), "Dark Transformation");
        SummonBloodBeast(owner);
        if (owner->HasAura(SPELL_REAPING_TALENT))
            owner->CastSpell(owner, SPELL_REAPING_BUFF, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_dk_dark_transformation_magus::HandleApply, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 42650 - Army of the Dead: Magus of the Dead 390196 raises a Magus of the Dead for its effect 0 milliseconds; Raise Abomination
// 1242608 raises an Abomination 288853.
class spell_dk_army_of_the_dead_magus : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        return ValidateSpellInfo({ SPELL_MAGUS_OF_THE_DEAD_TALENT, SPELL_SUMMON_MAGUS, SPELL_RAISE_ABOMINATION_TALENT, SPELL_SUMMON_ABOMINATION });
    }

    void HandleAfterCast() const
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        Unit* caster = GetCaster();
        if (AuraEffect const* magus = caster->GetAuraEffect(SPELL_MAGUS_OF_THE_DEAD_TALENT, EFFECT_0))
            SummonMagus(caster, Milliseconds(magus->GetAmountAsInt()), "Army of the Dead");
        // Raise Abomination 1242608: Army of the Dead also raises an Abomination 288853.
        if (caster->HasAura(SPELL_RAISE_ABOMINATION_TALENT))
        {
            SpellCastResult const result = caster->CastSpell(caster->GetPosition(), SPELL_SUMMON_ABOMINATION, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
            for (TempSummon* abomination : OwnedSummons(caster, NPC_ABOMINATION))
                EmpowerSummon(caster, abomination);
            TC_LOG_DEBUG("spells.dk", "Raise Abomination: {} raised an Abomination, result {}", caster->GetName(), uint32(result));
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_army_of_the_dead_magus::HandleAfterCast);
    }
};

// 343294 - Soul Reaper: consumes up to effect 2 Lesser Ghoul 1254252 stacks, summoning a Lesser Ghoul 275430 for each
// (SimulationCraft midnight soul_reaper_t::execute), and spends Reaping 1242654.
class spell_dk_soul_reaper_lesser_ghoul : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        return ValidateSpellInfo({ SPELL_LESSER_GHOUL_STACKS, SPELL_LESSER_GHOUL_SUMMON, SPELL_REAPING_BUFF })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void HandleAfterCast() const
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        Unit* caster = GetCaster();
        caster->RemoveAurasDueToSpell(SPELL_REAPING_BUFF);
        Aura* stacks = caster->GetAura(SPELL_LESSER_GHOUL_STACKS);
        if (!stacks)
            return;
        int32 const consumed = std::min<int32>(int32(GetEffectInfo(EFFECT_2).CalcValue(caster)), stacks->GetStackAmount());
        for (int32 i = 0; i < consumed; ++i)
            caster->CastSpell(caster, SPELL_LESSER_GHOUL_SUMMON, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
        stacks->ModStackAmount(-consumed, AURA_REMOVE_BY_EXPIRE);
        TC_LOG_DEBUG("spells.dk", "Soul Reaper: {} consumed {} Lesser Ghoul stacks", caster->GetName(), consumed);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_dk_soul_reaper_lesser_ghoul::HandleAfterCast);
    }
};

// 163366 - Magus of the Dead, 264321 - Lord of the Dead: cast at the owner's target. With Death Knight Unholy 12.1 Class Set
// 2pc 1296654 the magus casts Necrotic Bolt 1297055 and Withering Grasp 1297091 (kept on the target) and the lord Necrotic
// Bolt 1297086; without it Frostbolt 317792 (on its 6 s slow's duration) and Shadow Bolt 317791, and Frostbolt 1292107.
struct npc_dk_magus_of_the_dead : public ScriptedAI
{
    npc_dk_magus_of_the_dead(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* /*who*/) override { }

    void SetData(uint32 id, uint32 value) override
    {
        if (id == spell_dk_lord_of_the_dead_impl::DATA_LORD_MAGUS_SECONDS)
            _magusSeconds = value;
    }

    uint32 GetData(uint32 id) const override
    {
        return id == spell_dk_lord_of_the_dead_impl::DATA_LORD_MAGUS_SECONDS ? _magusSeconds : 0;
    }

    Unit* SelectOwnerTarget(Unit* owner) const
    {
        auto valid = [&](Unit* who) { return who && who->IsAlive() && me->IsValidAttackTarget(who) && who->IsInCombatWith(owner); };
        if (Unit* victim = owner->GetVictim(); valid(victim))
            return victim;
        if (Player* player = owner->ToPlayer())
            if (Unit* selected = player->GetSelectedUnit(); valid(selected))
                return selected;
        return nullptr;
    }

    void UpdateAI(uint32 diff) override
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        _frostboltCooldown = _frostboltCooldown > diff ? _frostboltCooldown - diff : 0;
        Unit* owner = SummonOwner(me);
        if (!owner || me->HasUnitState(UNIT_STATE_CASTING))
            return;

        Unit* target = SelectOwnerTarget(owner);
        if (!target)
            return;
        if (me->GetVictim() != target)
            AttackStartCaster(target, 25.0f);

        // A Magus or Lord casts at its owner's cast speed (SimulationCraft midnight death_knight_pet_t takes the owner's spell haste).
        me->SetModCastingSpeed(std::clamp(*owner->m_unitData->ModCastingSpeed, 0.25f, 2.0f));

        bool const setBonus = owner->HasAura(SPELL_UNHOLY_12_1_CLASS_SET_2PC);
        uint32 spellId;
        if (me->GetEntry() == NPC_LORD_OF_THE_DEAD)
            spellId = setBonus ? SPELL_LORD_NECROTIC_BOLT : SPELL_LORD_FROSTBOLT;
        else if (!_frostboltCooldown)
        {
            // The magus's Frostbolt / Necrotic Bolt comes back after its slow's duration; Withering Grasp or Shadow Bolt fills
            // the casts between (SimulationCraft midnight magus_pet_t APL: necrotic_bolt, withering_grasp).
            spellId = setBonus ? SPELL_MAGUS_NECROTIC_BOLT : SPELL_MAGUS_FROSTBOLT;
            _frostboltCooldown = 6000;
        }
        else
            spellId = setBonus ? SPELL_MAGUS_WITHERING_GRASP : SPELL_MAGUS_SHADOW_BOLT;

        // The spells' 1 energy cost is not paid (the summon has no energy to spend; SimulationCraft midnight magus_spell_t zeroes
        // it). Withering Grasp rolls its remaining damage into the refreshed aura and keeps ticking on its own timer.
        TriggerCastFlags flags = TRIGGERED_IGNORE_POWER_COST;
        if (spellId == SPELL_MAGUS_WITHERING_GRASP)
            flags = TriggerCastFlags(flags | TRIGGERED_DONT_RESET_PERIODIC_TIMER);
        SpellCastResult const result = me->CastSpell(target, spellId, CastSpellExtraArgs(flags));
        Aura const* unholyAura = owner->GetAura(SPELL_UNHOLY_AURA_HASTE);
        TC_LOG_DEBUG("spells.dk", "Magus cast: {} {} {} spell {} result {} distance {:.1f} owner cast speed {:.3f} Unholy Aura stacks {} amount {}",
            owner->GetName(), me->GetEntry(), me->GetGUID().GetCounter(), spellId, uint32(result), me->GetDistance(target),
            *owner->m_unitData->ModCastingSpeed, unholyAura ? unholyAura->GetStackAmount() : 0,
            unholyAura && unholyAura->GetEffect(EFFECT_0) ? unholyAura->GetEffect(EFFECT_0)->GetAmount() : 0);
    }

private:
    uint32 _magusSeconds = 0;
    uint32 _frostboltCooldown = 0;
};

// 317791, 317792, 1297055 - Magus of the Dead; 1292107, 1297086 - Lord of the Dead: the attack power coefficient applies to
// the owner's attack power times the summon's share; the Lord deals 1% more per second its sacrificed magi had left, and the
// 12.1 Class Set 4pc raises Necrotic Bolt on an enemy below its health threshold.
class spell_dk_magus_of_the_dead_bolt : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& spellEffectInfo, Unit* victim, int32& damage, int32& /*flatMod*/, float& pctMod) const
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        Creature* summon = GetCaster()->ToCreature();
        Unit* owner = summon ? SummonOwner(summon) : nullptr;
        if (!owner)
            return;
        damage = int32(owner->GetTotalAttackPowerValue(BASE_ATTACK) * OwnerAttackPowerShare(summon) * spellEffectInfo.BonusCoefficientFromAP);
        if (summon->GetEntry() == NPC_LORD_OF_THE_DEAD && summon->AI())
            AddPct(pctMod, summon->AI()->GetData(DATA_LORD_MAGUS_SECONDS));
        if (GetSpellInfo()->Id == SPELL_MAGUS_NECROTIC_BOLT || GetSpellInfo()->Id == SPELL_LORD_NECROTIC_BOLT)
            ApplyClassSet4pc(owner, victim, EFFECT_0, pctMod);
        LogSummonDamageFactors(summon, owner, GetSpellInfo(), victim, damage, pctMod);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dk_magus_of_the_dead_bolt::CalculateDamage);
    }
};

// 1297091 - Withering Grasp (Magus of the Dead): the periodic damage from the owner's attack power times the magus's share; the
// 12.1 Class Set 4pc raises each tick on an enemy below its health threshold.
class spell_dk_magus_withering_grasp : public AuraScript
{
    void CalculateAmount(AuraEffect const* aurEff, SpellEffectValue& amount, bool& canBeRecalculated) const
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        canBeRecalculated = false;
        Unit* caster = GetCaster();
        Creature* summon = caster ? caster->ToCreature() : nullptr;
        Unit* owner = summon ? SummonOwner(summon) : nullptr;
        if (!owner)
            return;
        amount = owner->GetTotalAttackPowerValue(BASE_ATTACK) * OwnerAttackPowerShare(summon) * aurEff->GetSpellEffectInfo().BonusCoefficientFromAP;
    }

    void CalculateDamage(AuraEffect const* /*aurEff*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        Unit* caster = GetCaster();
        Unit* owner = caster ? SummonOwner(caster) : nullptr;
        if (owner)
            ApplyClassSet4pc(owner, victim, EFFECT_1, pctMod);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_dk_magus_withering_grasp::CalculateAmount, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
        DoEffectCalcDamageAndHealing += AuraEffectCalcDamageFn(spell_dk_magus_withering_grasp::CalculateDamage, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

namespace spell_dk_lord_of_the_dead_impl
{
// The owner's victim, else its selected hostile target, when it is alive, attackable by the summon and in combat with the owner.
Unit* SelectOwnerTarget(Creature const* summon, Unit* owner)
{
    auto valid = [&](Unit* who) { return who && who->IsAlive() && summon->IsValidAttackTarget(who) && who->IsInCombatWith(owner); };
    if (Unit* victim = owner->GetVictim(); valid(victim))
        return victim;
    if (Player* player = owner->ToPlayer())
        if (Unit* selected = player->GetSelectedUnit(); valid(selected))
            return selected;
    return nullptr;
}
}

// 217228 - Blood Beast (The Blood is Life 434260): attacks its owner's target and casts Corrupted Blood 434574 on its 3 s cooldown.
// It stores the damage it deals and, with Pact of the San'layn 434261, that effect 0 percent of its owner's Shadow damage; as it
// expires or dies its owner casts Blood Eruption 434246 at it for The Blood is Life effect 1 percent of the store and is healed for as much
// (SimulationCraft midnight blood_beast_pet_t::demise, the_blood_is_life_t).
struct npc_dk_blood_beast : public ScriptedAI
{
    npc_dk_blood_beast(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* /*who*/) override { }

    void SetData(uint32 id, uint32 value) override
    {
        if (id == spell_dk_lord_of_the_dead_impl::DATA_BLOOD_BEAST_STORE)
            _stored += value;
    }

    void DamageDealt(Unit* /*victim*/, uint32& damage, DamageEffectType /*damageType*/) override
    {
        _stored += damage;
    }

    void JustDied(Unit* /*killer*/) override
    {
        Erupt();
    }

    void Erupt()
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        if (_erupted)
            return;
        _erupted = true;
        Unit* owner = SummonOwner(me);
        AuraEffect const* talent = owner ? owner->GetAuraEffect(SPELL_THE_BLOOD_IS_LIFE, EFFECT_1) : nullptr;
        if (!talent || !_stored)
            return;
        int32 const amount = int32(CalculatePct(double(_stored), talent->GetAmountAsInt()));
        SpellCastResult const result = owner->CastSpell(me->GetPosition(), SPELL_BLOOD_ERUPTION, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, amount } }
        });
        owner->CastSpell(owner, SPELL_BLOOD_ERUPTION_HEAL, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, amount));
        TC_LOG_DEBUG("spells.dk", "Blood Beast: {} stored {} damage, Blood Eruption {} result {}", owner->GetName(), _stored, amount, uint32(result));
    }

    void UpdateAI(uint32 diff) override
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        if (TempSummon* summon = me->ToTempSummon(); summon && summon->GetTimer() <= Milliseconds(diff + 200))
        {
            Erupt();
            return;
        }

        _corruptedBloodCooldown = _corruptedBloodCooldown > diff ? _corruptedBloodCooldown - diff : 0;
        Unit* owner = SummonOwner(me);
        if (!owner)
            return;
        Unit* target = SelectOwnerTarget(me, owner);
        if (!target)
            return;
        if (me->GetVictim() != target)
            AttackStart(target);
        if (!_corruptedBloodCooldown && me->IsWithinMeleeRange(target) && !me->HasUnitState(UNIT_STATE_CASTING))
        {
            me->CastSpell(target, SPELL_CORRUPTED_BLOOD, CastSpellExtraArgs(TRIGGERED_IGNORE_POWER_COST));
            _corruptedBloodCooldown = 3000;
        }
    }

private:
    uint64 _stored = 0;
    uint32 _corruptedBloodCooldown = 3000; // the first cast comes one cooldown after it arrives
    bool _erupted = false;
};

// 27893 - Dancing Rune Weapon: swings at its owner's target; what it repeats of its owner's abilities is spell_dk_dancing_rune_weapon's.
struct npc_dk_dancing_rune_weapon : public ScriptedAI
{
    npc_dk_dancing_rune_weapon(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* /*who*/) override { }

    void OnDespawn() override
    {
        if (Unit* owner = spell_dk_lord_of_the_dead_impl::SummonOwner(me); owner && owner->IsInWorld())
            DancingRuneWeaponLeaves(owner);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        Unit* owner = SummonOwner(me);
        if (!owner)
            return;
        if (Unit* target = SelectOwnerTarget(me, owner); target && me->GetVictim() != target)
            AttackStart(target);
    }
};

// 149555 - Abomination (Raise Abomination 1242608): attacks its owner's target and casts Disease Cloud 1244347 on arrival and every
// talent effect 0 seconds (SimulationCraft midnight abomination_pet_t::arise).
struct npc_dk_abomination : public ScriptedAI
{
    npc_dk_abomination(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* /*who*/) override { }

    void UpdateAI(uint32 diff) override
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        _diseaseCloudTimer = _diseaseCloudTimer > diff ? _diseaseCloudTimer - diff : 0;
        Unit* owner = SummonOwner(me);
        if (!owner)
            return;
        Unit* target = SelectOwnerTarget(me, owner);
        if (!target)
            return;
        if (me->GetVictim() != target)
            AttackStart(target);
        if (!_diseaseCloudTimer)
        {
            AuraEffect const* talent = owner->GetAuraEffect(SPELL_RAISE_ABOMINATION_TALENT, EFFECT_0);
            me->CastSpell(me, SPELL_DISEASE_CLOUD, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
            _diseaseCloudTimer = uint32(std::max(talent ? talent->GetAmountAsInt() : 2, 1) * IN_MILLISECONDS);
        }
    }

private:
    uint32 _diseaseCloudTimer = 0;
};

// 237409 - Lesser Ghoul: attacks its owner's target with melee swings at its owner's melee haste and casts Claw 199373 whenever
// it holds 40 Energy, on a 1.5 s global cooldown; Energy starts at 100 and regenerates 10 per second at its owner's haste
// (SimulationCraft midnight base_ghoul_pet_t, lesser_ghoul_pet_t::lesser_ghoul_claw_base_t).
struct npc_dk_lesser_ghoul : public ScriptedAI
{
    static constexpr uint32 SPELL_CLAW = 199373;
    static constexpr float CLAW_COST = 40.0f;
    static constexpr float MAX_ENERGY = 100.0f;
    static constexpr float ENERGY_PER_SECOND = 10.0f;
    static constexpr uint32 GLOBAL_COOLDOWN = 1500;

    npc_dk_lesser_ghoul(Creature* creature) : ScriptedAI(creature) { }

    void MoveInLineOfSight(Unit* /*who*/) override { }

    void UpdateAI(uint32 diff) override
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        Unit* owner = SummonOwner(me);
        if (!owner)
            return;
        float const ownerHaste = std::max(*owner->m_unitData->ModHaste, 0.1f);
        if (!_hasted)
        {
            _hasted = true;
            float const hastePct = (1.0f / ownerHaste - 1.0f) * 100.0f;
            if (hastePct > 0.0f)
                me->ApplyAttackTimePercentMod(BASE_ATTACK, hastePct, true);
        }
        _energy = std::min(MAX_ENERGY, _energy + ENERGY_PER_SECOND / ownerHaste * float(diff) / float(IN_MILLISECONDS));
        _globalCooldown = _globalCooldown > diff ? _globalCooldown - diff : 0;

        Unit* target = SelectOwnerTarget(me, owner);
        if (!target)
            return;
        if (me->GetVictim() != target)
            AttackStart(target);
        if (!_globalCooldown && _energy >= CLAW_COST && me->IsWithinMeleeRange(target) && !me->HasUnitState(UNIT_STATE_CASTING))
        {
            me->CastSpell(target, SPELL_CLAW, CastSpellExtraArgs(TRIGGERED_IGNORE_POWER_COST));
            _energy -= CLAW_COST;
            _globalCooldown = GLOBAL_COOLDOWN;
        }
    }

private:
    float _energy = MAX_ENERGY;
    uint32 _globalCooldown = 0;
    bool _hasted = false;
};

// 47468 - Claw (Risen Ghoul autocast): the ghoul strikes with Sweeping Claws 91778 while its Dark Transformation 1233448 is up and
// with Claw 91776 otherwise; the strike spends its 40 Energy (SimulationCraft midnight ghoul_pet_t action list), so the autocast
// waits for the Energy to regenerate. The ghoul takes its owner's pet critical strike auras.
class spell_dk_ghoul_claw : public SpellScript
{
    static constexpr uint32 SPELL_GHOUL_CLAW = 91776;
    static constexpr uint32 SPELL_SWEEPING_CLAWS = 91778;
    static constexpr uint32 SPELL_DARK_TRANSFORMATION = 1233448;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_GHOUL_CLAW, SPELL_SWEEPING_CLAWS });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;
        if (Unit* owner = caster->GetOwner())
            ApplyPetCritMastery(owner, caster);
        // 47468 only requires the Energy (SPELL_ATTR6_DO_NOT_CONSUME_RESOURCES); the strike it casts spends it.
        bool const transformed = caster->HasAura(SPELL_DARK_TRANSFORMATION);
        int32 const energyBefore = caster->GetPower(POWER_ENERGY);
        SpellCastResult const result = caster->CastSpell(target, transformed ? SPELL_SWEEPING_CLAWS : SPELL_GHOUL_CLAW,
            CastSpellExtraArgs(TriggerCastFlags((TRIGGERED_FULL_MASK & ~TRIGGERED_IGNORE_POWER_COST) | TRIGGERED_IGNORE_CASTER_AURASTATE))
                .SetTriggeringSpell(GetSpell()));
        TC_LOG_DEBUG("spells.dk", "Ghoul Claw: {} transformed {} result {} energy {} -> {}", caster->GetGUID().GetCounter(), transformed ? 1 : 0,
            uint32(result), energyBefore, caster->GetPower(POWER_ENERGY));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dk_ghoul_claw::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 434574 - Corrupted Blood (Blood Beast), 1244347 - Disease Cloud (Abomination): the attack power coefficient applies to the owner's
// attack power times the summon's share. The Blood Beast has that attack power itself (Guardian::UpdateAttackPowerAndDamage).
class spell_dk_summon_owner_attack_power : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& spellEffectInfo, Unit* victim, int32& damage, int32& /*flatMod*/, float& pctMod) const
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        Creature* summon = GetCaster()->ToCreature();
        Unit* owner = summon ? SummonOwner(summon) : nullptr;
        if (!owner)
            return;
        if (summon->GetEntry() != NPC_BLOOD_BEAST)
            damage = int32(owner->GetTotalAttackPowerValue(BASE_ATTACK) * OwnerAttackPowerShare(summon) * spellEffectInfo.BonusCoefficientFromAP);
        // the logged Corrupted Blood falls off past the talent's number of targets, like the explosion the talent's text gives it for
        if (summon->GetEntry() == NPC_BLOOD_BEAST)
            if (AuraEffect const* limit = owner->GetAuraEffect(SPELL_THE_BLOOD_IS_LIFE, EFFECT_2))
                if (int64 const targets = GetUnitTargetCountForEffect(spellEffectInfo.EffectIndex); targets > limit->GetAmount())
                    pctMod *= std::sqrt(float(limit->GetAmount()) / float(targets));
        LogSummonDamageFactors(summon, owner, GetSpellInfo(), victim, damage, pctMod);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_dk_summon_owner_attack_power::CalculateDamage);
    }
};

// 434261 - Pact of the San'layn: effect 0 percent of the Death Knight's Shadow damage (spell_proc: Shadow school, harmful spell and
// periodic hits) goes into the Blood Beast's store.
class spell_dk_pact_of_the_sanlayn : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && damageInfo->GetDamage() && (damageInfo->GetSchoolMask() & SPELL_SCHOOL_MASK_SHADOW);
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        Unit* owner = GetTarget();
        uint32 const share = CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), aurEff->GetAmountAsInt());
        if (!share)
            return;
        for (TempSummon* beast : OwnedSummons(owner, NPC_BLOOD_BEAST))
            if (beast->AI())
                beast->AI()->SetData(DATA_BLOOD_BEAST_STORE, share);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_dk_pact_of_the_sanlayn::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_dk_pact_of_the_sanlayn::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 275430 - Lesser Ghoul, 1294026 - Lesser Ghoul (Army of the Dead): a new ghoul takes Commander of the Dead. While Army of the Dead 42650 is up a 275430 summon raises no
// ghoul: every Army of the Dead ghoul executes its Orders instead, Epidemic Order 1300330 around itself when 3 or more enemies
// stand within 8 yards of its target, else Death Order 1294264 on the target (SimulationCraft midnight
// summon_lesser_ghoul_t::execute, lesser_ghoul_pet_t::trigger_orders). With Necromancer's Cunning 288848 a ghoul that expires
// explodes in Ruptured Viscera 1247379 (lesser_ghoul_pet_t::dismiss); a putrefied ghoul is removed before that.
class spell_dk_lesser_ghoul_summon : public SpellScript
{
    static constexpr uint32 SPELL_ARMY_OF_THE_DEAD = 42650;
    static constexpr uint32 SPELL_ARMY_GHOUL = 1294026;
    static constexpr uint32 SPELL_DEATH_ORDER = 1294264;
    static constexpr uint32 SPELL_EPIDEMIC_ORDER = 1300330;
    static constexpr uint32 SPELL_NECROMANCERS_CUNNING = 288848;
    static constexpr uint32 SPELL_RUPTURED_VISCERA = 1247379;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ARMY_OF_THE_DEAD, SPELL_ARMY_GHOUL, SPELL_DEATH_ORDER, SPELL_EPIDEMIC_ORDER, SPELL_NECROMANCERS_CUNNING,
            SPELL_RUPTURED_VISCERA });
    }

    static std::vector<TempSummon*> ArmyGhouls(Unit* owner)
    {
        std::vector<TempSummon*> ghouls = spell_dk_lord_of_the_dead_impl::OwnedSummons(owner, NPC_DK_LESSER_GHOUL);
        std::erase_if(ghouls, [](TempSummon const* ghoul) { return *ghoul->m_unitData->CreatedBySpell != SPELL_ARMY_GHOUL; });
        return ghouls;
    }

    static uint32 EnemiesNear(Unit* owner, Unit* target)
    {
        std::list<Unit*> enemies;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(target, owner, 8.0f);
        Trinity::UnitListSearcher searcher(target, enemies, check);
        Cell::VisitAllObjects(target, searcher, 8.0f);
        return uint32(std::ranges::count_if(enemies, [owner](Unit* enemy) { return enemy->IsAlive() && enemy->IsInCombatWith(owner); }));
    }

    void HandleSummon(SpellEffIndex effIndex)
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        Unit* caster = GetCaster();
        if (GetSpellInfo()->Id == SPELL_ARMY_GHOUL || !caster->HasAura(SPELL_ARMY_OF_THE_DEAD))
            return;
        std::vector<TempSummon*> const army = ArmyGhouls(caster);
        if (army.empty())
            return;

        PreventHitDefaultEffect(effIndex);
        uint32 deathOrders = 0;
        uint32 epidemicOrders = 0;
        for (TempSummon* ghoul : army)
        {
            Unit* target = SelectOwnerTarget(ghoul, caster);
            if (!target)
                continue;
            if (EnemiesNear(caster, target) >= 3)
            {
                ghoul->CastSpell(ghoul, SPELL_EPIDEMIC_ORDER, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
                ++epidemicOrders;
            }
            else
            {
                ghoul->CastSpell(target, SPELL_DEATH_ORDER, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
                ++deathOrders;
            }
        }
        _ordered = true;
        TC_LOG_DEBUG("spells.dk", "Army of the Dead orders: {} {} army ghouls, {} Death Orders, {} Epidemic Orders", caster->GetName(), army.size(),
            deathOrders, epidemicOrders);
    }

    void ScheduleViscera() const
    {
        using namespace spell_dk_lord_of_the_dead_impl;
        Unit* caster = GetCaster();
        if (_ordered)
            return;
        bool const viscera = caster->HasAura(SPELL_NECROMANCERS_CUNNING);
        // A ghoul summoned this cast still holds the full duration; its timer is then lowered by 1 ms so a later cast in the same
        // update does not schedule it again.
        Milliseconds const duration(GetSpellInfo()->GetDuration());
        uint32 scheduled = 0;
        std::vector<TempSummon*> const ghouls = OwnedSummons(caster, NPC_DK_LESSER_GHOUL);
        for (TempSummon* ghoul : ghouls)
        {
            if (ghoul->GetTimer() != duration || duration <= 500ms)
                continue;
            ghoul->ModifyTimer(-1ms);
            EmpowerSummon(caster, ghoul);
            if (!viscera)
                continue;
            ++scheduled;
            ghoul->m_Events.AddEventAtOffset([ghoul]()
            {
                if (ghoul->IsAlive())
                    ghoul->CastSpell(ghoul, SPELL_RUPTURED_VISCERA, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
            }, duration - 300ms);
        }
        TC_LOG_DEBUG("spells.dk", "Ruptured Viscera: {} spell {} scheduled {} of {} ghouls", caster->GetName(), GetSpellInfo()->Id, scheduled, ghouls.size());
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_dk_lesser_ghoul_summon::HandleSummon, EFFECT_1, SPELL_EFFECT_SUMMON);
        AfterCast += SpellCastFn(spell_dk_lesser_ghoul_summon::ScheduleViscera);
    }

    bool _ordered = false;
};

void AddSC_deathknight_spell_scripts()
{
    RegisterSpellScript(spell_dk_frostwyrms_fury);
    RegisterSpellScript(spell_dk_icy_death_torrent);
    RegisterSpellScript(spell_dk_freezing_tempest);
    RegisterSpellScript(spell_dk_reapers_mark_aura);
    RegisterSpellScript(spell_dk_reapers_mark_explosion);
    RegisterSpellScript(spell_dk_reapers_mark_exterminate);
    RegisterSpellScript(spell_dk_obliterate_exterminate);
    RegisterSpellScript(spell_dk_exterminate_buff);
    RegisterSpellScript(spell_dk_killing_machine_consume);
    RegisterSpellScript(spell_dk_empower_rune_weapon_killing_machine);
    RegisterSpellScript(spell_dk_killing_machine_talent);
    RegisterSpellScript(spell_dk_pillar_of_frost_frozen_dominion);
    RegisterSpellScript(spell_dk_pillar_of_frost_enduring_strength);
    RegisterSpellScript(spell_dk_frozen_dominion_winter);
    RegisterSpellScript(spell_dk_remorseless_winter_frozen_dominion);
    RegisterSpellScript(spell_dk_grim_reaper_killing_machine);
    RegisterSpellScript(spell_dk_obliterate_physical_frost);
    RegisterSpellScript(spell_dk_deathbringer_spec_damage);
    RegisterSpellScript(spell_dk_exterminate_killing_machine);
    RegisterSpellScript(spell_dk_glacial_advance);
    RegisterSpellScript(spell_dk_glacial_advance_damage);
    RegisterSpellScript(spell_dk_frostwyrms_fury_damage);
    RegisterSpellScript(spell_dk_pillar_of_frost_cold_embrace);
    RegisterSpellScript(spell_dk_gathering_storm);
    RegisterSpellScript(spell_dk_hyperpyrexia);
    RegisterSpellScript(spell_dk_breath_of_sindragosa_tick);
    RegisterSpellScript(spell_dk_reapers_mark_wave_of_souls);
    RegisterSpellScript(spell_dk_wave_of_souls_damage);
    RegisterSpellScript(spell_dk_soul_rupture);
    RegisterSpellScript(spell_dk_remorseless_winter_biting_cold);
    RegisterSpellScript(spell_dk_remorseless_winter_biting_cold_hit);
    RegisterSpellScript(spell_dk_remorseless_winter_cryogenic_chamber);
    RegisterSpellScript(spell_dk_advantage_t10_4p);
    RegisterSpellScript(spell_dk_anti_magic_shell);
    RegisterSpellScriptWithArgs(spell_dk_apply_bone_shield, "spell_dk_marrowrend_apply_bone_shield", EFFECT_2);
    RegisterSpellScriptWithArgs(spell_dk_apply_bone_shield, "spell_dk_deaths_caress_apply_bone_shield", EFFECT_2);
    RegisterSpellScript(spell_dk_army_of_the_dead);
    RegisterSpellScript(spell_dk_army_transform);
    RegisterSpellScript(spell_dk_birth);
    RegisterSpellScript(spell_dk_blinding_sleet);
    RegisterSpellScript(spell_dk_blooddrinker);
    RegisterSpellScript(spell_dk_blood_boil);
    RegisterSpellScript(spell_dk_blood_bond_periodic);
    RegisterSpellScript(spell_dk_blood_draw);
    RegisterSpellScript(spell_dk_brittle);
    RegisterSpellScript(spell_dk_blightfall);
    RegisterSpellScript(spell_dk_crimson_scourge);
    RegisterSpellScript(spell_dk_dancing_rune_weapon);
    RegisterSpellScript(spell_dk_dance_of_midnight_summon);
    RegisterSpellScript(spell_dk_dance_of_midnight_parry);
    RegisterSpellScript(spell_dk_dark_simulacrum);
    RegisterSpellScript(spell_dk_dark_simulacrum_buff);
    RegisterSpellScript(spell_dk_death_and_decay);
    RegisterSpellScript(spell_dk_death_coil);
    RegisterSpellScript(spell_dk_death_gate);
    RegisterSpellScript(spell_dk_death_grip_initial);
    RegisterSpellScript(spell_dk_death_pact);
    RegisterSpellScript(spell_dk_death_strike);
    RegisterSpellScript(spell_dk_death_strike_enabler);
    RegisterSpellScript(spell_dk_festering_strike);
    RegisterSpellScript(spell_dk_frost_fever_proc);
    RegisterSpellScript(spell_dk_ghoul_explode);
    RegisterSpellScript(spell_dk_glyph_of_scourge_strike_script);
    RegisterSpellScript(spell_dk_grip_of_the_dead);
    RegisterSpellScript(spell_dk_grip_of_the_dead_periodic);
    RegisterSpellScript(spell_dk_grip_of_the_dead_snare);
    RegisterSpellScript(spell_dk_heartbreaker);
    RegisterSpellScript(spell_dk_howling_blast);
    RegisterSpellScript(spell_dk_ice_prison);
    RegisterSpellScript(spell_dk_icy_talons);
    RegisterSpellScript(spell_dk_icy_talons_buff);
    RegisterSpellScript(spell_dk_improved_death_strike);
    RegisterSpellScript(spell_dk_mark_of_blood);
    RegisterSpellScript(spell_dk_necrosis);
    RegisterSpellScript(spell_dk_obliteration);
    RegisterSpellScript(spell_dk_permafrost);
    RegisterSpellScript(spell_dk_pet_geist_transform);
    RegisterSpellScript(spell_dk_pet_skeleton_transform);
    RegisterSpellScript(spell_dk_pvp_4p_bonus);
    RegisterSpellScript(spell_dk_raise_dead);
    RegisterSpellScript(spell_dk_raise_dead_marker);
    RegisterSpellScript(spell_dk_scourge_strike_lesser_ghoul);
    RegisterSpellScript(spell_dk_putrefy);
    RegisterSpellScript(spell_dk_putrefy_blightburst);
    RegisterSpellScript(spell_dk_dread_plague_forbidden_knowledge);
    RegisterSpellScript(spell_dk_festering_strike_scythe);
    RegisterSpellScript(spell_dk_festering_scythe);
    RegisterSpellScript(spell_dk_festering_scythe_haste);
    RegisterSpellScript(spell_dk_scourge_strike_plagues);
    RegisterSpellScript(spell_dk_dark_transformation_magus);
    RegisterSpellScript(spell_dk_army_of_the_dead_magus);
    RegisterSpellScript(spell_dk_soul_reaper_lesser_ghoul);
    RegisterCreatureAI(npc_dk_magus_of_the_dead);
    RegisterSpellScript(spell_dk_magus_of_the_dead_bolt);
    RegisterSpellScript(spell_dk_magus_withering_grasp);
    RegisterCreatureAI(npc_dk_blood_beast);
    RegisterCreatureAI(npc_dk_dancing_rune_weapon);
    RegisterCreatureAI(npc_dk_abomination);
    RegisterCreatureAI(npc_dk_lesser_ghoul);
    RegisterSpellScript(spell_dk_ghoul_claw);
    RegisterSpellScript(spell_dk_summon_owner_attack_power);
    RegisterSpellScript(spell_dk_pact_of_the_sanlayn);
    RegisterSpellScript(spell_dk_lesser_ghoul_summon);
    RegisterSpellScript(spell_dk_outbreak);
    RegisterSpellScript(spell_dk_outbreak_aoe);
    RegisterSpellScript(spell_dk_epidemic_graveyard);
    RegisterSpellScript(spell_dk_epidemic_graveyard_damage);
    RegisterSpellScript(spell_dk_necrotic_coil);
    RegisterSpellScript(spell_dk_vampiric_speed);
    RegisterSpellScript(spell_dk_vampiric_strike_passive);
    RegisterSpellScript(spell_dk_vampiric_strike_buff);
    RegisterSpellScript(spell_dk_vampiric_strike);
    RegisterSpellScript(spell_dk_infliction_of_sorrow);
    RegisterSpellScript(spell_dk_vampiric_strike_spec_damage);
    RegisterSpellScript(spell_dk_vampiric_strike_heal);
    RegisterSpellScript(spell_dk_gift_of_the_sanlayn_spec);
    RegisterSpellScript(spell_dk_blood_12_1_class_set_2pc);
    RegisterSpellScript(spell_dk_blood_debt);
    RegisterSpellScript(spell_dk_essence_of_the_blood_queen);
    RegisterSpellScript(spell_dk_killing_streak_haste);
    RegisterSpellScript(spell_dk_runic_empowerment);
    RegisterSpellScript(spell_dk_dark_transformation_gift);
    RegisterSpellScript(spell_dk_reaper_of_souls);
    RegisterSpellScript(spell_dk_rime);
    RegisterSpellScript(spell_dk_rune_of_sanguination);
    RegisterSpellScriptWithArgs(spell_dk_soul_reaper, "spell_dk_soul_reaper", EFFECT_1, EFFECT_2);
    RegisterSpellScriptWithArgs(spell_dk_soul_reaper, "spell_dk_soul_reaper_reaper_of_souls", EFFECT_0, Optional<SpellEffIndex>());
    RegisterSpellScript(spell_dk_subduing_grasp);
    RegisterSpellScript(spell_dk_suppression);
    RegisterSpellScript(spell_dk_t20_2p_rune_empowered);
    RegisterSpellScript(spell_dk_vampiric_blood);
    RegisterSpellScript(spell_dk_vestigial_shell);
    RegisterSpellScript(spell_dk_voracious);
    RegisterSpellScript(spell_dk_will_of_the_necropolis);
    RegisterSpellScript(spell_dk_lichborne_vampiric_aura);
    RegisterSpellScript(spell_dk_deaths_reach);
    RegisterSpellScript(spell_dk_death_strike_heal);
    RegisterSpellScript(spell_dk_blood_shield);
    RegisterSpellScript(spell_dk_bone_shield);
    RegisterSpellScript(spell_dk_red_thirst);
    RegisterSpellScript(spell_dk_umbilicus_eternus);
    RegisterSpellScript(spell_dk_umbilicus_eternus_talent);
    RegisterSpellScript(spell_dk_purgatory);
    RegisterSpellScript(spell_dk_shroud_of_purgatory);
    RegisterSpellScript(spell_dk_bloodied_blade);
    RegisterSpellScript(spell_dk_boiling_point);
    RegisterSpellScript(spell_dk_boiling_point_echo);
    RegisterSpellScript(spell_dk_crimson_scourge_buff);
    RegisterSpellScript(spell_dk_icebound_fortitude);
    RegisterSpellScript(spell_dk_bloody_fortitude);
    RegisterSpellScript(spell_dk_rune_mastery);
    RegisterSpellScript(spell_dk_blood_plague);
    RegisterSpellScript(spell_dk_bone_collector);
    RegisterSpellScript(spell_dk_bloody_demise);
    RegisterSpellScript(spell_dk_thrill_of_blood);

    RegisterAreaTriggerAI(at_dk_death_and_decay);
    RegisterAreaTriggerAI(at_dk_vampiric_aura);
}
