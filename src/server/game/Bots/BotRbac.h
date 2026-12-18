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

#ifndef TRINITYCORE_BOT_RBAC_H
#define TRINITYCORE_BOT_RBAC_H

#include "RBAC.h"

/**
 * The bot framework's RBAC ids.
 *
 * Upstream's `rbac::RBACPermissions` enum ends at the 8xx range, and it carries an explicit invitation to
 * append custom ids at 1000+ - which is where *every* fork appends, so the framework's 18 ids were the
 * one genuine merge collision either side of an upstream rebase (`docs/third-party-cores/
 * roleplaycore-findings.md` §3 measured it: the two sides add at the same place in the same enum). They
 * live here instead. The numbers, not the names, are the contract: they are rows in
 * `auth.rbac_permissions` and grants in `rbac_account_permissions`/`rbac_default_permissions`.
 *
 * These are `constexpr` **values of the enum's own type**, not a second enum, so every call site passes
 * them to an `rbac::RBACPermissions` parameter exactly as it did when they were enumerators - no
 * `static_cast` at the use site, and `RBAC_PERM_MAX` is untouched (nothing validates against it:
 * `grep RBAC_PERM_MAX` finds its definition and no reader).
 *
 * Adding an id here is a DB change too: the row must exist in `rbac_permissions` before a command names
 * it, or the command's permission check has nothing to match.
 */
namespace rbac
{
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_LOGIN        = static_cast<RBACPermissions>(1000);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_LOGOUT       = static_cast<RBACPermissions>(1001);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_INVITE       = static_cast<RBACPermissions>(1002);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_CREATE       = static_cast<RBACPermissions>(1003);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_LIST         = static_cast<RBACPermissions>(1004);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_GOAL         = static_cast<RBACPermissions>(1005);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_ROTATION     = static_cast<RBACPermissions>(1006);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_PROBLEMS     = static_cast<RBACPermissions>(1007);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_GEAR         = static_cast<RBACPermissions>(1008);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_TELEPORT     = static_cast<RBACPermissions>(1009);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_POSITION     = static_cast<RBACPermissions>(1010);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_SAVE         = static_cast<RBACPermissions>(1011);
    constexpr RBACPermissions RBAC_PERM_COMMAND_CHROMIE_TIME      = static_cast<RBACPermissions>(1012);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_CHROMIE_TIME = static_cast<RBACPermissions>(1013);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_SCALING      = static_cast<RBACPermissions>(1014);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_DUNGEON      = static_cast<RBACPermissions>(1015);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_SPEC         = static_cast<RBACPermissions>(1016);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_STRATEGY     = static_cast<RBACPermissions>(1017);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_STUCK_GROUP = static_cast<RBACPermissions>(1018);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_NAVLINKS     = static_cast<RBACPermissions>(1019);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_PERF         = static_cast<RBACPermissions>(1020);
    constexpr RBACPermissions RBAC_PERM_COMMAND_WTH               = static_cast<RBACPermissions>(1021);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_SUMMON       = static_cast<RBACPermissions>(1022);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_AURA         = static_cast<RBACPermissions>(1023);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_RESUME       = static_cast<RBACPermissions>(1024);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_DELETE       = static_cast<RBACPermissions>(1025);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_MODE         = static_cast<RBACPermissions>(1026);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_GIVE         = static_cast<RBACPermissions>(1027);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_REST         = static_cast<RBACPermissions>(1028);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_UNDERWORLD   = static_cast<RBACPermissions>(1029);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_PLACE        = static_cast<RBACPermissions>(1030);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_MARK         = static_cast<RBACPermissions>(1031);
    constexpr RBACPermissions RBAC_PERM_COMMAND_MYTHICPLUS        = static_cast<RBACPermissions>(1032);
    constexpr RBACPermissions RBAC_PERM_COMMAND_VAULT             = static_cast<RBACPermissions>(1033);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_VIEW         = static_cast<RBACPermissions>(1034);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_SELF         = static_cast<RBACPermissions>(1035);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_STAGE        = static_cast<RBACPermissions>(1036);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_CONTROLLER   = static_cast<RBACPermissions>(1037);
    constexpr RBACPermissions RBAC_PERM_COMMAND_BOTS_LFG          = static_cast<RBACPermissions>(1038);
}

#endif // TRINITYCORE_BOT_RBAC_H
