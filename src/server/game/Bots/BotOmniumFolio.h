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

#ifndef TRINITYCORE_BOT_OMNIUM_FOLIO_H
#define TRINITYCORE_BOT_OMNIUM_FOLIO_H

#include "Define.h"
#include <string>
#include <vector>

class Player;

/// The Omnium Folio runes a bot carries: one rune per Folio tier, learned as passive spells.
namespace BotOmniumFolio
{
    /// Every rune spell, in tier order.
    std::vector<uint32> const& AllRunes();

    /// The Folio tier (1-7) of a rune spell, 0 when the spell is not a rune.
    uint32 TierOf(uint32 spellId);

    /// The default build of a specialization: Core Rune, tier 2, Lingering, stat rune, capstone, Empowerment, Critical Mass.
    std::vector<uint32> DefaultBuild(uint32 specId);

    /// Learns exactly `runes` and unlearns every other rune. `owned`: the build was set by a stage file and the
    /// default build no longer replaces it. Returns a one-line summary.
    std::string ApplyBuild(Player* bot, std::vector<uint32> const& runes, bool owned);

    /// The AI tick: a bot at the Folio level whose build was not set by a stage file carries its spec's default
    /// build (`Bot.OmniumFolio.DefaultBuild`); applied out of combat, re-checked after a spec change.
    void Ensure(Player* bot);
}

#endif
