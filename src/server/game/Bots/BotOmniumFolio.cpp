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

#include "BotOmniumFolio.h"
#include "BotConfig.h"
#include "BotEventLog.h"
#include "DB2Stores.h"
#include "Player.h"
#include "StringFormat.h"
#include "Timer.h"
#include <algorithm>
#include <mutex>
#include <unordered_map>
#include <unordered_set>

namespace
{
    enum Rune : uint32
    {
        UNLEASHED_FIRE     = 1279599,
        VOID_TOUCHED_ORBS  = 1279596,
        SELF_MENDING       = 1279603,
        VOID_TAINTED_SHELL = 1279604,
        LYNXLIKE_REFLEXES  = 1279605,
        LINGERING          = 1287555,
        CRITICAL_POWER     = 1279609,
        BURNING_HASTE      = 1279610,
        MASTERFUL_CUNNING  = 1279612,
        VERSATILE_WARRIOR  = 1279613,
        OVERLOAD           = 1279614,
        RESIDUAL_ENERGY    = 1279615,
        ECHOES             = 1279616,
        EMPOWERMENT        = 1324888,
        CRITICAL_MASS      = 1324904,
    };

    // The Folio opens at the level cap of the expansion.
    constexpr uint8 FOLIO_MIN_LEVEL = 90;
    constexpr uint32 CHECK_INTERVAL_MS = 10000;

    struct SpecBuild
    {
        uint32 Core = 0;
        uint32 Stat = 0;
        uint32 Tier2 = 0;
        uint32 Capstone = 0;
    };

    // The Core Rune, stat rune, tier 2 rune and capstone the specs of the Nek'zali raid finder reference kill use
    // (a 0 takes the default). Specs not listed take the default build.
    std::unordered_map<uint32, SpecBuild> const ObservedBuilds =
    {
        { 104,  { UNLEASHED_FIRE, BURNING_HASTE } },            // Druid Guardian
        { 102,  { UNLEASHED_FIRE, BURNING_HASTE } },            // Druid Balance
        { 105,  { UNLEASHED_FIRE, CRITICAL_POWER } },           // Druid Restoration
        { 270,  { UNLEASHED_FIRE, BURNING_HASTE } },            // Monk Mistweaver
        { 256,  { UNLEASHED_FIRE, BURNING_HASTE } },            // Priest Discipline
        { 65,   { UNLEASHED_FIRE, 0 } },                        // Paladin Holy
        { 70,   { UNLEASHED_FIRE, 0 } },                        // Paladin Retribution
        { 62,   { UNLEASHED_FIRE, CRITICAL_POWER } },           // Mage Arcane
        { 253,  { UNLEASHED_FIRE, CRITICAL_POWER } },           // Hunter Beast Mastery
        { 1467, { UNLEASHED_FIRE, BURNING_HASTE, 0, ECHOES } }, // Evoker Devastation
        { 73,   { VOID_TOUCHED_ORBS, 0 } },                     // Warrior Protection
        { 71,   { VOID_TOUCHED_ORBS, 0 } },                     // Warrior Arms
        { 72,   { UNLEASHED_FIRE, 0 } },                        // Warrior Fury
    };

    // Specs whose damage is mostly their pet's: Void-Touched Orbs by default.
    std::unordered_set<uint32> const PetSpecs = { 252 /*Unholy*/, 253 /*Beast Mastery*/ };

    std::mutex Lock;
    std::unordered_set<uint64> StageOwned;               // bot guid counter
    std::unordered_map<uint64, uint32> NextCheck;        // bot guid counter -> getMSTime
}

std::vector<uint32> const& BotOmniumFolio::AllRunes()
{
    static std::vector<uint32> const runes =
    {
        UNLEASHED_FIRE, VOID_TOUCHED_ORBS,
        SELF_MENDING, VOID_TAINTED_SHELL, LYNXLIKE_REFLEXES,
        LINGERING,
        CRITICAL_POWER, BURNING_HASTE, MASTERFUL_CUNNING, VERSATILE_WARRIOR,
        OVERLOAD, RESIDUAL_ENERGY, ECHOES,
        EMPOWERMENT, CRITICAL_MASS,
    };
    return runes;
}

uint32 BotOmniumFolio::TierOf(uint32 spellId)
{
    switch (spellId)
    {
        case UNLEASHED_FIRE: case VOID_TOUCHED_ORBS: return 1;
        case SELF_MENDING: case VOID_TAINTED_SHELL: case LYNXLIKE_REFLEXES: return 2;
        case LINGERING: return 3;
        case CRITICAL_POWER: case BURNING_HASTE: case MASTERFUL_CUNNING: case VERSATILE_WARRIOR: return 4;
        case OVERLOAD: case RESIDUAL_ENERGY: case ECHOES: return 5;
        case EMPOWERMENT: return 6;
        case CRITICAL_MASS: return 7;
        default: return 0;
    }
}

std::vector<uint32> BotOmniumFolio::DefaultBuild(uint32 specId)
{
    SpecBuild build;
    if (auto itr = ObservedBuilds.find(specId); itr != ObservedBuilds.end())
        build = itr->second;

    if (!build.Core)
    {
        ChrSpecializationEntry const* spec = sChrSpecializationStore.LookupEntry(specId);
        bool const healer = spec && spec->Role == 1;
        build.Core = (healer || PetSpecs.contains(specId)) ? VOID_TOUCHED_ORBS : UNLEASHED_FIRE;
    }
    if (!build.Stat)
        build.Stat = BURNING_HASTE;
    if (!build.Tier2)
        build.Tier2 = VOID_TAINTED_SHELL;
    if (!build.Capstone)
        build.Capstone = OVERLOAD;

    return { build.Core, build.Tier2, LINGERING, build.Stat, build.Capstone, EMPOWERMENT, CRITICAL_MASS };
}

std::string BotOmniumFolio::ApplyBuild(Player* bot, std::vector<uint32> const& runes, bool owned)
{
    if (owned)
    {
        std::lock_guard<std::mutex> guard(Lock);
        StageOwned.insert(bot->GetGUID().GetCounter());
    }

    uint32 removed = 0, learned = 0;
    std::string failures;
    for (uint32 rune : AllRunes())
        if (bot->HasSpell(rune) && std::ranges::find(runes, rune) == runes.end())
        {
            bot->RemoveSpell(rune, false, false);
            ++removed;
        }
    for (uint32 rune : runes)
    {
        if (bot->HasSpell(rune))
            continue;
        bot->LearnSpell(rune, false, 0, true);
        if (bot->HasSpell(rune))
            ++learned;
        else
            failures += Trinity::StringFormat(" {}", rune);
    }

    std::string list;
    for (uint32 rune : runes)
        list += Trinity::StringFormat("{}{}", list.empty() ? "" : ",", rune);
    BotEvent("Spec", "folio", "runes").Bot(bot).Str("runes", list).UInt("learned", learned).UInt("removed", removed)
        .Bool("stage", owned).Emit();

    return Trinity::StringFormat("{} runes ({} learned, {} removed){}", runes.size(), learned, removed,
        failures.empty() ? "" : "; not learned:" + failures);
}

void BotOmniumFolio::Ensure(Player* bot)
{
    if (!bot || !bot->IsInWorld() || bot->GetLevel() < FOLIO_MIN_LEVEL || bot->IsInCombat())
        return;

    uint64 const key = bot->GetGUID().GetCounter();
    uint32 const now = getMSTime();
    {
        std::lock_guard<std::mutex> guard(Lock);
        if (StageOwned.contains(key))
            return;
        uint32& next = NextCheck[key];
        if (next && now < next)
            return;
        next = now + CHECK_INTERVAL_MS;
    }

    if (!sBotConfig->OmniumFolio.DefaultBuild)
        return;

    uint32 const specId = uint32(bot->GetPrimarySpecialization());
    if (!specId)
        return;

    std::vector<uint32> const build = DefaultBuild(specId);
    bool matches = true;
    for (uint32 rune : AllRunes())
        if (bot->HasSpell(rune) != (std::ranges::find(build, rune) != build.end()))
            matches = false;
    if (!matches)
        ApplyBuild(bot, build, false);
}
