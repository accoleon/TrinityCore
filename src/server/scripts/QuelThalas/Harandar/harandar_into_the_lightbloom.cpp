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
#include "CreatureData.h"
#include "MotionMaster.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "WorldSession.h"
#include <algorithm>
#include <array>
#include <limits>

namespace Scripts::QuelThalas::Harandar::IntoTheLightbloom
{
namespace Quests
{
    static constexpr uint32 IntoTheLightbloom = 86867;
}

namespace Spells
{
    static constexpr uint32 SummonHaranirMount = 1227957;
    static constexpr uint32 BombingRunUI       = 1227966;
}

namespace Creatures
{
    static constexpr uint32 KillCreditLesser  = 240959;
    static constexpr uint32 KillCreditGreater = 240957;
    static constexpr uint32 LightbloomShield  = 241824;
    static constexpr uint32 HaranirPetalwing  = 241806;
}

static constexpr uint32 MapHarandar = 2694;
static constexpr uint32 PointEndOfLap = 1;
static constexpr float FlightSpeed = 21.0f;

// Beside Orweyna at the edge of the Blinding Bloom, where the Petalwing waits
static constexpr Position SetDownUnfinished = { -1306.3f, 1064.2f, 1154.6f, 2.23f };
// Beside Orweyna inside the Blinding Bloom, where the quest is turned in
static constexpr Position SetDownFinished = { -1374.4f, 1264.2f, 1118.9f, 1.33f };

// One lap over the Blinding Bloom, one point for each second of the flight
static constexpr std::array<Position, 61> FlightPath =
{{
    { -1317.9f, 1079.3f, 1168.0f },
    { -1332.6f, 1096.8f, 1172.0f },
    { -1346.7f, 1114.9f, 1172.1f },
    { -1357.3f, 1127.1f, 1167.1f },
    { -1372.4f, 1128.6f, 1162.0f },
    { -1388.1f, 1127.1f, 1158.0f },
    { -1409.8f, 1124.8f, 1154.7f },
    { -1428.0f, 1121.0f, 1150.5f },
    { -1453.2f, 1118.7f, 1145.2f },
    { -1470.9f, 1115.7f, 1140.8f },
    { -1491.6f, 1111.9f, 1137.0f },
    { -1513.3f, 1106.6f, 1133.8f },
    { -1529.9f, 1101.3f, 1132.3f },
    { -1549.1f, 1093.7f, 1132.4f },
    { -1569.3f, 1087.7f, 1132.0f },
    { -1591.0f, 1084.6f, 1131.4f },
    { -1608.2f, 1086.2f, 1130.7f },
    { -1629.9f, 1088.4f, 1129.4f },
    { -1651.6f, 1095.3f, 1128.6f },
    { -1672.3f, 1102.8f, 1128.6f },
    { -1693.0f, 1110.4f, 1128.8f },
    { -1712.2f, 1118.0f, 1129.0f },
    { -1735.4f, 1127.8f, 1129.9f },
    { -1756.6f, 1136.1f, 1130.0f },
    { -1776.3f, 1144.5f, 1133.1f },
    { -1789.9f, 1155.1f, 1141.3f },
    { -1802.0f, 1165.7f, 1149.6f },
    { -1808.1f, 1185.4f, 1158.6f },
    { -1807.6f, 1202.0f, 1168.3f },
    { -1806.0f, 1224.0f, 1175.2f },
    { -1800.5f, 1245.2f, 1177.2f },
    { -1792.4f, 1262.6f, 1179.4f },
    { -1781.3f, 1273.2f, 1180.8f },
    { -1763.6f, 1272.5f, 1181.7f },
    { -1740.9f, 1267.9f, 1182.4f },
    { -1719.7f, 1261.1f, 1183.1f },
    { -1698.5f, 1258.1f, 1183.4f },
    { -1678.3f, 1260.3f, 1183.8f },
    { -1658.1f, 1264.9f, 1181.3f },
    { -1640.0f, 1273.2f, 1177.1f },
    { -1620.3f, 1280.8f, 1173.4f },
    { -1601.1f, 1287.6f, 1169.8f },
    { -1581.9f, 1292.9f, 1166.4f },
    { -1562.2f, 1301.2f, 1165.4f },
    { -1542.5f, 1308.0f, 1164.0f },
    { -1523.9f, 1315.6f, 1163.0f },
    { -1505.2f, 1324.0f, 1155.0f },
    { -1486.0f, 1332.3f, 1143.9f },
    { -1468.3f, 1338.3f, 1139.7f },
    { -1456.8f, 1318.4f, 1141.0f },
    { -1445.2f, 1298.5f, 1143.0f },
    { -1433.6f, 1278.6f, 1145.2f },
    { -1422.1f, 1258.7f, 1146.8f },
    { -1410.5f, 1238.7f, 1148.4f },
    { -1398.9f, 1218.8f, 1151.0f },
    { -1387.3f, 1198.9f, 1154.3f },
    { -1375.8f, 1179.0f, 1158.6f },
    { -1364.2f, 1159.0f, 1165.3f },
    { -1352.6f, 1139.1f, 1171.5f },
    { -1341.1f, 1119.2f, 1176.7f },
    { -1329.5f, 1099.3f, 1180.7f }
}};

// The end of the ride, however it ended: the player stands beside Orweyna.
void SetDown(Player* player)
{
    player->RemoveAurasDueToSpell(Spells::BombingRunUI);
    player->RemoveAurasDueToSpell(Spells::SummonHaranirMount);

    if (!player->IsAlive() || player->GetMapId() != MapHarandar || player->GetVehicle() || player->IsBeingTeleported())
        return;

    bool const finished = player->GetQuestStatus(Quests::IntoTheLightbloom) == QUEST_STATUS_COMPLETE;
    player->NearTeleportTo(finished ? SetDownFinished : SetDownUnfinished);
}

// 241806 - Haranir Petalwing (vehicle)
struct npc_harandar_haranir_petalwing : public ScriptedAI
{
    using ScriptedAI::ScriptedAI;

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetImmuneToNPC(true); // immune to players too, it would refuse its rider's seat spell
        me->SetCanFly(true);
        me->SetDisableGravity(true);

        // Nobody came aboard
        _scheduler.Schedule(10s, [this](TaskContext const& /*task*/)
        {
            if (_rider.IsEmpty())
                me->DespawnOrUnsummon();
        });
    }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        Player* player = passenger->ToPlayer();
        if (!player)
            return;

        if (!apply)
        {
            // The player has left the seat only after this call.
            player->m_Events.AddEventAtOffset([player] { SetDown(player); }, 1ms);
            me->DespawnOrUnsummon(1s);
            return;
        }

        _rider = player->GetGUID();
        me->CastSpell(player, Spells::BombingRunUI, true);

        _scheduler.Schedule(1s, [this](TaskContext const& /*task*/)
        {
            FlyLap();
        });
        _scheduler.Schedule(1s, [this](TaskContext task)
        {
            Player* rider = ObjectAccessor::GetPlayer(*me, _rider);
            if (rider && rider->GetQuestStatus(Quests::IntoTheLightbloom) != QUEST_STATUS_INCOMPLETE)
                rider->ExitVehicle();
            else
                task.Repeat(500ms);
        });
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != EFFECT_MOTION_TYPE || id != PointEndOfLap)
            return;

        _scheduler.Schedule(1ms, [this](TaskContext const& /*task*/)
        {
            FlyLap();
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    void FlyLap()
    {
        me->GetMotionMaster()->LaunchMoveSpline([](Movement::MoveSplineInit& init)
        {
            Movement::PointsArray path;
            path.reserve(FlightPath.size() + 1);
            path.emplace_back(0.0f, 0.0f, 0.0f); // replaced by the current position
            for (Position const& point : FlightPath)
                path.emplace_back(point.GetPositionX(), point.GetPositionY(), point.GetPositionZ());

            init.MovebyPath(path);
            init.SetFly();
            init.SetSmooth();
            init.SetVelocity(FlightSpeed);
        }, PointEndOfLap, MOTION_PRIORITY_NORMAL, EFFECT_MOTION_TYPE);
    }

    TaskScheduler _scheduler;
    ObjectGuid _rider;
};

// 1227964 - Return Home
class spell_harandar_return_home : public SpellScript
{
    void HandleCast()
    {
        if (Player* player = GetCaster()->ToPlayer())
            if (Creature const* mount = player->GetVehicleCreatureBase(); mount && mount->GetEntry() == Creatures::HaranirPetalwing)
                player->ExitVehicle();
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_harandar_return_home::HandleCast);
    }
};

// 1227965 - Alndust Toss
// One throw destroys a shield or a creature of the Lightbloom's forces.
class spell_harandar_alndust_toss : public SpellScript
{
    void HandleHit()
    {
        Creature* target = GetHitCreature();
        if (!target)
            return;

        uint32 const credit = target->GetCreatureTemplate()->KillCredit[0];
        if (target->GetEntry() != Creatures::LightbloomShield && credit != Creatures::KillCreditLesser && credit != Creatures::KillCreditGreater)
            return;

        // Above the target's health, so that its armor does not save it
        int32 const lethal = int32(std::min<uint64>(target->GetMaxHealth() * 7, std::numeric_limits<int32>::max()));
        SetHitDamage(std::max(GetHitDamage(), lethal));
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_harandar_alndust_toss::HandleHit);
    }
};

// A player who logs out in the air is saved on the ground.
class player_harandar_petalwing_logout : public PlayerScript
{
public:
    player_harandar_petalwing_logout() : PlayerScript("player_harandar_petalwing_logout") { }

    void OnSave(Player* player) override
    {
        if (!player->GetSession()->PlayerLogout() || !player->HasAura(Spells::SummonHaranirMount))
            return;

        player->ExitVehicle();
        SetDown(player);
    }
};
}

void AddSC_harandar_into_the_lightbloom()
{
    using namespace Scripts::QuelThalas::Harandar::IntoTheLightbloom;

    RegisterCreatureAI(npc_harandar_haranir_petalwing);
    RegisterSpellScript(spell_harandar_return_home);
    RegisterSpellScript(spell_harandar_alndust_toss);
    new player_harandar_petalwing_logout();
}
