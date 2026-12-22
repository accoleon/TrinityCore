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

#ifndef TRINITYCORE_BOT_TANK_RULES_H
#define TRINITYCORE_BOT_TANK_RULES_H

#include "Define.h"
#include <algorithm>
#include <vector>

/// The free functions behind a tank's description of its own tools (`BotTankTools`): the reach it draws from, and what its own
/// heals and shields leave of a projected loss. tests/game/BotTankRules.cpp checks them offline.
namespace BotTankRules
{
    /// The reach a tank's draw is planned with when its rotation names no ability for the gather walk.
    constexpr float DEFAULT_TAG_YD = 15.0f;
    /// A drawn creature's combat reach.
    constexpr float CREATURE_REACH_YD = 2.0f;

    /// How far from a pack the tank still draws it: its ranged ability's range and the creature's reach.
    constexpr float DrawYd(float tagRangeYd)
    {
        return (tagRangeYd > 0.0f ? tagRangeYd : DEFAULT_TAG_YD) + CREATURE_REACH_YD;
    }

    /// The seconds of draw left under which a speed spell waits for the walk back: \a keepSec, none with a second charge banked
    /// (\a charges, negative for a spell without charges).
    constexpr float SpeedKeepSec(int32 charges, float keepSec)
    {
        return charges >= 2 ? 0.0f : keepSec;
    }

    /// The heals a player gives itself, by the cast that gave them: every heal on itself within `SAME_CAST_MS` of a cast (its
    /// triggered heal, the leech of its damage) belongs to that cast.
    class OwnHeals
    {
    public:
        static constexpr uint32 SAME_CAST_MS = 100;
        static constexpr uint32 AVERAGE_CASTS = 4;
        static constexpr std::size_t ROWS_MAX = 24;

        struct Row
        {
            uint32 Spell = 0;
            uint32 Casts = 0;
            uint32 LastMs = 0;
            double Heal = 0.0;      // the running average of a cast's heal, health points
        };

        void Cast(uint32 spell, uint32 nowMs)
        {
            Close();
            _open = spell;
            _openMs = nowMs;
            _openHeal = 0.0;
        }

        void Heal(double amount, uint32 nowMs)
        {
            if (_open && nowMs - _openMs <= SAME_CAST_MS)
                _openHeal += amount;
        }

        /// The closed casts' rows; the cast still open counts once its heals are all in.
        std::vector<Row> const& Read(uint32 nowMs)
        {
            if (_open && nowMs - _openMs > SAME_CAST_MS)
                Close();
            return _rows;
        }

    private:
        void Close()
        {
            uint32 const spell = _open;
            _open = 0;
            if (!spell)
                return;
            auto row = std::find_if(_rows.begin(), _rows.end(), [spell](Row const& r) { return r.Spell == spell; });
            if (row == _rows.end())
            {
                if (_openHeal <= 0.0)
                    return;
                if (_rows.size() >= ROWS_MAX)
                    _rows.erase(std::min_element(_rows.begin(), _rows.end(), [](Row const& l, Row const& r) { return l.LastMs < r.LastMs; }));
                row = _rows.insert(_rows.end(), Row{ spell });
            }
            row->LastMs = _openMs;
            row->Casts = std::min(row->Casts + 1, AVERAGE_CASTS);
            row->Heal += (_openHeal - row->Heal) / double(row->Casts);
        }

        std::vector<Row> _rows;
        uint32 _open = 0;
        uint32 _openMs = 0;
        double _openHeal = 0.0;
    };

    /// An own heal counts from this share of maximum health, percent, and only from a cast the tank has again within this time: an
    /// emergency heal is kept for an emergency.
    constexpr float OWN_HEAL_MIN_PCT = 5.0f;
    constexpr uint32 OWN_HEAL_RECOVERY_MAX_MS = 30000;
    constexpr bool CountsAsOwnHeal(float healPct, uint32 recoveryMs)
    {
        return healPct >= OWN_HEAL_MIN_PCT && recoveryMs <= OWN_HEAL_RECOVERY_MAX_MS;
    }

    /// The healing a tank is expected to get over the look-ahead, percent of its maximum health: the window's rate (\a healPct over
    /// the look-ahead, \a ownPct of it its own heals) with its own part raised to the heal it has ready (\a readyPct), which answers a
    /// loss and so never exceeds \a lossPct.
    constexpr float HealGainPct(float healPct, float ownPct, float readyPct, float lossPct)
    {
        float const own = std::clamp(ownPct, 0.0f, std::max(0.0f, healPct));
        return healPct - own + std::max(own, std::min(readyPct, std::max(0.0f, lossPct)));
    }

    /// The hits of the look-ahead on the health scale, percent: \a physicalPct and \a otherPct before absorbs times the shares that
    /// reached health in the past, and never more than its live own shields leave (\a physicalShieldPct for physical hits only,
    /// \a anyShieldPct for every hit).
    constexpr float LossThroughShieldsPct(float physicalPct, float physicalShare, float otherPct, float otherShare, float physicalShieldPct,
        float anyShieldPct)
    {
        float const physicalLeft = std::max(0.0f, physicalPct - physicalShieldPct);
        float const anyLeft = std::max(0.0f, anyShieldPct - physicalLeft);
        return std::min(physicalPct * std::clamp(physicalShare, 0.0f, 1.0f), std::max(0.0f, physicalLeft - anyShieldPct))
            + std::min(otherPct * std::clamp(otherShare, 0.0f, 1.0f), std::max(0.0f, otherPct - anyLeft));
    }
}

#endif // TRINITYCORE_BOT_TANK_RULES_H
