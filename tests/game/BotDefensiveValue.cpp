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
#include "BotDefensiveValue.h"

namespace
{
    using namespace BotDefensiveValue;

    constexpr float SWING_PCT = 30.0f;

    Outlook Swings(bool behind)
    {
        Outlook outlook;
        for (uint32 ms : { 500u, 2500u, 4500u })
            outlook.Hits.push_back({ .Ms = ms, .Pct = SWING_PCT, .Melee = true, .Behind = behind });
        outlook.EndMs = 6000;
        return outlook;
    }

    Effect Dodge() { return { .MeleeShare = 1.0f, .DurationMs = 10000, .RecoveryMs = 120000 }; }
    Effect Reduction(uint32 recoveryMs) { return { .Share = 0.2f, .DurationMs = 6000, .RecoveryMs = recoveryMs }; }
}

TEST_CASE("Defensive value: a dodge covers a member that faces its attacker, not one that walks away from it", "[bots]")
{
    CHECK(Carries(Swings(false), Dodge()));
    CHECK_FALSE(Carries(Swings(true), Dodge()));
    CHECK(Carries(Swings(true), Reduction(15000)));

    // A spell beside the swings: the dodge covers as long as the swings are the larger part.
    Outlook mixed = Swings(false);
    mixed.Hits.push_back({ .Ms = 1000, .Pct = 60.0f, .Schools = 32 });
    CHECK(Carries(mixed, Dodge()));
    mixed.Hits.push_back({ .Ms = 1500, .Pct = 60.0f, .Schools = 32 });
    CHECK_FALSE(Carries(mixed, Dodge()));
}

TEST_CASE("Defensive value: one that is back soon goes for a loss that leaves the member at half its health", "[bots]")
{
    Facts facts;
    facts.HealthPct = 66.0f;
    Outlook outlook;
    outlook.Hits.push_back({ .Ms = 2000, .Pct = 40.0f, .Schools = 32 });
    outlook.EndMs = 6000;
    Verdict verdict = Verdict::Press;

    // The usual stretch of this fight costs far more than what comes now.
    Track track;
    for (uint32 ms = 0; ms < 120000; ms += 1000)
        track.Add(100.0f, ms);
    CHECK(Choose(facts, outlook, { Reduction(15000) }, track, &verdict).has_value());
    CHECK_FALSE(Choose(facts, outlook, { Reduction(120000) }, track, &verdict).has_value());

    facts.HealthPct = 100.0f;
    CHECK_FALSE(Choose(facts, outlook, { Reduction(15000) }, track, &verdict).has_value());
}
