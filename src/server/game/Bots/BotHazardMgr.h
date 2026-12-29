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
#include "ObjectDefines.h"
#include "ObjectGuid.h"
#include <G3D/Vector3.h>
#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class AreaTrigger;
class AreaTriggerTemplate;
class Creature;
class Player;
class Spell;
class SpellInfo;
class Unit;
class WorldObject;
struct Position;

/// The bot framework's *ground*, *area trigger* and *frontal* hazard detector
///.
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
    // How much farther than the search range the creature scan looks for a front-arc caster: an arc's
    // radius (50 yd for some boss slams) reaches a bot standing past the search range from its caster.
    constexpr float CONE_EXTRA_REACH = 25.0f;
    // Extra clearance beyond the effect radius before the bot is "safe".
    constexpr float MARGIN = 4.0f;
    // Extra distance past the safe ring to aim for, so pathing noise / the
    // arrival tolerance cannot leave the bot still inside the effect.
    constexpr float BUFFER = 6.0f;
    // Some area spells expose a 0 radius; still treat them as small hazards.
    constexpr float MIN_RADIUS = 2.0f;
    /// A creature's periodic triggered area at least this wide is raid-wide damage, not a shape to leave.
    constexpr float ROOM_WIDE_RADIUS = 40.0f;
    // The closest a front-arc escape point may sit to the caster's centre: a
    // target inside the caster's own body is hit by the cone whatever its
    // bearing (`WorldObjectSpellConeTargetCheck` bypasses the arc test there).
    constexpr float CONE_MIN_DISTANCE = 4.0f;

    /// The nearest point out of a front arc for a unit \a distance from the caster and \a offRad (0 to pi) off the arc's middle: where
    /// it meets the arc's side edge \a halfRad when it walks square to it, \a clearYd past the edge. Along and across are yards
    /// from the caster on that edge and out from it. It is nearer the caster than the unit is, never within `CONE_MIN_DISTANCE`.
    struct ConeExit { float Along = 0.0f; float Across = 0.0f; };
    inline ConeExit NearestConeExit(float distance, float offRad, float halfRad, float clearYd)
    {
        return { std::max(CONE_MIN_DISTANCE, distance * std::cos(std::max(0.0f, halfRad - offRad))), clearYd };
    }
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
        bool Inside = true;             // an area trigger the bot is NOT inside is only a shape to avoid
                                        // (`CollectShared`); `Collect` never reports one
        uint32 TriggerSpellId = 0;      // a `bot_hazard_spell_area` cast row: the cast in progress (SpellId is its area spell)
        uint32 ReachEntry = 0;          // a `bot_hazard_creature_reach` row: the creature's entry (Radius is its reach)
        uint32 AuraSpellId = 0;         // a creature's periodic-trigger aura: the aura (for the log line)
        uint32 AuraTriggerSpellId = 0;  // ... and the harmful spell it fires
        // A `cast_spots` row: the area lands at a fixed point (PointX, PointY), not around Source (still the caster,
        // for its name and hostility). Spot tells the points of one caster apart (unique per snapshot spot).
        bool HasPoint = false;
        float PointX = 0.0f;
        float PointY = 0.0f;
        uint32 Spot = 0;
        bool FromCentre = false;        // Radius runs from the source's centre, its combat reach not added: an area spell that
                                        // lands around the caster's position, a `from_centre` creature reach row
        float HalfWidth = 0.0f;         // > 0: a line, not an arc (Frontal): Radius long and 2 * HalfWidth wide from Source along Facing
        // A sweeping beam (`NotePendingSweep`): the front arc above is the part still to be swept. Turn: +1 counter-clockwise,
        // -1 clockwise, 0 for every other hazard; the rest are its start bearing, turn rate (radians a second), whole turn,
        // beam half angle, the beam's half width in yards (0: an arc of SweepBeamHalf), how far it has turned and how long
        // it still stands at its start.
        float Turn = 0.0f;
        float SweepStart = 0.0f;
        float SweepRate = 0.0f;
        float SweepTotal = 0.0f;
        float SweepBeamHalf = 0.0f;
        float SweepBeamHalfWidth = 0.0f;
        float SweepProgress = 0.0f;
        uint32 SweepStartsInMs = 0;
        int64 LandsAtMs = 0;            // a scripted impact announced before it lands (`NotePendingImpact`): when it lands
                                        // (GameTime ms); 0 for every other hazard
        int64 StrikesAtMs = 0;          // when an area at a point strikes: `LandsAtMs`, or the end of the cast that stored the
                                        // spot (a cast_spots row); 0 for every other hazard
        int64 StrikesByMs = 0;          // the latest that strike may come: past `StrikesAtMs` while it is late (`StrikeDelay`)
        int64 CastEndsAtMs = 0;         // a creature's cast that ends in an area round it: when it does; 0 for every other hazard
        // A scripted impact whose ground the fight leaves for another part of the floor (`NotePendingImpact` with a toward
        // point): the escape out of it goes toward (TowardX, TowardY), never away from it.
        bool HasToward = false;
        float TowardX = 0.0f;
        float TowardY = 0.0f;
        // An area trigger travelling a spline path (a wave rolling across the ground): the unit vector of its travel,
        // its speed in yards a second and the yards it still travels. It reaches a spot ahead of it later, so the way out
        // is sideways off its path, not straight ahead of it.
        bool Moving = false;
        float MoveDirX = 0.0f;
        float MoveDirY = 0.0f;
        float MoveSpeed = 0.0f;
        float MoveLeftYd = 0.0f;
        // A wandering creature: a bot in its way within this long is as good as in it (0: only a bot in it is).
        uint32 AheadMs = 0;
        bool Wanders = false;           // a creature whose reach row counts while it moves, standing or walking now
        /// A hazard a data row names (a spell-area cast row or a creature reach row).
        bool IsDataRow() const { return TriggerSpellId != 0 || ReachEntry != 0; }
        /// What the source's body adds to Radius: its combat reach, nothing for a point or a centre-measured hazard.
        float SourceReach() const;
        /// Whether two hazards are the same effect: the same source and, for a point hazard, the same spot.
        bool SameAs(ObjectGuid const& source, uint32 spot) const;
    };

    /// The hazard's centre: its point, or its source's position.
    void GetCentre(Hazard const& hazard, float& x, float& y);

    /// The distance `Worst` measures: `WorldObject::GetDistance` to the source (both combat reaches off), or for a
    /// point hazard (or one measured from its source's centre) the 2D distance to it less the bot's own combat reach.
    float GetHazardDistance(Player* bot, Hazard const& hazard);

    /// A persistent area aura (dynamic object) is dangerous when its spell is
    /// hostile or deals damage. Positive ground effects (e.g. a healing circle)
    /// are ignored.
    bool IsHarmfulGroundSpell(SpellInfo const* spell);

    /// A creature is an environmental hazard when it carries a periodic-trigger
    /// aura that fires a harmful spell (burning ground, poison cloud, ...).
    /// Returns the effect radius through \a radius, and the aura and its triggered spell through the optional
    /// \a auraSpellId and \a triggerSpellId. An aura cast by an enemy of the creature is never its hazard.
    bool GetCreatureHazardRadius(Creature* creature, float& radius, uint32* auraSpellId = nullptr, uint32* triggerSpellId = nullptr);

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

    /// Whether \a source belongs to a player (itself, its pet, its guardian) that cannot attack \a reference now, a player or a
    /// player's unit: no fight between players, a sanctuary, the same side. False when no player stands behind one of them, and in a dungeon.
    bool PlayerSideCannotHurt(WorldObject const* source, Unit const* reference, SpellInfo const* spell);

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

    /// The harm + hostility half of `ClassifyAreaTrigger`, the part that is the same for every party bot
    /// (never `NotInside`). `reference` is the unit the caster's hostility is asked about.
    AreaTriggerVerdict ClassifyAreaTriggerHarm(AreaTrigger* areaTrigger, Unit* reference, float& radius, uint32& harmfulSpellId);

    /// A spell the unit is casting or channelling *right now* whose targets are
    /// a cone: dangerous only inside its front arc at \a radius. The arc's angle
    /// is the spell's own `ConeAngle` (a client-data field, defaulted by the
    /// core to 90 degrees for a cone-targeted spell that carries none).
    /// @return true and fills \a radius and the arc's half angle in radians.
    bool GetUnitConeGeometry(Unit* caster, float& radius, float& halfAngle);

    /// The area `bot`'s fight is held in: an area trigger that blocks targeting across its edge (the units inside carry its
    /// caster's SPELL_AURA_INTERFERE_ENEMY_TARGETING / SPELL_AURA_INTERFERE_ALL_TARGETING aura) and holds the bot's victim, or
    /// with no victim its party tank's; the party's healer's first of all the one most of its patients stand in; else the area round the creature whose death ends the instance's hazard (`BotShelterOrders::EnderArea`). Outside it the bot has no target, so whatever it costs to stand in, it is no hazard
    /// for the bot (`Collect` and `CollectShared` leave it out). Null when there is none.
    AreaTrigger const* GetFightArea(Player const* bot);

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

    /// How long ahead the path of a moving hazard counts: a spot it reaches within this time is in its way.
    constexpr uint32 MOVING_PATH_HORIZON_MS = 3000;

    /// Whether (x, y) lies on the ground a moving hazard (`Hazard::Moving`) covers from now until `horizonMs` from
    /// now (or its path's end): within its radius plus `reach` across its line of travel, from `reach` behind its centre
    /// to where it will be.
    bool InMovingPath(Hazard const& hazard, float x, float y, float reach, uint32 horizonMs);

    /// A creature that wanders counts for a bot in its way this long before it gets there (`Hazard::AheadMs`), and for this
    /// much longer once the bot steps aside.
    constexpr uint32 MOVING_CREATURE_AHEAD_MS = 1500;
    constexpr uint32 MOVING_CREATURE_KEEP_MS = 500;

    /// A wandering creature with at most this far left to go stays about where it is: a walk goes round it instead of
    /// waiting for it to pass.
    constexpr float WANDER_STAY_YD = 6.0f;

    /// Whether \a hazard is a wandering creature that stays about where it is.
    inline bool StaysAbout(Hazard const& hazard) { return hazard.Wanders && (!hazard.Moving || hazard.MoveLeftYd <= WANDER_STAY_YD); }

    /// \a hazards without the wandering creatures that stay about where they are.
    std::vector<Hazard> WithoutStayers(std::vector<Hazard> hazards);

    /// The straight line of travel from a point to (\a toX, \a toY).
    struct TravelLine
    {
        bool Moving = false;        // it has more than half a yard to go
        float DirX = 0.0f;
        float DirY = 0.0f;
        float LeftYd = 0.0f;
    };
    inline TravelLine TravelTo(float fromX, float fromY, float toX, float toY)
    {
        TravelLine line;
        float const dx = toX - fromX;
        float const dy = toY - fromY;
        line.LeftYd = std::hypot(dx, dy);
        if (line.LeftYd < 0.5f)
            return line;
        line.Moving = true;
        line.DirX = dx / line.LeftYd;
        line.DirY = dy / line.LeftYd;
        return line;
    }

    /// Whether a point \a dx, \a dy off a travelling effect's centre lies on the ground it covers within \a horizonMs at
    /// \a speed: within \a width across \a line, from \a width behind its centre to \a width past where it will be.
    inline bool OnTravelLine(TravelLine const& line, float speed, float dx, float dy, float width, uint32 horizonMs)
    {
        if (!line.Moving)
            return false;
        float const along = dx * line.DirX + dy * line.DirY;
        float const across = -dx * line.DirY + dy * line.DirX;
        float const ahead = std::min(line.LeftYd, speed * float(horizonMs) / 1000.0f);
        return along >= -width && along <= ahead + width && std::fabs(across) <= width;
    }

    /// Whether a walk from (\a fromX, \a fromY) to (\a toX, \a toY) at \a runSpeed comes within \a width of an effect at (\a x, \a y)
    /// that travels \a line at \a speed meanwhile (none: it stands). A walk that starts inside meets it only by going deeper.
    inline bool WalkMeets(TravelLine const& line, float speed, float x, float y, float fromX, float fromY, float toX, float toY,
        float runSpeed, float width)
    {
        constexpr float StepSec = 0.1f;
        constexpr float DeeperYd = 0.25f;
        constexpr float MaxSec = 4.0f;
        TravelLine const walk = TravelTo(fromX, fromY, toX, toY);
        float const startYd = std::hypot(fromX - x, fromY - y);
        float const limit = std::min(width, startYd - DeeperYd);
        float const walkSec = walk.Moving && runSpeed > 0.0f ? std::min(walk.LeftYd / runSpeed, MaxSec) : 0.0f;
        for (float t = StepSec; walkSec > 0.0f; t += StepSec)
        {
            float const at = std::min(t, walkSec);
            float const moved = line.Moving ? std::min(speed * at, line.LeftYd) : 0.0f;
            float const gone = std::min(runSpeed * at, walk.LeftYd);
            if (std::hypot(fromX + walk.DirX * gone - x - line.DirX * moved, fromY + walk.DirY * gone - y - line.DirY * moved) < limit)
                return true;
            if (at >= walkSec)
                break;
        }
        return false;
    }

    /// The yards from (\a x, \a y) to the nearest creature on \a near's map that wanders about hurting whoever it touches (a
    /// reach row that counts while it moves); \a rangeYd when none is nearer.
    float WandererYards(WorldObject const* near, float x, float y, float rangeYd);

    /// `WalkMeets` for \a bot's walk to (x, y) and the wandering creatures among \a hazards (their reach rows), but \a except.
    /// So does a way that has the bot in the circle of a area still to strike a point (`StrikesAtMs`) when it does (`WalkMeetsImpact`).
    /// \a speed: the way is made at this speed (yd/s) instead of the bot's run.
    bool WalkMeetsWanderer(Player const* bot, std::vector<Hazard> const& hazards, float x, float y, WorldObject const* except = nullptr, float speed = 0.0f);

    /// Whether the straight walk between two points at \a speed (yd/s) stands in the circle when it lands in \a landsInSec, and
    /// deeper in it than at the start.
    TC_GAME_API bool WalkMeetsImpact(float centreX, float centreY, float radius, float landsInSec, float fromX, float fromY, float toX, float toY, float speed);
    /// A walk from outside a circle is not in it at any moment of the last seconds before it strikes: the strike is waited for outside.
    constexpr float STRIKE_LAST_SEC = 1.0f;
    /// The same for a strike that comes at any moment from \a landsInSec to \a latestSec; a walk from outside meets it as soon as it is in the
    /// circle within STRIKE_LAST_SEC before that.
    TC_GAME_API bool WalkMeetsLateImpact(float centreX, float centreY, float radius, float landsInSec, float latestSec, float fromX, float fromY, float toX, float toY,
        float speed);

    /// Whether \a hazard is the area of a creature's cast at a point whose strike is still to come (not a scripted impact, `LandsAtMs`).
    inline bool StrikesPoint(Hazard const& hazard) { return hazard.HasPoint && hazard.StrikesAtMs && !hazard.Frontal && !hazard.LandsAtMs; }

    /// Whether the bearer of an area it carries away leaves its place for an announced strike: it stands \a selfYd from the strike's point or
    /// its place lies \a placeYd from it, and the strike reaches \a reachYd.
    constexpr bool StrikeMovesBearer(float selfYd, float placeYd, float reachYd) { return selfYd <= reachYd || placeYd <= reachYd; }

    /// Whether \a hazard is any circle at a point whose strike is still to come: a creature's cast or a scripted impact that names no point
    /// to go toward.
    inline bool StrikesSpot(Hazard const& hazard)
    {
        return hazard.HasPoint && hazard.StrikesAtMs && !hazard.Frontal && !hazard.HasToward && hazard.HalfWidth <= 0.0f;
    }

    /// Whether a walk of \a bot to (x, y) in a dungeon fight ends up in an announced strike at a point as it lands, or in the area of a creature's cast
    /// that ends within CAST_AREA_NEAR_MS (`WalkMeetsImpact`).
    bool StepMeetsStrike(Player* bot, float x, float y);

    /// Whether a way along \a path (its first point is where it starts) at \a speed (yd/s) stands in the circle as it lands in
    /// \a landsInSec, or at the path's end when it lands later, and deeper in it than at the start.
    TC_GAME_API bool PathMeetsImpact(float centreX, float centreY, float radius, float landsInSec, std::vector<std::pair<float, float>> const& path, float speed);

    /// Whether a bot outside the circle on its way along \a path waits for the strike before it goes on: the path has it in the circle
    /// STRIKE_HOLD_NEAR_SEC from now, and a moment before, as or after it lands in \a landsInSec. One that is through by then goes on,
    /// except in the last STRIKE_LAST_SEC.
    TC_GAME_API bool WaitsForStrike(float centreX, float centreY, float radius, float landsInSec, std::vector<std::pair<float, float>> const& path, float speed);
    constexpr float STRIKE_HOLD_NEAR_SEC = 0.35f;
    /// The strike at a point \a bot's running move would carry it into (`WaitsForStrike`), or nullptr.
    Hazard const* StrikeAhead(Player* bot, std::vector<Hazard> const& hazards);

    /// Whether \a bot's way along \a path in a dungeon fight ends up in an announced strike at a point as it lands, or is in it in the \a leadSec
    /// before that.
    bool PathMeetsStrike(Player* bot, std::vector<std::pair<float, float>> const& path, float leadSec = 0.0f);
    /// An escape has passed every other strike's area this long before it lands: a walk that is held up for a moment is still out in time.
    constexpr float ESCAPE_LEAD_SEC = 0.7f;

    /// The same for a charge of \a bot to (x, y), however short: also one to a target in melee reach. With a \a victim out of the bot's
    /// melee reach a charge that lands in a strike still to come meets none when the bot can walk out of it beside the victim
    /// before it lands (`ChargeLeavesInTime`).
    bool ChargeMeetsStrike(Player* bot, float x, float y, Unit const* victim = nullptr);

    /// Whether the move a bot is on carries out its escape to (spotX, spotY): the move's end (or the walk's target behind it) lies
    /// within \a arrivedYd of the spot. Another mover's walk has its own end. One that waits for its launch has none yet
    /// (\a hasEnd false) and is left to it.
    TC_GAME_API bool MoveEndsAtSpot(bool hasEnd, float endX, float endY, float spotX, float spotY, float arrivedYd);

    /// \a hazards without the areas still to strike a point.
    TC_GAME_API std::vector<Hazard> WithoutStrikes(std::vector<Hazard> hazards);

    /// `WalkMeetsWanderer` for a charge or a leap of \a bot that lands at (x, y). A charge at \a except asks `ChargeMeetsStrike` about the
    /// areas still to strike a point: it may land in one it can walk out of in time, so they do not count here.
    bool ChargeMeetsWanderer(Player* bot, float x, float y, WorldObject const* except = nullptr);

    /// The area round a creature that its running cast lands in (a `bot_hazard_spell_area` cast row): it hits once, when the
    /// cast ends.
    bool IsCastArea(Hazard const& hazard);

    /// Whether a charge or a leap of \a bot that lands at (\a x, \a y) leads through the reach of a creature that strikes at a touch
    /// (`WayMeetsTouch`); \a except is what it charges.
    bool ChargeMeetsTouch(Player* bot, float x, float y, WorldObject const* except = nullptr);

    /// Whether a charge or a leap of \a bot that lands at (x, y) ends inside a creature's running cast area.
    bool LandsInCastArea(Player* bot, float x, float y);
    /// Whether a jump to (\a x, \a y) at \a target lands in the reach of another creature that strikes whoever comes near it.
    bool LandsInReach(Player* bot, float x, float y, WorldObject const* target);
    /// ... for one such reach: \a yd from its centre, \a radius its reach, \a bodyYd what the two bodies add.
    constexpr bool InReachOf(float yd, float radius, float bodyYd) { return yd < radius + bodyYd; }

    /// Where to stand to leave `hazard`: straight away from a ground effect's
    /// centre, sideways off a moving effect's line of travel, or sideways out of a front arc (which keeps the bot next to the
    /// fight instead of kiting it out of range - a cone is an angle, not a
    /// radius, so staying inside the radius but outside the arc is safe).
    bool GetEscapePoint(Player* bot, Hazard const& hazard, float margin, float buffer, float& x, float& y);

    // ---- Combat layer thresholds -------------------------------------------
    // A ground hazard counts for the combat layer while the bot is within radius + COMBAT_TRIGGER_MARGIN;
    // a spot the bot is sent to must be outside radius + COMBAT_SPOT_CLEARANCE, so a chosen spot never
    // re-triggers the next tick. The quest layer keeps MARGIN / BUFFER.
    constexpr float COMBAT_TRIGGER_MARGIN = 1.0f;
    constexpr float COMBAT_SPOT_CLEARANCE = 2.0f;
    // A manoeuvre already under way ends once the bot is outside radius + COMBAT_RELEASE_MARGIN: past the
    // trigger edge, so a bot on the edge cannot flicker between "clear" and a new episode, and short of the
    // spot edge, so a bot that arrives a little short of its chosen spot (the path's end on the navmesh)
    // still ends it.
    constexpr float COMBAT_RELEASE_MARGIN = 1.5f;

    /// What the escape from a pool (`IsStandingPool`) does once the bot has come to its spot.
    enum class SpotStand : uint8
    {
        Walks,      // it has not come there, or still moves: the release margin decides
        Ends,       // it stands past the edge an escape starts at: over, however short of the spot the walk ended
        Short       // it stands inside that edge: the walk to this spot ends too near the pool, another one is chosen
    };

    /// \a arrived: the bot counts as on its spot. \a clearYd: how far it stands off the pool's edge. The walk may end short of the spot (the
    /// navmesh's edge, the arrival radius), between the trigger and the release margin, where the pool alone would hold it until it fades.
    /// An escape that `Ends` does not start again while the bot stands: it starts at COMBAT_TRIGGER_MARGIN and nearer.
    constexpr SpotStand StandAtSpot(bool arrived, bool moving, float clearYd)
    {
        return !arrived || moving ? SpotStand::Walks : clearYd > COMBAT_TRIGGER_MARGIN ? SpotStand::Ends : SpotStand::Short;
    }

    // A bot within this of its spot has come to it.
    constexpr float SPOT_ARRIVED_YD = 1.5f;
    // A walk that ended this near its spot, with the bot this far off every effect, ended there too: walked again, the steering has no
    // leg left for it, and the spot would be given up for one on another side.
    constexpr float SPOT_WALK_SHORT_YD = 2.5f;
    constexpr float SPOT_WALK_SHORT_CLEAR_YD = 0.25f;

    /// Whether the escape has come to its spot, \a spotYd away. \a clear: the bot stands SPOT_WALK_SHORT_CLEAR_YD off every effect.
    constexpr bool ArrivedAtSpot(float spotYd, bool moving, bool clear)
    {
        return spotYd <= SPOT_ARRIVED_YD || (!moving && clear && spotYd <= SPOT_WALK_SHORT_YD);
    }

    /// Whether two casts seen on instance maps are the same one: every copy of a map counts its cast guids from one, so two parties of one
    /// dungeon have casts with the same guid at the same time.
    inline bool SameCast(uint32 instanceId, ObjectGuid castId, uint32 otherInstanceId, ObjectGuid otherCastId)
    {
        return instanceId == otherInstanceId && castId == otherCastId;
    }

    /// Whether a bot that has come to its spot is stopped there: another walk (\a pointWalk, one that does not end at the spot) would carry it on.
    constexpr bool HaltsAtSpot(bool arrived, bool pointWalk, bool endsAtSpot) { return arrived && pointWalk && !endsAtSpot; }

    // How far the shared scan reaches past a bot's own search range around the first asker, so the whole
    // party (spread over a room) reads one scan.
    constexpr float SHARED_SCAN_SPREAD = 30.0f;
    // How many yards a primary (straight-away / sideways) escape may cost over a ring spot and still win.
    constexpr float PRIMARY_PREFERENCE_YD = 3.0f;
    // How much farther from its group an escape spot with no victim may take a bot before it ranks after the spots nearer.
    constexpr float TOWARD_SLACK_YD = 2.0f;
    // The farthest ring around the bot an escape toward an announced impact's toward point reaches.
    constexpr float TOWARD_IMPACT_RING_YD = 33.0f;
    // Rings: angles per ring, and the ring radii as fractions of the hold limit (or yards around the bot).
    constexpr uint32 RING_ANGLES = 24;

    /// Whether a front arc of \a halfAngle hits a target \a offAngle off its centre bearing, \a distance from the caster's
    /// centre: inside the caster's body (\a bodyRadius, `Unit::IsWithinBoundaryRadius`) it hits whatever the bearing.
    inline bool FrontArcHits(float offAngle, float halfAngle, float distance, float bodyRadius)
    {
        return distance <= bodyRadius || std::fabs(offAngle) <= halfAngle;
    }

    /// One shape the escape chooser must stay out of: a plain circle (or front arc) - no WorldObject.
    /// When lasting ground ticks on a member that walks into it: the aura it puts on comes off as the member leaves, and an area that is left
    /// before its first tick takes nothing.
    struct GroundTicks
    {
        uint32 SpellId = 0;             // the aura that ticks: overlapping areas of one spell put one on
        uint32 PeriodMs = 0;            // 0: what the ground does is not known
        uint32 FirstMs = 0;             // from the step inside to the first tick
        uint32 ArmsMs = 0;              // no tick falls before this time from now
        int32 DueMs = -1;               // the next tick of the aura the member has now (below 0: it has none)
        float CostYd = 0.0f;            // the yards of walk a tick counts for: TICK_COST_YD, or DEADLY_TICK_COST_YD
    };

    struct EscapeShape
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;            // EFFECTIVE radius: the hazard's plus the bot's and the source's reach
        bool Frontal = false;
        float HalfAngle = 0.0f;
        float Facing = 0.0f;
        float HalfWidth = 0.0f;         // > 0: a line from (X, Y) along Facing, Radius long (Hazard::HalfWidth)
        float Weight = 1.0f;            // what standing inside counts for in the least-bad score (ScoreSpotDepth)
        float Clearance = -1.0f;        // >= 0: how far outside this round shape a spot must be, in place of the query's clearance
        float StrikesInSec = -1.0f;     // >= 0: the area strikes in this time, once
        bool Touch = false;             // a still creature's reach: it strikes at once whoever comes inside
        float PassesInSec = -1.0f;      // >= 0: the area goes with a member that carries it and is over in about this time
        ObjectGuid Ground;              // the area trigger of a pool that lies still, and its spell
        uint32 GroundSpellId = 0;
        GroundTicks Ticks;              // what a walk through that pool meets, once `NoteTicks` has asked
    };

    /// How long an area a member carries lasts, its aura \a ageMs old with \a leftMs left (-1: no end): it is dispelled, or its bearer steps
    /// away from the others, soon after it began. One that stands longer than that finds no dispel and runs to its end.
    constexpr int32 CARRIED_PASS_MS = 2000;
    constexpr int32 CarriedPassMs(int32 ageMs, int32 leftMs)
    {
        int32 const passMs = ageMs < CARRIED_PASS_MS ? CARRIED_PASS_MS : leftMs;
        return leftMs >= 0 && passMs > leftMs ? leftMs : passMs;
    }

    /// The shape of \a hazard for \a bot, in the distance metric `Worst` measures: the radius grown by both combat reaches (a
    /// front arc's and a point's by the bot's own); a moving effect is the line it covers in MOVING_PATH_HORIZON_MS.
    EscapeShape ShapeOf(Player const* bot, Hazard const& hazard);

    /// Whether the straight way from (\a fromX, \a fromY) to (\a toX, \a toY) enters the reach of a creature that strikes at a touch
    /// (`EscapeShape::Touch`), or leads farther into one it begins in.
    TC_GAME_API bool WayMeetsTouch(std::vector<EscapeShape> const& shapes, float fromX, float fromY, float toX, float toY);

    /// A charge from outside its victim's reach to a point beside it.
    struct ChargeWay
    {
        float FromX = 0.0f;
        float FromY = 0.0f;
        float LandX = 0.0f;
        float LandY = 0.0f;
        float ChargeSpeed = 25.0f;      // yd/s
        float RunSpeed = 7.0f;
        float VictimX = 0.0f;
        float VictimY = 0.0f;
        float VictimReachYd = 0.0f;     // the melee reach, from the victim's centre
        float ExtraWalkYd = 0.0f;       // added to the walk out: how far off the point the charge may really land
    };

    /// Whether a charge may land in the strikes among \a shapes (`StrikesInSec`): some spot in the victim's reach lies outside
    /// every one of them and of the round areas that last, COMBAT_SPOT_CLEARANCE off, and the walk there from the landing
    /// ends before the first strike the bot lands in or walks through. The bot fights on the way out; the walk round the
    /// circles keeps it out of reach until it ends. False where there is no such spot: the bot waits for the strike then.
    TC_GAME_API bool ChargeLeavesInTime(std::vector<EscapeShape> const& shapes, ChargeWay const& way);

    /// The least-bad weight of a still creature's reach (a `bot_hazard_creature_reach` row): a whole shape, so a spot inside
    /// two reaches ranks after one inside a single reach or area.
    constexpr float REACH_SHAPE_WEIGHT = 1.0f;

    enum class EscapeKind : uint8
    {
        Refused,    // no safe spot that keeps the victim
        Straight,   // today's straight-away point
        Cone,       // today's sideways-out-of-the-arc point
        Ring,       // a ring spot around the victim (or the bot)
        Shelter,    // the goal of the bot's shelter order (`BotShelterOrders`)
        Ordered     // the place the controller gave it (`BotPlaceOrders`)
    };

    char const* GetEscapeKindName(EscapeKind kind);

    /// The longest escape walk (yards) that ends before an effect landing in \a leftMs, at \a speed yards a second and begun
    /// \a startMs from now.
    constexpr float EscapeBudgetYd(float speed, int32 leftMs, int32 startMs)
    {
        return leftMs > startMs ? speed * float(leftMs - startMs) / 1000.0f : 0.0f;
    }

    /// Whether a bot that starts at (\a fromX, \a fromY) now toward (\a toX, \a toY) at \a speed yards a second is outside \a shape, the
    /// area of a creature's cast, when the cast ends. True for a shape without such a time.
    bool OutWhenItLands(EscapeShape const& shape, float fromX, float fromY, float toX, float toY, float speed);
    /// The same for a walk that goes on through \a shape: it also ends outside, and has STRIKE_EARLY_SEC to spare.
    TC_GAME_API bool WalksOutOfStrike(EscapeShape shape, float fromX, float fromY, float toX, float toY, float speed);
    constexpr float STRIKE_EARLY_SEC = 0.3f;

    /// The way out of a circle of \a radius for a bot at (\a x, \a y) from its centre that walks along the unit vector (\a dirX, \a dirY).
    inline float YardsOut(float x, float y, float dirX, float dirY, float radius)
    {
        float const along = x * dirX + y * dirY;
        float const inside = radius * radius - x * x - y * y;
        return inside <= 0.0f ? 0.0f : std::sqrt(along * along + inside) - along;
    }

    /// A cast this near its end may be finished in a hazard before the bot leaves it.
    constexpr int32 CAST_GRACE_MS = 500;
    /// From the cast's end to the first step.
    constexpr int32 CAST_LEAVE_LAG_MS = 250;
    /// What a bot that finishes a longer cast first has to spare: another member may take its place meanwhile, and it goes round to the next one.
    constexpr int32 CAST_LONG_SPARE_MS = 400;
    /// What a strike of unknown damage counts, and the health a bot keeps over what it expects: a forecast is not exact.
    constexpr float UNKNOWN_STRIKE_PCT = 45.0f;
    constexpr float CAST_SPARE_PCT = 5.0f;
    /// Whether a bot finishes its cast, \a leftMs before its end, in a hazard whose edge it reaches in \a walkMs: it is out before the hazard strikes
    /// in \a strikeMs (negative: not known), or that strike of \a strikePct (negative: not known) and what else it expects until it is out
    /// (\a aheadPct) leave it alive at \a healthPct. All shares are of its maximum health. A longer cast is finished only where every area strikes at
    /// a known time (\a timed) and the bot is out CAST_LONG_SPARE_MS or more before it.
    constexpr bool FinishesCast(int32 leftMs, int32 walkMs, int32 strikeMs, float healthPct, float aheadPct, float strikePct, bool timed = false)
    {
        if (leftMs > CAST_GRACE_MS)
            return timed && strikeMs >= 0 && leftMs + CAST_LEAVE_LAG_MS + walkMs + CAST_LONG_SPARE_MS <= strikeMs;
        if (strikeMs >= 0 && leftMs + CAST_LEAVE_LAG_MS + walkMs <= strikeMs)
            return true;
        return healthPct - aheadPct - (strikePct < 0.0f ? UNKNOWN_STRIKE_PCT : strikePct) >= CAST_SPARE_PCT;
    }
    /// An area that strikes once at a known time where the bot stands: in how long, and how long the bot walks until it is out.
    struct DueStrike
    {
        int32 InMs = 0;
        int32 OutMs = 0;
    };
    /// Whether a bot that first finishes a cast of \a leftMs more is still out of every area of \a strikes before it strikes.
    inline bool OutOfStrikesAfterCast(int32 leftMs, std::vector<DueStrike> const& strikes)
    {
        return std::ranges::all_of(strikes, [leftMs](DueStrike const& strike) { return std::max(leftMs, 0) + CAST_LEAVE_LAG_MS + strike.OutMs <= strike.InMs; });
    }

    /// The time a member that stays in a cast area to break another's prison keeps over its walk out: the turn that sees the last moment and the one its walk
    /// sets out in, both late on a held-up server.
    constexpr int32 PRISON_STAY_SPARE_MS = 400;
    /// Whether a member still strikes the prison: the area lands in \a leftMs, and the walk of \a pathYd out of it at \a speed
    /// yards a second ends PRISON_STAY_SPARE_MS or more before that.
    constexpr bool StaysForPrison(int32 leftMs, float pathYd, float speed) { return EscapeBudgetYd(speed, leftMs, PRISON_STAY_SPARE_MS) > pathYd; }
    /// A walk to a prison pays when this much time is left at it: a melee strike lands within it.
    constexpr int32 PRISON_STRIKE_MS = 500;
    /// Whether a member \a toYd short of the prison goes to it first: it strikes it for PRISON_STRIKE_MS and still leaves in time, over \a outYd.
    constexpr bool WalksToPrison(int32 leftMs, float toYd, float outYd, float speed)
    {
        return EscapeBudgetYd(speed, leftMs, PRISON_STAY_SPARE_MS + PRISON_STRIKE_MS) > toYd + outYd;
    }
    /// A prison that stands in the cast area, as a member sees it.
    struct StandingPrison
    {
        float HealthPct = 100.0f;
        float ToYd = 0.0f;              // the walk until the member's strikes reach it
        float OutYd = 0.0f;             // the walk out of the area from there
    };
    /// The prison a member stays for: of those it strikes and still leaves in time the one with the least health; -1: none. While one
    /// stands there the members' area damage is what breaks it, so a member whose own prison order has ended does not leave yet.
    inline int32 PrisonToStayFor(std::vector<StandingPrison> const& prisons, int32 leftMs, float speed)
    {
        int32 best = -1;
        for (std::size_t i = 0; i < prisons.size(); ++i)
        {
            StandingPrison const& prison = prisons[i];
            if ((prison.ToYd > 0.0f ? WalksToPrison(leftMs, prison.ToYd, prison.OutYd, speed) : StaysForPrison(leftMs, prison.OutYd, speed))
                && (best < 0 || prison.HealthPct < prisons[best].HealthPct))
                best = int32(i);
        }
        return best;
    }

    struct EscapeQuery
    {
        float BotX = 0.0f;
        float BotY = 0.0f;
        bool HasVictim = false;
        float VictimX = 0.0f;
        float VictimY = 0.0f;
        float HoldLimit = 0.0f;         // the farthest from the victim a spot may be (HasVictim)
        // Where the combat posture keeps the bot (HasVictim): a spot outside it is still an escape, but the
        // posture walks the bot straight back from it - often into the effect it left - so a spot inside it
        // ranks first. PreferMin: the ranged band's inner edge, as a centre distance from the victim.
        // PreferArc: the bearings from the victim a melee damage dealer fights at (all but the front of a victim that strikes
        // another member); a spot outside it counts FRONT_COST_YD.
        float PreferMin = 0.0f;
        bool HasPreferArc = false;
        float PreferBearing = 0.0f;
        float PreferHalfArc = 0.0f;
        // PreferDisk: the area the bot's fight is held in (`GetFightArea`); a spot outside it has no targets to cast at.
        bool HasPreferDisk = false;
        float PreferDiskX = 0.0f;
        float PreferDiskY = 0.0f;
        float PreferDiskRadius = 0.0f;
        // Toward: with no victim to stay near, the side the bot's group stands on (its members' centre): a spot that takes the
        // bot away from it ranks after every spot that does not (out of the effect toward the group, not past it).
        bool HasToward = false;
        float TowardX = 0.0f;
        float TowardY = 0.0f;
        // The toward point is an announced impact's own (`Hazard::HasToward`): a spot no nearer to it than the bot ranks after
        // every spot that is, and the rings reach out to TOWARD_IMPACT_RING_YD, past a field of impacts.
        bool TowardImpact = false;
        float Clearance = COMBAT_SPOT_CLEARANCE;
        // Rings round the bot are offered beside the victim's: a bot that fights at range and stands close to its victim has the nearest
        // of the victim's rings past a wall or a drop on one side and far off on the other.
        bool OwnRings = false;
        bool HasPrimary = false;        // today's point, offered as the first candidate
        EscapeKind PrimaryKind = EscapeKind::Straight;
        float PrimaryX = 0.0f;
        float PrimaryY = 0.0f;
        std::vector<EscapeShape> Shapes;
        float Speed = 7.0f;             // yards a second the walk is made at
        // A boss encounter's arena (`bot_boss_arena`): no spot outside it.
        bool HasArena = false;
        float ArenaX = 0.0f;
        float ArenaY = 0.0f;
        float ArenaRadius = 0.0f;
    };

    /// How far outside \a shape a spot of \a query must lie.
    inline float ClearanceOf(EscapeQuery const& query, EscapeShape const& shape)
    {
        return shape.Clearance >= 0.0f ? shape.Clearance : query.Clearance;
    }

    /// What a place costs beside a yard of walk: a tick of lasting ground on the way, one that leaves the member less health than
    /// `BotGroundCross::Survives` asks, a place before a creature that strikes another member
    /// (its parry, its cleave), one that reaches another creature of the pack and not the target.
    constexpr float TICK_COST_YD = 6.0f;
    constexpr float DEADLY_TICK_COST_YD = 24.0f;
    constexpr float FRONT_COST_YD = 3.0f;
    constexpr float PACK_ONLY_COST_YD = 0.5f;

    /// When \a ground, whose spell is \a spellId, ticks on \a bot. Ground that also strikes who steps inside is not known.
    GroundTicks TicksOf(Player* bot, AreaTrigger const* ground, uint32 spellId);
    /// Asks `TicksOf` for every pool of \a query, just before places are chosen by it.
    void NoteTicks(Player* bot, EscapeQuery& query);
    /// What the ticks cost (`GroundTicks::CostYd`) that fall on the bot on its straight walk to (\a x, \a y) in the pools of \a query whose
    /// ticks are known; \a ownOnly: in those it stands in now.
    float TickCostOnWalk(EscapeQuery const& query, float x, float y, bool ownOnly = false);

    struct EscapeSpot
    {
        float X = 0.0f;
        float Y = 0.0f;
        EscapeKind Kind = EscapeKind::Refused;
        float Travel = 0.0f;            // straight-line yards from the bot
        float VictimYd = 0.0f;          // distance to the victim (0 without one)
        bool KeepsPosture = true;       // inside PreferMin / PreferArc / PreferDisk (see EscapeQuery)
    };

    struct EscapeChoice
    {
        std::vector<EscapeSpot> Safe;   // geometry-safe spots that keep the victim, best first
        uint32 Candidates = 0;          // candidates generated
        EscapeKind Best() const { return Safe.empty() ? EscapeKind::Refused : Safe.front().Kind; }
    };

    /// Whether a spot is outside effective radius + clearance of every ground shape and outside every front
    /// arc by the clearance, across the arc's edge as well as past its radius (a front arc also counts the
    /// caster's own body: inside CONE_MIN_DISTANCE is never safe), and keeps
    /// the victim (within HoldLimit of it).
    bool IsEscapeSpotSafe(EscapeQuery const& query, float x, float y);

    /// How deep a spot stands inside the query's shapes (0 outside all): the count of shapes it is inside
    /// (with the clearance) times 1000 plus the summed depth in yards. The arena and the victim hold are not scored.
    float ScoreSpotDepth(EscapeQuery const& query, float x, float y);

    /// A boss encounter's hazard escape when no spot is fully safe - the candidate spots (the
    /// `ChooseEscapeSpot` rings, plus rings round the bot) inside the arena and the victim hold whose depth
    /// (`ScoreSpotDepth`) is below \a currentScore less LEAST_BAD_GAIN, least deep first, then shortest travel.
    std::vector<EscapeSpot> ChooseLeastBadSpots(EscapeQuery const& query, float currentScore, uint32& candidates,
        std::vector<float>* scores = nullptr);
    constexpr float LEAST_BAD_GAIN = 0.75f;

    /// Puts the spots \a clearWay holds for first, each part in its order; \a scores follows \a spots.
    void PreferClearWays(std::vector<EscapeSpot>& spots, std::vector<float>& scores, std::function<bool(EscapeSpot const&)> const& clearWay);

    /// Whether a spot is where the combat posture keeps the bot (EscapeQuery::PreferMin / PreferArc).
    bool KeepsEscapePosture(EscapeQuery const& query, float x, float y);

    /// The candidate spots, geometry only, best first: the spots that keep the posture's band and the fight's area before
    /// those that do not (one before the victim counts FRONT_COST_YD), and within each, today's point (when safe, preferred within PRIMARY_PREFERENCE_YD), then
    /// rings around the victim - or the bot when it has none - shortest travel first. An empty `Safe` means
    /// refuse.
    EscapeChoice ChooseEscapeSpot(EscapeQuery const& query);

    /// The clearance of a spot beside a lasting ground area that keeps a melee dealer in reach of the pack, and the margin past
    /// which that escape ends: past the edge an escape starts at (COMBAT_TRIGGER_MARGIN).
    constexpr float CLOSE_SPOT_CLEARANCE = 1.6f;
    constexpr float CLOSE_RELEASE_MARGIN = 1.25f;
    /// The least a melee member's spot and its walk stay off a ground area's edge, when no spot or way at CLOSE_RELEASE_MARGIN is.
    constexpr float EDGE_MARGIN = 0.5f;
    /// How near a way between creatures that strike at a touch may pass outside their reach when every way farther off is closed.
    constexpr float TOUCH_PASS_YD = 0.4f;
    static_assert(TOUCH_PASS_YD < COMBAT_TRIGGER_MARGIN);

    /// How far from its target an escape may take a member: the melee band in melee, else as far as it stands. One that \a fightsInMelee
    /// not at all may go `HOLD_RANGED_YD` from it: every heal and spell reaches that far.
    constexpr float HOLD_RANGED_YD = 20.0f;
    constexpr float HoldYd(bool fightsInMelee, bool inMelee, float targetYd, float meleeBandYd)
    {
        if (inMelee)
            return meleeBandYd;
        float const yd = targetYd > meleeBandYd ? targetYd : meleeBandYd;
        return !fightsInMelee && yd < HOLD_RANGED_YD ? HOLD_RANGED_YD : yd;
    }

    struct ReachDisk;

    /// A spot of `ChooseReachSpots`: in reach of the query's victim, or only of another creature of the pack.
    struct ReachSpot
    {
        EscapeSpot Spot;
        bool OfVictim = true;
    };

    /// The spots at CLOSE_SPOT_CLEARANCE that keep the bot in melee reach of the query's victim or of another creature of
    /// `pack`: those whose straight walk is hurt by no other ground shape first, among these the shortest travel, in the middle of the
    /// pack and on its far side too.
    std::vector<ReachSpot> ChooseReachSpots(EscapeQuery const& query, std::vector<ReachDisk> const& pack);

    /// Whether \a hazard is a circle on the ground that stays (an area trigger or a dynamic object) or an announced impact.
    bool IsLastingGround(Hazard const& hazard);
    /// Whether \a hazard is a pool that lies still and ticks until it fades: a lasting ground area with no strike or landing announced.
    bool IsStandingPool(Hazard const& hazard);
    /// Whether \a hazard is an announced impact's circle (`NotePendingImpact`): ground a walk goes round until it lands.
    bool IsImpactGround(Hazard const& hazard);

    /// Whether (\a x, \a y) lies in a lasting ground area or in an announced impact, by \a bot's reach.
    bool GroundAt(Player const* bot, std::vector<Hazard> const& hazards, float x, float y);

    /// Where a bearer waits when no spot is better than any other: with a cast_members cast (\a atEnd) at the spot it had, else where it
    /// stands; a carried aura about to land clear of every member (\a landsClear) where it stands, any other is walked again at the next update.
    TC_GAME_API Optional<std::pair<float, float>> HeldDrop(bool atEnd, bool hadSpot, std::pair<float, float> spot, std::pair<float, float> bot,
        bool landsClear = false);

    /// Whether the bearer of an aura whose area lands as it ends may fight on before it walks: the walk of \a travelYd still brings it to
    /// its drop CARRIED_EARLY_MS before the end.
    constexpr int32 CARRIED_EARLY_MS = 1000;
    TC_GAME_API bool CarriedMayWait(float travelYd, float speed, int32 remainingMs);

    /// Whether the straight walk from the bot to (\a x, \a y) crosses a ground shape of `grounds` the bot stands outside. A pool that is left
    /// before it ticks (`NoteTicks`) is none, here and in the choices below.
    TC_GAME_API bool WalkCrosses(EscapeQuery const& grounds, float x, float y);
    /// Moves the spots whose straight walk crosses none of `grounds`' shapes the bot stands outside to the front, the order kept.
    TC_GAME_API void PreferCleanWalks(EscapeQuery const& grounds, std::vector<EscapeSpot>& spots);

    /// Whether a spot lies out of every ground shape of `query` (by its clearance) and the straight walk to it crosses
    /// none the bot stands outside.
    bool EscapeWalkOutOfGround(EscapeQuery const& query, float x, float y);

    /// A creature's melee reach round it, as a disk.
    struct ReachDisk
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;
    };

    /// Moves the spots inside one of `pack`'s disks to the front of `spots`, their order kept: those at most `extraYd` farther
    /// from the bot than the nearest spot, with a walk that crosses no ground shape the bot stands outside.
    void PreferSpotsInReach(EscapeQuery const& query, std::vector<EscapeSpot>& spots, std::vector<ReachDisk> const& pack, float extraYd);

    /// Orders \a spots so that each is \a apartYd or more from every one before it as long as such a spot is left, the best
    /// first; the others follow in their order. The nearest spots lie side by side, so a drop or a wall that refuses one
    /// refuses its neighbours: the few spots that are asked then lie on every side. The \a keepFirst best stay in front as they are.
    TC_GAME_API void SpreadSpots(std::vector<EscapeSpot>& spots, float apartYd, std::size_t keepFirst = 0);

    // ---- Spell-area rows (characters.bot_hazard_spell_area) -------------------------------------------
    // A unit-targeted aura or a cast whose end is an area spell landing at a known centre, which none of the scans
    // above can see before it lands: an aura on a bot that, when it expires, lands `AreaSpellId` at the bearer, and a
    // creature cast that, when it completes, lands `AreaSpellId` around the caster (or, a cast_spots row, at each
    // player's cast-start position: each spot is a ground hazard from the first scan that sees the cast until
    // SPOT_LINGER_MS after the strike). The radius is the area spell's own
    // (SpellInfo), the timing the aura's remaining duration or the cast's remaining time.
    enum class SpellAreaCentre : uint8
    {
        Bearer = 0,     // `trigger_kind` aura: the area lands at the unit carrying the aura
        Caster,         // `trigger_kind` cast: the area lands around the unit casting the trigger spell
        PlayerSpots,    // `trigger_kind` cast_spots: the area lands at each player's position on the caster's threat
                        // list when the cast began (Den of Nalorakk Poison Spear Volley)
        PlayersAtEnd,   // `trigger_kind` cast_members: when the cast ends the area lands at some of the players the caster fights, where
                        // they stand then: in its last MEMBERS_LEAD_MS the members its script marked (`NoteCastMembers`) carry it, with
                        // none marked every member but the caster's victim (`GetCarriedArea`)
        Holds,          // `trigger_kind` ground_hold: the trigger spell creates an areatrigger that hurts nobody; the area spell is the aura
                        // whoever stands in it has, which keeps pushes off (Den of Nalorakk Snowdrift). It is no hazard
                        // (`ClassifyAreaTriggerHarm`), and the place to stand in a circle that pushes (`HoldingGround`)
        Line            // `trigger_kind` cast_line: the trigger spell creates a polygon areatrigger that runs from the caster
                        // toward the cast's target (The Twin Fangs' Spawn of Vexhul, Corrosive Spit): while the cast is in
                        // progress the line is a front shape of the polygon's length and half width
    };

    // How long a cast_spots snapshot outlives its strike: the hits and the scan that follows them.
    constexpr int64 SPOT_LINGER_MS = 500;
    // Too short to walk into a cast area, strike and leave it before the cast ends.
    constexpr int64 CAST_AREA_NEAR_MS = 1500;
    // The strike comes up to this long after its time: the missile lands with a map update.
    constexpr int64 SPOT_LATE_MS = 200;
    // No strike is waited for longer than this past its time.
    constexpr int64 STRIKE_LATE_MAX_MS = 3000;
    /// How late a strike may come. What leads to it (a throw, a missile) runs on the clock of its map, which a long update moves on in one step:
    /// each such step shifts the strike by as much at most. The scans of the map see the steps.
    struct StrikeDelay
    {
        int64 SeenMs = 0;
        int64 LateMs = 0;

        constexpr void See(int64 nowMs, bool counts = true)
        {
            if (counts && SeenMs && nowMs - SeenMs > SPOT_LATE_MS)
                LateMs = std::min(LateMs + nowMs - SeenMs, STRIKE_LATE_MAX_MS);
            SeenMs = nowMs;
        }
        constexpr int64 LatestMs(int64 dueMs) const { return dueMs + SPOT_LATE_MS + LateMs; }
    };
    /// When an area due at \a dueMs strikes that has not struck yet: any moment while it is late, and not known (0) after \a latestMs.
    constexpr int64 StrikeAtMs(int64 dueMs, int64 latestMs, int64 nowMs) { return dueMs > nowMs ? dueMs : nowMs < latestMs ? nowMs + 1 : 0; }
    /// When the areas of a cast_spots cast strike (GameTime ms): \a flightMs after the cast ends, \a lateMs more at most (`StrikeDelay`).
    constexpr int64 SpotsStrikeAtMs(int64 castEndsAtMs, int64 flightMs, int64 nowMs, int64 lateMs = 0)
    {
        int64 const dueMs = castEndsAtMs + flightMs;
        return StrikeAtMs(dueMs, flightMs > 0 ? dueMs + SPOT_LATE_MS + lateMs : dueMs, nowMs);
    }
    // A cast that ends more than this before its timer does is a stopped one. The timer a scan reads is a map update old, and an update may be long.
    constexpr int64 SPOT_STOPPED_MS = 400;
    /// A cast_spots cast as a scan of its map sees it. The caster's current cast decides, not the clock: a cast ends a map update late, and long
    /// after its timer when the server stood still. \a CastEndsAtMs is the timer's end while it casts, then the first scan that saw it over.
    struct SpotTiming
    {
        int64 CastEndsAtMs = 0;
        int64 FlightMs = 0;             // SpellAreaRow::FlightMs
        bool Ended = false;
        int64 EarliestMs = 0;           // the earliest end any scan read: a timer read after a long update still has that update left
        StrikeDelay Delay;

        /// Takes in what a scan sees (\a casting: the caster is still at this cast, with \a timerMs left) and returns whether its spots stay.
        constexpr bool See(bool casting, int64 timerMs, int64 nowMs)
        {
            Delay.See(nowMs, Ended);
            if (casting)
            {
                CastEndsAtMs = nowMs + (timerMs > 0 ? timerMs : 0);
                EarliestMs = EarliestMs ? std::min(EarliestMs, CastEndsAtMs) : CastEndsAtMs;
            }
            else if (!Ended)
            {
                if (nowMs + SPOT_STOPPED_MS < (EarliestMs ? EarliestMs : CastEndsAtMs))
                    return false;
                Ended = true;
                CastEndsAtMs = nowMs;
            }
            return !Ended || nowMs <= CastEndsAtMs + FlightMs + SPOT_LINGER_MS + Delay.LateMs;
        }
    };
    // An entry of a map that no longer scans is dropped this long after its cast's end.
    constexpr int64 SPOT_FORGOTTEN_MS = 30000;
    // The last part of a cast_members cast, in which the members walk apart: a walk past an area of 10 yd and the reaction to the cast.
    constexpr int32 MEMBERS_LEAD_MS = 3000;
    // The reach of a cast_spots snapshot from the caster: the same 100 yd the Poison Spear Volley script records.
    constexpr float SPOT_SNAPSHOT_RANGE = 100.0f;

    struct SpellAreaRow
    {
        uint32 TriggerSpellId = 0;
        SpellAreaCentre Centre = SpellAreaCentre::Bearer;
        uint32 AreaSpellId = 0;
        uint32 GatherEntry = 0;         // aura rows: the creature an earlier expiry left behind, a bearer drops beside one
        uint32 FlightMs = 0;            // cast_spots rows: from the end of the cast to the strike, LaunchMs and the delay of the missile that triggers the area
        uint32 LaunchMs = 0;            // cast_spots rows: from the end of the cast to the launch of that missile, part of FlightMs (`launch_ms`)
        float AreaYd = 0.0f;            // the area's radius when the area spell's data names none (a scripted area); 0: the spell's
        float LineLength = 0.0f;        // cast_line rows: the areatrigger polygon's reach along its x axis
        float LineHalfWidth = 0.0f;     // cast_line rows: the polygon's largest |y|
        float LineHalfAngle = 0.0f;     // cast_line rows whose polygon is a wedge from the caster: its half angle (0: a line)
        uint32 LineAreaTriggerId = 0;   // cast_line rows: the create properties id of that areatrigger
        bool DropEdge = false;          // aura rows: the bearer carries the area to the outer edge of its floor before it expires,
                                        // away from the other bearers and the earlier drops (`drop_edge`)
        bool ByCentre = false;          // the area strikes a player by its centre, its combat reach not added (`by_centre`)

        /// The radius the escapes count from: they add the player's combat reach, which a by-centre area does not.
        float CountedRadius(float areaYd) const { return ByCentre ? std::max(areaYd - DEFAULT_PLAYER_COMBAT_REACH, 0.0f) : areaYd; }
    };

    /// Read `characters.bot_hazard_spell_area` (boot); logs the row count.
    void LoadSpellAreas();
    /// Whether \a castSpellId is a `cast_spots` row's cast: it lands where each player stood when it began.
    bool LandsAtPlayerSpots(uint32 castSpellId);
    /// Whether \a creatingSpellId is a `ground_hold` row's spell: its areatrigger hurts nobody and keeps pushes off who stands in it.
    bool IsHoldingGround(uint32 creatingSpellId);

    /// An areatrigger of a `ground_hold` row: it holds a member whose centre is within Radius of (X, Y).
    struct HoldArea
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;
    };
    /// Those that reach within \a radius of \a centre, for \a bot.
    std::vector<HoldArea> HoldingGround(Player const* bot, WorldObject const* centre, float radius);
    /// Whether \a areaSpellId is the area an aura row lands round its bearer.
    bool IsAuraAreaSpell(uint32 areaSpellId);

    /// The largest area radius of `areaSpellId`'s effects (MIN_RADIUS when it names none).
    float GetAreaSpellRadius(uint32 areaSpellId, WorldObject const* caster);

    /// A boss script's ground impact shown before it lands (the point a player sees marked on the floor): a point
    /// hazard of `radius` at (x, y) on the caster's map instance from this call until `landsInMs` from now. `exempt`
    /// is the unit the impact is meant to strike (the tank under a slam that must hit somebody): no hazard for it.
    void NotePendingImpact(WorldObject const* caster, float x, float y, float radius, uint32 spellId, uint32 landsInMs,
        ObjectGuid exempt = ObjectGuid::Empty);
    /// The same, for an impact whose ground the fight then leaves toward (towardX, towardY): a bot walks out of it toward
    /// that point.
    void NotePendingImpactToward(WorldObject const* caster, float x, float y, float radius, uint32 spellId, uint32 landsInMs,
        float towardX, float towardY);

    /// The area spell \a spellId has struck at (x, y): the strike announced there, a `cast_spots` spot or a pending impact, is over.
    void NoteStruck(WorldObject const* caster, float x, float y, uint32 spellId);

    /// A scripted ground area says when it begins to hurt: from \a armsInMs from now on it puts the periodic damage \a tickSpell on the players
    /// inside, whose first tick comes a period after that.
    void NoteGroundTicks(AreaTrigger const* ground, uint32 tickSpell, uint32 armsInMs);
    /// The next tick of \a ground on \a bot, which stands in it (none: the ground has not said).
    struct GroundTick
    {
        uint32 SpellId = 0;
        int32 InMs = 0;
        float Damage = 0.0f;            // before absorbs
    };
    std::optional<GroundTick> NextGroundTick(Player* bot, WorldObject const* ground);

    /// The pending impacts (`NotePendingImpact`) announced for `exempt` (the unit they are meant to strike): when the
    /// first still to land does, and the last, in ms from now. False when none is pending.
    bool PendingImpactWindow(ObjectGuid exempt, int64& nextInMs, int64& lastInMs);

    /// One pending point impact (`NotePendingImpact`): its caster, the unit it is meant to strike, the spell, its centre,
    /// radius, the ms until it lands and its announcement's id.
    struct PendingImpactInfo
    {
        ObjectGuid Caster;
        ObjectGuid Exempt;
        uint32 SpellId = 0;
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;
        int64 InMs = 0;
        uint32 Spot = 0;
    };
    /// The pending point impacts of `spellId` (0: of every spell) still to land on the map instance.
    std::vector<PendingImpactInfo> PendingImpactsOf(uint32 mapId, uint32 instanceId, uint32 spellId);
    /// Gives the announced impact `spot` to another member: it stands in it, everyone else leaves it.
    void SetImpactExempt(uint32 spot, ObjectGuid exempt);

    /// How long before a pending impact (`NotePendingImpact`) lands `bot` has to start walking out of it: the walk from
    /// its spot to the impact's edge at its run speed, plus IMPACT_LEAD_MARGIN_MS for the scan, the turn and an escape
    /// spot round the other impacts landing beside it.
    constexpr uint32 IMPACT_LEAD_MARGIN_MS = 1400;
    uint32 ImpactLeadMs(Player const* bot, Hazard const& hazard);
    /// Whether `hazard` is a pending impact that lands later than its lead (`ImpactLeadMs`): the bot standing in it
    /// casts on and walks out once it is due.
    bool ImpactNotDue(Player const* bot, Hazard const& hazard);
    /// The time left before the bot has to walk out of the earliest pending impact it stands in (0 when one is due, -1
    /// when it stands in none): a cast or channel longer than this is cut by the walk.
    int32 ImpactDueInMs(Player* bot);

    /// What is left of the longest enemy root on `bot` in ms: 0 with none, -1 for one without an end.
    int32 EnemyRootLeftMs(Player const* bot);
    /// Whether an enemy root holds `bot` in a creature's running cast area or a pending impact and has to end now for its walk to
    /// leave in time (`BotRootBreak::Due`), or keeps it out of its shelter as the shelter's hazard comes (`BotShelterOrders::HeldOutside`).
    bool HeldInStrike(Player* bot);

    /// A boss script's frontal strike shown while it winds up (a scripted cone the spell data does not carry): a front
    /// arc of `radius` and full angle `arc` from the caster along its facing now, until `landsInMs` from now. `exempt`
    /// is the unit the strike is meant for (the tank): no hazard for it.
    void NotePendingCone(Unit const* caster, float radius, float arc, uint32 spellId, uint32 landsInMs,
        ObjectGuid exempt = ObjectGuid::Empty);

    /// The same front arc along `facing` instead of the caster's facing now.
    void NotePendingCone(Unit const* caster, float radius, float arc, float facing, uint32 spellId, uint32 landsInMs,
        ObjectGuid exempt = ObjectGuid::Empty);

    /// A beam that turns round its caster (a boss script's sweeping torrent): `reach` long and 2 * `beamHalfWidthYd` wide
    /// (a box along its bearing), shown to the bots as an arc of 2 * `beamHalfAngle`; it starts at `startBearing` in
    /// `startsInMs`, then turns `turn` (+1 counter-clockwise, -1 clockwise) at `rateRad` radians a second through
    /// `totalRad`. A later note of the same caster and spell replaces it. The bots see the part of the circle still to be
    /// swept as a front arc (`Hazard::Turn` and the sweep fields) and escape it by `SweepEscape`.
    void NotePendingSweep(Unit const* caster, float reach, float beamHalfAngle, float beamHalfWidthYd, float startBearing,
        float turn, float rateRad, float totalRad, uint32 startsInMs, uint32 spellId);

    /// One bot against a sweeping beam (`NotePendingSweep`), in the beam's own angles.
    struct SweepQuery
    {
        float CasterX = 0.0f;
        float CasterY = 0.0f;
        float Reach = 0.0f;             // the beam's reach from the caster's centre (the bot's combat reach added)
        float StartBearing = 0.0f;
        float Turn = 1.0f;
        float RateRad = 0.0f;           // radians a second
        float TotalRad = 0.0f;
        float BeamHalfAngle = 0.0f;     // the beam's half angle when it has no width in yards
        float BeamHalfWidthYd = 0.0f;   // > 0: the beam is a box this wide either side of its line (the bot's reach added)
        float ProgressRad = 0.0f;       // how far the beam has turned now
        uint32 StartsInMs = 0;          // the beam stands at its start bearing this long first
        float BotX = 0.0f;
        float BotY = 0.0f;
        float SpeedYd = 7.0f;           // the bot's run speed, yards a second
        float Clearance = 0.0f;         // the yards a spot keeps from the beam's edge
        // The bot's own offset of its spots, so a pack that leaves together does not stand on one spot: radians farther
        // behind the trailing edge or past the end bearing, and yards out from (or, negative, in toward) the caster.
        float SpreadRad = 0.0f;
        float SpreadYd = 0.0f;
    };

    enum class SweepPlace : uint8
    {
        OutOfReach,     // past the beam's reach
        Behind,         // in the part the beam has passed
        NeverSwept,     // past the beam's end bearing
        Ahead,          // in the part still to be swept, ahead of the beam: a walk the beam does not catch
        Caught          // in the beam, or ahead of it but caught before it gets out: crosses to the behind side
    };

    struct SweepEscapeResult
    {
        SweepPlace Place = SweepPlace::OutOfReach;
        std::vector<std::pair<float, float>> Points;   // best first; empty when the bot is safe where it stands
        float CatchSec = -1.0f;         // Ahead/Caught: seconds until the beam's edge reaches the bot where it stands
        // Ahead/Caught: whether the first point is reached at the run speed; false when it is caught on the way at run speed
        // and its walk clears the beam only at SWEEP_SPEED_BOOST times that speed (a speed or dash spell outruns it).
        bool RunSpeedClear = true;
        // Ahead: the beam reaches the bot later than its walk out takes plus SWEEP_LEAVE_SLACK_S; it stays where it stands
        // (Points empty) until then.
        bool Waiting = false;
        // Behind within SWEEP_HOLD_RAD of the beam's trailing edge, past its end bearing, or within SWEEP_HOLD_YD past its
        // reach: a bot that escaped there holds the spot (a walk from it can enter the sweep again).
        bool NearEdge = false;
    };

    /// Where a bot goes from a sweeping beam: nowhere behind it, past its end or past its reach; ahead of it, the shortest
    /// straight walk the turning beam does not catch on the way: behind it (back across its start edge before it turns),
    /// past its end bearing at the bot's distance from the caster or nearer it, or out past its reach; with none, the
    /// same walks at SWEEP_SPEED_BOOST times the run speed (`RunSpeedClear` false), then the shortest way to the behind side
    /// (across the beam at its distance from the caster) or out past its reach, the shorter first.
    /// An ahead bot whose shortest clear walk at run speed ends SWEEP_LEAVE_SLACK_S or more before the beam reaches it
    /// stays (`Waiting`).
    SweepEscapeResult SweepEscape(SweepQuery const& query);
    /// The nearest the caster a sweep escape's spot past the end bearing lies (a walk inward turns faster round it).
    constexpr float SWEEP_MIN_RADIUS_YD = 12.0f;
    /// The run speed a speed or dash spell gives, as a factor of the bot's own: the walks a bot outruns only with one.
    constexpr float SWEEP_SPEED_BOOST = 1.6f;
    /// The seconds an ahead bot keeps between its walk out and the beam reaching it before it leaves.
    constexpr float SWEEP_LEAVE_SLACK_S = 2.0f;
    /// How far behind the trailing edge (radians) and past the reach (yards) an escaped bot holds its spot.
    constexpr float SWEEP_HOLD_RAD = 0.5f;
    constexpr float SWEEP_HOLD_YD = 8.0f;
    char const* GetSweepPlaceName(SweepPlace place);

    /// A boss script's line strike shown while it winds up (a beam the spell data does not carry): a line `length` long
    /// and 2 * `halfWidth` wide from the caster along `facing`, until `landsInMs` from now. `exempt` is the unit the
    /// strike is meant for: no hazard for it.
    void NotePendingLine(Unit const* caster, float length, float halfWidth, float facing, uint32 spellId, uint32 landsInMs,
        ObjectGuid exempt = ObjectGuid::Empty);

    /// An aura on the bot that ends in an area spell at the bot (an aura row).
    struct CarriedArea
    {
        SpellAreaRow const* Row = nullptr;
        ObjectGuid AuraCastId;          // tells one mark from the next (a cast_members row: the cast)
        ObjectGuid Caster;              // a cast_members row: the creature that casts
        float Radius = 0.0f;
        int32 RemainingMs = 0;
        uint32 PeriodMs = 0;            // `CarriedAurasOf`: the aura lands its area at each of its ticks (0: as it ends)
        uint32 NextMs = 0;              // ... the first of them
        bool Marked = false;            // a cast_members row: the cast's script has marked this member
    };

    /// The part a member has in a cast_members cast.
    enum class CastMark : uint8
    {
        None = 0,       // the script marks nobody: anyone but the caster's victim may be hit
        Marked,         // it lands on this member
        Other           // it lands on other members
    };

    /// What one shape a least-bad drop lies in counts: \a member, the area would reach a member there; else it is an earlier drop or an
    /// effect. A bearer of an aura spares the members first. A bearer of a cast_members area (\a atEnd) stands in the ground it takes
    /// the drop in, which hurts it at once and for certain.
    constexpr float LeastBadCost(bool member, bool atEnd) { return member ? 10000.0f : atEnd ? 20000.0f : 100.0f; }
    /// ... at \a yd from its centre, \a radius its reach and \a clearance the margin asked round it: for an aura a spot in the margin alone hits
    /// nobody, and counts less than any spot inside a shape.
    constexpr float LeastBadShapeCost(bool member, bool atEnd, float yd, float radius, float clearance)
    {
        float const depth = radius + clearance - yd;
        return depth < 0.0f ? 0.0f : (!atEnd && yd > radius ? 1.0f : LeastBadCost(member, atEnd)) + depth;
    }
    /// ... and a place in the circle another bearer drops counts this many times a member: there each of the two circles hits both.
    constexpr float LEAST_BAD_BEARER = 3.0f;
    /// Of two bearers whose drops come too close, the one that keeps its place: the other picks around it.
    constexpr bool KeepsDrop(bool hasSpot, bool otherHasSpot, bool lower) { return hasSpot && otherHasSpot && lower; }
    /// ... and a walk to it that crosses ground, for a cast_members area.
    constexpr float LEAST_BAD_CROSSING = 5000.0f;

    /// Whether a member walks apart for a cast_members cast with \a remainingMs left.
    constexpr bool MembersWalkApart(int32 remainingMs, bool casterVictim, CastMark mark)
    {
        return remainingMs > 0 && remainingMs <= MEMBERS_LEAD_MS && (mark == CastMark::Marked || (mark == CastMark::None && !casterVictim));
    }

    /// The marks of the cast_members casts in progress. A creature has the same guid in every instance of its map, so a cast is named
    /// by its instance as well.
    class CastMarks
    {
    public:
        struct Cast
        {
            uint32 InstanceId = 0;
            ObjectGuid Caster;
            uint32 SpellId = 0;

            bool operator==(Cast const&) const = default;
        };

        void Note(Cast const& cast, GuidVector members, int64 landsAtMs, int64 nowMs);
        CastMark Of(Cast const& cast, ObjectGuid member, int64 nowMs) const;

    private:
        struct Entry
        {
            Cast What;
            GuidVector Members;
            int64 LandsAtMs = 0;
        };
        std::vector<Entry> _entries;
    };

    /// The players a cast_members cast of \a caster that has just begun lands on in \a landsInMs, when its script picks them at its
    /// begin and the players see them marked.
    void NoteCastMembers(Unit const* caster, uint32 spellId, GuidVector const& members, uint32 landsInMs);
    /// Where the areas of a cast_spots cast land, from the script that throws them, as it begins \a cast. A member on the move is
    /// elsewhere by the next scan: without this the scan takes the places it finds the members at then.
    void NoteCastSpots(Creature const* caster, Spell const* cast, std::vector<Position> const& spots);
    /// \a member's part in the cast of \a spellId that \a caster has in progress.
    CastMark CastMarkOf(Unit const* caster, uint32 spellId, ObjectGuid member);

    /// Whether `bot` carries an aura row's aura, or a creature that fights it is about to end a cast_members cast that may land the
    /// area at it; fills \a carried.
    bool GetCarriedArea(Player* bot, CarriedArea& carried);
    /// An area that ends or is dispelled this soon is not worth a step.
    constexpr int32 CIRCLE_LEAST_MS = 1500;
    /// Whether the members in the circle round a bearer step out of it: the bearer keeps its place (\a stays) and carries the circle for a while
    /// yet, \a leftMs (-1: it has no end) and until the dispel \a dispelMs from now (0: none is coming).
    constexpr bool LeavesCircle(bool stays, int32 leftMs, int64 dispelMs)
    {
        return stays && (leftMs < 0 || leftMs > CIRCLE_LEAST_MS) && (dispelMs <= 0 || dispelMs > CIRCLE_LEAST_MS);
    }

    /// Every aura on \a bot that ends in an area spell round it, with the creature that put it there.
    std::vector<CarriedArea> CarriedAurasOf(Player const* bot);

    /// The aura row of \a auraSpellId (null: the aura carries no area).
    SpellAreaRow const* CarriedAreaRowOf(uint32 auraSpellId);

    /// Where a bearer drops its area: outside every member shape (`EscapeQuery::Shapes`, with `Clearance`) and every
    /// effect, within the hold of the victim (when HasVictim), within `AnchorRange` of the anchor (when HasAnchor: the
    /// party's healer, or the tank for the healer itself) and within `MaxTravel` of the bot. Ranked: farthest from the
    /// away point when there is one (the target the dropped creature later charges), else nearest a gather point (an
    /// earlier drop's creature, when no reach row keeps the bot out of it), else farthest from the other members'
    /// centroid, then shortest travel.
    struct CarriedQuery
    {
        EscapeQuery Base;
        bool HasAnchor = false;
        float AnchorX = 0.0f;
        float AnchorY = 0.0f;
        float AnchorRange = 0.0f;
        float MaxTravel = 0.0f;
        bool HasCentroid = false;
        float CentroidX = 0.0f;
        float CentroidY = 0.0f;
        std::vector<std::pair<float, float>> Gather;
        // A spot far from this point ranks first (the target the dropped creature later charges, when a charge
        // row names it): the drop goes to the room edge away from it.
        bool HasAway = false;
        float AwayX = 0.0f;
        float AwayY = 0.0f;
        // > 0: the away ranking counts no farther than this (a spot past the room's wall ranks no better than one at it).
        float AwayCapYd = 0.0f;
        // The earlier drops' centroid (their reach is a shape): a spot near it ranks first, so the dropped
        // creatures stay on one side of the room.
        bool HasSide = false;
        float SideX = 0.0f;
        float SideY = 0.0f;
        uint32 SideCount = 0;
        // An encounter's carried aura drops no nearer than MinFromYd to this point (the no-go disk's centre).
        bool HasMinFrom = false;
        float MinFromX = 0.0f;
        float MinFromY = 0.0f;
        float MinFromYd = 0.0f;
        // The spot lies at least BeyondYd past the line through (BeyondX, BeyondY) along the unit direction (BeyondDirX,
        // BeyondDirY): a drop kept to one side of a point.
        bool HasBeyond = false;
        float BeyondX = 0.0f;
        float BeyondY = 0.0f;
        float BeyondDirX = 0.0f;
        float BeyondDirY = 0.0f;
        float BeyondYd = 0.0f;
    };

    /// Whether a spot satisfies every constraint of \a query (geometry only).
    bool IsCarriedSpotSafe(CarriedQuery const& query, float x, float y);

    /// The candidate spots, best first (geometry only); `EscapeSpot::Kind` is Ring for a spot around the bot and
    /// Straight for one beside a gather point.
    EscapeChoice ChooseCarriedSpot(CarriedQuery const& query);

    // ---- Creature rows (characters.bot_hazard_creature_reach / bot_hazard_creature_charge) ---------------------
    /// A creature that strikes the nearest player within `Reach` yd (`StillOnly`: only while it is not moving).
    struct CreatureReachRow
    {
        uint32 Entry = 0;
        float Reach = 0.0f;
        bool StillOnly = false;
        bool FromCentre = false;        // the reach runs from the creature's centre, not from its body's edge
        /// The distance between the two centres the creature strikes \a bot within.
        float CentreYd(Unit const* creature, Unit const* bot) const;
    };

    /// A creature that, while its summoner carries `SummonerAuraId`, runs at the nearest `TargetEntry` and stops on
    /// the first player within `InterceptRange` yd of it, else at `TargetReach` yd of the target.
    struct CreatureChargeRow
    {
        uint32 Entry = 0;
        uint32 TargetEntry = 0;
        uint32 SummonerAuraId = 0;
        float InterceptRange = 0.0f;
        float TargetReach = 0.0f;
        uint8 PreparePowerPct = 0;      // the summoner's power at which the still creatures already count as runners
        uint32 HitSpellId = 0;          // what the player it stops on takes (0: not known)
    };

    /// `bot_boss_arena`: the floor a boss encounter is fought on (`HasCentre` false: the boss's home position).
    struct BossArenaRow
    {
        uint32 Entry = 0;
        float Radius = 0.0f;
        bool HasCentre = false;
        float X = 0.0f;
        float Y = 0.0f;
        float Z = 0.0f;
    };

    /// Read the creature tables and `bot_boss_arena` (boot); logs the row counts.
    void LoadCreatureRows();
    BossArenaRow const* GetBossArena(uint32 entry);
    CreatureReachRow const* GetCreatureReach(uint32 entry);
    CreatureChargeRow const* GetCreatureCharge(uint32 entry);
    bool HasCreatureChargeRows();
    std::vector<uint32> GetCreatureChargeEntries();

    /// A charge the party's plan (`BotChargePlan`) expects a member to take: the summoner declares it for the member's
    /// projected loss and its defensives.
    struct ChargeHit
    {
        ObjectGuid Member;
        ObjectGuid Runner;
        ObjectGuid Summoner;
        uint32 SpellId = 0;
        int64 LandsAtMs = 0;            // game time
    };
    /// Replaces the charges expected by \a group's members.
    void SetChargeHits(ObjectGuid const& group, std::vector<ChargeHit> hits);
    /// The charges still to land that \a member takes / that the creatures of \a summoner deal.
    std::vector<ChargeHit> ChargeHitsOn(ObjectGuid const& member);
    std::vector<ChargeHit> ChargeHitsFrom(ObjectGuid const& summoner);

    /// Shared per-party scan counters: scans run vs reused.
    struct ScanStats
    {
        uint64 Run = 0;
        uint64 Reused = 0;
        uint64 OwnFallback = 0;     // a member too far from the cache centre scanned for itself
    };
    ScanStats GetScanStats();

    /// `Collect` for the combat layer: the hazards that are the same for every party bot (dynamic objects,
    /// hazard-aura creatures, hostile harmful area triggers whether or not the bot is inside - flagged by
    /// `Hazard::Inside`) come from a scan done once per group, per map instance, per world tick, centred on
    /// the first asker; the per-bot parts (cones cast at it, ground auras on it, the inside test) are added
    /// here. Pointers in the result are valid for the tick only.
    std::vector<Hazard> CollectShared(Player* bot, float searchRange);

    // ---- Harmful liquid ---------------------------------------------------------------
    // A magma or slime liquid hurts a unit standing in it: the LiquidType's SpellID is cast on the unit by the core
    // (Unit::UpdateLiquidStatusOnPositionChange; Waking Shores Lava 372339, 8% max health a second), or, with no
    // SpellID, magma deals the environmental lava tick. None of the scans above sees it: the bot is its own source.

    /// The liquid at a point, as the step-out reads it.
    struct LiquidContact
    {
        bool Contact = false;       // a magma/slime liquid whose surface touches a unit standing at the point
        bool Harmful = false;       // ... and it hurts (its SpellID is harmful, or magma with no SpellID)
        uint32 Entry = 0;           // LiquidType id
        uint32 SpellId = 0;         // LiquidType SpellID (0: none)
        float Level = 0.0f;
    };

    /// Whether a LiquidType with \a typeFlags hurts: magma with no SpellID, or any magma/slime whose SpellID is not
    /// a positive spell.
    bool IsHarmfulLiquidType(uint32 entry, uint32 typeFlags);

    /// IsHarmfulLiquidType, and \a bot is not immune to the school the liquid hurts with (its SpellID's, else fire).
    bool LiquidHarmsBot(Player* bot, uint32 entry, uint32 typeFlags);

    /// The magma/slime liquid at (x, y, z) for `bot` (contact: in, under or on the surface).
    LiquidContact GetLiquidContact(Player* bot, float x, float y, float z);

    /// Whether `bot` is in a hazard liquid now: in contact with a harmful magma/slime liquid (in, under or on its
    /// surface, where the core casts the liquid's SpellID or deals the lava tick) and not immune to environmental damage.
    bool InHarmfulLiquid(Player* bot, LiquidContact& contact);

    /// The nearest spot out of the liquid: rings round the bot, nearest first, a floor on the bot's level, no hazard
    /// liquid there or LIQUID_EXIT_CLEARANCE yd further out, and a complete walk (PATHFIND_NORMAL) to it.
    struct LiquidExit
    {
        bool Found = false;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        float Walk = 0.0f;
        uint32 Tried = 0, NoFloor = 0, InLiquid = 0, NoWalk = 0;
    };
    constexpr float LIQUID_EXIT_CLEARANCE = 1.5f;
    /// With \a destination (where the bot was walking when it stood in the liquid), the spots of the first ring that has
    /// one and the next LIQUID_EXIT_EXTRA_RINGS rings compete on walk + distance to it, so a bot crossing a strip leaves on
    /// the far side instead of stepping back and walking in again.
    constexpr uint32 LIQUID_EXIT_EXTRA_RINGS = 2;
    LiquidExit FindLiquidExit(Player* bot, G3D::Vector3 const* destination = nullptr);

    /// The nearest dry spot round a point that lies in a harmful magma/slime liquid (a creature's spawn or a guide point
    /// in a lava pool), for a bot that is to wait there: rings round the point, nearest first, a floor on the point's
    /// level, no hazard liquid there or LIQUID_EXIT_CLEARANCE yd round it, and a complete walk (PATHFIND_NORMAL) from the
    /// point to the spot, so the spot is on the floor the point's creature stands on; of a ring's spots, the one nearest the
    /// bot (the edge on the side it comes from). Not Found when the point is dry.
    LiquidExit FindDryPointNear(Player* bot, float px, float py, float pz);

    /// A walk's crossing of harmful liquid: the bot's navmesh path to (x, y, z) (PathGenerator, the bot's filter: a path
    /// crosses the shallow-liquid polys only when no dry way reaches the point) sampled every LIQUID_CROSS_STEP_YD along
    /// its first \a scanYd yards for contact with a harmful magma/slime liquid. \a Exit is the first sample past the last
    /// wet one that is dry and stays dry for LIQUID_EXIT_CLEARANCE further along the path: where a crossing ends. A path
    /// that is still wet at its last sample (an incomplete path ending in the liquid) has no exit.
    struct LiquidCrossing
    {
        bool Crosses = false;
        bool Exit = false;
        float ExitX = 0.0f, ExitY = 0.0f, ExitZ = 0.0f;
        float FirstWetYd = 0.0f;    // path yards from the bot to the first wet sample
        float WetYd = 0.0f;         // path yards sampled wet
        float ExitYd = 0.0f;        // path yards from the bot to the exit
        float Scanned = 0.0f;       // path yards sampled
        uint32 PathType = 0;
        uint32 Entry = 0;           // the first wet sample's LiquidType
        float PathEndX = 0.0f, PathEndY = 0.0f, PathEndZ = 0.0f;
    };
    constexpr float LIQUID_CROSS_STEP_YD = 1.0f;
    LiquidCrossing FindLiquidCrossing(Player* bot, float x, float y, float z, float scanYd);

    // ---- Environmental harm at a spot (breath, lava, fatigue) ---------------------------
    /// The environmental damage the core deals a player standing at (x, y, z) - the mirror of
    /// Player::UpdateLiquidMirrorTimerFlagsOnPositionChange and the tick conditions of Player::UpdateMirrorTimers.
    /// Slime with no SpellID is not harm: the core's slime tick is commented out. A magma/slime liquid whose LiquidType
    /// has a harmful SpellID is lava (the core skips the tick and applies the spell instead). Nothing harms a
    /// player the core treats as immune (Player::IsImmuneToEnvironmentalDamage).
    enum class SpotHarm : uint8 { None, Breath, Lava, Fatigue };
    char const* SpotHarmName(SpotHarm harm);
    SpotHarm SpotHarmAt(Player* bot, float x, float y, float z);

    /// The point a bot moves to off a harmful spot. Breath: the surface straight above when the line up is clear
    /// (`surface`), else the nearest surface point within SAFE_POINT_MAX_YD that the bot sees in a straight line from where
    /// it is (`surface_ring`). Otherwise (and for lava and fatigue) a ring search nearest first out to SAFE_POINT_MAX_YD:
    /// a point with a floor on the bot's level, no harm there, and a complete PATHFIND_NORMAL walk to it (`ring`).
    /// `Straight` is a straight swim (no path).
    struct SafePoint
    {
        bool Found = false;
        bool Straight = false;
        char const* Kind = "none";
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        float Level = 0.0f;         // the liquid surface the bot is under (breath), 0 otherwise
        uint32 Tried = 0, NoFloor = 0, Harmful = 0, NoWalk = 0, NoSight = 0;
    };
    constexpr float SAFE_POINT_MAX_YD = 30.0f;
    SafePoint FindSafePoint(Player* bot, SpotHarm harm);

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
