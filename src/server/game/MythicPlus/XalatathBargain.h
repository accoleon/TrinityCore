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

#ifndef TRINITYCORE_XALATATH_BARGAIN_H
#define TRINITYCORE_XALATATH_BARGAIN_H

#include "Define.h"
#include "ObjectGuid.h"
#include "Position.h"
#include <memory>
#include <string>
#include <vector>

class ChallengeModeRun;
class Creature;
class InstanceMap;
class Player;

// Xal'atath's Bargain: Ascendant (KeystoneAffix 148)
static constexpr int32 KEYSTONE_AFFIX_XALATATHS_BARGAIN_ASCENDANT = 148;
static constexpr uint32 SPELL_BARGAIN_ASCENDANT          = 461916;   // Xal'atath's cast, instant
static constexpr uint32 NPC_ORB_OF_ASCENDANCE            = 229296;
static constexpr uint32 SPELL_UNSTABLE_POWER             = 461895;   // orb: effect 0 SPELL_AURA_SCHOOL_ABSORB (Magic), effect 2 -100% speed
static constexpr uint32 SPELL_COSMIC_ASCENSION_CAST      = 461904;   // orb: 8 s cast (SpellCastTimes 170)
static constexpr uint32 SPELL_COSMIC_ASCENSION           = 461910;   // players: 2% haste, 2% movement speed per stack, 30 s
static constexpr uint32 SPELL_XALATATHS_GIFT_ASCENDANT   = 1221063;  // creatures: +5% damage done, -10% damage taken per stack, 20 s, 10 stacks

// Xal'atath's Bargain: Voidbound (KeystoneAffix 158)
static constexpr int32 KEYSTONE_AFFIX_XALATATHS_BARGAIN_VOIDBOUND = 158;
static constexpr uint32 SPELL_BARGAIN_VOIDBOUND          = 462670;   // Xal'atath's cast, instant
static constexpr uint32 NPC_VOIDBOUND_EMISSARY           = 229537;
static constexpr uint32 SPELL_VOIDBOUND_SHIELD           = 462662;   // [DNT]Shield: effect 0 SPELL_AURA_SCHOOL_ABSORB, base points 1
static constexpr uint32 SPELL_DARK_PRAYER                = 462508;   // emissary: 18 s cast (SpellCastTimes 298)
static constexpr uint32 SPELL_VOIDBINDING                = 462661;   // players: 20% versatility, 30% cooldown rate, 30 s
static constexpr uint32 SPELL_XALATATHS_GIFT_VOIDBOUND   = 1221061;  // creatures: effect 0 damage done %, effect 1 damage taken %, base points 0, 20 s

// Xal'atath's Bargain: Devour (KeystoneAffix 160)
static constexpr int32 KEYSTONE_AFFIX_XALATATHS_BARGAIN_DEVOUR = 160;
static constexpr uint32 SPELL_BARGAIN_DEVOUR             = 465051;   // Xal'atath's 4 s cast (SpellCastTimes 15)
static constexpr uint32 SPELL_DEVOURING_RIFT             = 440313;   // players: effect 0 SPELL_AURA_SCHOOL_HEAL_ABSORB, effect 2 1% max health per 1 s, 15 s
static constexpr uint32 SPELL_RIFT_ESSENCE               = 465136;   // players: 4% crit, 2% max health per stack, 5 stacks, 30 s
static constexpr uint32 SPELL_XALATATHS_GIFT_DEVOUR      = 440328;   // creatures: +10% damage done, -20% damage taken per stack, 20 s, 5 stacks

/**
 * One of the Xal'atath's Bargain affixes Ascendant, Voidbound and Devour in a keystone run.
 *
 * Every 60 s of party combat Xal'atath is summoned near a fighter and casts the bargain. The party answers it (interrupts or
 * dispels an orb, kills the emissary, dispels or heals through a rift) for a buff on every player; an unanswered bargain gives
 * the creatures in combat with the party Xal'atath's Gift. The run owns the bargain: it calls Update while the timer runs and
 * Despawn on completion and reset.
 */
class TC_GAME_API XalatathBargain
{
public:
    // the bargain of the run's affixes, nullptr when the run carries none of them
    static std::unique_ptr<XalatathBargain> Create(ChallengeModeRun const* run, InstanceMap* map);
    virtual ~XalatathBargain();

    int32 GetAffixId() const { return _affixId; }
    char const* GetName() const { return _name; }
    void Update(uint32 diff);
    // summons Xal'atath near the player (or the first fighter) and starts the bargain's cast; false when no player is found
    bool Trigger(Player* near, char const* reason);
    // GM staging: answers (succeed) the running bargain through the mechanic's own path, or leaves it to run out (fail)
    virtual std::string Stage(Player* player, bool succeed) = 0;
    virtual bool HasActive() const = 0;
    void Despawn(char const* reason);
    std::string GetDebugInfo() const;

protected:
    XalatathBargain(ChallengeModeRun const* run, InstanceMap* map, int32 affixId, char const* name, uint32 castSpellId);

    virtual void OnCastComplete(Creature* xalatath, Player* fighter) = 0;
    virtual void UpdateActive(uint32 diff) = 0;
    // removes everything the bargain summoned or applied, returns a description
    virtual std::string DespawnActive() = 0;
    virtual std::string DescribeActive() const = 0;

    std::string Prefix() const;
    // every alive player of the instance that is not a GM
    std::vector<Player*> GetPlayers() const;
    // a hostile, scaled, passive bargain creature near pos at the level of the player
    Creature* SummonBargainCreature(uint32 entry, Position const& pos, Player* levelSource) const;
    // the spell on every alive player: "<n> players: A x1, B x1"
    std::string BuffPlayers(uint32 spellId) const;
    // Xal'atath's Gift on every alive creature in combat with a player: "<n> creature(s) in combat: A x1, ..."; amounts nullptr
    // keeps the DB2 amounts
    std::string GiftCreatures(uint32 spellId, double const* amounts, uint32 effMask) const;
    Creature* GetXalatath() const;
    // the living party member whose specialization has the tank role, else fallback
    Player* FindTank(Player* fallback) const;

    ChallengeModeRun const* _run;
    InstanceMap* _map;

private:
    Creature* SummonXalatath(Player* near);
    Player* FindFighter() const;

    int32 _affixId;
    char const* _name;
    uint32 _castSpellId;
    ObjectGuid _xalatath;
    ObjectGuid _castNear;
    uint32 _combatMs;
    uint32 _castLeftMs;
    bool _casting;
    uint32 _castCount;
};

#endif // TRINITYCORE_XALATATH_BARGAIN_H
