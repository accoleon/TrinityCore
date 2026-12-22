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

#ifndef TRINITYCORE_LEECH_RULES_H
#define TRINITYCORE_LEECH_RULES_H

#include <cstdint>

/// Leech 143924: a pulse heals the player for its share of the damage and of the healing on others since the pulse before.
namespace LeechRules
{
    /// The client data holds no period; the pulses of the logged players come 1.20 to 1.23 s apart.
    inline constexpr uint32_t PulseMs = 1200;

    class Pulse
    {
    public:
        void Add(double amount)
        {
            if (amount > 0.0)
                _pending += amount;
        }

        /// The heal due now, 0 between pulses. A pulse at full health heals nothing and what it held is lost.
        uint32_t Update(uint32_t diffMs, bool injured)
        {
            _elapsedMs += diffMs;
            if (_elapsedMs < PulseMs)
                return 0;

            _elapsedMs %= PulseMs;
            double const due = injured ? _pending : 0.0;
            _pending = 0.0;
            return uint32_t(due);
        }

        void Clear() { _pending = 0.0; }

    private:
        uint32_t _elapsedMs = 0;
        double _pending = 0.0;
    };
}

#endif
