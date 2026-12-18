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
#include "LFGMgr.h"

using namespace lfg;

TEST_CASE("LFG join result names", "[lfg]")
{
    REQUIRE(std::string(GetJoinResultName(LFG_JOIN_OK)) == "LFG_JOIN_OK");
    REQUIRE(std::string(GetJoinResultName(LFG_JOIN_NO_SLOTS)) == "LFG_JOIN_NO_SLOTS");
    REQUIRE(uint32(LFG_JOIN_NO_SLOTS) == 34u);
    REQUIRE(std::string(GetJoinResultName(LFG_JOIN_DESERTER_PLAYER)) == "LFG_JOIN_DESERTER_PLAYER");
    REQUIRE(std::string(GetJoinResultName(LfgJoinResult(0x7E))) == "LFG_JOIN_UNKNOWN");
}

TEST_CASE("LFG lock status names", "[lfg]")
{
    REQUIRE(std::string(GetLockStatusName(LFG_LOCKSTATUS_TOO_LOW_LEVEL)) == "LFG_LOCKSTATUS_TOO_LOW_LEVEL");
    REQUIRE(std::string(GetLockStatusName(LFG_LOCKSTATUS_TOO_LOW_GEAR_SCORE)) == "LFG_LOCKSTATUS_TOO_LOW_GEAR_SCORE");
    REQUIRE(std::string(GetLockStatusName(LFG_LOCKSTATUS_NOT_IN_SEASON)) == "LFG_LOCKSTATUS_NOT_IN_SEASON");
    REQUIRE(std::string(GetLockStatusName(0)) == "LFG_LOCKSTATUS_UNKNOWN");
}
