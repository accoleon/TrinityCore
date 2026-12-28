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

#include "BotGroundCross.h"
#include "BotHazardMgr.h"
#include "BotRotationMgrInternal.h"
#include "BotSoakOrders.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "AreaTrigger.h"
#include <algorithm>
#include <unordered_map>

float BotGroundCross::LossPct(Player* bot, float x, float y, WorldObject const* except)
{
    float const mx = bot->GetPositionX(), my = bot->GetPositionY();
    struct Pool
    {
        std::vector<BotGroundWalk::Disk> Disks;
        AreaTrigger const* Ground = nullptr;
    };
    // The areas of one spell that overlap put one aura on who stands in them.
    std::unordered_map<uint32, Pool> pools;
    for (BotHazard::Hazard const& hazard : BotHazard::CollectShared(bot, BotHazard::SEARCH_RANGE))
    {
        if (!hazard.Source || hazard.Source == except || !BotHazard::IsLastingGround(hazard)
            || BotSoakOrders::IsWholePartyCircle(bot, hazard.SpellId) || BotSoakOrders::IsWholePartyCircle(bot, hazard.TriggerSpellId))
            continue;
        BotHazard::EscapeShape const shape = BotHazard::ShapeOf(bot, hazard);
        BotGroundWalk::Disk const disk{ shape.X, shape.Y, shape.Radius };
        if (BotGroundWalk::InsideYards(mx, my, x, y, { disk }) <= 0.0f)
            continue;
        AreaTrigger const* const ground = hazard.Source->ToAreaTrigger();
        if (!ground || !BotHazard::IsStandingPool(hazard))
            return DEADLY_PCT;
        Pool& pool = pools[hazard.SpellId];
        pool.Disks.push_back(disk);
        pool.Ground = ground;
    }

    float const msPerYd = 1000.0f / std::max(bot->GetSpeed(MOVE_RUN), 1.0f);
    float lossPct = 0.0f;
    for (auto const& [spellId, pool] : pools)
    {
        BotHazard::GroundTicks const known = BotHazard::TicksOf(bot, pool.Ground, spellId);
        if (!known.PeriodMs)
            return DEADLY_PCT;

        uint32 ticks = 0;
        for (auto const& [fromYd, toYd] : BotGroundWalk::InsideStretches(mx, my, x, y, pool.Disks))
            ticks += Ticks(uint32(toYd * msPerYd), FirstTickMs(known, uint32(fromYd * msPerYd)), known.PeriodMs);
        if (!ticks)
            continue;
        Unit* const caster = ObjectAccessor::GetUnit(*bot, pool.Ground->GetCasterGuid());
        if (!caster)
            return DEADLY_PCT;
        uint32 unused = 0;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(known.SpellId, bot->GetMap()->GetDifficultyID());
        lossPct += float(ticks) * BotRotationDetail::AuraTickDamage(caster, info, bot, unused) * 100.0f / float(std::max<uint64>(bot->GetMaxHealth(), 1));
    }
    return lossPct;
}

float BotGroundCross::TickPctAt(Player* bot, float x, float y)
{
    float tickPct = 0.0f;
    std::vector<uint32> counted;    // the areas of one spell put one aura on who stands in them
    for (BotHazard::Hazard const& hazard : BotHazard::CollectShared(bot, BotHazard::SEARCH_RANGE))
    {
        AreaTrigger const* const ground = hazard.Source ? hazard.Source->ToAreaTrigger() : nullptr;
        if (!ground || !BotHazard::IsLastingGround(hazard) || !BotHazard::IsStandingPool(hazard)
            || std::find(counted.begin(), counted.end(), hazard.SpellId) != counted.end()
            || BotSoakOrders::IsWholePartyCircle(bot, hazard.SpellId) || BotSoakOrders::IsWholePartyCircle(bot, hazard.TriggerSpellId))
            continue;
        BotHazard::EscapeShape const shape = BotHazard::ShapeOf(bot, hazard);
        if (std::hypot(x - shape.X, y - shape.Y) > shape.Radius)
            continue;
        BotHazard::GroundTicks const known = BotHazard::TicksOf(bot, ground, hazard.SpellId);
        Unit* const caster = known.PeriodMs ? ObjectAccessor::GetUnit(*bot, ground->GetCasterGuid()) : nullptr;
        if (!caster)
            continue;
        counted.push_back(hazard.SpellId);
        uint32 unused = 0;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(known.SpellId, bot->GetMap()->GetDifficultyID());
        tickPct += BotRotationDetail::AuraTickDamage(caster, info, bot, unused) * 100.0f / float(std::max<uint64>(bot->GetMaxHealth(), 1));
    }
    return tickPct;
}

std::optional<std::pair<float, float>> BotGroundCross::AlongRing(float centreX, float centreY, float ringYd, float fromX, float fromY, float bearing,
    std::vector<BotGroundWalk::Disk> const& disks)
{
    constexpr float StepYd = 1.0f;
    constexpr float FullTurn = 2.0f * float(M_PI);
    if (ringYd <= 0.0f)
        return {};
    float const own = std::atan2(fromY - centreY, fromX - centreX);
    float left = std::fmod(bearing - own, FullTurn);
    if (left < 0.0f)
        left += FullTurn;
    // The turn to the left, then the one to the right, or the other way about.
    float const turns[2] = { left <= float(M_PI) ? left : left - FullTurn, left <= float(M_PI) ? left - FullTurn : left };
    for (float const turn : turns)
    {
        int32 const steps = std::max(1, int32(std::ceil(std::fabs(turn) * ringYd / StepYd)));
        float px = fromX, py = fromY;
        std::pair<float, float> leg{ fromX, fromY };
        bool clear = true;
        for (int32 step = 0; step <= steps && clear; ++step)
        {
            float const angle = own + turn * float(step) / float(steps);
            float const x = centreX + std::cos(angle) * ringYd, y = centreY + std::sin(angle) * ringYd;
            clear = BotGroundWalk::InsideYards(px, py, x, y, disks) <= 0.0f;
            if (clear && BotGroundWalk::InsideYards(fromX, fromY, x, y, disks) <= 0.0f)
                leg = { x, y };
            px = x;
            py = y;
        }
        if (clear && std::hypot(leg.first - fromX, leg.second - fromY) >= BotGroundWalk::LEG_LEAST_YD)
            return leg;
    }
    return {};
}
