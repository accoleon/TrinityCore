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

#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "SpellScript.h"

enum ProfessionalProtography
{
    QUEST_PROFESSIONAL_PROTOGRAPHY      = 66527,
    NPC_KILL_CREDIT_USED_TRAMPOLINE     = 193865,
    NPC_SLUMBERING_PROTO_DRAGON         = 193868,
    SPELL_KNOCKBACK_BIG                 = 372792, // client data: KNOCK_BACK, MiscValue 180, BasePoints 100, 20 yd
    SPELL_TRAMPOLINE_TIME               = 372614, // client data: JUMP_CHARGE (params 655) + PLAY_SOUND 209630
    EVENT_JUMP_VERTICAL_ENHANCEMENT     = 1
};

// The landing on the pillar top under the Slumbering Proto-Dragon: the guide's photograph point (38.77, 84.04).
// The z is read from the map at the landing; the search starts above the pillar top (the dragon stands at z 216).
Position const PillarTopLanding = { 901.289f, 1561.92f, 0.0f };
float constexpr PillarTopSearchZ = 260.0f;
Milliseconds constexpr LaunchTime = 3s;
float constexpr LaunchArcHeight = 15.0f;
// Spell::EffectKnockBack's speeds for Knockback Big: MiscValue 180 and BasePoints 100, times 0.1.
float constexpr KnockbackSpeedXY = 18.0f;
float constexpr KnockbackSpeedZ = 10.0f;

// Serverside areatrigger on the Vertical Enhancement Apparatus 376894 (The Waking Shores 38.94, 83.39).
// The client data's Trampoline Time 372614 (inferred to be the spring's launch) is a JUMP_CHARGE whose destination is
// TARGET_DEST_NEARBY_ENTRY at range 0; its jump target and JumpChargeParams 655 are in no data source, so the launch is
// a MoveJump to the pillar top: a player on Professional Protography is shot up the pillar and given the trampoline
// credit. The landing, the 3 s flight and the 15 yd arc are inferred.
struct at_waking_shores_vertical_enhancement_apparatus : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (Player* player = unit->ToPlayer())
            Launch(player);
    }

    // A player already standing on the spring when the quest is accepted (or one whose jump was cut short and who fell
    // back onto it) does not enter again: the players inside are rechecked every half second.
    void OnUpdate(uint32 diff) override
    {
        if (_recheckMs > diff)
        {
            _recheckMs -= diff;
            return;
        }
        _recheckMs = RecheckIntervalMs;

        for (ObjectGuid const& guid : at->GetInsideUnits())
            if (guid.IsPlayer())
                if (Player* player = ObjectAccessor::GetPlayer(*at, guid))
                    Launch(player);
    }

private:
    static constexpr uint32 RecheckIntervalMs = 500;
    uint32 _recheckMs = RecheckIntervalMs;

    static void Launch(Player* player)
    {
        if (player->GetQuestStatus(QUEST_PROFESSIONAL_PROTOGRAPHY) != QUEST_STATUS_INCOMPLETE)
            return;

        if (!player->IsAlive() || player->IsInFlight() || player->GetVehicle() || player->HasUnitState(UNIT_STATE_JUMPING))
            return;

        Position landing = PillarTopLanding;
        float z = player->GetMap()->GetHeight(player->GetPhaseShift(), landing.GetPositionX(), landing.GetPositionY(), PillarTopSearchZ, true, PillarTopSearchZ);
        if (z <= INVALID_HEIGHT)
        {
            TC_LOG_ERROR("scripts.waking_shores", "at_waking_shores_vertical_enhancement_apparatus: no ground under the pillar landing ({}, {})", landing.GetPositionX(), landing.GetPositionY());
            return;
        }
        landing.m_positionZ = z;
        landing.SetOrientation(player->GetAbsoluteAngle(landing));

        player->KilledMonsterCredit(NPC_KILL_CREDIT_USED_TRAMPOLINE);
        player->GetMotionMaster()->MoveJump(EVENT_JUMP_VERTICAL_ENHANCEMENT, landing, LaunchTime, LaunchArcHeight, {}, {}, false, true);
        TC_LOG_INFO("scripts.waking_shores", "Vertical Enhancement Apparatus: {} launched to the pillar top ({:.1f}, {:.1f}, {:.1f})",
            player->GetName(), landing.GetPositionX(), landing.GetPositionY(), landing.GetPositionZ());
    }
};

// 372815 - Catalog (Wulferd's Award-Winning Camera)
// Photographing the Slumbering Proto-Dragon 193868 wakes it and it knocks the photographer off the pillar with
// Knockback Big [DNT] 372792's speeds, from the dragon (its SmartAI gives the photograph credit). The knockback is
// applied here, not cast: Knockback Big cast by the dragon or by the photographer hits no one (its area search drops
// the target; the cause is not traced). The knockback on the photograph is inferred from the quest text and the guide.
class spell_wulferd_camera_catalog : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        Unit* dragon = GetHitUnit();
        Player* photographer = GetCaster()->ToPlayer();
        if (!dragon || !photographer || dragon->GetEntry() != NPC_SLUMBERING_PROTO_DRAGON)
            return;

        photographer->KnockbackFrom(dragon->GetPosition(), KnockbackSpeedXY, KnockbackSpeedZ, float(M_PI), nullptr, SPELL_KNOCKBACK_BIG);
        TC_LOG_INFO("scripts.waking_shores", "Slumbering Proto-Dragon: {} photographed it and is knocked off the pillar", photographer->GetName());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_wulferd_camera_catalog::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

enum EggCitedForTheFuture
{
    SPELL_PULLING_WEEDS                 = 375390, // client data: Overgrown Weeds 377231's player-cast goober spell
    SPELL_KILL_CREDIT_WEEDS_01          = 374683, // client data: KILL_CREDIT 190801 + KILL_CREDIT 191277 (Weeds In General)
    SPELL_PULLING_WEEDS_TETHER          = 375392, // client data: Pulling Weeds [DNT], a channelled dummy aura
};

// The distance from the point the pull started at which the weeds come out of the ground. The client data names no
// distance (its periodic dummy ticks every 200 ms with no radius); Zygor's tip is "run away from them to pull them out".
constexpr float WeedsPullDistance = 8.0f;

// 375390 - Pulling Weeds (Overgrown Weeds 377231)
// The user channels the weeds (a 50% slow, a periodic dummy every 200 ms) and pulls them out by walking away: the first tick
// at WeedsPullDistance or more from where the aura started casts the Weeds 01 kill credit 374683 and ends the pull.
// The aura's interrupt flags do not include moving, so the walk keeps it; it expires after 20 s without a credit.
class spell_waking_shores_pulling_weeds : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_KILL_CREDIT_WEEDS_01 });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        _pullStart = GetTarget()->GetPosition();
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        if (target->GetExactDist2d(_pullStart) < WeedsPullDistance)
            return;

        target->CastSpell(target, SPELL_KILL_CREDIT_WEEDS_01, true);
        TC_LOG_INFO("scripts.waking_shores", "Overgrown Weeds: {} pulled the weeds out {:.1f} yd from the pull start",
            target->GetName(), target->GetExactDist2d(_pullStart));
        Remove();
        // The pull ends the channel and its tether (375392, force-cast by the channel's effect 3), which otherwise
        // run their full 20 s.
        target->RemoveAurasDueToSpell(SPELL_PULLING_WEEDS_TETHER);
        target->InterruptSpell(CURRENT_CHANNELED_SPELL, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_waking_shores_pulling_weeds::HandleApply, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_waking_shores_pulling_weeds::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }

    Position _pullStart;
};

void AddSC_zone_the_waking_shores()
{
    RegisterAreaTriggerAI(at_waking_shores_vertical_enhancement_apparatus);
    RegisterSpellScript(spell_wulferd_camera_catalog);
    RegisterSpellScript(spell_waking_shores_pulling_weeds);
}
