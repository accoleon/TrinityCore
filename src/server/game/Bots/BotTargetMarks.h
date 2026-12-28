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

#ifndef TRINITYCORE_BOT_TARGET_MARKS_H
#define TRINITYCORE_BOT_TARGET_MARKS_H

#include "Define.h"
#include <cstddef>

class Player;
class Unit;

/// The debuffs of its own a damage dealer loses something of by striking another creature, and what they count in the choice of its target. The
/// kill order goes first everywhere: a kill-first creature, one whose death ends a hazard, one the guide names. Among the others a dealer
/// stays with the creature that carries its marks, and picks that one before an unmarked one.
namespace BotTargetMarks
{
    /// A mark that works through the strikes on its bearer (a splash of them, more damage taken from the member) is lost to every strike on another creature.
    constexpr uint32 STRIKES = 4;
    /// A bleed or another damage over time ticks on wherever the member strikes; on a creature without it the member has to put it up first.
    constexpr uint32 TICKS = 1;

    struct Mark
    {
        uint32 Spec = 0;                // `ChrSpecialization`
        uint32 Aura = 0;
        uint32 Worth = 0;
    };

    /// The marks of a specialization together count less than one that takes strikes when they only tick.
    inline constexpr Mark MARKS[] =
    {
        { 71, 208086, STRIKES },        // Colossus Smash
        { 71, 447513, STRIKES },        // Wrecked
        { 71, 388539, TICKS },          // Rend
        { 71, 262115, TICKS },          // Deep Wounds
        { 103, 1079, TICKS },           // Rip
        { 103, 155722, TICKS },         // Rake
        { 258, 335467, TICKS },         // Shadow Word: Madness
        { 258, 34914, TICKS },          // Vampiric Touch
        { 259, 457129, STRIKES },       // Deathstalker's Mark
        { 259, 421976, STRIKES },       // Caustic Spatter
        { 259, 385627, STRIKES },       // Kingsbane
        { 259, 360194, STRIKES },       // Deathmark
        { 259, 319504, STRIKES },       // Shiv
        { 259, 1943, TICKS },           // Rupture
        { 259, 703, TICKS },            // Garrote
        { 260, 441224, STRIKES },       // Fazed
        { 261, 457129, STRIKES },       // Deathstalker's Mark
        { 261, 441224, STRIKES },       // Fazed
        { 261, 316220, STRIKES },       // Find Weakness
        { 262, 197209, STRIKES },       // Lightning Rod
        { 262, 188389, TICKS },         // Flame Shock
        { 577, 320338, STRIKES },       // Essence Break
        { 577, 442624, STRIKES },       // Reaver's Mark
        { 577, 391191, STRIKES }        // Burning Wound
    };

    /// A mark that ends within this is as good as gone: the member's next strikes put up a new one wherever it is.
    constexpr int32 LEFT_MS = 1500;

    /// More than any marks count: an enemy the kill order wants before every marked one.
    constexpr uint32 BEFORE_ALL = 1000;

    constexpr bool TakesStrikes(uint32 marks) { return marks >= STRIKES; }

    /// The specializations whose damage in a pack is mostly what they do round the creature they strike: they pick the one with the most others near it.
    constexpr bool StrikesArea(uint32 spec)
    {
        return spec == 103 || spec == 258 || spec == 259 || spec == 260 || spec == 261 || spec == 262 || spec == 577;
    }

    /// Between two creatures' centres, as `BotPriorityEnemy::CLEAVE_YARDS`.
    constexpr float CLEAVE_YARDS = 8.0f;

    /// \a beside of \a all creatures in quarters: a pack shifts by a step all the time, and one creature more is no better place.
    constexpr uint32 CleaveQuarters(std::size_t beside, std::size_t all) { return all ? uint32(beside * 4 / all) : 0; }

    /// `CleaveQuarters` of the creatures of \a pack round \a creature.
    template <class Pack, class Who>
    uint32 CleaveOf(Who const* creature, Pack const& pack)
    {
        std::size_t beside = 0;
        for (auto const* const other : pack)
            if (creature->GetExactDist2d(other) <= CLEAVE_YARDS)
                ++beside;
        return CleaveQuarters(beside, pack.size());
    }

    /// The creature a dealer has its marks on, and the one the party's order has it go to.
    struct KeepView
    {
        uint32 Marks = 0;
        uint32 WantedMarks = 0;
        bool Presses = false;           // the other one comes before it in the kill order (`BotPriorityEnemy::Presses`)
        float ApartYd = 0.0f;           // between the two
    };

    /// Whether the dealer stays: each stands in the cleave on the other, so both go on losing health whichever it strikes.
    constexpr bool Keeps(KeepView const& view)
    {
        return view.Marks > view.WantedMarks && !view.Presses && view.ApartYd <= CLEAVE_YARDS;
    }

    /// What the marks of \a bot on \a unit count together, 0 for none.
    TC_GAME_API uint32 On(Player const* bot, Unit const* unit);
}

#endif // TRINITYCORE_BOT_TARGET_MARKS_H
