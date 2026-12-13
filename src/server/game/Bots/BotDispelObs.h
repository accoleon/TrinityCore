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

#ifndef TRINITYCORE_BOT_DISPEL_OBS_H
#define TRINITYCORE_BOT_DISPEL_OBS_H

#include "Define.h"
#include "ObjectGuid.h"
#include <vector>

class Aura;
class Player;
class Unit;

/// The dispel record: one event row per dispellable harmful aura application (Magic, Curse, Poison, Disease) on a
/// player whose party holds a bot, one per dispel cast that reaches the unit and one for the application's end.
///
/// `Combat.dispel.applied`: `app` (the application's id, one sequence), `target`, `target_guid`, `aura`, `aura_name`,
/// `caster`, `caster_entry`, `dispel_type`, `duration_ms`, `applied_ms` (the game clock).
/// `Combat.dispel.cast`: `app` (0: no application found), `dispeller`, `dispeller_guid`, `spell`, `target`,
/// `target_guid`, `aura`, `result` (removed / resisted / nothing), `order_id` (0: none), `since_applied_ms`, and on
/// `nothing` the target's last ended application (`last_end_app`, `last_end_aura`, `last_end_why`, `last_end_ago_ms`).
/// `Combat.dispel.ended`: `app`, `target`, `target_guid`, `aura`, `why` (dispel / expire / death / other), `mode`,
/// `age_ms` (from the application).
namespace BotDispelObs
{
    /// One aura a dispel cast tried: \a removed false is a failed roll.
    struct Attempt
    {
        uint32 Aura = 0;
        ObjectGuid AuraCaster;
        bool Removed = false;
        uint64 App = 0;                 // the application's id, read when the effect ran (0: not one the record follows)
        uint32 AppliedMs = 0;
    };

    void OnApply(Player* target, Aura const* aura);
    void OnRemove(Player* target, Aura const* aura, uint8 removeMode);
    /// One dispel effect of \a dispeller's \a spell reached \a target and tried \a attempts; the cast's record is written
    /// with the last of its dispel effects (\a lastEffect): one row per aura tried, or one `nothing` row when no effect of
    /// the cast tried any.
    void OnDispel(Unit* dispeller, uint32 spell, Unit* target, std::vector<Attempt> const& attempts, ObjectGuid castId, bool lastEffect, bool triggered);
}

#endif // TRINITYCORE_BOT_DISPEL_OBS_H
