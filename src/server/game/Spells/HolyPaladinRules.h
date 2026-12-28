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

#ifndef TRINITY_HOLY_PALADIN_RULES_H
#define TRINITY_HOLY_PALADIN_RULES_H

#include <algorithm>

/// The arithmetic of the Holy Paladin effects in spell_paladin.cpp. tests/game/HolyPaladinRules.cpp checks it offline.
namespace HolyPaladinRules
{
    /// Holy Bulwark 432496 states its absorbs in tenths of a percent of the wielder's maximum health.
    constexpr double BulwarkShield(double maxHealth, double tenths) { return maxHealth * tenths / 1000.0; }

    /// Holy Bulwark's absorb that still holds \a standing after \a tenths more of \a maxHealth: it grows to \a capPct percent of maximum health
    /// and never loses what it holds.
    constexpr double BulwarkGrown(double standing, double maxHealth, double tenths, double capPct)
    {
        return std::max(standing, std::min(standing + BulwarkShield(maxHealth, tenths), maxHealth * capPct / 100.0));
    }

    /// Divine Inspiration 432964, armaments a minute of fighting (reference logs; not in the client data).
    constexpr double DIVINE_INSPIRATION_HOLY = 2.7;
    constexpr double DIVINE_INSPIRATION_PROTECTION = 1.6;

    /// Reflection of Radiance 1271466, the percent of the Sacred Weapon's strikes and heals that ready Awakening, the same for one target as for ten
    /// and more (reference logs; the client data's 3 percent is the chance of a hit the Holy Bulwark absorbs).
    constexpr double REFLECTION_STRIKE_CHANCE = 10.0;

    /// The chance, 0 to 100, that an attempt \a sinceSec after the last one grants an effect that comes \a perMinute times a minute: the targets an
    /// area strike hits at once are one attempt. As for the core's procs per minute an attempt counts for 10 s at most.
    constexpr double TimedProcChance(double perMinute, double sinceSec) { return std::clamp(perMinute * std::min(sinceSec, 10.0) / 60.0, 0.0, 1.0) * 100.0; }

    /// The part of its health a unit misses, 0 to 1.
    constexpr double MissingHealth(double healthPct) { return std::clamp((100.0 - healthPct) / 100.0, 0.0, 1.0); }

    /// Rising Sunlight 1277651: \a maxPct by the average health of the \a count allies with a beacon; none without one.
    constexpr double RisingSunlightPct(double maxPct, double healthPctSum, unsigned count) { return count ? maxPct * healthPctSum / count / 100.0 : 0.0; }

    /// Saved by the Light 157047: \a absorb and up to \a maxPct percent more by the part of its health the ally misses.
    constexpr double SavedByTheLight(double absorb, double healthPct, double maxPct) { return absorb * (1.0 + MissingHealth(healthPct) * maxPct / 100.0); }

    /// Beacon of Faith 156910: the percent of a heal each beacon receives while the paladin keeps two.
    constexpr double TwoBeaconsPct(double pct, double reducedPct) { return pct * (100.0 - reducedPct) / 100.0; }

    /// Beacon of the Savior 1244893 leaves a bearer at full health, which it can only overheal, for an ally that misses some.
    constexpr bool SaviorLeaves(double bearerHealthPct, double lowestHealthPct) { return bearerHealthPct >= 100.0 && lowestHealthPct < bearerHealthPct; }

    /// Shared Resolve 432821: what Devotion Aura's \a auraPct gains by \a increasePct on a wielder of an armament.
    constexpr double SharedResolvePct(double auraPct, double increasePct) { return auraPct * increasePct / 100.0; }

    /// Yards within which an armament finds a second bearer.
    constexpr float ARMAMENT_RANGE = 40.0f;

    /// The rank of an ally as the second bearer of an armament, higher first: one without it before one that bears it, then for Holy Bulwark a tank; for the
    /// Sacred Weapon a paladin casts on itself a healer, then anyone but a tank; for a free Sacred Weapon all alike.
    constexpr int ArmamentAllyRank(bool bulwark, bool ownCast, bool bears, bool tank, bool healer)
    {
        int const role = bulwark ? (tank ? 1 : 0) : !ownCast ? 0 : healer ? 2 : tank ? 0 : 1;
        return (bears ? 0 : 3) + role;
    }

    /// Greater Judgment 414019: \a shield, \a infusionPct percent of it with Infusion of Light (the running amount of 54149 effect 3;
    /// 0 without the aura), twice as large on a critical strike.
    constexpr double GreaterJudgmentShield(double shield, double infusionPct, bool critical) { return shield * (infusionPct > 0.0 ? infusionPct / 100.0 : 1.0) * (critical ? 2.0 : 1.0); }

    /// A Consecration cast by Righteous Judgment strikes this often as it appears, ahead of its periodic strikes. The client data does not
    /// say it; logged keys show both strikes at every one.
    constexpr unsigned CONSECRATION_START_STRIKES = 2;

    /// How often a Consecration of \a durationMs cast by Righteous Judgment strikes an enemy that stays in it.
    constexpr unsigned ConsecrationStrikes(unsigned durationMs, unsigned periodMs) { return CONSECRATION_START_STRIKES + (periodMs ? durationMs / periodMs : 0); }

    /// Consecration: milliseconds between two strikes at the paladin's casting speed (below 1 with haste).
    constexpr unsigned ConsecrationPeriodMs(unsigned baseMs, double castingSpeed) { return std::max(100u, unsigned(baseMs * castingSpeed)); }

    /// Glistening Radiance 1241866: what is left of the last absorb adds up to \a capPct of maximum health.
    constexpr double GlisteningAbsorb(double absorb, double maxHealth, double capPct) { return std::min(absorb, maxHealth * capPct / 100.0); }
}

#endif
