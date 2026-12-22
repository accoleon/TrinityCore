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
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef TRINITYCORE_BOT_LEARNED_DAMAGE_H
#define TRINITYCORE_BOT_LEARNED_DAMAGE_H

/// A damage amount kept without the keystone's share: what it is with the caster at a damage factor of 1
/// (`ChallengeModeRun::GetDamageFactor`), and the part of it that grows with that factor. One amount learned at any keystone
/// level reads right at every other.
struct BotLearnedDamage
{
    double Total = 0.0;
    double Scaled = 0.0;

    /// A hit of \a amount dealt at \a factor; \a scaled: the factor is in it (`ChallengeModeRun::IsDamageScaled`).
    static BotLearnedDamage FromHit(double amount, double factor, bool scaled)
    {
        if (!scaled || factor <= 0.0)
            return { amount, 0.0 };
        return { amount / factor, amount / factor };
    }

    BotLearnedDamage& operator+=(BotLearnedDamage const& hit)
    {
        Total += hit.Total;
        Scaled += hit.Scaled;
        return *this;
    }

    /// Moves the average toward \a sample by 1 / \a weight.
    void Average(BotLearnedDamage const& sample, double weight)
    {
        Total += (sample.Total - Total) / weight;
        Scaled += (sample.Scaled - Scaled) / weight;
    }

    /// The damage from a caster at \a factor.
    double At(double factor) const { return Total + Scaled * (factor - 1.0); }
};

#endif
