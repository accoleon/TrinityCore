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

#include "BotEncounter.h"
#include "BotHazardMgr.h"
#include "BotHealPredict.h"
#include "GameTime.h"
#include "Creature.h"
#include "Map.h"
#include "MoveSpline.h"
#include "Group.h"
#include "Player.h"
#include "SpellAuras.h"
#include <algorithm>
#include <cmath>
#include <mutex>
#include <unordered_map>

namespace BotEncounter
{
namespace
{
    // How far from the bot an engaged boss is searched for.
    constexpr float BossSearchYards = 150.0f;

    std::vector<Policy> const& Policies()
    {
        static std::vector<Policy> const policies =
        {
            // Nek'zali the Soulcoiler (The Venomous Abyss): the Echoes of Jawae (Tether of Awakening shields her
            // until both die) before the Restless Amani walking to the Soulcoil Well; the Echo's Hungering Pyre is
            // split between the players within 10 yd (ten soak it); Hollowing Strikes stacks on her tank (the other tank takes her
            // at six, once Possession Barrage has resolved). The spell casters break the walking Restless Amani's barriers
            // (while she is tethered only the casters each barrier needs; the others stay on the Echo); the melee and the
            // hunters take the health of the Amani walking near them (the barrier absorbs magic only). The Soulcoil Well
            // (areatrigger 41698, an 8 yd sphere) hurts at her home: she is tanked 10 yd from its centre on the entrance
            // side (west), the ranged stand 28 yd and the healers 23 yd from it on her side. An Essence Rend bearer drops
            // its Latent Cultist 30 yd or more from the well on the raid's side, in a healer's reach, and is dispelled there
            // clear of the other members, or wherever it stands once 8 s of the aura are left; the Latent
            // Cultist bursts (1292899) at the spot 5.1 s after Essence Rend ends. The target of Possession Barrage walks
            // 30 yd from the raid for the cast; the other tank taunts her when the cast lands, so she stays at her stand. The
            // healers' raid cooldowns answer Soulcoil Ignition, Ritual of Awakening and Invoke 28 to 40 s after each.
            {
                3004, 3470, { 259927 },
                { 263050, 261509 },
                1289696,
                { { 263050, 1289855, 10.0f, 10 } },
                { 1284109, 6, { 1284103 } },
                { },
                { 261509 },
                8.0f,
                { 10.0f, float(M_PI), 28.0f, 23.0f, 1.22f, 0.87f },
                { 1287434, 30.0f, 30.0f, 8.0f, 1292899, 5100, 8000 },
                { { 259927, 1284103, 30.0f } },
                { { 1285681, 28000, 40000 }, { 1295124, 28000, 40000 }, { 1299673, 28000, 40000 } }
            },
            // The Twin Fangs (The Venomous Abyss): Vexhul and Ithraz. The three Spawn of Vexhul that Venomous Emergence
            // calls spit Corrosive Spit lines at players until they die. Ithraz's Stone Breaker slams its tank three
            // times a set, each slam a 90 s stack of its vulnerability (1289092, +33% Stone Breaker damage taken): the
            // other tank takes Ithraz after one set's three slams.
            {
                3004, 3421, { 257361, 257368 },
                { 264023 },
                0,
                { },
                { 1289092, 3 }
            },
            // The Coiled Altar (The Venomous Abyss): Zul'jan and Hex Lord Malacrass. During Soulbinding the fragments of
            // Malacrass creep back to Zul'jan and heal him when they reach him; a player stepping on one erases it.
            {
                3004, 3429, { 257911, 259854 },
                { },
                0,
                { },
                { },
                { 261763 }
            },
            // Ula'tek (The Venomous Abyss): Ula'tek and Gore Rattle. Each Spectral Coil crashes down 6 s after it rises
            // and its damage to the raid falls with every player within 10 yd of it: half the raid stands under each.
            {
                3004, 3492, { 268956, 259555 },
                { },
                0,
                { { 267679, 1299010, 10.0f, 11, true } },
                { },
                { }
            },
        };
        return policies;
    }
}

std::vector<Creature*> EngagedBosses(Player const* bot, Policy const& policy)
{
    std::vector<Creature*> bosses;
    if (!bot || !bot->IsInWorld() || policy.MapId != bot->GetMapId())
        return bosses;
    for (uint32 entry : policy.BossEntries)
        if (Creature* const boss = bot->FindNearestCreature(entry, BossSearchYards, true))
            if (boss->IsInCombat())
                bosses.push_back(boss);
    return bosses;
}

Policy const* ActivePolicy(Player const* bot, Creature** bossOut)
{
    if (bossOut)
        *bossOut = nullptr;
    if (!bot || !bot->IsInWorld() || !bot->GetMap()->IsDungeon())
        return nullptr;

    for (Policy const& policy : Policies())
    {
        std::vector<Creature*> const bosses = EngagedBosses(bot, policy);
        if (bosses.empty())
            continue;
        if (bossOut)
            *bossOut = *std::min_element(bosses.begin(), bosses.end(), [bot](Creature const* a, Creature const* b)
            {
                return bot->GetExactDistSq(a) < bot->GetExactDistSq(b);
            });
        return &policy;
    }
    return nullptr;
}

int PriorityRank(uint32 mapId, uint32 entry)
{
    for (Policy const& policy : Policies())
    {
        if (policy.MapId != mapId)
            continue;
        for (std::size_t i = 0; i < policy.PriorityAdds.size(); ++i)
            if (policy.PriorityAdds[i] == entry)
                return int(i);
    }
    return -1;
}

bool IsWalkingSpreadAdd(Unit const* unit)
{
    Creature const* const creature = unit ? unit->ToCreature() : nullptr;
    if (!creature || !creature->IsAlive() || !creature->GetMap() || creature->movespline->Finalized())
        return false;
    for (Policy const& policy : Policies())
        if (policy.MapId == creature->GetMapId()
            && std::find(policy.SpreadAdds.begin(), policy.SpreadAdds.end(), creature->GetEntry()) != policy.SpreadAdds.end())
            return true;
    return false;
}

bool IsPriorityAddInCombat(Unit const* unit)
{
    Creature const* const creature = unit ? unit->ToCreature() : nullptr;
    return creature && creature->IsAlive() && creature->IsInCombat() && creature->GetMap()
        && PriorityRank(creature->GetMapId(), creature->GetEntry()) >= 0;
}

bool ActiveNoGo(Player const* bot, NoGo& noGo)
{
    noGo = NoGo();
    Creature* boss = nullptr;
    Policy const* const policy = ActivePolicy(bot, &boss);
    if (!policy || policy->NoGoRadius <= 0.0f || !boss)
        return false;
    noGo.Rule = policy;
    noGo.Boss = boss;
    noGo.X = boss->GetHomePosition().GetPositionX();
    noGo.Y = boss->GetHomePosition().GetPositionY();
    noGo.Radius = policy->NoGoRadius;
    return true;
}

bool InsideNoGo(NoGo const& noGo, float x, float y, float clearance)
{
    return noGo.Rule && std::hypot(x - noGo.X, y - noGo.Y) < noGo.Radius + clearance;
}

bool NoGoDetour(NoGo const& noGo, float clearance, float fromX, float fromY, float toX, float toY, float& wx, float& wy)
{
    if (!noGo.Rule)
        return false;
    return CircleDetour(noGo.X, noGo.Y, noGo.Radius + clearance, fromX, fromY, toX, toY, wx, wy);
}

bool CircleDetour(float cx, float cy, float radius, float fromX, float fromY, float toX, float toY, float& wx, float& wy)
{
    // A walker already inside leaves by the straight line.
    if (std::hypot(fromX - cx, fromY - cy) < radius)
        return false;
    // The segment's nearest point to the centre.
    float const dx = toX - fromX;
    float const dy = toY - fromY;
    float const lengthSq = dx * dx + dy * dy;
    float t = lengthSq > 0.0f ? ((cx - fromX) * dx + (cy - fromY) * dy) / lengthSq : 0.0f;
    t = std::clamp(t, 0.0f, 1.0f);
    float const nearX = fromX + t * dx;
    float const nearY = fromY + t * dy;
    // A segment that grazes the rim by a hair (a spot picked on the rim) needs no detour.
    constexpr float GrazeYd = 0.25f;
    if (std::hypot(nearX - cx, nearY - cy) >= radius - GrazeYd)
        return false;

    // Round the rim on the shorter side, by the rim points every 30 degrees: the next one ahead of the walker's own
    // bearing (a fixed point, so a walk re-planned every tick keeps its waypoint until it gets there).
    constexpr float RimStep = float(M_PI) / 6.0f;
    float const fromAngle = std::atan2(fromY - cy, fromX - cx);
    float const toAngle = std::atan2(toY - cy, toX - cx);
    float const diff = std::remainder(toAngle - fromAngle, float(2.0 * M_PI));
    float const sign = diff < 0.0f ? -1.0f : 1.0f;
    // The next rim point at least 10 degrees ahead, but never past the destination's own bearing.
    float const ahead = fromAngle + sign * 0.17f;
    float next = sign > 0.0f ? std::ceil(ahead / RimStep) * RimStep : std::floor(ahead / RimStep) * RimStep;
    if (std::fabs(std::remainder(next - fromAngle, float(2.0 * M_PI))) > std::fabs(diff))
        next = toAngle;
    float const ring = radius / std::cos(RimStep / 2.0f) + 1.0f;
    wx = cx + std::cos(next) * ring;
    wy = cy + std::sin(next) * ring;
    return true;
}

bool IsWalkOutCast(Policy const& policy, uint32 creatureEntry, uint32 spellId)
{
    return std::any_of(policy.WalkOuts.begin(), policy.WalkOuts.end(), [creatureEntry, spellId](WalkOutRule const& rule)
    {
        return rule.CasterEntry == creatureEntry && rule.CastSpell == spellId;
    });
}

bool RaidCooldownWindow(Player const* bot)
{
    Policy const* const policy = ActivePolicy(bot);
    if (!policy || policy->RaidCooldowns.empty())
        return false;
    uint32 const now = GameTime::GetGameTimeMS();
    for (Creature const* boss : EngagedBosses(bot, *policy))
        for (RaidCooldownRule const& rule : policy->RaidCooldowns)
            if (uint32 const last = sBotHealPredict->LastCastMs(boss->GetGUID(), rule.CastSpell))
                if (now - last >= rule.FromMs && now - last <= rule.ToMs)
                    return true;
    return false;
}

bool DispelHeld(Unit const* unit, uint32 auraId)
{
    Player const* const bearer = unit ? unit->ToPlayer() : nullptr;
    if (!bearer || !auraId || !bearer->IsInWorld())
        return false;
    bool listed = false;
    for (Policy const& policy : Policies())
        if (policy.Carried.Aura == auraId && policy.MapId == bearer->GetMapId())
            listed = true;
    if (!listed)
        return false;

    NoGo noGo;
    if (!ActiveNoGo(bearer, noGo) || noGo.Rule->Carried.Aura != auraId)
        return false;
    // The wait lasts while the bearer can still walk to its drop: past it the area lands where the bearer stands whether
    // the aura is dispelled or expires, and only its damage is left to stop.
    if (Aura const* const aura = bearer->GetAura(auraId); !aura || aura->GetDuration() <= int32(noGo.Rule->Carried.DispelWaitLeftMs))
        return false;
    if (std::hypot(bearer->GetPositionX() - noGo.X, bearer->GetPositionY() - noGo.Y) < noGo.Rule->Carried.DispelMinYd)
        return true;
    if (Group const* const group = bearer->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
        {
            Player const* const member = reference.GetSource();
            // Another bearer of the aura is no reason to wait: its own area lands beside this one either way.
            if (member && member != bearer && member->IsAlive() && member->IsInMap(bearer) && !member->HasAura(auraId)
                && bearer->GetExactDist2d(member) < noGo.Rule->Carried.DispelClearYd)
                return true;
        }
    return false;
}

namespace
{
    /// Whether `hazard` is one a walk of the encounter goes round: a ground area, not a front arc and not the periodic
    /// aura round one of the encounter's own bosses (every melee spot keeps that).
    bool RoutedHazard(BotHazard::Hazard const& hazard, Policy const* policy)
    {
        if (!hazard.Source || hazard.Frontal)
            return false;
        if (Creature const* const creature = hazard.Source->ToCreature(); creature && !hazard.HasPoint && policy
            && std::find(policy->BossEntries.begin(), policy->BossEntries.end(), creature->GetEntry()) != policy->BossEntries.end())
            return false;
        return true;
    }

    /// The side (+1 counter-clockwise, -1 clockwise) each bot last went round a ground hazard by, and the hazard's centre:
    /// a walk re-planned at every rim point keeps that side while the hazard is the one in its way, so a side whose next
    /// rim point another hazard blocks does not send it back to the point it came from.
    struct HazardSide
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Sign = 0.0f;
        uint32 Ms = 0;
    };
    std::mutex HazardSidesLock;
    std::unordered_map<ObjectGuid, HazardSide> HazardSides;
    constexpr uint32 HazardSideKeepMs = 10000;

    /// A walk of `bot` to (x, y) round the ground hazards of the fight: an end inside one moves to its edge on the bot's
    /// side, and a straight line that crosses one goes round the first it crosses. True when rewritten.
    bool HazardDetour(Player* bot, Policy const* policy, float& x, float& y)
    {
        std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(bot, BotHazard::SEARCH_RANGE);
        if (hazards.empty())
            return false;
        float const fromX = bot->GetPositionX();
        float const fromY = bot->GetPositionY();
        auto grown = [bot](BotHazard::Hazard const& hazard)
        {
            return hazard.Radius + bot->GetCombatReach() + (hazard.HasPoint ? 0.0f : hazard.Source->GetCombatReach()) + 1.0f;
        };
        bool rewritten = false;
        for (BotHazard::Hazard const& hazard : hazards)
        {
            if (!RoutedHazard(hazard, policy))
                continue;
            float cx = 0.0f;
            float cy = 0.0f;
            BotHazard::GetCentre(hazard, cx, cy);
            float const radius = grown(hazard);
            // A bot inside the hazard is the escape's to move.
            if (std::hypot(fromX - cx, fromY - cy) < radius)
                continue;
            if (std::hypot(x - cx, y - cy) < radius)
            {
                float const angle = std::atan2(fromY - cy, fromX - cx);
                x = cx + std::cos(angle) * (radius + 0.5f);
                y = cy + std::sin(angle) * (radius + 0.5f);
                rewritten = true;
            }
        }
        // The first hazard along the line is gone round, by the rim point on either side that the bot walks to without
        // entering any hazard and that is no hazard's inside itself, the shorter way to the end first. The rim points
        // start at least 10 degrees ahead of the walker's own bearing and a yard from it: a walker standing on a rim
        // point (the last leg's end) is sent on to the next one, not to the point under it.
        struct Disk
        {
            float X;
            float Y;
            float R;
        };
        std::vector<Disk> disks;
        for (BotHazard::Hazard const& hazard : hazards)
        {
            if (!RoutedHazard(hazard, policy))
                continue;
            Disk disk{ 0.0f, 0.0f, grown(hazard) };
            BotHazard::GetCentre(hazard, disk.X, disk.Y);
            // A hazard the bot stands in is the escape's.
            if (std::hypot(fromX - disk.X, fromY - disk.Y) >= disk.R)
                disks.push_back(disk);
        }
        auto crosses = [&](float ax, float ay, float bx, float by, Disk const& disk, float* along)
        {
            float const sx = bx - ax;
            float const sy = by - ay;
            float const lsq = sx * sx + sy * sy;
            float t = lsq > 0.0f ? ((disk.X - ax) * sx + (disk.Y - ay) * sy) / lsq : 0.0f;
            t = std::clamp(t, 0.0f, 1.0f);
            if (along)
                *along = t;
            return std::hypot(ax + t * sx - disk.X, ay + t * sy - disk.Y) < disk.R;
        };
        auto clearWalk = [&](float px, float py)
        {
            for (Disk const& disk : disks)
                if (std::hypot(px - disk.X, py - disk.Y) < disk.R || crosses(fromX, fromY, px, py, disk, nullptr))
                    return false;
            return true;
        };
        Disk const* first = nullptr;
        float firstT = 2.0f;
        for (Disk const& disk : disks)
        {
            float t = 0.0f;
            if (crosses(fromX, fromY, x, y, disk, &t) && t < firstT)
            {
                firstT = t;
                first = &disk;
            }
        }
        if (!first)
            return rewritten;
        constexpr float RimStep = float(M_PI) / 6.0f;
        float const ring = first->R / std::cos(RimStep / 2.0f) + 1.0f;
        float const fromAngle = std::atan2(fromY - first->Y, fromX - first->X);
        float bestCost = -1.0f;
        float bestX = 0.0f;
        float bestY = 0.0f;
        float bestSign = 0.0f;
        uint32 const now = GameTime::GetGameTimeMS();
        float keptSign = 0.0f;
        {
            std::lock_guard<std::mutex> lock(HazardSidesLock);
            auto const kept = HazardSides.find(bot->GetGUID());
            if (kept != HazardSides.end() && now - kept->second.Ms <= HazardSideKeepMs
                && std::hypot(kept->second.X - first->X, kept->second.Y - first->Y) < 1.0f)
                keptSign = kept->second.Sign;
        }
        float const firstSign = keptSign != 0.0f ? keptSign : 1.0f;
        for (float const sign : { firstSign, -firstSign })
        {
            // The side kept from the last leg round this hazard goes first, and is taken whenever it has a clear point.
            if (keptSign != 0.0f && sign != keptSign && bestCost >= 0.0f)
                break;
            for (uint32 step = 1; step <= 6; ++step)
            {
                float const ahead = fromAngle + sign * 0.17f;
                float const angle = (sign > 0.0f ? std::ceil(ahead / RimStep) : std::floor(ahead / RimStep)) * RimStep
                    + sign * float(step - 1) * RimStep;
                float const px = first->X + std::cos(angle) * ring;
                float const py = first->Y + std::sin(angle) * ring;
                if (std::hypot(px - fromX, py - fromY) < 1.0f || !clearWalk(px, py))
                    continue;
                float const cost = std::hypot(px - fromX, py - fromY) + std::hypot(x - px, y - py);
                if (bestCost < 0.0f || cost < bestCost)
                {
                    bestCost = cost;
                    bestX = px;
                    bestY = py;
                    bestSign = sign;
                }
                break;
            }
        }
        if (bestSign != 0.0f)
        {
            std::lock_guard<std::mutex> lock(HazardSidesLock);
            HazardSides[bot->GetGUID()] = { first->X, first->Y, bestSign, now };
        }
        if (bestCost < 0.0f)
        {
            // No clear rim point: the plain way round the first hazard.
            float px = 0.0f;
            float py = 0.0f;
            if (!CircleDetour(first->X, first->Y, first->R, fromX, fromY, x, y, px, py))
                return rewritten;
            bestX = px;
            bestY = py;
        }
        x = bestX;
        y = bestY;
        return true;
    }
}

bool DetourFor(Player* bot, float& x, float& y, float& z)
{
    NoGo noGo;
    if (!bot || !ActiveNoGo(bot, noGo))
        return false;
    float const clearance = bot->GetCombatReach() + 1.0f;
    float const rim = noGo.Radius + clearance;
    float const botYd = std::hypot(bot->GetPositionX() - noGo.X, bot->GetPositionY() - noGo.Y);
    bool rewritten = false;
    auto settle = [&]()
    {
        z = bot->GetPositionZ();
        bot->UpdateAllowedPositionZ(x, y, z);
    };
    if (botYd < rim)
    {
        // A walk that starts inside the grown disk leaves it by the nearest rim point unless it heads straight out
        // (its line never comes nearer the centre than the bot stands).
        float const dx = x - bot->GetPositionX();
        float const dy = y - bot->GetPositionY();
        float const lengthSq = dx * dx + dy * dy;
        float t = lengthSq > 0.0f ? ((noGo.X - bot->GetPositionX()) * dx + (noGo.Y - bot->GetPositionY()) * dy) / lengthSq : 0.0f;
        t = std::clamp(t, 0.0f, 1.0f);
        float const nearYd = std::hypot(bot->GetPositionX() + t * dx - noGo.X, bot->GetPositionY() + t * dy - noGo.Y);
        if (std::hypot(x - noGo.X, y - noGo.Y) < rim || nearYd < botYd - 0.25f)
        {
            float const angle = botYd > 0.5f ? std::atan2(bot->GetPositionY() - noGo.Y, bot->GetPositionX() - noGo.X)
                : noGo.Rule->Stand.Bearing;
            x = noGo.X + std::cos(angle) * (rim + 0.5f);
            y = noGo.Y + std::sin(angle) * (rim + 0.5f);
            settle();
            return true;
        }
        return false;
    }
    // A walk from outside the disk to a point inside it (a chase after a unit in the well) stops at the rim on that
    // point's bearing.
    if (InsideNoGo(noGo, x, y, clearance))
    {
        float const dx = x - noGo.X;
        float const dy = y - noGo.Y;
        float const angle = std::hypot(dx, dy) > 0.5f ? std::atan2(dy, dx)
            : std::atan2(bot->GetPositionY() - noGo.Y, bot->GetPositionX() - noGo.X);
        x = noGo.X + std::cos(angle) * (rim + 0.5f);
        y = noGo.Y + std::sin(angle) * (rim + 0.5f);
        rewritten = true;
    }
    float wx = 0.0f;
    float wy = 0.0f;
    if (NoGoDetour(noGo, clearance, bot->GetPositionX(), bot->GetPositionY(), x, y, wx, wy))
    {
        x = wx;
        y = wy;
        rewritten = true;
    }
    else if (HazardDetour(bot, noGo.Rule, x, y))
        rewritten = true;
    if (rewritten)
        settle();
    return rewritten;
}

bool MeleeUnreachableInNoGo(Player const* bot, Unit const* target)
{
    if (!bot || !target)
        return false;
    NoGo noGo;
    if (!ActiveNoGo(bot, noGo))
        return false;
    if (Creature const* const creature = target->ToCreature();
        creature && std::find(noGo.Rule->BossEntries.begin(), noGo.Rule->BossEntries.end(), creature->GetEntry()) != noGo.Rule->BossEntries.end())
        return false;
    float const clearance = bot->GetCombatReach() + 1.0f;
    float const targetYd = std::hypot(target->GetPositionX() - noGo.X, target->GetPositionY() - noGo.Y);
    float const rim = noGo.Radius + clearance;
    if (targetYd >= rim)
        return false;
    // From the rim the bot reaches a unit on its own floor within its melee range of the rim.
    float const reach = bot->GetMeleeRange(target) - 0.5f;
    float const floorDz = std::fabs(target->GetPositionZ() - bot->GetPositionZ());
    return rim - targetYd > reach || floorDz > 4.0f;
}

bool IsCarriedAura(uint32 auraId)
{
    for (Policy const& policy : Policies())
        if (policy.Carried.Aura == auraId && policy.Carried.BurstSpell)
            return true;
    return false;
}

void NoteCarriedEnd(Player* bearer, uint32 auraId)
{
    if (!bearer || !bearer->IsAlive() || !bearer->IsInWorld() || !auraId)
        return;
    Creature* boss = nullptr;
    Policy const* const policy = ActivePolicy(bearer, &boss);
    if (!policy || !boss || policy->Carried.Aura != auraId || !policy->Carried.BurstSpell)
        return;
    float const radius = BotHazard::GetAreaSpellRadius(policy->Carried.BurstSpell, boss);
    BotHazard::NotePendingImpact(boss, bearer->GetPositionX(), bearer->GetPositionY(), radius, policy->Carried.BurstSpell,
        policy->Carried.BurstDelayMs + 300);
}
}
