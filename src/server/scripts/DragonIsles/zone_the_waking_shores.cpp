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
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "ScriptMgr.h"

enum ProfessionalProtography
{
    QUEST_PROFESSIONAL_PROTOGRAPHY      = 66527,
    NPC_KILL_CREDIT_USED_TRAMPOLINE     = 193865,
    NPC_KILL_CREDIT_CAMERA_BIG_DRAGON   = 193863,
    SPELL_CATALOG                       = 372815,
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

// Slumbering Proto-Dragon 193868 on the pillar top. It sleeps (passive) until photographed: Catalog on it credits
// 193863 "[DNT] Kill Credit: Camera Credit Big Dragon" to the photographer and knocks the photographer off the pillar
// with Knockback Big's speeds (18 horizontal, 10 vertical) from the dragon. The knockback is applied directly: cast by
// the dragon, Knockback Big's area search (SRC_CASTER, 20 yd) hits no player; the inferred cause is line of sight from
// the dragon's position, which sits in the pillar's rock. The credit and the knockback on the photograph are inferred
// from the quest text and the guide.
struct npc_slumbering_proto_dragon : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id != SPELL_CATALOG)
            return;

        Player* player = caster ? caster->ToPlayer() : nullptr;
        if (!player || player->GetQuestStatus(QUEST_PROFESSIONAL_PROTOGRAPHY) != QUEST_STATUS_INCOMPLETE)
            return;

        player->KilledMonsterCredit(NPC_KILL_CREDIT_CAMERA_BIG_DRAGON);

        player->KnockbackFrom(me->GetPosition(), KnockbackSpeedXY, KnockbackSpeedZ, float(M_PI), nullptr, SPELL_KNOCKBACK_BIG);
        TC_LOG_INFO("scripts.waking_shores", "Slumbering Proto-Dragon: {} photographed it, knocked off the pillar (speedXY {:.1f}, speedZ {:.1f})",
            player->GetName(), KnockbackSpeedXY, KnockbackSpeedZ);
    }
};

void AddSC_zone_the_waking_shores()
{
    RegisterAreaTriggerAI(at_waking_shores_vertical_enhancement_apparatus);
    RegisterCreatureAI(npc_slumbering_proto_dragon);
}
