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

#include "MythicPlusMgr.h"
#include "Common.h"
#include "Config.h"
#include "DB2Stores.h"
#include "Item.h"
#include "ItemDefines.h"
#include "Log.h"
#include "StringConvert.h"
#include "Util.h"
#include "World.h"
#include <algorithm>
#include <fmt/ranges.h>

namespace
{
constexpr int32 KEYSTONE_AFFIX_TYRANNICAL = 9;
constexpr int32 KEYSTONE_AFFIX_FORTIFIED  = 10;

template <typename T>
std::vector<T> ParseList(std::string const& text)
{
    std::vector<T> values;
    for (std::string_view token : Trinity::Tokenize(text, ' ', false))
        if (Optional<T> value = Trinity::StringTo<T>(token))
            values.push_back(*value);
    return values;
}
}

MythicPlusMgr* MythicPlusMgr::instance()
{
    static MythicPlusMgr instance;
    return &instance;
}

void MythicPlusMgr::Initialize()
{
    _seasonMaps.clear();
    _seasonAffixes.clear();
    _rotatingAffixes.clear();
    _alternatingAffixes = { };
    _finalAffix = 0;

    std::vector<uint32> levels = ParseList<uint32>(sConfigMgr->GetStringDefault("MythicPlus.AffixLevels", "4 7 10 12"));
    if (levels.size() == MAX_KEYSTONE_AFFIXES)
        std::copy(levels.begin(), levels.end(), _affixLevels.begin());
    else
        TC_LOG_ERROR("server.loading", "MythicPlus.AffixLevels needs {} keystone levels, using 4 7 10 12", MAX_KEYSTONE_AFFIXES);

    _affixOverride = { };
    std::vector<int32> affixOverride = ParseList<int32>(sConfigMgr->GetStringDefault("MythicPlus.Affixes", ""));
    _hasAffixOverride = false;
    for (std::size_t i = 0; i < affixOverride.size() && i < MAX_KEYSTONE_AFFIXES; ++i)
    {
        if (affixOverride[i] && !sKeystoneAffixStore.LookupEntry(affixOverride[i]))
        {
            TC_LOG_ERROR("server.loading", "MythicPlus.Affixes: {} is not a KeystoneAffix.db2 id, the weekly rotation is used", affixOverride[i]);
            _hasAffixOverride = false;
            break;
        }
        _affixOverride[i] = affixOverride[i];
        _hasAffixOverride = true;
    }

    DisplaySeasonEntry const* displaySeason = sDB2Manager.GetActiveDisplaySeason();
    if (!displaySeason)
    {
        TC_LOG_INFO("server.loading", "Mythic+: no active DisplaySeason, Mythic+ is inactive");
        return;
    }

    for (MythicPlusSeasonTrackedMapEntry const* trackedMap : sMythicPlusSeasonTrackedMapStore)
        if (trackedMap->DisplaySeasonID == displaySeason->ID && sMapChallengeModeStore.LookupEntry(trackedMap->MapChallengeModeID))
            _seasonMaps.push_back(trackedMap->MapChallengeModeID);

    std::vector<MythicPlusSeasonTrackedAffixEntry const*> trackedAffixes;
    for (MythicPlusSeasonTrackedAffixEntry const* trackedAffix : sMythicPlusSeasonTrackedAffixStore)
        if (trackedAffix->DisplaySeasonID == displaySeason->ID && sKeystoneAffixStore.LookupEntry(trackedAffix->KeystoneAffixID))
            trackedAffixes.push_back(trackedAffix);

    std::sort(trackedAffixes.begin(), trackedAffixes.end(), [](MythicPlusSeasonTrackedAffixEntry const* a, MythicPlusSeasonTrackedAffixEntry const* b) { return a->ID < b->ID; });

    int32 highestBonusRating = 0;
    for (MythicPlusSeasonTrackedAffixEntry const* trackedAffix : trackedAffixes)
    {
        _seasonAffixes.push_back(trackedAffix->KeystoneAffixID);
        if (trackedAffix->BonusRating > highestBonusRating)
        {
            highestBonusRating = trackedAffix->BonusRating;
            _finalAffix = trackedAffix->KeystoneAffixID;
        }
    }

    bool hasTyrannical = false, hasFortified = false;
    for (MythicPlusSeasonTrackedAffixEntry const* trackedAffix : trackedAffixes)
    {
        if (trackedAffix->KeystoneAffixID == KEYSTONE_AFFIX_TYRANNICAL)
            hasTyrannical = true;
        else if (trackedAffix->KeystoneAffixID == KEYSTONE_AFFIX_FORTIFIED)
            hasFortified = true;
        else if (trackedAffix->KeystoneAffixID != _finalAffix && trackedAffix->BonusRating > 0)
            _rotatingAffixes.push_back(trackedAffix->KeystoneAffixID);
    }

    if (hasTyrannical && hasFortified)
        _alternatingAffixes = { KEYSTONE_AFFIX_TYRANNICAL, KEYSTONE_AFFIX_FORTIFIED };
    else if (hasTyrannical || hasFortified)
        _alternatingAffixes = { hasTyrannical ? KEYSTONE_AFFIX_TYRANNICAL : KEYSTONE_AFFIX_FORTIFIED, 0 };

    KeystoneAffixes weekly = GetWeeklyAffixes();
    TC_LOG_INFO("server.loading", "Mythic+: DisplaySeason {} has {} pool maps ({}), {} affixes ({}); week {} affixes {} {} {} {}{} at keystone levels {} {} {} {}",
        displaySeason->ID, _seasonMaps.size(), fmt::join(_seasonMaps, " "), _seasonAffixes.size(), fmt::join(_seasonAffixes, " "),
        GetWeekNumber(), weekly[0], weekly[1], weekly[2], weekly[3], _hasAffixOverride ? " (MythicPlus.Affixes override)" : "",
        _affixLevels[0], _affixLevels[1], _affixLevels[2], _affixLevels[3]);
}

bool MythicPlusMgr::IsActive() const
{
    return GetSeason() != nullptr && GetDisplaySeason() != nullptr && !_seasonMaps.empty();
}

MythicPlusSeasonEntry const* MythicPlusMgr::GetSeason() const
{
    return sDB2Manager.GetActiveMythicPlusSeason();
}

DisplaySeasonEntry const* MythicPlusMgr::GetDisplaySeason() const
{
    return sDB2Manager.GetActiveDisplaySeason();
}

int32 MythicPlusMgr::GetSeasonNumber() const
{
    DisplaySeasonEntry const* displaySeason = GetDisplaySeason();
    return displaySeason ? displaySeason->Season : 0;
}

bool MythicPlusMgr::IsSeasonMap(int32 mapChallengeModeId) const
{
    return std::find(_seasonMaps.begin(), _seasonMaps.end(), mapChallengeModeId) != _seasonMaps.end();
}

uint32 MythicPlusMgr::GetWeekNumber() const
{
    // the week that ends at the next weekly reset
    return uint32((sWorld->GetNextWeeklyQuestsResetTime() - 1) / WEEK);
}

KeystoneAffixes MythicPlusMgr::GetWeeklyAffixes() const
{
    if (_hasAffixOverride)
        return _affixOverride;

    uint32 week = GetWeekNumber();
    KeystoneAffixes affixes = { };
    if (!_rotatingAffixes.empty())
        affixes[0] = _rotatingAffixes[week % _rotatingAffixes.size()];

    bool swap = (week % 2) != 0 && _alternatingAffixes[1];
    affixes[1] = _alternatingAffixes[swap ? 1 : 0];
    affixes[2] = _alternatingAffixes[swap ? 0 : 1];
    affixes[3] = _finalAffix;
    return affixes;
}

KeystoneAffixes MythicPlusMgr::GetKeystoneAffixes(uint32 keystoneLevel) const
{
    KeystoneAffixes weekly = GetWeeklyAffixes();
    KeystoneAffixes affixes = { };
    std::size_t count = 0;
    // the final affix (slot 4) replaces the rotating affix (slot 1) on a keystone that reaches its level
    bool finalAffixActive = weekly[3] && keystoneLevel >= _affixLevels[3];
    for (std::size_t i = 0; i < MAX_KEYSTONE_AFFIXES; ++i)
    {
        if (i == 0 && finalAffixActive)
            continue;
        if (weekly[i] && keystoneLevel >= _affixLevels[i])
            affixes[count++] = weekly[i];
    }
    return affixes;
}

void MythicPlusMgr::SetKeystone(Item* keystone, Player* owner, int32 mapChallengeModeId, uint32 level)
{
    KeystoneAffixes affixes = sMythicPlusMgr->GetKeystoneAffixes(level);
    keystone->SetModifier(ITEM_MODIFIER_CHALLENGE_MAP_CHALLENGE_MODE_ID, mapChallengeModeId);
    keystone->SetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_LEVEL, level);
    keystone->SetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_1, affixes[0]);
    keystone->SetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_2, affixes[1]);
    keystone->SetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_3, affixes[2]);
    keystone->SetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_AFFIX_ID_4, affixes[3]);
    keystone->SetState(ITEM_CHANGED, owner);
}
