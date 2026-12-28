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

#ifndef TRINITYCORE_BOT_THREAT_PICTURES_H
#define TRINITYCORE_BOT_THREAT_PICTURES_H

#include "BotThreatPicture.h"
#include <vector>

class BotInstanceController;
class Creature;
class InstanceMap;
class Player;
class SpellInfo;
class Unit;

/// The hits of a member's last casts, summed until each is learned (`BotThreatPictures::NoteHit`).
struct BotThreatCast
{
    uint32 Spec = 0;
    uint32 Spell = 0;
    ObjectGuid Target;
    uint32 LandMs = 0;                  // when it lands
    float Power = 1.0f;                 // the member's attack or spell power, the higher
    float OnTarget = 0.0f;
    float Beside = 0.0f;                // the most one other creature took
    ObjectGuid BesideGuid;
    float BesideNow = 0.0f;
    float BesideYd = 0.0f;              // how far from the target the farthest other creature stood
};

/// The strikes of a member that no cast of the moment set off: ground it laid, a weapon's proc, an effect that still runs.
struct BotThreatRunning
{
    float Most = 0.0f;                  // the hardest of the last ones
    uint32 AtMs = 0;                    // the last one (0: none)
    // The swing of the moment: both weapons, a second blow and the procs they set off strike its target at once.
    ObjectGuid SwingAt;
    float Swing = 0.0f;
    uint32 SwingMs = 0;
};

/// Fills the threat picture of each run (`BotThreatPicture::Picture`, `Run::Threat`) once an update and answers from it, on the map's thread.
class BotThreatPictures
{
public:
    static void Build(BotInstanceController& controller, InstanceMap* map);
    /// World thread, at startup: the damage spells by class family and name, which are read from every spell.
    static void BuildDamageNames();

    /// Whether a run's picture covers \a bot: a member of a run whose tank lives, itself no tank.
    static bool Covers(Player* bot);
    /// Whether \a bot may cast \a info at \a target, by what it adds there and on the creatures its procs and script strikes reach beside it. Writes the refusal.
    static bool CastAllowed(Player* bot, Unit* target, SpellInfo const* info);
    /// Whether an area of \a bot may strike \a creatures of the fight.
    static bool AreaAllowed(Player* bot, std::vector<Creature*> const& creatures, uint32 spellId, char const* kind, bool log);
    /// Whether the lightest strike of \a bot turns \a target on it. \a held: it is kept off it now, and goes back once there is room for two.
    static bool Holds(Player* bot, Unit* target, bool held);
    /// The creature \a bot strikes in the meantime: in its reach and sight, with the most room. Null for none.
    static Unit* Instead(Player* bot, Unit* except);
    /// The blows, of the healer's health, of the creatures on the tank that a heal of \a amount turns on \a healer.
    static float HealTurns(Player* healer, float amount, uint32& creatures);
    /// What members keep back from \a unit until the tank has more threat on it, and whether it is a priority target the tank does not hold.
    static BotThreatPicture::Claim ClaimOf(Player* tank, Unit* unit);
    /// Whether a strike of the tank has landed on \a unit since it joined. A taunt, the tank's heals and its power gains leave threat without one.
    static bool TankStruck(Player* tank, Unit const* unit);

    /// The creatures on their way to the tank that will stand within \a radius of a spot the tank stands in: what is laid there strikes them as they come.
    static std::vector<Creature*> Arriving(Player* bot, float x, float y, float radius);
    /// Whether effects of \a bot that go on without a cast have struck lately.
    static bool Runs(Player const* bot);

    /// \a bot is about to cast, or has \a begun: the hits of an instant land before the cast call returns.
    static void NoteCast(Player* bot, Unit* target, SpellInfo const* info, bool begun);
    /// A direct hit of \a bot, no pet's and no periodic one. \a swing: of its weapon, not of a spell.
    static void NoteHit(Player* bot, Unit const* victim, float amount, bool swing);
};

#endif
