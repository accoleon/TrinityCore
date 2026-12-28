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

#ifndef TRINITYCORE_BOT_TANK_TOOLS_H
#define TRINITYCORE_BOT_TANK_TOOLS_H

#include "Define.h"

class Creature;
class Player;
class SpellInfo;
class Unit;

/// What a tank brings of its own, read from its rotation, its spells' data and what its casts did: the ranged ability it draws a
/// pack with, its taunt, its heals and shields, and the damage it defers.
namespace BotTankTools
{
    /// The ability the tank's rotation casts at an enemy on a gather walk (`pull_gather == 1`), the first one it knows, and its range.
    struct Tag
    {
        uint32 Spell = 0;
        float RangeYd = 0.0f;
    };
    Tag GatherTag(Player* tank);
    /// The ground strike its rotation puts at enemies on a gather walk (`cast_at` with `pull_gather == 1`), the first one it knows.
    Tag GatherArea(Player* tank);
    /// Whether its rotation strikes the creatures round it on a gather walk (a cast without a target with `pull_gather == 1`) or the ground they
    /// stand on (`GatherArea`), with an ability the tank knows.
    bool HasGatherSweep(Player* tank);
    /// Whether \a tank can cast \a spell now: ready, no global cooldown, paid for.
    bool CanCast(Player* tank, uint32 spell);
    /// The seconds after a cast of \a spell until \a tank has it back.
    float RecoverySec(Player* tank, uint32 spell);
    /// The seconds until \a tank has \a spell back: its cooldown, or its next charge with none banked. 0 when it is ready.
    float RemainingSec(Player* tank, uint32 spell);

    /// The class ability of \a bot that taunts: the one that carries `SPELL_EFFECT_ATTACK_ME` itself, else the one whose only effect is
    /// a script's dummy on a target and whose name a taunting spell shares (the script casts that spell). 0 when it knows none.
    /// World thread, at startup: the taunts' names, which are read from every spell.
    void BuildTauntNames();

    uint32 ClassTaunt(Player* bot);

    /// The spell of \a tank that pulls \a creature to it now: ready, in range and in sight, the creature neither immune to it nor held
    /// in place. 0 with none. \a cooldown: whether the global cooldown counts.
    uint32 ReadyPull(Player* tank, Creature const* creature, bool cooldown = true);
    /// Whether \a spell is one of the spells that pull a creature to their caster.
    bool IsPull(uint32 spell);
    /// How far the spells that pull a creature to \a tank reach, of those it knows and has ready; 0 with none.
    float PullRangeYd(Player* tank);

    /// Damage deferred into a pool that ticks on its bearer (Stagger): the aura that defers it, the spell of its ticks, the spell that
    /// clears a part of the pool.
    constexpr uint32 DEFER_AURA = 115069;
    constexpr uint32 DEFER_TICK_SPELL = 124255;
    constexpr uint32 DEFER_CLEAR_SPELL = 119582;
    /// Whether \a unit defers a part of its hits.
    bool DefersDamage(Unit const* unit);
    /// The damage left in \a unit's pool; 0 with none.
    int64 DeferredPool(Unit const* unit);

    /// The heal the tank can give itself now: of its casts that healed it, the largest whose spell is ready and paid for. \a Pct is of
    /// its maximum health; 0 with none, and for a tank that defers its damage (its answer is the pool it clears).
    struct OwnHeal
    {
        uint32 Spell = 0;
        float Pct = 0.0f;
        bool FromRecord = false;    // it heals from the damage taken: \a Pct is what it gives now, not the average of its last casts
    };
    OwnHeal ReadyHeal(Player* tank);

    /// Death Strike heals from the damage its bearer took in the last seconds, a record the heal uses up.
    constexpr uint32 RECORD_STRIKE = 49998;
    constexpr uint32 RECORD_HEAL = 45470;
    /// What a Death Strike pressed now gives \a tank back, percent of its maximum health, from the record that stands and with the bonuses to
    /// its healing received. 0 when it does not know it, cannot pay for it or has no victim in reach.
    float RecordHealPct(Player* tank);

    /// What is left of the absorbs \a tank put on itself, percent of its maximum health: those for physical hits only and those for
    /// every hit. None for a tank that defers its damage.
    struct OwnShield
    {
        float PhysicalPct = 0.0f;
        float AnyPct = 0.0f;
    };
    OwnShield LiveShield(Unit const* tank);

    /// A line in front of its caster that a script strikes with \a ability because of a talent, not in the ability's own data.
    struct ScriptedLine
    {
        uint32 Talent = 0;
        uint32 DamageSpell = 0;     // its range is the line's length beyond the caster's reach
    };
    /// The line \a ability strikes for \a caster; Talent 0 with none.
    ScriptedLine LineOf(Unit const* caster, uint32 ability);

    /// A band in front of its caster that an ability's own script strikes: its data holds no cone or line.
    struct ScriptedBand
    {
        uint32 DamageSpell = 0;
        float Length = 0.0f;
        float HalfWidth = 0.0f;
    };
    /// The band \a ability strikes; Length 0 with none.
    ScriptedBand BandOf(uint32 ability);
}

#endif // TRINITYCORE_BOT_TANK_TOOLS_H
