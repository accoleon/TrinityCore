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
#include <array>
#include <cmath>
#include <optional>
#include <utility>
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

    /// What the puller of a gather draws a waiting pack with on its walk.
    enum class DrawWith : uint8
    {
        None,       // it walks on: the pack notices it, or a strike comes back on the way
        Area,       // its ground strike on the pack
        Strike,     // its ranged strike at one creature
        Tool        // its taunt or its pull, which also take a loose creature off a member
    };
    /// The least waiting creatures the ground strike is spent on.
    constexpr uint32 AREA_DRAW_MIN = 3;
    struct DrawChoice
    {
        uint32 InArea = 0;          // waiting creatures of the pack a ready ground strike hits (0: not ready, or it is kept)
        bool HasStrike = false;     // the class has a ranged strike for the walk that reaches as far as the taunt
        bool StrikeReady = false;   // it is ready, paid for, in range and in sight
        bool StrikeAway = false;    // it cools down for longer than the puller needs to the pack (`StrikeComesLate`)
        bool FromAfar = false;      // the puller goes no nearer: the way ends out of the creature's notice, or the stand is behind it
        bool Apart = false;         // a creature that fights only when it is hit, or one of another pack in reach of a worn proc, stands beside this one: the walk
                                    // goes on until the taunt or the pull reaches
    };
    /// The area procs of a strike reach a creature this near the one struck.
    constexpr float APART_YD = 12.0f;
    /// Whether a strike that is back in \a remainingSec comes after the puller has run the \a yd to the pack.
    constexpr bool StrikeComesLate(float remainingSec, float yd, float ydPerSec)
    {
        return remainingSec > yd / std::max(1.0f, ydPerSec);
    }
    /// The strikes come first and the puller runs on into the pack. The taunt and the pull are left for the creatures that go for a
    /// member, but where the puller goes no nearer, its class has no such strike, the strike of this pack would come too late, or the strike and
    /// its procs would bring a creature that stays behind unless it is hit (\a Apart).
    constexpr DrawWith DrawsWith(DrawChoice const& choice)
    {
        if (choice.Apart)
            return DrawWith::Tool;
        if (choice.InArea >= AREA_DRAW_MIN)
            return DrawWith::Area;
        if (choice.StrikeReady)
            return DrawWith::Strike;
        return choice.FromAfar || !choice.HasStrike || choice.StrikeAway ? DrawWith::Tool : DrawWith::None;
    }
    /// Whether a puller at the range of a taunt that is back in \a remainingSec walks on to the creature: its strike or its body draws it sooner.
    constexpr float DRAW_WAIT_SEC = 0.5f;
    constexpr bool WalksOnForDraw(float remainingSec) { return remainingSec > DRAW_WAIT_SEC; }
    /// Whether the puller runs on into the pack it drew: its area strikes meet the pack's other creatures there. One without an area strike for
    /// the walk (\a hasSweep) would stand among creatures it holds no threat on: it stays at the range of its strike.
    constexpr bool RunsIn(DrawWith with, bool fromAfar, bool hasSweep) { return !fromAfar && hasSweep && (with == DrawWith::Area || with == DrawWith::Strike); }
    /// Whether a strike of \a strikeYd does what a taunt of \a tauntYd does for a draw: nearly the same reach.
    constexpr float STRIKE_REACH_SLACK_YD = 2.0f;
    constexpr bool ReachesLikeTaunt(float strikeYd, float tauntYd)
    {
        return strikeYd > 0.0f && strikeYd + STRIKE_REACH_SLACK_YD >= tauntYd;
    }

    /// Whether the ground strike may be spent on a pack of the draw: it is back within AREA_LATE_SEC of the puller's stand, \a standSec
    /// away, after its \a recoverySec.
    constexpr float AREA_LATE_SEC = 4.0f;
    constexpr bool AreaBackAtStand(float recoverySec, float standSec) { return recoverySec <= standSec + AREA_LATE_SEC; }

    /// Whether the ground strike is put on the stand before the puller is there: \a standSec of walk left and \a following creatures behind it.
    constexpr float STAND_AREA_MIN_SEC = 0.5f;
    constexpr float STAND_AREA_MAX_SEC = 3.0f;
    constexpr uint32 STAND_AREA_MIN = 4;
    constexpr bool AreaAheadOfStand(float standSec, uint32 following)
    {
        return standSec >= STAND_AREA_MIN_SEC && standSec <= STAND_AREA_MAX_SEC && following >= STAND_AREA_MIN;
    }

    /// How the puller of a gather takes back a drawn creature that attacks another member: from its walk, or it turns back to it.
    enum class TakeBack : uint8 { Runs, Turns };
    /// The time one strike or taunt thrown from the walk takes to turn the creature: a global cooldown, the flight and the creature's answer.
    constexpr uint32 TAKE_BACK_STRIKE_MS = 1500;
    /// The longest the puller walks on with a creature loose while it has a taunt or a pull for it.
    constexpr uint32 TAKE_BACK_RUN_MS = 2500;
    struct LooseCreature
    {
        float Yd = 0.0f;            // from the puller
        float ReachYd = 0.0f;       // the taunt's range (0: the puller has none)
        bool InSight = false;
        bool Ready = false;         // the taunt or a pull is ready
        uint32 LooseMs = 0;         // since the puller works on it
        float MemberPct = 0.0f;     // the health of the member it attacks, who comes along behind the puller (0: that member stays behind)
    };
    /// A member with this much health brings the creature along: the puller strikes it from the walk and never turns back.
    constexpr float TAKE_BACK_MEMBER_PCT = 60.0f;
    constexpr TakeBack TakesBack(LooseCreature const& loose)
    {
        if (loose.MemberPct >= TAKE_BACK_MEMBER_PCT)
            return TakeBack::Runs;
        if (!loose.InSight || loose.Yd > loose.ReachYd)
            return TakeBack::Turns;
        return loose.LooseMs < (loose.Ready ? TAKE_BACK_RUN_MS : TAKE_BACK_STRIKE_MS) ? TakeBack::Runs : TakeBack::Turns;
    }

    /// The heals a player gives itself, by the cast that gave them: every heal on itself within `SAME_CAST_MS` of a cast (its
    /// triggered heal, the leech of its damage) belongs to that cast, and so does every later heal of the cast's own spell (the
    /// ticks of a heal over time).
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
            double Heal = 0.0;      // the running average of a cast's heal with its ticks, health points
            double Direct = 0.0;    // the average of the heals within the cast's window
            uint32 TickCasts = 0;
            double Ticks = 0.0;     // the average of the later heals of the earlier casts
            double OpenTicks = 0.0; // the later heals of the last cast so far
        };

        void Cast(uint32 spell, uint32 nowMs)
        {
            Close();
            if (auto const row = Find(spell); row != _rows.end() && row->OpenTicks > 0.0)
            {
                row->TickCasts = std::min(row->TickCasts + 1, AVERAGE_CASTS);
                row->Ticks += (row->OpenTicks - row->Ticks) / double(row->TickCasts);
                row->OpenTicks = 0.0;
                row->Heal = row->Direct + row->Ticks;
            }
            _open = spell;
            _openMs = nowMs;
            _openHeal = 0.0;
            _casts[_nextCast++ % _casts.size()] = spell;
        }

        /// \a spell: the spell the heal is logged under, 0 when unknown.
        void Heal(double amount, uint32 nowMs, uint32 spell = 0)
        {
            if (_open && nowMs - _openMs <= SAME_CAST_MS)
            {
                _openHeal += amount;
                return;
            }
            if (!spell || std::find(_casts.begin(), _casts.end(), spell) == _casts.end())
                return;
            Close();
            auto row = Find(spell);
            if (row == _rows.end())
                row = Insert(spell);
            row->LastMs = nowMs;
            row->OpenTicks += amount;
            row->Heal = row->Direct + std::max(row->Ticks, row->OpenTicks);
        }

        /// The closed casts' rows; the cast still open counts once its heals are all in.
        std::vector<Row> const& Read(uint32 nowMs)
        {
            if (_open && nowMs - _openMs > SAME_CAST_MS)
                Close();
            return _rows;
        }

    private:
        std::vector<Row>::iterator Find(uint32 spell)
        {
            return std::find_if(_rows.begin(), _rows.end(), [spell](Row const& r) { return r.Spell == spell; });
        }

        std::vector<Row>::iterator Insert(uint32 spell)
        {
            if (_rows.size() >= ROWS_MAX)
                _rows.erase(std::min_element(_rows.begin(), _rows.end(), [](Row const& l, Row const& r) { return l.LastMs < r.LastMs; }));
            Row row;
            row.Spell = spell;
            return _rows.insert(_rows.end(), row);
        }

        void Close()
        {
            uint32 const spell = _open;
            _open = 0;
            if (!spell)
                return;
            auto row = Find(spell);
            if (row == _rows.end())
            {
                if (_openHeal <= 0.0)
                    return;
                row = Insert(spell);
            }
            row->LastMs = _openMs;
            row->Casts = std::min(row->Casts + 1, AVERAGE_CASTS);
            row->Direct += (_openHeal - row->Direct) / double(row->Casts);
            row->Heal = row->Direct + std::max(row->Ticks, row->OpenTicks);
        }

        std::vector<Row> _rows;
        std::array<uint32, 16> _casts = { };    // the last casts' spells
        std::size_t _nextCast = 0;
        uint32 _open = 0;
        uint32 _openMs = 0;
        double _openHeal = 0.0;
    };

    /// An own heal counts from this share of maximum health, percent, and only from a cast the tank has again within this time: an
    /// emergency heal is kept for an emergency.
    constexpr float OWN_HEAL_MIN_PCT = 5.0f;
    constexpr uint32 OWN_HEAL_RECOVERY_MAX_MS = 30000;
    /// How often a spell comes back: its cooldown, or the time of one charge shared by all of them (\a charges 0: no charges).
    constexpr uint32 EffectiveRecoveryMs(uint32 cooldownMs, uint32 chargeRecoveryMs, uint32 charges)
    {
        return std::max(cooldownMs, charges ? chargeRecoveryMs / charges : 0);
    }
    constexpr bool CountsAsOwnHeal(float healPct, uint32 recoveryMs)
    {
        return healPct >= OWN_HEAL_MIN_PCT && recoveryMs <= OWN_HEAL_RECOVERY_MAX_MS;
    }

    /// Where a tank takes an impact at (\a x, \a y) and strikes on: the spot no farther than \a holdYd from its centre that lies within
    /// \a reachYd of the creature at (\a foeX, \a foeY), the nearest to the centre; none when the reach ends outside.
    inline std::optional<std::pair<float, float>> SoakSpotInReach(float x, float y, float holdYd, float foeX, float foeY, float reachYd)
    {
        float const yd = std::hypot(foeX - x, foeY - y);
        float const step = yd - reachYd;
        if (step <= 0.0f)
            return std::pair(x, y);
        if (step > holdYd)
            return {};
        return std::pair(x + (foeX - x) / yd * step, y + (foeY - y) / yd * step);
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
