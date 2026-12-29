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

#include "BotCatchUpRules.h"

using namespace BotCatchUpRules;

TEST_CASE("BotCatchUp: a quest never taken is gone back for while the server gives it", "[BotCatchUp]")
{
    Row accept{ .Quest = Status::None, .Work = Kind::Accept, .Takeable = true };
    CHECK(GoesBackTo(accept));
    accept.Later = true;            // the guide takes it further on
    CHECK_FALSE(GoesBackTo(accept));
    accept.Later = false;
    accept.Takeable = false;        // a missing prerequisite, a level
    CHECK_FALSE(GoesBackTo(accept));
    accept.Working = true;
    CHECK_FALSE(GoesBackTo(accept));
}

TEST_CASE("BotCatchUp: a quest in the log is gone back for at its open objective only", "[BotCatchUp]")
{
    Row row{ .Quest = Status::Incomplete, .Work = Kind::Objective, .OwnObjective = true, .OwnOpen = true };
    CHECK(GoesBackTo(row));
    row.Later = true;               // another row of the same objective comes
    CHECK_FALSE(GoesBackTo(row));
    row.Later = false;
    row.OwnOpen = false;            // full, or behind an open one
    CHECK_FALSE(GoesBackTo(row));
    // A talk or travel row of a quest under way says nothing about work left behind.
    CHECK_FALSE(GoesBackTo({ .Quest = Status::Incomplete, .Work = Kind::Other }));
    CHECK_FALSE(GoesBackTo({ .Quest = Status::Incomplete, .Work = Kind::TurnIn }));
    // A quest at work is played through all its open rows.
    CHECK(GoesBackTo({ .Quest = Status::Incomplete, .Work = Kind::Other, .Working = true }));
    CHECK(GoesBackTo({ .Quest = Status::Incomplete, .Work = Kind::TurnIn, .Working = true }));
    CHECK_FALSE(GoesBackTo({ .Quest = Status::Incomplete, .Work = Kind::Objective, .Done = true, .Working = true }));
}

TEST_CASE("BotCatchUp: a complete quest is gone back for at its turn-in", "[BotCatchUp]")
{
    CHECK(GoesBackTo({ .Quest = Status::Complete, .Work = Kind::TurnIn }));
    CHECK_FALSE(GoesBackTo({ .Quest = Status::Complete, .Work = Kind::TurnIn, .Later = true }));
    CHECK_FALSE(GoesBackTo({ .Quest = Status::Complete, .Work = Kind::Objective }));
    CHECK_FALSE(GoesBackTo({ .Quest = Status::Rewarded, .Work = Kind::TurnIn }));
    CHECK_FALSE(GoesBackTo({ .Quest = Status::Failed, .Work = Kind::TurnIn }));
}

TEST_CASE("BotCatchUp: what failed on a build is kept for that build", "[BotCatchUp]")
{
    std::string const build = BuildName("abc", "10:20;");
    CHECK(build == BuildName("abc", "10:20;"));
    CHECK(build != BuildName("abc", "10:21;"));     // only the SQL changed
    CHECK(build != BuildName("abd", "10:20;"));

    Kept kept;
    kept.Build = build;
    CHECK(Write(kept).empty());
    kept.ReturnOrder = 170;
    kept.Working = { 48004 };
    kept.Tried = { 5, 91301 };
    Kept const same = Read(Write(kept), build);
    CHECK(same.ReturnOrder == 170);
    CHECK(same.Working == kept.Working);
    CHECK(same.Tried == kept.Tried);

    Kept const other = Read(Write(kept), "other");
    CHECK(other.ReturnOrder == 170);
    CHECK(other.Working.empty());
    CHECK(other.Tried.empty());
    CHECK(Read("", build).ReturnOrder == Kept::NO_RETURN);
}
