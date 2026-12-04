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

#ifndef TRINITYCORE_MYTHIC_PLUS_MGR_H
#define TRINITYCORE_MYTHIC_PLUS_MGR_H

#include "Define.h"
#include <array>
#include <string>
#include <vector>

class Item;
class Player;
struct DisplaySeasonEntry;
struct MythicPlusSeasonEntry;

static constexpr uint32 MYTHIC_KEYSTONE_ITEM_ID = 180653;
static constexpr std::size_t MAX_KEYSTONE_AFFIXES = 4;

using KeystoneAffixes = std::array<int32, MAX_KEYSTONE_AFFIXES>;

/**
 * The active Mythic+ season as the client sees it: the season pool (MythicPlusSeasonTrackedMap rows of the active
 * DisplaySeason), the season's affixes (MythicPlusSeasonTrackedAffix rows of the same DisplaySeason) and the affixes
 * of the current week.
 *
 * The week's four affixes fill the keystone affix slots in order; slot N is active on a keystone of level
 * MythicPlus.AffixLevels[N] or higher:
 *   slot 1 - one of the season's rotating affixes (the tracked affixes other than Tyrannical, Fortified, the
 *            highest-BonusRating affix and the BonusRating 0 affixes), one per week in DB2 order
 *   slot 2, 3 - Tyrannical and Fortified, their order swapping every week
 *   slot 4 - the season's highest-BonusRating affix, which replaces slot 1 on a keystone that reaches it
 * The week number is the weekly quest reset counted in whole weeks since the epoch, so the rotation advances at
 * the weekly reset without a restart. MythicPlus.Affixes replaces the rotation with a fixed list.
 */
class TC_GAME_API MythicPlusMgr
{
public:
    static MythicPlusMgr* instance();

    void Initialize();

    bool IsActive() const;
    MythicPlusSeasonEntry const* GetSeason() const;
    DisplaySeasonEntry const* GetDisplaySeason() const;
    // the season number the Mythic+ run packets carry (DisplaySeason.db2 Season)
    int32 GetSeasonNumber() const;

    std::vector<int32> const& GetSeasonMaps() const { return _seasonMaps; }
    bool IsSeasonMap(int32 mapChallengeModeId) const;
    std::vector<int32> const& GetSeasonAffixes() const { return _seasonAffixes; }

    uint32 GetWeekNumber() const;
    KeystoneAffixes GetWeeklyAffixes() const;
    KeystoneAffixes GetKeystoneAffixes(uint32 keystoneLevel) const;
    std::array<uint32, MAX_KEYSTONE_AFFIXES> const& GetAffixLevels() const { return _affixLevels; }
    // the season's highest-BonusRating affix (weekly slot 4)
    int32 GetFinalAffix() const { return _finalAffix; }

    // writes a Mythic Keystone's dungeon, level and the current week's affixes of that level into its item modifiers
    static void SetKeystone(Item* keystone, Player* owner, int32 mapChallengeModeId, uint32 level);

private:
    MythicPlusMgr() = default;

    std::vector<int32> _seasonMaps;
    std::vector<int32> _seasonAffixes;
    std::vector<int32> _rotatingAffixes;
    std::array<int32, 2> _alternatingAffixes = { };
    int32 _finalAffix = 0;
    std::array<uint32, MAX_KEYSTONE_AFFIXES> _affixLevels = { 5, 7, 10, 12 };
    KeystoneAffixes _affixOverride = { };
    bool _hasAffixOverride = false;
};

#define sMythicPlusMgr MythicPlusMgr::instance()

#endif // TRINITYCORE_MYTHIC_PLUS_MGR_H
