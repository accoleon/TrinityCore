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

#include "tc_catch2.h"
#include "ObjectMgr.h"

TEST_CASE("Locale strings: an empty text takes no memory and reads as empty", "[LocaleStrings]")
{
    std::vector<std::string> data;
    ObjectMgr::AddLocaleString("", LOCALE_frFR, data);
    REQUIRE(data.capacity() == 0);
    REQUIRE(ObjectMgr::GetLocaleString(data, LOCALE_frFR).empty());

    std::string_view name = "Wolf";
    ObjectMgr::GetLocaleString(data, LOCALE_frFR, name);
    REQUIRE(name == "Wolf");
}

TEST_CASE("Locale strings: each locale keeps its own text", "[LocaleStrings]")
{
    std::vector<std::string> data;
    ObjectMgr::AddLocaleString("Lobo", LOCALE_esES, data);
    ObjectMgr::AddLocaleString("Loup", LOCALE_frFR, data);
    ObjectMgr::AddLocaleString("", LOCALE_deDE, data);
    ObjectMgr::AddLocaleString("", LOCALE_ptBR, data);
    REQUIRE(ObjectMgr::GetLocaleString(data, LOCALE_esES) == "Lobo");
    REQUIRE(ObjectMgr::GetLocaleString(data, LOCALE_frFR) == "Loup");
    REQUIRE(ObjectMgr::GetLocaleString(data, LOCALE_deDE).empty());
    REQUIRE(ObjectMgr::GetLocaleString(data, LOCALE_ptBR).empty());

    // a later empty text replaces the earlier one
    ObjectMgr::AddLocaleString("", LOCALE_frFR, data);
    REQUIRE(ObjectMgr::GetLocaleString(data, LOCALE_frFR).empty());
    REQUIRE(ObjectMgr::GetLocaleString(data, LOCALE_esES) == "Lobo");
}
