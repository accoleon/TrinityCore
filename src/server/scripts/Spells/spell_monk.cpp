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
 * Scripts for spells with SPELLFAMILY_MONK and SPELLFAMILY_GENERIC spells used by monk players.
 * Scriptnames of files in this file should be prefixed with "spell_monk_".
 */

#include "ScriptMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "BotAI.h"
#include "CellImpl.h"
#include "Containers.h"
#include "DB2Stores.h"
#include "Group.h"
#include "GameTime.h"
#include "GridNotifiersImpl.h"
#include "Item.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "PathGenerator.h"
#include "Player.h"
#include "Random.h"
#include "Spell.h"
#include "SpellHistory.h"
#include "SpellAuraEffects.h"
#include "SpellDamageRules.h"
#include "BrewmasterHealRules.h"
#include "FlurryStrikeRules.h"
#include <unordered_map>
#include <unordered_set>
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "StaggerRules.h"
#include "Timer.h"
#include <array>
#include <mutex>

enum MonkSpells
{
    SPELL_MONK_BLACK_OX_BREW                            = 115399,
    SPELL_MONK_BREATH_OF_FIRE_BREWMASTER                = 115181,
    SPELL_MONK_SALSALABIMS_STRENGTH                     = 383697,
    SPELL_MONK_STORMSTOUTS_LAST_KEG                     = 383707,
    SPELL_MONK_TRAINING_OF_NIUZAO                       = 383714,
    SPELL_MONK_TRAINING_OF_NIUZAO_BUFF                  = 383733,
    SPELL_MONK_DRAGONFIRE_BREW                          = 383994,
    SPELL_MONK_DRAGONFIRE_BREW_DAMAGE                   = 387621,
    SPELL_MONK_FACE_PALM                                = 389942,
    SPELL_MONK_EMPTY_BARREL_BUFF                        = 1265307,
    SPELL_MONK_EMPTY_BARREL_DAMAGE                      = 1265133,
    SPELL_MONK_BRING_ME_ANOTHER_KEG                     = 1265138,
    SPELL_MONK_BRING_ME_ANOTHER_DRINK                   = 1265141,
    SPELL_MONK_REFRESHING_DRINK                         = 1265140,
    SPELL_MONK_REFRESHING_DRINK_HEAL                    = 1265145,
    SPELL_MONK_BLACKOUT_COMBO_BUFF                      = 228563,
    SPELL_MONK_MEDITATIVE_FOCUS                         = 1271105,
    SPELL_MONK_GAI_PLINS_IMPERIAL_BREW                  = 383700,
    SPELL_MONK_GAI_PLINS_IMPERIAL_BREW_HEAL             = 383701,
    SPELL_MONK_OXEN_FORTITUDE                           = 1242197,
    SPELL_MONK_TOUCH_OF_DEATH_STAGGER                   = 325095,
    SPELL_MONK_VITAL_FLAME_HEAL                         = 1263408,
    SPELL_MONK_CELESTIAL_FORTUNE                        = 216519,
    SPELL_MONK_CELESTIAL_FORTUNE_HEAL                   = 216521,
    SPELL_MONK_ZEN_STATE                                = 1241136,
    SPELL_MONK_ASPECT_OF_HARMONY                        = 450508,
    SPELL_MONK_ASPECT_OF_HARMONY_ACCUMULATOR            = 450521,
    SPELL_MONK_ASPECT_OF_HARMONY_SPENDER                = 450711,
    SPELL_MONK_ASPECT_OF_HARMONY_DAMAGE                 = 450763,
    SPELL_MONK_COALESCENCE                              = 450529,
    SPELL_MONK_COALESCENCE_DAMAGE                       = 1292919,
    SPELL_MONK_PURIFIED_SPIRIT                          = 450867,
    SPELL_MONK_PURIFIED_SPIRIT_DAMAGE                   = 450820,
    SPELL_MONK_WAY_OF_A_THOUSAND_STRIKES                = 450965,
    SPELL_MONK_CLARITY_OF_PURPOSE                       = 451017,
    SPELL_MONK_ELEVATED_STAGGER                         = 1260619,
    SPELL_MONK_HIGH_TOLERANCE                           = 196737,
    SPELL_MONK_HARMONIC_SURGE                           = 1270958,
    SPELL_MONK_POTENTIAL_ENERGY                         = 1271048,
    SPELL_MONK_POTENTIAL_ENERGY_BUFF                    = 1270990,
    SPELL_MONK_HARMONIC_SURGE_DAMAGE                    = 1271011,
    SPELL_MONK_HARMONIC_SURGE_HEAL                      = 1271045,
    SPELL_MONK_BALANCED_STRATAGEM_MAGIC                 = 451508,
    SPELL_MONK_BALANCED_STRATAGEM_PHYSICAL              = 451514,
    SPELL_MONK_KEG_SMASH                                = 121253,
    SPELL_MONK_CELESTIAL_INFUSION                       = 1241059,
    SPELL_MONK_SPECIAL_DELIVERY_MISSILE                 = 196732,
    SPELL_MONK_QUICK_SIP                                = 388505,
    SPELL_MONK_ELIXIR_OF_DETERMINATION                  = 455139,
    SPELL_MONK_ELIXIR_OF_DETERMINATION_COOLDOWN         = 455180,
    SPELL_MONK_GIFT_OF_THE_OX_HEAL                      = 124507,
    SPELL_MONK_STRENGTH_OF_SPIRIT                       = 387276,
    SPELL_MONK_EXPEL_HARM                               = 322101,
    SPELL_MONK_EXPEL_HARM_DAMAGE                        = 115129,
    SPELL_MONK_HEALING_SPHERE_COUNT                     = 224863,
    SPELL_MONK_HEALING_SPHERE_EXPIRED                   = 178173,
    SPELL_MONK_HEALING_SPHERE_LEFT                      = 124506,
    SPELL_MONK_HEALING_SPHERE_RIGHT                     = 124503,
    SPELL_MONK_CHI_BURST                                = 123986,
    SPELL_MONK_CHI_BURST_RANGE                          = 460485,
    SPELL_MONK_CHI_BURST_DAMAGE                         = 148135,
    SPELL_MONK_CHI_BURST_HEAL                           = 130654,
    SPELL_MONK_RING_OF_PEACE_KNOCKBACK                  = 142895,
    SPELL_MONK_ELUSIVE_FOOTWORK                         = 387046,
    SPELL_MONK_ELUSIVE_BRAWLER                          = 195630,
    SPELL_MONK_CHI_TRANSFER                             = 1272452,
    SPELL_MONK_TIGERS_VIGOR                             = 451041,
    SPELL_MONK_MANTRA_OF_PURITY                         = 451036,
    SPELL_MONK_BREATH_OF_FIRE_DOT                       = 123725,
    SPELL_MONK_FLOW_OF_CHI_SPEED                        = 450574,
    SPELL_MONK_FLOW_OF_CHI_DAMAGE_REDUCTION             = 450572,
    SPELL_MONK_FLOW_OF_CHI_HEALING                      = 450571,
    SPELL_MONK_MANTRA_OF_PURITY_ABSORB                  = 451253,
    SPELL_MONK_BREWMASTER_MONK                          = 137023,
    SPELL_MONK_MISTWEAVER_MONK                          = 137024,
    SPELL_MONK_MANTRA_OF_TENACITY                       = 451029,
    SPELL_MONK_MANTRA_OF_TENACITY_CHI_COCOON            = 451299,
    SPELL_MONK_BURST_OF_LIFE_TALENT                     = 399226,
    SPELL_MONK_BURST_OF_LIFE_HEAL                       = 399230,
    SPELL_MONK_CALMING_COALESCENCE                      = 388218,
    SPELL_MONK_CELESTIAL_BREW                           = 322507,
    SPELL_MONK_COMBAT_CONDITIONING                      = 128595,
    SPELL_MONK_CRACKLING_JADE_LIGHTNING_CHANNEL         = 117952,
    SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK       = 117962,
    SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK_CD    = 117953,
    SPELL_MONK_ENVELOPING_MIST                          = 124682,
    SPELL_MONK_ENVELOPING_MIST_TFT_HEAL                 = 274062,
    SPELL_MONK_INVIGORATING_MISTS                       = 274586,
    SPELL_MONK_INVIGORATING_MISTS_HEAL                  = 425804,
    SPELL_MONK_MANA_TEA_CHANNEL                         = 115294,
    SPELL_MONK_MANA_TEA_PASSIVE                         = 115869,
    SPELL_MONK_MANA_TEA_STACKS                          = 115867,
    SPELL_MONK_RENEWING_MIST_CAST                       = 115151,
    SPELL_MONK_RENEWING_MIST_JUMP                       = 119607,
    SPELL_MONK_RISING_SUN_KICK                          = 107428,
    SPELL_MONK_THUNDER_FOCUS_TEA                        = 116680,
    SPELL_MONK_VIVIFY                                   = 116670,
    SPELL_MONK_BREWMASTER_BLACKOUT_KICK                 = 205523,
    SPELL_MONK_ONE_WITH_THE_WIND                        = 454484,
    SPELL_MONK_FORTIFYING_BREW                          = 115203,
    SPELL_MONK_FORTIFYING_BREW_AURA                     = 120954,
    SPELL_MONK_FORTIFYING_BREW_TALENT                   = 388917,
    SPELL_MONK_JADE_WALK                                = 450552,
    SPELL_MONK_MISTS_OF_LIFE                            = 388548,
    SPELL_MONK_MORTAL_WOUNDS                            = 115804,
    SPELL_MONK_POWER_STRIKE_PROC                        = 129914,
    SPELL_MONK_POWER_STRIKE_ENERGIZE                    = 121283,
    SPELL_MONK_PRESSURE_POINTS                          = 450432,
    SPELL_MONK_PROVOKE_SINGLE_TARGET                    = 116189,
    SPELL_MONK_PURIFYING_BREW                           = 119582,
    SPELL_MONK_PROVOKE_AOE                              = 118635,
    SPELL_MONK_NO_FEATHER_FALL                          = 79636,
    SPELL_MONK_OPEN_PALM_STRIKES_TALENT                 = 392970,
    SPELL_MONK_PEER_INTO_PEACE                          = 440008,
    SPELL_MONK_RENEWING_MIST                            = 119611,
    SPELL_MONK_ROLL_BACKWARD                            = 109131,
    SPELL_MONK_ROLL_FORWARD                             = 107427,
    SPELL_MONK_SHUFFLE                                  = 215479,
    SPELL_MONK_SHUFFLE_TALENT                           = 322120,
    SPELL_MONK_SONG_OF_CHI_JI_STUN                      = 198909,
    SPELL_MONK_SOOTHING_MIST                            = 115175,
    SPELL_MONK_SOOTHING_MIST_VISUAL                     = 117899,
    SPELL_MONK_STAGGER                                  = 115069,
    SPELL_MONK_STAGGER_DAMAGE_AURA                      = 124255,
    SPELL_MONK_INVOKE_NIUZAO                            = 132578,
    SPELL_MONK_STAGGER_HEAVY                            = 124273,
    SPELL_MONK_STAGGER_LIGHT                            = 124275,
    SPELL_MONK_STAGGER_MODERATE                         = 124274,
    SPELL_MONK_SURGING_MIST_HEAL                        = 116995,
    SPELL_MONK_ANCIENT_TEACHINGS                        = 388023,
    SPELL_MONK_ANCIENT_TEACHINGS_HEAL                   = 388024,
    SPELL_MONK_BLACKOUT_KICK                            = 100784,
    SPELL_MONK_BLACKOUT_KICK_TEACHINGS                  = 228649,
    SPELL_MONK_CHI_TORPEDO                              = 115008,
    SPELL_MONK_CHI_WARDING_HEAL                         = 1277446,
    SPELL_MONK_CRANE_STYLE                              = 446260,
    SPELL_MONK_CRANE_STYLE_AREA                         = 446264,
    SPELL_MONK_GUST_OF_MISTS_HEAL                       = 191894,
    SPELL_MONK_HEALING_ELIXIR_HEAL                      = 428439,
    SPELL_MONK_MASTERY_GUST_OF_MISTS                    = 117907,
    SPELL_MONK_MISTY_COALESCENCE                        = 1268817,
    SPELL_MONK_ROLL                                     = 109132,
    SPELL_MONK_SILENT_SANCTUARY_HEAL                    = 1266720,
    SPELL_MONK_TEACHINGS_OF_THE_MONASTERY               = 116645,
    SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_STACKS        = 202090,
    SPELL_MONK_TIGER_PALM                               = 100780,
    SPELL_MONK_WAY_OF_THE_CRANE                         = 388779,
    SPELL_MONK_WAY_OF_THE_CRANE_HEAL                    = 389325,
    SPELL_MONK_INVOKE_CHI_JI                            = 325197,
    SPELL_MONK_INVOKE_CHI_JI_AURA                       = 343818,
    SPELL_MONK_INVOKE_CHI_JI_GUST                       = 343819,
    SPELL_MONK_CELESTIAL_HARMONY                        = 343655,
    SPELL_MONK_CHI_COCOON                               = 406139,
    SPELL_MONK_LIFECYCLES                               = 197915,
    SPELL_MONK_LIFECYCLES_VIVIFY                        = 197916,
    SPELL_MONK_LIFECYCLES_ENVELOPING_MIST               = 197919,
    SPELL_MONK_RAPID_DIFFUSION                          = 388847,
    SPELL_MONK_POOL_OF_MISTS                            = 173841,
    SPELL_MONK_MISTLINE                                 = 1280297,
    SPELL_MONK_MIST_CALLER                              = 1266811,
    SPELL_MONK_MORNING_BREEZE                           = 1277302,
    SPELL_MONK_RISING_SUN_KICK_DAMAGE                   = 185099,
    SPELL_MONK_SECRET_INFUSION                          = 388491,
    SPELL_MONK_SECRET_INFUSION_HASTE                    = 388497,
    SPELL_MONK_SECRET_INFUSION_CRIT                     = 388498,
    SPELL_MONK_SECRET_INFUSION_VERSATILITY              = 388500,
    SPELL_MONK_EMPERORS_ELIXIR                          = 1268807,
    SPELL_MONK_JADEFIRE_STOMP_RELEASE                   = 1248812,
    SPELL_MONK_JADEFIRE_STOMP_DAMAGE                    = 1248815,
    SPELL_MONK_YULONS_GRACE                             = 414131,
    SPELL_MONK_YULONS_GRACE_ABSORB                      = 414143,
    SPELL_MONK_DANCE_OF_CHI_JI                          = 438439,
    SPELL_MONK_DANCE_OF_CHI_JI_BUFF                     = 438443,
    SPELL_MONK_SPINNING_CRANE_KICK                      = 101546,
    SPELL_MONK_SPINNING_CRANE_KICK_DAMAGE               = 107270,
    SPELL_MONK_DOME_OF_MIST                             = 202577,
    SPELL_MONK_DOME_OF_MIST_ABSORB                      = 205655,
    SPELL_MONK_CELESTIAL_CONDUIT                        = 443028,
    SPELL_MONK_CELESTIAL_CONDUIT_DAMAGE                 = 443038,
    SPELL_MONK_CELESTIAL_CONDUIT_HEAL                   = 443039,
    SPELL_MONK_PATH_OF_THE_FALLING_STAR                 = 1273154,
    SPELL_MONK_JADE_SANCTUARY                           = 443059,
    SPELL_MONK_JADE_SANCTUARY_LINGER                    = 448508,
    SPELL_MONK_UNITY_WITHIN                             = 443589,
    SPELL_MONK_UNITY_WITHIN_OVERRIDE                    = 443592,
    SPELL_MONK_UNITY_WITHIN_CAST                        = 443591,
    SPELL_MONK_HEART_OF_THE_JADE_SERPENT                = 443294,
    SPELL_MONK_HEART_OF_THE_JADE_SERPENT_BUFF           = 443421,
    SPELL_MONK_YULONS_AVATAR                            = 1262667,
    SPELL_MONK_FISTS_OF_FURY                            = 113656,
    SPELL_MONK_FISTS_OF_FURY_DAMAGE                     = 117418,
    SPELL_MONK_FLOWING_WISDOM                           = 1262672,
    SPELL_MONK_COURAGE_OF_THE_WHITE_TIGER               = 443087,
    SPELL_MONK_COURAGE_OF_THE_WHITE_TIGER_CLAW          = 457917,
    SPELL_MONK_COURAGE_OF_THE_WHITE_TIGER_READY         = 460127,
    SPELL_MONK_STRENGTH_OF_THE_BLACK_OX                 = 443110,
    SPELL_MONK_STRENGTH_OF_THE_BLACK_OX_BUFF            = 443112,
    SPELL_MONK_STRENGTH_OF_THE_BLACK_OX_ABSORB          = 443113,
    SPELL_MONK_STRENGTH_OF_THE_BLACK_OX_STOMP           = 443127,
    SPELL_MONK_STAMPEDE_OF_THE_ANCIENTS                 = 1262756,
    SPELL_MONK_INNER_COMPASS                            = 443571,
    SPELL_MONK_CRANE_STANCE                             = 443572,
    SPELL_MONK_TIGER_STANCE                             = 443575,
    SPELL_MONK_OX_STANCE                                = 443574,
    SPELL_MONK_SERPENT_STANCE                           = 443576,
    SPELL_MONK_CHI_JIS_SWIFTNESS                        = 443566,
    SPELL_MONK_CHI_JIS_SWIFTNESS_BUFF                   = 443569,
    SPELL_MONK_XUENS_GUIDANCE                           = 442687,
    SPELL_MONK_SPIRITFONT                               = 1260511,
    SPELL_MONK_SPIRITFONT_BUFF                          = 1260565,
    SPELL_MONK_SPIRITFONT_ACTIVE                        = 1260670,
    SPELL_MONK_SPIRITFONT_SOOTHING_MIST                 = 1260617,
    SPELL_MONK_SPIRITFONT_TFT                           = 1260680,
    SPELL_MONK_SPIRITFONT_CHI_COCOON                    = 1260681,
    SPELL_MONK_SPIRITFONT_BONUS                         = 1260677,
    SPELL_MONK_YULONS_KNOWLEDGE                         = 443625,
    SPELL_MONK_INVOKE_YULON                             = 322118,
    SPELL_MONK_SHEILUNS_GIFT                            = 399491,
};

// 399226 - Burst of Life (attached to 116849 - Life Cocoon)
class spell_monk_burst_of_life : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_BURST_OF_LIFE_HEAL })
            && ValidateSpellEffect({ { SPELL_MONK_BURST_OF_LIFE_TALENT, EFFECT_0 } });
    }

    bool Load() override
    {
        Unit* caster = GetCaster();
        return caster && caster->HasAuraEffect(SPELL_MONK_BURST_OF_LIFE_TALENT, EFFECT_0);
    }

    void AfterRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        AuraRemoveMode removeMode = GetTargetApplication()->GetRemoveMode();
        if (removeMode != AURA_REMOVE_BY_EXPIRE && (removeMode != AURA_REMOVE_BY_ENEMY_SPELL || aurEff->GetAmountAsInt()))
            return;

        Unit* caster = GetCaster();
        if (!caster)
            return;

        AuraEffect const* burstOfLife = caster->GetAuraEffect(SPELL_MONK_BURST_OF_LIFE_TALENT, EFFECT_0);
        if (!burstOfLife)
            return;

        caster->CastSpell(GetTarget(), SPELL_MONK_BURST_OF_LIFE_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .SpellValueOverrides = { { SPELLVALUE_MAX_TARGETS, burstOfLife->GetAmountAsInt() } }
        });
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_monk_burst_of_life::AfterRemove, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
    }
};

// 399230 - Burst of Life
class spell_monk_burst_of_life_heal : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        Trinity::SelectRandomInjuredTargets(targets, GetSpellValue()->MaxAffectedTargets, true, GetExplTargetUnit());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_burst_of_life_heal::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 117959 - Crackling Jade Lightning
class spell_monk_crackling_jade_lightning_knockback_proc_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK,
            SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK_CD
        });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        if (GetTarget()->HasAura(SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK_CD))
            return false;

        if (eventInfo.GetActor()->HasAura(SPELL_MONK_CRACKLING_JADE_LIGHTNING_CHANNEL, GetTarget()->GetGUID()))
            return false;

        Spell* currentChanneledSpell = GetTarget()->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        if (!currentChanneledSpell || currentChanneledSpell->GetSpellInfo()->Id != SPELL_MONK_CRACKLING_JADE_LIGHTNING_CHANNEL)
            return false;

        return true;
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        GetTarget()->CastSpell(eventInfo.GetActor(), SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK, TRIGGERED_FULL_MASK);
        GetTarget()->CastSpell(GetTarget(), SPELL_MONK_CRACKLING_JADE_LIGHTNING_KNOCKBACK_CD, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_crackling_jade_lightning_knockback_proc_aura::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_monk_crackling_jade_lightning_knockback_proc_aura::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 450553 - Jade Walk
class spell_monk_jade_walk : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_JADE_WALK });
    }

    void HandlePeriodicTick(AuraEffect const* aurEff)
    {
        Unit* target = GetTarget();
        if (!target->IsInCombat())
            target->CastSpell(target, SPELL_MONK_JADE_WALK, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = aurEff
            });
        else
            target->RemoveAurasDueToSpell(SPELL_MONK_JADE_WALK);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_jade_walk::HandlePeriodicTick, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 116849 - Life Cocoon
// Calming Coalescence 388218: "The absorb amount of Life Cocoon is increased by $s1%." (EFFECT_0, 80, a passive dummy talent).
class spell_monk_life_cocoon : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_CALMING_COALESCENCE, EFFECT_0 } });
    }

    void CalculateAbsorb(SpellEffIndex /*effIndex*/)
    {
        SpellEffectValue absorb = GetCaster()->CountPctFromMaxHealth(GetEffectValue());
        if (Player* player = GetCaster()->ToPlayer())
            AddPct(absorb, player->GetRatingBonusValue(CR_VERSATILITY_HEALING_DONE));

        SpellEffectValue const base = absorb;
        int32 calming = 0;
        if (AuraEffect const* calmingCoalescence = GetCaster()->GetAuraEffect(SPELL_MONK_CALMING_COALESCENCE, EFFECT_0))
        {
            calming = calmingCoalescence->GetAmountAsInt();
            AddPct(absorb, calming);
        }

        TC_LOG_INFO("spells.cast", "MonkMistweaver: Life Cocoon 116849 of {} absorb {} (before Calming Coalescence 388218 {}, +{}%)",
            GetCaster()->GetName(), int64(absorb), int64(base), calming);
        GetSpell()->SetSpellValue({ SPELLVALUE_BASE_POINT0, absorb });
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_monk_life_cocoon::CalculateAbsorb, EFFECT_2, SPELL_EFFECT_DUMMY);
    }
};

// 388548 - Mists of Life (attached to 116849 - Life Cocoon)
class spell_monk_mists_of_life : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_MISTS_OF_LIFE, SPELL_MONK_RENEWING_MIST, SPELL_MONK_ENVELOPING_MIST });
    }

    bool Load() override
    {
        return GetCaster()->HasAuraEffect(SPELL_MONK_MISTS_OF_LIFE, EFFECT_0);
    }

    void HandleEffectApply(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();

        CastSpellExtraArgs args;
        args.SetTriggerFlags(TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_IGNORE_CAST_TIME | TRIGGERED_DONT_REPORT_CAST_ERROR);
        args.SetTriggeringSpell(GetSpell());

        caster->CastSpell(target, SPELL_MONK_RENEWING_MIST, args);
        caster->CastSpell(target, SPELL_MONK_ENVELOPING_MIST, args);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_mists_of_life::HandleEffectApply, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 392972 - Open Palm Strikes
class spell_monk_open_palm_strikes : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_OPEN_PALM_STRIKES_TALENT, EFFECT_1} });
    }

    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*procInfo*/)
    {
        AuraEffect const* talent = GetTarget()->GetAuraEffect(SPELL_MONK_OPEN_PALM_STRIKES_TALENT, EFFECT_1);
        return talent && roll_chance(talent->GetAmount());
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_monk_open_palm_strikes::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 121817 - Power Strike
class spell_monk_power_strike_periodic : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_POWER_STRIKE_PROC });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_MONK_POWER_STRIKE_PROC, true);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_power_strike_periodic::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 129914 - Power Strike Proc
class spell_monk_power_strike_proc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_POWER_STRIKE_ENERGIZE });
    }

    void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_MONK_POWER_STRIKE_ENERGIZE, true);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_monk_power_strike_proc::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 115078 - Paralysis
class spell_monk_pressure_points : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_MONK_PRESSURE_POINTS })
            && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } })
            && spellInfo->GetEffect(EFFECT_2).IsEffect(SPELL_EFFECT_DISPEL);
    }

    bool Load() override
    {
        return !GetCaster()->HasAura(SPELL_MONK_PRESSURE_POINTS);
    }

    static void PreventDispel(SpellScript const&, WorldObject*& target)
    {
        target = nullptr;
    }

    void Register() override
    {
        OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_monk_pressure_points::PreventDispel, EFFECT_2, TARGET_UNIT_TARGET_ENEMY);
    }
};

// 115546 - Provoke
class spell_monk_provoke : public SpellScript
{
    static uint32 const BlackOxStatusEntry = 61146;

    bool Validate(SpellInfo const* spellInfo) override
    {
        if (!(spellInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK)) // ensure GetExplTargetUnit() will return something meaningful during CheckCast
            return false;
        return ValidateSpellInfo(
        {
            SPELL_MONK_PROVOKE_SINGLE_TARGET,
            SPELL_MONK_PROVOKE_AOE
        });
    }

    SpellCastResult CheckExplicitTarget()
    {
        if (GetExplTargetUnit()->GetEntry() != BlackOxStatusEntry)
        {
            SpellInfo const* singleTarget = sSpellMgr->AssertSpellInfo(SPELL_MONK_PROVOKE_SINGLE_TARGET, GetCastDifficulty());
            SpellCastResult singleTargetExplicitResult = singleTarget->CheckExplicitTarget(GetCaster(), GetExplTargetUnit());
            if (singleTargetExplicitResult != SPELL_CAST_OK)
                return singleTargetExplicitResult;
        }
        else if (GetExplTargetUnit()->GetOwnerGUID() != GetCaster()->GetGUID())
            return SPELL_FAILED_BAD_TARGETS;

        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        if (GetHitUnit()->GetEntry() != BlackOxStatusEntry)
            GetCaster()->CastSpell(GetHitUnit(), SPELL_MONK_PROVOKE_SINGLE_TARGET, true);
        else
            GetCaster()->CastSpell(GetHitUnit(), SPELL_MONK_PROVOKE_AOE, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_monk_provoke::CheckExplicitTarget);
        OnEffectHitTarget += SpellEffectFn(spell_monk_provoke::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 107428 - Rising Sun Kick
class spell_monk_rising_sun_kick : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_COMBAT_CONDITIONING, SPELL_MONK_MORTAL_WOUNDS });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_COMBAT_CONDITIONING);
    }

    void HandleOnHit(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_MONK_MORTAL_WOUNDS, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_monk_rising_sun_kick::HandleOnHit, EFFECT_0, SPELL_EFFECT_TRIGGER_SPELL);
    }
};

// 109132 - Roll
class spell_monk_roll : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_ROLL_BACKWARD, SPELL_MONK_ROLL_FORWARD, SPELL_MONK_NO_FEATHER_FALL });
    }

    SpellCastResult CheckCast()
    {
        if (GetCaster()->HasUnitState(UNIT_STATE_ROOT))
            return SPELL_FAILED_ROOTED;
        return SPELL_CAST_OK;
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        GetCaster()->CastSpell(GetCaster(), GetCaster()->HasUnitMovementFlag(MOVEMENTFLAG_BACKWARD) ? SPELL_MONK_ROLL_BACKWARD : SPELL_MONK_ROLL_FORWARD,
            TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD | TRIGGERED_IGNORE_CAST_IN_PROGRESS);
        GetCaster()->CastSpell(GetCaster(), SPELL_MONK_NO_FEATHER_FALL, true);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_monk_roll::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_monk_roll::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 107427 - Roll
// 109131 - Roll (backward)
class spell_monk_roll_aura : public AuraScript
{
    void CalcMovementAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        amount += 100.0;
    }

    void CalcImmunityAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        amount -= 100.0;
    }

    void Register() override
    {
        // Values need manual correction
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_roll_aura::CalcMovementAmount, EFFECT_0, SPELL_AURA_MOD_INCREASE_SPEED_NO_CONTROL);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_roll_aura::CalcMovementAmount, EFFECT_2, SPELL_AURA_SPEED_LIMIT_MIN_PCT);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_roll_aura::CalcImmunityAmount, EFFECT_5, SPELL_AURA_MECHANIC_IMMUNITY);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_roll_aura::CalcImmunityAmount, EFFECT_6, SPELL_AURA_MECHANIC_IMMUNITY);
    }
};

// 198898 - Song of Chi-Ji
struct at_monk_song_of_chi_ji : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnInitialize() override
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(at->GetSpellId(), DIFFICULTY_NONE);
        if (!spellInfo)
            return;

        Unit* caster = at->GetCaster();
        if (!caster)
            return;

        Position destPos = at->GetFirstCollisionPosition(spellInfo->GetMaxRange(false, caster), 0.0f);
        PathGenerator path(at);

        path.CalculatePath(destPos.GetPositionX(), destPos.GetPositionY(), destPos.GetPositionZ(), false);

        at->InitSplines(path.GetPath());
    }

    void OnUnitEnter(Unit* unit) override
    {
        if (Unit* caster = at->GetCaster())
            if (caster->IsValidAttackTarget(unit))
                caster->CastSpell(unit, SPELL_MONK_SONG_OF_CHI_JI_STUN, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }
};

// 115175 - Soothing Mist (attached to 116670 - Vivify, 124682 - Enveloping Mist, 399491 - Sheilun's Gift)
class spell_monk_soothing_mist : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_SOOTHING_MIST, SPELL_MONK_PEER_INTO_PEACE });
    }

    int32 CalcCastTime(int32 castTime) override
    {
        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        Spell* soothingMist = caster->FindCurrentSpellBySpellId(SPELL_MONK_SOOTHING_MIST);
        if (!target || !soothingMist || soothingMist->getState() != SPELL_STATE_CHANNELING)
            return castTime;

        if (caster->m_unitData->ChannelObjects.FindIndex(target->GetGUID()) < 0)
        {
            if (caster->HasAura(SPELL_MONK_PEER_INTO_PEACE))
            {
                caster->CastSpell(target, SPELL_MONK_SOOTHING_MIST, CastSpellExtraArgsInit{
                    .SpellValueOverrides = { { SPELLVALUE_DURATION, soothingMist->GetRemainingCastTime() } }
                });
            }
            else
            {
                caster->InterruptSpell(soothingMist->GetCurrentContainer(), false, false, SPELL_FAILED_DONT_REPORT);
                return castTime;
            }
        }

        return 0;
    }

    void Register() override
    {
    }
};

// 115175 - Soothing Mist
class spell_monk_soothing_mist_visual : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_SOOTHING_MIST_VISUAL });
    }

    bool Load() override
    {
        SpellInfo const* visualSpell = sSpellMgr->AssertSpellInfo(SPELL_MONK_SOOTHING_MIST_VISUAL, DIFFICULTY_NONE);

        uint32 spellXSpellVisualId;
        if (Unit* caster = GetCaster())
            spellXSpellVisualId = caster->GetCastSpellXSpellVisualId(visualSpell);
        else
            spellXSpellVisualId = visualSpell->GetSpellXSpellVisualId();

        SpellXSpellVisualEntry const* sxsv = sSpellXSpellVisualStore.LookupEntry(spellXSpellVisualId);
        if (!sxsv)
            return false;

        _spellVisualId = sxsv->SpellVisualID;
        return true;
    }

    void TriggerVisual(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        if (Unit* caster = GetCaster())
            caster->SendPlaySpellVisual(GetTarget(), _spellVisualId, SPELL_MISS_NONE, SPELL_MISS_NONE, 15.0f);
    }

    void TriggerVisualPeriodic(AuraEffect const* /*aurEff*/) const
    {
        if (Unit* caster = GetCaster())
        {
            caster->SendPlaySpellVisual(GetTarget(), _spellVisualId, SPELL_MISS_NONE, SPELL_MISS_NONE, 40.0f);
            caster->SendPlaySpellVisual(caster, _spellVisualId, SPELL_MISS_NONE, SPELL_MISS_NONE, 40.0f);
        }
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_monk_soothing_mist_visual::TriggerVisual, EFFECT_0, SPELL_AURA_PERIODIC_HEAL, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_soothing_mist_visual::TriggerVisualPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
    }

    uint32 _spellVisualId = 0;
};

// Utility for stagger scripts
Aura* FindExistingStaggerEffect(Unit* unit, Aura const* except = nullptr)
{
    for (uint32 spellId : { SPELL_MONK_STAGGER_LIGHT, SPELL_MONK_STAGGER_MODERATE, SPELL_MONK_STAGGER_HEAVY })
        if (Aura* aura = unit->GetAura(spellId))
            if (aura != except)
                return aura;

    return nullptr;
}

static constexpr SpellEffIndex AuraStaggerEffectTick = EFFECT_0;
static constexpr SpellEffIndex AuraStaggerEffectTotal = EFFECT_1;

// A removal of a Light/Moderate/Heavy Stagger aura that moves the pool on (a tier change re-adds it at once,
// Purifying Brew writes its own `Combat.damage.stagger_cleared` row) is not a loss of the pool.
thread_local int32 t_staggerPoolHandled = 0;
struct StaggerPoolHandledScope
{
    StaggerPoolHandledScope() { ++t_staggerPoolHandled; }
    ~StaggerPoolHandledScope() { --t_staggerPoolHandled; }
};

uint32 GetStaggerSpellId(Unit const* unit, SpellEffectValue amount)
{
    constexpr double StaggerHeavy = 0.6;
    constexpr double StaggerModerate = 0.3;

    double staggerPct = amount / SpellEffectValue(unit->GetMaxHealth());
    return (staggerPct >= StaggerHeavy) ? SPELL_MONK_STAGGER_HEAVY :
        (staggerPct >= StaggerModerate) ? SPELL_MONK_STAGGER_MODERATE :
        SPELL_MONK_STAGGER_LIGHT;
}

enum MonkStaggerTalentSpells
{
    SPELL_MONK_BOB_AND_WEAVE                            = 280515,
    SPELL_MONK_OX_STANCE_TALENT                         = 455068,
    SPELL_MONK_OX_STANCE_BUFF                           = 455071,
    SPELL_MONK_STAGGERING_STRIKES                       = 387625,
    SPELL_MONK_TRANQUIL_SPIRIT                          = 393357,
    SPELL_MONK_AWAKENING_SPIRIT_ABSORB                  = 1263631,
    SPELL_MONK_NIUZAOS_RESOLVE                          = 1241097,
    SPELL_MONK_NIUZAOS_RESOLVE_HEAL                     = 1241109
};

void AddNewStagger(Unit* unit, uint32 staggerSpellId, SpellEffectValue staggerAmount)
{
    CastSpellExtraArgs args(SPELLVALUE_BASE_POINT1, staggerAmount);
    // Bob and Weave 280515: the pool drains over EFFECT_0 tenths of a second more
    if (AuraEffect const* bobAndWeave = unit->GetAuraEffect(SPELL_MONK_BOB_AND_WEAVE, EFFECT_0))
        args.AddSpellMod(SPELLVALUE_DURATION, sSpellMgr->AssertSpellInfo(staggerSpellId, DIFFICULTY_NONE)->GetDuration() + bobAndWeave->GetAmountAsInt() * 100);
    // We only set the total stagger amount. The amount per tick will be set by the stagger spell script
    unit->CastSpell(unit, staggerSpellId, args.SetTriggerFlags(TRIGGERED_FULL_MASK));
}

// Puts more damage into the unit's stagger pool: refreshes the Light/Moderate/Heavy aura or picks another one for the new total.
void AddAndRefreshStagger(Unit* target, float amount)
{
    Aura* auraStagger = FindExistingStaggerEffect(target);
    if (!auraStagger)
    {
        AddNewStagger(target, GetStaggerSpellId(target, amount), amount);
        return;
    }

    AuraEffect* effStaggerRemaining = auraStagger->GetEffect(AuraStaggerEffectTotal);
    if (!effStaggerRemaining)
        return;

    SpellEffectValue newAmount = effStaggerRemaining->GetAmount() + amount;
    uint32 spellId = GetStaggerSpellId(target, newAmount);
    if (spellId == effStaggerRemaining->GetSpellInfo()->Id)
    {
        auraStagger->RefreshDuration();
        effStaggerRemaining->ChangeAmount(newAmount, false, true /* reapply */);
    }
    else
    {
        // amount changed the stagger type so we need to change the stagger amount (e.g. from medium to light)
        StaggerPoolHandledScope handled;
        target->RemoveAura(auraStagger);
        AddNewStagger(target, spellId, newAmount);
    }
}

// Sets the remaining stagger to newTotal and picks the Light/Moderate/Heavy aura for it.
// The drain keeps running across a tier change: the new aura gets the old one's remaining duration and
// the damage per tick (tickAmount when given, else the damage aura's current amount).
void SetStaggerPool(Unit* unit, Aura* stagger, SpellEffectValue newTotal, Optional<SpellEffectValue> tickAmount)
{
    AuraEffect* totalEffect = stagger->GetEffect(AuraStaggerEffectTotal);
    if (!totalEffect)
        return;

    if (newTotal <= 0.0)
    {
        StaggerPoolHandledScope handled;
        unit->RemoveAura(stagger);
        return;
    }

    SpellEffectValue tick = 0.0;
    if (tickAmount)
        tick = *tickAmount;
    else if (AuraEffect const* damageEffect = unit->GetAuraEffect(SPELL_MONK_STAGGER_DAMAGE_AURA, AuraStaggerEffectTick))
        tick = damageEffect->GetAmount();

    uint32 const spellId = GetStaggerSpellId(unit, newTotal);
    if (spellId == stagger->GetId())
        totalEffect->ChangeAmount(newTotal);
    else
    {
        int32 const duration = stagger->GetDuration();
        AddNewStagger(unit, spellId, newTotal);
        Aura* replacement = unit->GetAura(spellId);
        if (!replacement)
        {
            totalEffect->ChangeAmount(newTotal);
            return;
        }

        // the damage aura stays: spell_monk_stagger_debuff_aura only removes it with the last stagger aura
        unit->RemoveAura(stagger);
        stagger = replacement;
        stagger->SetDuration(duration);
    }

    if (AuraEffect* tickEffect = stagger->GetEffect(AuraStaggerEffectTick))
        tickEffect->ChangeAmount(tick);

    if (AuraEffect* damageEffect = unit->GetAuraEffect(SPELL_MONK_STAGGER_DAMAGE_AURA, AuraStaggerEffectTick))
        damageEffect->ChangeAmount(tick);
}

// Clears part of the pool; the remaining drain shrinks by the same share
void ClearStagger(Unit* monk, SpellEffectValue amount, uint32 bySpellId)
{
    Aura* stagger = FindExistingStaggerEffect(monk);
    AuraEffect const* totalEffect = stagger ? stagger->GetEffect(AuraStaggerEffectTotal) : nullptr;
    if (!totalEffect || totalEffect->GetAmount() <= 0.0 || amount <= 0.0)
        return;
    SpellEffectValue const total = totalEffect->GetAmount();
    SpellEffectValue const left = std::max<SpellEffectValue>(total - amount, 0.0);
    SpellEffectValue tick = 0.0;
    if (AuraEffect const* damageEffect = monk->GetAuraEffect(SPELL_MONK_STAGGER_DAMAGE_AURA, AuraStaggerEffectTick))
        tick = damageEffect->GetAmount();
    SetStaggerPool(monk, stagger, left, tick * left / total);
    BotAI::NoteStaggerCleared(monk, bySpellId, total - left, total, left);
    TC_LOG_DEBUG("spells.monk", "Stagger of {}: spell {} clears {:.0f} of {:.0f}", monk->GetName(), bySpellId, total - left, total);
}

// Tranquil Spirit 393357: each Healing Sphere taken and each Expel Harm clears EFFECT_0 percent of the pool
void TriggerTranquilSpirit(Unit* monk)
{
    AuraEffect const* tranquil = monk->GetAuraEffect(SPELL_MONK_TRANQUIL_SPIRIT, EFFECT_0);
    Aura const* stagger = tranquil ? FindExistingStaggerEffect(monk) : nullptr;
    if (AuraEffect const* total = stagger ? stagger->GetEffect(AuraStaggerEffectTotal) : nullptr)
        ClearStagger(monk, CalculatePct(total->GetAmount(), tranquil->GetAmount()), SPELL_MONK_TRANQUIL_SPIRIT);
}

// 387625 - Staggering Strikes: each enemy a Blackout Kick strikes clears EFFECT_1 percent of attack power from the pool, up to
// EFFECT_2 percent more by missing health
class spell_monk_staggering_strikes : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_MONK_BREWMASTER_BLACKOUT_KICK;
    }

    void HandleProc(ProcEventInfo& /*eventInfo*/)
    {
        Unit* monk = GetTarget();
        AuraEffect const* share = GetEffect(EFFECT_1);
        AuraEffect const* byHealth = GetEffect(EFFECT_2);
        if (share && byHealth)
            ClearStagger(monk, StaggerRules::StaggeringStrikes(monk->GetTotalAttackPowerValue(BASE_ATTACK), share->GetAmount(), byHealth->GetAmount(),
                1.0 - monk->GetHealthPct() / 100.0), GetId());
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_staggering_strikes::CheckProc);
        OnProc += AuraProcFn(spell_monk_staggering_strikes::HandleProc);
    }
};

// 1262628 - Awakening Spirit: Purifying Brew casts 1263631
class spell_monk_awakening_spirit : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_MONK_PURIFYING_BREW;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_awakening_spirit::CheckProc);
    }
};

// 1263631 - Awakening Spirit: absorbs EFFECT_1 percent of each Stagger tick and of each spell's hit, never of a weapon swing (the
// tooltip names Stagger only, the logged Brewmasters' absorbs hold both)
class spell_monk_awakening_spirit_absorb : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void CalcAmount(AuraEffect const* aurEff, SpellEffectValue& amount, bool& canBeRecalculated)
    {
        canBeRecalculated = false;
        Unit* monk = GetUnitOwner();
        amount = monk->GetTotalAttackPowerValue(BASE_ATTACK) * aurEff->GetSpellEffectInfo().BonusCoefficientFromAP;
        if (Player const* player = monk->ToPlayer())
            AddPct(amount, player->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_DONE) + player->GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY));
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        AuraEffect const* share = GetEffect(EFFECT_1);
        absorbAmount = dmgInfo.GetSpellInfo() && share ? std::min(absorbAmount, uint32(CalculatePct(dmgInfo.GetDamage(), share->GetAmount()))) : 0;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_awakening_spirit_absorb::CalcAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_monk_awakening_spirit_absorb::Absorb, EFFECT_0);
    }
};

// 1241109 - Niuzao's Resolve: every Healing Sphere heals over the aura's duration on its own time; the ticks of all of them fall
// together, each up to 1241097 EFFECT_0 percent higher by missing health
class spell_monk_niuzaos_resolve : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 }, { SPELL_MONK_NIUZAOS_RESOLVE, EFFECT_0 } });
    }

public:
    void AddSphere()
    {
        _spheres.Add(GetSpellInfo()->GetDuration() / std::max<int32>(GetSpellInfo()->GetEffect(EFFECT_0).ApplyAuraPeriod, 1));
        SetDuration(GetMaxDuration());
        SetStackAmount(uint8(_spheres.Count()));
    }

private:
    void CalcHeal(AuraEffect const* aurEff, Unit const* victim, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        // the stack count already multiplies the amount
        if (AuraEffect const* resolve = victim->GetAuraEffect(SPELL_MONK_NIUZAOS_RESOLVE, EFFECT_0))
            pctMod *= 1.0f + float(resolve->GetAmount()) / 100.0f * (100.0f - victim->GetHealthPct()) / 100.0f;
        TC_LOG_DEBUG("spells.monk", "Niuzao's Resolve 1241109: {} heals {:.0f} of {} sphere(s), health {:.1f}%", victim->GetName(), aurEff->GetAmount(), _spheres.Count(), victim->GetHealthPct());
    }

    void HandleTick(AuraEffect const* /*aurEff*/)
    {
        GetTarget()->m_Events.AddEventAtOffset([monk = GetTarget()]
        {
            if (Aura* aura = monk->GetAura(SPELL_MONK_NIUZAOS_RESOLVE_HEAL))
                if (spell_monk_niuzaos_resolve* script = aura->GetScript<spell_monk_niuzaos_resolve>())
                    script->EndTick();
        }, 1ms);
    }

    void EndTick()
    {
        _spheres.Tick();
        if (!_spheres.Count())
            Remove();
        else
            SetStackAmount(uint8(_spheres.Count()));
    }

    void Register() override
    {
        DoEffectCalcDamageAndHealing += AuraEffectCalcHealingFn(spell_monk_niuzaos_resolve::CalcHeal, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_niuzaos_resolve::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
    }

    BrewmasterHealRules::SphereTicks _spheres;
};

void AddNiuzaosResolve(Unit* monk)
{
    Aura* aura = monk->GetAura(SPELL_MONK_NIUZAOS_RESOLVE_HEAL);
    if (!aura)
    {
        monk->CastSpell(monk, SPELL_MONK_NIUZAOS_RESOLVE_HEAL, TRIGGERED_FULL_MASK);
        aura = monk->GetAura(SPELL_MONK_NIUZAOS_RESOLVE_HEAL);
    }
    if (spell_monk_niuzaos_resolve* script = aura ? aura->GetScript<spell_monk_niuzaos_resolve>() : nullptr)
        script->AddSphere();
}

// 115069 - Stagger
class spell_monk_stagger : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_STAGGER_LIGHT, SPELL_MONK_STAGGER_MODERATE, SPELL_MONK_STAGGER_HEAVY });
    }

    void AbsorbPhysical(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& /*absorbAmount*/)
    {
        Absorb(dmgInfo);
    }

    void AbsorbMagic(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& /*absorbAmount*/)
    {
        // A hit of a mixed school reaches both absorb effects; AbsorbPhysical takes it
        if (dmgInfo.GetSchoolMask() & SPELL_SCHOOL_MASK_NORMAL)
        {
            PreventDefaultAction();
            return;
        }

        Absorb(dmgInfo);
    }

    void Absorb(DamageInfo& dmgInfo)
    {
        // Prevent default action (which would remove the aura)
        PreventDefaultAction();

        // make sure damage doesn't come from stagger damage spell SPELL_MONK_STAGGER_DAMAGE_AURA
        if (SpellInfo const* dmgSpellInfo = dmgInfo.GetSpellInfo())
            if (dmgSpellInfo->Id == SPELL_MONK_STAGGER_DAMAGE_AURA)
                return;

        AuraEffect const* effect = GetEffect(AuraStaggerEffectTick);
        AuraEffect const* unarmored = GetEffect(EFFECT_4);
        if (!effect || !unarmored)
            return;

        Unit* target = GetTarget();
        Unit const* hitBy = dmgInfo.GetAttacker();

        // Shuffle 215479 and High Tolerance 196737 raise EFFECT_0 through their spell modifiers (High Tolerance's own
        // EFFECT_0 is the tooltip's number)
        StaggerRules::Hit hit;
        hit.Agility = target->GetStat(STAT_AGILITY);
        hit.RatingPct = effect->GetAmount();
        hit.ArmorConstant = Unit::GetArmorConstantOf(hitBy, hitBy ? hitBy->GetLevelForTarget(target) : target->GetLevel());
        hit.ZenState = target->HasAura(SPELL_MONK_ZEN_STATE);
        hit.MissingHealth = 1.0 - target->GetHealthPct() / 100.0;
        hit.ReducedByArmor = Unit::IsDamageReducedByArmor(dmgInfo.GetSchoolMask(), dmgInfo.GetSpellInfo());
        hit.UnarmoredPct = unarmored->GetAmount();
        // Ox Stance 455071: a hit above 455068 EFFECT_0 percent of current health spends a charge
        if (Aura* oxStance = target->GetAura(SPELL_MONK_OX_STANCE_BUFF))
            if (dmgInfo.GetDamage() > CalculatePct(SpellEffectValue(target->GetHealth()), sSpellMgr->AssertSpellInfo(SPELL_MONK_OX_STANCE_TALENT, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValue(target)))
            {
                hit.OxStance = true;
                oxStance->ModStackAmount(-1);
            }
        double const share = StaggerRules::Share(hit);

        float absorbAmount = float(dmgInfo.GetDamage() * share);
        TC_LOG_TRACE("spells.monk", "Stagger 115069: {} agility {} effect 0 {} (Shuffle {}) armor constant {} missing health {:.3f} reduced by armor {} -> staggers {:.1f}% of {} damage",
            target->GetName(), hit.Agility, hit.RatingPct, target->HasAura(SPELL_MONK_SHUFFLE), hit.ArmorConstant, hit.MissingHealth, hit.ReducedByArmor, share * 100.0, dmgInfo.GetDamage());
        if (absorbAmount > 0)
        {
            dmgInfo.AbsorbDamage(absorbAmount);
            // The share moved into the pool is not in a SpellAbsorbLog (the aura's own absorb is prevented)
            BotAI::NoteAbsorbPart(GetTarget(), SPELL_MONK_STAGGER, uint32(absorbAmount));

            // Mantra of Purity 451253: the next $w1 damage staggered is prevented instead of entering the pool
            if (AuraEffect* mantra = target->GetAuraEffect(SPELL_MONK_MANTRA_OF_PURITY_ABSORB, EFFECT_0))
            {
                float const prevented = std::min<float>(absorbAmount, float(mantra->GetAmount()));
                absorbAmount -= prevented;
                // the prevented share is staggered (NoteAbsorbPart above) but never enters the pool
                if (prevented > 0.0f)
                {
                    Aura const* pool = FindExistingStaggerEffect(target);
                    AuraEffect const* poolTotal = pool ? pool->GetEffect(AuraStaggerEffectTotal) : nullptr;
                    SpellEffectValue const poolNow = poolTotal ? poolTotal->GetAmount() : 0.0;
                    BotAI::NoteStaggerCleared(target, SPELL_MONK_MANTRA_OF_PURITY_ABSORB, prevented, poolNow, poolNow);
                }
                if (mantra->GetAmount() - prevented <= 0.0)
                    mantra->GetBase()->Remove();
                else
                    mantra->ChangeAmount(mantra->GetAmount() - prevented);
            }

            // Cast stagger and make it tick on each tick
            if (absorbAmount > 0)
            {
                AddAndRefreshStagger(target, absorbAmount);
                if (Aura const* stagger = FindExistingStaggerEffect(target))
                    if (AuraEffect const* pool = stagger->GetEffect(AuraStaggerEffectTotal); pool && _pool.IsElevated(getMSTime(), pool->GetAmount()))
                        target->CastSpell(target, SPELL_MONK_ELEVATED_STAGGER, TRIGGERED_FULL_MASK);
            }
        }
    }

    void Register() override
    {
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_monk_stagger::AbsorbPhysical, EFFECT_1);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_monk_stagger::AbsorbMagic, EFFECT_2);
    }

public:
    StaggerRules::PoolHistory _pool;   // spell_monk_stagger_damage_aura writes its ticks
};

// 124255 - Stagger - SPELL_MONK_STAGGER_DAMAGE_AURA
class spell_monk_stagger_damage_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_STAGGER_LIGHT, SPELL_MONK_STAGGER_MODERATE, SPELL_MONK_STAGGER_HEAVY })
            && ValidateSpellEffect({ { SPELL_MONK_INVOKE_NIUZAO, EFFECT_1 } });
    }

    void OnPeriodicDamage(AuraEffect const* aurEff)
    {
        // Update our light/medium/heavy stagger with the correct stagger amount left
        Unit* target = GetTarget();
        if (Aura* auraStagger = FindExistingStaggerEffect(target))
        {
            if (AuraEffect* totalEffect = auraStagger->GetEffect(AuraStaggerEffectTotal))
            {
                SpellEffectValue total = totalEffect->GetAmount();
                if (Aura const* passive = target->GetAura(SPELL_MONK_STAGGER))
                    if (spell_monk_stagger* script = passive->GetScript<spell_monk_stagger>())
                        script->_pool.NoteTick(getMSTime(), total);
                // HandlePeriodicDamageAurasTick deals GetAmountAsInt (truncated), so the pool drops by that
                SpellEffectValue tickDamage = SpellEffectValue(aurEff->GetAmountAsInt());
                SpellEffectValue newTotal = total - tickDamage;

                // Invoke Niuzao's share of the tick (CalculateDamage below) leaves the pool without damaging the monk
                if (AuraEffect const* niuzao = target->GetAuraEffect(SPELL_MONK_INVOKE_NIUZAO, EFFECT_1, target->GetGUID()))
                    if (SpellEffectValue const share = CalculatePct(std::min(tickDamage, std::max<SpellEffectValue>(total, 0.0)), std::min<SpellEffectValue>(100.0, niuzao->GetAmount())); share > 0.0)
                        BotAI::NoteStaggerCleared(target, SPELL_MONK_INVOKE_NIUZAO, share, total, std::max<SpellEffectValue>(newTotal, 0.0));

                // the last tick empties the pool, the stagger aura expires with it
                if (newTotal <= 0.0)
                {
                    totalEffect->ChangeAmount(0.0);
                    return;
                }

                // a shrinking pool moves Heavy -> Moderate -> Light
                SetStaggerPool(target, auraStagger, newTotal, {});
            }
        }
    }

    // Invoke Niuzao, the Black Ox 132578: "While active, $s2% of damage delayed by Stagger is instead Staggered by Niuzao": each
    // tick drains the pool in full, the monk takes EFFECT_1 percent less of it (the reference log's Stagger ticks carry 40%
    // mitigation for the 25 s of the monk's 132578 aura and none outside it).
    void CalculateDamage(AuraEffect const* /*aurEff*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (AuraEffect const* niuzao = victim->GetAuraEffect(SPELL_MONK_INVOKE_NIUZAO, EFFECT_1, victim->GetGUID()))
            AddPct(pctMod, -std::min<float>(100.0f, float(niuzao->GetAmount())));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_stagger_damage_aura::OnPeriodicDamage, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
        DoEffectCalcDamageAndHealing += AuraEffectCalcDamageFn(spell_monk_stagger_damage_aura::CalculateDamage, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

enum MonkShadoPanSpells
{
    SPELL_MONK_FLURRY_CHARGE                            = 451021,
    SPELL_MONK_FLURRY_STRIKE                            = 450617,
    SPELL_MONK_ONE_VERSUS_MANY                          = 450988,
    SPELL_MONK_SHADO_OVER_THE_BATTLEFIELD               = 1262612,
    SPELL_MONK_SHADO_OVER_THE_BATTLEFIELD_DAMAGE        = 451250,
    SPELL_MONK_STAND_READY                              = 1262603,
    SPELL_MONK_STAND_READY_BUFF                         = 1237196,
    SPELL_MONK_WISDOM_OF_THE_WALL                       = 1272821
};

// 132578 - Invoke Niuzao, the Black Ox
// The aura's EFFECT_2 is a physical absorb of no amount: the first hit the monk takes would use it up and remove the aura (and
// with it the Stagger share above) at once. It absorbs nothing and holds for the aura's 25 s.
class spell_monk_invoke_niuzao_aura : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        amount = -1;
    }

    void HandleAbsorb(AuraEffect* /*aurEff*/, DamageInfo& /*dmgInfo*/, uint32& absorbAmount)
    {
        absorbAmount = 0;
    }

    void HandleStandReady(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* monk = GetTarget();
        if (monk->HasAura(SPELL_MONK_STAND_READY))
            monk->CastSpell(monk, SPELL_MONK_STAND_READY_BUFF, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_monk_invoke_niuzao_aura::HandleStandReady, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_invoke_niuzao_aura::CalculateAmount, EFFECT_2, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_monk_invoke_niuzao_aura::HandleAbsorb, EFFECT_2);
    }
};

// 124273, 124274, 124275 - Light/Moderate/Heavy Stagger - SPELL_MONK_STAGGER_LIGHT / SPELL_MONK_STAGGER_MODERATE / SPELL_MONK_STAGGER_HEAVY
class spell_monk_stagger_debuff_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_STAGGER_DAMAGE_AURA })
            && ValidateSpellEffect({ { SPELL_MONK_STAGGER_DAMAGE_AURA, EFFECT_0 } });
    }

    bool Load() override
    {
        _period = float(sSpellMgr->AssertSpellInfo(SPELL_MONK_STAGGER_DAMAGE_AURA, GetCastDifficulty())->GetEffect(EFFECT_0).ApplyAuraPeriod);
        return true;
    }

    void OnReapply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        // Calculate damage per tick
        SpellEffectValue total = aurEff->GetAmount();
        SpellEffectValue perTick = total * _period / float(GetDuration()); // should be same as GetMaxDuration() TODO: verify

        // Set amount on effect for tooltip
        AuraEffect* effInfo = GetAura()->GetEffect(AuraStaggerEffectTick);
        if (effInfo)
            effInfo->ChangeAmount(perTick);

        // Set amount on damage aura (or cast it if needed)
        CastOrChangeTickDamage(perTick);

        UpdateTrainingOfNiuzao(GetTarget(), GetId());
    }

    // Training of Niuzao 383714 is a dummy aura talent: 383733 gives EFFECT_0 points of mastery per Stagger level
    // (Light 1, Moderate 2, Heavy 3), as SimulationCraft's training_of_niuzao_buff_t.
    static void UpdateTrainingOfNiuzao(Unit* monk, uint32 staggerSpellId)
    {
        AuraEffect const* talent = monk->GetAuraEffect(SPELL_MONK_TRAINING_OF_NIUZAO, EFFECT_0);
        if (!talent)
            return;
        int32 const level = staggerSpellId == SPELL_MONK_STAGGER_HEAVY ? 3 : staggerSpellId == SPELL_MONK_STAGGER_MODERATE ? 2 : 1;
        int32 const mastery = level * talent->GetAmountAsInt();
        if (AuraEffect const* buff = monk->GetAuraEffect(SPELL_MONK_TRAINING_OF_NIUZAO_BUFF, EFFECT_0))
        {
            if (buff->GetAmountAsInt() == mastery)
                return;
            monk->RemoveAurasDueToSpell(SPELL_MONK_TRAINING_OF_NIUZAO_BUFF);
        }
        monk->CastSpell(monk, SPELL_MONK_TRAINING_OF_NIUZAO_BUFF, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, mastery));
        TC_LOG_DEBUG("spells.monk", "Training of Niuzao 383733: {} stagger level {} -> mastery +{}", monk->GetName(), level, mastery);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes mode)
    {
        if (mode != AURA_EFFECT_HANDLE_REAL)
            return;

        // A tier change applies the new stagger aura before it removes this one: the drain goes on
        if (FindExistingStaggerEffect(GetTarget(), GetAura()))
            return;

        // The pool this aura still held is lost with it (it ran out its duration, was dispelled, or the monk died)
        if (!t_staggerPoolHandled)
            if (AuraEffect const* totalEffect = GetAura()->GetEffect(AuraStaggerEffectTotal))
                if (totalEffect->GetAmount() > 0.0)
                    BotAI::NoteStaggerCleared(GetTarget(), 0, totalEffect->GetAmount(), totalEffect->GetAmount(), 0.0);

        // Remove damage aura
        GetTarget()->RemoveAura(SPELL_MONK_STAGGER_DAMAGE_AURA);
        GetTarget()->RemoveAurasDueToSpell(SPELL_MONK_TRAINING_OF_NIUZAO_BUFF);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectRemoveFn(spell_monk_stagger_debuff_aura::OnReapply, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        AfterEffectRemove += AuraEffectRemoveFn(spell_monk_stagger_debuff_aura::OnRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

private:
    float _period = 0.0f;

    void CastOrChangeTickDamage(SpellEffectValue tickDamage)
    {
        Unit* unit = GetTarget();
        Aura* auraDamage = unit->GetAura(SPELL_MONK_STAGGER_DAMAGE_AURA);
        if (!auraDamage)
        {
            unit->CastSpell(unit, SPELL_MONK_STAGGER_DAMAGE_AURA, true);
            auraDamage = unit->GetAura(SPELL_MONK_STAGGER_DAMAGE_AURA);
        }

        if (auraDamage)
            if (AuraEffect* eff = auraDamage->GetEffect(AuraStaggerEffectTick))
                eff->ChangeAmount(tickDamage);
    }
};

// Master of Harmony and Brewmaster talent state that lives between casts, per monk: Quick Sip's Shuffle seconds, the
// damage the last Purifying Brew cleared (Elixir of Determination), the damage toward the next Healing Sphere (Gift
// of the Ox) and the spheres that lie.
struct BrewmasterTalentState
{
    SpellEffectValue QuickSipShuffleMs = 0.0;
    SpellEffectValue LastPurified = 0.0;                        // what the last Purifying Brew cleared
    SpellEffectValue GiftOfTheOxDamage = 0.0;
    std::vector<ObjectGuid> Spheres;                            // Healing Spheres that lie, the oldest first
    bool NextSphereLeft = false;
    SpellEffectValue ExpelHarmHealed = 0.0;                     // what the running Expel Harm's spheres healed
};

// The monks of one map share its update thread; the lock covers the container, which every map's thread grows.
BrewmasterTalentState& GetBrewmasterTalentState(ObjectGuid const& monk)
{
    static std::mutex lock;
    static std::unordered_map<ObjectGuid, BrewmasterTalentState> states;
    std::scoped_lock guard(lock);
    return states[monk];
}

BrewmasterTalentState& GetBrewmasterTalentState(Unit const* monk)
{
    return GetBrewmasterTalentState(monk->GetGUID());
}

// A residual periodic (Aspect of Harmony 450763, Coalescence 1292919, Purified Spirit 450820): the amount plus what the
// target's running copy has left is spread over the spell's ticks. The three carry SPELL_ATTR3_IGNORE_CASTER_MODIFIERS,
// so the per-tick base points are the damage. A spell with SPELL_ATTR10_ROLLING_PERIODIC gets the running copy's
// remainder from the aura itself (AuraEffect::CalculateAmount), so only the new amount is passed for it.
void ApplyResidualPeriodic(Unit* caster, Unit* target, uint32 spellId, SpellEffectValue amount)
{
    if (!target || amount <= 0.0)
        return;
    SpellInfo const* info = sSpellMgr->AssertSpellInfo(spellId, DIFFICULTY_NONE);
    int32 const period = info->GetEffect(EFFECT_0).ApplyAuraPeriod;
    int32 ticks = period > 0 ? std::max<int32>(1, info->GetMaxDuration() / period) : 1;
    SpellEffectValue remaining = 0.0;
    if (!info->HasAttribute(SPELL_ATTR10_ROLLING_PERIODIC))
        if (AuraEffect const* running = target->GetAuraEffect(spellId, EFFECT_0, caster->GetGUID()))
        {
            remaining = running->GetAmount() * running->GetRemainingTicks();
            // a refresh keeps the running tick and runs the whole duration from it
            ++ticks;
        }
    int32 const perTick = int32((amount + remaining) / ticks);
    if (perTick <= 0)
        return;
    // The custom argument names the one target: Purified Spirit 450820 is an area aura round the caster (TARGET_DEST_CASTER,
    // TARGET_UNIT_DEST_AREA_ENEMY, 40 yd), which spell_monk_residual_single_target narrows to it.
    caster->CastSpell(target, spellId, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, perTick)
        .SetCustomArg(target->GetGUID()));
}

// Aspect of Harmony 450508: the vitality pool is the talent's EFFECT_4 amount (the 450521/450711 tooltips show $450508w5).
// While 450711 is up the pool is being drawn; otherwise it fills and 450521 shows it.
SpellEffectValue GetVitality(Unit const* monk)
{
    AuraEffect const* pool = monk->GetAuraEffect(SPELL_MONK_ASPECT_OF_HARMONY, EFFECT_4);
    return pool ? pool->GetAmount() : 0.0;
}

void SetVitality(Unit* monk, SpellEffectValue value)
{
    AuraEffect* pool = monk->GetAuraEffect(SPELL_MONK_ASPECT_OF_HARMONY, EFFECT_4);
    if (!pool)
        return;
    value = std::clamp<SpellEffectValue>(value, 0.0, SpellEffectValue(monk->GetMaxHealth()));
    pool->ChangeAmount(value);
    bool const drawing = monk->HasAura(SPELL_MONK_ASPECT_OF_HARMONY_SPENDER);
    if (!drawing && value > 0.0 && !monk->HasAura(SPELL_MONK_ASPECT_OF_HARMONY_ACCUMULATOR))
        monk->CastSpell(monk, SPELL_MONK_ASPECT_OF_HARMONY_ACCUMULATOR, TRIGGERED_FULL_MASK);
    else if ((drawing || value <= 0.0) && monk->HasAura(SPELL_MONK_ASPECT_OF_HARMONY_ACCUMULATOR))
        monk->RemoveAurasDueToSpell(SPELL_MONK_ASPECT_OF_HARMONY_ACCUMULATOR);
}

// Purified Spirit 450867: what is left of the drawn pool when Aspect of Harmony ends is expelled as 450820 over its
// duration, split among the enemies in combat within the spell's radius.
void ExpelPurifiedSpirit(Unit* monk)
{
    SpellEffectValue const left = GetVitality(monk);
    SetVitality(monk, 0.0);
    if (left <= 0.0 || !monk->HasAura(SPELL_MONK_PURIFIED_SPIRIT))
        return;
    SpellInfo const* info = sSpellMgr->AssertSpellInfo(SPELL_MONK_PURIFIED_SPIRIT_DAMAGE, DIFFICULTY_NONE);
    float const radius = info->GetEffect(EFFECT_0).CalcRadius(monk, SpellTargetIndex::TargetB).Max;
    std::list<Unit*> enemies;
    Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(monk, monk, radius);
    Trinity::UnitListSearcher searcher(monk, enemies, check);
    Cell::VisitAllObjects(monk, searcher, radius);
    enemies.remove_if([monk](Unit* enemy) { return !enemy->IsInCombat() || !monk->IsValidAttackTarget(enemy); });
    if (enemies.empty())
        return;
    SpellEffectValue const each = left / enemies.size();
    for (Unit* enemy : enemies)
        ApplyResidualPeriodic(monk, enemy, SPELL_MONK_PURIFIED_SPIRIT_DAMAGE, each);
    TC_LOG_DEBUG("spells.monk", "Purified Spirit 450820: {} expels {:.0f} vitality on {} enemies", monk->GetName(), left, enemies.size());
}

// Celestial Brew 322507 / Celestial Infusion 1241059 start drawing on the pool for 450711's duration (Purified Spirit
// first expels a pool still being drawn).
void StartAspectOfHarmonySpender(Unit* monk)
{
    if (!monk->HasAura(SPELL_MONK_ASPECT_OF_HARMONY))
        return;
    // a draw still running ends first: its removal expels what it has left, and the pool stays empty
    if (monk->HasAura(SPELL_MONK_ASPECT_OF_HARMONY_SPENDER))
        monk->RemoveAurasDueToSpell(SPELL_MONK_ASPECT_OF_HARMONY_SPENDER);
    SpellEffectValue const pool = GetVitality(monk);
    if (pool <= 0.0)
        return;
    monk->CastSpell(monk, SPELL_MONK_ASPECT_OF_HARMONY_SPENDER, TRIGGERED_FULL_MASK);
    SetVitality(monk, pool);
    TC_LOG_DEBUG("spells.monk", "Aspect of Harmony 450711: {} draws on {:.0f} vitality", monk->GetName(), pool);
}

// Potential Energy 1270990: a stacking buff (6 at most); Harmonic Surge 1270958 EFFECT_4 charges per Celestial Brew or
// Infusion, Potential Energy 1271048 one per Keg Smash.
void GrantPotentialEnergy(Unit* monk, int32 charges)
{
    if (charges <= 0)
        return;
    if (Aura* buff = monk->GetAura(SPELL_MONK_POTENTIAL_ENERGY_BUFF))
    {
        buff->ModStackAmount(charges);
        buff->RefreshDuration();
    }
    else
        monk->CastSpell(monk, SPELL_MONK_POTENTIAL_ENERGY_BUFF, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_AURA_STACK, charges));
}

// Tiger Palm (or Vivify) spends every Potential Energy charge on one Harmonic Surge: 1271011 at the target and the enemies
// around it, 1271045 on up to five allies; both scale by the charge count (spell_monk_harmonic_surge_damage/_heal).
void TriggerHarmonicSurge(Unit* monk, Unit* target, Spell const* triggering)
{
    Aura* buff = monk->GetAura(SPELL_MONK_POTENTIAL_ENERGY_BUFF);
    if (!buff || !target)
        return;
    int32 const charges = buff->GetStackAmount();
    buff->Remove();
    monk->CastSpell(target, SPELL_MONK_HARMONIC_SURGE_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(triggering).SetCustomArg(charges));
    monk->CastSpell(monk, SPELL_MONK_HARMONIC_SURGE_HEAL, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(triggering).SetCustomArg(charges));
    TC_LOG_DEBUG("spells.monk", "Harmonic Surge 1271011: {} spends {} Potential Energy on {}", monk->GetName(), charges, target->GetName());
}

// Quick Sip 388505: every EFFECT_1 seconds of Shuffle gained purifies EFFECT_0 percent of the Stagger pool, as
// SimulationCraft's shuffle_t::trigger.
void TriggerQuickSip(Unit* monk, int32 grantedMs)
{
    AuraEffect const* quickSip = monk->GetAuraEffect(SPELL_MONK_QUICK_SIP, EFFECT_0);
    if (!quickSip || grantedMs <= 0)
        return;
    SpellEffectValue const thresholdMs = sSpellMgr->AssertSpellInfo(SPELL_MONK_QUICK_SIP, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValue(monk) * 1000.0;
    if (thresholdMs <= 0.0)
        return;
    BrewmasterTalentState& state = GetBrewmasterTalentState(monk);
    state.QuickSipShuffleMs += grantedMs;
    int32 const count = int32(state.QuickSipShuffleMs / thresholdMs);
    if (count <= 0)
        return;
    state.QuickSipShuffleMs -= count * thresholdMs;
    Aura* stagger = FindExistingStaggerEffect(monk);
    if (!stagger)
        return;
    AuraEffect const* totalEffect = stagger->GetEffect(AuraStaggerEffectTotal);
    if (!totalEffect || totalEffect->GetAmount() <= 0.0)
        return;
    SpellEffectValue const total = totalEffect->GetAmount();
    SpellEffectValue const pct = std::min<SpellEffectValue>(100.0, quickSip->GetAmount() * count);
    SpellEffectValue const newTotal = total - CalculatePct(total, pct);
    SpellEffectValue tick = 0.0;
    if (AuraEffect const* damageEffect = monk->GetAuraEffect(SPELL_MONK_STAGGER_DAMAGE_AURA, AuraStaggerEffectTick))
        tick = damageEffect->GetAmount();
    SetStaggerPool(monk, stagger, newTotal, tick * newTotal / total);
    BotAI::NoteStaggerCleared(monk, SPELL_MONK_QUICK_SIP, total - newTotal, total, newTotal);
    TC_LOG_DEBUG("spells.monk", "Quick Sip 388505: {} purifies {:.0f}% of the Stagger pool {:.0f} -> {:.0f}", monk->GetName(), pct, total, newTotal);
}

// The custom argument of a Healing Sphere's heal that Expel Harm causes
struct HealingSphereByExpelHarm { };

// Gift of the Ox 124502: a Healing Sphere for every maximum health of damage taken (SimulationCraft's
// gift_of_the_ox_t::trigger_from_damage). The sphere (124506's area trigger, radius 1.5) lands at the monk's feet and a
// tank moving in melee walks through it at once, so each sphere heals as 124507 when it spawns: retail's Brewmaster logs
// the 124507 heal in the same moment as the sphere's summon, nearly one heal per sphere.
// A heal the monk's own talents cast on it (Gift of the Ox, Gai Plin's Imperial Brew) procs Celestial Fortune 216519 as
// retail's does (the reference Brewmaster's 216521 lands in the same moment as half its Gift of the Ox heals): the cast keeps
// proc events, and one asked for while the monk's procs run (Gift of the Ox is a damage-taken proc) waits for its next update.
void CastSelfHealWithProcs(Unit* monk, uint32 spellId, int32 basePoints = 0, bool byExpelHarm = false)
{
    auto cast = [monk, spellId, basePoints, byExpelHarm]
    {
        CastSpellExtraArgs args(TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_DISALLOW_PROC_EVENTS));
        if (basePoints > 0)
            args.AddSpellMod(SPELLVALUE_BASE_POINT0, basePoints);
        if (byExpelHarm)
            args.SetCustomArg(HealingSphereByExpelHarm{});
        monk->CastSpell(monk, spellId, args);
    };
    if (monk->CanProc())
    {
        cast();
        return;
    }
    monk->m_Events.AddEventAtOffset([monk, cast]
    {
        if (monk->IsAlive())
            cast();
    }, 1ms);
}

// 224863 shows on Expel Harm's button how many Healing Spheres lie
void ShowHealingSphereCount(Unit* monk)
{
    int32 const count = int32(GetBrewmasterTalentState(monk).Spheres.size());
    if (!count)
    {
        monk->RemoveAurasDueToSpell(SPELL_MONK_HEALING_SPHERE_COUNT);
        return;
    }
    Aura* shown = monk->GetAura(SPELL_MONK_HEALING_SPHERE_COUNT);
    if (!shown)
    {
        monk->CastSpell(monk, SPELL_MONK_HEALING_SPHERE_COUNT, TRIGGERED_FULL_MASK);
        shown = monk->GetAura(SPELL_MONK_HEALING_SPHERE_COUNT);
    }
    if (!shown)
        return;
    shown->RefreshDuration();
    shown->SetStackAmount(uint8(count));
}

// The monk takes a lying Healing Sphere: it leaves the ground and heals the monk
void TakeHealingSphere(Unit* monk, ObjectGuid sphere, uint32 healSpellId, bool byExpelHarm = false)
{
    if (!std::erase(GetBrewmasterTalentState(monk).Spheres, sphere))
        return;
    if (AreaTrigger* areaTrigger = ObjectAccessor::GetAreaTrigger(*monk, sphere))
        areaTrigger->Remove();
    if (monk->IsAlive())
    {
        // Niuzao's Resolve 1241097: the sphere heals over time instead, and Expel Harm's and Tranquil Spirit's effects on it end
        if (monk->HasAura(SPELL_MONK_NIUZAOS_RESOLVE))
            AddNiuzaosResolve(monk);
        else
        {
            CastSelfHealWithProcs(monk, healSpellId, 0, byExpelHarm);
            TriggerTranquilSpirit(monk);
        }
    }
    ShowHealingSphereCount(monk);
}

// Gift of the Ox and Spirit of the Ox: a Healing Sphere falls beside the monk, right and left in turn. At most
// BrewmasterHealRules::MaxHealingSpheres lie; one more makes the monk take the oldest.
void SpawnHealingSpheres(Unit* monk, uint32 count)
{
    BrewmasterTalentState& state = GetBrewmasterTalentState(monk);
    for (uint32 i = 0; i < count; ++i)
    {
        std::erase_if(state.Spheres, [monk](ObjectGuid const& sphere) { return !ObjectAccessor::GetAreaTrigger(*monk, sphere); });
        for (std::size_t over = BrewmasterHealRules::SpheresOverLimit(state.Spheres.size() + 1); over; --over)
            TakeHealingSphere(monk, state.Spheres.front(), SPELL_MONK_GIFT_OF_THE_OX_HEAL);
        monk->CastSpell(monk, std::exchange(state.NextSphereLeft, !state.NextSphereLeft) ? SPELL_MONK_HEALING_SPHERE_LEFT : SPELL_MONK_HEALING_SPHERE_RIGHT, TRIGGERED_FULL_MASK);
    }
    TC_LOG_DEBUG("spells.monk", "Gift of the Ox 124502: {} gets {} Healing Sphere(s), {} lie", monk->GetName(), count, state.Spheres.size());
}

// 373 - Healing Sphere (area trigger of 124503 and 124506): only its monk sees it and takes it by touching it; it heals the
// monk with 178173 when its time runs out
struct at_monk_healing_sphere : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    static constexpr int32 ACTION_DRAW = 1;
    static constexpr float DrawSpeed = 2.0f;

    void OnInitialize() override
    {
        at->SetPrivateObjectOwner(at->GetCasterGuid());
    }

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        Unit* monk = at->GetCaster();
        if (!monk)
            return;
        GetBrewmasterTalentState(monk).Spheres.push_back(at->GetGUID());
        ShowHealingSphereCount(monk);
    }

    void OnUpdate(uint32 diff) override
    {
        Unit* monk = at->GetCaster();
        if (!monk || !monk->IsAlive())
            return;
        if (at->GetExactDist(monk) <= BrewmasterHealRules::HealingSphereReach)
            TakeHealingSphere(monk, at->GetGUID(), SPELL_MONK_GIFT_OF_THE_OX_HEAL);
        else if (at->GetDuration() <= int32(diff))
            TakeHealingSphere(monk, at->GetGUID(), SPELL_MONK_HEALING_SPHERE_EXPIRED);
    }

    void DoAction(int32 action) override
    {
        Unit* monk = action == ACTION_DRAW ? at->GetCaster() : nullptr;
        if (!monk)
            return;
        std::array<G3D::Vector3, 2> const path = { G3D::Vector3(at->GetPositionX(), at->GetPositionY(), at->GetPositionZ()),
            G3D::Vector3(monk->GetPositionX(), monk->GetPositionY(), monk->GetPositionZ()) };
        at->InitSplines(path, DrawSpeed, false);
    }

    void OnRemove() override
    {
        std::erase(GetBrewmasterTalentState(at->GetCasterGuid()).Spheres, at->GetGUID());
    }
};

// Strength of Spirit 387276: Expel Harm and the spheres it draws in heal up to EFFECT_0 percent more by missing health
void ApplyStrengthOfSpirit(Unit const* monk, float& pctMod)
{
    if (AuraEffect const* strength = monk->GetAuraEffect(SPELL_MONK_STRENGTH_OF_SPIRIT, EFFECT_0))
        pctMod *= 1.0f + float(strength->GetAmount()) / 100.0f * (100.0f - monk->GetHealthPct()) / 100.0f;
}

// 124507 - Gift of the Ox (a Healing Sphere's heal)
class spell_monk_gift_of_the_ox_heal : public SpellScript
{
    bool IsByExpelHarm() const
    {
        return std::any_cast<HealingSphereByExpelHarm>(&GetSpell()->m_customArg) != nullptr;
    }

    void CalcStrengthOfSpirit(SpellEffectInfo const& /*effInfo*/, Unit const* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (IsByExpelHarm())
            ApplyStrengthOfSpirit(GetCaster(), pctMod);
    }

    void NoteExpelHarm() const
    {
        if (IsByExpelHarm())
            GetBrewmasterTalentState(GetCaster()).ExpelHarmHealed += IsHitCrit()
                ? Unit::SpellCriticalHealingBonus(GetCaster(), GetSpellInfo(), GetHitHeal(), nullptr) : GetHitHeal();
    }

    void Register() override
    {
        CalcHealing += SpellCalcHealingFn(spell_monk_gift_of_the_ox_heal::CalcStrengthOfSpirit);
        OnHit += SpellHitFn(spell_monk_gift_of_the_ox_heal::NoteExpelHarm);
    }
};

// 119582 - Purifying Brew
class spell_monk_purifying_brew : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } })
            && ValidateSpellInfo({ SPELL_MONK_STAGGER_LIGHT, SPELL_MONK_STAGGER_MODERATE, SPELL_MONK_STAGGER_HEAVY, SPELL_MONK_STAGGER_DAMAGE_AURA,
                SPELL_MONK_OXEN_FORTITUDE });
    }

    // Oxen Fortitude 1242197: the monk heals its own Niuzao for all the damage the brew clears (exact in the Warcraft Logs
    // reference; the client data holds no size). The monk's Leech counts this heal, overhealing included.
    static void HealNiuzao(Unit* monk, SpellEffectValue cleared)
    {
        static constexpr uint32 NiuzaoEntry = 73967;
        SpellInfo const* oxenFortitude = sSpellMgr->AssertSpellInfo(SPELL_MONK_OXEN_FORTITUDE, DIFFICULTY_NONE);
        std::list<TempSummon*> niuzaos;
        monk->GetAllMinionsByEntry(niuzaos, NiuzaoEntry);
        for (TempSummon* niuzao : niuzaos)
        {
            if (!niuzao->IsAlive())
                continue;
            HealInfo heal(monk, niuzao, uint32(cleared), oxenFortitude, oxenFortitude->GetSchoolMask());
            monk->HealBySpell(heal);
            TC_LOG_DEBUG("spells.monk", "Oxen Fortitude 1242197: {} heals Niuzao for {:.0f}", monk->GetName(), cleared);
        }
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        Aura* stagger = FindExistingStaggerEffect(caster);
        if (!stagger)
            return;

        AuraEffect const* totalEffect = stagger->GetEffect(AuraStaggerEffectTotal);
        if (!totalEffect)
            return;

        SpellEffectValue const total = totalEffect->GetAmount();
        if (total <= 0.0)
            return;

        // Clears $s1% of the staggered damage, or a minimum of $s2% of maximum health
        SpellEffectValue const clearPct = GetEffectValue();
        SpellEffectValue const minPct = GetEffectInfo(EFFECT_1).CalcValue(caster);
        SpellEffectValue const cleared = std::min(total, std::max(CalculatePct(total, clearPct), CalculatePct(SpellEffectValue(caster->GetMaxHealth()), minPct)));
        SpellEffectValue const newTotal = total - cleared;

        // the remaining drain shrinks by the same share
        SpellEffectValue tickBefore = 0.0;
        if (AuraEffect const* damageEffect = caster->GetAuraEffect(SPELL_MONK_STAGGER_DAMAGE_AURA, AuraStaggerEffectTick))
            tickBefore = damageEffect->GetAmount();
        SpellEffectValue const tickAfter = tickBefore * newTotal / total;

        uint32 const tierBefore = stagger->GetId();
        SetStaggerPool(caster, stagger, newTotal, tickAfter);

        BotAI::NoteStaggerCleared(caster, GetSpellInfo()->Id, cleared, total, newTotal);
        GetBrewmasterTalentState(caster).LastPurified = cleared;

        // Gai Plin's Imperial Brew 383700 (a dummy aura talent): Purifying Brew heals EFFECT_0 percent of the damage it clears
        if (AuraEffect const* gaiPlin = caster->GetAuraEffect(SPELL_MONK_GAI_PLINS_IMPERIAL_BREW, EFFECT_0))
            if (int32 heal = int32(CalculatePct(cleared, gaiPlin->GetAmount())); heal > 0)
                CastSelfHealWithProcs(caster, SPELL_MONK_GAI_PLINS_IMPERIAL_BREW_HEAL, heal);

        HealNiuzao(caster, cleared);

        Aura const* after = FindExistingStaggerEffect(caster);
        TC_LOG_DEBUG("spells.monk", "Purifying Brew 119582: {} cleared {:.0f} ({}% of the pool, minimum {}% of max health {}): pool {:.0f} -> {:.0f}, tick {:.0f} -> {:.0f}, stagger {} -> {}",
            caster->GetName(), cleared, clearPct, minPct, caster->GetMaxHealth(), total, newTotal, tickBefore, tickAfter, tierBefore, after ? after->GetId() : 0);
    }

    // Clarity of Purpose 451017: Purifying Brew stores EFFECT_0 percent of attack power (with versatility) as vitality,
    // as SimulationCraft's purifying_brew_t::execute (outside a draw, like all vitality gains)
    void HandleClarityOfPurpose() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* clarity = caster->GetAuraEffect(SPELL_MONK_CLARITY_OF_PURPOSE, EFFECT_0);
        if (!clarity || !caster->HasAura(SPELL_MONK_ASPECT_OF_HARMONY) || caster->HasAura(SPELL_MONK_ASPECT_OF_HARMONY_SPENDER))
            return;
        SpellEffectValue amount = CalculatePct(SpellEffectValue(caster->GetTotalAttackPowerValue(BASE_ATTACK)), clarity->GetAmount());
        if (Player const* player = caster->ToPlayer())
            AddPct(amount, player->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_DONE) + player->GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY));
        SetVitality(caster, GetVitality(caster) + amount);
    }

    // Mantra of Purity 451036: Purifying Brew grants 451253, which prevents the next damage that would be staggered
    void HandleMantraOfPurity() const
    {
        if (GetCaster()->HasAura(SPELL_MONK_MANTRA_OF_PURITY))
            GetCaster()->CastSpell(GetCaster(), SPELL_MONK_MANTRA_OF_PURITY_ABSORB, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
    }

    // High Tolerance 196737: "Purifying Brew refunds $s3 ms of its cooldown if cast at Elevated Stagger."
    void HandleHighTolerance() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* highTolerance = caster->GetAuraEffect(SPELL_MONK_HIGH_TOLERANCE, EFFECT_2);
        if (!highTolerance || !caster->HasAura(SPELL_MONK_ELEVATED_STAGGER))
            return;
        SpellHistory* history = caster->GetSpellHistory();
        int32 const before = history->GetChargeRecoveryRemaining(GetSpellInfo()->ChargeCategoryId);
        history->ModifyCooldown(GetSpellInfo()->Id, -Milliseconds(highTolerance->GetAmountAsInt()));
        TC_LOG_DEBUG("spells.monk", "High Tolerance 196737: {} casts Purifying Brew at Elevated Stagger, next charge in {} -> {} ms",
            caster->GetName(), before, history->GetChargeRecoveryRemaining(GetSpellInfo()->ChargeCategoryId));
    }

    // Purifying Brew ends Elevated Stagger 1260619 once High Tolerance has read it; the next spike of the pool applies it again
    void EndElevatedStagger() const
    {
        GetCaster()->RemoveAurasDueToSpell(SPELL_MONK_ELEVATED_STAGGER);
    }

    // Ox Stance 455068: a charge for each Purifying Brew
    void HandleOxStance() const
    {
        if (GetCaster()->HasAura(SPELL_MONK_OX_STANCE_TALENT))
            GetCaster()->CastSpell(GetCaster(), SPELL_MONK_OX_STANCE_BUFF, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_purifying_brew::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_monk_purifying_brew::HandleHighTolerance);
        AfterCast += SpellCastFn(spell_monk_purifying_brew::EndElevatedStagger);
        AfterCast += SpellCastFn(spell_monk_purifying_brew::HandleClarityOfPurpose);
        AfterCast += SpellCastFn(spell_monk_purifying_brew::HandleMantraOfPurity);
        AfterCast += SpellCastFn(spell_monk_purifying_brew::HandleOxStance);
    }
};

// Keg Smash and Tiger Palm reduce the remaining cooldown on the Brews. Celestial Infusion shares
// Celestial Brew's charge category, Purifying Brew is the "Class - Monk - Brewmaster Brews" charge category.
void ReduceBrewCooldowns(Unit* caster, SpellEffectValue seconds, uint32 bySpellId)
{
    Milliseconds const reduction(int64(seconds * 1000.0));
    if (reduction <= 0ms)
        return;

    SpellHistory* history = caster->GetSpellHistory();
    uint32 const purifyingBrewCharges = sSpellMgr->AssertSpellInfo(SPELL_MONK_PURIFYING_BREW, DIFFICULTY_NONE)->ChargeCategoryId;
    int32 const recoveryBefore = history->GetChargeRecoveryRemaining(purifyingBrewCharges);

    for (uint32 brew : { SPELL_MONK_PURIFYING_BREW, SPELL_MONK_CELESTIAL_BREW, SPELL_MONK_FORTIFYING_BREW, SPELL_MONK_BLACK_OX_BREW })
        history->ModifyCooldown(brew, -reduction);

    TC_LOG_TRACE("spells.monk", "Brews: {} cooldowns reduced by {} ms by spell {}, Purifying Brew next charge in {} -> {} ms ({} charges)",
        caster->GetName(), reduction.count(), bySpellId, recoveryBefore, history->GetChargeRecoveryRemaining(purifyingBrewCharges), history->GetCharges(purifyingBrewCharges));
}

// Keg Smash, Blackout Kick and Spinning Crane Kick grant Shuffle for some seconds, which add to the Shuffle that is up
void GrantShuffle(Unit* caster, SpellEffectValue seconds, uint32 bySpellId)
{
    int32 const duration = int32(seconds * 1000.0);
    if (duration <= 0)
        return;

    TriggerQuickSip(caster, duration);

    AuraEffect const* staggerEffect = caster->GetAuraEffect(SPELL_MONK_STAGGER, EFFECT_0);
    SpellEffectValue const staggerBefore = staggerEffect ? staggerEffect->GetAmount() : 0.0;

    Aura* shuffle = caster->GetAura(SPELL_MONK_SHUFFLE);
    int32 const before = shuffle ? shuffle->GetDuration() : 0;
    int32 const after = StaggerRules::ShuffleAfterGrant(before, duration, sSpellMgr->AssertSpellInfo(SPELL_MONK_SHUFFLE, DIFFICULTY_NONE)->GetDuration());
    if (shuffle)
    {
        if (shuffle->GetMaxDuration() < after)
            shuffle->SetMaxDuration(after);
        shuffle->SetDuration(after);
    }
    else
        caster->CastSpell(caster, SPELL_MONK_SHUFFLE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_DURATION, after));

    staggerEffect = caster->GetAuraEffect(SPELL_MONK_STAGGER, EFFECT_0);
    TC_LOG_TRACE("spells.monk", "Shuffle 215479: {} granted {} ms by spell {}, {} -> {} ms, Stagger 115069 effect 0 {} -> {}",
        caster->GetName(), duration, bySpellId, before, after, staggerBefore, staggerEffect ? staggerEffect->GetAmount() : 0.0);
}

enum MonkExplodingKegSpells
{
    SPELL_MONK_EMPTY_THE_CELLAR                         = 1262329,
    SPELL_MONK_EMPTY_THE_CELLAR_DAMAGE                  = 1262765,
    SPELL_MONK_EMPTY_THE_CELLAR_READY                   = 1262768,
    SPELL_MONK_FUEL_ON_THE_FIRE                         = 1262017,
    SPELL_MONK_FUEL_ON_THE_FIRE_BUFF                    = 1262035,
    SPELL_MONK_FUEL_ON_THE_FIRE_DAMAGE                  = 1262159
};

// A strike of the monk that other effects (Exploding Keg's burn, trinkets) see as an attack of its own
void CastProccingStrike(Unit* monk, Unit* target, uint32 spellId, int32 basePoints = 0, Optional<int32> effectivenessPct = {})
{
    CastSpellExtraArgs args(TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_DISALLOW_PROC_EVENTS));
    if (basePoints > 0)
        args.AddSpellMod(SPELLVALUE_BASE_POINT0, basePoints);
    if (effectivenessPct)
        args.SetCustomArg(*effectivenessPct);
    monk->CastSpell(target, spellId, args);
}

std::vector<Unit*> GetEnemiesInCombat(Unit* monk, WorldObject const* around, float range)
{
    std::vector<Unit*> enemies;
    Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(around, monk, range);
    Trinity::UnitListSearcher searcher(around, enemies, check);
    Cell::VisitAllObjects(around, searcher, range);
    std::erase_if(enemies, [monk](Unit const* unit) { return !unit->IsInCombat() || !monk->IsValidAttackTarget(unit); });
    return enemies;
}

// Flurry Strikes 450615 of a Brewmaster: the charges become strikes on the target (450617) and, with Shado Over the Battlefield
// 1262612, a wave around it for each charge (451250)
void LaunchFlurryStrikes(Unit* monk, Unit* target, int32 charges, int32 effectivenessPct = 100)
{
    if (!target || charges <= 0)
        return;
    auto launch = [monk, guid = target->GetGUID(), effectivenessPct](uint32 spellId, Milliseconds delay)
    {
        monk->m_Events.AddEventAtOffset([monk, guid, effectivenessPct, spellId]
        {
            Unit* enemy = ObjectAccessor::GetUnit(*monk, guid);
            if (enemy && enemy->IsAlive() && monk->IsAlive() && monk->IsValidAttackTarget(enemy))
                CastProccingStrike(monk, enemy, spellId, 0, effectivenessPct);
        }, delay);
    };
    for (int32 i = 0; i < FlurryStrikeRules::Strikes(charges); ++i)
        launch(SPELL_MONK_FLURRY_STRIKE, FlurryStrikeRules::StrikeDelay(i));
    if (monk->HasAura(SPELL_MONK_SHADO_OVER_THE_BATTLEFIELD))
        for (int32 i = 0; i < charges; ++i)
            launch(SPELL_MONK_SHADO_OVER_THE_BATTLEFIELD_DAMAGE, FlurryStrikeRules::WaveDelay(i));
    TC_LOG_DEBUG("spells.monk", "Flurry Strikes 450615: {} launches {} charges at {} percent", monk->GetName(), charges, effectivenessPct);
}

// 450617 - Flurry Strike, 451250 - Shado Over the Battlefield: Stand Ready's strikes carry their effectiveness as the custom argument
class spell_monk_flurry_strike : public SpellScript
{
    void CalcEffectiveness(SpellEffectInfo const& /*effInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (int32 const* pct = std::any_cast<int32>(&GetSpell()->m_customArg))
            pctMod *= *pct / 100.0f;
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_monk_flurry_strike::CalcEffectiveness);
    }
};

// 450615 - Flurry Strikes (spell_proc: a weapon swing that hits): EFFECT_0 charges with a one-handed weapon and EFFECT_1 with a
// two-handed one; One Versus Many 450988 doubles them on a critical hit. Keg Smash spends a Brewmaster's.
class spell_monk_flurry_strikes : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 }, { SPELL_MONK_ONE_VERSUS_MANY, EFFECT_0 } })
            && ValidateSpellInfo({ SPELL_MONK_FLURRY_CHARGE, SPELL_MONK_FLURRY_STRIKE });
    }

    bool CheckProc(ProcEventInfo& /*eventInfo*/)
    {
        return GetTarget()->HasSpell(SPELL_MONK_KEG_SMASH);
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        Player* monk = GetTarget()->ToPlayer();
        if (!monk)
            return;
        AuraEffect const* perSwing = GetEffect(monk->IsTwoHandUsed() ? EFFECT_1 : EFFECT_0);
        int32 charges = perSwing ? perSwing->GetAmountAsInt() : 0;
        if (eventInfo.GetHitMask() & PROC_HIT_CRITICAL)
            if (AuraEffect const* many = monk->GetAuraEffect(SPELL_MONK_ONE_VERSUS_MANY, EFFECT_0))
                charges *= 1 + many->GetAmountAsInt();
        if (charges <= 0)
            return;
        if (Aura* held = monk->GetAura(SPELL_MONK_FLURRY_CHARGE))
            held->ModStackAmount(charges);
        else
        {
            monk->CastSpell(monk, SPELL_MONK_FLURRY_CHARGE, TRIGGERED_FULL_MASK);
            if (Aura* gained = monk->GetAura(SPELL_MONK_FLURRY_CHARGE))
                gained->SetStackAmount(uint8(charges));
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_flurry_strikes::CheckProc);
        OnProc += AuraProcFn(spell_monk_flurry_strikes::HandleProc);
    }
};

// 1237196 - Stand Ready (spell_proc: the monk's next attack): 1262603 EFFECT_0 charges at EFFECT_1 percent
class spell_monk_stand_ready : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_STAND_READY, EFFECT_1 } });
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        Unit* monk = GetTarget();
        SpellInfo const* talent = sSpellMgr->AssertSpellInfo(SPELL_MONK_STAND_READY, DIFFICULTY_NONE);
        LaunchFlurryStrikes(monk, eventInfo.GetActionTarget(), talent->GetEffect(EFFECT_0).CalcValue(monk), talent->GetEffect(EFFECT_1).CalcValue(monk));
        Remove();
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_monk_stand_ready::HandleProc);
    }
};

enum MonkChiWaveSpells
{
    SPELL_MONK_CHI_WAVE                                 = 115098,
    SPELL_MONK_CHI_WAVE_DAMAGE                          = 132467,
    SPELL_MONK_CHI_WAVE_HEAL                            = 132463,
    SPELL_MONK_CHI_WAVE_READY                           = 450380
};

// Chi Wave: the wave strikes an enemy and heals an ally in turn, 1 + 115098 EFFECT_0 times in all, each within 25 yards of the last
void BounceChiWave(Unit* monk, Unit* target, int32 bouncesLeft)
{
    static constexpr float BounceRange = 25.0f;
    static constexpr Milliseconds BounceDelay = 140ms;
    bool const enemy = monk->IsValidAttackTarget(target);
    CastProccingStrike(monk, target, enemy ? SPELL_MONK_CHI_WAVE_DAMAGE : SPELL_MONK_CHI_WAVE_HEAL);
    if (bouncesLeft <= 0)
        return;
    monk->m_Events.AddEventAtOffset([monk, lastGuid = target->GetGUID(), enemy, bouncesLeft]
    {
        Unit* last = ObjectAccessor::GetUnit(*monk, lastGuid);
        if (!last || !monk->IsAlive())
            return;
        std::vector<Unit*> next;
        if (!enemy)
            next = GetEnemiesInCombat(monk, last, BounceRange);
        else
        {
            if (monk->IsWithinDist(last, BounceRange))
                next.push_back(monk);
            if (Player const* player = monk->ToPlayer())
                if (Group const* group = player->GetGroup())
                    for (GroupReference const& ref : group->GetMembers())
                        if (Player* member = ref.GetSource(); member && member != monk && member->IsAlive() && member->IsInMap(monk) && member->IsWithinDist(last, BounceRange))
                            next.push_back(member);
        }
        if (!next.empty())
            BounceChiWave(monk, Trinity::Containers::SelectRandomContainerElement(next), bouncesLeft - 1);
    }, BounceDelay);
}

// 450391 - Chi Wave: makes the wave ready every period
class spell_monk_chi_wave : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_CHI_WAVE_READY });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        GetTarget()->CastSpell(GetTarget(), SPELL_MONK_CHI_WAVE_READY, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_chi_wave::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 450380 - Chi Wave (ready; one proc charge): Keg Smash, Rising Sun Kick, Vivify or Sheilun's Gift releases the wave at its target
class spell_monk_chi_wave_ready : public AuraScript
{
    static constexpr uint32 SPELL_MONK_RISING_SUN_KICK_DAMAGE = 185099;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_CHI_WAVE, EFFECT_0 } }) && ValidateSpellInfo({ SPELL_MONK_CHI_WAVE_DAMAGE, SPELL_MONK_CHI_WAVE_HEAL });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        static constexpr std::array<uint32, 5> Releasers = { SPELL_MONK_KEG_SMASH, SPELL_MONK_RISING_SUN_KICK, SPELL_MONK_RISING_SUN_KICK_DAMAGE,
            SPELL_MONK_VIVIFY, SPELL_MONK_SHEILUNS_GIFT };
        return eventInfo.GetSpellInfo() && eventInfo.GetActionTarget() && std::ranges::find(Releasers, eventInfo.GetSpellInfo()->Id) != Releasers.end();
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        Unit* monk = GetTarget();
        int32 const bounces = sSpellMgr->AssertSpellInfo(SPELL_MONK_CHI_WAVE, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValue(monk);
        // the monk's strikes cause no procs while its own proc runs
        monk->m_Events.AddEventAtOffset([monk, targetGuid = eventInfo.GetActionTarget()->GetGUID(), bounces]
        {
            if (Unit* target = ObjectAccessor::GetUnit(*monk, targetGuid); target && monk->IsAlive())
                BounceChiWave(monk, target, bounces);
        }, 1ms);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_chi_wave_ready::CheckProc);
        OnProc += AuraProcFn(spell_monk_chi_wave_ready::HandleProc);
    }
};

// 325153 - Exploding Keg: Keg Smash is ready again; Empty the Cellar 1262329 makes its button throw 1263438 for a while and
// Fuel on the Fire 1262017 fuels the next Keg Smashes
class spell_monk_exploding_keg : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_KEG_SMASH, SPELL_MONK_EMPTY_THE_CELLAR_READY, SPELL_MONK_FUEL_ON_THE_FIRE_BUFF });
    }

    void HandleAfterCast() const
    {
        Unit* monk = GetCaster();
        SpellInfo const* kegSmash = sSpellMgr->AssertSpellInfo(SPELL_MONK_KEG_SMASH, DIFFICULTY_NONE);
        monk->GetSpellHistory()->ResetCooldown(kegSmash->Id, true);
        monk->GetSpellHistory()->RestoreCharge(kegSmash->ChargeCategoryId);
        if (monk->HasAura(SPELL_MONK_EMPTY_THE_CELLAR))
            monk->CastSpell(monk, SPELL_MONK_EMPTY_THE_CELLAR_READY, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
        if (AuraEffect const* fuel = monk->GetAuraEffect(SPELL_MONK_FUEL_ON_THE_FIRE, EFFECT_0))
        {
            monk->CastSpell(monk, SPELL_MONK_FUEL_ON_THE_FIRE_BUFF, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
            if (Aura* buff = monk->GetAura(SPELL_MONK_FUEL_ON_THE_FIRE_BUFF))
                buff->SetStackAmount(uint8(fuel->GetAmountAsInt()));
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_exploding_keg::HandleAfterCast);
    }
};

// 1263438 - Empty the Cellar: the channel throws a keg every tick, EFFECT_0 of the talent in all, each at a random nearby enemy;
// each keg that is thrown reduces the Brews' cooldowns by the talent's EFFECT_1 milliseconds
class spell_monk_empty_the_cellar : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_EMPTY_THE_CELLAR, EFFECT_1 } }) && ValidateSpellInfo({ SPELL_MONK_EMPTY_THE_CELLAR_DAMAGE });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_MONK_EMPTY_THE_CELLAR_READY);
    }

    void HandleTick(AuraEffect const* aurEff)
    {
        Unit* monk = GetTarget();
        AuraEffect const* kegs = monk->GetAuraEffect(SPELL_MONK_EMPTY_THE_CELLAR, EFFECT_0);
        AuraEffect const* reduction = monk->GetAuraEffect(SPELL_MONK_EMPTY_THE_CELLAR, EFFECT_1);
        if (!kegs || !reduction || int32(aurEff->GetTickNumber()) > kegs->GetAmountAsInt())
            return;
        std::vector<Unit*> enemies = GetEnemiesInCombat(monk, monk, GetSpellInfo()->GetMaxRange(false, monk));
        std::erase_if(enemies, [monk](Unit const* enemy) { return !monk->IsWithinLOSInMap(enemy); });
        if (enemies.empty())
            return;
        CastProccingStrike(monk, Trinity::Containers::SelectRandomContainerElement(enemies), SPELL_MONK_EMPTY_THE_CELLAR_DAMAGE);
        ReduceBrewCooldowns(monk, reduction->GetAmount() / 1000.0, SPELL_MONK_EMPTY_THE_CELLAR);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_monk_empty_the_cellar::HandleApply, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_empty_the_cellar::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// Fuel on the Fire 1262017: a Keg Smash spends a charge of 1262035 on a whirl of flame that spirals outwards from its target.
// The whirl passes over the enemies three times, a second apart; the first pass burns every enemy within its radius, the later
// ones, which are wider, half of those away from the centre: a lone target is burnt about once and an enemy in a pack twice, as
// in the logs.
void TriggerFuelOnTheFire(Unit* monk, Unit* target)
{
    static constexpr float WhirlRadius = 8.0f;
    static constexpr float WhirlCentre = 2.0f;
    static constexpr float LaterPassPct = 50.0f;
    Aura* fuel = target ? monk->GetAura(SPELL_MONK_FUEL_ON_THE_FIRE_BUFF) : nullptr;
    if (!fuel)
        return;
    fuel->ModStackAmount(-1);
    Position const centre = target->GetPosition();
    for (uint32 pass = 0; pass < 3; ++pass)
        monk->m_Events.AddEventAtOffset([monk, centre, pass]
        {
            if (!monk->IsAlive())
                return;
            for (Unit* enemy : GetEnemiesInCombat(monk, monk, WhirlRadius + monk->GetExactDist(centre)))
            {
                float const distance = std::max(0.0f, enemy->GetExactDist2d(centre) - enemy->GetCombatReach());
                if (distance <= WhirlRadius && (!pass || (enemy->GetExactDist2d(centre) > WhirlCentre && roll_chance(LaterPassPct))))
                    CastProccingStrike(monk, enemy, SPELL_MONK_FUEL_ON_THE_FIRE_DAMAGE);
            }
        }, Milliseconds(300 + 1000 * pass));
}

enum MonkFireTalentSpells
{
    SPELL_MONK_CELESTIAL_FLAMES_BUFF                    = 1263641,
    SPELL_MONK_CELESTIAL_FLAMES_SPLASH                  = 1263667,
    SPELL_MONK_CHARRED_PASSIONS                         = 386965,
    SPELL_MONK_CHARRED_PASSIONS_BUFF                    = 386963,
    SPELL_MONK_CHARRED_PASSIONS_DAMAGE                  = 386959,
    SPELL_MONK_SCALDING_BREW                            = 383698
};

// 386965 - Charred Passions: Breath of Fire grants 386963
class spell_monk_charred_passions : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_MONK_BREATH_OF_FIRE_BREWMASTER;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_charred_passions::CheckProc);
    }
};

// 205523 - Blackout Kick, 107270 - Spinning Crane Kick (damage): with Charred Passions 386963 each hit deals EFFECT_0 percent of its
// damage again as Fire and, at most once a second, renews Breath of Fire's burn on the target
class spell_monk_charred_passions_hit : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_CHARRED_PASSIONS_BUFF, SPELL_MONK_CHARRED_PASSIONS_DAMAGE, SPELL_MONK_BREATH_OF_FIRE_DOT });
    }

    void HandleHit()
    {
        Unit* monk = GetCaster();
        AuraEffect const* passions = monk->GetAuraEffect(SPELL_MONK_CHARRED_PASSIONS_BUFF, EFFECT_0);
        if (!passions || GetHitDamage() <= 0)
            return;
        CastProccingStrike(monk, GetHitUnit(), SPELL_MONK_CHARRED_PASSIONS_DAMAGE, int32(CalculatePct(GetHitDamage(), passions->GetAmount())));
        if (Aura* burn = GetHitUnit()->GetAura(SPELL_MONK_BREATH_OF_FIRE_DOT, monk->GetGUID()))
            if (burn->GetMaxDuration() - burn->GetDuration() >= 1 * IN_MILLISECONDS)
                burn->RefreshDuration();
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_monk_charred_passions_hit::HandleHit);
    }
};

// 1263353 - Celestial Flames: a drunk Brew can coat the monk with 1263641
class spell_monk_celestial_flames : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spell = eventInfo.GetSpellInfo();
        static constexpr std::array<uint32, 5> Brews = { SPELL_MONK_PURIFYING_BREW, SPELL_MONK_CELESTIAL_BREW, SPELL_MONK_CELESTIAL_INFUSION,
            SPELL_MONK_FORTIFYING_BREW, SPELL_MONK_BLACK_OX_BREW };
        return spell && std::ranges::find(Brews, spell->Id) != Brews.end();
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_celestial_flames::CheckProc);
    }
};

// 196733 - Special Delivery (the keg lands): under Celestial Flames it splashes 1263667 on up to 1263353 EFFECT_1 enemies near it
class spell_monk_celestial_flames_splash : public SpellScript
{
    static constexpr uint32 SPELL_MONK_CELESTIAL_FLAMES = 1263353;
    static constexpr float SplashRadius = 8.0f;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_CELESTIAL_FLAMES, EFFECT_1 } }) && ValidateSpellInfo({ SPELL_MONK_CELESTIAL_FLAMES_SPLASH });
    }

    void HandleHit()
    {
        Unit* monk = GetCaster();
        if (std::exchange(_splashed, true) || !monk->HasAura(SPELL_MONK_CELESTIAL_FLAMES_BUFF))
            return;
        std::vector<Unit*> enemies = GetEnemiesInCombat(monk, GetHitUnit(), SplashRadius);
        Trinity::Containers::RandomResize(enemies, std::size_t(sSpellMgr->AssertSpellInfo(SPELL_MONK_CELESTIAL_FLAMES, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValue(monk)));
        for (Unit* enemy : enemies)
            CastProccingStrike(monk, enemy, SPELL_MONK_CELESTIAL_FLAMES_SPLASH);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_monk_celestial_flames_splash::HandleHit);
    }

    bool _splashed = false;
};

// 121253 - Keg Smash
class spell_monk_keg_smash : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_7 } })
            && ValidateSpellInfo({ SPELL_MONK_SHUFFLE, SPELL_MONK_SHUFFLE_TALENT, SPELL_MONK_STAGGER, SPELL_MONK_PURIFYING_BREW, SPELL_MONK_EMPTY_BARREL_DAMAGE });
    }

    void HandleBrewCooldowns(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        SpellEffectValue seconds = GetEffectValue();
        // Blackout Combo 228563 EFFECT_2 (a dummy aura): Keg Smash reduces the Brews by that many more seconds and spends
        // the buff; Meditative Focus 1271105 EFFECT_2 adds milliseconds, as SimulationCraft's keg_smash_t::execute
        if (AuraEffect const* combo = caster->GetAuraEffect(SPELL_MONK_BLACKOUT_COMBO_BUFF, EFFECT_2))
        {
            seconds += combo->GetAmount();
            if (AuraEffect const* focus = caster->GetAuraEffect(SPELL_MONK_MEDITATIVE_FOCUS, EFFECT_2))
                seconds += focus->GetAmount() / 1000.0;
            caster->RemoveAurasDueToSpell(SPELL_MONK_BLACKOUT_COMBO_BUFF);
        }
        ReduceBrewCooldowns(caster, seconds, GetSpellInfo()->Id);
    }

    void HandleShuffle(SpellEffIndex /*effIndex*/) const
    {
        // Shuffle 322120 is a dummy aura talent: only its owner gains Shuffle
        if (!GetCaster()->HasAura(SPELL_MONK_SHUFFLE_TALENT))
            return;

        GrantShuffle(GetCaster(), GetEffectValue(), GetSpellInfo()->Id);
    }

    // Sal'salabim's Strength 383697 is a dummy aura talent: Keg Smash resets the remaining cooldown of Breath of Fire
    void HandleSalsalabimsStrength() const
    {
        Unit* caster = GetCaster();
        if (!caster->HasAura(SPELL_MONK_SALSALABIMS_STRENGTH))
            return;

        TC_LOG_DEBUG("spells.monk", "Sal'salabim's Strength 383697: {} Keg Smash resets Breath of Fire 115181 ({} ms left)",
            caster->GetName(), caster->GetSpellHistory()->GetRemainingCooldown(sSpellMgr->AssertSpellInfo(SPELL_MONK_BREATH_OF_FIRE_BREWMASTER, DIFFICULTY_NONE)).count());
        caster->GetSpellHistory()->ResetCooldown(SPELL_MONK_BREATH_OF_FIRE_BREWMASTER, true);
    }

    // EFFECT_7: the primary target takes that percent more; Stormstout's Last Keg 383707 EFFECT_0 (a dummy aura talent)
    // multiplies it again, as SimulationCraft's keg_smash_t target_multiplier entries.
    void CalcPrimaryTarget(SpellEffectInfo const& /*effInfo*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        // Scalding Brew 383698: more damage to the targets Breath of Fire burns
        if (AuraEffect const* scalding = GetCaster()->GetAuraEffect(SPELL_MONK_SCALDING_BREW, EFFECT_0))
            if (victim->HasAura(SPELL_MONK_BREATH_OF_FIRE_DOT, GetCaster()->GetGUID()))
                AddPct(pctMod, scalding->GetAmount());
        if (victim != GetExplTargetUnit())
            return;
        AddPct(pctMod, GetEffectInfo(EFFECT_7).CalcValue(GetCaster()));
        if (AuraEffect const* lastKeg = GetCaster()->GetAuraEffect(SPELL_MONK_STORMSTOUTS_LAST_KEG, EFFECT_0))
            AddPct(pctMod, lastKeg->GetAmount());
    }

    // Potential Energy 1271048: Keg Smash grants a charge of Potential Energy 1270990
    void HandlePotentialEnergy() const
    {
        if (GetCaster()->HasAura(SPELL_MONK_POTENTIAL_ENERGY))
            GrantPotentialEnergy(GetCaster(), 1);
    }

    // Flurry Strikes 450615: Keg Smash launches every Flurry Charge
    void HandleFlurryStrikes() const
    {
        Unit* monk = GetCaster();
        Aura* charges = monk->GetAura(SPELL_MONK_FLURRY_CHARGE);
        if (!charges || !GetExplTargetUnit())
            return;
        LaunchFlurryStrikes(monk, GetExplTargetUnit(), charges->GetStackAmount());
        charges->Remove();
    }

    void HandleFuelOnTheFire() const
    {
        TriggerFuelOnTheFire(GetCaster(), GetExplTargetUnit());
    }

    // Empty Barrel 1265307 (Bring Me Another): the next Keg Smash tosses the barrel 1265133 at its target and spends the buff
    void HandleEmptyBarrel() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        if (!target || !caster->HasAura(SPELL_MONK_EMPTY_BARREL_BUFF))
            return;
        caster->RemoveAurasDueToSpell(SPELL_MONK_EMPTY_BARREL_BUFF);
        caster->CastSpell(target, SPELL_MONK_EMPTY_BARREL_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
        TC_LOG_DEBUG("spells.monk", "Empty Barrel 1265307: {} Keg Smash tosses the barrel at {}", caster->GetName(), target->GetName());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_keg_smash::HandleBrewCooldowns, EFFECT_3, SPELL_EFFECT_DUMMY);
        OnEffectHitTarget += SpellEffectFn(spell_monk_keg_smash::HandleShuffle, EFFECT_5, SPELL_EFFECT_DUMMY);
        CalcDamage += SpellCalcDamageFn(spell_monk_keg_smash::CalcPrimaryTarget);
        AfterCast += SpellCastFn(spell_monk_keg_smash::HandleSalsalabimsStrength);
        AfterCast += SpellCastFn(spell_monk_keg_smash::HandleEmptyBarrel);
        AfterCast += SpellCastFn(spell_monk_keg_smash::HandlePotentialEnergy);
        AfterCast += SpellCastFn(spell_monk_keg_smash::HandleFuelOnTheFire);
        AfterCast += SpellCastFn(spell_monk_keg_smash::HandleFlurryStrikes);
    }
};

// Overwhelming Force 451024 (Master of Harmony): Tiger Palm and Blackout Kick deal EFFECT_0 percent of their damage to the
// primary target again as 452333, as SimulationCraft's overwhelming_force_t::impact does.
static void TriggerOverwhelmingForce(Spell* spell, Unit* caster, Unit* target, int32 damage)
{
    static constexpr uint32 OverwhelmingForce = 451024;
    static constexpr uint32 OverwhelmingForceDamage = 452333;
    if (!target || damage <= 0 || target != spell->m_targets.GetUnitTarget())
        return;
    AuraEffect const* talent = caster->GetAuraEffect(OverwhelmingForce, EFFECT_0);
    if (!talent)
        return;
    int32 const amount = CalculatePct(damage, talent->GetAmount());
    if (amount <= 0)
        return;

    // Enemies in a line in front of the monk, the target included; damage reduced above EFFECT_1 targets (sqrt(N0/N)).
    float const range = sSpellMgr->AssertSpellInfo(OverwhelmingForceDamage, DIFFICULTY_NONE)->GetMaxRange(false);
    std::list<Unit*> enemies;
    Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(caster, caster, range + caster->GetCombatReach());
    Trinity::UnitListSearcher searcher(caster, enemies, check);
    Cell::VisitAllObjects(caster, searcher, range + caster->GetCombatReach());
    std::vector<Unit*> struck{ target };
    for (Unit* enemy : enemies)
        if (enemy != target && enemy->IsInCombat() && caster->IsValidAttackTarget(enemy)
            && caster->HasInLine(enemy, enemy->GetCombatReach(), caster->GetCombatReach()))
            struck.push_back(enemy);

    int32 const fullTargets = talent->GetBase()->GetEffect(EFFECT_1) ? talent->GetBase()->GetEffect(EFFECT_1)->GetAmountAsInt() : 0;
    int32 each = amount;
    if (fullTargets > 0 && int32(struck.size()) > fullTargets)
        each = int32(amount * std::sqrt(float(fullTargets) / float(struck.size())));
    for (Unit* enemy : struck)
        caster->CastSpell(enemy, OverwhelmingForceDamage, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .SetTriggeringSpell(spell).AddSpellMod(SPELLVALUE_BASE_POINT0, each));
}

// 205523 - Blackout Kick (Brewmaster)
class spell_monk_blackout_kick : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } })
            && ValidateSpellInfo({ SPELL_MONK_SHUFFLE, SPELL_MONK_SHUFFLE_TALENT, SPELL_MONK_STAGGER });
    }

    // Shadowboxing Treads makes the kick strike several enemies; the cast grants Shuffle once
    void HandleShuffle(SpellEffIndex /*effIndex*/)
    {
        // Shuffle 322120 is a dummy aura talent: only its owner gains Shuffle from Blackout Kick
        if (std::exchange(_shuffleGranted, true) || !GetCaster()->HasAura(SPELL_MONK_SHUFFLE_TALENT))
            return;
        GrantShuffle(GetCaster(), GetEffectInfo(EFFECT_1).CalcValue(GetCaster()), GetSpellInfo()->Id);
    }

    void HandleOverwhelmingForce()
    {
        TriggerOverwhelmingForce(GetSpell(), GetCaster(), GetHitUnit(), GetHitDamage());
    }

    // Elusive Footwork 387046 EFFECT_1: a critical Blackout Kick grants that many more stacks of Elusive Brawler 195630
    void HandleElusiveFootwork()
    {
        Unit* caster = GetCaster();
        if (!IsHitCrit() || !caster->HasAura(SPELL_MONK_ELUSIVE_FOOTWORK))
            return;
        int32 const stacks = sSpellMgr->AssertSpellInfo(SPELL_MONK_ELUSIVE_FOOTWORK, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValue(caster);
        for (int32 i = 0; i < stacks; ++i)
            caster->CastSpell(caster, SPELL_MONK_ELUSIVE_BRAWLER, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_blackout_kick::HandleShuffle, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        AfterHit += SpellHitFn(spell_monk_blackout_kick::HandleOverwhelmingForce);
        AfterHit += SpellHitFn(spell_monk_blackout_kick::HandleElusiveFootwork);
    }

    bool _shuffleGranted = false;
};

// 107270 - Spinning Crane Kick (damage): each spin that deals damage grants Shuffle for 322700 EFFECT_0 seconds and draws the
// Healing Spheres to the monk
class spell_monk_spinning_crane_kick_shuffle : public SpellScript
{
    static constexpr uint32 SPELL_MONK_SPINNING_CRANE_KICK_RANK_2 = 322700;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_SPINNING_CRANE_KICK_RANK_2, EFFECT_0 } })
            && ValidateSpellInfo({ SPELL_MONK_SHUFFLE, SPELL_MONK_SHUFFLE_TALENT });
    }

    void HandleHit()
    {
        Unit* monk = GetCaster();
        if (GetHitDamage() <= 0 || std::exchange(_struck, true))
            return;
        for (ObjectGuid const& sphere : GetBrewmasterTalentState(monk).Spheres)
            if (AreaTrigger* areaTrigger = ObjectAccessor::GetAreaTrigger(*monk, sphere))
                areaTrigger->AI()->DoAction(at_monk_healing_sphere::ACTION_DRAW);
        if (!monk->HasAura(SPELL_MONK_SHUFFLE_TALENT))
            return;
        GrantShuffle(monk, sSpellMgr->AssertSpellInfo(SPELL_MONK_SPINNING_CRANE_KICK_RANK_2, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValue(monk), GetSpellInfo()->Id);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_monk_spinning_crane_kick_shuffle::HandleHit);
    }

    bool _struck = false;
};

// 205523 - Blackout Kick (Brewmaster)
// Invoke Niuzao, the Black Ox 132578: "Niuzao ... Stomps when you cast Blackout Kick, damaging all nearby enemies": while the
// monk's Niuzao 73967 stands, each Blackout Kick makes it cast Stomp 227291 (8 yd around Niuzao). A Blackout Kick inside
// Stomp's own 5 s cooldown is answered as that ends: Blackout Kick is back after 4 s, and the logged Niuzao stomps once for each
// one, up to five times in its 25 s. The guardian is the test, not the 132578 aura on the monk.
class spell_monk_blackout_kick_niuzao_stomp : public SpellScript
{
    static constexpr uint32 InvokeNiuzao = 132578;
    static constexpr uint32 NiuzaoEntry = 73967;
    static constexpr uint32 Stomp = 227291;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ InvokeNiuzao, Stomp });
    }

    static void DoStomp(Unit* niuzao)
    {
        SpellInfo const* stomp = sSpellMgr->AssertSpellInfo(Stomp, niuzao->GetMap()->GetDifficultyID());
        if (!niuzao->IsAlive() || niuzao->GetSpellHistory()->HasCooldown(stomp))
            return;
        SpellCastResult const result = niuzao->CastSpell(niuzao, Stomp, CastSpellExtraArgsInit{
            .TriggerFlags = TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_IGNORE_SPELL_AND_CATEGORY_CD)
        });
        if (result == SPELL_CAST_OK && !niuzao->GetSpellHistory()->HasCooldown(stomp))
            niuzao->GetSpellHistory()->StartCooldown(stomp, 0, nullptr);
        TC_LOG_DEBUG("spells.monk", "Niuzao Stomp 227291: {} stomps (result {})", niuzao->GetName(), uint32(result));
    }

    void HandleAfterCast() const
    {
        Unit* monk = GetCaster();
        std::list<TempSummon*> niuzaos;
        monk->GetAllMinionsByEntry(niuzaos, NiuzaoEntry);
        SpellInfo const* stomp = sSpellMgr->AssertSpellInfo(Stomp, monk->GetMap()->GetDifficultyID());
        for (TempSummon* niuzao : niuzaos)
        {
            if (!niuzao->IsAlive())
                continue;
            if (niuzao->GetSpellHistory()->HasCooldown(stomp))
                niuzao->m_Events.AddEventAtOffset([niuzao] { DoStomp(niuzao); },
                    duration_cast<Milliseconds>(niuzao->GetSpellHistory()->GetRemainingCooldown(stomp)) + 1ms);
            else
                DoStomp(niuzao);
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_blackout_kick_niuzao_stomp::HandleAfterCast);
    }
};

// 227291 - Stomp (Niuzao)
// Niuzao's attack power is the monk's (SimulationCraft niuzao_pet_t owner_coeff.ap_from_ap = 1): the creature's own attack
// power gives the stomp almost no damage, so EFFECT_0 is BonusCoefficientFromAP times the owning monk's attack power.
class spell_monk_niuzao_stomp : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& spellEffectInfo, Unit const* /*victim*/, int32& damage, int32& /*flatMod*/, float& /*pctMod*/) const
    {
        Unit* niuzao = GetCaster();
        Unit* monk = niuzao ? niuzao->GetOwner() : nullptr;
        if (!monk)
            return;
        damage = int32(monk->GetTotalAttackPowerValue(BASE_ATTACK) * spellEffectInfo.BonusCoefficientFromAP);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_monk_niuzao_stomp::CalculateDamage);
    }
};

// 115181 - Breath of Fire: Wisdom of the Wall 1272821 launches Flurry Strikes while Niuzao stands
class spell_monk_breath_of_fire_wisdom_of_the_wall : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_WISDOM_OF_THE_WALL, EFFECT_0 } });
    }

    void HandleHit()
    {
        Unit* monk = GetCaster();
        AuraEffect const* wisdom = monk->GetAuraEffect(SPELL_MONK_WISDOM_OF_THE_WALL, EFFECT_0);
        if (std::exchange(_launched, true) || !wisdom || !monk->HasAura(SPELL_MONK_INVOKE_NIUZAO, monk->GetGUID()))
            return;
        Unit* victim = monk->GetVictim();
        LaunchFlurryStrikes(monk, victim ? victim : GetHitUnit(), wisdom->GetAmountAsInt());
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_monk_breath_of_fire_wisdom_of_the_wall::HandleHit);
    }

    bool _launched = false;
};

// 115181 - Breath of Fire (Brewmaster)
// "Targets affected by Keg Smash will also burn, taking $123725o1 Fire damage and dealing $123725s2% reduced damage to you":
// an enemy hit that carries this monk's Keg Smash 121253 (or Special Delivery 196733, "drenched in brew, vulnerable to
// Breath of Fire") burns with 123725 (SimulationCraft breath_of_fire_t::impact).
class spell_monk_breath_of_fire_burn : public SpellScript
{
    static constexpr uint32 SpecialDelivery = 196733;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_BREATH_OF_FIRE_DOT, SPELL_MONK_KEG_SMASH, SpecialDelivery });
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        Unit* monk = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || !target->IsAlive())
            return;
        if (!target->HasAura(SPELL_MONK_KEG_SMASH, monk->GetGUID()) && !target->HasAura(SpecialDelivery, monk->GetGUID()))
            return;
        monk->CastSpell(target, SPELL_MONK_BREATH_OF_FIRE_DOT, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell()
        });
        TC_LOG_DEBUG("spells.monk", "Breath of Fire 123725: {} burns {}", monk->GetName(), target->GetName());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_breath_of_fire_burn::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 115181 - Breath of Fire (Brewmaster)
// Dragonfire Brew 383994 EFFECT_0 (a dummy aura): after Breath of Fire the monk breathes fire that many more times, 1.5 s
// apart, each 387621, as SimulationCraft's breath_of_fire_t::execute.
class spell_monk_breath_of_fire_dragonfire_brew : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_DRAGONFIRE_BREW_DAMAGE });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_DRAGONFIRE_BREW);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* talent = caster->GetAuraEffect(SPELL_MONK_DRAGONFIRE_BREW, EFFECT_0);
        if (!talent)
            return;
        for (int32 i = 1; i <= talent->GetAmountAsInt(); ++i)
            caster->m_Events.AddEventAtOffset([caster]
            {
                if (caster->IsAlive())
                    caster->CastSpell(caster, SPELL_MONK_DRAGONFIRE_BREW_DAMAGE, TRIGGERED_FULL_MASK);
            }, Milliseconds(1500 * i));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_breath_of_fire_dragonfire_brew::HandleAfterCast);
    }
};

// 1241059 - Celestial Infusion: the absorb takes EFFECT_1 percent of each hit, up to its total
class spell_monk_celestial_infusion : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandleAbsorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount) const
    {
        AuraEffect const* share = GetEffect(EFFECT_1);
        if (!share)
            return;
        absorbAmount = std::min<uint32>(absorbAmount, CalculatePct(dmgInfo.GetDamage(), share->GetAmount()));
    }

    void Register() override
    {
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_monk_celestial_infusion::HandleAbsorb, EFFECT_0);
    }
};

// 1262659 - Vital Flame: heals EFFECT_0 percent of the Fire or Nature damage the monk's own spells deal. The damage of its items
// and runes, and Purified Spirit 450820, heal nothing in the Warcraft Logs reference.
class spell_monk_vital_flame : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_VITAL_FLAME_HEAL });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        DamageInfo const* damage = eventInfo.GetDamageInfo();
        if (!damage)
            return false;
        SpellInfo const* spell = damage->GetSpellInfo();
        BrewmasterHealRules::FlameHit hit;
        hit.FireOrNature = (damage->GetSchoolMask() & (SPELL_SCHOOL_MASK_FIRE | SPELL_SCHOOL_MASK_NATURE)) != 0;
        hit.MonkSpell = spell && spell->SpellFamilyName == SPELLFAMILY_MONK;
        hit.PurifiedSpirit = spell && spell->Id == SPELL_MONK_PURIFIED_SPIRIT_DAMAGE;
        hit.FuelOnTheFire = spell && spell->Id == SPELL_MONK_FUEL_ON_THE_FIRE_DAMAGE;
        hit.Damage = damage->GetDamage();
        return BrewmasterHealRules::VitalFlameHeals(hit);
    }

    // A damage spell cast with TRIGGERED_DISALLOW_PROC_EVENTS (Aflame, Dragonfire Brew, Harmonic Surge) marks the monk
    // unable to proc while its own procs run, and a heal landing then cannot proc Celestial Fortune; such a heal waits for
    // the monk's next update, as retail's Vital Flame procs Celestial Fortune from every source.
    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo) const
    {
        int32 const heal = CalculatePct(int32(eventInfo.GetDamageInfo()->GetDamage()), aurEff->GetAmount());
        if (heal <= 0)
            return;
        Unit* monk = GetTarget();
        if (monk->CanProc())
        {
            monk->CastSpell(monk, SPELL_MONK_VITAL_FLAME_HEAL, CastSpellExtraArgs(aurEff).AddSpellMod(SPELLVALUE_BASE_POINT0, heal));
            return;
        }
        monk->m_Events.AddEventAtOffset([monk, heal]
        {
            if (monk->IsAlive())
                monk->CastSpell(monk, SPELL_MONK_VITAL_FLAME_HEAL, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, heal));
        }, 1ms);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_vital_flame::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_monk_vital_flame::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 216519 - Celestial Fortune: a heal on the monk, with a chance equal to its critical strike chance, heals EFFECT_0
// percent more as 216521
class spell_monk_celestial_fortune : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_CELESTIAL_FORTUNE_HEAL });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        HealInfo const* heal = eventInfo.GetHealInfo();
        if (!heal || heal->GetHeal() == 0 || heal->GetTarget() != GetTarget())
            return false;
        if (heal->GetSpellInfo() && heal->GetSpellInfo()->Id == SPELL_MONK_CELESTIAL_FORTUNE_HEAL)
            return false;
        return roll_chance(GetTarget()->GetUnitCriticalChanceDone(BASE_ATTACK));
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo) const
    {
        int32 const heal = CalculatePct(int32(eventInfo.GetHealInfo()->GetHeal()), aurEff->GetAmount());
        if (heal > 0)
            GetTarget()->CastSpell(GetTarget(), SPELL_MONK_CELESTIAL_FORTUNE_HEAL, CastSpellExtraArgs(aurEff).AddSpellMod(SPELLVALUE_BASE_POINT0, heal));
    }

    // EFFECT_1 (SPELL_AURA_MOD_ABSORB_TAKEN_PCT) has no points in the client data: absorbs on the monk grow by its critical
    // strike chance. Fitted to the Warcraft Logs reference, whose Celestial Infusion shields are 117-124 x attack power and
    // Yu'lon's Grace shields 1.7-1.8% of maximum health, (1 + versatility) x (1 + critical strike chance) times their
    // spell values. The effect ticks once a second to follow the chance.
    void CalcAbsorbTaken(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated) const
    {
        amount = GetUnitOwner()->GetUnitCriticalChanceDone(BASE_ATTACK);
        canBeRecalculated = true;
    }

    static void CalcAbsorbTakenPeriodic(AuraScript const&, AuraEffect const* /*aurEff*/, bool& isPeriodic, int32& amplitude)
    {
        isPeriodic = true;
        amplitude = 1000;
    }

    static void UpdateAbsorbTaken(AuraScript const&, AuraEffect* aurEff)
    {
        aurEff->RecalculateAmount();
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_celestial_fortune::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_monk_celestial_fortune::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_celestial_fortune::CalcAbsorbTaken, EFFECT_1, SPELL_AURA_MOD_ABSORB_TAKEN_PCT);
        DoEffectCalcPeriodic += AuraEffectCalcPeriodicFn(spell_monk_celestial_fortune::CalcAbsorbTakenPeriodic, EFFECT_1, SPELL_AURA_MOD_ABSORB_TAKEN_PCT);
        OnEffectUpdatePeriodic += AuraEffectUpdatePeriodicFn(spell_monk_celestial_fortune::UpdateAbsorbTaken, EFFECT_1, SPELL_AURA_MOD_ABSORB_TAKEN_PCT);
    }
};

// 450508 - Aspect of Harmony (spell_proc: the monk's damage and healing at hit, triggered spells included)
// A Brewmaster's own strikes and heals and Harmonic Surge count, what they trigger and periodic effects do not.
// Fills the vitality pool with EFFECT_0 (Brewmaster) or EFFECT_1 percent of damage dealt and EFFECT_2/EFFECT_3 percent of
// effective healing; Way of a Thousand Strikes 450965 adds EFFECT_0 percent for Blackout Kick, Tiger Palm and Rising Sun Kick,
// Coalescence 450529 EFFECT_2 percent for all. While 450711 is up each hit draws EFFECT_5 percent of its damage from the pool
// as 450763 on the struck enemy. With Coalescence, Keg Smash adds nothing and instead (outside 450711) draws Coalescence
// EFFECT_1 percent of its damage as 1292919. SimulationCraft's aspect_of_harmony_t accumulator_t/spender_t.
class spell_monk_aspect_of_harmony : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_5 }, { SPELL_MONK_COALESCENCE, EFFECT_2 } })
            && ValidateSpellInfo({ SPELL_MONK_ASPECT_OF_HARMONY_ACCUMULATOR, SPELL_MONK_ASPECT_OF_HARMONY_SPENDER,
                SPELL_MONK_ASPECT_OF_HARMONY_DAMAGE, SPELL_MONK_COALESCENCE_DAMAGE, SPELL_MONK_WAY_OF_A_THOUSAND_STRIKES });
    }

    static bool IsOwnResidual(uint32 spellId)
    {
        return spellId == SPELL_MONK_ASPECT_OF_HARMONY_DAMAGE || spellId == SPELL_MONK_COALESCENCE_DAMAGE
            || spellId == SPELL_MONK_PURIFIED_SPIRIT_DAMAGE || spellId == SPELL_MONK_STAGGER_DAMAGE_AURA;
    }

    SpellEffectValue EffectPct(SpellEffIndex index) const
    {
        AuraEffect const* effect = GetEffect(index);
        return effect ? effect->GetAmount() : 0.0;
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        Unit* monk = GetTarget();
        bool const brewmaster = monk->HasAura(SPELL_MONK_BREWMASTER_MONK);
        SpellInfo const* spell = eventInfo.GetSpellInfo();
        uint32 const spellId = spell ? spell->Id : 0;
        if (IsOwnResidual(spellId))
            return;
        Spell const* cast = eventInfo.GetProcSpell();
        if (brewmaster && !SpellDamageRules::FillsVitality(cast != nullptr, cast && cast->IsTriggered(), spellId == SPELL_MONK_HARMONIC_SURGE_DAMAGE, !spell))
            return;

        SpellEffectValue amount = 0.0;
        Unit* victim = nullptr;
        bool damage = false;
        if (DamageInfo const* damageInfo = eventInfo.GetDamageInfo(); damageInfo && damageInfo->GetVictim() != monk)
        {
            amount = SpellEffectValue(damageInfo->GetDamage()) + damageInfo->GetAbsorb();
            victim = damageInfo->GetVictim();
            damage = true;
        }
        else if (HealInfo const* healInfo = eventInfo.GetHealInfo())
            amount = healInfo->GetEffectiveHeal();
        if (amount <= 0.0)
            return;

        SpellEffectValue const pool = GetVitality(monk);
        bool const coalescence = monk->HasAura(SPELL_MONK_COALESCENCE);
        if (monk->HasAura(SPELL_MONK_ASPECT_OF_HARMONY_SPENDER))
        {
            // Brewmaster draws on damage only
            if (!damage || !brewmaster || pool <= 0.0)
                return;
            SpellEffectValue const draw = std::min(pool, CalculatePct(amount, EffectPct(EFFECT_5)));
            ApplyResidualPeriodic(monk, victim, SPELL_MONK_ASPECT_OF_HARMONY_DAMAGE, draw);
            SetVitality(monk, pool - draw);
            if (pool - draw <= 0.0)
                monk->RemoveAurasDueToSpell(SPELL_MONK_ASPECT_OF_HARMONY_SPENDER);
            return;
        }

        if (coalescence && spellId == SPELL_MONK_KEG_SMASH)
        {
            if (!damage || pool <= 0.0)
                return;
            SpellEffectValue const pct = sSpellMgr->AssertSpellInfo(SPELL_MONK_COALESCENCE, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValue(monk);
            SpellEffectValue const draw = std::min(pool, CalculatePct(amount, pct));
            ApplyResidualPeriodic(monk, victim, SPELL_MONK_COALESCENCE_DAMAGE, draw);
            SetVitality(monk, pool - draw);
            return;
        }

        SpellEffectValue pct = EffectPct(damage ? (brewmaster ? EFFECT_0 : EFFECT_1) : (brewmaster ? EFFECT_2 : EFFECT_3));
        if (spellId == SPELL_MONK_BREWMASTER_BLACKOUT_KICK || spellId == SPELL_MONK_TIGER_PALM || spellId == SPELL_MONK_RISING_SUN_KICK_DAMAGE)
            if (AuraEffect const* thousandStrikes = monk->GetAuraEffect(SPELL_MONK_WAY_OF_A_THOUSAND_STRIKES, EFFECT_0))
                AddPct(pct, thousandStrikes->GetAmount());
        if (AuraEffect const* coalescenceBonus = monk->GetAuraEffect(SPELL_MONK_COALESCENCE, EFFECT_2))
            AddPct(pct, coalescenceBonus->GetAmount());
        SetVitality(monk, pool + CalculatePct(amount, pct));
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_MONK_ASPECT_OF_HARMONY_ACCUMULATOR);
        GetTarget()->RemoveAurasDueToSpell(SPELL_MONK_ASPECT_OF_HARMONY_SPENDER);
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_monk_aspect_of_harmony::HandleProc);
        AfterEffectRemove += AuraEffectRemoveFn(spell_monk_aspect_of_harmony::HandleRemove, EFFECT_4, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 450820 - Purified Spirit (damage): ExpelPurifiedSpirit casts it once per enemy in combat with that enemy's share; the
// spell's own area (every enemy within 40 yd of the monk, idle creatures and critters included) is narrowed to the enemy
// the cast names, so an idle pack in range is not pulled and each enemy carries only its own share.
class spell_monk_residual_single_target : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        ObjectGuid const* named = std::any_cast<ObjectGuid>(&GetSpell()->m_customArg);
        targets.remove_if([named](WorldObject const* target) { return !named || target->GetGUID() != *named; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_residual_single_target::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 450711 - Aspect of Harmony (the draw): when it ends, Purified Spirit 450867 expels what is left
class spell_monk_aspect_of_harmony_spender : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        ExpelPurifiedSpirit(GetTarget());
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_monk_aspect_of_harmony_spender::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 322507 - Celestial Brew, 1241059 - Celestial Infusion: Aspect of Harmony starts drawing (450711); Harmonic Surge 1270958
// grants EFFECT_4 (Brewmaster) or EFFECT_5 charges of Potential Energy, as SimulationCraft's absorb_brew_t::execute.
class spell_monk_celestial_brew_master_of_harmony : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_HARMONIC_SURGE, EFFECT_6 } })
            && ValidateSpellInfo({ SPELL_MONK_POTENTIAL_ENERGY_BUFF, SPELL_MONK_ASPECT_OF_HARMONY_SPENDER });
    }

    void HandleAfterCast() const
    {
        Unit* monk = GetCaster();
        StartAspectOfHarmonySpender(monk);
        if (Aura const* surge = monk->GetAura(SPELL_MONK_HARMONIC_SURGE))
            if (AuraEffect const* charges = surge->GetEffect(monk->HasAura(SPELL_MONK_BREWMASTER_MONK) ? EFFECT_4 : EFFECT_5))
                GrantPotentialEnergy(monk, charges->GetAmountAsInt());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_celestial_brew_master_of_harmony::HandleAfterCast);
    }
};

// 116670 - Vivify, 399491 - Sheilun's Gift: Vivacious Vivification 392883 heals EFFECT_1 percent more
class spell_monk_vivacious_vivification_heal : public SpellScript
{
    static constexpr uint32 VivaciousVivification = 392883;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { VivaciousVivification, EFFECT_1 } });
    }

    void CalcBonus(SpellEffectInfo const& /*effInfo*/, Unit const* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (AuraEffect const* vivacious = GetCaster()->GetAuraEffect(VivaciousVivification, EFFECT_1))
            AddPct(pctMod, vivacious->GetAmount());
    }

    void Register() override
    {
        CalcHealing += SpellCalcHealingFn(spell_monk_vivacious_vivification_heal::CalcBonus);
    }
};

// 116670 - Vivify: spends Potential Energy on a Harmonic Surge at the monk's victim
class spell_monk_vivify_harmonic_surge : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_HARMONIC_SURGE);
    }

    void HandleAfterCast() const
    {
        Unit* monk = GetCaster();
        if (Unit* victim = monk->GetVictim())
            TriggerHarmonicSurge(monk, victim, GetSpell());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_vivify_harmonic_surge::HandleAfterCast);
    }
};

// 1271011 - Harmonic Surge: EFFECT_0 strikes the target, EFFECT_1 the other enemies around it (reduced above Harmonic Surge
// EFFECT_6 targets by sqrt(N0/N)); both deal Harmonic Surge EFFECT_0 (Brewmaster) or EFFECT_1 percent per Potential Energy
// charge spent (the cast's custom argument), as SimulationCraft's harmonic_surge_t::impact_t.
class spell_monk_harmonic_surge_damage : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 }, { SPELL_MONK_HARMONIC_SURGE, EFFECT_6 } });
    }

    void FilterOthers(std::list<WorldObject*>& targets)
    {
        if (Unit* primary = GetExplTargetUnit())
            targets.remove(primary);
        _others = targets.size();
    }

    void CalcSurge(SpellEffectInfo const& effInfo, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit* monk = GetCaster();
        int32 charges = 1;
        if (int32 const* arg = std::any_cast<int32>(&GetSpell()->m_customArg))
            charges = *arg;
        SpellInfo const* talent = sSpellMgr->AssertSpellInfo(SPELL_MONK_HARMONIC_SURGE, DIFFICULTY_NONE);
        float const pct = float(talent->GetEffect(monk->HasAura(SPELL_MONK_BREWMASTER_MONK) ? EFFECT_0 : EFFECT_1).CalcValue(monk));
        pctMod *= pct / 100.0f * float(charges);
        int32 const fullTargets = talent->GetEffect(EFFECT_6).CalcValue(monk);
        if (effInfo.EffectIndex == EFFECT_1 && fullTargets > 0 && _others > size_t(fullTargets))
            pctMod *= std::sqrt(float(fullTargets) / float(_others));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_harmonic_surge_damage::FilterOthers, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
        CalcDamage += SpellCalcDamageFn(spell_monk_harmonic_surge_damage::CalcSurge);
    }

    size_t _others = 0;
};

// 1271045 - Harmonic Surge (heal): up to EFFECT_1 injured allies, the most injured first, healed for Harmonic Surge EFFECT_2
// (Brewmaster) or EFFECT_3 percent per Potential Energy charge spent.
class spell_monk_harmonic_surge_heal : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 }, { SPELL_MONK_HARMONIC_SURGE, EFFECT_3 } });
    }

    void FilterAllies(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target)
        {
            Unit* unit = target->ToUnit();
            return !unit || unit->IsFullHealth();
        });
        targets.sort([](WorldObject const* a, WorldObject const* b) { return a->ToUnit()->GetHealthPct() < b->ToUnit()->GetHealthPct(); });
        int32 const count = GetEffectInfo(EFFECT_1).CalcValue(GetCaster());
        if (count > 0 && targets.size() > size_t(count))
            targets.resize(count);
    }

    void CalcSurge(SpellEffectInfo const& /*effInfo*/, Unit const* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit* monk = GetCaster();
        int32 charges = 1;
        if (int32 const* arg = std::any_cast<int32>(&GetSpell()->m_customArg))
            charges = *arg;
        SpellInfo const* talent = sSpellMgr->AssertSpellInfo(SPELL_MONK_HARMONIC_SURGE, DIFFICULTY_NONE);
        pctMod *= float(talent->GetEffect(monk->HasAura(SPELL_MONK_BREWMASTER_MONK) ? EFFECT_2 : EFFECT_3).CalcValue(monk)) / 100.0f * float(charges);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_harmonic_surge_heal::FilterAllies, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
        CalcHealing += SpellCalcHealingFn(spell_monk_harmonic_surge_heal::CalcSurge);
    }
};

// 450889 - Balanced Stratagem (spell_proc: cast phase)
// A physical ability (Blackout Kick, Keg Smash, Spinning Crane Kick, Tiger Palm) grants a stack of 451508 (the next Fire or
// Nature spell deals more) and spends 451514; a Fire or Nature spell (Breath of Fire, Chi Burst, Crackling Jade Lightning,
// Expel Harm, Vivify) grants 451514 and spends 451508, as SimulationCraft's balanced_stratagem_t allowlists. The spent buff
// leaves after the cast's hits land.
class spell_monk_balanced_stratagem : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_BALANCED_STRATAGEM_MAGIC, SPELL_MONK_BALANCED_STRATAGEM_PHYSICAL });
    }

    static bool IsPhysical(uint32 spellId)
    {
        switch (spellId)
        {
            case SPELL_MONK_BLACKOUT_KICK:
            case SPELL_MONK_BREWMASTER_BLACKOUT_KICK:
            case SPELL_MONK_KEG_SMASH:
            case SPELL_MONK_SPINNING_CRANE_KICK:
            case SPELL_MONK_TIGER_PALM:
                return true;
            default:
                return false;
        }
    }

    static bool IsElemental(uint32 spellId)
    {
        switch (spellId)
        {
            case SPELL_MONK_BREATH_OF_FIRE_BREWMASTER:
            case SPELL_MONK_CHI_BURST:
            case SPELL_MONK_CRACKLING_JADE_LIGHTNING_CHANNEL:
            case SPELL_MONK_EXPEL_HARM:
            case SPELL_MONK_SOOTHING_MIST:
            case SPELL_MONK_VIVIFY:
                return true;
            default:
                return false;
        }
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spell = eventInfo.GetSpellInfo();
        return spell && (IsPhysical(spell->Id) || IsElemental(spell->Id));
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        Unit* monk = GetTarget();
        bool const physical = IsPhysical(eventInfo.GetSpellInfo()->Id);
        uint32 const granted = physical ? SPELL_MONK_BALANCED_STRATAGEM_MAGIC : SPELL_MONK_BALANCED_STRATAGEM_PHYSICAL;
        uint32 const spent = physical ? SPELL_MONK_BALANCED_STRATAGEM_PHYSICAL : SPELL_MONK_BALANCED_STRATAGEM_MAGIC;
        if (Aura* buff = monk->GetAura(granted))
        {
            buff->ModStackAmount(1);
            buff->RefreshDuration();
        }
        else
            monk->CastSpell(monk, granted, TRIGGERED_FULL_MASK);
        if (Aura const* buff = monk->GetAura(spent))
        {
            int32 const stacks = buff->GetStackAmount();
            monk->m_Events.AddEventAtOffset([monk, spent, stacks]
            {
                if (Aura* current = monk->GetAura(spent))
                    current->ModStackAmount(-stacks);
            }, 600ms);
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_balanced_stratagem::CheckProc);
        OnProc += AuraProcFn(spell_monk_balanced_stratagem::HandleProc);
    }
};

// 115399 - Black Ox Brew: the client spell only refills Energy; the cast also refills every Purifying Brew charge and grants
// one charge of Celestial Brew or Celestial Infusion (their shared charge category), as its tooltip and SimulationCraft's
// black_ox_brew_t::execute.
class spell_monk_black_ox_brew : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_PURIFYING_BREW, SPELL_MONK_CELESTIAL_BREW });
    }

    void HandleAfterCast() const
    {
        Unit* monk = GetCaster();
        SpellHistory* history = monk->GetSpellHistory();
        uint32 const purifyingBrew = sSpellMgr->AssertSpellInfo(SPELL_MONK_PURIFYING_BREW, DIFFICULTY_NONE)->ChargeCategoryId;
        uint32 const celestialBrew = sSpellMgr->AssertSpellInfo(SPELL_MONK_CELESTIAL_BREW, DIFFICULTY_NONE)->ChargeCategoryId;
        history->ResetCharges(purifyingBrew);
        history->RestoreCharge(celestialBrew);
        TC_LOG_DEBUG("spells.monk", "Black Ox Brew 115399: {} refills Purifying Brew ({} charges) and Celestial Brew ({} charges)",
            monk->GetName(), history->GetCharges(purifyingBrew), history->GetCharges(celestialBrew));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_black_ox_brew::HandleAfterCast);
    }
};

// 196730 - Special Delivery: only drinking a Brew tosses the keg (the client proc data fires on any helpful spell)
class spell_monk_special_delivery : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spell = eventInfo.GetSpellInfo();
        if (!spell)
            return false;
        switch (spell->Id)
        {
            case SPELL_MONK_PURIFYING_BREW:
            case SPELL_MONK_CELESTIAL_BREW:
            case SPELL_MONK_CELESTIAL_INFUSION:
            case SPELL_MONK_FORTIFYING_BREW:
            case SPELL_MONK_BLACK_OX_BREW:
                return true;
            default:
                return false;
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_special_delivery::CheckProc);
    }
};

// 196734 - Special Delivery: the keg (196732, landing as 196733) is tossed at one enemy in combat within the radius
class spell_monk_special_delivery_toss : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_SPECIAL_DELIVERY_MISSILE });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* monk = GetCaster();
        targets.remove_if([monk](WorldObject* target)
        {
            Unit* unit = target->ToUnit();
            return !unit || !unit->IsInCombat() || !monk->IsValidAttackTarget(unit);
        });
        if (Unit* victim = monk->GetVictim(); victim && std::find(targets.begin(), targets.end(), victim) != targets.end())
        {
            targets.clear();
            targets.push_back(victim);
        }
        else
            Trinity::Containers::RandomResize(targets, 1);
    }

    void HandleToss(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_MONK_SPECIAL_DELIVERY_MISSILE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_special_delivery_toss::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_monk_special_delivery_toss::HandleToss, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 386937 - Anvil and Stave (spell_proc: a dodge or a miss taken)
// Each proc reduces the Brews' cooldowns by EFFECT_0 tenths of a second, cut by EFFECT_1 percent for each additional recent attacker
// (EFFECT_2 at most). The client data does not say how long an attacker stays recent. Counting those whose attack was avoided in the last
// RecentAttacker gives a Brewmaster the brews logged ones cast; a longer time does not.
class spell_monk_anvil_and_stave : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        Unit* monk = GetTarget();
        TimePoint const now = GameTime::Now();
        std::erase_if(_avoided, [now](auto const& entry) { return now - entry.second > RecentAttacker; });
        if (Unit const* attacker = eventInfo.GetActor())
            _avoided[attacker->GetGUID()] = now;

        AuraEffect const* cut = GetEffect(EFFECT_1);
        AuraEffect const* maxCuts = GetEffect(EFFECT_2);
        ReduceBrewCooldowns(monk, SpellDamageRules::AvoidedAttackBrewSeconds(float(aurEff->GetAmount()) / 10.0f, cut ? float(cut->GetAmount()) : 0.0f,
            uint32(_avoided.size()), maxCuts ? uint32(maxCuts->GetAmount()) : 0), GetId());
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_monk_anvil_and_stave::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    static constexpr Milliseconds RecentAttacker = 500ms;

    // when each recent attacker's last avoided attack was
    std::unordered_map<ObjectGuid, TimePoint> _avoided;
};

// 455179 - Elixir of Determination: the absorb is Elixir of Determination 455139 EFFECT_1 percent of the damage the last Purifying
// Brew cleared (BrewmasterHealRules::ElixirOfDeterminationAbsorb), at least EFFECT_2 percent of maximum health, raised by what raises the
// monk's absorbs; 455180 marks the cooldown.
class spell_monk_elixir_of_determination : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_ELIXIR_OF_DETERMINATION_COOLDOWN });
    }

    SpellCastResult CheckCooldown()
    {
        return GetCaster()->HasAura(SPELL_MONK_ELIXIR_OF_DETERMINATION_COOLDOWN) ? SPELL_FAILED_DONT_REPORT : SPELL_CAST_OK;
    }

    void HandleAfterCast() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_MONK_ELIXIR_OF_DETERMINATION_COOLDOWN, TRIGGERED_FULL_MASK);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_monk_elixir_of_determination::CheckCooldown);
        AfterCast += SpellCastFn(spell_monk_elixir_of_determination::HandleAfterCast);
    }
};

class spell_monk_elixir_of_determination_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_ELIXIR_OF_DETERMINATION, EFFECT_2 } });
    }

    void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        Unit* monk = GetUnitOwner();
        SpellInfo const* talent = sSpellMgr->AssertSpellInfo(SPELL_MONK_ELIXIR_OF_DETERMINATION, DIFFICULTY_NONE);
        amount = BrewmasterHealRules::ElixirOfDeterminationAbsorb(GetBrewmasterTalentState(monk).LastPurified, talent->GetEffect(EFFECT_1).CalcValue(monk),
            monk->GetMaxHealth(), talent->GetEffect(EFFECT_2).CalcValue(monk));
        // The core applies these to the effect's own amount, before this handler replaces it.
        amount = monk->SpellAbsorbBonusDone(monk, GetSpellInfo(), int32(amount), GetEffectInfo(EFFECT_0));
        amount = monk->SpellAbsorbBonusTaken(monk, GetSpellInfo(), int32(amount));
        TC_LOG_DEBUG("spells.monk", "Elixir of Determination 455179: {} absorbs {:.0f}", monk->GetName(), amount);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_elixir_of_determination_aura::CalcAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
    }
};

// 124502 - Gift of the Ox (spell_proc: damage taken): a Healing Sphere for every maximum health of damage taken before
// absorbs and Stagger
class spell_monk_gift_of_the_ox : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_GIFT_OF_THE_OX_HEAL, SPELL_MONK_HEALING_SPHERE_COUNT, SPELL_MONK_HEALING_SPHERE_EXPIRED,
            SPELL_MONK_HEALING_SPHERE_LEFT, SPELL_MONK_HEALING_SPHERE_RIGHT });
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        DamageInfo const* damage = eventInfo.GetDamageInfo();
        if (!damage || (damage->GetSpellInfo() && damage->GetSpellInfo()->Id == SPELL_MONK_STAGGER_DAMAGE_AURA))
            return;
        Unit* monk = GetTarget();
        BrewmasterTalentState& state = GetBrewmasterTalentState(monk);
        state.GiftOfTheOxDamage += SpellEffectValue(damage->GetDamage()) + damage->GetAbsorb();
        SpellEffectValue const maxHealth = SpellEffectValue(monk->GetMaxHealth());
        if (maxHealth <= 0.0 || state.GiftOfTheOxDamage < maxHealth)
            return;
        uint32 const spheres = uint32(state.GiftOfTheOxDamage / maxHealth);
        state.GiftOfTheOxDamage -= spheres * maxHealth;
        SpawnHealingSpheres(monk, spheres);
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_monk_gift_of_the_ox::HandleProc);
    }
};

// 400629 - Spirit of the Ox (spell_proc: Blackout Kick, at the talent's own procs per minute): a Healing Sphere
class spell_monk_spirit_of_the_ox : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_GIFT_OF_THE_OX_HEAL, SPELL_MONK_HEALING_SPHERE_COUNT, SPELL_MONK_HEALING_SPHERE_EXPIRED,
            SPELL_MONK_HEALING_SPHERE_LEFT, SPELL_MONK_HEALING_SPHERE_RIGHT });
    }

    void HandleProc(ProcEventInfo& /*eventInfo*/)
    {
        SpawnHealingSpheres(GetTarget(), 1);
    }

    void Register() override
    {
        OnProc += AuraProcFn(spell_monk_spirit_of_the_ox::HandleProc);
    }
};

// 115203 - Fortifying Brew
class spell_monk_fortifying_brew : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_FORTIFYING_BREW_AURA });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_MONK_FORTIFYING_BREW_AURA, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_fortifying_brew::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 120954 - Fortifying Brew: health and damage taken are 115203's two amounts (Ironshell Brew 388814 modifies them there) and need
// the talent 388917. The Stagger amount, EFFECT_4, comes from Fortifying Brew: Determination 322960 by spell label.
class spell_monk_fortifying_brew_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_FORTIFYING_BREW_TALENT })
            && ValidateSpellEffect({ { SPELL_MONK_FORTIFYING_BREW, EFFECT_1 } });
    }

    static SpellEffectValue BrewValue(Unit* monk, SpellEffIndex effIndex)
    {
        return monk->HasAura(SPELL_MONK_FORTIFYING_BREW_TALENT)
            ? sSpellMgr->AssertSpellInfo(SPELL_MONK_FORTIFYING_BREW, DIFFICULTY_NONE)->GetEffect(effIndex).CalcValue(monk) : 0.0;
    }

    void CalcHealth(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated) const
    {
        canBeRecalculated = false;
        Unit* monk = GetUnitOwner();
        amount = CalculatePct(SpellEffectValue(monk->GetMaxHealth()), BrewValue(monk, EFFECT_0));
    }

    void CalcDamageTaken(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        amount = BrewValue(GetUnitOwner(), EFFECT_1);
    }

    // Mantra of Tenacity 451029: "Fortifying Brew applies a Chi Cocoon" for a Brewmaster, "grants $s1% Stagger" for a Mistweaver
    void HandleMantraOfTenacity(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        Unit* monk = GetTarget();
        if (monk->HasAura(SPELL_MONK_MANTRA_OF_TENACITY) && monk->HasAura(SPELL_MONK_BREWMASTER_MONK))
            monk->CastSpell(monk, SPELL_MONK_MANTRA_OF_TENACITY_CHI_COCOON, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = aurEff
            });
    }

    // The absorb has no amount of its own: it holds for the whole aura and staggers for a Mistweaver
    void Absorb(AuraEffect* aurEff, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        PreventDefaultAction();
        absorbAmount = 0;

        Unit* monk = GetTarget();
        AuraEffect const* mantra = monk->GetAuraEffect(SPELL_MONK_MANTRA_OF_TENACITY, EFFECT_0);
        if (!mantra || !monk->HasAura(SPELL_MONK_MISTWEAVER_MONK))
            return;

        if (SpellInfo const* spellInfo = dmgInfo.GetSpellInfo())
            if (spellInfo->Id == SPELL_MONK_STAGGER_DAMAGE_AURA)
                return;

        uint32 const staggered = uint32(CalculatePct(SpellEffectValue(dmgInfo.GetDamage()), mantra->GetAmount()));
        if (!staggered)
            return;

        dmgInfo.AbsorbDamage(staggered);
        BotAI::NoteAbsorbPart(monk, aurEff->GetId(), staggered);
        AddAndRefreshStagger(monk, float(staggered));
        TC_LOG_DEBUG("spells.monk", "Mantra of Tenacity 451029: {} staggers {}, {} left of the hit", monk->GetName(), staggered, dmgInfo.GetDamage());
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_fortifying_brew_aura::CalcHealth, EFFECT_0, SPELL_AURA_MOD_INCREASE_HEALTH);
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_fortifying_brew_aura::CalcDamageTaken, EFFECT_1, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN);
        AfterEffectApply += AuraEffectApplyFn(spell_monk_fortifying_brew_aura::HandleMantraOfTenacity, EFFECT_0, SPELL_AURA_MOD_INCREASE_HEALTH, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_monk_fortifying_brew_aura::Absorb, EFFECT_6);
    }
};

// 451299 - Chi Cocoon (Mantra of Tenacity): $s2% of the monk's maximum health, raised by versatility
class spell_monk_mantra_of_tenacity_chi_cocoon : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated) const
    {
        canBeRecalculated = false;
        Unit* monk = GetUnitOwner();
        amount = CalculatePct(SpellEffectValue(monk->GetMaxHealth()), GetEffectInfo(EFFECT_1).CalcValue(monk));
        if (Player const* player = monk->ToPlayer())
            AddPct(amount, player->GetRatingBonusValue(CR_VERSATILITY_HEALING_DONE) + player->GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY));
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_mantra_of_tenacity_chi_cocoon::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
    }
};

// 1241059 - Celestial Infusion, 322507 - Celestial Brew, 115203 - Fortifying Brew: Bring Me Another 1265141 taps a fresh keg
// on the cast, a Refreshing Drink 1265140 on the monk and nearby allies (the spell's own area and target cap) and an Empty
// Barrel 1265307 (SimulationCraft's bring_me_another_3 callback).
class spell_monk_bring_me_another_drink : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_REFRESHING_DRINK, SPELL_MONK_EMPTY_BARREL_BUFF });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_BRING_ME_ANOTHER_DRINK);
    }

    void HandleAfterCast() const
    {
        Unit* monk = GetCaster();
        monk->CastSpell(monk, SPELL_MONK_REFRESHING_DRINK, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
        monk->CastSpell(monk, SPELL_MONK_EMPTY_BARREL_BUFF, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
        TC_LOG_DEBUG("spells.monk", "Bring Me Another 1265141: {} {} taps a Refreshing Drink and an Empty Barrel", monk->GetName(), GetSpellInfo()->Id);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_bring_me_another_drink::HandleAfterCast);
    }
};

// 1265129 - Bring Me Another: "Drinking a Brew has a $H% chance to leave you with an Empty Barrel". The client data procs it on
// every successful cast; only the Brews count (SimulationCraft's bring_me_another_1 callback).
class spell_monk_bring_me_another_barrel : public AuraScript
{
    static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;
        switch (spellInfo->Id)
        {
            case SPELL_MONK_PURIFYING_BREW:
            case SPELL_MONK_CELESTIAL_BREW:
            case SPELL_MONK_CELESTIAL_INFUSION:
            case SPELL_MONK_FORTIFYING_BREW:
            case SPELL_MONK_BLACK_OX_BREW:
                return true;
            default:
                return false;
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_bring_me_another_barrel::CheckProc);
    }
};

// 1265307 - Empty Barrel: with Bring Me Another 1265138 ("Gaining an Empty Barrel resets the cooldown of Keg Smash", a talent
// with no proc or trigger effect) every gain of the barrel, a refresh included, gives Keg Smash a charge back, as
// SimulationCraft's empty_barrel_buff_t::trigger.
class spell_monk_empty_barrel_keg_reset : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_BRING_ME_ANOTHER_KEG, SPELL_MONK_KEG_SMASH });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_BRING_ME_ANOTHER_KEG);
    }

    void HandleAfterCast() const
    {
        Unit* monk = GetCaster();
        SpellInfo const* kegSmash = sSpellMgr->AssertSpellInfo(SPELL_MONK_KEG_SMASH, DIFFICULTY_NONE);
        SpellHistory* history = monk->GetSpellHistory();
        int32 const before = history->GetCharges(kegSmash->ChargeCategoryId);
        history->RestoreCharge(kegSmash->ChargeCategoryId);
        TC_LOG_DEBUG("spells.monk", "Bring Me Another 1265138: {} gains an Empty Barrel, Keg Smash 121253 charges {} -> {} of {}",
            monk->GetName(), before, history->GetCharges(kegSmash->ChargeCategoryId), history->GetMaxCharges(kegSmash->ChargeCategoryId));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_empty_barrel_keg_reset::HandleAfterCast);
    }
};

// 1265140 - Refreshing Drink: the first damage taken drinks it, the monk's heal over time 1265145 on its holder (spell_proc
// charge 1 ends the aura).
class spell_monk_refreshing_drink : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_REFRESHING_DRINK_HEAL });
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        Unit* target = GetTarget();
        Unit* caster = GetCaster();
        if (!caster)
            caster = target;
        caster->CastSpell(target, SPELL_MONK_REFRESHING_DRINK_HEAL, TRIGGERED_FULL_MASK);
        TC_LOG_DEBUG("spells.monk", "Refreshing Drink 1265140: {} drinks ({}'s)", target->GetName(), caster->GetName());
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_monk_refreshing_drink::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 322101 - Expel Harm: takes every Healing Sphere that lies, then heals; the nearest enemy takes EFFECT_1 percent of all of it
// (overhealing included) as 115129
class spell_monk_expel_harm_brewmaster : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } }) && ValidateSpellInfo({ SPELL_MONK_EXPEL_HARM_DAMAGE });
    }

    void TakeSpheres()
    {
        BrewmasterTalentState& state = GetBrewmasterTalentState(GetCaster());
        state.ExpelHarmHealed = 0.0;
        _spheres = state.Spheres.size();
        for (ObjectGuid const& sphere : std::vector<ObjectGuid>(state.Spheres))
            TakeHealingSphere(GetCaster(), sphere, SPELL_MONK_GIFT_OF_THE_OX_HEAL, true);
    }

    void CalcStrengthOfSpirit(SpellEffectInfo const& /*effInfo*/, Unit const* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        ApplyStrengthOfSpirit(GetCaster(), pctMod);
    }

    void DealDamage() const
    {
        Unit* monk = GetCaster();
        SpellEffectValue const own = IsHitCrit() ? Unit::SpellCriticalHealingBonus(monk, GetSpellInfo(), GetHitHeal(), nullptr) : GetHitHeal();
        SpellEffectValue const healed = own + GetBrewmasterTalentState(monk).ExpelHarmHealed;
        int32 const damage = int32(CalculatePct(healed, GetEffectInfo(EFFECT_1).CalcValue(monk)));
        TC_LOG_DEBUG("spells.monk", "Expel Harm 322101: {} takes {} Healing Sphere(s), heals {:.0f} in all, deals {}", monk->GetName(), _spheres, healed, damage);
        TriggerTranquilSpirit(monk);
        if (damage > 0)
            monk->CastSpell(monk, SPELL_MONK_EXPEL_HARM_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()).SetCustomArg(damage));
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_monk_expel_harm_brewmaster::TakeSpheres);
        CalcHealing += SpellCalcHealingFn(spell_monk_expel_harm_brewmaster::CalcStrengthOfSpirit);
        OnHit += SpellHitFn(spell_monk_expel_harm_brewmaster::DealDamage);
    }

    std::size_t _spheres = 0;
};

// 115129 - Expel Harm (damage): the amount is a share of a heal, so no damage modifier of the monk applies again. It strikes the
// monk's target, else another enemy in combat, never a bystander.
class spell_monk_expel_harm_damage : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* monk = GetCaster();
        targets.remove_if([monk](WorldObject* target)
        {
            Unit const* unit = target->ToUnit();
            return !unit || !unit->IsInCombatWith(monk);
        });
        Unit* victim = monk->GetVictim();
        if (victim && std::ranges::find(targets, victim) != targets.end())
            targets.remove_if([victim](WorldObject* target) { return target != victim; });
        else if (targets.size() > 1)
            Trinity::Containers::RandomResize(targets, 1);
    }

    void SetAmount(SpellEffIndex /*effIndex*/)
    {
        if (int32 const* amount = std::any_cast<int32>(&GetSpell()->m_customArg))
            SetHitDamage(*amount);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_expel_harm_damage::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_monk_expel_harm_damage::SetAmount, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 123986 - Chi Burst: the torrent travels Chi Burst 460485 EFFECT_0 yards ahead; every enemy in that line takes 148135 and
// the monk and every ally in it are healed by 130654, both reduced above EFFECT_0 targets by sqrt(N0/N). The area triggers
// 1315/1316 have no server behaviour, so the line is resolved at cast. Both are spheres of radius 5 that start on the monk,
// so every unit within that radius of the monk is in the path too, whichever side of the monk it stands on.
class spell_monk_chi_burst : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 }, { SPELL_MONK_CHI_BURST_RANGE, EFFECT_0 } })
            && ValidateSpellInfo({ SPELL_MONK_CHI_BURST_DAMAGE, SPELL_MONK_CHI_BURST_HEAL });
    }

    void PreventAreaTrigger(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
    }

    static constexpr float ChiBurstRadius = 5.0f;

    void HandleAfterCast() const
    {
        Unit* monk = GetCaster();
        float const range = float(sSpellMgr->AssertSpellInfo(SPELL_MONK_CHI_BURST_RANGE, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValue(monk));
        int32 const fullTargets = GetEffectInfo(EFFECT_0).CalcValue(monk);
        std::list<Unit*> units;
        Trinity::AnyUnitInObjectRangeCheck check(monk, range + monk->GetCombatReach());
        Trinity::UnitListSearcher searcher(monk, units, check);
        Cell::VisitAllObjects(monk, searcher, range + monk->GetCombatReach());
        std::vector<Unit*> enemies;
        std::vector<Unit*> allies{ monk };
        for (Unit* unit : units)
        {
            if (unit == monk)
                continue;
            if (monk->GetExactDist2d(unit) > ChiBurstRadius + unit->GetCombatReach() && !monk->HasInLine(unit, unit->GetCombatReach() + 2.5f, monk->GetCombatReach()))
                continue;
            if (unit->IsInCombat() && monk->IsValidAttackTarget(unit))
                enemies.push_back(unit);
            else if (monk->IsValidAssistTarget(unit) && unit->IsPlayer())
                allies.push_back(unit);
        }
        auto scale = [fullTargets](size_t count) { return count > size_t(fullTargets) && fullTargets > 0 ? int32(100.0f * std::sqrt(float(fullTargets) / float(count))) : 100; };
        int32 const damagePct = scale(enemies.size());
        int32 const healPct = scale(allies.size());
        for (Unit* enemy : enemies)
            monk->CastSpell(enemy, SPELL_MONK_CHI_BURST_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()).SetCustomArg(damagePct));
        for (Unit* ally : allies)
            monk->CastSpell(ally, SPELL_MONK_CHI_BURST_HEAL, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()).SetCustomArg(healPct));
        TC_LOG_DEBUG("spells.monk", "Chi Burst 123986: {} strikes {} enemies ({}%), heals {} allies ({}%)", monk->GetName(), enemies.size(), damagePct, allies.size(), healPct);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_monk_chi_burst::PreventAreaTrigger, EFFECT_0, SPELL_EFFECT_CREATE_AREATRIGGER);
        OnEffectHit += SpellEffectFn(spell_monk_chi_burst::PreventAreaTrigger, EFFECT_1, SPELL_EFFECT_CREATE_AREATRIGGER);
        AfterCast += SpellCastFn(spell_monk_chi_burst::HandleAfterCast);
    }
};

// 148135 - Chi Burst (damage), 130654 - Chi Burst (heal): the percent the cast passed for the targets in the line
static void ScaleChiBurst(Spell const* spell, float& pctMod)
{
    if (int32 const* pct = std::any_cast<int32>(&spell->m_customArg))
        pctMod *= float(*pct) / 100.0f;
}

class spell_monk_chi_burst_damage : public SpellScript
{
    void Scale(SpellEffectInfo const& /*effInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        ScaleChiBurst(GetSpell(), pctMod);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_monk_chi_burst_damage::Scale);
    }
};

class spell_monk_chi_burst_heal : public SpellScript
{
    void Scale(SpellEffectInfo const& /*effInfo*/, Unit const* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        ScaleChiBurst(GetSpell(), pctMod);
    }

    void Register() override
    {
        CalcHealing += SpellCalcHealingFn(spell_monk_chi_burst_heal::Scale);
    }
};

// 718 - Ring of Peace (area trigger of 116844): an enemy that enters is knocked out of the ring by 142895
struct at_monk_ring_of_peace : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || !caster->IsValidAttackTarget(unit))
            return;
        caster->CastSpell(at->GetPosition(), SPELL_MONK_RING_OF_PEACE_KNOCKBACK, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }
};

// 451253 - Mantra of Purity: the absorb only takes damage that Stagger would pool (spell_monk_stagger spends it), never a
// hit directly. Its size is Mantra of Purity 451036 EFFECT_2 percent of attack power (proposed: the client tooltip
// variable $<value> is not in the client data this tree reads).
class spell_monk_mantra_of_purity_absorb : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_MANTRA_OF_PURITY, EFFECT_2 } });
    }

    void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/)
    {
        Unit* monk = GetUnitOwner();
        SpellEffectValue const pct = sSpellMgr->AssertSpellInfo(SPELL_MONK_MANTRA_OF_PURITY, DIFFICULTY_NONE)->GetEffect(EFFECT_2).CalcValue(monk);
        amount = CalculatePct(SpellEffectValue(monk->GetTotalAttackPowerValue(BASE_ATTACK)), pct);
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& /*dmgInfo*/, uint32& absorbAmount)
    {
        PreventDefaultAction();
        absorbAmount = 0;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_mantra_of_purity_absorb::CalcAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_monk_mantra_of_purity_absorb::Absorb, EFFECT_0);
    }
};

// 450569 - Flow of Chi: EFFECT_4 (periodic dummy, 1 s) keeps the bonus of the monk's health band - above EFFECT_0 percent
// 450574 (speed), between EFFECT_1 and EFFECT_0 450572 (damage taken), below EFFECT_1 450571 (healing taken); the
// EFFECT_0..3 health triggers only remove the bonus of the band left.
class spell_monk_flow_of_chi : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_4 } })
            && ValidateSpellInfo({ SPELL_MONK_FLOW_OF_CHI_SPEED, SPELL_MONK_FLOW_OF_CHI_DAMAGE_REDUCTION, SPELL_MONK_FLOW_OF_CHI_HEALING });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* monk = GetTarget();
        AuraEffect const* high = GetEffect(EFFECT_0);
        AuraEffect const* low = GetEffect(EFFECT_1);
        if (!high || !low)
            return;
        float const pct = monk->GetHealthPct();
        uint32 const wanted = pct > high->GetAmount() ? SPELL_MONK_FLOW_OF_CHI_SPEED
            : pct >= low->GetAmount() ? SPELL_MONK_FLOW_OF_CHI_DAMAGE_REDUCTION : SPELL_MONK_FLOW_OF_CHI_HEALING;
        for (uint32 bonus : { SPELL_MONK_FLOW_OF_CHI_SPEED, SPELL_MONK_FLOW_OF_CHI_DAMAGE_REDUCTION, SPELL_MONK_FLOW_OF_CHI_HEALING })
            if (bonus != wanted)
                monk->RemoveAurasDueToSpell(bonus, monk->GetGUID());
        if (!monk->HasAura(wanted, monk->GetGUID()))
            monk->CastSpell(monk, wanted, TRIGGERED_FULL_MASK);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        for (uint32 bonus : { SPELL_MONK_FLOW_OF_CHI_SPEED, SPELL_MONK_FLOW_OF_CHI_DAMAGE_REDUCTION, SPELL_MONK_FLOW_OF_CHI_HEALING })
            GetTarget()->RemoveAurasDueToSpell(bonus, GetTarget()->GetGUID());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_flow_of_chi::HandlePeriodic, EFFECT_4, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_monk_flow_of_chi::HandleRemove, EFFECT_4, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 100780 - Tiger Palm
class spell_monk_tiger_palm : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } })
            && ValidateSpellInfo({ SPELL_MONK_BREWMASTER_MONK, SPELL_MONK_PURIFYING_BREW });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_BREWMASTER_MONK);
    }

    void HandleBrewCooldowns(SpellEffIndex /*effIndex*/) const
    {
        SpellEffectValue seconds = GetEffectValue();
        // Face Palm 389942 EFFECT_2 (a dummy aura) adds milliseconds to Tiger Palm's Brew cooldown reduction
        if (AuraEffect const* facePalm = GetCaster()->GetAuraEffect(SPELL_MONK_FACE_PALM, EFFECT_2))
            seconds += facePalm->GetAmount() / 1000.0;
        ReduceBrewCooldowns(GetCaster(), seconds, GetSpellInfo()->Id);
    }

    void HandleOverwhelmingForce()
    {
        TriggerOverwhelmingForce(GetSpell(), GetCaster(), GetHitUnit(), GetHitDamage());
    }

    // Harmonic Surge 1270958: Tiger Palm spends every Potential Energy charge on a Harmonic Surge at its target
    void HandleHarmonicSurge() const
    {
        if (Unit* target = GetExplTargetUnit())
            TriggerHarmonicSurge(GetCaster(), target, GetSpell());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_tiger_palm::HandleBrewCooldowns, EFFECT_2, SPELL_EFFECT_DUMMY);
        AfterHit += SpellHitFn(spell_monk_tiger_palm::HandleOverwhelmingForce);
        AfterCast += SpellCastFn(spell_monk_tiger_palm::HandleHarmonicSurge);
    }
};

// 195630 - Elusive Brawler
class spell_monk_elusive_brawler : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_ONE_WITH_THE_WIND });
    }

    void HandleAfterProc(AuraEffect* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        Unit* owner = GetTarget();
        bool kept = false;
        if (AuraEffect const* oneWithTheWind = owner->GetAuraEffect(SPELL_MONK_ONE_WITH_THE_WIND, EFFECT_0))
            kept = roll_chance(oneWithTheWind->GetAmount());

        if (!kept)
            Remove();
    }

    void Register() override
    {
        AfterEffectProc += AuraEffectProcFn(spell_monk_elusive_brawler::HandleAfterProc, EFFECT_0, SPELL_AURA_MOD_DODGE_PERCENT);
    }
};

// 117906 - Mastery: Elusive Brawler
class spell_monk_mastery_elusive_brawler : public AuraScript
{
    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        // stacks come from auto attacks taken and from Blackout Kick: an enemy's melee ability gives none, nor does an effect
        // of the monk's own ability on itself (Tiger Palm, Keg Smash, the brews), which arrives as a melee ability taken
        if (eventInfo.GetTypeMask() & PROC_FLAG_DEAL_MELEE_ABILITY)
            return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_MONK_BREWMASTER_BLACKOUT_KICK;
        return (eventInfo.GetTypeMask() & PROC_FLAG_TAKE_MELEE_SWING) && eventInfo.GetActor() != GetTarget();
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_monk_mastery_elusive_brawler::CheckProc, EFFECT_2, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 116841 - Tiger's Lust
class spell_monk_tigers_lust : public SpellScript
{
    void HandleRemoveImpairingAuras(SpellEffIndex /*effIndex*/)
    {
        GetHitUnit()->RemoveMovementImpairingAuras(true);
    }

    // Tiger's Vigor 451041: casting Tiger's Lust reduces the remaining cooldown of Roll (and Chi Torpedo) by EFFECT_0 ms
    void HandleTigersVigor() const
    {
        Unit* caster = GetCaster();
        if (AuraEffect const* vigor = caster->GetAuraEffect(SPELL_MONK_TIGERS_VIGOR, EFFECT_0))
            for (uint32 roll : { SPELL_MONK_ROLL, SPELL_MONK_CHI_TORPEDO })
                caster->GetSpellHistory()->ModifyCooldown(roll, -Milliseconds(vigor->GetAmountAsInt()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_tigers_lust::HandleRemoveImpairingAuras, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
        AfterCast += SpellCastFn(spell_monk_tigers_lust::HandleTigersVigor);
    }
};

// Mistweaver: Renewing Mist, Enveloping Mist, Thunder Focus Tea, Mana Tea and Invigorating Mists.

namespace
{
// The caster's group members (the caster alone when it has no group) on its map, alive.
std::vector<Unit*> MistweaverGroupMembers(Unit* caster)
{
    std::vector<Unit*> members;
    Player* player = caster->ToPlayer();
    Group* group = player ? player->GetGroup() : nullptr;
    if (!group)
    {
        members.push_back(caster);
        return members;
    }

    for (GroupReference const& ref : group->GetMembers())
        if (Player* member = ref.GetSource())
            if (member->IsInMap(caster) && member->IsAlive())
                members.push_back(member);
    return members;
}

// Misty Coalescence 1268817: "Renewing Mist healing is increased by up to $s1% in proportion to its coverage on yourself and your
// allies." EFFECT_0 (300) is the most, EFFECT_1 (20) the coverage that reaches it: the bonus is EFFECT_0 x min(n, EFFECT_1) /
// EFFECT_1 % for n group members (the monk included) carrying the monk's 119611. Returns the bonus % and the member count.
std::pair<float, uint32> MistyCoalescenceBonus(Unit* caster)
{
    AuraEffect const* most = caster->GetAuraEffect(SPELL_MONK_MISTY_COALESCENCE, EFFECT_0);
    AuraEffect const* coverage = caster->GetAuraEffect(SPELL_MONK_MISTY_COALESCENCE, EFFECT_1);
    if (!most || !coverage || coverage->GetAmount() <= 0)
        return { 0.0f, 0 };

    uint32 covered = 0;
    for (Unit* member : MistweaverGroupMembers(caster))
        if (member->HasAura(SPELL_MONK_RENEWING_MIST, caster->GetGUID()))
            ++covered;

    float const full = float(coverage->GetAmount());
    return { float(most->GetAmount()) * std::min(float(covered), full) / full, covered };
}

// Alive members of the caster's group (the caster alone when it has no group) within `radius` of the caster and in its line of
// sight: the injured ones first, each part in a random order.
std::vector<Unit*> GroupMembersNearInjuredFirst(Unit* caster, float radius, uint32* injuredCount)
{
    std::vector<Unit*> injured;
    std::vector<Unit*> healthy;
    for (Unit* member : MistweaverGroupMembers(caster))
        if (caster->IsWithinDistInMap(member, radius) && caster->IsWithinLOSInMap(member))
            (member->IsFullHealth() ? healthy : injured).push_back(member);
    Trinity::Containers::RandomShuffle(injured);
    Trinity::Containers::RandomShuffle(healthy);
    if (injuredCount)
        *injuredCount = uint32(injured.size());
    injured.insert(injured.end(), healthy.begin(), healthy.end());
    return injured;
}

// Crane Style 446260: Gust of Mists 191894 on `count` distinct group members within the Crane Style radius (446264 EFFECT_0, radius
// index 23 = 40 yd). The client text names allies, not injured allies: injured members are picked first and full-health members
// fill the rest, as the core's smart heals do (Trinity::SelectRandomInjuredTargets).
uint32 CastCraneStyleGusts(Unit* caster, uint32 count, uint32 bySpell)
{
    // 446264 EFFECT_0's radius indexes are 0 and 23: the area target's (second) one is the 40 yd
    float const radius = sSpellMgr->AssertSpellInfo(SPELL_MONK_CRANE_STYLE_AREA, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcRadius(caster, SpellTargetIndex::TargetB).Max;
    uint32 injured = 0;
    std::vector<Unit*> targets = GroupMembersNearInjuredFirst(caster, radius, &injured);
    if (targets.size() > count)
        targets.resize(count);
    std::string names;
    for (Unit* target : targets)
    {
        caster->CastSpell(target, SPELL_MONK_GUST_OF_MISTS_HEAL, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        names += (names.empty() ? "" : ",") + target->GetName();
    }
    TC_LOG_INFO("spells.cast", "MonkMistweaver: Crane Style 446260 of {} after {}: Gust of Mists 191894 on {} of {} wanted ({} injured in range) [{}]",
        caster->GetName(), bySpell, targets.size(), count, injured, names);
    return uint32(targets.size());
}
}

// 115151 - Renewing Mist
// Both effects are dummies (DB2 SpellEffect: Effect 3, ImplicitTarget 21): the cast applies the heal-over-time 119611 to its
// target with the monk as the aura caster. Thunder Focus Tea's flat duration modifier (116680 EFFECT_2, class mask 0x800000)
// matches 119611, so the empowered cast lands with +10 s.
class spell_monk_renewing_mist : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_RENEWING_MIST });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), SPELL_MONK_RENEWING_MIST, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_IGNORE_CAST_TIME | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_renewing_mist::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 119611 - Renewing Mist (heal over time)
// "If Renewing Mist heals a target past maximum health, it will travel to another injured ally within $119607A2 yds"
// (119607 EFFECT_1 radius index 9 = 20 yd). When the coming tick heals past maximum health, the aura moves with its remaining
// duration to the most injured member of the caster's group within that radius that does not carry the caster's 119611.
class spell_monk_renewing_mist_hot : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_RENEWING_MIST_JUMP, EFFECT_1 } });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* caster = GetCaster();
        Unit* target = GetTarget();
        if (!caster || !caster->IsAlive() || !target->IsAlive())
            return;

        // the tick is about to heal: the same estimate AuraEffect::HandlePeriodicHealAurasTick makes before its crit roll
        int32 heal = caster->SpellHealingBonusDone(target, GetSpellInfo(), std::max(aurEff->GetAmountAsInt(), 0), DOT, aurEff->GetSpellEffectInfo(), 1, nullptr, aurEff);
        heal = target->SpellHealingBonusTaken(caster, GetSpellInfo(), heal, DOT);
        if (target->GetHealth() + uint64(std::max(heal, 0)) <= target->GetMaxHealth())
            return;

        int32 remaining = GetDuration();
        if (remaining < aurEff->GetPeriod())
            return;

        // EFFECT_1's radius indexes are 12 (100 yd, the TARGET_DEST_TARGET_ALLY target) and 9 (20 yd, the area target): $119607A2 is 20 yd
        float const radius = sSpellMgr->AssertSpellInfo(SPELL_MONK_RENEWING_MIST_JUMP, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcRadius(caster, SpellTargetIndex::TargetB).Max;
        Unit* next = nullptr;
        for (Unit* member : MistweaverGroupMembers(caster))
        {
            if (member == target || member->IsFullHealth() || !target->IsWithinDist(member, radius) || !target->IsWithinLOSInMap(member))
                continue;
            if (member->HasAura(SPELL_MONK_RENEWING_MIST, caster->GetGUID()))
                continue;
            if (!next || member->GetHealthPct() < next->GetHealthPct())
                next = member;
        }
        if (!next)
            return;

        caster->CastSpell(next, SPELL_MONK_RENEWING_MIST, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = { { SPELLVALUE_DURATION, remaining } }
        });
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Renewing Mist 119611 of {} jumps from {} (tick {} past maximum health) to {} with {} ms left",
            caster->GetName(), target->GetName(), heal, next->GetName(), remaining);
        // this tick still heals the current target; the aura expires right after it
        SetDuration(0);
    }

    // Misty Coalescence 1268817 (see MistyCoalescenceBonus): SpellHealingBonusDone runs this for the tick and for the overheal
    // estimate above, so both use the same amount.
    void CalcMistyCoalescence(AuraEffect const* /*aurEff*/, Unit* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (Unit* caster = GetCaster())
            if (float const bonus = MistyCoalescenceBonus(caster).first; bonus > 0.0f)
                AddPct(pctMod, bonus);
    }

    void LogMistyCoalescence(AuraEffect const* aurEff) const
    {
        Unit* caster = GetCaster();
        if (!caster || !caster->HasAura(SPELL_MONK_MISTY_COALESCENCE))
            return;
        auto [bonus, covered] = MistyCoalescenceBonus(caster);
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Misty Coalescence 1268817 of {}: 119611 on {} members, tick on {} +{:.0f}% (base amount {})",
            caster->GetName(), covered, GetTarget()->GetName(), bonus, aurEff->GetAmountAsInt());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_renewing_mist_hot::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_renewing_mist_hot::LogMistyCoalescence, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
        DoEffectCalcDamageAndHealing += AuraEffectCalcHealingFn(spell_monk_renewing_mist_hot::CalcMistyCoalescence, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
    }
};

// 124682 - Enveloping Mist, 274062 - Enveloping Mist (Thunder Focus Tea heal)
// EFFECT_2 of both is a direct heal on TARGET_UNIT_DEST_AREA_ALLY (radius index 48 = 60 yd) that would heal every friendly unit
// around the target, guards included. The client text gives base Enveloping Mist no direct heal and the Thunder Focus Tea cast
// "Immediately heals for $274062s1" (274062 EFFECT_0, the single-target heal): the area effect heals nobody.
class spell_monk_enveloping_mist_area : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        targets.clear();
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_enveloping_mist_area::FilterTargets, EFFECT_2, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 124682 - Enveloping Mist
// Thunder Focus Tea: "Enveloping Mist: Immediately heals for $274062s1 and is instant cast" - an empowered cast heals its
// target through 274062. The empowerment is read before the cast phase: Thunder Focus Tea drops at the finish phase.
class spell_monk_enveloping_mist : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_THUNDER_FOCUS_TEA, SPELL_MONK_ENVELOPING_MIST_TFT_HEAL });
    }

    void CheckEmpowered()
    {
        _empowered = !GetSpell()->IsTriggered() && GetCaster()->HasAura(SPELL_MONK_THUNDER_FOCUS_TEA);
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        if (!_empowered)
            return;

        GetCaster()->CastSpell(GetHitUnit(), SPELL_MONK_ENVELOPING_MIST_TFT_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_IGNORE_CAST_TIME | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_monk_enveloping_mist::CheckEmpowered);
        OnEffectHitTarget += SpellEffectFn(spell_monk_enveloping_mist::HandleHit, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }

    bool _empowered = false;
};

// 116680 - Thunder Focus Tea
// "empowering your next spell cast": the aura (CumulativeAura 1, ProcTypeMask 87056) is consumed by the first Enveloping Mist,
// Renewing Mist or Rising Sun Kick. Its spell_proc row uses the stack as the charge at the finish phase, after the empowered
// cast used the modifiers (EFFECT_2 Renewing Mist duration, EFFECT_5 Enveloping Mist cast time). EFFECT_0 (-9000, a dummy)
// is Rising Sun Kick's cooldown reduction, applied here.
class spell_monk_thunder_focus_tea : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_RISING_SUN_KICK, SPELL_MONK_ENVELOPING_MIST, SPELL_MONK_RENEWING_MIST_CAST });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;
        switch (spellInfo->Id)
        {
            case SPELL_MONK_ENVELOPING_MIST:
            case SPELL_MONK_RENEWING_MIST_CAST:
            case SPELL_MONK_RISING_SUN_KICK:
                return true;
            default:
                return false;
        }
    }

    void HandleProc(ProcEventInfo& eventInfo) const
    {
        Unit* target = GetTarget();
        uint32 spellId = eventInfo.GetSpellInfo()->Id;
        if (spellId == SPELL_MONK_RISING_SUN_KICK)
        {
            // Rising Sun Kick recovers through its charge category (SpellCategories ChargeCategory 1518: 1 charge, 10 s), so
            // ModifyCooldown on the spell is a no-op: the reduction moves the charge's recovery.
            if (AuraEffect const* cooldownMod = GetEffect(EFFECT_0))
            {
                SpellHistory* history = target->GetSpellHistory();
                uint32 const chargeCategory = sSpellMgr->AssertSpellInfo(SPELL_MONK_RISING_SUN_KICK, DIFFICULTY_NONE)->ChargeCategoryId;
                int32 const before = history->GetChargeRecoveryRemaining(chargeCategory);
                history->ModifyChargeRecoveryTime(chargeCategory, Milliseconds(cooldownMod->GetAmountAsInt()));
                TC_LOG_INFO("spells.cast", "MonkMistweaver: Thunder Focus Tea 116680 of {} Rising Sun Kick charge category {} recovery {} ms -> {} ms ({} ms), charges {}/{}",
                    target->GetName(), chargeCategory, before, history->GetChargeRecoveryRemaining(chargeCategory), cooldownMod->GetAmountAsInt(),
                    history->GetCharges(chargeCategory), history->GetMaxCharges(chargeCategory));
            }
        }

        TC_LOG_INFO("spells.cast", "MonkMistweaver: Thunder Focus Tea 116680 of {} consumed by {}", target->GetName(), spellId);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_thunder_focus_tea::CheckProc);
        OnProc += AuraProcFn(spell_monk_thunder_focus_tea::HandleProc);
    }
};

// 115869 - Mana Tea (passive)
// "For every ${$c*$s1} Mana you spend, you gain 1 stack of Mana Tea, with a chance equal to your critical strike chance to
// generate 1 extra stack." $c is the spell's own power cost (SpellPower: PowerCostPct 1, of base mana) and $s1 is EFFECT_0
// (10), so one stack per 10% of base mana spent. The spell_proc row procs once per cast (cast phase); the stacks are 115867.
class spell_monk_mana_tea_passive : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_MANA_TEA_STACKS });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        Spell const* spell = eventInfo.GetProcSpell();
        if (!spell)
            return false;
        Optional<int32> cost = spell->GetPowerTypeCostAmount(POWER_MANA);
        return cost && *cost > 0;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        Unit* target = GetTarget();
        Optional<SpellPowerCost> c = GetSpellInfo()->CalcPowerCost(POWER_MANA, false, target, GetSpellInfo()->GetSchoolMask());
        int32 const perStack = (c ? c->Amount : 0) * aurEff->GetAmountAsInt();
        if (perStack <= 0)
            return;

        _manaSpent += *eventInfo.GetProcSpell()->GetPowerTypeCostAmount(POWER_MANA);
        while (_manaSpent >= perStack)
        {
            _manaSpent -= perStack;
            uint32 stacks = 1;
            if (Player const* player = target->ToPlayer())
                if (roll_chance(float(*player->m_activePlayerData->SpellCritPercentage)))
                    ++stacks;
            for (uint32 i = 0; i < stacks; ++i)
                target->CastSpell(target, SPELL_MONK_MANA_TEA_STACKS, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });

            Aura const* tea = target->GetAura(SPELL_MONK_MANA_TEA_STACKS);
            TC_LOG_INFO("spells.cast", "MonkMistweaver: Mana Tea 115867 of {} +{} (per {} mana spent) now {} stacks",
                target->GetName(), stacks, perStack, tea ? tea->GetStackAmount() : 0);
        }
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_mana_tea_passive::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_monk_mana_tea_passive::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }

    int32 _manaSpent = 0;
};

// 115294 - Mana Tea (channel)
// "Consumes 1 stack of Mana Tea per $t1 sec to restore $s1 Mana": the channel lasts one period (500 ms) per 115867 stack
// and every EFFECT_0 energize tick consumes one stack; at 0 stacks the channel ends.
class spell_monk_mana_tea_channel : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_MONK_MANA_TEA_STACKS }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_0 } });
    }

    void SetChannelDuration()
    {
        Aura const* tea = GetCaster()->GetAura(SPELL_MONK_MANA_TEA_STACKS);
        int32 const period = GetSpellInfo()->GetEffect(EFFECT_0).ApplyAuraPeriod;
        if (tea && period > 0)
            GetSpell()->SetSpellValue({ SPELLVALUE_DURATION, int32(tea->GetStackAmount()) * period });
    }

    void Register() override
    {
        OnCast += SpellCastFn(spell_monk_mana_tea_channel::SetChannelDuration);
    }
};

class spell_monk_mana_tea_channel_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_MANA_TEA_STACKS });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* target = GetTarget();
        Aura* tea = target->GetAura(SPELL_MONK_MANA_TEA_STACKS);
        if (!tea)
        {
            PreventDefaultAction();
            SetDuration(0);
            return;
        }

        uint8 left = tea->GetStackAmount() - 1;
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Mana Tea 115294 of {} restores {} mana ({} -> {} of {}), {} stacks left",
            target->GetName(), aurEff->GetAmountAsInt(), target->GetPower(POWER_MANA),
            std::min<int64>(int64(target->GetPower(POWER_MANA)) + aurEff->GetAmountAsInt(), target->GetMaxPower(POWER_MANA)),
            target->GetMaxPower(POWER_MANA), left);
        tea->ModStackAmount(-1);
        if (!left)
            SetDuration(0);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_mana_tea_channel_aura::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_ENERGIZE);
    }
};

// 116670 - Vivify
// Invigorating Mists 274586: "Vivify heals all allies with your Renewing Mist active for $425804s1." The talent's effects are
// two dummies (no trigger spell), so Vivify casts 425804 here.
class spell_monk_invigorating_mists : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_INVIGORATING_MISTS, SPELL_MONK_INVIGORATING_MISTS_HEAL });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_INVIGORATING_MISTS);
    }

    void HandleAfterCast() const
    {
        Unit* target = GetExplTargetUnit();
        if (!target)
            target = GetCaster();
        GetCaster()->CastSpell(target, SPELL_MONK_INVIGORATING_MISTS_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_IGNORE_CAST_TIME | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_invigorating_mists::HandleAfterCast);
    }
};

// 425804 - Invigorating Mists
// EFFECT_0 heals TARGET_UNIT_DEST_AREA_ALLY (60 yd): only the caster's group members carrying the caster's 119611.
class spell_monk_invigorating_mists_heal : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_RENEWING_MIST });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        Unit* caster = GetCaster();
        Player* player = caster->ToPlayer();
        bool const grouped = player && player->GetGroup();
        targets.remove_if([caster, grouped](WorldObject const* object)
        {
            Unit const* unit = object->ToUnit();
            if (!unit || !unit->HasAura(SPELL_MONK_RENEWING_MIST, caster->GetGUID()))
                return true;
            return grouped ? !unit->IsInRaidWith(caster) : unit != caster;
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_invigorating_mists_heal::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// Mistweaver: the passives a Mistweaver has by level 31 whose effects are dummies.

// 117907 - Mastery: Gust of Mists
// "Renewing Mist and Enveloping Mist cause a gust of healing mists, instantly healing the primary target for $191894s1." EFFECT_0
// and EFFECT_1 are dummies with no trigger spell; EFFECT_2 adds the mastery-scaled bonus coefficient to 191894 (class mask word 3
// 0x4000; 191894's own coefficient is a 0.001 placeholder, so the flat modifier of 0.31185 per mastery point is the coefficient).
// The spell_proc row (hit phase) and the check below limit it to the monk's own Renewing Mist 115151 / Enveloping Mist
// 124682 cast, which hits one target: Vivify, Soothing Mist and Rising Sun Kick give no gust.
class spell_monk_mastery_gust_of_mists : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_GUST_OF_MISTS_HEAL });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        Spell const* spell = eventInfo.GetProcSpell();
        if (!spell || spell->IsTriggered() || !eventInfo.GetActionTarget())
            return false;
        uint32 const spellId = spell->GetSpellInfo()->Id;
        return spellId == SPELL_MONK_RENEWING_MIST_CAST || spellId == SPELL_MONK_ENVELOPING_MIST;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo) const
    {
        Unit* target = eventInfo.GetActionTarget();
        GetTarget()->CastSpell(target, SPELL_MONK_GUST_OF_MISTS_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Gust of Mists 191894 of {} on {} after {}", GetTarget()->GetName(), target->GetName(),
            eventInfo.GetSpellInfo()->Id);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_mastery_gust_of_mists::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_monk_mastery_gust_of_mists::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 116645 - Teachings of the Monastery
// "Tiger Palm causes your next Blackout Kick to strike an additional time dealing $228649s1 Physical damage, stacking up to
// $202090u. Blackout Kick has a $s1% chance to reset the remaining cooldown on Rising Sun Kick." The spell_proc row (hit phase,
// triggered casts too) passes Tiger Palm 100780 and Blackout Kick 100784 / 228649 hits: a Tiger Palm cast adds one 202090 stack
// (its second Way of the Crane strike adds none), the first Blackout Kick 100784 hit consumes the stacks into one 228649 strike
// per stack on that target 100 ms apart, and every Blackout Kick impact (228649 included) rolls EFFECT_0 (12%) for the reset.
class spell_monk_teachings_of_the_monastery : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_STACKS, SPELL_MONK_BLACKOUT_KICK_TEACHINGS, SPELL_MONK_RISING_SUN_KICK });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo || !eventInfo.GetActionTarget())
            return false;
        switch (spellInfo->Id)
        {
            case SPELL_MONK_TIGER_PALM:
                return eventInfo.GetProcSpell() && !eventInfo.GetProcSpell()->IsTriggered();
            case SPELL_MONK_BLACKOUT_KICK:
            case SPELL_MONK_BLACKOUT_KICK_TEACHINGS:
                return true;
            default:
                return false;
        }
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo) const
    {
        Unit* monk = GetTarget();
        Unit* victim = eventInfo.GetActionTarget();
        uint32 const spellId = eventInfo.GetSpellInfo()->Id;
        if (spellId == SPELL_MONK_TIGER_PALM)
        {
            monk->CastSpell(monk, SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_STACKS, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
            Aura const* stacks = monk->GetAura(SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_STACKS);
            TC_LOG_INFO("spells.cast", "MonkMistweaver: Teachings of the Monastery 202090 of {} now {} stacks (Tiger Palm)", monk->GetName(),
                stacks ? stacks->GetStackAmount() : 0);
            return;
        }

        if (spellId == SPELL_MONK_BLACKOUT_KICK)
        {
            if (Aura* stacks = monk->GetAura(SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_STACKS))
            {
                uint8 const count = stacks->GetStackAmount();
                stacks->Remove();
                ObjectGuid const victimGuid = victim->GetGUID();
                for (uint8 i = 0; i < count; ++i)
                {
                    monk->m_Events.AddEventAtOffset([monk, victimGuid]()
                    {
                        Unit* target = ObjectAccessor::GetUnit(*monk, victimGuid);
                        if (!target || !target->IsAlive() || !monk->IsAlive())
                            return;
                        monk->CastSpell(target, SPELL_MONK_BLACKOUT_KICK_TEACHINGS, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
                    }, Milliseconds(100 * (i + 1)));
                }
                TC_LOG_INFO("spells.cast", "MonkMistweaver: Teachings of the Monastery 202090 of {} consumed {} stacks by Blackout Kick on {}",
                    monk->GetName(), count, victim->GetName());
                // Xuen's Guidance 442687: "Teachings of the Monastery has a $s1% chance to refund a charge when consumed" (EFFECT_0 15)
                if (AuraEffect const* guidance = monk->GetAuraEffect(SPELL_MONK_XUENS_GUIDANCE, EFFECT_0))
                {
                    bool const refund = roll_chance(guidance->GetAmountAsInt());
                    if (refund)
                        monk->CastSpell(monk, SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_STACKS, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
                    Aura const* left = monk->GetAura(SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_STACKS);
                    TC_LOG_INFO("spells.cast", "MonkMistweaver: Xuen's Guidance 442687 of {}: {}% refund roll {} after {} stacks consumed, now {} stacks",
                        monk->GetName(), guidance->GetAmount(), refund ? "won" : "lost", count, left ? left->GetStackAmount() : 0);
                }
            }
        }

        // Rising Sun Kick recovers through its charge category (SpellCategories ChargeCategory 1518: 1 charge, 10 s).
        SpellHistory* history = monk->GetSpellHistory();
        uint32 const chargeCategory = sSpellMgr->AssertSpellInfo(SPELL_MONK_RISING_SUN_KICK, DIFFICULTY_NONE)->ChargeCategoryId;
        bool const onCooldown = history->HasCooldown(SPELL_MONK_RISING_SUN_KICK)
            || (chargeCategory && history->GetCharges(chargeCategory) < history->GetMaxCharges(chargeCategory));
        bool const reset = roll_chance(aurEff->GetAmount());
        if (reset && onCooldown)
        {
            history->ResetCooldown(SPELL_MONK_RISING_SUN_KICK, true);
            if (chargeCategory)
                history->ResetCharges(chargeCategory);
        }
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Teachings of the Monastery 116645 of {} Blackout Kick {} impact on {}: reset roll {} ({}%), Rising Sun Kick {}",
            monk->GetName(), spellId, victim->GetName(), reset ? "hit" : "miss", aurEff->GetAmountAsInt(),
            !onCooldown ? "ready" : reset ? "cooldown reset" : "on cooldown");
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_teachings_of_the_monastery::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_monk_teachings_of_the_monastery::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 388023 - Ancient Teachings
// "Your Tiger Palm, Blackout Kick, Rising Sun Kick, [Jadefire Stomp, ]and Crackling Jade Lightning heal up to $s2 injured allies
// within $388024A1 yds for $s1% of the damage done, split evenly among them." The spell_proc row (family mask: Tiger Palm
// 0x400, Blackout Kick 100784 / 228649 0x10 in word 0; Rising Sun Kick 185099 0x80, Crackling Jade Lightning 0x1 in word 1;
// hit phase, triggered casts too) passes the damage; 388024 carries EFFECT_0's current amount (Jadefire Teachings adds to it
// through its label) of that damage, and its script splits it over up to EFFECT_1 injured group members.
class spell_monk_ancient_teachings : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_ANCIENT_TEACHINGS_HEAL }) && ValidateSpellEffect({ { SPELL_MONK_ANCIENT_TEACHINGS, EFFECT_1 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && damageInfo->GetDamage() > 0;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo) const
    {
        Unit* monk = GetTarget();
        AuraEffect const* targets = GetEffect(EFFECT_1);
        uint32 const damage = eventInfo.GetDamageInfo()->GetDamage();
        // Emperor's Elixir 1268807: "Releases a Jadefire Stomp infront of you that transfers damage into Ancient Teachings at $s2%
        // effectiveness" - its Jadefire Stomp 1248815 (word 0 0x4000) heals for EFFECT_1 (20%) of the damage.
        float share = aurEff->GetAmount();
        if (eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_MONK_JADEFIRE_STOMP_DAMAGE)
        {
            AuraEffect const* elixir = monk->GetAuraEffect(SPELL_MONK_EMPERORS_ELIXIR, EFFECT_1);
            if (!elixir)
                return;
            share = elixir->GetAmount();
        }
        int32 const heal = int32(CalculatePct(damage, share));
        if (heal <= 0 || !targets)
            return;

        monk->CastSpell(monk, SPELL_MONK_ANCIENT_TEACHINGS_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, heal }, { SPELLVALUE_MAX_TARGETS, targets->GetAmountAsInt() } }
        });
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Ancient Teachings 388023 of {}: {} damage by {} -> 388024 heal {} ({}%) over up to {}",
            monk->GetName(), damage, eventInfo.GetSpellInfo() ? eventInfo.GetSpellInfo()->Id : 0, heal, int32(share), targets->GetAmountAsInt());
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_ancient_teachings::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_monk_ancient_teachings::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 388024 - Ancient Teachings, 389325 - Way of the Crane
// Both heal TARGET_UNIT_SRC_AREA_ALLY around the monk (radius index 23 = 40 yd) for the amount the proc passes in EFFECT_0's base
// points (SPELL_ATTR3_IGNORE_CASTER_MODIFIERS: it is already a share of the damage dealt), split evenly among up to
// SPELLVALUE_MAX_TARGETS members of the monk's group. Ancient Teachings heals "injured allies" only; Way of the Crane heals "nearby
// allies": injured members first, full-health members fill the rest (Trinity::SelectRandomInjuredTargets).
class spell_monk_damage_share_heal : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        Player* player = caster->ToPlayer();
        bool const grouped = player && player->GetGroup();
        bool const injuredOnly = GetSpellInfo()->Id == SPELL_MONK_ANCIENT_TEACHINGS_HEAL;
        targets.remove_if([caster, grouped, injuredOnly](WorldObject const* object)
        {
            Unit const* unit = object->ToUnit();
            if (!unit || !unit->IsAlive() || (injuredOnly && unit->IsFullHealth()))
                return true;
            return grouped ? !unit->IsInRaidWith(caster) : unit != caster;
        });
        if (uint32 const maxTargets = GetSpellValue()->MaxAffectedTargets; maxTargets && targets.size() > maxTargets)
        {
            Trinity::SelectRandomInjuredTargets(targets, maxTargets, true, caster);
            Trinity::Containers::RandomResize(targets, maxTargets);
        }
        _targets = uint32(targets.size());
    }

    void SplitHeal()
    {
        if (_targets > 1)
            SetHitHeal(GetHitHeal() / int32(_targets));
        _healed += GetHitHeal();
    }

    void LogTargets() const
    {
        TC_LOG_INFO("spells.cast", "MonkMistweaver: heal {} of {} for {} split over {} targets ({} each before crit and healing taken)",
            GetSpellInfo()->Id, GetCaster()->GetName(), int64(GetSpellValue()->EffectBasePoints[EFFECT_0]), _targets, _targets ? _healed / int32(_targets) : 0);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_damage_share_heal::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
        OnHit += SpellHitFn(spell_monk_damage_share_heal::SplitHeal);
        AfterCast += SpellCastFn(spell_monk_damage_share_heal::LogTargets);
    }

    uint32 _targets = 0;
    int32 _healed = 0;
};

// 446260 - Crane Style
// "Spinning Crane Kick and Blackout Kick have a chance to kick up a Gust of Mist to heal $s2 $Lally:allies; within $446264A2 yds
// for $191894s1." The spell_proc row passes Blackout Kick (word 0 0x10) and Spinning Crane Kick 107270 (word 0 0x100) hits; the
// chance is the aura's procs-per-minute (SpellProcsPerMinute 404). The Rising Sun Kick part is spell_monk_crane_style_rising_sun_kick.
class spell_monk_crane_style : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_GUST_OF_MISTS_HEAL }) && ValidateSpellEffect({ { SPELL_MONK_CRANE_STYLE_AREA, EFFECT_0 } });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo) const
    {
        CastCraneStyleGusts(GetTarget(), uint32(std::max(aurEff->GetAmountAsInt(), 0)), eventInfo.GetSpellInfo() ? eventInfo.GetSpellInfo()->Id : 0);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_monk_crane_style::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 107428 - Rising Sun Kick (Crane Style 446260)
// "Rising Sun Kick now kicks up a Gust of Mist to heal $s1 $Lally:allies; within $446264A2 yds for $191894s1." (EFFECT_0, 2):
// every cast, no chance roll.
class spell_monk_crane_style_rising_sun_kick : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_GUST_OF_MISTS_HEAL }) && ValidateSpellEffect({ { SPELL_MONK_CRANE_STYLE_AREA, EFFECT_0 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_CRANE_STYLE);
    }

    void HandleAfterCast() const
    {
        if (AuraEffect const* craneStyle = GetCaster()->GetAuraEffect(SPELL_MONK_CRANE_STYLE, EFFECT_0))
            CastCraneStyleGusts(GetCaster(), uint32(std::max(craneStyle->GetAmountAsInt(), 0)), GetSpellInfo()->Id);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_crane_style_rising_sun_kick::HandleAfterCast);
    }
};

// 100780 - Tiger Palm (Way of the Crane 388779)
// "Tiger Palms strike twice": EFFECT_2 (2) of the talent is the strike count. The monk's own Tiger Palm casts a triggered Tiger
// Palm on the same target for each strike after the first.
class spell_monk_way_of_the_crane_tiger_palm : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_WAY_OF_THE_CRANE, EFFECT_2 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_WAY_OF_THE_CRANE) && !GetSpell()->IsTriggered();
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        AuraEffect const* strikes = GetCaster()->GetAuraEffect(SPELL_MONK_WAY_OF_THE_CRANE, EFFECT_2);
        if (!strikes)
            return;
        for (int32 i = 1; i < strikes->GetAmountAsInt(); ++i)
            GetCaster()->CastSpell(GetHitUnit(), SPELL_MONK_TIGER_PALM, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_way_of_the_crane_tiger_palm::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 100784 - Blackout Kick, 228649 - Blackout Kick (Way of the Crane 388779)
// "Blackout Kicks strike an additional $s5 targets at $s6% effectiveness": EFFECT_4 adds the chain targets (a generic flat
// modifier on class mask word 0 0x10, which also covers 228649); a target other than the cast's own takes EFFECT_5 (20%).
class spell_monk_way_of_the_crane_blackout_kick : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_WAY_OF_THE_CRANE, EFFECT_5 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_WAY_OF_THE_CRANE);
    }

    void HandleHit()
    {
        AuraEffect const* effectiveness = GetCaster()->GetAuraEffect(SPELL_MONK_WAY_OF_THE_CRANE, EFFECT_5);
        if (!effectiveness || GetHitUnit() == GetExplTargetUnit())
            return;
        int32 const full = GetHitDamage();
        SetHitDamage(int32(CalculatePct(full, effectiveness->GetAmount())));
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Way of the Crane 388779 of {}: Blackout Kick {} extra target {} at {}% ({} of {})",
            GetCaster()->GetName(), GetSpellInfo()->Id, GetHitUnit()->GetName(), effectiveness->GetAmountAsInt(), GetHitDamage(), full);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_monk_way_of_the_crane_blackout_kick::HandleHit);
    }
};

// 107270 - Spinning Crane Kick (Way of the Crane 388779)
// "Spinning Crane Kick heals $s4 nearby allies for $s1% of the damage done": each 107270 pulse sums the damage it dealt and casts
// Way of the Crane 389325 (the heal that, like Ancient Teachings 388024, ignores caster modifiers) for EFFECT_0 (280%) of it on
// EFFECT_3 (1) injured group member (spell_monk_damage_share_heal).
class spell_monk_way_of_the_crane_spinning_crane_kick : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_WAY_OF_THE_CRANE_HEAL }) && ValidateSpellEffect({ { SPELL_MONK_WAY_OF_THE_CRANE, EFFECT_3 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_WAY_OF_THE_CRANE);
    }

    void SumDamage()
    {
        _damage += std::max(GetHitDamage(), 0);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        AuraEffect const* pct = caster->GetAuraEffect(SPELL_MONK_WAY_OF_THE_CRANE, EFFECT_0);
        if (!pct || _damage <= 0)
            return;
        // EFFECT_3 is a plain dummy effect (no aura): its value is read from the spell
        int32 const targets = sSpellMgr->AssertSpellInfo(SPELL_MONK_WAY_OF_THE_CRANE, DIFFICULTY_NONE)->GetEffect(EFFECT_3).CalcValueAsInt(caster);
        int32 const heal = int32(CalculatePct(_damage, pct->GetAmount()));
        caster->CastSpell(caster, SPELL_MONK_WAY_OF_THE_CRANE_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell(),
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, heal }, { SPELLVALUE_MAX_TARGETS, std::max(targets, 1) } }
        });
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Way of the Crane 388779 of {}: Spinning Crane Kick 107270 dealt {} -> 389325 heal {} ({}%)",
            caster->GetName(), _damage, heal, pct->GetAmountAsInt());
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_monk_way_of_the_crane_spinning_crane_kick::SumDamage);
        AfterCast += SpellCastFn(spell_monk_way_of_the_crane_spinning_crane_kick::HandleAfterCast);
    }

    int32 _damage = 0;
};

// 122280 - Healing Elixir
// "You consume a healing elixir when you drop below $s1% health or generate excess healing elixirs, instantly healing you for
// $428439s1% of your maximum health. You generate $s2 healing elixir every $t2 sec, stacking up to $s3 times." EFFECT_0 (40) is
// the health threshold, EFFECT_1 (a 30 s periodic dummy, 1) the elixirs generated per period, EFFECT_2 (2) the most held. The
// elixirs are counted here; the aura starts full.
class spell_monk_healing_elixir : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_MONK_HEALING_ELIXIR_HEAL }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    int32 MaxElixirs() const
    {
        AuraEffect const* most = GetEffect(EFFECT_2);
        return most ? most->GetAmountAsInt() : 0;
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        _elixirs = MaxElixirs();
    }

    void Drink(char const* why)
    {
        Unit* monk = GetTarget();
        --_elixirs;
        monk->CastSpell(monk, SPELL_MONK_HEALING_ELIXIR_HEAL, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Healing Elixir 122280 of {} consumed ({}) at {:.0f}% health, {} left", monk->GetName(), why,
            monk->GetHealthPct(), _elixirs);
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        AuraEffect const* threshold = GetEffect(EFFECT_0);
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return threshold && damageInfo && damageInfo->GetDamage() > 0 && _elixirs > 0 && GetTarget()->IsAlive()
            && GetTarget()->HealthBelowPct(threshold->GetAmountAsInt());
    }

    void HandleProc(ProcEventInfo& /*eventInfo*/)
    {
        Drink("below the health threshold");
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        _elixirs += std::max(aurEff->GetAmountAsInt(), 1);
        while (_elixirs > MaxElixirs() && GetTarget()->IsAlive())
            Drink("excess elixir");
        _elixirs = std::min(_elixirs, MaxElixirs());
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_monk_healing_elixir::HandleApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        DoCheckProc += AuraCheckProcFn(spell_monk_healing_elixir::CheckProc);
        OnProc += AuraProcFn(spell_monk_healing_elixir::HandleProc);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_healing_elixir::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }

    int32 _elixirs = 0;
};

// 1277444 - Chi Warding
// "You heal for $s1% of all magical damage taken." (EFFECT_0, 3): a magic-school damage taken casts 1277446 on the monk.
class spell_monk_chi_warding : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_CHI_WARDING_HEAL });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        return damageInfo && damageInfo->GetDamage() > 0 && (damageInfo->GetSchoolMask() & SPELL_SCHOOL_MASK_MAGIC) && GetTarget()->IsAlive();
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo) const
    {
        Unit* monk = GetTarget();
        uint32 const damage = eventInfo.GetDamageInfo()->GetDamage();
        int32 const heal = std::max(int32(CalculatePct(damage, aurEff->GetAmount())), 1);
        monk->CastSpell(monk, SPELL_MONK_CHI_WARDING_HEAL, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, heal } }
        });
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Chi Warding 1277444 of {}: {} magic damage (school mask {}) -> 1277446 heal {}", monk->GetName(),
            damage, uint32(eventInfo.GetDamageInfo()->GetSchoolMask()), heal);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_chi_warding::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_monk_chi_warding::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 1266719 - Silent Sanctuary
// "While no enemies are within $s1 yds, you heal for $1266720s1 every $t1 sec." (EFFECT_0: 15 yd, period 3 s.) A tick with no
// living hostile unit within that range casts 1266720 on the injured monk.
class spell_monk_silent_sanctuary : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_SILENT_SANCTUARY_HEAL });
    }

    void HandlePeriodic(AuraEffect const* aurEff) const
    {
        Unit* monk = GetTarget();
        if (!monk->IsAlive() || monk->IsFullHealth())
            return;

        float const range = float(aurEff->GetAmount());
        Unit* enemy = nullptr;
        auto check = [monk, range](Unit* unit)
        {
            return unit->IsAlive() && monk->IsWithinDist(unit, range) && monk->IsHostileTo(unit);
        };
        Trinity::UnitSearcher searcher(monk, enemy, check);
        Cell::VisitAllObjects(monk, searcher, range);
        if (enemy)
            return;

        monk->CastSpell(monk, SPELL_MONK_SILENT_SANCTUARY_HEAL, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK, .TriggeringAura = aurEff });
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Silent Sanctuary 1266720 of {} at {:.0f}% health, no enemy within {:.0f} yd", monk->GetName(),
            monk->GetHealthPct(), range);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_silent_sanctuary::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 450335 - Crashing Momentum
// "Targets you Roll through are snared": EFFECT_0 triggers 450334 on a successful cast (ProcTypeMask2 0x4). The core does not
// match a spell_proc family mask on a cast-successful event, so the check limits it to Roll 109132 and Chi Torpedo 115008.
class spell_monk_crashing_momentum : public AuraScript
{
    bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && (spellInfo->Id == SPELL_MONK_ROLL || spellInfo->Id == SPELL_MONK_CHI_TORPEDO);
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_monk_crashing_momentum::CheckProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// Mistweaver: the talents a Mistweaver learns at levels 33-69 from its Zygor build whose effects are dummies.

namespace
{
// Thunder Focus Tea 116680's consumers (its spell_proc row and spell_monk_thunder_focus_tea::CheckProc).
bool IsThunderFocusTeaConsumer(SpellInfo const* spellInfo)
{
    if (!spellInfo)
        return false;
    switch (spellInfo->Id)
    {
        case SPELL_MONK_ENVELOPING_MIST:
        case SPELL_MONK_RENEWING_MIST_CAST:
        case SPELL_MONK_RISING_SUN_KICK:
            return true;
        default:
            return false;
    }
}

// The charge state of a charge category for the log lines: "<charges>/<max>, <ms to the next charge> ms".
std::string ChargeState(SpellHistory const* history, uint32 chargeCategory)
{
    return Trinity::StringFormat("{}/{} charges, {} ms to the next", history->GetCharges(chargeCategory), history->GetMaxCharges(chargeCategory),
        history->GetChargeRecoveryRemaining(chargeCategory));
}

uint32 ChargeCategoryOf(uint32 spellId)
{
    return sSpellMgr->AssertSpellInfo(spellId, DIFFICULTY_NONE)->ChargeCategoryId;
}

std::string NamesOf(std::vector<Unit*> const& units)
{
    std::string names;
    for (Unit const* unit : units)
        names += (names.empty() ? "" : ",") + unit->GetName();
    return names;
}
}

// Celestial Harmony 343655 on Invoke Yu'lon 322118 or Invoke Chi-Ji 325197: Chi Cocoons 406139 on 406139 EFFECT_2 (5) members within
// 406139's EFFECT_0 area radius, the injured first, each absorbing 406139 EFFECT_1 percent of the monk's maximum health.
static void ApplyCelestialHarmonyCocoons(Unit* monk, Spell const* invoke)
{
    SpellInfo const* cocoon = sSpellMgr->AssertSpellInfo(SPELL_MONK_CHI_COCOON, DIFFICULTY_NONE);
    float const radius = cocoon->GetEffect(EFFECT_0).CalcRadius(monk, SpellTargetIndex::TargetB).Max;
    int32 const count = cocoon->GetEffect(EFFECT_2).CalcValueAsInt(monk);
    // EFFECT_1 with the monk's modifiers (Gift of the Celestials 388212 EFFECT_4: -12 on label 4551)
    int32 const pct = cocoon->GetEffect(EFFECT_1).CalcValueAsInt(monk);
    int32 const basePct = int32(cocoon->GetEffect(EFFECT_1).BasePoints);
    int32 const absorb = int32(CalculatePct(monk->GetMaxHealth(), pct));
    uint32 injured = 0;
    std::vector<Unit*> targets = GroupMembersNearInjuredFirst(monk, radius, &injured);
    if (targets.size() > uint32(std::max(count, 0)))
        targets.resize(std::max(count, 0));
    for (Unit* target : targets)
        monk->CastSpell(target, SPELL_MONK_CHI_COCOON, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = invoke,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, absorb } }
        });
    uint32 cocooned = 0;
    for (Unit* target : targets)
        if (target->HasAura(SPELL_MONK_CHI_COCOON, monk->GetGUID()))
            ++cocooned;
    TC_LOG_INFO("spells.cast", "MonkMistweaver: Celestial Harmony 343655 of {} (invoke {}): Chi Cocoon 406139 absorb {} ({}% of {} maximum health; base {}%) on {} of {} wanted within {:.0f} yd ({} injured) [{}]",
        monk->GetName(), invoke->GetSpellInfo()->Id, absorb, pct, monk->GetMaxHealth(), basePct, cocooned, count, radius, injured, NamesOf(targets));
}

// 325197 - Invoke Chi-Ji, the Red Crane
// "Summon an effigy of Chi-Ji for $d that kicks up $s2 Gust of Mists when you Blackout Kick, Rising Sun Kick, or Spinning Crane Kick,
// healing up to $343818s3 allies for ${$343819s1*$s6/100}." The summon (166949, SummonProperties 3733) has no AI and nothing applies
// 343818, the aura whose proc (ProcTypeMask 0x10010) carries the gusts and whose EFFECT_0 / EFFECT_1 give the movement-impairing
// immunity of the client text. The cast applies 343818 to the monk for the invoke's duration (25 s).
// Celestial Harmony 343655: "When activated, Yu'lon and Chi-Ji apply Chi Cocoons to $406139s3 targets within $406139r yds, absorbing
// $<newshield> damage for $406139d. Chi-Ji grants $s4 stacks of Teachings of the Monastery when invoked." 406139 EFFECT_2 (5) is the
// target count, EFFECT_1 (24) the absorb in percent of the monk's maximum health, EFFECT_0's area radius (index 23, 40 yd) the range;
// 343655 EFFECT_3 (4) the 202090 stacks.
class spell_monk_invoke_chi_ji : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_INVOKE_CHI_JI_AURA, SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_STACKS })
            && ValidateSpellEffect({ { SPELL_MONK_CHI_COCOON, EFFECT_2 }, { SPELL_MONK_CELESTIAL_HARMONY, EFFECT_3 } });
    }

    void HandleAfterCast() const
    {
        Unit* monk = GetCaster();
        // the invoke's own aura on the monk carries the modified duration (Gift of the Celestials 388212 EFFECT_1: -13 s)
        Aura const* invoke = monk->GetAura(SPELL_MONK_INVOKE_CHI_JI, monk->GetGUID());
        int32 const duration = invoke ? invoke->GetDuration() : GetSpellInfo()->GetMaxDuration();
        monk->CastSpell(monk, SPELL_MONK_INVOKE_CHI_JI_AURA, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell(),
            .SpellValueOverrides = { { SPELLVALUE_DURATION, duration } }
        });
        Aura const* chiJi = monk->GetAura(SPELL_MONK_INVOKE_CHI_JI_AURA);
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Invoke Chi-Ji 325197 of {}: 343818 {} for {} ms", monk->GetName(),
            chiJi ? "applied" : "missing", chiJi ? chiJi->GetDuration() : 0);

        if (!monk->HasAura(SPELL_MONK_CELESTIAL_HARMONY))
            return;

        ApplyCelestialHarmonyCocoons(monk, GetSpell());

        AuraEffect const* stacks = monk->GetAuraEffect(SPELL_MONK_CELESTIAL_HARMONY, EFFECT_3);
        if (!stacks || stacks->GetAmountAsInt() <= 0)
            return;
        monk->CastSpell(monk, SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_STACKS, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        if (Aura* teachings = monk->GetAura(SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_STACKS))
        {
            teachings->SetStackAmount(uint8(std::min<uint32>(stacks->GetAmountAsInt(), teachings->CalcMaxStackAmount())));
            TC_LOG_INFO("spells.cast", "MonkMistweaver: Celestial Harmony 343655 of {}: Teachings of the Monastery 202090 now {} stacks (Invoke Chi-Ji)",
                monk->GetName(), teachings->GetStackAmount());
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_invoke_chi_ji::HandleAfterCast);
    }
};

// 322118 - Invoke Yu'lon, the Jade Serpent: Celestial Harmony 343655's Chi Cocoons when Yu'lon is invoked.
class spell_monk_invoke_yulon_celestial_harmony : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_CHI_COCOON, EFFECT_2 } });
    }

    bool Load() override { return GetCaster()->HasAura(SPELL_MONK_CELESTIAL_HARMONY); }

    void HandleAfterCast() const
    {
        ApplyCelestialHarmonyCocoons(GetCaster(), GetSpell());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_invoke_yulon_celestial_harmony::HandleAfterCast);
    }
};

// 343818 - Invoke Chi-Ji, the Red Crane (the monk's aura while Chi-Ji is out)
// "Blackout Kick, Rising Sun Kick, or Spinning Crane Kick cause Chi-ji to heal the $s3 nearest allies with $325197s2 Gust of Mists for
// $343819s1." EFFECT_2 (2) is the ally count, 325197 EFFECT_1 (3) the gusts per kick. The spell_proc row passes Blackout Kick (word 0
// 0x10), Spinning Crane Kick 107270 (word 0 0x100) and Rising Sun Kick 185099 (word 1 0x80) damage; one kick is one cast: Blackout
// Kick 100784 (not the Teachings strikes 228649), the Rising Sun Kick hit and every pulse of one Spinning Crane Kick channel share
// the cast they came from, which procs once. The gusts go round the nearest allies within 343819's range.
class spell_monk_invoke_chi_ji_gusts : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_INVOKE_CHI_JI_GUST }) && ValidateSpellEffect({ { SPELL_MONK_INVOKE_CHI_JI, EFFECT_5 } })
            && ValidateSpellEffect({ { SPELL_MONK_INVOKE_CHI_JI_AURA, EFFECT_2 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        Spell const* spell = eventInfo.GetProcSpell();
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spell || !spellInfo)
            return false;
        switch (spellInfo->Id)
        {
            case SPELL_MONK_BLACKOUT_KICK:
            case SPELL_MONK_RISING_SUN_KICK_DAMAGE:
            case SPELL_MONK_SPINNING_CRANE_KICK_DAMAGE:
                break;
            default:
                return false;
        }
        ObjectGuid const kick = !spell->m_originalCastId.IsEmpty() ? spell->m_originalCastId : spell->m_castId;
        if (kick == _lastKick)
            return false;
        _lastKick = kick;
        return true;
    }

    void HandleProc(ProcEventInfo& eventInfo) const
    {
        Unit* monk = GetTarget();
        SpellInfo const* gust = sSpellMgr->AssertSpellInfo(SPELL_MONK_INVOKE_CHI_JI_GUST, DIFFICULTY_NONE);
        int32 const gusts = sSpellMgr->AssertSpellInfo(SPELL_MONK_INVOKE_CHI_JI, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValueAsInt(monk);
        int32 const allies = GetSpellInfo()->GetEffect(EFFECT_2).CalcValueAsInt(monk);
        float const range = gust->GetMaxRange(true, monk);

        std::vector<Unit*> targets;
        for (Unit* member : MistweaverGroupMembers(monk))
            if (monk->IsWithinDistInMap(member, range) && monk->IsWithinLOSInMap(member))
                targets.push_back(member);
        std::sort(targets.begin(), targets.end(), [monk](Unit const* a, Unit const* b) { return monk->GetExactDist2dSq(a) < monk->GetExactDist2dSq(b); });
        if (targets.size() > uint32(std::max(allies, 0)))
            targets.resize(std::max(allies, 0));
        if (targets.empty())
            return;

        for (int32 i = 0; i < gusts; ++i)
            monk->CastSpell(targets[i % targets.size()], SPELL_MONK_INVOKE_CHI_JI_GUST, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Invoke Chi-Ji 343818 of {} after {}: Gust of Mists 343819 x{} on {} nearest of {} wanted within {:.0f} yd [{}]",
            monk->GetName(), eventInfo.GetSpellInfo()->Id, gusts, targets.size(), allies, range, NamesOf(targets));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_invoke_chi_ji_gusts::CheckProc);
        OnProc += AuraProcFn(spell_monk_invoke_chi_ji_gusts::HandleProc);
    }

    ObjectGuid _lastKick;
};

// 343819 - Gust of Mists (Invoke Chi-Ji)
// "${$343819s1*$s6/100}": Chi-Ji's gust heals for 325197 EFFECT_5 (50%) of 343819's amount (the Mastery: Gust of Mists coefficient,
// 117907 EFFECT_2 on class mask word 3 0x4000, as 191894).
class spell_monk_invoke_chi_ji_gust_heal : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_INVOKE_CHI_JI, EFFECT_5 } });
    }

    void CalcChiJiShare(SpellEffectInfo const& /*effectInfo*/, Unit* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        int32 const pct = sSpellMgr->AssertSpellInfo(SPELL_MONK_INVOKE_CHI_JI, DIFFICULTY_NONE)->GetEffect(EFFECT_5).CalcValueAsInt(GetCaster());
        ApplyPct(pctMod, pct);
    }

    // OnHit: the heal is final here (before crit, absorbs and overheal); AfterHit reads it after it was dealt (0)
    void LogHeal() const
    {
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Gust of Mists 343819 of {} heals {} for {} (Chi-Ji)", GetCaster()->GetName(),
            GetHitUnit()->GetName(), GetHitHeal());
    }

    void Register() override
    {
        CalcHealing += SpellCalcHealingFn(spell_monk_invoke_chi_ji_gust_heal::CalcChiJiShare);
        OnHit += SpellHitFn(spell_monk_invoke_chi_ji_gust_heal::LogHeal);
    }
};

// 406139 - Chi Cocoon
// EFFECT_0's second target is TARGET_UNIT_DEST_AREA_ALLY (40 yd): Celestial Harmony picks the members and casts one cocoon on each, so
// the area part keeps the cast's own target only.
class spell_monk_chi_cocoon : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        WorldObject* explicitTarget = GetExplTargetWorldObject();
        targets.remove_if([explicitTarget](WorldObject const* object) { return object != explicitTarget; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_chi_cocoon::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 116670 - Vivify, 124682 - Enveloping Mist, 107428 - Rising Sun Kick (Lifecycles 197915)
// "Vivify has a $s2% chance to cause your next Rising Sun Kick or Enveloping Mist to generate $s1 stack of Mana Tea. Enveloping Mist
// and Rising Sun Kick have a $s3% chance to cause your next Vivify to generate $s1 stack of Mana Tea." (EFFECT_0 1, EFFECT_1 20,
// EFFECT_2 20.) Vivify consumes 197916 for one 115867 stack and rolls EFFECT_1 for 197919; Enveloping Mist / Rising Sun Kick consume
// 197919 and roll EFFECT_2 for 197916.
class spell_monk_lifecycles : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_LIFECYCLES_VIVIFY, SPELL_MONK_LIFECYCLES_ENVELOPING_MIST, SPELL_MONK_MANA_TEA_STACKS })
            && ValidateSpellEffect({ { SPELL_MONK_LIFECYCLES, EFFECT_2 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_LIFECYCLES) && !GetSpell()->IsTriggered();
    }

    void HandleAfterCast() const
    {
        Unit* monk = GetCaster();
        bool const vivify = GetSpellInfo()->Id == SPELL_MONK_VIVIFY;
        uint32 const consumed = vivify ? SPELL_MONK_LIFECYCLES_VIVIFY : SPELL_MONK_LIFECYCLES_ENVELOPING_MIST;
        uint32 const granted = vivify ? SPELL_MONK_LIFECYCLES_ENVELOPING_MIST : SPELL_MONK_LIFECYCLES_VIVIFY;
        AuraEffect const* teaStacks = monk->GetAuraEffect(SPELL_MONK_LIFECYCLES, EFFECT_0);
        AuraEffect const* chance = monk->GetAuraEffect(SPELL_MONK_LIFECYCLES, vivify ? EFFECT_1 : EFFECT_2);
        if (!teaStacks || !chance)
            return;

        if (AuraEffect const* buff = monk->GetAuraEffect(consumed, EFFECT_0))
        {
            int32 const stacks = std::max(buff->GetAmountAsInt(), teaStacks->GetAmountAsInt());
            monk->RemoveAurasDueToSpell(consumed);
            for (int32 i = 0; i < stacks; ++i)
                monk->CastSpell(monk, SPELL_MONK_MANA_TEA_STACKS, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
            Aura const* tea = monk->GetAura(SPELL_MONK_MANA_TEA_STACKS);
            TC_LOG_INFO("spells.cast", "MonkMistweaver: Lifecycles 197915 of {}: {} consumed by {} -> Mana Tea 115867 +{} now {} stacks",
                monk->GetName(), consumed, GetSpellInfo()->Id, stacks, tea ? tea->GetStackAmount() : 0);
        }

        if (roll_chance(chance->GetAmount()))
        {
            monk->CastSpell(monk, granted, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK, .TriggeringSpell = GetSpell() });
            TC_LOG_INFO("spells.cast", "MonkMistweaver: Lifecycles 197915 of {}: {} ({}% roll) applied {}", monk->GetName(), GetSpellInfo()->Id,
                chance->GetAmountAsInt(), granted);
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_lifecycles::HandleAfterCast);
    }
};

// 197915 - Lifecycles, 197916 / 197919 - Lifecycles (the buffs)
// The three carry ProcCharges 1 and proc masks (helpful spell / melee ability), so the first such proc would consume the passive talent
// itself and each buff on any spell. spell_monk_lifecycles consumes the buffs on the spells the client text names; these never proc.
class spell_monk_lifecycles_charges : public AuraScript
{
    bool CheckProc(ProcEventInfo& /*eventInfo*/) const
    {
        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_lifecycles_charges::CheckProc);
    }
};

// 107428 - Rising Sun Kick, 467307 - Rushing Wind Kick (it replaces Rising Sun Kick), 124682 - Enveloping Mist (Rapid Diffusion 388847)
// "Rising Sun Kick and Enveloping Mist apply Renewing Mist for $s1 seconds to an ally within $r yds." EFFECT_0 (6) is the duration in
// seconds, the talent's range (index 5, 40 yd) the reach: an injured group member without the monk's 119611 first, then one with the
// shortest remaining 119611. The duration is set (SPELLVALUE_DURATION), so Thunder Focus Tea's +10 s does not apply to it.
class spell_monk_rapid_diffusion : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_RENEWING_MIST, SPELL_MONK_RAPID_DIFFUSION });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_RAPID_DIFFUSION) && !GetSpell()->IsTriggered();
    }

    void HandleAfterCast() const
    {
        Unit* monk = GetCaster();
        AuraEffect const* seconds = monk->GetAuraEffect(SPELL_MONK_RAPID_DIFFUSION, EFFECT_0);
        if (!seconds)
            return;
        float const range = sSpellMgr->AssertSpellInfo(SPELL_MONK_RAPID_DIFFUSION, DIFFICULTY_NONE)->GetMaxRange(true, monk);
        Unit* target = nullptr;
        int32 shortest = std::numeric_limits<int32>::max();
        for (Unit* member : GroupMembersNearInjuredFirst(monk, range, nullptr))
        {
            Aura const* mist = member->GetAura(SPELL_MONK_RENEWING_MIST, monk->GetGUID());
            if (!mist)
            {
                target = member;
                break;
            }
            if (mist->GetDuration() < shortest)
            {
                shortest = mist->GetDuration();
                target = member;
            }
        }
        if (!target)
            return;

        int32 const duration = seconds->GetAmountAsInt() * IN_MILLISECONDS;
        monk->CastSpell(target, SPELL_MONK_RENEWING_MIST, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell(),
            .SpellValueOverrides = { { SPELLVALUE_DURATION, duration } }
        });
        Aura const* mist = target->GetAura(SPELL_MONK_RENEWING_MIST, monk->GetGUID());
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Rapid Diffusion 388847 of {} after {}: Renewing Mist 119611 on {} ({:.0f}% health) for {} ms (aura {} ms)",
            monk->GetName(), GetSpellInfo()->Id, target->GetName(), target->GetHealthPct(), duration, mist ? mist->GetDuration() : 0);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_rapid_diffusion::HandleAfterCast);
    }
};

// 115151 - Renewing Mist, 107428 - Rising Sun Kick (Pool of Mists 173841)
// "Renewing Mist now has ${$s5+$m1} charges and reduces the remaining cooldown of Rising Sun Kick by ${$s3/1000}.1 sec. Rising Sun
// Kick now reduces the remaining cooldown of Renewing Mist by ${$s4/1000}.1 sec." EFFECT_0 (SPELL_AURA_MOD_MAX_CHARGES, category 1517)
// is the third charge, applied by the core. Both spells recover through charge categories (Renewing Mist 1517, Rising Sun Kick 1518):
// a Renewing Mist cast moves 1518's recovery by EFFECT_2 (1000 ms), a Rising Sun Kick cast 1517's by EFFECT_3 (1000 ms).
class spell_monk_pool_of_mists : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_RISING_SUN_KICK, SPELL_MONK_RENEWING_MIST_CAST })
            && ValidateSpellEffect({ { SPELL_MONK_POOL_OF_MISTS, EFFECT_3 } });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_POOL_OF_MISTS) && !GetSpell()->IsTriggered();
    }

    void HandleAfterCast() const
    {
        Unit* monk = GetCaster();
        bool const renewingMist = GetSpellInfo()->Id == SPELL_MONK_RENEWING_MIST_CAST;
        AuraEffect const* reduction = monk->GetAuraEffect(SPELL_MONK_POOL_OF_MISTS, renewingMist ? EFFECT_2 : EFFECT_3);
        if (!reduction)
            return;
        uint32 const other = renewingMist ? SPELL_MONK_RISING_SUN_KICK : SPELL_MONK_RENEWING_MIST_CAST;
        uint32 const chargeCategory = ChargeCategoryOf(other);
        SpellHistory* history = monk->GetSpellHistory();
        std::string const before = ChargeState(history, chargeCategory);
        history->ModifyChargeRecoveryTime(chargeCategory, Milliseconds(-reduction->GetAmountAsInt()));
        uint32 const ownCategory = ChargeCategoryOf(GetSpellInfo()->Id);
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Pool of Mists 173841 of {}: {} reduces {} (charge category {}) by {} ms: {} -> {}; {} charge category {} {}",
            monk->GetName(), GetSpellInfo()->Id, other, chargeCategory, reduction->GetAmountAsInt(), before, ChargeState(history, chargeCategory),
            GetSpellInfo()->Id, ownCategory, ChargeState(history, ownCategory));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_pool_of_mists::HandleAfterCast);
    }
};

// 119611 - Renewing Mist (Mistline 1280297)
// "Renewing Mist's healing is increased by $s1% on your lowest health ally with its effect." (EFFECT_0, 500): a tick on the group member
// with the lowest health percentage among those carrying the monk's 119611 heals for 6 times its amount.
class spell_monk_mistline : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_MISTLINE });
    }

    static Unit* LowestCarrier(Unit* caster)
    {
        Unit* lowest = nullptr;
        for (Unit* member : MistweaverGroupMembers(caster))
            if (member->HasAura(SPELL_MONK_RENEWING_MIST, caster->GetGUID()) && (!lowest || member->GetHealthPct() < lowest->GetHealthPct()))
                lowest = member;
        return lowest;
    }

    void CalcBonus(AuraEffect const* /*aurEff*/, Unit* victim, int32& healing, int32& /*flatMod*/, float& pctMod) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;
        AuraEffect const* bonus = caster->GetAuraEffect(SPELL_MONK_MISTLINE, EFFECT_0);
        if (!bonus || LowestCarrier(caster) != victim)
            return;
        float const before = pctMod;
        AddPct(pctMod, bonus->GetAmount());
        uint32 carriers = 0;
        for (Unit* member : MistweaverGroupMembers(caster))
            if (member->HasAura(SPELL_MONK_RENEWING_MIST, caster->GetGUID()))
                ++carriers;
        // runs for the tick and for spell_monk_renewing_mist_hot's overheal estimate of the same tick
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Mistline 1280297 of {}: 119611 on {} ({:.0f}% health, lowest of {} carriers) +{}%: heal {} x{:.4f} -> x{:.4f}",
            caster->GetName(), victim->GetName(), victim->GetHealthPct(), carriers, bonus->GetAmountAsInt(), healing, before, pctMod);
    }

    void Register() override
    {
        DoEffectCalcDamageAndHealing += AuraEffectCalcHealingFn(spell_monk_mistline::CalcBonus, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
    }
};

// 116670 - Vivify, 399491 - Sheilun's Gift (Mist Caller 1266811)
// "Vivify and Sheilun's Gift trigger a Gust of Mist on yourself." Each casts Gust of Mists 191894 on the monk.
class spell_monk_mist_caller : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_MIST_CALLER, SPELL_MONK_GUST_OF_MISTS_HEAL });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_MIST_CALLER) && !GetSpell()->IsTriggered();
    }

    void HandleAfterCast() const
    {
        Unit* monk = GetCaster();
        monk->CastSpell(monk, SPELL_MONK_GUST_OF_MISTS_HEAL, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK, .TriggeringSpell = GetSpell() });
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Mist Caller 1266811 of {}: Gust of Mists 191894 on self after {} ({:.0f}% health)", monk->GetName(),
            GetSpellInfo()->Id, monk->GetHealthPct());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_mist_caller::HandleAfterCast);
    }
};

// 116680 - Thunder Focus Tea (Morning Breeze 1277302, the cast)
// "Thunder Focus Tea resets its cooldown": casting Thunder Focus Tea resets Rising Sun Kick (charge category 1518).
class spell_monk_morning_breeze_reset : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_MORNING_BREEZE, SPELL_MONK_RISING_SUN_KICK });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_MORNING_BREEZE);
    }

    void HandleAfterCast() const
    {
        Unit* monk = GetCaster();
        SpellHistory* history = monk->GetSpellHistory();
        uint32 const chargeCategory = ChargeCategoryOf(SPELL_MONK_RISING_SUN_KICK);
        std::string const before = ChargeState(history, chargeCategory);
        history->ResetCooldown(SPELL_MONK_RISING_SUN_KICK, true);
        history->ResetCharges(chargeCategory);
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Morning Breeze 1277302 of {}: Thunder Focus Tea resets Rising Sun Kick (charge category {}): {} -> {}",
            monk->GetName(), chargeCategory, before, ChargeState(history, chargeCategory));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_morning_breeze_reset::HandleAfterCast);
    }
};

// 185099 - Rising Sun Kick (Morning Breeze 1277302, the damage)
// "Rising Sun Kick's damage is increased by your Mastery rating": the damage is increased by the monk's Mastery (the character sheet's
// Mastery value, ActivePlayerData::Mastery) in percent.
class spell_monk_morning_breeze_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_MORNING_BREEZE });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_MORNING_BREEZE) && GetCaster()->GetTypeId() == TYPEID_PLAYER;
    }

    void CalcMasteryBonus(SpellEffectInfo const& /*effectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod)
    {
        _mastery = *GetCaster()->ToPlayer()->m_activePlayerData->Mastery;
        AddPct(pctMod, _mastery);
    }

    void LogDamage() const
    {
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Morning Breeze 1277302 of {}: Rising Sun Kick 185099 on {} +{:.1f}% (Mastery) -> {} damage",
            GetCaster()->GetName(), GetHitUnit()->GetName(), _mastery, GetHitDamage());
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_monk_morning_breeze_damage::CalcMasteryBonus);
        AfterHit += SpellHitFn(spell_monk_morning_breeze_damage::LogDamage);
    }

    float _mastery = 0.0f;
};

// 116680 - Thunder Focus Tea (Secret Infusion 388491)
// "After using Thunder Focus Tea, your next spell gives $s1% of a stat. Only one stat increase may be active at once: Enveloping Mist:
// Critical strike, Renewing Mist: Haste, Rising Sun Kick: Versatility." EFFECT_0 (4) is the percent; the consumer of the empowered
// Thunder Focus Tea applies 388498 / 388497 / 388500 with it and removes the other two.
class spell_monk_secret_infusion : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_SECRET_INFUSION_CRIT, SPELL_MONK_SECRET_INFUSION_HASTE, SPELL_MONK_SECRET_INFUSION_VERSATILITY });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        return IsThunderFocusTeaConsumer(eventInfo.GetSpellInfo());
    }

    void HandleProc(ProcEventInfo& eventInfo) const
    {
        Unit* monk = GetTarget();
        AuraEffect const* pct = monk->GetAuraEffect(SPELL_MONK_SECRET_INFUSION, EFFECT_0);
        if (!pct)
            return;
        uint32 stat = 0;
        switch (eventInfo.GetSpellInfo()->Id)
        {
            case SPELL_MONK_ENVELOPING_MIST: stat = SPELL_MONK_SECRET_INFUSION_CRIT; break;
            case SPELL_MONK_RENEWING_MIST_CAST: stat = SPELL_MONK_SECRET_INFUSION_HASTE; break;
            case SPELL_MONK_RISING_SUN_KICK: stat = SPELL_MONK_SECRET_INFUSION_VERSATILITY; break;
            default: return;
        }
        for (uint32 spellId : { SPELL_MONK_SECRET_INFUSION_CRIT, SPELL_MONK_SECRET_INFUSION_HASTE, SPELL_MONK_SECRET_INFUSION_VERSATILITY })
            if (spellId != stat)
                monk->RemoveAurasDueToSpell(spellId);
        monk->CastSpell(monk, stat, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, pct->GetAmountAsInt() } }
        });
        AuraEffect const* applied = monk->GetAuraEffect(stat, EFFECT_0);
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Secret Infusion 388491 of {}: Thunder Focus Tea consumed by {} -> {} +{}%", monk->GetName(),
            eventInfo.GetSpellInfo()->Id, stat, applied ? applied->GetAmountAsInt() : 0);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_secret_infusion::CheckProc);
        OnProc += AuraProcFn(spell_monk_secret_infusion::HandleProc);
    }
};

// 116680 - Thunder Focus Tea (Emperor's Elixir 1268807)
// "Thunder Focus Tea now empowers Enveloping Mist and Rising Sun Kick further. Enveloping Mist: Begins a channel of Soothing Mist onto
// your target. Rising Sun Kick: Releases a Jadefire Stomp infront of you that transfers damage into Ancient Teachings at $s2%
// effectiveness." The empowered Enveloping Mist channels Soothing Mist 115175 on its target; the empowered Rising Sun Kick casts
// Jadefire Stomp 1248812 (spell_monk_jadefire_stomp_release), whose 1248815 damage Ancient Teachings takes at EFFECT_1 (20%).
// The proc runs at the consumer's finish phase, so the casts wait for the next update.
class spell_monk_emperors_elixir : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_SOOTHING_MIST, SPELL_MONK_JADEFIRE_STOMP_RELEASE, SPELL_MONK_EMPERORS_ELIXIR });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        return IsThunderFocusTeaConsumer(eventInfo.GetSpellInfo());
    }

    void HandleProc(ProcEventInfo& eventInfo) const
    {
        Unit* monk = GetTarget();
        if (!monk->HasAura(SPELL_MONK_EMPERORS_ELIXIR))
            return;
        uint32 const consumer = eventInfo.GetSpellInfo()->Id;
        if (consumer == SPELL_MONK_RENEWING_MIST_CAST)
            return;
        Spell const* spell = eventInfo.GetProcSpell();
        Unit* explicitTarget = spell ? spell->m_targets.GetUnitTarget() : nullptr;
        ObjectGuid const targetGuid = explicitTarget ? explicitTarget->GetGUID() : ObjectGuid::Empty;
        monk->m_Events.AddEventAtOffset([monk, consumer, targetGuid]()
        {
            if (!monk->IsAlive())
                return;
            if (consumer == SPELL_MONK_ENVELOPING_MIST)
            {
                Unit* target = ObjectAccessor::GetUnit(*monk, targetGuid);
                if (!target || !target->IsAlive())
                    return;
                SpellCastResult const result = monk->CastSpell(target, SPELL_MONK_SOOTHING_MIST, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_IGNORE_GCD | TRIGGERED_IGNORE_POWER_COST | TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_IGNORE_CAST_TIME | TRIGGERED_DONT_REPORT_CAST_ERROR
                });
                Spell const* channel = monk->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
                TC_LOG_INFO("spells.cast", "MonkMistweaver: Emperor's Elixir 1268807 of {}: empowered Enveloping Mist -> Soothing Mist 115175 on {}: result {}, channel aura {}, channeling {}",
                    monk->GetName(), target->GetName(), uint32(result), target->HasAura(SPELL_MONK_SOOTHING_MIST, monk->GetGUID()) ? "present" : "absent",
                    channel ? channel->GetSpellInfo()->Id : 0);
                ObjectGuid const soothedGuid = target->GetGUID();
                monk->m_Events.AddEventAtOffset([monk, soothedGuid]()
                {
                    Unit* soothed = ObjectAccessor::GetUnit(*monk, soothedGuid);
                    Aura const* mist = soothed ? soothed->GetAura(SPELL_MONK_SOOTHING_MIST, monk->GetGUID()) : nullptr;
                    Spell const* still = monk->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
                    TC_LOG_INFO("spells.cast", "MonkMistweaver: Emperor's Elixir 1268807 of {}: Soothing Mist 115175 500 ms later: aura on {} {} ({} ms left), channeling {}",
                        monk->GetName(), soothed ? soothed->GetName() : "nobody", mist ? "present" : "absent", mist ? mist->GetDuration() : 0,
                        still ? still->GetSpellInfo()->Id : 0);
                }, 500ms);
                return;
            }
            Unit* victim = targetGuid.IsEmpty() ? monk->GetVictim() : ObjectAccessor::GetUnit(*monk, targetGuid);
            SpellCastResult const result = monk->CastSpell(victim ? victim : monk, SPELL_MONK_JADEFIRE_STOMP_RELEASE, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
            TC_LOG_INFO("spells.cast", "MonkMistweaver: Emperor's Elixir 1268807 of {}: empowered Rising Sun Kick -> Jadefire Stomp 1248812 toward {}: result {}",
                monk->GetName(), victim ? victim->GetName() : "nobody", uint32(result));
        }, 1ms);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_emperors_elixir::CheckProc);
        OnProc += AuraProcFn(spell_monk_emperors_elixir::HandleProc);
    }
};

// 1248812 - Jadefire Stomp
// "You release a Jadefire Stomp, dealing $1248815s1 damage to $s2 enemies in front of you." EFFECT_0 is a dummy on the caster's
// position (5): it casts the 1248815 cone (TARGET_UNIT_CONE_ENEMY_24) once, capped at that many enemies.
class spell_monk_jadefire_stomp_release : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_JADEFIRE_STOMP_DAMAGE });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* monk = GetCaster();
        int32 const maxTargets = GetEffectValue();
        monk->CastSpell(monk, SPELL_MONK_JADEFIRE_STOMP_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringSpell = GetSpell(),
            .SpellValueOverrides = { { SPELLVALUE_MAX_TARGETS, std::max(maxTargets, 1) } }
        });
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_monk_jadefire_stomp_release::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1248815 - Jadefire Stomp (damage): logs each hit, for the Ancient Teachings share.
class spell_monk_jadefire_stomp_damage : public SpellScript
{
    void LogHit() const
    {
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Jadefire Stomp 1248815 of {} hits {} for {}", GetCaster()->GetName(), GetHitUnit()->GetName(),
            GetHitDamage());
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_monk_jadefire_stomp_damage::LogHit);
    }
};

// 414131 - Yu'lon's Grace
// "Find resilience in the flow of chi in battle, gaining a magic absorb shield for ${$s1/10}.1% of your max health every $t sec in
// combat, stacking up to $s2%." EFFECT_0 is a 3 s periodic trigger with no trigger spell (10, tenths of a percent: 1.0%), EFFECT_1
// (10) the most in percent. Each tick in combat grows 414143 (a 30 s magic absorb) by 1% of the maximum health, up to 10%.
class spell_monk_yulons_grace : public AuraScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellInfo({ SPELL_MONK_YULONS_GRACE_ABSORB }) && ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        Unit* monk = GetTarget();
        AuraEffect const* cap = GetEffect(EFFECT_1);
        if (!cap || !monk->IsAlive() || !monk->IsInCombat())
            return;

        int64 const maxHealth = int64(monk->GetMaxHealth());
        int32 const step = int32(maxHealth * aurEff->GetAmountAsInt() / 1000);
        int32 const most = int32(CalculatePct(maxHealth, cap->GetAmountAsInt()));
        AuraEffect* shield = monk->GetAuraEffect(SPELL_MONK_YULONS_GRACE_ABSORB, EFFECT_0, monk->GetGUID());
        int32 const before = shield ? shield->GetAmountAsInt() : 0;
        int32 const after = std::min(before + step, most);
        if (shield)
        {
            shield->ChangeAmount(after);
            shield->GetBase()->RefreshDuration();
        }
        else
        {
            monk->CastSpell(monk, SPELL_MONK_YULONS_GRACE_ABSORB, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringAura = aurEff,
                .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, after } }
            });
            // the cast adds the caster's absorb bonuses (versatility) to the base points: the shield is a share of the maximum health
            if (AuraEffect* applied = monk->GetAuraEffect(SPELL_MONK_YULONS_GRACE_ABSORB, EFFECT_0, monk->GetGUID()))
                applied->ChangeAmount(after);
        }
        AuraEffect const* now = monk->GetAuraEffect(SPELL_MONK_YULONS_GRACE_ABSORB, EFFECT_0, monk->GetGUID());
        int32 const amount = now ? now->GetAmountAsInt() : 0;
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Yu'lon's Grace 414131 of {}: 414143 absorb {} -> {} ({:.1f}% of {} maximum health, most {} = {}%)",
            monk->GetName(), before, amount, maxHealth ? 100.0 * amount / maxHealth : 0.0, maxHealth, most, cap->GetAmountAsInt());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_yulons_grace::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 101546 - Spinning Crane Kick (Dance of Chi-Ji 438439, the channel)
// "Your next Spinning Crane Kick deals an additional $438439s1% damage." (438439 EFFECT_0, 400.) A channel that starts with 438443 on
// the monk consumes it; every 107270 pulse of that channel deals 400% more (spell_monk_dance_of_chi_ji_damage).
class spell_monk_dance_of_chi_ji_channel : public AuraScript
{
public:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_DANCE_OF_CHI_JI_BUFF }) && ValidateSpellEffect({ { SPELL_MONK_DANCE_OF_CHI_JI, EFFECT_0 } });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* monk = GetTarget();
        if (!monk->HasAura(SPELL_MONK_DANCE_OF_CHI_JI_BUFF))
            return;
        monk->RemoveAurasDueToSpell(SPELL_MONK_DANCE_OF_CHI_JI_BUFF);
        AuraEffect const* bonus = monk->GetAuraEffect(SPELL_MONK_DANCE_OF_CHI_JI, EFFECT_0);
        BonusPct = bonus ? bonus->GetAmountAsInt() : sSpellMgr->AssertSpellInfo(SPELL_MONK_DANCE_OF_CHI_JI, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValueAsInt(monk);
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Dance of Chi-Ji 438443 of {} consumed by Spinning Crane Kick 101546: +{}% damage this channel (438443 now {})",
            monk->GetName(), BonusPct, monk->HasAura(SPELL_MONK_DANCE_OF_CHI_JI_BUFF) ? "present" : "absent");
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (BonusPct > 0)
            TC_LOG_INFO("spells.cast", "MonkMistweaver: Dance of Chi-Ji 438443 of {}: Spinning Crane Kick channel ended, {} pulses at +{}%, {} damage",
                GetTarget()->GetName(), Pulses, BonusPct, Damage);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_monk_dance_of_chi_ji_channel::HandleApply, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_monk_dance_of_chi_ji_channel::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }

    int32 BonusPct = 0;
    uint32 Pulses = 0;
    int64 Damage = 0;
};

// 107270 - Spinning Crane Kick (Dance of Chi-Ji 438439, the damage): the pulses of a channel that consumed 438443.
class spell_monk_dance_of_chi_ji_damage : public SpellScript
{
    spell_monk_dance_of_chi_ji_channel* Channel() const
    {
        Aura* channel = GetCaster()->GetAura(SPELL_MONK_SPINNING_CRANE_KICK, GetCaster()->GetGUID());
        return channel ? channel->GetScript<spell_monk_dance_of_chi_ji_channel>() : nullptr;
    }

    void CalcDanceBonus(SpellEffectInfo const& /*effectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (spell_monk_dance_of_chi_ji_channel const* channel = Channel(); channel && channel->BonusPct > 0)
            AddPct(pctMod, channel->BonusPct);
    }

    void SumDamage()
    {
        _damage += std::max(GetHitDamage(), 0);
    }

    void HandleAfterCast() const
    {
        spell_monk_dance_of_chi_ji_channel* channel = Channel();
        if (!channel || channel->BonusPct <= 0)
            return;
        ++channel->Pulses;
        channel->Damage += _damage;
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Dance of Chi-Ji 438439 of {}: Spinning Crane Kick 107270 pulse {} at +{}%: {} damage",
            GetCaster()->GetName(), channel->Pulses, channel->BonusPct, _damage);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_monk_dance_of_chi_ji_damage::CalcDanceBonus);
        AfterHit += SpellHitFn(spell_monk_dance_of_chi_ji_damage::SumDamage);
        AfterCast += SpellCastFn(spell_monk_dance_of_chi_ji_damage::HandleAfterCast);
    }

    int32 _damage = 0;
};

// 124682 - Enveloping Mist (Dome of Mist 202577)
// "Enveloping Mist transforms $s1% of its remaining periodic healing into a Dome of Mist when dispelled." EFFECT_0 (80): a dispel of the
// monk's Enveloping Mist casts 205655 (an absorb) on its target for 80% of the heal its remaining ticks would have done.
class spell_monk_dome_of_mist : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_DOME_OF_MIST, SPELL_MONK_DOME_OF_MIST_ABSORB });
    }

    void HandleDispel(DispelInfo* /*dispelInfo*/)
    {
        Unit* monk = GetCaster();
        Unit* target = GetUnitOwner();
        if (!monk || !target)
            return;
        AuraEffect const* pct = monk->GetAuraEffect(SPELL_MONK_DOME_OF_MIST, EFFECT_0);
        AuraEffect const* hot = GetEffect(EFFECT_0);
        if (!pct || !hot)
            return;
        int32 const tick = target->SpellHealingBonusTaken(monk, GetSpellInfo(),
            monk->SpellHealingBonusDone(target, GetSpellInfo(), std::max(hot->GetAmountAsInt(), 0), DOT, hot->GetSpellEffectInfo(), 1, nullptr, hot), DOT);
        int64 const remaining = int64(tick) * hot->GetRemainingTicks();
        int32 const absorb = int32(CalculatePct(remaining, pct->GetAmount()));
        if (absorb <= 0)
            return;
        monk->CastSpell(target, SPELL_MONK_DOME_OF_MIST_ABSORB, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, absorb } }
        });
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Dome of Mist 202577 of {}: Enveloping Mist dispelled from {}, {} ticks x {} left -> 205655 absorb {} ({}%)",
            monk->GetName(), target->GetName(), hot->GetRemainingTicks(), tick, absorb, pct->GetAmountAsInt());
    }

    void Register() override
    {
        OnDispel += AuraDispelFn(spell_monk_dome_of_mist::HandleDispel);
    }
};

// The Conduit of the Celestials hero tree and Spiritfont (levels 71-90 of the bot's Mistweaver build).
namespace
{
// The healing / damage multiplier Path of the Falling Star 1273154 gives Celestial Conduit's tick on `count` targets: "+$s1% when
// striking a single target. Each additional target reduces this bonus by $s2%" (EFFECT_0 100, EFFECT_1 20). Returns the bonus %.
int32 PathOfTheFallingStarBonus(Unit const* caster, uint32 count)
{
    AuraEffect const* bonus = caster->GetAuraEffect(SPELL_MONK_PATH_OF_THE_FALLING_STAR, EFFECT_0);
    AuraEffect const* step = caster->GetAuraEffect(SPELL_MONK_PATH_OF_THE_FALLING_STAR, EFFECT_1);
    if (!bonus || !step || count == 0)
        return 0;
    return std::max(0, bonus->GetAmountAsInt() - step->GetAmountAsInt() * int32(count - 1));
}

// The nearest enemy the monk is in combat with within `range`, its victim first. Only engaged enemies: a hostile creature that is not
// in the fight (the next dungeon pack) is never picked, so an out-of-combat Vivify's Xuen claw does not pull it.
Unit* MonkEnemyNear(Unit* monk, float range)
{
    if (Unit* victim = monk->GetVictim())
        if (victim->IsAlive() && monk->IsInCombatWith(victim) && monk->IsValidAttackTarget(victim) && monk->IsWithinDistInMap(victim, range))
            return victim;
    Unit* found = nullptr;
    float best = range;
    for (auto const& [guid, ref] : monk->GetCombatManager().GetPvECombatRefs())
    {
        Unit* enemy = ref->GetOther(monk);
        if (!enemy->IsAlive() || !monk->IsValidAttackTarget(enemy) || !monk->IsWithinDistInMap(enemy, best))
            continue;
        best = monk->GetDistance(enemy);
        found = enemy;
    }
    return found;
}

// The group member within `range` with the lowest health percent (the monk itself when every member is at full health).
Unit* MostInjuredMemberNear(Unit* monk, float range)
{
    Unit* best = monk;
    for (Unit* member : MistweaverGroupMembers(monk))
        if (monk->IsWithinDistInMap(member, range) && member->GetHealthPct() < best->GetHealthPct())
            best = member;
    return best;
}

// Xuen's assist (Courage of the White Tiger 443087): "Xuen claws a nearby enemy for $457917s1 Physical damage, healing a nearby ally for
// $s2% of the damage done." The claw's own script heals; `pct` is the effectiveness (Unity Within 443591: 200). After the assist,
// Strength of the Black Ox 443110 grants 443112 and Chi-Ji's Swiftness 443566 grants 443569.
void XuenAssist(Unit* monk, Unit* enemy, int32 pct, char const* source)
{
    if (!enemy)
        enemy = MonkEnemyNear(monk, 40.0f);
    if (!enemy)
    {
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Courage of the White Tiger 443087 of {} by {}: no enemy within 40 yd", monk->GetName(), source);
        return;
    }
    monk->CastSpell(enemy, SPELL_MONK_COURAGE_OF_THE_WHITE_TIGER_CLAW, CastSpellExtraArgsInit{
        .TriggerFlags = TRIGGERED_FULL_MASK,
        .CustomArg = pct
    });
    if (monk->HasAura(SPELL_MONK_STRENGTH_OF_THE_BLACK_OX))
    {
        monk->CastSpell(monk, SPELL_MONK_STRENGTH_OF_THE_BLACK_OX_BUFF, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        Aura const* ox = monk->GetAura(SPELL_MONK_STRENGTH_OF_THE_BLACK_OX_BUFF);
        AuraEffect const* castTime = monk->GetAuraEffect(SPELL_MONK_STRENGTH_OF_THE_BLACK_OX_BUFF, EFFECT_0);
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Strength of the Black Ox 443110 of {} after Xuen's assist ({}): 443112 {} for {} ms, next Enveloping Mist cast time {}%",
            monk->GetName(), source, ox ? "applied" : "missing", ox ? ox->GetDuration() : 0, castTime ? castTime->GetAmount() : 0);
    }
}

// Any celestial's assist: Chi-Ji's Swiftness 443566 "by $443569s1% for $443569d after being assisted by any Celestial".
void ChiJisSwiftnessAfterAssist(Unit* monk, char const* celestial)
{
    if (!monk->HasAura(SPELL_MONK_CHI_JIS_SWIFTNESS))
        return;
    monk->CastSpell(monk, SPELL_MONK_CHI_JIS_SWIFTNESS_BUFF, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    Aura const* buff = monk->GetAura(SPELL_MONK_CHI_JIS_SWIFTNESS_BUFF);
    AuraEffect const* speed = monk->GetAuraEffect(SPELL_MONK_CHI_JIS_SWIFTNESS_BUFF, EFFECT_0);
    TC_LOG_INFO("spells.cast", "MonkMistweaver: Chi-Ji's Swiftness 443566 of {} after {}'s assist: 443569 {} speed +{}% for {} ms",
        monk->GetName(), celestial, buff ? "applied" : "missing", speed ? speed->GetAmount() : 0, buff ? buff->GetDuration() : 0);
}

// Yu'lon's assist: Heart of the Jade Serpent 443421 for `durationMs` (443294 EFFECT_0 8000 on Thunder Focus Tea, Yu'lon's Avatar
// 1262667 EFFECT_0 4000 on Vivify / Sheilun's Gift) at `pct` effectiveness (Yu'lon's Avatar EFFECT_1 100, Unity Within 443591 200): the
// cooldown recovery effects (EFFECT_1/2/3/6/8, 75) and Flowing Wisdom's haste (EFFECT_7) scale with it. A longer running 443421 is kept
// unless this assist is stronger.
void HeartOfTheJadeSerpent(Unit* monk, int32 durationMs, int32 pct, char const* source)
{
    Aura const* running = monk->GetAura(SPELL_MONK_HEART_OF_THE_JADE_SERPENT_BUFF);
    if (running && running->GetDuration() >= durationMs && pct <= 100)
    {
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Heart of the Jade Serpent 443294 of {} by {}: 443421 kept ({} ms left >= {} ms)",
            monk->GetName(), source, running->GetDuration(), durationMs);
        return;
    }
    monk->CastSpell(monk, SPELL_MONK_HEART_OF_THE_JADE_SERPENT_BUFF, CastSpellExtraArgsInit{
        .TriggerFlags = TRIGGERED_FULL_MASK,
        .SpellValueOverrides = { { SPELLVALUE_DURATION, durationMs } }
    });
    Aura* buff = monk->GetAura(SPELL_MONK_HEART_OF_THE_JADE_SERPENT_BUFF);
    if (buff && pct != 100)
        for (SpellEffIndex index : { EFFECT_1, EFFECT_2, EFFECT_3, EFFECT_6, EFFECT_7, EFFECT_8 })
            if (AuraEffect* effect = buff->GetEffect(index))
                effect->ChangeAmount(CalculatePct(effect->GetAmountAsInt(), pct));
    AuraEffect const* recovery = monk->GetAuraEffect(SPELL_MONK_HEART_OF_THE_JADE_SERPENT_BUFF, EFFECT_1);
    AuraEffect const* haste = monk->GetAuraEffect(SPELL_MONK_HEART_OF_THE_JADE_SERPENT_BUFF, EFFECT_7);
    TC_LOG_INFO("spells.cast", "MonkMistweaver: Heart of the Jade Serpent 443294 of {} by {}: 443421 {} for {} ms at {}%, cooldown recovery +{}%, haste +{}% (Flowing Wisdom 1262672 {})",
        monk->GetName(), source, buff ? "applied" : "missing", buff ? buff->GetDuration() : 0, pct, recovery ? recovery->GetAmount() : 0,
        haste ? haste->GetAmount() : 0, monk->HasAura(SPELL_MONK_FLOWING_WISDOM) ? "known" : "not known");
    ChiJisSwiftnessAfterAssist(monk, "Yu'lon");
}
}

// 443028 - Celestial Conduit (the channel's aura on the monk)
// "radiate ${$443039s1*$s7} healing onto up to $s3 injured allies and ${$443038s1*$s7} Nature damage onto enemies within $s6 yds over
// $d, reduced beyond $s3 targets." EFFECT_0 is a 1 s periodic trigger with no trigger spell (EffectTriggerSpell 0): each tick casts
// the heal 443039 and the damage 443038 (their scripts pick the targets). Jade Sanctuary 443059 is two label 3378 modifiers on this
// spell (EFFECT_1 damage taken -15%, EFFECT_3 heal 10% of maximum health) the core applies; its linger 448508 starts at the end.
// Unity Within 443589: the channel grants the override 443592 (443028 -> 443591); left unused, 443591 is cast at the end.
class spell_monk_celestial_conduit : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_CELESTIAL_CONDUIT_HEAL, SPELL_MONK_CELESTIAL_CONDUIT_DAMAGE, SPELL_MONK_JADE_SANCTUARY_LINGER,
            SPELL_MONK_UNITY_WITHIN_OVERRIDE, SPELL_MONK_UNITY_WITHIN_CAST })
            && ValidateSpellEffect({ { SPELL_MONK_CELESTIAL_CONDUIT, EFFECT_6 } });
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* monk = GetTarget();
        AuraEffect const* reduction = GetAura()->GetEffect(EFFECT_1);
        AuraEffect const* targets = GetAura()->GetEffect(EFFECT_2);
        AuraEffect const* radius = GetAura()->GetEffect(EFFECT_5);
        int32 const healPct = GetSpellInfo()->GetEffect(EFFECT_3).CalcValueAsInt(monk);
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Celestial Conduit 443028 of {}: channel {} ms, up to {} injured allies within {} yd; Jade Sanctuary 443059 {}: damage taken {}%, heal {}% of maximum health ({} / {})",
            monk->GetName(), GetAura()->GetDuration(), targets ? targets->GetAmount() : 0, radius ? radius->GetAmount() : 0,
            monk->HasAura(SPELL_MONK_JADE_SANCTUARY) ? "known" : "not known", reduction ? reduction->GetAmount() : 0, healPct, monk->GetHealth(), monk->GetMaxHealth());

        if (monk->HasAura(SPELL_MONK_UNITY_WITHIN))
        {
            monk->CastSpell(monk, SPELL_MONK_UNITY_WITHIN_OVERRIDE, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
            TC_LOG_INFO("spells.cast", "MonkMistweaver: Unity Within 443589 of {}: override 443592 {} (Celestial Conduit 443028 -> 443591)",
                monk->GetName(), monk->HasAura(SPELL_MONK_UNITY_WITHIN_OVERRIDE) ? "applied" : "missing");
        }
    }

    void HandleTick(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        Unit* monk = GetTarget();
        monk->CastSpell(monk, SPELL_MONK_CELESTIAL_CONDUIT_HEAL, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK, .TriggeringAura = aurEff });
        monk->CastSpell(monk, SPELL_MONK_CELESTIAL_CONDUIT_DAMAGE, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK, .TriggeringAura = aurEff });
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* monk = GetTarget();
        AuraRemoveMode const removeMode = GetTargetApplication()->GetRemoveMode();
        if (monk->HasAura(SPELL_MONK_JADE_SANCTUARY))
        {
            monk->CastSpell(monk, SPELL_MONK_JADE_SANCTUARY_LINGER, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
            Aura const* linger = monk->GetAura(SPELL_MONK_JADE_SANCTUARY_LINGER);
            AuraEffect const* reduction = monk->GetAuraEffect(SPELL_MONK_JADE_SANCTUARY_LINGER, EFFECT_0);
            TC_LOG_INFO("spells.cast", "MonkMistweaver: Jade Sanctuary 443059 of {}: Celestial Conduit ended (mode {}), linger 448508 {} for {} ms, damage taken {}%",
                monk->GetName(), uint32(removeMode), linger ? "applied" : "missing", linger ? linger->GetDuration() : 0, reduction ? reduction->GetAmount() : 0);
        }

        if (!monk->HasAura(SPELL_MONK_UNITY_WITHIN))
            return;
        if (!monk->HasAura(SPELL_MONK_UNITY_WITHIN_OVERRIDE))
        {
            TC_LOG_INFO("spells.cast", "MonkMistweaver: Unity Within 443589 of {}: Celestial Conduit ended (mode {}) with 443591 already used",
                monk->GetName(), uint32(removeMode));
            return;
        }
        // "Unity Within is automatically cast when Celestial Conduit ends if not used before expiration": the channel ran out (the
        // recast of 443591 does not end it); an interrupted or cancelled channel also ends it, so the override is spent there too
        monk->RemoveAurasDueToSpell(SPELL_MONK_UNITY_WITHIN_OVERRIDE);
        Unit* target = MonkEnemyNear(monk, 40.0f);
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Unity Within 443589 of {}: auto-cast 443591 at Celestial Conduit's end (mode {}) on {}",
            monk->GetName(), uint32(removeMode), target ? target->GetName() : monk->GetName());
        monk->CastSpell(target ? target : monk, SPELL_MONK_UNITY_WITHIN_CAST, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_monk_celestial_conduit::AfterApply, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_celestial_conduit::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_monk_celestial_conduit::AfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 443039 - Celestial Conduit (heal) / 443038 - Celestial Conduit (damage)
// The heal goes to up to 443028 EFFECT_2 ($s3 = 5) injured allies within 443028 EFFECT_5 ($s6 = 20 yd; 443039's own radius index 9 is
// 20 yd), the most injured first. The damage hits every enemy of 443038's area, "reduced beyond $s3 targets" (square root of
// $s3 / n when the spell carries no SqrtDamageAndHealingDiminishing of its own). Path of the Falling Star 1273154 adds its bonus by
// the tick's target count.
class spell_monk_celestial_conduit_tick : public SpellScript
{
    bool IsHeal() const { return GetSpellInfo()->Id == SPELL_MONK_CELESTIAL_CONDUIT_HEAL; }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* monk = GetCaster();
        AuraEffect const* cap = monk->GetAuraEffect(SPELL_MONK_CELESTIAL_CONDUIT, EFFECT_2);
        _cap = cap ? std::max(1, cap->GetAmountAsInt()) : 5;
        _found = uint32(targets.size());
        if (IsHeal())
        {
            targets.remove_if([](WorldObject const* object)
            {
                Unit const* unit = object->ToUnit();
                return !unit || unit->IsFullHealth() || !unit->IsAlive();
            });
            _found = uint32(targets.size());
            targets.sort([](WorldObject const* a, WorldObject const* b) { return a->ToUnit()->GetHealthPct() < b->ToUnit()->GetHealthPct(); });
            if (targets.size() > _cap)
                targets.resize(_cap);
        }
        _count = uint32(targets.size());
        _bonus = PathOfTheFallingStarBonus(monk, _count);
        _sqrt = 1.0f;
        if (!IsHeal() && _count > _cap && !GetSpellInfo()->SqrtDamageAndHealingDiminishing.MaxTargets)
            _sqrt = std::sqrt(float(_cap) / float(_count));

        TC_LOG_INFO("spells.cast", "MonkMistweaver: Celestial Conduit 443028 of {} tick: {} {} on {} target(s) ({} in range{}, cap {}), Path of the Falling Star 1273154 +{}%, reduced x{:.3f}",
            monk->GetName(), IsHeal() ? "heal" : "damage", GetSpellInfo()->Id, _count, _found, IsHeal() ? " injured" : "", _cap, _bonus, _sqrt);
    }

    void Calc(SpellEffectInfo const& /*effInfo*/, Unit const* /*victim*/, int32& /*amount*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= (1.0f + float(_bonus) / 100.0f) * _sqrt;
    }

    void LogHit() const
    {
        if (IsHeal())
            TC_LOG_DEBUG("spells.cast", "MonkMistweaver: Celestial Conduit 443039 of {} heals {} for {}", GetCaster()->GetName(), GetHitUnit()->GetName(), GetHitHeal());
    }

    void Register() override
    {
        if (m_scriptSpellId == SPELL_MONK_CELESTIAL_CONDUIT_HEAL)
        {
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_celestial_conduit_tick::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
            CalcHealing += SpellCalcDamageFn(spell_monk_celestial_conduit_tick::Calc);
        }
        else
        {
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_celestial_conduit_tick::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
            CalcDamage += SpellCalcDamageFn(spell_monk_celestial_conduit_tick::Calc);
        }
        AfterHit += SpellHitFn(spell_monk_celestial_conduit_tick::LogHit);
    }

    uint32 _cap = 5;
    uint32 _found = 0;
    uint32 _count = 0;
    int32 _bonus = 0;
    float _sqrt = 1.0f;
};

// 1248989 - Celestial Conduit (Windwalker talent): "After Invoking Xuen, the White Tiger you may cast Celestial Conduit within
// $1248992d". Its proc (ProcTypeMask2 0x4, any successful cast) is Invoke Xuen's cast only; on any cast the override 1248992
// (123904 -> 443028) would stay up and Xuen would never be invoked.
class spell_monk_celestial_conduit_talent : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spell = eventInfo.GetSpellInfo();
        return spell && spell->Id == InvokeXuen;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_celestial_conduit_talent::CheckProc);
    }

    static constexpr uint32 InvokeXuen = 123904;
};

// 123904 - Invoke Xuen, the White Tiger
// "Xuen attacks your primary target, and strikes 3 enemies within $123996A1 yards every $123999t1 sec with Tiger Lightning": the
// summoned Xuen 63508 has no script of its own, so its driver 123999 (periodic 123996, 3 targets) is applied here with the monk as
// the original caster.
class spell_monk_invoke_xuen : public SpellScript
{
    static constexpr uint32 XuenEntry = 63508;
    static constexpr uint32 CracklingTigerLightningDriver = 123999;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ CracklingTigerLightningDriver });
    }

    void HandleAfterCast() const
    {
        Unit* monk = GetCaster();
        std::list<TempSummon*> xuens;
        monk->GetAllMinionsByEntry(xuens, XuenEntry);
        for (TempSummon* xuen : xuens)
        {
            if (xuen->HasAura(CracklingTigerLightningDriver))
                continue;
            CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
            args.SetOriginalCaster(monk->GetGUID());
            xuen->CastSpell(xuen, CracklingTigerLightningDriver, args);
            TC_LOG_INFO("spells.cast", "MonkWindwalker: Invoke Xuen 123904 of {}: Xuen {} drives Crackling Tiger Lightning 123999 ({})",
                monk->GetName(), xuen->GetGUID().GetCounter(), xuen->HasAura(CracklingTigerLightningDriver) ? "applied" : "missing");
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_invoke_xuen::HandleAfterCast);
    }
};

// 123996 - Crackling Tiger Lightning
// Xuen's strike scales with its summoner: $123996s1 is BonusCoefficientFromAP of the monk's attack power, not the effigy's own.
class spell_monk_crackling_tiger_lightning : public SpellScript
{
    void CalcOwnerDamage(SpellEffectInfo const& effInfo, Unit const* /*victim*/, int32& amount, int32& /*flatMod*/, float& /*pctMod*/) const
    {
        Unit const* xuen = GetCaster();
        Unit const* monk = xuen->GetOwner();
        if (!monk || !monk->IsPlayer())
            return;
        amount = int32(monk->GetTotalAttackPowerValue(BASE_ATTACK) * effInfo.BonusCoefficientFromAP);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_monk_crackling_tiger_lightning::CalcOwnerDamage);
    }
};

// 443591 - Unity Within ("call upon all of the August Celestials at once to assist you at $s1% effectiveness", EFFECT_0 200)
// The assists are the hero tree's own celestial effects the monk knows: Xuen's claw (Courage of the White Tiger 443087, then
// Strength of the Black Ox 443110's 443112), Yu'lon's Heart of the Jade Serpent 443421 (443294's 8 s) and Chi-Ji's Swiftness 443569.
class spell_monk_unity_within : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_HEART_OF_THE_JADE_SERPENT, EFFECT_0 } })
            && ValidateSpellInfo({ SPELL_MONK_UNITY_WITHIN_OVERRIDE, SPELL_MONK_COURAGE_OF_THE_WHITE_TIGER_CLAW });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* monk = GetCaster();
        monk->RemoveAurasDueToSpell(SPELL_MONK_UNITY_WITHIN_OVERRIDE);
        int32 const pct = GetEffectValue();
        Unit* enemy = GetHitUnit() && monk->IsValidAttackTarget(GetHitUnit()) ? GetHitUnit() : nullptr;
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Unity Within 443589 of {}: 443591 calls the August Celestials at {}% ({})",
            monk->GetName(), pct, GetSpell()->IsTriggered() ? "auto-cast" : "recast");
        if (monk->HasAura(SPELL_MONK_COURAGE_OF_THE_WHITE_TIGER))
            XuenAssist(monk, enemy, pct, "Unity Within 443591");
        if (monk->HasAura(SPELL_MONK_HEART_OF_THE_JADE_SERPENT))
            HeartOfTheJadeSerpent(monk, sSpellMgr->AssertSpellInfo(SPELL_MONK_HEART_OF_THE_JADE_SERPENT, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValueAsInt(monk),
                pct, "Unity Within 443591");
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_unity_within::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 443294 - Heart of the Jade Serpent: "Thunder Focus Tea calls upon Yu'lon ... for ${$s1/1000} sec" (EFFECT_0 8000).
// 1262667 - Yu'lon's Avatar: "Vivify and Sheilun's Gift have a chance to trigger Heart of the Jade Serpent for ${$s1/1000} sec at
// $s2% effectiveness" (EFFECT_0 4000, EFFECT_1 100; SpellProcsPerMinute 148). Both proc on a successful cast (ProcTypeMask2 0x4).
class spell_monk_heart_of_the_jade_serpent : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_HEART_OF_THE_JADE_SERPENT_BUFF });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spell = eventInfo.GetSpellInfo();
        if (!spell)
            return false;
        if (GetId() == SPELL_MONK_HEART_OF_THE_JADE_SERPENT)
            return spell->Id == SPELL_MONK_THUNDER_FOCUS_TEA || IsWindwalkerCall(spell->Id);
        return spell->Id == SPELL_MONK_VIVIFY || spell->Id == SPELL_MONK_SHEILUNS_GIFT;
    }

    // Windwalker: "Strike of the Windlord and Whirling Dragon Punch call upon Yu'lon ... for $443421d" (the buff's own duration).
    static bool IsWindwalkerCall(uint32 spellId)
    {
        return spellId == StrikeOfTheWindlord || spellId == WhirlingDragonPunch;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo) const
    {
        std::string const source = Trinity::StringFormat("{} {}", GetId() == SPELL_MONK_HEART_OF_THE_JADE_SERPENT ? "443294" : "Yu'lon's Avatar 1262667",
            eventInfo.GetSpellInfo()->Id);
        // 443294 is full strength; Yu'lon's Avatar 1262667 "at $s2% effectiveness" (EFFECT_1)
        AuraEffect const* effectiveness = GetId() == SPELL_MONK_YULONS_AVATAR ? GetAura()->GetEffect(EFFECT_1) : nullptr;
        int32 const durationMs = IsWindwalkerCall(eventInfo.GetSpellInfo()->Id)
            ? sSpellMgr->AssertSpellInfo(SPELL_MONK_HEART_OF_THE_JADE_SERPENT_BUFF, DIFFICULTY_NONE)->GetMaxDuration()
            : aurEff->GetAmountAsInt();
        HeartOfTheJadeSerpent(GetTarget(), durationMs, effectiveness ? effectiveness->GetAmountAsInt() : 100, source.c_str());
    }

    static constexpr uint32 StrikeOfTheWindlord = 392983;
    static constexpr uint32 WhirlingDragonPunch = 152175;

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_heart_of_the_jade_serpent::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_monk_heart_of_the_jade_serpent::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 443421 - Heart of the Jade Serpent (buff): EFFECT_7's haste (10) is Flowing Wisdom 1262672's ("increases your haste by $443421s8%
// while active"); without the talent it is 0.
class spell_monk_heart_of_the_jade_serpent_buff : public AuraScript
{
    void CalcHaste(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        Unit const* caster = GetCaster();
        if (!caster || !caster->HasAura(SPELL_MONK_FLOWING_WISDOM))
            amount = 0;
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_monk_heart_of_the_jade_serpent_buff::CalcHaste, EFFECT_7, SPELL_AURA_MOD_MELEE_RANGED_CASTING_HASTE);
    }
};

// 443087 - Courage of the White Tiger: "Tiger Palm, Vivify, and Sheilun's Gift have a chance to cause Xuen to claw a nearby enemy"
// (SpellProcsPerMinute 144). 460127 (one charge) is the guaranteed next activation after Invoke Yu'lon / Invoke Chi-Ji.
class spell_monk_courage_of_the_white_tiger : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_COURAGE_OF_THE_WHITE_TIGER_CLAW });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spell = eventInfo.GetSpellInfo();
        if (!spell || (spell->Id != SPELL_MONK_TIGER_PALM && spell->Id != SPELL_MONK_VIVIFY && spell->Id != SPELL_MONK_SHEILUNS_GIFT))
            return false;
        if (GetId() == SPELL_MONK_COURAGE_OF_THE_WHITE_TIGER_READY)
            return true;
        // One activation per cast: a cast raises more than one proc event (Tiger Palm's damage and its helpful self effect), so the
        // cast the guaranteed 460127 took, or this talent already rolled, is not rolled again once 460127's charge is gone.
        ObjectGuid const castId = eventInfo.GetProcSpell() ? eventInfo.GetProcSpell()->m_castId : ObjectGuid::Empty;
        if (!castId.IsEmpty() && castId == _castId)
            return false;
        _castId = castId;
        return !GetTarget()->HasAura(SPELL_MONK_COURAGE_OF_THE_WHITE_TIGER_READY);
    }

    void HandleProc(ProcEventInfo& eventInfo) const
    {
        Unit* monk = GetTarget();
        Unit* target = eventInfo.GetActionTarget();
        // Tiger Palm's own target was attacked on purpose; any other target must already be in the fight (MonkEnemyNear's rule)
        bool const attacked = eventInfo.GetSpellInfo()->Id == SPELL_MONK_TIGER_PALM || (target && monk->IsInCombatWith(target));
        Unit* enemy = target && attacked && monk->IsValidAttackTarget(target) ? target : nullptr;
        std::string const source = Trinity::StringFormat("{} {}", GetId() == SPELL_MONK_COURAGE_OF_THE_WHITE_TIGER_READY ? "460127 (guaranteed)" : "chance",
            eventInfo.GetSpellInfo()->Id);
        XuenAssist(monk, enemy, 100, source.c_str());
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_courage_of_the_white_tiger::CheckProc);
        OnProc += AuraProcFn(spell_monk_courage_of_the_white_tiger::HandleProc);
    }

    ObjectGuid _castId;
};

// 457917 - Courage of the White Tiger (Xuen's claw): "healing a nearby ally for $443087s2% of the damage done" (EFFECT_1 100), the
// most injured group member within 40 yd. The cast's custom argument is the assist's effectiveness percent (Unity Within: 200).
class spell_monk_courage_of_the_white_tiger_claw : public SpellScript
{
    int32 Effectiveness() const
    {
        if (int32 const* pct = std::any_cast<int32>(&GetSpell()->m_customArg))
            return *pct;
        return 100;
    }

    void CalcClaw(SpellEffectInfo const& /*effInfo*/, Unit const* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= float(Effectiveness()) / 100.0f;
    }

    void AfterClaw() const
    {
        Unit* monk = GetCaster();
        int32 const damage = GetHitDamage();
        AuraEffect const* share = monk->GetAuraEffect(SPELL_MONK_COURAGE_OF_THE_WHITE_TIGER, EFFECT_1);
        int32 const pct = share ? share->GetAmountAsInt() : 100;
        Unit* ally = MostInjuredMemberNear(monk, 40.0f);
        uint32 healed = 0;
        if (ally && damage > 0)
        {
            HealInfo healInfo(monk, ally, uint32(CalculatePct(damage, pct)), GetSpellInfo(), GetSpellInfo()->GetSchoolMask());
            monk->HealBySpell(healInfo);
            healed = healInfo.GetEffectiveHeal();
        }
        // 443087 EFFECT_1 is 100 in DB2; Mistweaver Monk 1258138 EFFECT_22 adds +100 to label 3429's second effect (200)
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Courage of the White Tiger 443087 of {}: Xuen's claw 457917 at {}% hits {} for {}, heals {} for {} ({}% of the damage, DB2 base {}%, {} effective)",
            monk->GetName(), Effectiveness(), GetHitUnit()->GetName(), damage, ally ? ally->GetName() : "nobody",
            CalculatePct(damage, pct), pct, int32(sSpellMgr->AssertSpellInfo(SPELL_MONK_COURAGE_OF_THE_WHITE_TIGER, DIFFICULTY_NONE)->GetEffect(EFFECT_1).BasePoints), healed);
        ChiJisSwiftnessAfterAssist(monk, "Xuen");
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_monk_courage_of_the_white_tiger_claw::CalcClaw);
        AfterHit += SpellHitFn(spell_monk_courage_of_the_white_tiger_claw::AfterClaw);
    }
};

// 322118 - Invoke Yu'lon, the Jade Serpent / 325197 - Invoke Chi-Ji, the Red Crane: Courage of the White Tiger 443087 "Invoke Yu'lon,
// the Jade Serpent or Invoke Chi-Ji, the Red Crane guarantees your next cast activates this effect" (460127).
class spell_monk_courage_of_the_white_tiger_invoke : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_COURAGE_OF_THE_WHITE_TIGER_READY });
    }

    bool Load() override { return GetCaster()->HasAura(SPELL_MONK_COURAGE_OF_THE_WHITE_TIGER); }

    void HandleAfterCast() const
    {
        Unit* monk = GetCaster();
        monk->CastSpell(monk, SPELL_MONK_COURAGE_OF_THE_WHITE_TIGER_READY, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        Aura const* ready = monk->GetAura(SPELL_MONK_COURAGE_OF_THE_WHITE_TIGER_READY);
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Courage of the White Tiger 443087 of {}: invoke {} grants 460127 {} for {} ms",
            monk->GetName(), GetSpellInfo()->Id, ready ? "applied" : "missing", ready ? ready->GetDuration() : 0);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_courage_of_the_white_tiger_invoke::HandleAfterCast);
    }
};

// 322118 - Invoke Yu'lon, the Jade Serpent: "Yu'lon will heal injured allies with Soothing Breath, healing the target and up to $s2
// allies for $343737o1 over $343737d." EFFECT_2 ticks every second while Yu'lon is out (25 s); once the last Soothing Breath 343737 has
// ended, a new one goes on the most injured group member within 40 yd (retail: one breath after another, three allies each).
class spell_monk_invoke_yulon : public AuraScript
{
    static constexpr uint32 SoothingBreath = 343737;
    static constexpr float Range = 40.0f;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SoothingBreath });
    }

    void HandleTick(AuraEffect const* /*aurEff*/)
    {
        Unit* monk = GetTarget();
        if (!_breathTarget.IsEmpty())
            if (Unit* last = ObjectAccessor::GetUnit(*monk, _breathTarget))
                if (last->HasAura(SoothingBreath, monk->GetGUID()))
                    return;

        Unit* lowest = nullptr;
        for (Unit* member : MistweaverGroupMembers(monk))
            if (!member->IsFullHealth() && monk->IsWithinDistInMap(member, Range) && (!lowest || member->GetHealthPct() < lowest->GetHealthPct()))
                lowest = member;
        if (!lowest)
            return;

        _breathTarget = lowest->GetGUID();
        monk->CastSpell(lowest, SoothingBreath, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Yu'lon of {} breathes Soothing Breath on {} ({:.1f}% health)", monk->GetName(), lowest->GetName(),
            lowest->GetHealthPct());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_invoke_yulon::HandleTick, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
    }

    ObjectGuid _breathTarget;
};

// 343737 - Soothing Breath: heals its target and Invoke Yu'lon's EFFECT_1 (2) more allies within 8 yd of it, the most injured first.
class spell_monk_soothing_breath : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_INVOKE_YULON, EFFECT_1 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        Unit const* main = GetExplTargetUnit();
        targets.remove_if([](WorldObject const* target) { return !target->IsPlayer() || !target->ToUnit()->IsAlive(); });
        targets.sort([main](WorldObject const* a, WorldObject const* b)
        {
            if (a == main || b == main)
                return a == main && b != main;
            return a->ToUnit()->GetHealthPct() < b->ToUnit()->GetHealthPct();
        });
        int32 const allies = int32(sSpellMgr->AssertSpellInfo(SPELL_MONK_INVOKE_YULON, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValue());
        std::size_t const extra = allies > 0 ? std::size_t(allies) : 0;
        if (targets.size() > extra + 1)
            targets.resize(extra + 1);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_soothing_breath::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 443112 - Strength of the Black Ox: "Your next Enveloping Mist's cast time is reduced by $s1% and causes Niuzao to grant an absorb
// shield to $443113s3 nearby allies" (EFFECT_0 -50 cast time on class mask word 2 0x8000; 443113 EFFECT_2 5). The DB2 proc (one charge,
// ProcTypeMask 0x4010) would let any spell consume it: only Enveloping Mist 124682 does. Stampede of the Ancients 1262756: "$s2% more
// effective on your primary target" (EFFECT_1 400), the Enveloping Mist's target.
class spell_monk_strength_of_the_black_ox : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_STRENGTH_OF_THE_BLACK_OX_ABSORB, EFFECT_2 }, { SPELL_MONK_STAMPEDE_OF_THE_ANCIENTS, EFFECT_1 } });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_MONK_ENVELOPING_MIST;
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        _consumed = true;
        Unit* monk = GetTarget();
        Unit* primary = eventInfo.GetActionTarget() ? eventInfo.GetActionTarget() : monk;
        monk->CastSpell(primary, SPELL_MONK_STRENGTH_OF_THE_BLACK_OX_ABSORB, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        int32 const want = sSpellMgr->AssertSpellInfo(SPELL_MONK_STRENGTH_OF_THE_BLACK_OX_ABSORB, DIFFICULTY_NONE)->GetEffect(EFFECT_2).CalcValueAsInt(monk);
        uint32 shielded = 0;
        int32 absorb = 0;
        for (Unit* member : MistweaverGroupMembers(monk))
            if (AuraEffect const* shield = member->GetAuraEffect(SPELL_MONK_STRENGTH_OF_THE_BLACK_OX_ABSORB, EFFECT_0, monk->GetGUID()))
            {
                ++shielded;
                if (member != primary)
                    absorb = shield->GetAmountAsInt();
            }
        int32 primaryBefore = 0;
        int32 primaryAfter = 0;
        int32 stampede = 0;
        if (AuraEffect* shield = primary->GetAuraEffect(SPELL_MONK_STRENGTH_OF_THE_BLACK_OX_ABSORB, EFFECT_0, monk->GetGUID()))
        {
            primaryBefore = primaryAfter = shield->GetAmountAsInt();
            if (AuraEffect const* bonus = monk->GetAuraEffect(SPELL_MONK_STAMPEDE_OF_THE_ANCIENTS, EFFECT_1))
            {
                stampede = bonus->GetAmountAsInt();
                primaryAfter = int32(primaryBefore + CalculatePct(int64(primaryBefore), stampede));
                shield->ChangeAmount(primaryAfter);
            }
        }
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Strength of the Black Ox 443110 of {}: 443112 consumed by Enveloping Mist 124682 on {}: 443113 on {} of {} allies, absorb {} each, primary {} -> {} (Stampede of the Ancients 1262756 +{}%)",
            monk->GetName(), primary->GetName(), shielded, want, absorb, primaryBefore, primaryAfter, stampede);
    }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        AuraRemoveMode const mode = GetTargetApplication()->GetRemoveMode();
        if (!_consumed && mode != AURA_REMOVE_BY_EXPIRE && mode != AURA_REMOVE_BY_DEATH)
            TC_LOG_INFO("spells.cast", "MonkMistweaver: Strength of the Black Ox 443110 of {}: 443112 consumed by a non-Enveloping-Mist spell (mode {})",
                GetTarget()->GetName(), uint32(mode));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_strength_of_the_black_ox::CheckProc);
        OnProc += AuraProcFn(spell_monk_strength_of_the_black_ox::HandleProc);
        AfterEffectRemove += AuraEffectRemoveFn(spell_monk_strength_of_the_black_ox::AfterRemove, EFFECT_0, SPELL_AURA_ADD_PCT_MODIFIER, AURA_EFFECT_HANDLE_REAL);
    }

    bool _consumed = false;
};

// 443113 - Strength of the Black Ox (absorb): "$443113s3 nearby allies" (EFFECT_2 5), the primary target first, then injured members.
class spell_monk_strength_of_the_black_ox_absorb : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        int32 const count = GetEffectInfo(EFFECT_2).CalcValueAsInt(GetCaster());
        Trinity::SelectRandomInjuredTargets(targets, std::max(count, 1), true, GetExplTargetUnit());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_strength_of_the_black_ox_absorb::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
    }
};

// 443571 - Inner Compass: "You switch between alignments every $t1 sec, increasing a corresponding secondary stat by $443572s1%"
// (EFFECT_0 periodic dummy 8000 ms): Crane 443572 (haste), Tiger 443575 (critical strike), Ox 443574 (versatility), Serpent 443576
// (mastery), in that order.
class spell_monk_inner_compass : public AuraScript
{
    static constexpr std::array<uint32, 4> Stances = { SPELL_MONK_CRANE_STANCE, SPELL_MONK_TIGER_STANCE, SPELL_MONK_OX_STANCE, SPELL_MONK_SERPENT_STANCE };

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_CRANE_STANCE, SPELL_MONK_TIGER_STANCE, SPELL_MONK_OX_STANCE, SPELL_MONK_SERPENT_STANCE });
    }

    void Switch(char const* why)
    {
        Unit* target = GetTarget();
        for (uint32 stance : Stances)
            target->RemoveAurasDueToSpell(stance);
        uint32 const stance = Stances[_next];
        _next = (_next + 1) % Stances.size();
        target->CastSpell(target, stance, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        AuraEffect const* stat = target->GetAuraEffect(stance, EFFECT_0);
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Inner Compass 443571 of {} ({}): alignment {} {} +{}%",
            target->GetName(), why, stance, stat ? "applied" : "missing", stat ? stat->GetAmount() : 0);
    }

    void AfterApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) { Switch("learned"); }
    void HandleTick(AuraEffect const* /*aurEff*/) { Switch("8 s tick"); }

    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        for (uint32 stance : Stances)
            GetTarget()->RemoveAurasDueToSpell(stance);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_monk_inner_compass::AfterApply, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_inner_compass::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_monk_inner_compass::AfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

    std::size_t _next = 0;
};

// 1260511 - Spiritfont: "Rising Sun Kick and Vivify have a chance to activate Spiritfont" (SpellProcsPerMinute 86).
// 1260680 - Spiritfont: "Thunder Focus Tea activates Spiritfont" (EFFECT_0 proc trigger 1260565; its spell_proc row and this check
// keep it to Thunder Focus Tea 116680).
class spell_monk_spiritfont_proc : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_SPIRITFONT_BUFF });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spell = eventInfo.GetSpellInfo();
        if (!spell)
            return false;
        if (GetId() == SPELL_MONK_SPIRITFONT_TFT)
            return spell->Id == SPELL_MONK_THUNDER_FOCUS_TEA;
        return spell->Id == SPELL_MONK_RISING_SUN_KICK || spell->Id == SPELL_MONK_VIVIFY;
    }

    void HandleProc(ProcEventInfo& eventInfo) const
    {
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Spiritfont {} of {}: proc from {} activates 1260565", GetId(), GetTarget()->GetName(),
            eventInfo.GetSpellInfo()->Id);
        if (GetId() == SPELL_MONK_SPIRITFONT)
            GetTarget()->CastSpell(GetTarget(), SPELL_MONK_SPIRITFONT_BUFF, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_spiritfont_proc::CheckProc);
        OnProc += AuraProcFn(spell_monk_spiritfont_proc::HandleProc);
    }
};

// 1260565 - Spiritfont (the activation): "your next Enveloping Mist's cast time is reduced by $1260565s3% and channel Soothing Mist from
// you onto up to $s2 allies at $s1% effectiveness for $1260670d" (1260511 EFFECT_0 20, EFFECT_1 5; 1260565 EFFECT_2 -50; 1260670 8 s).
// The activation stacks to 2; the Enveloping Mist that consumes one stack starts 1260670 and the Soothing Mists 1260617 on the injured
// members first; with 1260680 each of them also gets a Chi Cocoon 1260681. The cocoons share one Chi Cocoon at 1260680 EFFECT_0 (30)%
// effectiveness (1260681 EFFECT_1 36% of the monk's maximum health), split evenly: retail logs show the same total absorb on 3, 4 and 5
// targets of one activation.
class spell_monk_spiritfont_buff : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_SPIRITFONT_ACTIVE, SPELL_MONK_SPIRITFONT_SOOTHING_MIST })
            && ValidateSpellEffect({ { SPELL_MONK_SPIRITFONT_CHI_COCOON, EFFECT_1 }, { SPELL_MONK_SPIRITFONT, EFFECT_1 } });
    }

    void StartChannel() const
    {
        Unit* monk = GetTarget();
        SpellInfo const* talent = sSpellMgr->AssertSpellInfo(SPELL_MONK_SPIRITFONT, DIFFICULTY_NONE);
        int32 const pct = talent->GetEffect(EFFECT_0).CalcValueAsInt(monk);
        int32 const count = talent->GetEffect(EFFECT_1).CalcValueAsInt(monk);
        monk->CastSpell(monk, SPELL_MONK_SPIRITFONT_ACTIVE, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        Aura const* active = monk->GetAura(SPELL_MONK_SPIRITFONT_ACTIVE);
        int32 const duration = active ? active->GetDuration() : 8000;

        uint32 injured = 0;
        std::vector<Unit*> targets = GroupMembersNearInjuredFirst(monk, 40.0f, &injured);
        if (targets.size() > uint32(std::max(count, 0)))
            targets.resize(std::max(count, 0));
        for (Unit* target : targets)
            monk->CastSpell(target, SPELL_MONK_SPIRITFONT_SOOTHING_MIST, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .SpellValueOverrides = { { SPELLVALUE_DURATION, duration } }
            });
        uint32 misted = 0;
        for (Unit* target : targets)
            if (target->HasAura(SPELL_MONK_SPIRITFONT_SOOTHING_MIST, monk->GetGUID()))
                ++misted;
        AuraEffect const* castTime = GetAura()->GetEffect(EFFECT_2);
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Spiritfont 1260511 of {}: 1260565 next Enveloping Mist cast time {}%, 1260670 {} for {} ms, Soothing Mist 1260617 at {}% on {} of {} wanted ({} injured) [{}]",
            monk->GetName(), castTime ? castTime->GetAmount() : 0, active ? "applied" : "missing", duration, pct, misted, count, injured, NamesOf(targets));

        AuraEffect const* cocoonPct = monk->GetAuraEffect(SPELL_MONK_SPIRITFONT_TFT, EFFECT_0);
        if (!cocoonPct)
            return;
        if (targets.empty())
            return;
        int32 const fullPct = sSpellMgr->AssertSpellInfo(SPELL_MONK_SPIRITFONT_CHI_COCOON, DIFFICULTY_NONE)->GetEffect(EFFECT_1).CalcValueAsInt(monk);
        int32 const total = int32(CalculatePct(CalculatePct(monk->GetMaxHealth(), fullPct), cocoonPct->GetAmountAsInt()));
        int32 const absorb = total / int32(targets.size());
        uint32 cocooned = 0;
        for (Unit* target : targets)
        {
            monk->CastSpell(target, SPELL_MONK_SPIRITFONT_CHI_COCOON, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, absorb } }
            });
            if (target->HasAura(SPELL_MONK_SPIRITFONT_CHI_COCOON, monk->GetGUID()))
                ++cocooned;
        }
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Spiritfont 1260680 of {}: Chi Cocoon 1260681 at {}% ({}% of {} maximum health = {}) split {} each on {} of {} Spiritfont targets",
            monk->GetName(), cocoonPct->GetAmount(), fullPct, monk->GetMaxHealth(), total, absorb, cocooned, targets.size());
    }

    // One Enveloping Mist cast procs this aura in more than one spell phase; it consumes one stack.
    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        Spell const* procSpell = eventInfo.GetProcSpell();
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_MONK_ENVELOPING_MIST && procSpell && procSpell->m_castId != _consumedBy;
    }

    void HandleProc(ProcEventInfo& eventInfo)
    {
        _consumedBy = eventInfo.GetProcSpell()->m_castId;
        StartChannel();
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Spiritfont 1260511 of {}: one 1260565 stack of {} consumed by Enveloping Mist 124682", GetTarget()->GetName(),
            uint32(GetAura()->GetStackAmount()));
        GetAura()->ModStackAmount(-1);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_spiritfont_buff::CheckProc);
        OnProc += AuraProcFn(spell_monk_spiritfont_buff::HandleProc);
    }

    ObjectGuid _consumedBy;
};

// 1260617 - Soothing Mist (Spiritfont's): at 1260511 EFFECT_0 (20)% effectiveness. "If Spiritfont's Soothing Mists heal a full health
// target, they will jump to another injured ally": a tick on a full-health target moves the mist to an injured member within 40 yd
// that has none, with the time left.
class spell_monk_spiritfont_soothing_mist : public AuraScript
{
    void CalcHeal(AuraEffect const* /*aurEff*/, Unit* /*victim*/, int32& /*healing*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit const* caster = GetCaster();
        int32 const pct = caster ? sSpellMgr->AssertSpellInfo(SPELL_MONK_SPIRITFONT, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValueAsInt(caster) : 20;
        pctMod *= float(pct) / 100.0f;
    }

    void HandleTick(AuraEffect const* /*aurEff*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetTarget();
        if (!caster || !target->IsFullHealth())
            return;
        Unit* next = nullptr;
        for (Unit* member : MistweaverGroupMembers(caster))
            if (!member->IsFullHealth() && !member->HasAura(SPELL_MONK_SPIRITFONT_SOOTHING_MIST, caster->GetGUID()) && caster->IsWithinDistInMap(member, 40.0f)
                && (!next || member->GetHealthPct() < next->GetHealthPct()))
                next = member;
        if (!next)
            return;
        int32 const left = GetAura()->GetDuration();
        PreventDefaultAction();
        caster->CastSpell(next, SPELL_MONK_SPIRITFONT_SOOTHING_MIST, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .SpellValueOverrides = { { SPELLVALUE_DURATION, left } }
        });
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Spiritfont 1260511 of {}: Soothing Mist 1260617 jumps from full-health {} to {} with {} ms left",
            caster->GetName(), target->GetName(), next->GetName(), left);
        GetAura()->Remove();
    }

    void Register() override
    {
        DoEffectCalcDamageAndHealing += AuraEffectCalcHealingFn(spell_monk_spiritfont_soothing_mist::CalcHeal, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_spiritfont_soothing_mist::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_HEAL);
    }
};

// 185099 - Rising Sun Kick (damage): logs the HealingAndDamage modifier the core applies from Yu'lon's Knowledge 443625 ("Rising Sun Kick
// damage increased by $s1%", EFFECT_0 15) and Spiritfont 1260677 (EFFECT_1 10, +$s3 = 50% while 1260670 is active) - both are class
// mask word 1 0x80 percent modifiers the core applies unaided; this script only reads them.
class spell_monk_rising_sun_kick_modifiers : public SpellScript
{
    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER
            && (GetCaster()->HasAura(SPELL_MONK_YULONS_KNOWLEDGE) || GetCaster()->HasAura(SPELL_MONK_SPIRITFONT_BONUS));
    }

    void LogModifier() const
    {
        Player const* monk = GetCaster()->ToPlayer();
        float multiplier = 1.0f;
        monk->ApplySpellMod(GetSpellInfo(), SpellModOp::HealingAndDamage, multiplier);
        AuraEffect const* knowledge = monk->GetAuraEffect(SPELL_MONK_YULONS_KNOWLEDGE, EFFECT_0);
        AuraEffect const* spiritfont = monk->GetAuraEffect(SPELL_MONK_SPIRITFONT_BONUS, EFFECT_1);
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Yu'lon's Knowledge 443625 of {}: Rising Sun Kick 185099 on {} damage modifier x{:.4f} (443625 +{}%, Spiritfont 1260677 +{}%, 1260670 {})",
            monk->GetName(), GetHitUnit()->GetName(), multiplier, knowledge ? knowledge->GetAmount() : 0, spiritfont ? spiritfont->GetAmount() : 0,
            monk->HasAura(SPELL_MONK_SPIRITFONT_ACTIVE) ? "active" : "inactive");
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_monk_rising_sun_kick_modifiers::LogModifier);
    }
};

namespace MonkTierSet
{
    static constexpr uint32 Windwalker2pc = 1296621;
    static constexpr uint32 Windwalker4pcBuff = 1297033;
    static constexpr uint32 Mistweaver4pc = 1296620;
    static constexpr uint32 Mistweaver4pcBuff = 1296687;
}

// A Fists of Fury strike the 2-piece adds deals this percent of a regular one.
struct FistsOfFuryEffectiveness
{
    int32 Pct = 100;
};

// 113656 - Fists of Fury
// EFFECT_2 is a PERIODIC_DUMMY that drives the channel: the tooltip's five 117418 hits are spread evenly over the
// channel's ticks, so a channel cut short deals its share. EFFECT_1's 120086 stun is not cast: the spell's
// description has no stun.
class spell_monk_fists_of_fury : public AuraScript
{
    static constexpr uint32 Hits = 5;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_FISTS_OF_FURY_DAMAGE });
    }

    void HandlePeriodic(AuraEffect const* aurEff) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        uint32 const total = std::max<uint32>(1, aurEff->GetTotalTicks());
        uint32 const tick = aurEff->GetTickNumber();
        if (tick * Hits / total == (tick - 1) * Hits / total)
            return;

        Unit* primary = nullptr;
        if (!caster->m_unitData->ChannelObjects.empty())
            primary = ObjectAccessor::GetUnit(*caster, caster->m_unitData->ChannelObjects[0]);
        if (!primary || primary == caster)
            primary = caster->GetVictim();

        caster->CastSpell(primary, SPELL_MONK_FISTS_OF_FURY_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff
        });
    }

    // Windwalker 12.1 class set 2-piece (1296621): one more strike at the channel's start, at effect 0 percent.
    void AfterApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;
        AuraEffect const* twoPiece = caster->GetAuraEffect(MonkTierSet::Windwalker2pc, EFFECT_0);
        if (!twoPiece)
            return;

        Unit* primary = nullptr;
        if (!caster->m_unitData->ChannelObjects.empty())
            primary = ObjectAccessor::GetUnit(*caster, caster->m_unitData->ChannelObjects[0]);
        if (!primary || primary == caster)
            primary = caster->GetVictim();
        if (!primary)
            return;

        caster->CastSpell(primary, SPELL_MONK_FISTS_OF_FURY_DAMAGE, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_FULL_MASK,
            .TriggeringAura = aurEff,
            .CustomArg = FistsOfFuryEffectiveness{ twoPiece->GetAmountAsInt() }
        });
        TC_LOG_INFO("spells.cast", "TierSet: Windwalker 2pc {} Fists of Fury opening strike on '{}' at {}%", caster->GetName(), primary->GetName(), twoPiece->GetAmountAsInt());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_fists_of_fury::HandlePeriodic, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
        AfterEffectApply += AuraEffectApplyFn(spell_monk_fists_of_fury::AfterApply, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 117418 - Fists of Fury (damage)
// The channel's target takes the full hit; every other enemy in the cone takes 113656 EFFECT_5 percent of it.
class spell_monk_fists_of_fury_damage : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_FISTS_OF_FURY, EFFECT_5 } });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* primary = GetExplTargetUnit();
        if (!primary || GetHitUnit() == primary)
            return;

        SpellInfo const* channel = sSpellMgr->AssertSpellInfo(SPELL_MONK_FISTS_OF_FURY, GetCastDifficulty());
        SetHitDamage(CalculatePct(GetHitDamage(), channel->GetEffect(EFFECT_5).CalcValue(GetCaster())));
    }

    void CalcEffectiveness(SpellEffectInfo const& /*effectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (FistsOfFuryEffectiveness const* effectiveness = std::any_cast<FistsOfFuryEffectiveness>(&GetSpell()->m_customArg))
            pctMod *= effectiveness->Pct / 100.0f;
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_fists_of_fury_damage::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        CalcDamage += SpellCalcDamageFn(spell_monk_fists_of_fury_damage::CalcEffectiveness);
    }
};

namespace WindwalkerSpells
{
    static constexpr uint32 MasteryComboStrikes = 115636;
    static constexpr uint32 HitComboTalent = 196740;
    static constexpr uint32 HitComboBuff = 196741;
    static constexpr uint32 DualThreatOverride = 451835;
    static constexpr uint32 ComboBreakerTalent = 137384;
    static constexpr uint32 ComboBreakerBuff = 116768;
    static constexpr uint32 RushingWindKickTalent = 1250566;
    static constexpr uint32 RushingWindKickBuff = 1250554;
    static constexpr uint32 RushingWindKick = 467307;
    static constexpr uint32 WhirlingDragonPunch = 152175;
    static constexpr uint32 WhirlingDragonPunchEnabler = 196742;
    static constexpr uint32 ZenithStomp = 1272696;
    static constexpr uint32 TouchOfDeath = 322109;
    static constexpr uint32 StrikeOfTheWindlord = 392983;
    static constexpr uint32 SlicingWinds = 1217413;
    static constexpr uint32 CracklingJadeLightning = 117952;
    static constexpr uint32 ExpelHarm = 322101;
    static constexpr uint32 FlyingSerpentKick = 101545;

    // The abilities that trigger Combo Strikes (SimulationCraft's may_combo_strike set).
    static bool IsComboStrikeAbility(uint32 spellId)
    {
        switch (spellId)
        {
            case SPELL_MONK_TIGER_PALM:
            case SPELL_MONK_BLACKOUT_KICK:
            case SPELL_MONK_RISING_SUN_KICK:
            case SPELL_MONK_FISTS_OF_FURY:
            case SPELL_MONK_SPINNING_CRANE_KICK:
            case SPELL_MONK_CELESTIAL_CONDUIT:
            case RushingWindKick:
            case WhirlingDragonPunch:
            case ZenithStomp:
            case TouchOfDeath:
            case StrikeOfTheWindlord:
            case SlicingWinds:
            case CracklingJadeLightning:
            case ExpelHarm:
            case FlyingSerpentKick:
                return true;
            default:
                return false;
        }
    }
}

// 115636 - Mastery: Combo Strikes
// "Your abilities deal ${$s1}.1% more damage when they are not a repeat of the previous ability." The aura keeps the last
// combo strike ability; spell_monk_combo_strikes_tracker feeds it every non-triggered cast and the damage hook reads it.
// Hit Combo 196740 adds a 196741 stack on each combo strike and drops them on a repeat.
class spell_monk_mastery_combo_strikes : public AuraScript
{
public:
    // Called from outside the aura's hooks: the monk is passed in, the script's hook accessors are not used.
    void OnAbility(Unit* monk, uint32 spellId)
    {
        _active = spellId != _lastSpellId;
        _lastSpellId = spellId;
        if (!monk->HasAura(WindwalkerSpells::HitComboTalent))
            return;
        if (_active)
            monk->CastSpell(monk, WindwalkerSpells::HitComboBuff, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        else
            monk->RemoveAurasDueToSpell(WindwalkerSpells::HitComboBuff);
    }

    bool IsComboStrike() const { return _active; }

    void Register() override { }

private:
    uint32 _lastSpellId = 0;
    bool _active = false;
};

class spell_monk_combo_strikes_tracker : public PlayerScript
{
public:
    spell_monk_combo_strikes_tracker() : PlayerScript("spell_monk_combo_strikes_tracker") { }

    void OnSpellCast(Player* player, Spell* spell, bool /*skipCheck*/) override
    {
        if (player->GetClass() != CLASS_MONK || spell->IsTriggered())
            return;
        uint32 const spellId = spell->GetSpellInfo()->Id;
        if (!WindwalkerSpells::IsComboStrikeAbility(spellId))
            return;
        if (Aura* mastery = player->GetAura(WindwalkerSpells::MasteryComboStrikes))
            if (spell_monk_mastery_combo_strikes* script = mastery->GetScript<spell_monk_mastery_combo_strikes>())
                script->OnAbility(player, spellId);
    }
};

class spell_monk_combo_strikes_damage : public UnitScript
{
public:
    spell_monk_combo_strikes_damage() : UnitScript("spell_monk_combo_strikes_damage") { }

    void ModifySpellDamageTaken(Unit* /*target*/, Unit* attacker, int32& damage, SpellInfo const* spellInfo) override
    {
        if (!attacker || !spellInfo || damage <= 0 || spellInfo->SpellFamilyName != SPELLFAMILY_MONK || attacker->GetClass() != CLASS_MONK)
            return;
        Aura* mastery = attacker->GetAura(WindwalkerSpells::MasteryComboStrikes);
        if (!mastery)
            return;
        spell_monk_mastery_combo_strikes const* script = mastery->GetScript<spell_monk_mastery_combo_strikes>();
        if (!script || !script->IsComboStrike())
            return;
        Player const* player = attacker->ToPlayer();
        if (!player)
            return;
        float const bonusPct = *player->m_activePlayerData->Mastery * mastery->GetSpellInfo()->GetEffect(EFFECT_0).BonusCoefficient;
        damage = int32(damage * (1.0f + bonusPct / 100.0f));
    }
};

// 451823 - Dual Threat
// "Your auto attacks have a $s1% chance to instead kick your target dealing $451839s1 Physical damage." A main hand swing
// that rolls the chance applies 451835, which turns the next main hand swing into the 451839 kick
// (SPELL_AURA_OVERRIDE_AUTOATTACK_WITH_MELEE_SPELL); the kick removes it, so two kicks never follow each other.
class spell_monk_dual_threat : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ WindwalkerSpells::DualThreatOverride });
    }

    bool CheckProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo) const
    {
        DamageInfo const* damage = eventInfo.GetDamageInfo();
        TC_LOG_DEBUG("spells.cast", "MonkWindwalker: Dual Threat check on {} (damage {}, attack {}, spell {})", GetTarget()->GetName(),
            damage != nullptr, damage ? uint32(damage->GetAttackType()) : 0, eventInfo.GetSpellInfo() ? eventInfo.GetSpellInfo()->Id : 0);
        if (!damage || damage->GetAttackType() != BASE_ATTACK || eventInfo.GetSpellInfo())
            return false;
        if (GetTarget()->HasAura(WindwalkerSpells::DualThreatOverride))
            return false;
        return roll_chance(aurEff->GetAmountAsInt());
    }

    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& /*eventInfo*/) const
    {
        GetTarget()->CastSpell(GetTarget(), WindwalkerSpells::DualThreatOverride, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        TC_LOG_INFO("spells.cast", "MonkWindwalker: Dual Threat 451835 on {} (override applied: {})", GetTarget()->GetName(),
            GetTarget()->HasAura(WindwalkerSpells::DualThreatOverride));
    }

    void Register() override
    {
        DoCheckEffectProc += AuraCheckEffectProcFn(spell_monk_dual_threat::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectProc += AuraEffectProcFn(spell_monk_dual_threat::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 451839 - Dual Threat (kick)
// "Damage increased while using a two-handed weapon": SimulationCraft's two-hand adjustment 3.6 / 2.6 * 2 - 1.
class spell_monk_dual_threat_damage : public SpellScript
{
    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (Player const* player = GetCaster()->ToPlayer())
            if (Item const* weapon = player->GetWeaponForAttack(BASE_ATTACK, true))
                if (weapon->GetTemplate()->GetInventoryType() == INVTYPE_2HWEAPON)
                    pctMod *= 3.6f / 2.6f * 2.0f - 1.0f;
    }

    void HandleAfterHit() const
    {
        GetCaster()->RemoveAurasDueToSpell(WindwalkerSpells::DualThreatOverride);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_monk_dual_threat_damage::CalculateDamage);
        AfterHit += SpellHitFn(spell_monk_dual_threat_damage::HandleAfterHit);
    }
};

// 100780 - Tiger Palm
// Combo Breaker 137384: "You have a $m1% chance when you Tiger Palm to cause your next Blackout Kick to cost no Chi."
class spell_monk_combo_breaker : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ WindwalkerSpells::ComboBreakerBuff });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(WindwalkerSpells::ComboBreakerTalent);
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        if (GetHitUnit() != GetExplTargetUnit())
            return;
        AuraEffect const* talent = GetCaster()->GetAuraEffect(WindwalkerSpells::ComboBreakerTalent, EFFECT_0);
        if (!talent || !roll_chance(talent->GetAmountAsInt()))
            return;
        GetCaster()->CastSpell(GetCaster(), WindwalkerSpells::ComboBreakerBuff, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_combo_breaker::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 116768 - Blackout Kick!
// A stack is spent by the Windwalker Blackout Kick script, not by the proc system.
class spell_monk_combo_breaker_buff : public AuraScript
{
    bool CheckProc(ProcEventInfo& /*eventInfo*/) const
    {
        return false;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_combo_breaker_buff::CheckProc);
    }
};

// Rising Sun Kick (and Rushing Wind Kick) recover through the one-charge category 1518: a reset restores the charge, and Whirling
// Dragon Punch's enabler 196742 ends with it.
static void ResetRisingSunKick(Unit* monk)
{
    SpellHistory* history = monk->GetSpellHistory();
    history->ResetCooldown(SPELL_MONK_RISING_SUN_KICK, true);
    if (uint32 const chargeCategory = sSpellMgr->AssertSpellInfo(SPELL_MONK_RISING_SUN_KICK, DIFFICULTY_NONE)->ChargeCategoryId)
        history->ResetCharges(chargeCategory);
    monk->RemoveAurasDueToSpell(WindwalkerSpells::WhirlingDragonPunchEnabler);
}

// 100784 - Blackout Kick (Windwalker)
// EFFECT_2: "reduces the remaining cooldown of Rising Sun Kick and Fists of Fury" by its value in milliseconds (Zenith's
// spell modifier adds to it). A Blackout Kick! 116768 stack is spent; Rushing Wind Kick 1250566 then gives its EFFECT_0
// chance to reset Rising Sun Kick and grant 1250554, which turns Rising Sun Kick into Rushing Wind Kick 467307.
class spell_monk_blackout_kick_windwalker : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } })
            && ValidateSpellInfo({ SPELL_MONK_RISING_SUN_KICK, SPELL_MONK_FISTS_OF_FURY, WindwalkerSpells::RushingWindKickBuff });
    }

    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER && GetCaster()->ToPlayer()->GetPrimarySpecialization() == ChrSpecialization::MonkWindwalker;
    }

    void HandleBeforeCast()
    {
        _comboBreaker = GetCaster()->HasAura(WindwalkerSpells::ComboBreakerBuff);
    }

    void HandleHit(SpellEffIndex /*effIndex*/) const
    {
        if (GetHitUnit() != GetExplTargetUnit())
            return;
        Unit* caster = GetCaster();
        Milliseconds const reduction(int64(GetEffectInfo(EFFECT_2).CalcValue(caster)));
        caster->GetSpellHistory()->ModifyCooldown(SPELL_MONK_RISING_SUN_KICK, -reduction);
        caster->GetSpellHistory()->ModifyCooldown(SPELL_MONK_FISTS_OF_FURY, -reduction);
    }

    // Strength of the Black Ox 443110 (Windwalker): "After Xuen assists you, your next Blackout Kick refunds $s3 stacks of Teachings
    // of the Monastery and causes Niuzao to stomp at your target's location, dealing $443127s1 damage to nearby enemies, reduced
    // beyond $s2 targets." Xuen's assist grants 443112; this kick spends it.
    void StrengthOfTheBlackOx() const
    {
        Unit* caster = GetCaster();
        if (!caster->HasAura(SPELL_MONK_STRENGTH_OF_THE_BLACK_OX_BUFF))
            return;
        caster->RemoveAurasDueToSpell(SPELL_MONK_STRENGTH_OF_THE_BLACK_OX_BUFF);
        AuraEffect const* talent = caster->GetAuraEffect(SPELL_MONK_STRENGTH_OF_THE_BLACK_OX, EFFECT_2);
        int32 const refund = talent ? talent->GetAmountAsInt() : 0;
        if (refund > 0 && caster->HasAura(SPELL_MONK_TEACHINGS_OF_THE_MONASTERY))
        {
            if (Aura* stacks = caster->GetAura(SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_STACKS))
                stacks->ModStackAmount(refund);
            else
            {
                caster->CastSpell(caster, SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_STACKS, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
                if (refund > 1)
                    if (Aura* added = caster->GetAura(SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_STACKS))
                        added->ModStackAmount(refund - 1);
            }
        }
        Unit* target = GetExplTargetUnit();
        if (target && target->IsAlive())
            caster->CastSpell(target, SPELL_MONK_STRENGTH_OF_THE_BLACK_OX_STOMP, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        Aura const* teachings = caster->GetAura(SPELL_MONK_TEACHINGS_OF_THE_MONASTERY_STACKS);
        TC_LOG_INFO("spells.cast", "MonkWindwalker: Strength of the Black Ox 443112 of {} spent by Blackout Kick: Teachings of the Monastery 202090 {} stacks, stomp 443127 on {}",
            caster->GetName(), teachings ? int32(teachings->GetStackAmount()) : 0, target ? target->GetName() : "none");
    }

    void HandleAfterCast() const
    {
        StrengthOfTheBlackOx();
        if (!_comboBreaker)
            return;
        Unit* caster = GetCaster();
        if (Aura* buff = caster->GetAura(WindwalkerSpells::ComboBreakerBuff))
            buff->ModStackAmount(-1);

        AuraEffect const* rushingWindKick = caster->GetAuraEffect(WindwalkerSpells::RushingWindKickTalent, EFFECT_0);
        if (!rushingWindKick || !roll_chance(rushingWindKick->GetAmountAsInt()))
            return;
        ResetRisingSunKick(caster);
        caster->CastSpell(caster, WindwalkerSpells::RushingWindKickBuff, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
        TC_LOG_INFO("spells.cast", "MonkWindwalker: Rushing Wind Kick 1250554 granted to {} (Blackout Kick! spent)", caster->GetName());
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_monk_blackout_kick_windwalker::HandleBeforeCast);
        OnEffectHitTarget += SpellEffectFn(spell_monk_blackout_kick_windwalker::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        AfterCast += SpellCastFn(spell_monk_blackout_kick_windwalker::HandleAfterCast);
    }

    bool _comboBreaker = false;
};

// 467307 - Rushing Wind Kick
// The cast spends the 1250554 buff that let it replace Rising Sun Kick.
class spell_monk_rushing_wind_kick : public SpellScript
{
    void HandleAfterCast() const
    {
        GetCaster()->RemoveAurasDueToSpell(WindwalkerSpells::RushingWindKickBuff);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_rushing_wind_kick::HandleAfterCast);
    }
};

// 467307 - Rushing Wind Kick (Mistweaver): "Heals up to $s3 allies affected by your heal over time effects for $1269159s1." The cast
// triggers the heal 1269159 once; spell_monk_rushing_wind_kick_heal_targets picks its targets.
class spell_monk_rushing_wind_kick_heal : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ RushingWindKickHeal });
    }

    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER && GetCaster()->ToPlayer()->GetPrimarySpecialization() == ChrSpecialization::MonkMistweaver;
    }

    void HandleAfterCast() const
    {
        GetCaster()->CastSpell(GetCaster(), RushingWindKickHeal, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK, .TriggeringSpell = GetSpell() });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_rushing_wind_kick_heal::HandleAfterCast);
    }

public:
    static constexpr uint32 RushingWindKickHeal = 1269159;
};

// 1269159 - Rushing Wind Kick (heal): its area (60 yd around the monk) keeps the group members that carry one of the monk's periodic
// heals, the lowest health first, at most Rushing Wind Kick 467307 EFFECT_2 (5) of them.
class spell_monk_rushing_wind_kick_heal_targets : public SpellScript
{
    static constexpr uint32 RushingWindKick = 467307;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { RushingWindKick, EFFECT_2 } });
    }

    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        Unit* caster = GetCaster();
        std::size_t const before = targets.size();
        targets.remove_if([caster](WorldObject const* object)
        {
            Unit const* target = object->ToUnit();
            if (!target || !target->IsPlayer() || !target->IsAlive())
                return true;
            for (AuraEffect const* hot : target->GetAuraEffectsByType(SPELL_AURA_PERIODIC_HEAL))
                if (hot->GetCasterGUID() == caster->GetGUID())
                    return false;
            return true;
        });
        std::size_t const carriers = targets.size();
        targets.sort([](WorldObject const* a, WorldObject const* b) { return a->ToUnit()->GetHealthPct() < b->ToUnit()->GetHealthPct(); });
        int32 const maxTargets = sSpellMgr->AssertSpellInfo(RushingWindKick, DIFFICULTY_NONE)->GetEffect(EFFECT_2).CalcValue(caster);
        if (maxTargets >= 0 && targets.size() > std::size_t(maxTargets))
            targets.resize(std::size_t(maxTargets));
        std::string names;
        for (WorldObject const* target : targets)
            names += (names.empty() ? "" : ",") + target->GetName();
        TC_LOG_INFO("spells.cast", "MonkMistweaver: Rushing Wind Kick 1269159 of {} heals {} of {} heal-over-time carriers ({} allies in range, at most {}) [{}]",
            caster->GetName(), targets.size(), carriers, before, maxTargets, names);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_rushing_wind_kick_heal_targets::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ALLY);
    }
};

// 107428 - Rising Sun Kick
// 113656 - Fists of Fury
// 467307 - Rushing Wind Kick
// Whirling Dragon Punch is "only usable while both Fists of Fury and Rising Sun Kick are on cooldown": its cast needs the
// caster aura 196742, applied here for as long as both cooldowns run. Rising Sun Kick (and Rushing Wind Kick, which shares
// it) recovers through the one-charge category 1518, not a spell cooldown, so its time left is the charge's recovery.
class spell_monk_whirling_dragon_punch_enabler : public SpellScript
{
    static Milliseconds TimeUntilUsable(SpellHistory const* history, SpellInfo const* spellInfo)
    {
        Milliseconds left = duration_cast<Milliseconds>(history->GetRemainingCooldown(spellInfo));
        if (spellInfo->ChargeCategoryId && !history->HasCharge(spellInfo->ChargeCategoryId))
            left = std::max(left, Milliseconds(history->GetChargeRecoveryRemaining(spellInfo->ChargeCategoryId)));
        return left;
    }

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ WindwalkerSpells::WhirlingDragonPunchEnabler, SPELL_MONK_RISING_SUN_KICK, SPELL_MONK_FISTS_OF_FURY });
    }

    bool Load() override
    {
        return GetCaster()->GetTypeId() == TYPEID_PLAYER && GetCaster()->ToPlayer()->HasSpell(WindwalkerSpells::WhirlingDragonPunch);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        SpellHistory const* history = caster->GetSpellHistory();
        SpellInfo const* rsk = sSpellMgr->AssertSpellInfo(SPELL_MONK_RISING_SUN_KICK, DIFFICULTY_NONE);
        SpellInfo const* fof = sSpellMgr->AssertSpellInfo(SPELL_MONK_FISTS_OF_FURY, DIFFICULTY_NONE);
        Milliseconds const window = std::min(TimeUntilUsable(history, rsk), TimeUntilUsable(history, fof));
        if (window <= 0ms)
            return;
        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.AddSpellMod(SPELLVALUE_DURATION, int32(window.count()));
        caster->CastSpell(caster, WindwalkerSpells::WhirlingDragonPunchEnabler, args);
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_whirling_dragon_punch_enabler::HandleAfterCast);
    }
};

// 322113 - Improved Touch of Death
// Touch of Death 322109 needs its target to carry the notification aura 1221044 (SpellAuraRestrictions TargetAuraSpell), which
// the server keeps on an enemy the monk may finish: one with less health than the monk's maximum health, or (this talent's
// EFFECT_0) at or below 15% health. The talent's dummy effect ticks every 500 ms and marks the monk's current target, and every
// other enemy fighting the monk within melee range that Touch of Death would kill.
class spell_monk_improved_touch_of_death : public AuraScript
{
    static constexpr uint32 TouchOfDeathNotification = 1221044;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ TouchOfDeathNotification });
    }

    static void CalcPeriodic(AuraScript const&, AuraEffect const* /*aurEff*/, bool& isPeriodic, int32& amplitude)
    {
        isPeriodic = true;
        amplitude = 500;
    }

    void HandleTick(AuraEffect const* aurEff) const
    {
        Unit* monk = GetTarget();
        Unit* target = monk->GetVictim();
        if (!target)
            target = ObjectAccessor::GetUnit(*monk, monk->GetTarget());
        if (target && target->IsAlive() && monk->IsValidAttackTarget(target)
            && (target->GetHealth() < monk->GetMaxHealth() || target->HealthBelowPct(aurEff->GetAmountAsInt() + 1)))
            Mark(monk, target);

        std::vector<Unit*> killable;
        for (auto const& entry : monk->GetThreatManager().GetThreatenedByMeList())
            if (Unit* enemy = entry.second->GetOwner(); enemy && enemy != target && enemy->IsAlive() && enemy->GetHealth() < monk->GetMaxHealth()
                && monk->IsWithinMeleeRange(enemy) && monk->IsValidAttackTarget(enemy))
                killable.push_back(enemy);
        for (Unit* enemy : killable)
            Mark(monk, enemy);
    }

    static void Mark(Unit* monk, Unit* target)
    {
        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        args.AddSpellMod(SPELLVALUE_DURATION, 1000);
        monk->CastSpell(target, TouchOfDeathNotification, args);
    }

    void Register() override
    {
        DoEffectCalcPeriodic += AuraEffectCalcPeriodicFn(spell_monk_improved_touch_of_death::CalcPeriodic, EFFECT_0, SPELL_AURA_DUMMY);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_improved_touch_of_death::HandleTick, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 322109 - Touch of Death
// EFFECT_0 (school damage, 0 base points): a creature with less health than the monk's maximum health dies (damage equal to its
// health); any other target takes EFFECT_2 (35%) of the monk's maximum health.
class spell_monk_touch_of_death : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
    }

    void CalcTouchDamage(SpellEffectInfo const& /*effInfo*/, Unit const* victim, int32& amount, int32& /*flatMod*/, float& /*pctMod*/) const
    {
        Unit const* caster = GetCaster();
        if (victim->GetTypeId() != TYPEID_PLAYER && victim->GetHealth() < caster->GetMaxHealth())
            amount = int32(std::min<uint64>(victim->GetHealth(), std::numeric_limits<int32>::max()));
        else
            amount = int32(CalculatePct(caster->GetMaxHealth(), GetEffectInfo(EFFECT_2).CalcValue(caster)));
        TC_LOG_INFO("spells.cast", "MonkWindwalker: Touch of Death of {} on {} ({:.1f}% health) for {}", caster->GetName(), victim->GetName(),
            victim->GetHealthPct(), amount);
    }

    // Chi Transfer 1272452: Touch of Death heals the monk for EFFECT_0 percent of the damage it deals
    void HandleChiTransfer()
    {
        Unit* caster = GetCaster();
        AuraEffect const* chiTransfer = caster->GetAuraEffect(SPELL_MONK_CHI_TRANSFER, EFFECT_0);
        if (!chiTransfer || GetHitDamage() <= 0)
            return;
        HealInfo heal(caster, caster, uint32(CalculatePct(GetHitDamage(), chiTransfer->GetAmount())), chiTransfer->GetSpellInfo(), SPELL_SCHOOL_MASK_NATURE);
        caster->HealBySpell(heal);
    }

    void HandleStagger()
    {
        Unit* caster = GetCaster();
        if (!caster->HasAura(SPELL_MONK_TOUCH_OF_DEATH_STAGGER))
            return;
        Aura* stagger = FindExistingStaggerEffect(caster);
        AuraEffect const* totalEffect = stagger ? stagger->GetEffect(AuraStaggerEffectTotal) : nullptr;
        if (!totalEffect || totalEffect->GetAmount() <= 0.0)
            return;
        SpellEffectValue const total = totalEffect->GetAmount();
        SpellEffectValue const left = BrewmasterHealRules::PoolAfterTouchOfDeath(total, GetHitDamage());
        if (left >= total)
            return;
        SpellEffectValue tick = 0.0;
        if (AuraEffect const* damageEffect = caster->GetAuraEffect(SPELL_MONK_STAGGER_DAMAGE_AURA, AuraStaggerEffectTick))
            tick = damageEffect->GetAmount();
        SetStaggerPool(caster, stagger, left, tick * left / total);
        BotAI::NoteStaggerCleared(caster, SPELL_MONK_TOUCH_OF_DEATH_STAGGER, total - left, total, left);
        TC_LOG_DEBUG("spells.monk", "Touch of Death 325095: {} dealt {}, Stagger pool {:.0f} -> {:.0f}", caster->GetName(), GetHitDamage(), total, left);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_monk_touch_of_death::CalcTouchDamage);
        AfterHit += SpellHitFn(spell_monk_touch_of_death::HandleChiTransfer);
        AfterHit += SpellHitFn(spell_monk_touch_of_death::HandleStagger);
    }
};

// 152175 - Whirling Dragon Punch
// The cast strikes the target with 451767; the channel's periodic dummy (EFFECT_0, 250 ms) strikes the enemies around the monk with
// 158221 on its first three ticks (SimulationCraft's midnight monk module: ticks 0, 1, 2, never the last).
class spell_monk_whirling_dragon_punch : public SpellScript
{
    static constexpr uint32 SingleTargetStrike = 451767;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SingleTargetStrike });
    }

    void HandleAfterCast() const
    {
        if (Unit* target = GetExplTargetUnit())
            GetCaster()->CastSpell(target, SingleTargetStrike, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK, .TriggeringSpell = GetSpell() });
        else if (Unit* victim = GetCaster()->GetVictim())
            GetCaster()->CastSpell(victim, SingleTargetStrike, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK, .TriggeringSpell = GetSpell() });
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_whirling_dragon_punch::HandleAfterCast);
    }
};

class spell_monk_whirling_dragon_punch_aura : public AuraScript
{
    static constexpr uint32 AreaStrike = 158221;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ AreaStrike });
    }

    void HandleTick(AuraEffect const* aurEff) const
    {
        if (aurEff->GetTickNumber() > 3)
            return;
        if (Unit* caster = GetCaster())
            caster->CastSpell(caster, AreaStrike, CastSpellExtraArgsInit{ .TriggerFlags = TRIGGERED_FULL_MASK });
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_monk_whirling_dragon_punch_aura::HandleTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 158221 - Whirling Dragon Punch (area strike): "reduced beyond $152175s1 targets", square root of $s1 / n past the cap when the
// spell carries no SqrtDamageAndHealingDiminishing of its own.
class spell_monk_whirling_dragon_punch_area : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        uint32 const limit = uint32(std::max(1, sSpellMgr->AssertSpellInfo(WindwalkerSpells::WhirlingDragonPunch, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcValueAsInt()));
        _sqrt = 1.0f;
        if (targets.size() > limit && !GetSpellInfo()->SqrtDamageAndHealingDiminishing.MaxTargets)
            _sqrt = std::sqrt(float(limit) / float(targets.size()));
    }

    void Calc(SpellEffectInfo const& /*effInfo*/, Unit const* /*victim*/, int32& /*amount*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= _sqrt;
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_whirling_dragon_punch_area::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        CalcDamage += SpellCalcDamageFn(spell_monk_whirling_dragon_punch_area::Calc);
    }

    float _sqrt = 1.0f;
};

// 443127 - Strength of the Black Ox (Niuzao's stomp)
// "dealing $443127s1 damage to nearby enemies, reduced beyond $443110s2 targets": square root of $s2 / n past the cap when the spell
// carries no SqrtDamageAndHealingDiminishing of its own.
class spell_monk_strength_of_the_black_ox_stomp : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit const* caster = GetCaster();
        AuraEffect const* cap = caster->GetAuraEffect(SPELL_MONK_STRENGTH_OF_THE_BLACK_OX, EFFECT_1);
        uint32 const limit = cap ? uint32(std::max(1, cap->GetAmountAsInt())) : 5;
        _sqrt = 1.0f;
        if (targets.size() > limit && !GetSpellInfo()->SqrtDamageAndHealingDiminishing.MaxTargets)
            _sqrt = std::sqrt(float(limit) / float(targets.size()));
    }

    void Calc(SpellEffectInfo const& /*effInfo*/, Unit const* /*victim*/, int32& /*amount*/, int32& /*flatMod*/, float& pctMod) const
    {
        pctMod *= _sqrt;
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_strength_of_the_black_ox_stomp::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        CalcDamage += SpellCalcDamageFn(spell_monk_strength_of_the_black_ox_stomp::Calc);
    }

    float _sqrt = 1.0f;
};

// 1249625 - Zenith
// "Activating Zenith resets the remaining cooldown on Rising Sun Kick." Zenith Stomp 1272694: "Activating Zenith causes you to
// release a powerful stomp", the 1272696 damage and chi.
class spell_monk_zenith : public SpellScript
{
    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        ResetRisingSunKick(caster);
        // Yu'lon's Avatar 1262667 (Windwalker): "Heart of the Jade Serpent additionally triggers for ${$s1/1000} sec at $s2%
        // effectiveness after you cast Zenith" (EFFECT_0 4000, EFFECT_1 100), every cast.
        if (caster->HasAura(SPELL_MONK_HEART_OF_THE_JADE_SERPENT))
            if (AuraEffect const* avatar = caster->GetAuraEffect(SPELL_MONK_YULONS_AVATAR, EFFECT_0))
                if (AuraEffect const* effectiveness = caster->GetAuraEffect(SPELL_MONK_YULONS_AVATAR, EFFECT_1))
                    HeartOfTheJadeSerpent(caster, avatar->GetAmountAsInt(), effectiveness->GetAmountAsInt(), "Yu'lon's Avatar 1262667 Zenith 1249625");
        // The talent spell carries no passive attribute, so a learned Zenith Stomp is a known spell, not an aura. 1272696 needs the
        // caster aura 1291484 ("Zenith Stomp may be cast"), which nothing applies; the stomp is released with Zenith here.
        bool const talent = caster->HasAura(ZenithStompTalent) || (caster->IsPlayer() && caster->ToPlayer()->HasSpell(ZenithStompTalent));
        if (talent)
        {
            SpellCastResult const result = caster->CastSpell(caster, WindwalkerSpells::ZenithStomp, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK | TRIGGERED_IGNORE_CASTER_AURASTATE,
                .TriggeringSpell = GetSpell()
            });
            TC_LOG_INFO("spells.cast", "MonkWindwalker: Zenith 1249625 of {}: Zenith Stomp 1272696 cast result {}", caster->GetName(), uint32(result));
        }
    }

    static constexpr uint32 ZenithStompTalent = 1272694;

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_zenith::HandleAfterCast);
    }
};

// 1296624 - Windwalker 12.1 class set 4-piece: each Fists of Fury strike (117418) adds a stack of 1297033.
class spell_monk_windwalker_tier_set_4pc : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->Id == SPELL_MONK_FISTS_OF_FURY_DAMAGE;
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_windwalker_tier_set_4pc::CheckProc);
    }
};

// 185099 - Rising Sun Kick (damage)
// The Rising Sun Kick consumes the Windwalker 4-piece's 1297033 (its effect 0 spell modifier raised the kick's damage).
class spell_monk_rising_sun_kick_tier_set : public SpellScript
{
    void HandleAfterHit() const
    {
        Unit* caster = GetCaster();
        if (Aura const* buff = caster->GetAura(MonkTierSet::Windwalker4pcBuff))
        {
            TC_LOG_INFO("spells.cast", "TierSet: Windwalker 4pc {} Rising Sun Kick consumed {} stacks (hit {})", caster->GetName(),
                uint32(buff->GetStackAmount()), GetHitDamage());
            caster->RemoveAurasDueToSpell(MonkTierSet::Windwalker4pcBuff);
        }
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_monk_rising_sun_kick_tier_set::HandleAfterHit);
    }
};

// 107270 - Spinning Crane Kick (damage)
// Windwalker 4-piece: the channel's pulses deal 1297033 effect 1 percent more per stack.
class spell_monk_spinning_crane_kick_tier_set : public SpellScript
{
    void CalcBonus(SpellEffectInfo const& /*effectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit* caster = GetCaster();
        if (Aura const* buff = caster->GetAura(MonkTierSet::Windwalker4pcBuff))
            if (caster->HasAura(SPELL_MONK_SPINNING_CRANE_KICK, caster->GetGUID()))
                AddPct(pctMod, buff->GetSpellInfo()->GetEffect(EFFECT_1).CalcValue(caster) * buff->GetStackAmount());
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_monk_spinning_crane_kick_tier_set::CalcBonus);
    }
};

// 101546 - Spinning Crane Kick
// The channel consumes the Windwalker 4-piece's 1297033 when it ends.
class spell_monk_spinning_crane_kick_channel_tier_set : public AuraScript
{
    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* target = GetTarget();
        if (Aura const* buff = target->GetAura(MonkTierSet::Windwalker4pcBuff))
        {
            TC_LOG_INFO("spells.cast", "TierSet: Windwalker 4pc {} Spinning Crane Kick consumed {} stacks", target->GetName(), uint32(buff->GetStackAmount()));
            target->RemoveAurasDueToSpell(MonkTierSet::Windwalker4pcBuff);
        }
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_monk_spinning_crane_kick_channel_tier_set::AfterRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 107428 - Rising Sun Kick
// 467307 - Rushing Wind Kick
// Mistweaver 12.1 class set 4-piece (1296620): the kick has effect 0 percent chance to grant 1296687, whose extra charge
// (effects 0 and 1) and mana cost reduction make the next kick free of cooldown and cheaper; that next kick consumes it.
class spell_monk_mistweaver_tier_set_4pc : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { MonkTierSet::Mistweaver4pc, EFFECT_0 } }) && ValidateSpellInfo({ MonkTierSet::Mistweaver4pcBuff });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(MonkTierSet::Mistweaver4pc);
    }

    void HandleBeforeCast()
    {
        _consumes = GetCaster()->HasAura(MonkTierSet::Mistweaver4pcBuff);
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        if (_consumes)
        {
            caster->RemoveAurasDueToSpell(MonkTierSet::Mistweaver4pcBuff);
            TC_LOG_INFO("spells.cast", "TierSet: Mistweaver 4pc {} spell {} consumed the free kick", caster->GetName(), GetSpellInfo()->Id);
        }
        AuraEffect const* fourPiece = caster->GetAuraEffect(MonkTierSet::Mistweaver4pc, EFFECT_0);
        if (fourPiece && roll_chance(fourPiece->GetAmountAsInt()))
        {
            caster->CastSpell(caster, MonkTierSet::Mistweaver4pcBuff, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_FULL_MASK,
                .TriggeringSpell = GetSpell()
            });
            TC_LOG_INFO("spells.cast", "TierSet: Mistweaver 4pc {} spell {} granted the free kick", caster->GetName(), GetSpellInfo()->Id);
        }
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_monk_mistweaver_tier_set_4pc::HandleBeforeCast);
        AfterCast += SpellCastFn(spell_monk_mistweaver_tier_set_4pc::HandleAfterCast);
    }

    bool _consumes = false;
};

// Xuen's Battlegear 392993 (Windwalker): "Rising Sun Kick critical strikes reduce the cooldown of Fists of Fury by ${$m2/1000} sec.
// Spinning Crane Kick reduces the cooldown of Fists of Fury by ${$s4/1000}.1 sec for each unique target struck, up to ${$s5/1000}.1 sec."
// EFFECT_1 4000 ms per critical Rising Sun Kick on its primary target; EFFECT_3 500 ms per unique target of one Spinning Crane Kick
// channel, at most EFFECT_4 2500 ms, taken when the channel ends.
enum MonkXuensBattlegear
{
    SPELL_MONK_XUENS_BATTLEGEAR = 392993
};

// 185099 - Rising Sun Kick (damage)
class spell_monk_xuens_battlegear_rising_sun_kick : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_XUENS_BATTLEGEAR, EFFECT_1 } }) && ValidateSpellInfo({ SPELL_MONK_FISTS_OF_FURY });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_XUENS_BATTLEGEAR);
    }

    void HandleHit() const
    {
        if (!IsHitCrit() || GetHitUnit() != GetExplTargetUnit())
            return;
        Unit* monk = GetCaster();
        if (AuraEffect const* battlegear = monk->GetAuraEffect(SPELL_MONK_XUENS_BATTLEGEAR, EFFECT_1))
            monk->GetSpellHistory()->ModifyCooldown(SPELL_MONK_FISTS_OF_FURY, -Milliseconds(battlegear->GetAmountAsInt()));
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_monk_xuens_battlegear_rising_sun_kick::HandleHit);
    }
};

// 101546 - Spinning Crane Kick (the channel): the unique targets its pulses strike.
class spell_monk_xuens_battlegear_spinning_crane_kick : public AuraScript
{
public:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_XUENS_BATTLEGEAR, EFFECT_4 } }) && ValidateSpellInfo({ SPELL_MONK_FISTS_OF_FURY });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
    {
        Unit* monk = GetTarget();
        AuraEffect const* perTarget = monk->GetAuraEffect(SPELL_MONK_XUENS_BATTLEGEAR, EFFECT_3);
        AuraEffect const* cap = monk->GetAuraEffect(SPELL_MONK_XUENS_BATTLEGEAR, EFFECT_4);
        if (!perTarget || !cap || Struck.empty())
            return;
        int64 const reduction = std::min<int64>(int64(Struck.size()) * perTarget->GetAmountAsInt(), cap->GetAmountAsInt());
        monk->GetSpellHistory()->ModifyCooldown(SPELL_MONK_FISTS_OF_FURY, -Milliseconds(reduction));
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_monk_xuens_battlegear_spinning_crane_kick::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }

    std::unordered_set<ObjectGuid> Struck;
};

// 107270 - Spinning Crane Kick (the pulse damage)
class spell_monk_xuens_battlegear_spinning_crane_kick_damage : public SpellScript
{
    void HandleHit() const
    {
        Unit* monk = GetCaster();
        Aura* channel = monk->GetAura(SPELL_MONK_SPINNING_CRANE_KICK, monk->GetGUID());
        if (!channel || !GetHitUnit())
            return;
        if (spell_monk_xuens_battlegear_spinning_crane_kick* script = channel->GetScript<spell_monk_xuens_battlegear_spinning_crane_kick>())
            script->Struck.insert(GetHitUnit()->GetGUID());
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_monk_xuens_battlegear_spinning_crane_kick_damage::HandleHit);
    }
};

// Brewmaster 12.1 class set (item set 2061). 2pc 1296617: Breath of Fire grants Hot Potato 1301477, and the next Keg Smash
// spends it to hit its target with Fiery Shrapnel 1301619. 4pc 1296618: Fiery Shrapnel applies Scorched 1301410 to the
// enemies it strikes and leaves In Flames 1301417 (area trigger 43497, Aflame 1301418 every second) - SimulationCraft's
// mid2_brm_2pc_t / mid2_brm_4pc_t.
enum BrewmasterClassSet121
{
    SPELL_MONK_BREWMASTER_12_1_2PC  = 1296617,
    SPELL_MONK_BREWMASTER_12_1_4PC  = 1296618,
    SPELL_MONK_HOT_POTATO           = 1301477,
    SPELL_MONK_FIERY_SHRAPNEL       = 1301619,
    SPELL_MONK_SCORCHED             = 1301410,
    SPELL_MONK_AFLAME               = 1301418
};

// 115181 - Breath of Fire (Brewmaster): with the 2pc, grants Hot Potato
class spell_monk_brewmaster_12_1_2pc_breath_of_fire : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_HOT_POTATO });
    }

    bool Load() override
    {
        return GetCaster()->HasAura(SPELL_MONK_BREWMASTER_12_1_2PC);
    }

    void HandleAfterCast() const
    {
        GetCaster()->CastSpell(GetCaster(), SPELL_MONK_HOT_POTATO, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_brewmaster_12_1_2pc_breath_of_fire::HandleAfterCast);
    }
};

// 121253 - Keg Smash: Hot Potato is spent on Fiery Shrapnel at the Keg Smash target
class spell_monk_brewmaster_12_1_2pc_keg_smash : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_HOT_POTATO, SPELL_MONK_FIERY_SHRAPNEL });
    }

    void HandleAfterCast() const
    {
        Unit* caster = GetCaster();
        Unit* target = GetExplTargetUnit();
        if (!target || !caster->HasAura(SPELL_MONK_HOT_POTATO))
            return;

        caster->RemoveAurasDueToSpell(SPELL_MONK_HOT_POTATO);
        caster->CastSpell(target, SPELL_MONK_FIERY_SHRAPNEL, CastSpellExtraArgs(TRIGGERED_FULL_MASK)
            .SetTriggeringSpell(GetSpell()));
        TC_LOG_DEBUG("spells.monk", "Brewmaster 12.1 2pc: {} Keg Smash spends Hot Potato on Fiery Shrapnel at {} (4pc {})",
            caster->GetName(), target->GetName(), caster->HasAura(SPELL_MONK_BREWMASTER_12_1_4PC));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_monk_brewmaster_12_1_2pc_keg_smash::HandleAfterCast);
    }
};

// 1301619 - Fiery Shrapnel: the 4pc applies Scorched to each enemy struck and leaves In Flames (effect 1); without the
// 4pc effect 1 does nothing. "Reduced damage to additional targets": DB2 carries no value for it; each other enemy takes
// 42 percent of the primary target's hit, times sqrt(5/N) above 5 others - fitted to the reference Brewmaster's
// non-critical hits in the reference Mythic+ fight.
class spell_monk_fiery_shrapnel : public SpellScript
{
    static constexpr float SecondaryShare = 0.42f;
    static constexpr size_t FullSecondaryTargets = 5;

    void CountOthers(std::list<WorldObject*>& targets)
    {
        Unit* primary = GetExplTargetUnit();
        _others = std::ranges::count_if(targets, [primary](WorldObject const* target) { return target != primary; });
    }

    void CalcSecondary(SpellEffectInfo const& /*effInfo*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        if (victim == GetExplTargetUnit())
            return;
        pctMod *= SecondaryShare;
        if (_others > FullSecondaryTargets)
            pctMod *= std::sqrt(float(FullSecondaryTargets) / float(_others));
    }

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_SCORCHED });
    }

    void PreventInFlames(SpellEffIndex effIndex)
    {
        if (!GetCaster()->HasAura(SPELL_MONK_BREWMASTER_12_1_4PC))
            PreventHitDefaultEffect(effIndex);
    }

    void HandleScorched(SpellEffIndex /*effIndex*/) const
    {
        if (GetCaster()->HasAura(SPELL_MONK_BREWMASTER_12_1_4PC))
            GetCaster()->CastSpell(GetHitUnit(), SPELL_MONK_SCORCHED, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_monk_fiery_shrapnel::PreventInFlames, EFFECT_1, SPELL_EFFECT_TRIGGER_MISSILE);
        OnEffectHitTarget += SpellEffectFn(spell_monk_fiery_shrapnel::HandleScorched, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_monk_fiery_shrapnel::CountOthers, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        CalcDamage += SpellCalcDamageFn(spell_monk_fiery_shrapnel::CalcSecondary);
    }

    size_t _others = 0;
};

// 43497 - In Flames (1301417): Aflame 1301418 strikes each enemy inside every second, and once more as it expires
struct at_monk_in_flames : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUpdate(uint32 diff) override
    {
        _elapsed += diff;
        while (_elapsed >= 1000)
        {
            _elapsed -= 1000;
            Pulse();
        }
    }

    void OnRemove() override
    {
        Pulse();
    }

    void Pulse() const
    {
        Unit* caster = at->GetCaster();
        if (!caster)
            return;
        // A copy: an Aflame that kills a unit removes it from the area trigger's set while the loop runs.
        GuidUnorderedSet const inside = at->GetInsideUnits();
        for (ObjectGuid const& guid : inside)
            if (Unit* unit = ObjectAccessor::GetUnit(*caster, guid); unit && caster->IsValidAttackTarget(unit))
                caster->CastSpell(unit, SPELL_MONK_AFLAME, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    uint32 _elapsed = 0;
};

// 8647 - Mystic Touch: "Your damage weakens the target, increasing Physical damage taken by $113746s1%." The passive is a dummy
// that DB2 procs on the monk's melee, ranged, spell and periodic damage; each hit that deals damage applies Mystic Touch 113746
// to its target.
class spell_monk_mystic_touch : public AuraScript
{
    static constexpr uint32 SPELL_MONK_MYSTIC_TOUCH_DEBUFF = 113746;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_MYSTIC_TOUCH_DEBUFF });
    }

    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        DamageInfo const* damageInfo = eventInfo.GetDamageInfo();
        Unit const* target = eventInfo.GetActionTarget();
        return damageInfo && damageInfo->GetDamage() > 0 && target && target != GetTarget() && target->IsAlive();
    }

    void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(eventInfo.GetActionTarget(), SPELL_MONK_MYSTIC_TOUCH_DEBUFF, CastSpellExtraArgs(aurEff));
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_mystic_touch::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_monk_mystic_touch::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 383800 - Counterstrike: "Your next Tiger Palm or Spinning Crane Kick deals 100% increased damage." Effect 0 is the Tiger Palm
// modifier; effect 1 is a dummy carrying the Spinning Crane Kick bonus whose trigger spell field names Spinning Crane Kick 101546
// and is not a spell to cast on proc. Tiger Palm spends the charge; the Brewmaster channel 322729 spends it when it starts
// (spell_monk_counterstrike_spinning_crane_kick).
class spell_monk_counterstrike : public AuraScript
{
    bool CheckProc(ProcEventInfo& eventInfo) const
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        return spellInfo && spellInfo->Id == SPELL_MONK_TIGER_PALM;
    }

    void PreventSpinningCraneKickCast(AuraEffect* /*aurEff*/, ProcEventInfo& /*eventInfo*/)
    {
        PreventDefaultAction();
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_monk_counterstrike::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_monk_counterstrike::PreventSpinningCraneKickCast, EFFECT_1, SPELL_AURA_DUMMY);
    }
};

// 322729 - Spinning Crane Kick (Brewmaster channel): a channel that starts with Counterstrike 383800 on the monk consumes it;
// every 107270 pulse of that channel deals 383800 effect 1 percent more (spell_monk_counterstrike_spinning_crane_kick_damage).
class spell_monk_counterstrike_spinning_crane_kick : public AuraScript
{
public:
    static constexpr uint32 SPELL_MONK_COUNTERSTRIKE_BUFF = 383800;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellEffect({ { SPELL_MONK_COUNTERSTRIKE_BUFF, EFFECT_1 } });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* monk = GetTarget();
        AuraEffect const* counterstrike = monk->GetAuraEffect(SPELL_MONK_COUNTERSTRIKE_BUFF, EFFECT_1);
        if (!counterstrike)
            return;
        BonusPct = counterstrike->GetAmountAsInt();
        monk->RemoveAurasDueToSpell(SPELL_MONK_COUNTERSTRIKE_BUFF);
        TC_LOG_DEBUG("spells.monk", "Counterstrike 383800 of {} consumed by Spinning Crane Kick 322729: +{}% damage this channel",
            monk->GetName(), BonusPct);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_monk_counterstrike_spinning_crane_kick::HandleApply, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }

    int32 BonusPct = 0;
};

// 107270 - Spinning Crane Kick (damage): the pulses of a Brewmaster channel 322729 that consumed Counterstrike 383800.
class spell_monk_counterstrike_spinning_crane_kick_damage : public SpellScript
{
    static constexpr uint32 SPELL_MONK_SPINNING_CRANE_KICK_BREWMASTER = 322729;

    void CalcCounterstrikeBonus(SpellEffectInfo const& /*effectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
    {
        Unit* caster = GetCaster();
        Aura* channel = caster->GetAura(SPELL_MONK_SPINNING_CRANE_KICK_BREWMASTER, caster->GetGUID());
        if (spell_monk_counterstrike_spinning_crane_kick const* script = channel ? channel->GetScript<spell_monk_counterstrike_spinning_crane_kick>() : nullptr)
            if (script->BonusPct > 0)
                AddPct(pctMod, script->BonusPct);
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_monk_counterstrike_spinning_crane_kick_damage::CalcCounterstrikeBonus);
    }
};

enum MonkDetoxSpells
{
    SPELL_MONK_IMPROVED_DETOX = 388874
};

// 115450 - Detox (Mistweaver): its Poison and Disease dispel effects carry no points; Improved Detox (388874, a dummy aura) gives them the
// cure's full dispel count
class spell_monk_detox : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MONK_IMPROVED_DETOX });
    }

    void CompleteDispel(SpellEffIndex /*effIndex*/)
    {
        if (GetEffectValue() <= 0.0 && GetCaster()->HasAura(SPELL_MONK_IMPROVED_DETOX))
            SetEffectValue(100.0);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_monk_detox::CompleteDispel, EFFECT_ALL, SPELL_EFFECT_DISPEL);
    }
};

void AddSC_monk_spell_scripts()
{
    RegisterSpellScript(spell_monk_detox);
    RegisterSpellScript(spell_monk_mystic_touch);
    RegisterSpellScript(spell_monk_counterstrike);
    RegisterSpellScript(spell_monk_counterstrike_spinning_crane_kick);
    RegisterSpellScript(spell_monk_counterstrike_spinning_crane_kick_damage);
    RegisterSpellScript(spell_monk_spinning_crane_kick_shuffle);
    RegisterSpellScript(spell_monk_brewmaster_12_1_2pc_breath_of_fire);
    RegisterSpellScript(spell_monk_brewmaster_12_1_2pc_keg_smash);
    RegisterSpellScript(spell_monk_fiery_shrapnel);
    RegisterAreaTriggerAI(at_monk_in_flames);
    RegisterSpellScript(spell_monk_xuens_battlegear_rising_sun_kick);
    RegisterSpellScript(spell_monk_xuens_battlegear_spinning_crane_kick);
    RegisterSpellScript(spell_monk_xuens_battlegear_spinning_crane_kick_damage);
    RegisterSpellScript(spell_monk_mastery_combo_strikes);
    new spell_monk_combo_strikes_tracker();
    new spell_monk_combo_strikes_damage();
    RegisterSpellScript(spell_monk_dual_threat);
    RegisterSpellScript(spell_monk_dual_threat_damage);
    RegisterSpellScript(spell_monk_combo_breaker);
    RegisterSpellScript(spell_monk_combo_breaker_buff);
    RegisterSpellScript(spell_monk_blackout_kick_windwalker);
    RegisterSpellScript(spell_monk_rushing_wind_kick);
    RegisterSpellScript(spell_monk_rushing_wind_kick_heal);
    RegisterSpellScript(spell_monk_rushing_wind_kick_heal_targets);
    RegisterSpellScript(spell_monk_whirling_dragon_punch_enabler);
    RegisterSpellScript(spell_monk_improved_touch_of_death);
    RegisterSpellScript(spell_monk_touch_of_death);
    RegisterSpellScript(spell_monk_invoke_xuen);
    RegisterSpellScript(spell_monk_crackling_tiger_lightning);
    RegisterSpellAndAuraScriptPair(spell_monk_whirling_dragon_punch, spell_monk_whirling_dragon_punch_aura);
    RegisterSpellScript(spell_monk_whirling_dragon_punch_area);
    RegisterSpellScript(spell_monk_strength_of_the_black_ox_stomp);
    RegisterSpellScript(spell_monk_zenith);
    RegisterSpellScript(spell_monk_blackout_kick);
    RegisterSpellScript(spell_monk_burst_of_life);
    RegisterSpellScript(spell_monk_burst_of_life_heal);
    RegisterSpellScript(spell_monk_crackling_jade_lightning_knockback_proc_aura);
    RegisterSpellScript(spell_monk_elusive_brawler);
    RegisterSpellScript(spell_monk_enveloping_mist);
    RegisterSpellScript(spell_monk_fists_of_fury);
    RegisterSpellScript(spell_monk_fists_of_fury_damage);
    RegisterSpellScript(spell_monk_windwalker_tier_set_4pc);
    RegisterSpellScript(spell_monk_rising_sun_kick_tier_set);
    RegisterSpellScript(spell_monk_spinning_crane_kick_tier_set);
    RegisterSpellScript(spell_monk_spinning_crane_kick_channel_tier_set);
    RegisterSpellScript(spell_monk_mistweaver_tier_set_4pc);
    RegisterSpellScript(spell_monk_enveloping_mist_area);
    RegisterSpellScript(spell_monk_invigorating_mists);
    RegisterSpellScript(spell_monk_invigorating_mists_heal);
    RegisterSpellScript(spell_monk_jade_walk);
    RegisterSpellScript(spell_monk_breath_of_fire_wisdom_of_the_wall);
    RegisterSpellScript(spell_monk_flurry_strike);
    RegisterSpellScript(spell_monk_flurry_strikes);
    RegisterSpellScript(spell_monk_stand_ready);
    RegisterSpellScript(spell_monk_staggering_strikes);
    RegisterSpellScript(spell_monk_awakening_spirit);
    RegisterSpellScript(spell_monk_awakening_spirit_absorb);
    RegisterSpellScript(spell_monk_niuzaos_resolve);
    RegisterSpellScript(spell_monk_charred_passions);
    RegisterSpellScript(spell_monk_charred_passions_hit);
    RegisterSpellScript(spell_monk_celestial_flames);
    RegisterSpellScript(spell_monk_celestial_flames_splash);
    RegisterSpellScript(spell_monk_chi_wave);
    RegisterSpellScript(spell_monk_chi_wave_ready);
    RegisterSpellScript(spell_monk_exploding_keg);
    RegisterSpellScript(spell_monk_empty_the_cellar);
    RegisterSpellScript(spell_monk_keg_smash);
    RegisterSpellScript(spell_monk_life_cocoon);
    RegisterSpellAndAuraScriptPair(spell_monk_mana_tea_channel, spell_monk_mana_tea_channel_aura);
    RegisterSpellScript(spell_monk_mana_tea_passive);
    RegisterSpellScript(spell_monk_mastery_elusive_brawler);
    RegisterSpellScript(spell_monk_mists_of_life);
    RegisterSpellScript(spell_monk_open_palm_strikes);
    RegisterSpellScript(spell_monk_power_strike_periodic);
    RegisterSpellScript(spell_monk_power_strike_proc);
    RegisterSpellScript(spell_monk_pressure_points);
    RegisterSpellScript(spell_monk_provoke);
    RegisterSpellScript(spell_monk_purifying_brew);
    RegisterSpellScript(spell_monk_renewing_mist);
    RegisterSpellScript(spell_monk_renewing_mist_hot);
    RegisterSpellScript(spell_monk_rising_sun_kick);
    RegisterSpellScript(spell_monk_roll);
    RegisterSpellScript(spell_monk_roll_aura);
    RegisterAreaTriggerAI(at_monk_song_of_chi_ji);
    RegisterSpellScript(spell_monk_soothing_mist);
    RegisterSpellScript(spell_monk_soothing_mist_visual);
    RegisterSpellScript(spell_monk_stagger);
    RegisterSpellScript(spell_monk_stagger_damage_aura);
    RegisterSpellScript(spell_monk_invoke_niuzao_aura);
    RegisterSpellScript(spell_monk_stagger_debuff_aura);
    RegisterSpellScript(spell_monk_thunder_focus_tea);
    RegisterSpellScript(spell_monk_tiger_palm);
    RegisterSpellScript(spell_monk_breath_of_fire_dragonfire_brew);
    RegisterSpellScript(spell_monk_breath_of_fire_burn);
    RegisterSpellScript(spell_monk_blackout_kick_niuzao_stomp);
    RegisterSpellScript(spell_monk_niuzao_stomp);
    RegisterSpellScript(spell_monk_celestial_infusion);
    RegisterSpellScript(spell_monk_vital_flame);
    RegisterSpellScript(spell_monk_celestial_fortune);
    RegisterSpellScript(spell_monk_aspect_of_harmony);
    RegisterSpellScript(spell_monk_aspect_of_harmony_spender);
    RegisterSpellScript(spell_monk_residual_single_target);
    RegisterSpellScript(spell_monk_celestial_brew_master_of_harmony);
    RegisterSpellScript(spell_monk_vivacious_vivification_heal);
    RegisterSpellScript(spell_monk_vivify_harmonic_surge);
    RegisterSpellScript(spell_monk_harmonic_surge_damage);
    RegisterSpellScript(spell_monk_harmonic_surge_heal);
    RegisterSpellScript(spell_monk_balanced_stratagem);
    RegisterSpellScript(spell_monk_black_ox_brew);
    RegisterSpellScript(spell_monk_special_delivery);
    RegisterSpellScript(spell_monk_special_delivery_toss);
    RegisterSpellScript(spell_monk_anvil_and_stave);
    RegisterSpellAndAuraScriptPair(spell_monk_elixir_of_determination, spell_monk_elixir_of_determination_aura);
    RegisterSpellScript(spell_monk_gift_of_the_ox);
    RegisterSpellScript(spell_monk_spirit_of_the_ox);
    RegisterSpellScript(spell_monk_bring_me_another_barrel);
    RegisterSpellScript(spell_monk_fortifying_brew);
    RegisterSpellScript(spell_monk_fortifying_brew_aura);
    RegisterSpellScript(spell_monk_mantra_of_tenacity_chi_cocoon);
    RegisterSpellScript(spell_monk_bring_me_another_drink);
    RegisterSpellScript(spell_monk_empty_barrel_keg_reset);
    RegisterSpellScript(spell_monk_refreshing_drink);
    RegisterSpellScript(spell_monk_expel_harm_brewmaster);
    RegisterSpellScript(spell_monk_expel_harm_damage);
    RegisterSpellScript(spell_monk_gift_of_the_ox_heal);
    RegisterAreaTriggerAI(at_monk_healing_sphere);
    RegisterSpellScript(spell_monk_chi_burst);
    RegisterSpellScript(spell_monk_chi_burst_damage);
    RegisterSpellScript(spell_monk_chi_burst_heal);
    RegisterAreaTriggerAI(at_monk_ring_of_peace);
    RegisterSpellScript(spell_monk_mantra_of_purity_absorb);
    RegisterSpellScript(spell_monk_flow_of_chi);
    RegisterSpellScript(spell_monk_tigers_lust);
    RegisterSpellScript(spell_monk_ancient_teachings);
    RegisterSpellScript(spell_monk_chi_warding);
    RegisterSpellScript(spell_monk_crane_style);
    RegisterSpellScript(spell_monk_crane_style_rising_sun_kick);
    RegisterSpellScript(spell_monk_crashing_momentum);
    RegisterSpellScript(spell_monk_damage_share_heal);
    RegisterSpellScript(spell_monk_healing_elixir);
    RegisterSpellScript(spell_monk_mastery_gust_of_mists);
    RegisterSpellScript(spell_monk_silent_sanctuary);
    RegisterSpellScript(spell_monk_teachings_of_the_monastery);
    RegisterSpellScript(spell_monk_way_of_the_crane_blackout_kick);
    RegisterSpellScript(spell_monk_way_of_the_crane_spinning_crane_kick);
    RegisterSpellScript(spell_monk_way_of_the_crane_tiger_palm);
    RegisterSpellScript(spell_monk_invoke_chi_ji);
    RegisterSpellScript(spell_monk_invoke_yulon_celestial_harmony);
    RegisterSpellScript(spell_monk_invoke_chi_ji_gusts);
    RegisterSpellScript(spell_monk_invoke_chi_ji_gust_heal);
    RegisterSpellScript(spell_monk_chi_cocoon);
    RegisterSpellScript(spell_monk_lifecycles);
    RegisterSpellScript(spell_monk_lifecycles_charges);
    RegisterSpellScript(spell_monk_rapid_diffusion);
    RegisterSpellScript(spell_monk_pool_of_mists);
    RegisterSpellScript(spell_monk_mistline);
    RegisterSpellScript(spell_monk_mist_caller);
    RegisterSpellScript(spell_monk_morning_breeze_reset);
    RegisterSpellScript(spell_monk_morning_breeze_damage);
    RegisterSpellScript(spell_monk_secret_infusion);
    RegisterSpellScript(spell_monk_emperors_elixir);
    RegisterSpellScript(spell_monk_jadefire_stomp_release);
    RegisterSpellScript(spell_monk_jadefire_stomp_damage);
    RegisterSpellScript(spell_monk_yulons_grace);
    RegisterSpellScript(spell_monk_dance_of_chi_ji_channel);
    RegisterSpellScript(spell_monk_dance_of_chi_ji_damage);
    RegisterSpellScript(spell_monk_dome_of_mist);
    RegisterSpellScript(spell_monk_celestial_conduit);
    RegisterSpellScript(spell_monk_celestial_conduit_talent);
    RegisterSpellScript(spell_monk_celestial_conduit_tick);
    RegisterSpellScript(spell_monk_unity_within);
    RegisterSpellScript(spell_monk_heart_of_the_jade_serpent);
    RegisterSpellScript(spell_monk_heart_of_the_jade_serpent_buff);
    RegisterSpellScript(spell_monk_courage_of_the_white_tiger);
    RegisterSpellScript(spell_monk_courage_of_the_white_tiger_claw);
    RegisterSpellScript(spell_monk_courage_of_the_white_tiger_invoke);
    RegisterSpellScript(spell_monk_invoke_yulon);
    RegisterSpellScript(spell_monk_soothing_breath);
    RegisterSpellScript(spell_monk_strength_of_the_black_ox);
    RegisterSpellScript(spell_monk_strength_of_the_black_ox_absorb);
    RegisterSpellScript(spell_monk_inner_compass);
    RegisterSpellScript(spell_monk_spiritfont_proc);
    RegisterSpellScript(spell_monk_spiritfont_buff);
    RegisterSpellScript(spell_monk_spiritfont_soothing_mist);
    RegisterSpellScript(spell_monk_rising_sun_kick_modifiers);
}
