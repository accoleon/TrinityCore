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

#ifndef TRINITYCORE_BOT_OUTPUT_MODEL_H
#define TRINITYCORE_BOT_OUTPUT_MODEL_H

#include "Define.h"
#include <map>
#include <shared_mutex>
#include <string>
#include <vector>

class Player;

/// The bots' learned output per second before a pull: single-target damage (`bot_dps_model`), a healer's effective
/// healing with its overheal share and mana (`bot_heal_model`), and the measured cost of a walking add's rite
/// (`bot_rite_model`). The rows are fitted offline (tools/dps-model) from our bots' recorded boss pulls.
///
/// A row's rate is `coef_a + coef_b * clamp(x, x_min, x_max)`, never below 0: x is the bot's average equipped item
/// level (`x_kind` ilvl) or its spec's primary stat (`primary`), clamped to the range the fit saw. A row of the bot's
/// talent build overrides the spec-wide row (`build_key` '*') inside its own range; outside it the spec-wide row's
/// slope carries the build row's rate on (a build row fitted at one item level has no slope of its own). A spec with no
/// row counts the median of its role's spec-wide rows at the bot's x.
namespace BotOutputModel
{
    enum class Role : uint8 { Tank, Healer, Damage, Count };

    struct Row
    {
        uint32 Spec = 0;
        std::string Build;              // "*": the spec-wide fit
        bool Primary = false;           // x is the primary stat, else the average equipped item level
        double A = 0.0;
        double B = 0.0;
        double XMin = 0.0;
        double XMax = 0.0;
        uint32 N = 0;
        uint32 Pulls = 0;
        double Spread = 0.0;            // the residual standard deviation, per second
        // Healing rows only (negative: the fit's rows carried none).
        double Overheal = 0.0;
        double ManaSpentPerSec = -1.0;
        double ManaPerHeal = -1.0;
        double ManaRegenPerSec = -1.0;
        double ManaStart = -1.0;

        double RateAt(double x) const;
    };

    struct Projection
    {
        Row Fit;                        // the row read (a copy: a reload replaces the table)
        bool HasRow = false;            // false: the role's median, or nothing
        double Rate = 0.0;              // per second (healing: effective)
        double Spread = 0.0;
        double X = 0.0;                 // the x the row read (before the clamp)
        char const* Source = "none";    // build / spec / role / none
    };

    struct RiteRow
    {
        uint32 Spell = 0;
        double PerStackPerSec = 0.0;    // raid damage a second one active stack adds
        double Burst = 0.0;             // raid damage of one rite's direct hit
        double DotSec = 0.0;
        double Players = 0.0;           // the raid size the totals were measured at
        uint32 Pulls = 0;
    };

    /// One metric's rows and the role presence factors (the share of a pull a role's output counts for).
    class Table
    {
    public:
        void Clear();
        void Add(Row row, Role role);
        void SetPresence(Role role, double presence);
        double Presence(Role role) const;
        std::size_t Size() const { return _rows.size(); }

        /// \a spec's projection on \a build ("" or unknown: the spec-wide row) at item level \a ilvl and primary stat
        /// \a primary, as described on the namespace.
        Projection Project(uint32 spec, std::string const& build, Role role, double ilvl, double primary) const;

    private:
        struct Entry { Row Fit; Role SpecRole; };
        std::vector<Entry> _rows;
        double _presence[size_t(Role::Count)] = { 1.0, 1.0, 1.0 };
    };

    /// The healing a healer holds over \a horizonSec, a share of its projected gross rate: 1 while its mana lasts at
    /// the row's spend net of regeneration (from \a manaNow), after that only its regeneration's worth.
    double ManaShareOverHorizon(Row const& row, double manaNow, double horizonSec);

    /// The walking adds' rites over a projected fight: the events (seconds from now) each add a stack that lasts
    /// \a dotSec (a new one refreshes it, up to \a maxStacks).
    struct RiteLoad
    {
        uint32 Events = 0;              // the rites before the horizon
        double MeanStacks = 0.0;        // the active stacks, averaged over the horizon
        uint32 MaxStacks = 0;
    };
    RiteLoad LoadOfRites(std::vector<float> events, double horizonSec, double dotSec, uint32 maxStacks);

    /// The tables loaded at startup and by `.bots controller model reload`.
    class Store
    {
    public:
        static Store* instance();

        void Load();
        /// The bot's damage (healing) projection with its talent build and stats.
        Projection Damage(Player const* bot) const;
        Projection Healing(Player const* bot) const;
        double DamagePresence(Player const* bot) const;
        bool Rite(uint32 spell, RiteRow& out) const;
        std::size_t DamageRows() const;
        std::size_t HealingRows() const;
        std::size_t RiteRows() const;

        static Role RoleOf(uint32 spec);
        static Role RoleOf(Player const* bot);
        /// The bot's talent build key as tools/dps-model names it ("" for the spec's own build).
        static std::string BuildKeyOf(Player const* bot);

    private:
        mutable std::shared_mutex _lock;
        Table _damage;
        Table _healing;
        std::map<uint32, RiteRow> _rites;
    };
}

#define sBotOutputModel BotOutputModel::Store::instance()

#endif // TRINITYCORE_BOT_OUTPUT_MODEL_H
