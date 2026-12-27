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

#ifndef TRINITY_SUBTLETY_RULES_H
#define TRINITY_SUBTLETY_RULES_H

#include "Define.h"
#include <algorithm>
#include <cmath>

/// The arithmetic of the Subtlety Rogue's scripted mechanics (SimulationCraft midnight sc_rogue.cpp, 12.1 client data).
namespace SubtletyRules
{
    /// Shadow Techniques 196912: the third white hit since the last one that stored a combo point stores one, the second does in
    /// half of the cases; with Shadowcraft in Shadow Dance the second always does.
    constexpr bool StoresComboPoint(uint32 whiteHits, bool shadowcraft, bool coin)
    {
        return whiteHits >= (shadowcraft ? 2u : 3u) || (whiteHits == 2 && coin);
    }

    /// How many stored combo points an attack takes: as many as the bar has room for.
    constexpr int32 StoredPointsTaken(int32 stored, int32 comboPoints, int32 maxComboPoints)
    {
        return std::clamp(maxComboPoints - comboPoints, 0, std::max(stored, 0));
    }

    /// How many combo points Shadow Techniques stores again after an attack took \a taken of them: one, however many it took, also in
    /// Shadow Dance. The client data does not say it; logged keys show it on every take.
    constexpr int32 StoredPointsAfterTake(int32 taken)
    {
        return taken > 0 ? 1 : 0;
    }

    /// Black Powder for the combo points spent: Potent Powder adds a share of the mastery's finisher bonus from minPoints on.
    constexpr float BlackPowderFactor(int32 comboPoints, float masteryPct, float potentPowderPct, int32 minPoints)
    {
        float const factor = float(std::max(comboPoints, 1));
        return potentPowderPct > 0.0f && comboPoints >= minPoints ? factor * (1.0f + masteryPct * potentPowderPct / 10000.0f) : factor;
    }

    /// Secret Technique: the finisher's target takes the full hit, the others otherPct of it. The rogue's own hit and the Ancient
    /// Arts clone's lose on the others by the square root rule beyond the limit, which counts the finisher's target.
    inline float SecretTechniqueShare(bool primary, uint32 targets, float otherPct, int32 limit)
    {
        if (primary)
            return 1.0f;
        float share = otherPct / 100.0f;
        if (limit > 1 && targets > uint32(limit - 1))
            share *= std::sqrt(float(limit - 1) / float(std::min(targets, 20u)));
        return share;
    }

    /// The chance of a tick of Goremaw's Bite 426593 to be critical, far below the rogue's own. No source names it: the value is fitted to
    /// logged keys.
    constexpr float GoremawsBiteTickCritPct = 11.5f;

    /// What a Shadow Clone's Eviscerate deals more per combo point when it repeats Coup de Grace. No source names it: the value is
    /// fitted to logged keys, in which the ratio is the same at every combo point count and with a supercharged one.
    constexpr float CoupDeGraceCloneFactor = 1.3f;

    /// Lingering Shadow 385960: the stacks left after a number of its one second ticks.
    inline int32 LingeringStacks(uint32 ticks, int32 maxStacks, uint32 seconds)
    {
        if (!seconds || ticks >= seconds)
            return 0;
        return std::max(0, int32(std::ceil(float(maxStacks) - float(maxStacks) / float(seconds) * float(ticks))) - 1);
    }
}

#endif // TRINITY_SUBTLETY_RULES_H
