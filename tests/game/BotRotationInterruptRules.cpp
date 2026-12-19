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

// Program::InterruptRules (recorded by BotRotationDsl::Parse) against the per-rule test the kick-spell lookups
// applied to every rule (BotRotationDetail::RuleIsInterruptAction), over a hand-written rotation. Every committed
// rotation file is checked the same way in BotRotationDslFiles.cpp.

#include "tc_catch2.h"
#include "BotRotationDsl.h"
#include "BotRotationMgrInternal.h"

namespace
{
    std::vector<uint32> FullWalk(BotRotationDsl::Program const& program)
    {
        std::vector<uint32> indices;
        for (uint32 index = 0; index < program.Rules().size(); ++index)
            if (BotRotationDetail::RuleIsInterruptAction(program.Rules()[index]))
                indices.push_back(index);
        return indices;
    }
}

TEST_CASE("InterruptRules lists the interrupt rules in text order", "[BotRotationDsl]")
{
    std::string const text =
        "when knows(1) and ready(1) -> cast 1 victim\n"
        "when knows(183752) and ready(183752) and victim and in_combat and interruptible_caster -> cast 183752 victim\n"
        "when knows(2) -> cast 2 self\n"
        "when in_combat and knows(31935) and ready(31935) and kick_target(in_battleground or in_arena, 30) -> cast 31935 kick_target(in_battleground or in_arena, 30)\n";
    BotRotationDsl::Program program;
    std::string error;
    REQUIRE(BotRotationDsl::Parse(text, program, error));
    CHECK(program.InterruptRules() == std::vector<uint32>{ 1, 3 });
    CHECK(program.InterruptRules() == FullWalk(program));

    // The list moves with the program.
    BotRotationDsl::Program moved = std::move(program);
    CHECK(moved.InterruptRules() == std::vector<uint32>{ 1, 3 });

    BotRotationDsl::Program none;
    REQUIRE(BotRotationDsl::Parse("when knows(1) -> cast 1 victim\n", none, error));
    CHECK(none.InterruptRules().empty());
}
