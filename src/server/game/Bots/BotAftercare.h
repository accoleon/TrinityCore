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

#ifndef TRINITYCORE_BOT_AFTERCARE_H
#define TRINITYCORE_BOT_AFTERCARE_H

#include "Define.h"
#include <cstddef>
#include <optional>
#include <vector>

/// The care of a member whose harmful periodic effects outlast the fight (`BotRotationMgr::RunAftercare`), on plain values.
namespace BotAftercare
{
    /// A member below this under a harmful periodic effect is healed; one above it when the effect's rest takes it below the second.
    constexpr float HEAL_PCT = 80.0f;
    constexpr float LEFT_PCT = 50.0f;
    /// The effect's rest leaves it this or less: the party's defensives and externals are planned for it as in a fight.
    constexpr float DEADLY_PCT = 20.0f;

    /// \a lossPct: what the effects still take off it, in percent of its health.
    constexpr bool Heals(float healthPct, float lossPct)
    {
        return lossPct > 0.0f && (healthPct < HEAL_PCT || healthPct - lossPct < LEFT_PCT);
    }

    constexpr bool Deadly(float healthPct, float lossPct) { return lossPct > 0.0f && healthPct - lossPct <= DEADLY_PCT; }

    /// While the tank is out of the healer's reach, only a member below this, or one its effects kill, holds the healer: the next fight begins without it otherwise.
    constexpr float BEHIND_PCT = 60.0f;
    constexpr bool Holds(float healthPct, float lossPct, bool tankAhead)
    {
        return Heals(healthPct, lossPct) && (!tankAhead || healthPct < BEHIND_PCT || Deadly(healthPct, lossPct));
    }

    struct Patient
    {
        float HealthPct = 100.0f;
        float LossPct = 0.0f;
    };

    /// The patient that is healed first: the one its effects leave the least.
    inline std::optional<std::size_t> First(std::vector<Patient> const& patients)
    {
        std::optional<std::size_t> first;
        for (std::size_t i = 0; i < patients.size(); ++i)
            if (Heals(patients[i].HealthPct, patients[i].LossPct)
                && (!first || patients[i].HealthPct - patients[i].LossPct < patients[*first].HealthPct - patients[*first].LossPct))
                first = i;
        return first;
    }

    struct Heal
    {
        uint32 Spell = 0;
        uint32 CastMs = 0;
        float Pct = 0.0f;               // of the patient's health
    };

    /// A cast shorter than the global cooldown holds the healer for it.
    constexpr uint32 GLOBAL_MS = 1500;

    /// The heal that gives the patient the most a second, none beyond what it misses when the heal lands (\a missingPct with the loss until then).
    inline std::optional<std::size_t> Pick(std::vector<Heal> const& heals, float missingPct, float lossPctPerSec)
    {
        std::optional<std::size_t> best;
        float bestRate = 0.0f;
        for (std::size_t i = 0; i < heals.size(); ++i)
        {
            float const room = missingPct + lossPctPerSec * float(heals[i].CastMs) / 1000.0f;
            float const given = heals[i].Pct < room ? heals[i].Pct : room;
            float const rate = given / float(heals[i].CastMs > GLOBAL_MS ? heals[i].CastMs : GLOBAL_MS);
            if (rate > bestRate)
            {
                best = i;
                bestRate = rate;
            }
        }
        return best;
    }
}

#endif // TRINITYCORE_BOT_AFTERCARE_H
