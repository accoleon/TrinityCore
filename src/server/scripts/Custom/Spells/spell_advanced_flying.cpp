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
 * Advanced Flying / Skyriding spell scripts
 * Based on hwis/DragonCore + TrinityCore PR #30199 (Traesh)
 *
 * Key insight: Active abilities (374763, 372608, 361584) require
 * CasterAuraSpell = 372773 (Vigor) in DB2 SpellAuraRestrictions.
 * Without Vigor aura, client AND server block the cast.
 */

#include "DB2Stores.h"
#include "Log.h"
#include "Map.h"
#include "ScriptMgr.h"
#include "Player.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "SpellAuraEffects.h"
#include "Unit.h"
#include "WorldSession.h"
#include "World.h"
#include <G3D/g3dmath.h>

// Roadmap item 448 slice B: ported from third-party-cores/stefalwow @ 33d5265bc037
// (src/server/scripts/Custom/Spells/spell_advanced_flying.cpp). Every hook is a no-op while
// Skyriding.Enable = 0; removal paths stay allowed so state set while it was on is removable.
static bool SkyridingEnabled()
{
    return sWorld->getIntConfig(CONFIG_SKYRIDING_ENABLE) != 0;
}

// item 448 slice D: humans only (user 2026-10-12) - every periodic/update hook skips a bot session
// silently (a per-tick log line would flood; the apply-time hooks log skip-bot once)
static bool IsBotUnit(Unit const* unit)
{
    Player const* player = unit ? unit->ToPlayer() : nullptr;
    return player && player->GetSession()->IsBotSession();
}

// acceptance probe (Logger.spells.skyriding at debug): position, vigor and adv-flying velocity
static void LogSkyState(Unit const* unit, char const* tag)
{
    TC_LOG_DEBUG("spells.skyriding", "skyriding {} {}: pos {:.2f} {:.2f} {:.2f} o {:.3f} pitch {:.3f} vigor {}/{} advVel {:.2f} vigorAura {} cache {} mflags 0x{:X} fcap {}",
        tag, unit->GetName(), unit->GetPositionX(), unit->GetPositionY(), unit->GetPositionZ(), unit->GetOrientation(),
        unit->m_movementInfo.pitch, unit->GetPower(POWER_ALTERNATE_MOUNT), unit->GetMaxPower(POWER_ALTERNATE_MOUNT),
        unit->GetAdvFlyingVelocity(), unit->HasAura(SPELL_SKYRIDING_VIGOR), unit->HasAura(433547), uint64(unit->m_movementInfo.GetMovementFlags()), unit->GetFlightCapabilityID());
}

// Unit::IsInAir does not exist in this tree; same test spell_dragonriding uses for its Thrill check.
// (a floor-height test alone reads "in air" on a WMO floor such as Stormwind's streets - measured in the
// acceptance run - so the regen check below asks the client's movement flags instead)
static bool IsAboveFloor(Unit const* unit)
{
    float const ground = unit->GetFloorZ();
    return G3D::fuzzyGt(unit->GetPositionZ(), ground + GROUND_HEIGHT_TOLERANCE)
        || G3D::fuzzyLt(unit->GetPositionZ(), ground - GROUND_HEIGHT_TOLERANCE);
}

static constexpr float THRILL_OF_THE_SKIES_MIN_VELOCITY = 40.f;

static constexpr float LIGHTNING_RUSH_IMPULSE_PER_TICK = 15.f;  // forward impulse per 1s tick of the 5s burst
static constexpr float NEAR_WALL_RANGE = 24.f;                  // wall skim detection distance
static constexpr float NEAR_GROUND_RANGE = 18.f;                // low altitude above terrain counts as skimming too
static constexpr float MIN_SKIM_ALTITUDE = 2.f;                 // standing on the ground is not skimming
static constexpr uint32 STATIC_CHARGE_TICK = 1000;              // 1 stack per second near a surface
static constexpr uint32 STATIC_CHARGE_MAX_STACKS = 10;          // spell 418590 "Stackable up to 10"
static constexpr int32 STATIC_CHARGE_DURATION_MS = 5000;        // spell 418590 duration, forced onto the aura

enum AdvancedFlyingSpells
{
    SPELL_STEADY_FLIGHT         = 404468,
    SPELL_SKYRIDING             = 404464,

    SPELL_SKYRIDING_BASICS      = 376777,
    SPELL_SWITCH_FLIGHT_STYLE   = 436854,
    // SPELL_SKYRIDING_VIGOR 372773: Player.h enum DragonRidingSpells
    SPELL_LIFT_OFF_1            = 374763,
    SPELL_LIFT_OFF_2            = 372610,
    SPELL_LIFT_OFF_3            = 386451,
    SPELL_THRILL_OF_THE_SKIES   = 377234,
    SPELL_THRILL_OF_THE_SKIES_2 = 383366,
    SPELL_SURGE_FORWARD         = 372608,
    SPELL_WHIRLING_SURGE        = 361584,

    SPELL_ENERGY_WIDGET         = 423624,
    SPELL_VIGOR_CACHE           = 433547,
    SPELL_DRAGONRIDER_ENERGIZE = 372606,

    SPELL_EVOKER_SOAR_RACIAL    = 369536,

    SPELL_WHIRLING_SURGE_2      = 376359,
    SPELL_LIGHTNING_RUSH        = 418592,
    SPELL_STATIC_CHARGE_STACKS  = 418590,
    SPELL_STATIC_CHARGE_READY   = 419252,

    // Skyriding choice node passives (trait tree)
    SPELL_TALENT_WHIRLING_SURGE = 447981,
    SPELL_TALENT_LIGHTNING_RUSH = 447982,

    SPELL_AIR_STOP = 403092,
    SPELL_SECOND_WIND = 425782,

    ACHIEVEMENT_DYNAMIC_FLIGHT_SECOND_WIND = 61553,
    ACHIEVEMENT_DYNAMIC_FLIGHT_AIR_STOP = 61554,
};

static void SendFacingImpulse(Unit* caster, float speed)
{
    if (!SkyridingEnabled() || IsBotUnit(caster))
        return;

    float orientation = caster->GetOrientation();
    float pitch = caster->m_movementInfo.pitch;
    float cosPitch = std::cos(pitch);
    Position direction(
        std::cos(orientation) * cosPitch * speed,
        std::sin(orientation) * cosPitch * speed,
        std::sin(pitch) * speed
    );
    LogSkyState(caster, "impulse-facing");
    TC_LOG_DEBUG("spells.skyriding", "skyriding impulse dir {:.2f} {:.2f} {:.2f}", direction.GetPositionX(), direction.GetPositionY(), direction.GetPositionZ());
    caster->SendAddImpulse(direction);
}

static SpellCastResult CheckSkyriding(SpellScript* script)
{
    LogSkyState(script->GetCaster(), "checkcast");
    if (!SkyridingEnabled())
        return SPELL_CAST_OK; // no-op: the DB2 CasterAuraSpell (Vigor) gate stays the client/server check

    Unit* caster = script->GetCaster();
    if (!caster->HasUnitMovementFlag(MOVEMENTFLAG_CAN_ADV_FLY))
    {
        script->SetCustomCastResultMessage(SPELL_CUSTOM_ERROR_REQUIRES_SKYRIDING);
        return SPELL_FAILED_CUSTOM_ERROR;
    }
    return SPELL_CAST_OK;
}

// Spell 436854 - Switch Flight Style
class spell_switch_flight : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SKYRIDING, SPELL_STEADY_FLIGHT, SPELL_SKYRIDING_VIGOR });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (!SkyridingEnabled())
            return;
        Unit* caster = GetCaster();
        if (!caster)
            return;

        Player* player = caster->ToPlayer();
        if (!player)
            return;

        bool hasSkyriding = caster->HasAura(SPELL_SKYRIDING);
        //bool hasSteadyFlight = caster->HasAura(SPELL_STEADY_FLIGHT);

        caster->RemoveAura(SPELL_SKYRIDING);
        caster->RemoveAura(SPELL_STEADY_FLIGHT);

        if (hasSkyriding)
        {
            caster->CastSpell(caster, SPELL_STEADY_FLIGHT, true);
            caster->RemoveAura(SPELL_SKYRIDING_VIGOR);
            if (caster->IsMounted())
            {
                player->UpdateDynamicFlight(false);
                // item 1290: since upstream af57892979 the FlightCapabilityID is the advanced-flying
                // state (SetFlightCapabilityID drives CanAdvFly; login/teleport resend CAN_ADV_FLY while
                // it is non-zero). Re-pick the mount capability now that 404468 is on (455-457 Steady rows
                // carry FlightCapability 0 and the steady flight speed aura), and clear any FlightCapability
                // the skyriding branch set when the picked row has none.
                caster->UpdateMountCapability();
                if (caster->GetFlightCapabilityID())
                    caster->SetFlightCapabilityID(0, true);
                caster->SetCanAdvFly(false);
                caster->SetCanDoubleJump(caster->HasAura(SPELL_DH_DOUBLE_JUMP));
                caster->UpdateSpeed(MOVE_FLIGHT);
            }
        }
        else
        {
            caster->CastSpell(caster, SPELL_SKYRIDING, true);
            if (!caster->HasAura(SPELL_SKYRIDING_VIGOR))
                caster->CastSpell(caster, SPELL_SKYRIDING_VIGOR, true);
            if (caster->IsMounted())
            {
                // item 1290: re-pick the capability without 404468 (462 carries FlightCapability 1 and
                // Dynamic Flight) before the explicit skyriding state below
                caster->UpdateMountCapability();
                player->UpdateDynamicFlight(true);
                caster->SetCanAdvFly(true);
                caster->SetCanDoubleJump(true);
                caster->SetFlightCapabilityID(1, true);
                caster->SendAdvFlyingSpeedBurst();
            }
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_switch_flight::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Skyward Ascent (Abheben) - Spells 374763, 372610, 386451
class spell_af_skyward_ascent : public SpellScript
{
    SpellCastResult CheckCast()
    {
        return CheckSkyriding(this);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        if (!SkyridingEnabled())
            return;
        if (Unit* caster = GetCaster())
        {
            float orientation = caster->GetOrientation();
            float horizontalSpeed = 12.25f;
            Position direction(
                std::cos(orientation) * horizontalSpeed,
                std::sin(orientation) * horizontalSpeed,
                49.0f
            );
            LogSkyState(caster, "impulse-ascent");
            caster->SendAddImpulse(direction);
        }
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_af_skyward_ascent::CheckCast);
        OnEffectHitTarget += SpellEffectFn(spell_af_skyward_ascent::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Surge Forward - Spell 372608
class spell_af_surge_forward : public SpellScript
{
    SpellCastResult CheckCast()
    {
        return CheckSkyriding(this);
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        if (Unit* caster = GetCaster())
            SendFacingImpulse(caster, 30.0f);
    }

    void Register() override
    {
        OnCheckCast         += SpellCheckCastFn(spell_af_surge_forward::CheckCast);
        OnEffectHitTarget   += SpellEffectFn(spell_af_surge_forward::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// Whirling Surge - Spell 361584
class spell_af_whirling_surge : public SpellScript
{
    void HandleDummy()
    {
        if (!SkyridingEnabled())
            return;
        Player* caster = GetCaster()->ToPlayer();
        if (!caster)
            return;

        float speed = 60.0f;
        float orientation = caster->GetOrientation();
        float pitch = caster->m_movementInfo.pitch;

        float deltaX = speed * std::cos(orientation) * std::cos(pitch);
        float deltaY = speed * std::sin(orientation) * std::cos(pitch);
        float deltaZ = speed * std::sin(pitch);

        caster->AddMoveImpulse(Position(deltaX, deltaY, deltaZ));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_af_whirling_surge::HandleDummy);
    }
};

// 361584 - Whirling Surge (AuraScript for periodic impulse ticks)
// Wowhead: Apply Aura: Dummy, 3s duration. Sniff: 5-6 impulse ticks at magnitude 5.0, facing+pitch oriented.
class spell_dragonriding_whirling_surge_aura : public AuraScript
{
    void HandlePeriodicDummy(AuraEffect const* /*aurEff*/)
    {
        if (Unit* target = GetTarget())
            SendFacingImpulse(target, 5.0f);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dragonriding_whirling_surge_aura::HandlePeriodicDummy, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

// 392752 - Launch Boost (SpellScript for initial upward impulse on spell hit)
// Wowhead: Periodic Dummy, period 100ms, duration 2s. Sniff: Z=45 impulse on first hit.
class spell_dragonriding_launch_boost : public SpellScript
{
    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        if (!SkyridingEnabled())
            return;
        if (Unit* caster = GetCaster())
        {
            Position direction(0.0f, 0.0f, 45.0f);
            caster->SendAddImpulse(direction);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_dragonriding_launch_boost::HandleHit, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 392752 - Launch Boost (AuraScript for periodic forward impulse ticks after initial launch)
class spell_dragonriding_launch_boost_aura : public AuraScript
{
    void HandlePeriodicDummy(AuraEffect const* /*aurEff*/)
    {
        if (Unit* target = GetTarget())
        {
            if (!target->HasUnitMovementFlag(MOVEMENTFLAG_CAN_ADV_FLY))
                return;

            SendFacingImpulse(target, 5.0f);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dragonriding_launch_boost_aura::HandlePeriodicDummy, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 406095 - Dynamic Flight
class spell_dragonriding : public AuraScript
{
    void OnPeriodic(AuraEffect const* /*aurEff*/)
    {
        if (!SkyridingEnabled() || IsBotUnit(GetTarget()))
            return;
        if (++_samples % 3 == 0) // ~1 s at the 300 ms EFFECT_2 period
            LogSkyState(GetTarget(), "sample");
        float advFlyingVelocity = GetTarget()->GetAdvFlyingVelocity();
        // item 1290: upstream af57892979 removed the SPELL_AURA_ADV_FLYING handler; advanced flying is
        // active while the unit holds a FlightCapability (upstream's own test, Player/MovementHandler)
        bool advFylingEnabled = GetTarget()->GetFlightCapabilityID() != 0;

        bool isInAir = IsAboveFloor(GetTarget());

        if (isInAir && advFlyingVelocity && advFylingEnabled)
        {
            if (advFlyingVelocity > THRILL_OF_THE_SKIES_MIN_VELOCITY)
            {
                if (!GetTarget()->HasAura(SPELL_THRILL_OF_THE_SKIES))
                    GetTarget()->CastSpell(GetTarget(), SPELL_THRILL_OF_THE_SKIES, TRIGGERED_FULL_MASK);
                GetTarget()->CastSpell(GetTarget(), SPELL_THRILL_OF_THE_SKIES_2, TRIGGERED_FULL_MASK);
            }
            else
                GetTarget()->RemoveAurasDueToSpell(SPELL_THRILL_OF_THE_SKIES);
            GetTarget()->RemoveAurasDueToSpell(SPELL_THRILL_OF_THE_SKIES_2);
        }
        else
        {
            GetTarget()->RemoveAurasDueToSpell(SPELL_THRILL_OF_THE_SKIES);
            GetTarget()->RemoveAurasDueToSpell(SPELL_THRILL_OF_THE_SKIES_2);
        }

        // Soar Evoker
        if (!isInAir && GetTarget()->HasAura(SPELL_EVOKER_SOAR_RACIAL))
            GetTarget()->RemoveAura(SPELL_EVOKER_SOAR_RACIAL);
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (!SkyridingEnabled())
            return;
        // item 448 slice C: humans only - a bot that mounts a dragon (capability 462 casts 406095
        // itself) gets no vigor driver
        if (Player* player = GetTarget()->ToPlayer())
            if (player->GetSession()->IsBotSession())
            {
                TC_LOG_DEBUG("spells.skyriding", "skyriding skip-bot {}: dynamic-flight apply", player->GetName());
                return;
            }
        if (Unit* caster = GetCaster())
            caster->AddAura(SPELL_DRAGONRIDER_ENERGY, caster);
        GetTarget()->CastSpell(GetTarget(), SPELL_ENERGY_WIDGET, true);
        GetTarget()->SetPower(POWER_ALTERNATE_MOUNT, GetTarget()->GetPower(POWER_ALTERNATE_MOUNT), true);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* caster = GetCaster())
        {
            caster->RemoveAura(SPELL_DRAGONRIDER_ENERGY);
            caster->RemoveAura(SPELL_VIGOR_CACHE);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_dragonriding::OnPeriodic, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
        OnEffectApply += AuraEffectApplyFn(spell_dragonriding::OnApply, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_dragonriding::OnRemove, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

    uint32 _samples = 0;
};

// 372771 - Dragonrider Energy
class spell_dragonrider_energy : public AuraScript
{
    void OnPeriodic(AuraEffect* /*aurEff*/)
    {
        if (!SkyridingEnabled())
            return;
        Unit* caster = GetCaster();
        if (!caster || !caster->IsPlayer() || IsBotUnit(caster))
            return;

        // item 448 slice C root cause of "vigor stays 0": this runs every 1 s (372771 EFFECT_1 period);
        // AddAura on an existing 433547 refreshes it -> Aura::SetStackAmount -> ChangeAmount(CalculateAmount)
        // resets every effect to its DB2 base (0), wiping spell_af_energy's EFFECT_1 regen accumulator
        // between its 10 s ticks. Create the cache only when it is missing.
        if (!caster->HasAura(SPELL_VIGOR_CACHE))
            caster->AddAura(SPELL_VIGOR_CACHE, caster);

        int newMaxPower = 3;

        if (caster->HasAura(377920) && !caster->HasAura(377921) && !caster->HasAura(377922))
        {
            newMaxPower = 4;
        }
        else if (caster->HasAura(377921) && caster->HasAura(377920) && !caster->HasAura(377922))
        {
            newMaxPower = 5;
        }
        else if (caster->HasAura(377922) && caster->HasAura(377921) && caster->HasAura(377920))
        {
            newMaxPower = 6;
        }

        caster->SetMaxPower(POWER_ALTERNATE_MOUNT, newMaxPower);
    }

    void Register() override
    {
        OnEffectUpdatePeriodic += AuraEffectUpdatePeriodicFn(spell_dragonrider_energy::OnPeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 372773 - Dragonrider Energy
// EFFECT_0 SPELL_AURA_DUMMY (was SPELL_AURA_ENABLE_ALT_POWER in older DB2), EFFECT_1
// SPELL_AURA_PERIODIC_DUMMY at 10 s, EFFECT_2 force-casts 384557 (traits loadout)
class spell_af_energy : public AuraScript
{
    void OnPeriodic(AuraEffect const* /*aurEff*/)
    {
        if (!SkyridingEnabled() || IsBotUnit(GetCaster()))
            return;
        if (Unit* caster = GetCaster())
        {
            AuraEffect const* cacheEff = caster->GetAuraEffect(SPELL_VIGOR_CACHE, EFFECT_1);
            TC_LOG_DEBUG("spells.skyriding", "skyriding regen-tick {}: should {} flightCap {} cache1 {}", caster->GetName(),
                ShouldRegenEnergy(caster), caster->GetFlightCapabilityID(), cacheEff ? cacheEff->GetAmount() : -1);
            if (ShouldRegenEnergy(caster))
            {
                if (AuraEffect* subAmountAurEff = caster->GetAuraEffect(SPELL_VIGOR_CACHE, EFFECT_1))
                {
                    int32 baseRegen = 20; // Todo : Calculate this based on talents & if we are thrilled/grounded

                    int32 newAmount = subAmountAurEff->GetAmount() + baseRegen;

                    if (newAmount >= 100)
                    {
                        newAmount -= 100;

                        caster->CastSpell(caster, SPELL_DRAGONRIDER_ENERGIZE, TRIGGERED_FULL_MASK);
                        LogSkyState(caster, "regen-energize");

                        if (AuraEffect* amountAurEff = caster->GetAuraEffect(SPELL_VIGOR_CACHE, EFFECT_0))
                            amountAurEff->SetAmount(caster->GetPower(POWER_ALTERNATE_MOUNT));
                    }

                    subAmountAurEff->SetAmount(newAmount);
                    subAmountAurEff->GetBase()->SetNeedClientUpdateForTargets();
                }
            }
        }
    }

    bool ShouldRegenEnergy(Unit const* caster) const
    {
        if (caster->GetPower(POWER_ALTERNATE_MOUNT) == caster->GetMaxPower(POWER_ALTERNATE_MOUNT))
            return false;

        FlightCapabilityEntry const* flightCapabilityEntry = sFlightCapabilityStore.LookupEntry(caster->GetFlightCapabilityID());
        if (!flightCapabilityEntry)
            return false;

        float velocityRegenThreshold = flightCapabilityEntry->MaxVel * flightCapabilityEntry->VigorRegenMaxVelCoefficient;
        if (caster->GetAdvFlyingVelocity() >= velocityRegenThreshold)
            return true;

        bool const airborne = caster->m_movementInfo.HasMovementFlag(MovementFlags(MOVEMENTFLAG_FALLING | MOVEMENTFLAG_FLYING | MOVEMENTFLAG_ADV_FLYING));
        return !airborne || caster->IsInWater();
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_VIGOR_CACHE);
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (!SkyridingEnabled() || IsBotUnit(GetTarget()))
            return;
        Unit* target = GetTarget();
        if (!target->HasAura(SPELL_VIGOR_CACHE))
        {
            CastSpellExtraArgs extraArgs(TRIGGERED_FULL_MASK);
            extraArgs.AddSpellMod(SPELLVALUE_BASE_POINT0, target->GetPower(POWER_ALTERNATE_MOUNT));
            target->CastSpell(target, SPELL_VIGOR_CACHE, extraArgs);
        }
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_af_energy::OnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        // stefalwow bound OnEffectUpdatePeriodic, which runs only when the period is (re)computed -
        // never per tick, so ground regen never fired (measured: 0 energize in 150 s); the 10 s tick is OnEffectPeriodic
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_af_energy::OnPeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
        OnEffectRemove += AuraEffectRemoveFn(spell_af_energy::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 418592 - Lightning Rush
class spell_lightning_rush : public SpellScript
{
    SpellCastResult CheckCast()
    {
        return CheckSkyriding(this);
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_lightning_rush::CheckCast);
    }
};

// 418592 - Lightning Rush (sustained boost ticks)
class spell_lightning_rush_aura : public AuraScript
{
    void OnPeriodicTick(AuraEffect const* /*aurEff*/)
    {
        if (Unit* target = GetTarget())
            SendFacingImpulse(target, LIGHTNING_RUSH_IMPULSE_PER_TICK);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_lightning_rush_aura::OnPeriodicTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

static bool IsNearSurface(Unit* unit)
{
    float const x = unit->GetPositionX();
    float const y = unit->GetPositionY();
    float const z = unit->GetPositionZ();

    Map* map = unit->GetMap();
    float const groundBelow = map->GetHeight(unit->GetPhaseShift(), x, y, z + 1.f);
    if (groundBelow == INVALID_HEIGHT)
        return false;

    float const altitude = z - groundBelow;
    if (altitude < MIN_SKIM_ALTITUDE) // standing or walking on the ground is not skimming
        return false;

    // model surfaces (trees, buildings, cliff walls) through line of sight rays
    for (int i = 0; i < 4; ++i)
    {
        float const angle = unit->GetOrientation() + i * (float(M_PI) / 2.f);
        if (!unit->IsWithinLOS(x + std::cos(angle) * NEAR_WALL_RANGE, y + std::sin(angle) * NEAR_WALL_RANGE, z + 1.f))
            return true;
    }

    if (altitude < NEAR_GROUND_RANGE) // low pass over terrain
        return true;

    for (int i = 0; i < 4; ++i)
    {
        float const angle = unit->GetOrientation() + i * (float(M_PI) / 2.f);
        float const sample = map->GetHeight(unit->GetPhaseShift(),
            x + std::cos(angle) * NEAR_WALL_RANGE, y + std::sin(angle) * NEAR_WALL_RANGE, z + 1.f);
        if (sample != INVALID_HEIGHT && sample > z) // terrain rises above the flight level
            return true;
    }

    return false;
}

// 406095 - Dynamic Flight (second script): Static Charge accrual for the Lightning Rush choice node.
// Dynamic Flight is only present while a skyriding mount is active, so this runs exactly for
// skyriding players and needs no per-player bookkeeping. EFFECT_2 ticks every 300 ms;
// ticks are accumulated to one step per second (Vigor's EFFECT_1 at 10 s is too coarse).
class spell_af_static_charge : public AuraScript
{
    void OnPeriodic(AuraEffect const* aurEff)
    {
        if (!SkyridingEnabled() || IsBotUnit(GetTarget()))
            return;
        _accumulated += uint32(aurEff->GetPeriod());
        if (_accumulated < STATIC_CHARGE_TICK)
            return;
        _accumulated -= STATIC_CHARGE_TICK;

        Player* player = GetTarget()->ToPlayer();
        if (!player)
            return;

        if (!player->HasSpell(SPELL_LIGHTNING_RUSH) || !player->HasUnitMovementFlag(MOVEMENTFLAG_CAN_ADV_FLY))
            return;

        Aura* stacks = player->GetAura(SPELL_STATIC_CHARGE_STACKS);

        // the charge expired unused - the button enabler must not outlive it
        if (!stacks)
            player->RemoveAura(SPELL_STATIC_CHARGE_READY);

        if (stacks && stacks->GetStackAmount() >= STATIC_CHARGE_MAX_STACKS)
        {
            if (!player->HasAura(SPELL_STATIC_CHARGE_READY))
                player->CastSpell(player, SPELL_STATIC_CHARGE_READY, true);
            return;
        }

        if (!IsNearSurface(player))
            return;

        // direct aura application - spell 418590 carries CasterAuraSpell 417888 (storm rider
        // form) which normal players do not have, so a triggered cast would be rejected
        if (!stacks)
            stacks = player->AddAura(SPELL_STATIC_CHARGE_STACKS, player);

        if (!stacks)
            return;

        if (stacks->GetStackAmount() < STATIC_CHARGE_MAX_STACKS)
            stacks->SetStackAmount(stacks->GetStackAmount() + 1);

        // force the intended duration - some server data builds carry a truncated one,
        // which made the aura expire between ticks
        stacks->SetMaxDuration(STATIC_CHARGE_DURATION_MS);
        stacks->SetDuration(STATIC_CHARGE_DURATION_MS);
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        target->RemoveAura(SPELL_STATIC_CHARGE_STACKS);
        target->RemoveAura(SPELL_STATIC_CHARGE_READY);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_af_static_charge::OnPeriodic, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
        OnEffectRemove += AuraEffectRemoveFn(spell_af_static_charge::OnRemove, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

    uint32 _accumulated = 0;
};

// 447982 - Lightning Rush (choice node passive)
class spell_af_swap_lightning_rush : public AuraScript
{
    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (!SkyridingEnabled())
            return;
        Player* player = GetTarget()->ToPlayer();
        if (!player || player->GetSession()->IsBotSession())
            return;

        if (player->HasSpell(SPELL_WHIRLING_SURGE_2))
            player->RemoveSpell(SPELL_WHIRLING_SURGE_2);
        if (player->HasSpell(SPELL_WHIRLING_SURGE))
            player->RemoveSpell(SPELL_WHIRLING_SURGE);
        if (!player->HasSpell(SPELL_LIGHTNING_RUSH))
            player->LearnSpell(SPELL_LIGHTNING_RUSH, false);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_af_swap_lightning_rush::OnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 447981 - Whirling Surge (choice node passive)
class spell_af_swap_whirling_surge : public AuraScript
{
    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (!SkyridingEnabled())
            return;
        Player* player = GetTarget()->ToPlayer();
        if (!player || player->GetSession()->IsBotSession())
            return;

        if (player->HasSpell(SPELL_LIGHTNING_RUSH))
            player->RemoveSpell(SPELL_LIGHTNING_RUSH);
        if (!player->HasSpell(SPELL_WHIRLING_SURGE_2))
            player->LearnSpell(SPELL_WHIRLING_SURGE_2, false);
        if (!player->HasSpell(SPELL_WHIRLING_SURGE))
            player->LearnSpell(SPELL_WHIRLING_SURGE, false);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_af_swap_whirling_surge::OnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// PlayerScript: Auto-teach Skyriding abilities + apply Vigor
class adv_flying_check : public PlayerScript
{
public:
    adv_flying_check() : PlayerScript("adv_flying_check") { }

    void CheckFlying(Player* player) const
    {
        if (!SkyridingEnabled() || !player || !player->IsInWorld())
            return;
        // item 448 slice C: humans only - a bot session never gets the skyriding kit/Vigor (user 2026-10-12)
        if (player->GetSession()->IsBotSession())
        {
            TC_LOG_DEBUG("spells.skyriding", "skyriding skip-bot {}: adv_flying_check", player->GetName());
            return;
        }

        uint8 level = player->GetLevel();

        if (level >= 10)
        {
            auto learn = [&](uint32 spellId) {
                if (!player->HasSpell(spellId))
                    player->LearnSpell(spellId, false);
            };

            learn(SPELL_SKYRIDING_BASICS);
            learn(SPELL_LIFT_OFF_1);
            learn(SPELL_SURGE_FORWARD);

            // Whirling Surge / Lightning Rush choice node - only one of the two may be known
            bool lightningRushSelected = player->HasSpell(SPELL_TALENT_LIGHTNING_RUSH) || player->HasSpell(SPELL_LIGHTNING_RUSH);
            if (lightningRushSelected)
            {
                player->RemoveSpell(SPELL_WHIRLING_SURGE_2);
                player->RemoveSpell(SPELL_WHIRLING_SURGE);
            }
            else
            {
                learn(SPELL_WHIRLING_SURGE);
                if (player->HasSpell(SPELL_TALENT_WHIRLING_SURGE))
                    player->RemoveSpell(SPELL_LIGHTNING_RUSH);
            }

            auto completeAchievement = [&](uint32 achievementId)
                {
                    if (AchievementEntry const* achievementEntry = sAchievementStore.LookupEntry(achievementId))
                        if (!player->HasAchieved(achievementId))
                            player->CompletedAchievement(achievementEntry);
                };

            // item 448 slice D: a character getting Switch Flight Style now for the first time has made no
            // choice yet - an area-forced Steady Flight (404468 without 404464) must not read as one
            bool const firstSwitchGrant = level >= 20 && !player->HasSpell(SPELL_SWITCH_FLIGHT_STYLE);

            if (level >= 20)
            {
                learn(SPELL_SWITCH_FLIGHT_STYLE);
                completeAchievement(ACHIEVEMENT_DYNAMIC_FLIGHT_SECOND_WIND);
                learn(SPELL_SECOND_WIND);
            }

            if (level >= 30)
            {
                learn(SPELL_AIR_STOP);
                completeAchievement(ACHIEVEMENT_DYNAMIC_FLIGHT_AIR_STOP);
            }

            // item 448 slice D: the flight style is the player's saved choice (404464/404468 are saved),
            // not re-derived each login:
            //   404464 present          -> Skyriding (a 404468 beside it is phase 1's area-forced one)
            //   404468 alone            -> Steady Flight chosen through Switch Flight Style - kept
            //   neither (or first grant) -> default Skyriding
            // Player::UpdateFlightStyleAura (phase 1, item 233) then adds/drops the area-forced 404468.
            bool const hasSkyriding = player->HasAura(SPELL_SKYRIDING);
            bool const hasSteady = player->HasAura(SPELL_STEADY_FLIGHT);
            if (!hasSkyriding && (!hasSteady || firstSwitchGrant))
                player->CastSpell(player, SPELL_SKYRIDING, true);
            TC_LOG_DEBUG("spells.skyriding", "skyriding flight-style {}: saved skyriding {} steady {} -> skyriding {} steady {}",
                player->GetName(), hasSkyriding, hasSteady, player->HasAura(SPELL_SKYRIDING), player->HasAura(SPELL_STEADY_FLIGHT));
            player->UpdateFlightStyleAura();

            // Vigor aura: CRITICAL for active abilities (CasterAuraSpell=372773 in DB2)
            if (player->HasAura(SPELL_SKYRIDING) && !player->HasAura(SPELL_SKYRIDING_VIGOR))
                player->CastSpell(player, SPELL_SKYRIDING_VIGOR, true);
            if (player->HasAura(SPELL_STEADY_FLIGHT) && player->HasAura(SPELL_SKYRIDING_VIGOR))
                player->RemoveAura(SPELL_SKYRIDING_VIGOR);
        }
    }

    void OnLogin(Player* player, bool /*firstLogin*/) override
    {
        CheckFlying(player);
    }

    void OnLevelChanged(Player* player, uint8 /*oldLevel*/) override
    {
        CheckFlying(player);
    }
};

void AddSC_advanced_flying_spell_scripts()
{
    RegisterSpellScript(spell_switch_flight);
    RegisterSpellScript(spell_af_skyward_ascent);
    RegisterSpellScript(spell_af_surge_forward);
    //RegisterSpellScript(spell_af_whirling_surge);
    RegisterSpellAndAuraScriptPair(spell_af_whirling_surge, spell_dragonriding_whirling_surge_aura);
    RegisterSpellAndAuraScriptPair(spell_dragonriding_launch_boost, spell_dragonriding_launch_boost_aura);
    RegisterSpellScript(spell_dragonriding);
    RegisterSpellScript(spell_dragonrider_energy);
    RegisterSpellScript(spell_af_energy);
    RegisterSpellAndAuraScriptPair(spell_lightning_rush, spell_lightning_rush_aura);
    RegisterSpellScript(spell_af_static_charge);
    RegisterSpellScript(spell_af_swap_lightning_rush);
    RegisterSpellScript(spell_af_swap_whirling_surge);
    new adv_flying_check();
}
