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

#ifndef TRINITY_BOT_BLOW_HEAL_H
#define TRINITY_BOT_BLOW_HEAL_H

#include "Define.h"
#include <optional>
#include <utility>
#include <vector>

/// The healing before a timed blow: a hit the server already knows the moment and the members of. The healer has each member above what the
/// blow takes before it lands. Pure rules; `BotRotationMgr::PlanBlowOrders` reads the members and `RunBlowOrders` casts.
namespace BotBlowHeal
{
    struct Config
    {
        float MinPct = 30.0f;           // a hit that takes less of the maximum health is the rotation's to heal
        float SparePct = 3.0f;          // the health a member keeps after the blow
        uint32 LandSlackMs = 150;       // a heal lands at least this long before the blow
        uint32 GcdMs = 1000;            // the time an instant heal takes from the healer
        uint32 DrainMs = 12000;         // damage under way that takes a member's whole health within this time is healed like a blow
        float AmbientShare = 0.7f;      // of the healing a member receives without a paid cast, the part that is taken to go on ...
        uint32 AmbientFromMs = 2000;    // ... from this moment on
        uint32 NearMs = 2000;           // a death farther ahead than this is still the healer's to turn
        float TakenShare = 0.4f;        // a heal that fills less than this share of its amount waits while the blow is farther than TogetherMs
        uint32 KeepMs = 12000;          // a heal with a cooldown is kept for a strike on several members this near, no longer
        uint32 LongMs = 20000;          // one that recovers within this is part of the healing between strikes and is never kept
        uint32 TogetherMs = 2500;       // members whose blows land this close to each other are weighed together, a later one after them
    };

    /// A member before the blow. Amounts are health points.
    struct Member
    {
        float Health = 0.0f;
        float Max = 1.0f;
        float Absorb = 0.0f;
        float Blow = 0.0f;              // what the blow takes before absorbs
        float Loss = 0.0f;              // the other damage it takes until then
        float Heals = 0.0f;             // the healing already under way that lands until then
    };

    /// One hit of the damage under way or healing on its way, in time order; \a Amount is negative for healing.
    struct Beat
    {
        uint32 Ms = 0;
        float Amount = 0.0f;
    };
    /// The beat that takes the last of \a health (no more than \a max) and \a absorb, within `DrainMs`; nothing when the member lives.
    TC_GAME_API std::optional<std::size_t> DrainedBy(float health, float max, float absorb, std::vector<Beat> const& beats, Config const& config);

    /// Adds to \a member what the first \a count of \a beats take and give before its blow: only the healing that fills health missing then.
    TC_GAME_API void CountBefore(Member& member, std::vector<Beat> const& beats, std::size_t count);

    /// The healing that lands on a member after a blow: none for \a FirstMs, then \a PerSec.
    struct Flow
    {
        float PerSec = 0.0f;
        uint32 FirstMs = 0;
    };
    /// What a blow and the certain damage that follows it (\a after, ms from the blow, in time order) take in all from a member healed by
    /// \a flow meanwhile: the most health it is ever down, so what it has to stand at before the blow to outlive the whole train.
    TC_GAME_API float TrainOf(float strike, std::vector<Beat> const& after, Flow const& flow);

    /// Whether the \a certain damage kills a member within `NearMs`, with the healing under way among the beats and \a next, the healer's next
    /// heal on it, counted. \a certain and \a next in one time order are not needed.
    TC_GAME_API bool DiesSoon(float health, float max, float absorb, std::vector<Beat> certain, std::optional<Beat> next, Config const& config);
    /// The same with the ms until that death; nothing when the member lives that long.
    TC_GAME_API std::optional<uint32> DiesInMs(float health, float max, float absorb, std::vector<Beat> certain, std::optional<Beat> next, Config const& config);

    /// The part of a heal of \a amount that a member at \a health of \a max takes in when it lands after \a castMs, with damage of
    /// \a perSec running until then.
    TC_GAME_API float TakenIn(float amount, float health, float max, float perSec, uint32 castMs);

    /// Whether a heal of \a amount of which only \a taken fills missing health is better kept for a later hit: the blow at \a landMs leaves time for it.
    TC_GAME_API bool Wasted(float taken, float amount, uint32 landMs, Config const& config);

    /// Whether a heal with a cast time waits for the member's first loss: nothing is missing now, and a cast begun after the next hit still lands
    /// before the blow.
    TC_GAME_API bool WaitsForLoss(float health, float max, uint32 castMs, uint32 landMs, Config const& config);

    /// Which of the members are healed first, by the ms until their blows \a landMs: the first one's and those together with it.
    TC_GAME_API std::vector<bool> FirstOf(std::vector<uint32> const& landMs, Config const& config);

    struct Heal;
    /// Leaves in \a shorts the members that fall before the healer's heal after the next one lands, in \a afterNextMs: the others have that one. Unchanged when
    /// none of them falls so soon, or none that does is helped by one of \a heals in time.
    TC_GAME_API void KeepUrgent(std::vector<float>& shorts, std::vector<uint32> const& landMs, std::vector<Heal> const& heals, uint32 afterNextMs, Config const& config);

    /// Whether the healer, dead in \a deadMs unless healed, gives itself the next heal: its own heal of \a ownMs still lands in time when begun now, and no
    /// longer after a cast that keeps it busy for \a nextMs.
    constexpr bool SelfFirst(uint32 deadMs, uint32 ownMs, uint32 nextMs, Config const& config)
    {
        return ownMs + config.LandSlackMs <= deadMs && nextMs + ownMs + config.LandSlackMs > deadMs;
    }

    /// Leaves in \a shorts the members the strike itself kills (\a falls), where one of \a heals helps one of them before it lands: whoever is short only for
    /// what follows the strike is healed after it. Unchanged when it kills none that a heal helps.
    TC_GAME_API void KeepFalling(std::vector<float>& shorts, std::vector<bool> const& falls, std::vector<uint32> const& landMs, std::vector<Heal> const& heals,
        Config const& config);

    /// Whether a cast now, with its global cooldown of \a gcdMs, leaves no time for an instant heal before a blow in \a landMs.
    constexpr bool KeepsHandFree(uint32 landMs, uint32 gcdMs, Config const& config) { return landMs > config.LandSlackMs && landMs < gcdMs + config.LandSlackMs; }

    struct Standing
    {
        float Before = 0.0f;            // the health the blow finds, by what is under way
        float Need = 0.0f;              // the health it has to find
        float Short = 0.0f;             // the healing still missing, as far as the maximum health lets it in; 0: none
        bool Beyond = false;            // the blow takes more than the maximum health: healing alone does not save it
    };
    TC_GAME_API Standing StandingOf(Member const& member, Config const& config);

    /// Whether a heal with a cooldown is kept for after a strike on several members \a strikeInMs from now (0: none ahead): spent now it is not back
    /// by then. \a chargesLeft are those it has after this cast, \a backInMs the time until the next one, \a recoveryMs its whole recovery.
    TC_GAME_API bool KeepsForStrike(uint32 strikeInMs, uint32 chargesLeft, uint32 backInMs, uint32 recoveryMs, Config const& config);

    /// The healer's hand at a strike on the party \a strikeInMs from now (0: none is being cast). A cast time heal that ends within `AFTER_STRIKE_MS` of it
    /// is in as the members stand lowest.
    constexpr uint32 AFTER_STRIKE_MS = 400;
    constexpr bool LandsAfterStrike(uint32 strikeInMs, uint32 castMs) { return strikeInMs && castMs > strikeInMs && castMs <= strikeInMs + AFTER_STRIKE_MS; }
    /// Whether a cast of \a castMs with its global cooldown of \a gcdMs still keeps the healer busy when the strike lands, and heals nobody of it.
    constexpr bool BusyAtStrike(uint32 strikeInMs, uint32 castMs, uint32 gcdMs)
    {
        return strikeInMs && (castMs > gcdMs ? castMs : gcdMs) > strikeInMs && !LandsAfterStrike(strikeInMs, castMs);
    }
    /// Whether an instant heal with a short recovery of \a recoveryMs is kept for the moment after that strike: it is the last charge, near enough to the
    /// strike, and spent now it is not back by then.
    constexpr uint32 KEEP_INSTANT_MS = 4000;
    constexpr bool KeepsInstant(uint32 strikeInMs, uint32 chargesLeft, uint32 backInMs, uint32 recoveryMs)
    {
        return strikeInMs && strikeInMs <= KEEP_INSTANT_MS && !chargesLeft && recoveryMs >= KEEP_INSTANT_MS && backInMs > strikeInMs;
    }
    /// A member the strike leaves at \a AfterPct of its health.
    struct Struck
    {
        float AfterPct = 100.0f;
        bool Tank = false;
    };
    /// The member the healer's prepared heal goes to: the lowest after the strike, one other than the tank before it, none that keeps `PREPARED_BELOW_PCT`.
    constexpr float PREPARED_BELOW_PCT = 85.0f;
    TC_GAME_API std::optional<std::size_t> PreparedFor(std::vector<Struck> const& members);

    /// Whether a member walks out of a strike while it is cast: it needs \a leaveMs for that (0: no way out), and the cast takes \a castMs. A circle
    /// too wide for that strikes for sure.
    constexpr bool WalksOut(uint32 leaveMs, uint32 castMs) { return leaveMs && leaveMs <= castMs; }

    /// Whether the \a strike alone, the blow without what follows it, takes the last of a member's health.
    TC_GAME_API bool FallsTo(Member const& member, float strike);

    /// Whether a kept heal is spent on a falling tank after all: no other heal, \a others as the time each takes and what it gives, lands before
    /// the tank is dead in \a deadMs and gives what the tank loses meanwhile.
    TC_GAME_API bool SpendsOnTank(std::vector<std::pair<uint32, float>> const& others, float lossPerSec, uint32 deadMs, Config const& config);

    /// One heal of the healer aimed at one member.
    struct Heal
    {
        uint32 Spell = 0;
        std::size_t Target = 0;
        uint32 CastMs = 0;
        std::vector<float> Amounts;     // on each member
        bool Kept = false;              // `KeepsForStrike`
        float Restores = 0.0f;          // the missing health it fills on a target below `FULL_HEAL_PCT`, past what that one is short of
        float Mana = 0.0f;              // what it costs
        float Fills = 0.0f;             // the missing health it fills in the whole party, each member's counted by the share of its health it misses
        float Share = 1.0f;             // the share of the whole heal that is not overhealing
    };
    /// The heal to cast now, \a landMs before the blow, for the members' missing healing \a shorts: one that lands in time, first the one
    /// that brings the most members over, then the one that gives the most of what is missing for its time, on a
    /// member that stands low all it fills. Of those that each leave nobody short, first those on a member that stands low, then the one that fills the most
    /// of the party's missing health for its time, less the share of it that is overhealing; where none does, the one that costs the least mana: what the
    /// dearer one heals beyond the blow is no use then. Of heals that do about as well (`SAME_WORTH`) the first of \a heals goes, which come in the
    /// order of the rotation. A kept one comes after every other that brings as many over, and is not cast when it brings nobody. The
    /// healer, \a self of the members,
    /// counts twice: the others live by it. Nothing when none gives any.
    constexpr float SAME_WORTH = 0.9f;
    TC_GAME_API std::optional<std::size_t> Pick(std::vector<float> const& shorts, std::vector<Heal> const& heals, uint32 landMs, Config const& config,
        std::size_t self = std::size_t(-1));

    /// A member that dies in \a DeadMs without a heal, and the cast time of the healer's fastest heal on it.
    struct Dying
    {
        uint32 DeadMs = 0;
        uint32 HealMs = 0;
    };

    /// Whether the healer's ordered dispel goes before its \a heal: the aura takes \a lossPoints more of its bearer's health than the heal gives of
    /// what is \a shorts, unless that heal brings a member over a blow, by \a landMs, that leaves no time for the heal after the dispel.
    /// \a removed: what of each member's shortfall is the aura's own ticks, which the dispel takes off with it.
    TC_GAME_API bool DispelFirst(float lossPoints, Heal const& heal, std::vector<float> const& shorts, std::vector<uint32> const& landMs,
        std::vector<float> const& removed, Config const& config);

    /// Whether a cast in progress is broken for the dispel of an aura that kills its bearer: it keeps nobody alive and does not end in a moment.
    constexpr bool DispelBreaksCast(uint32 leftMs, bool saves)
    {
        return !saves && leftMs > 500;
    }

    /// Whether the healer's ordered dispel goes before the heal on the falling \a tank: the aura takes \a lossPoints, all the \a health its bearer
    /// has left, and the tank still lives until a heal cast after the dispel.
    TC_GAME_API bool DeadlyDispelFirst(float lossPoints, float health, Dying const& tank, Config const& config);

    /// A member a heal to full may go to.
    struct Falling
    {
        float HealthPct = 100.0f;
        bool Dies = false;              // before the healer's next heal turns it (`DiesSoon`)
        bool Tank = false;
        bool Self = false;
        bool Threatened = false;        // of the tank: its loss ahead outruns its healing
        bool LivesFull = false;         // it lives through the same hits at full health
        bool Saved = false;             // the healer's next heal, cast on it, keeps it alive
        bool Answers = false;           // it has a defensive of its own ready that takes something off the hits
        uint32 DeadMs = 0;              // until it is dead (0: at any moment)
    };
    /// The member that takes a heal to full now: one that dies without it, with this much of its health or less, so that most of the heal goes in. The
    /// tank before the others, then those the healer's next heal does not save: the healer itself, then the first to die. While the tank is threatened only
    /// it and the healer itself take the heal. Nothing when all live.
    constexpr float FULL_HEAL_PCT = 50.0f;
    /// A member other than the tank at this much of its health or less takes it too when known hits kill it within `LAST_MOMENT_MS`, it lives through them
    /// at full health (`Falling::LivesFull`), the healer's next heal does not save it, and nobody else dies or stands at `FALLS_PCT` or less. Until
    /// that moment it may walk out of the hits, be healed or press what it has.
    constexpr float BLOW_HEAL_PCT = 80.0f;
    constexpr uint32 LAST_MOMENT_MS = 600;
    /// A member with an answer of its own ready (`Falling::Answers`) has it pressed until this long before its death.
    constexpr uint32 OWN_ANSWER_MS = 300;
    /// Whether the healer's own immunity goes before the heal to full it would cast on itself (\a onItself): it is \a ready, and the heal
    /// \a bars it. The immunity ends the loss, the healer heals itself behind it, and the heal is left for another member. Not for a tank,
    /// whose creatures would go for the party.
    constexpr bool ImmunityFirst(bool onItself, bool tank, bool ready, bool bars) { return onItself && !tank && ready && bars; }
    /// Whether the healer that the heal to full would save waits for that immunity: only a global cooldown, \a globalMs of it left, keeps it back, and
    /// the healer lives \a deadInMs at least (the next hit when its death is not foreseen; 0: not known), long enough to cast it `IMMUNITY_SPARE_MS` after it.
    constexpr uint32 IMMUNITY_SPARE_MS = 200;
    constexpr bool WaitsForImmunity(bool onItself, bool tank, uint32 globalMs, bool bars, uint32 deadInMs)
    {
        return onItself && !tank && bars && globalMs && globalMs + IMMUNITY_SPARE_MS < deadInMs;
    }
    TC_GAME_API std::optional<std::size_t> FullHealOn(std::vector<Falling> const& members);

    /// A member at this much of its health or less without the heal to full has the reason named (`NoFullHeal`).
    constexpr float NAMED_PCT = 25.0f;
    /// What stands between a low member and the heal to full.
    struct FullHealFacts
    {
        bool Acts = true;               // the healer is not stunned or silenced
        bool Ready = true;              // the heal has recovered
        bool Free = true;               // no global cooldown and no order of its own holds the cast
        bool Bars = false;              // an aura on the member refuses it (Forbearance)
        bool Reach = true;
        bool Sight = true;
        bool Targets = true;            // no aura parts healer and member
        bool Dies = true;
        bool TankFirst = false;         // it is kept for the threatened tank
    };
    /// Why the heal to full does not go to a member, null when nothing keeps it back.
    TC_GAME_API char const* NoFullHeal(FullHealFacts const& facts);

    /// The ms until a member at \a nowPct that loses \a lossPctPerSec and is healed \a healPctPerSec is out of health; the largest value when it lives.
    TC_GAME_API uint32 RunsOutMs(float nowPct, float lossPctPerSec, float healPctPerSec);

    /// A member at `FALLS_PCT` of its health or less that loses it as fast as over the last seconds is dead within `FALLS_MS`, before the
    /// healer's next heal lands: whatever strikes it, known ahead or not.
    constexpr float FALLS_PCT = 30.0f;
    constexpr uint32 FALLS_MS = 1200;
    /// Whether a member at \a healthPct that lost \a lostPct over the last \a overMs falls that way.
    TC_GAME_API bool FallsByLoss(float healthPct, float lostPct, uint32 overMs);

    /// Whether an ordered external breaks the healer's own cast, \a castLeftMs of it left: the member is dead (\a deadInMs) before the external
    /// could follow the cast by `PRESS_SPARE_MS`, and the cast itself keeps nobody alive (\a saves).
    constexpr uint32 PRESS_SPARE_MS = 300;
    constexpr bool ExternalBreaksCast(uint32 castLeftMs, uint32 deadInMs, bool saves)
    {
        return !saves && castLeftMs + PRESS_SPARE_MS >= deadInMs;
    }

    /// The tank falls when its health runs out this soon.
    constexpr uint32 TANK_FALLS_MS = 6000;

    /// Whether a member needs a long answer now: it dies for sure (\a dies), or the auras on it leave it no more than \a sparePct.
    constexpr bool DiesWithout(bool dies, float healthPct, float aurasLowestPct, float sparePct)
    {
        return dies || (aurasLowestPct + 1.0f < healthPct && aurasLowestPct <= sparePct);
    }
    /// Whether what the party's plan keeps for a later moment stays kept: until the member dies without it (\a dies) or its auras call for it
    /// (\a aurasCall), and while another answer covers it (\a covered).
    constexpr bool KeepsForPlan(bool aurasCall, bool dies, bool covered) { return (!aurasCall && !dies) || covered; }

    /// Whether the healer, busy for \a startMs, heals each of \a members before it dies, one after the other, the first to die first.
    TC_GAME_API bool HealsAll(uint32 startMs, std::vector<Dying> members, Config const& config);

    /// A member that is \a Short of what it needs by \a LandMs, and the healer's heal that gives it the most for its time.
    struct Missing
    {
        uint32 LandMs = 0;
        float Short = 0.0f;
        uint32 HealMs = 0;
        float Amount = 0.0f;
    };
    /// Whether the healer, busy for \a startMs, gives each of \a members what it is short of before its blow, one after the other, the first blow first.
    TC_GAME_API bool FillsAll(uint32 startMs, std::vector<Missing> members, Config const& config);

    /// A member under the damage known to come to it and the healing it gets without a new cast (\a Beats, in time order).
    struct Patient
    {
        float Health = 0.0f;
        float Max = 1.0f;
        float Absorb = 0.0f;
        std::vector<Beat> Beats;
    };
    /// A heal of the healer aimed at \a Target, with what it gives each member. \a Uses: how often it is cast within `DrainMs`.
    struct Cure
    {
        uint32 Spell = 0;
        std::size_t Target = 0;
        uint32 HealMs = 0;
        uint32 Uses = 0;
        std::vector<float> Amounts;
    };
    /// Whether the healer, busy for \a startMs, brings all \a members through the whole of their beats within `DrainMs`: one heal after the other, each on the
    /// member that dies first, the one that gives those that die the most for its time.
    TC_GAME_API bool OutlivesAll(uint32 startMs, std::vector<Patient> members, std::vector<Cure> cures, Config const& config);

    /// Whether a link that evens the health of those in its circle (\a heldPct, percent of each one's maximum) saves the lowest, the first of whom dies in
    /// \a firstMs: its first beat comes in time, and evened the lowest stands `LINK_GAIN_PCT` higher.
    constexpr float LINK_BELOW_PCT = 50.0f;     // one above this is not linked for
    constexpr float LINK_GAIN_PCT = 15.0f;
    constexpr uint32 LINK_BEAT_MS = 1000;
    TC_GAME_API bool LinkSaves(std::vector<float> const& heldPct, uint32 firstMs, Config const& config);

    /// Whether the healer's next heal goes on its falling \a tank before the \a others that die without one: they are all healed in time after it, or
    /// the tank does not live until the heal after the first of them. A tank that lives until every other has had its heal has the next one after them. A tank that no heal reaches in time gives way: the others live by theirs.
    TC_GAME_API bool TankFirst(Dying const& tank, std::vector<Dying> const& others, Config const& config);

    /// Whether a heal under way on the falling tank, in \a castLeftMs, is kept over a blow on another member in \a landMs: every heal that lands before it.
    constexpr bool TankHealStands(uint32 castLeftMs, uint32 landMs) { return castLeftMs < landMs; }

    /// Whether the healer drops its cast that ends in \a castLeftMs and gives \a amounts: it gives none of what is missing, and a heal of
    /// \a fastestMs lands before the blow when begun now and no longer when begun after it.
    TC_GAME_API bool DropsCast(std::vector<float> const& shorts, std::vector<float> const& amounts, uint32 castLeftMs, uint32 fastestMs, uint32 landMs,
        Config const& config);
}

#endif
