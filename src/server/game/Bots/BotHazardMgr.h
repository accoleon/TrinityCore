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

#ifndef TRINITYCORE_BOT_HAZARD_MGR_H
#define TRINITYCORE_BOT_HAZARD_MGR_H

#include "Define.h"
#include <string>
#include <vector>

class AreaTrigger;
class AreaTriggerTemplate;
class Creature;
class Player;
class SpellInfo;
class Unit;
class WorldObject;

/// The bot framework's *ground*, *area trigger* and *frontal* hazard detector
/// (roadmap items 139 and 144).
///
/// One detector, two consumers: the quest controller
/// (`BotQuestMgr::AvoidHazards`, which owns the walking) and the in-instance
/// combat layer (`BotAI::UpdateCombatHazardAvoidance`), so a bot that is
/// *fighting* reacts to the same effects it already reacts to while questing.
/// The scan is read-only; the geometry it returns is what a caller turns into a
/// movement order.
///
/// What it can see: harmful dynamic objects (persistent area auras), creatures
/// carrying a harmful periodic-trigger aura, hostile *area triggers* the bot
/// stands inside - the modern shape of a ground effect, and the only one that
/// covers Consecration or Leymor's sprouts - and hostile front-arc spells being
/// cast at it.
///
/// What it cannot, and why it is not a gap in this code: a *persistent frontal
/// area aura*. There is no such effect in this client - every `SpellEffect.Effect`
/// value that appears in the data has a name in the core's enum, and the
/// `APPLY_AREA_AURA_*` effects that do exist (35, 65, 119, 128, 129, 143, 202,
/// 271) are `Spell::EffectUnused` in this tree, i.e. the server applies nothing
/// for a spell carrying one, so there is no live effect to detect.
namespace BotHazard
{
    // How far around the bot to look for hazards.
    constexpr float SEARCH_RANGE = 35.0f;
    // Extra clearance beyond the effect radius before the bot is "safe".
    constexpr float MARGIN = 4.0f;
    // Extra distance past the safe ring to aim for, so pathing noise / the
    // arrival tolerance cannot leave the bot still inside the effect.
    constexpr float BUFFER = 6.0f;
    // Some area spells expose a 0 radius; still treat them as small hazards.
    constexpr float MIN_RADIUS = 2.0f;
    // How far outside a front arc the escape point is aimed, on top of the
    // arc's own half angle - the caster must not have to turn for the bot to be
    // back in it.
    constexpr float CONE_MARGIN = 0.44f;        // ~25 degrees
    // The closest a front-arc escape point may sit to the caster's centre: a
    // target inside the caster's own body is hit by the cone whatever its
    // bearing (`WorldObjectSpellConeTargetCheck` bypasses the arc test there).
    constexpr float CONE_MIN_DISTANCE = 4.0f;
    // The largest area trigger the bot will step out of. Past this the trigger
    // is a room-scale zone - Leymor's awakening pull is a 100 yd sphere - whose
    // centre-based escape would be a sprint across the room rather than a step
    // aside, so the manoeuvre is refused instead of half-done. Derived from the
    // search range so "out of the effect" stays inside what the detector looks
    // at.
    constexpr float AT_MAX_RADIUS = SEARCH_RANGE - MARGIN - BUFFER;   // 25 yd

    /// One effect the bot must not stand in.
    struct Hazard
    {
        WorldObject* Source = nullptr;  // the dynamic object, or the caster
        float Radius = 0.0f;            // the effect's own radius around Source
        bool Frontal = false;           // dangerous only inside the front arc
        float HalfAngle = 0.0f;         // front arc's half width, radians
        float Facing = 0.0f;            // the arc's centre bearing (Frontal)
        uint32 SpellId = 0;             // for the caller's log line
    };

    /// A persistent area aura (dynamic object) is dangerous when its spell is
    /// hostile or deals damage. Positive ground effects (e.g. a healing circle)
    /// are ignored.
    bool IsHarmfulGroundSpell(SpellInfo const* spell);

    /// A creature is an environmental hazard when it carries a periodic-trigger
    /// aura that fires a harmful spell (burning ground, poison cloud, ...).
    /// Returns the effect radius through \a radius.
    bool GetCreatureHazardRadius(Creature* creature, float& radius);

    /// Why a live area trigger is, or is not, a ground hazard for one bot.
    enum class AreaTriggerVerdict
    {
        Hazard,         // hostile, inside, and carrying damage the data names
        ScriptedHazard, // hostile, inside, and *scripted*: the script decides its
                        // effect, so a hostile caster's trigger is treated as one
                        // (Consecration reads positive and names no damage)
        NotInside,      // the core's own shape test says the bot is outside it
        FriendlyCaster, // its caster will not attack this bot
        NotHarmful,     // nothing about it damages (a pull zone, a marker, a buff)
        RoomScale       // harmful, but far bigger than a bot can step out of
    };

    /// The verdict as a word, for a probe's own line.
    char const* GetAreaTriggerVerdictName(AreaTriggerVerdict verdict);

    /// The spell that makes an area trigger harmful, or 0. Two independent
    /// signals, because the client puts the damage in either place: the spell
    /// that *created* the trigger (stored by `AreaTrigger::Create` in
    /// `AreaTriggerData::SpellID`, 0 for a static spawn), or a template action
    /// that casts/applies a harmful spell on entering enemies (`USER_ENEMY` /
    /// `USER_ANY`). A positive zone - a healing circle, a teleport pad - carries
    /// neither.
    uint32 GetHarmfulAreaTriggerSpell(uint32 creatingSpellId, AreaTriggerTemplate const* templ);

    /// `bot`'s verdict on one live area trigger. The three questions the core
    /// can answer are asked of the core, not re-derived here:
    ///   * "is the bot inside it" - `AreaTrigger::UpdateTargetList` already ran
    ///     every shape (sphere, box, polygon, cylinder, disk, bounded plane)
    ///     plus the template's conditions and action-set filters and recorded
    ///     the units that passed;
    ///   * "is the caster hostile to this bot" - `Unit::IsValidAttackTarget`,
    ///     the same call the trigger's own actions use;
    ///   * "does it damage" - the creating spell (`AreaTrigger::GetSpellId`) or
    ///     a template CAST/ADDAURA on enemies that damages; when neither says so
    ///     but the trigger runs a script and its caster is hostile, the verdict
    ///     is `ScriptedHazard`, because a script's damage is not in the data at
    ///     all (Consecration: `areatrigger_pal_consecration` applies its debuff
    ///     and its periodic damage from C++, 147 of the 379 create-properties
    ///     rows carry such a script).
    /// \a radius receives the trigger's bounding radius and \a harmfulSpellId
    /// the spell that makes it harmful (0 for a `ScriptedHazard`, where the
    /// trigger's own creating spell is reported instead), both for the caller's
    /// own line.
    AreaTriggerVerdict ClassifyAreaTrigger(AreaTrigger* areaTrigger, Player* bot, float& radius, uint32& harmfulSpellId);

    /// A spell the unit is casting or channelling *right now* whose targets are
    /// a cone: dangerous only inside its front arc at \a radius. The arc's angle
    /// is the spell's own `ConeAngle` (a client-data field, defaulted by the
    /// core to 90 degrees for a cone-targeted spell that carries none).
    /// @return true and fills \a radius and the arc's half angle in radians.
    bool GetUnitConeGeometry(Unit* caster, float& radius, float& halfAngle);

    /// Every hazard near `bot`: harmful dynamic objects, creatures carrying a
    /// harmful periodic-trigger aura, hostile area triggers the bot stands
    /// inside, a harmful ground aura already on the bot, and hostile front-arc
    /// spells being cast at it. The caller filters what it must not flee (the
    /// quest layer's incomplete objective, its own victim).
    std::vector<Hazard> Collect(Player* bot, float searchRange);

    /// The hazard `bot` is most deeply inside of, or nullptr. A front-arc hazard
    /// only counts while the bot is inside the arc; `margin` is the clearance
    /// past a radius at which an effect no longer counts at all.
    /// \a clearance is filled with distance - radius (negative when inside).
    Hazard const* Worst(Player* bot, std::vector<Hazard> const& hazards, float margin, float& clearance);

    /// Whether a hazard the bot is *already* reacting to still justifies the
    /// manoeuvre. A ground effect does while the bot is still inside it; a front
    /// arc does for as long as the caster is *holding* the cast, because the bot
    /// is out of the arc precisely because it stepped out - reading that as
    /// "safe" would hand the tick back to the assist, which walks the bot
    /// straight back in and makes it hover on the arc's edge for the whole cast.
    bool StillThreatens(Player* bot, Hazard const& hazard, float margin);

    /// Where to stand to leave `hazard`: straight away from a ground effect's
    /// centre, or sideways out of a front arc (which keeps the bot next to the
    /// fight instead of kiting it out of range - a cone is an angle, not a
    /// radius, so staying inside the radius but outside the arc is safe).
    bool GetEscapePoint(Player* bot, Hazard const& hazard, float margin, float buffer, float& x, float& y);

    /// The client's English name of `spellId`, or an empty string - for the
    /// caller's own log line.
    std::string GetSpellName(uint32 spellId);

    /// The name to print for a hazard's own source. Creatures and game objects
    /// are named from client data; an area trigger is not, so its mechanic's
    /// spell name stands in for it (`'Ley-Line Sprout'`), which is what a reader
    /// recognises.
    std::string GetSourceName(Hazard const& hazard);
}

#endif // TRINITYCORE_BOT_HAZARD_MGR_H
