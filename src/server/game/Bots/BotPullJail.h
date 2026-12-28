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

#ifndef TRINITYCORE_BOT_PULL_JAIL_H
#define TRINITYCORE_BOT_PULL_JAIL_H

#include "Define.h"
#include <algorithm>

/// When the puller of a chained gather waits before the leg of a creature that imprisons members (a jailer:
/// `BotPullApproachOrders::Jails`), on plain values. The prison is broken by the damage dealers beside it, and the jailer casts it
/// seconds after its aggro: a puller that is far ahead of its party then stands alone in its prison with the whole pack on it.
/// In the +19 to +25 Den of Nalorakk references a damage dealer stands within 6 yd of the tank at every one of 44 Glacial Tombs,
/// and the second nearest one within 40 yd as the jailer is tagged, 8 to 12 s before the first of them.
namespace BotPullJail
{
    /// The damage dealers that have to be near: two, or every living one of fewer.
    constexpr uint32 DEALERS = 2;
    /// Near enough for the jailer's leg: they reach the puller before the first prison.
    constexpr float NEAR_YD = 25.0f;
    /// Near enough for a walk on to a further creature once the jailer fights.
    constexpr float CLOSE_YD = 15.0f;
    /// The puller waits for its party this far from the jailer's pack: outside its reach, a short walk from the draw.
    constexpr float HOLD_YD = 38.0f;
    /// A jailer that walks off while the puller waits is let this much farther away before the walk goes on.
    constexpr float HOLD_SLACK_YD = 10.0f;
    /// A pack this near a jailer is not drawn without it: the leg waits as the jailer's own.
    constexpr float BESIDE_YD = 30.0f;
    /// A further creature this near is drawn from where the puller stands.
    constexpr float DRAW_YD = 28.0f;
    /// The farthest creature the puller walks on to in one go once the jailer fights: a longer walk ends as the first prison lands, with
    /// the party still on its way.
    constexpr float WALK_ON_YD = 40.0f;
    /// A creature the puller brings to the jailer's fight (`View::Beside`) may lie farther away: the puller stands still this long before a prison lands,
    /// for its party to close up on it, and until the prisons are broken.
    constexpr uint32 PRISON_STAND_MS = 2500;
    /// What such a stand and the breaking of the prisons add to the walk.
    constexpr uint32 PRISON_PAUSE_MS = 9000;
    /// The puller's yards a second on foot.
    constexpr float WALK_YD_S = 7.0f;
    /// The longest wait for the party before the jailer's leg, and before a further one.
    constexpr uint32 PARTY_MS = 8000;
    constexpr uint32 FOLLOW_MS = 4000;
    /// The longest all of a gather's waits last: an instance hazard and the warning before it.
    constexpr uint32 HELD_MAX_MS = 35000;
    /// The party is together at the stand this long after the draw; an instance hazard before that parts it.
    constexpr uint32 TOGETHER_MS = 4000;

    enum class Wait : uint8
    {
        None,       // the leg goes on
        Hazard,     // an instance hazard would come before the party stands together at the jailer: each member shelters where it is
        Party,      // too few damage dealers are near
        Prison,     // a prison is about to land or holds a member: it is broken with the party together
        Leave,      // the further creature is left to a later pull
        Cover,      // an instance hazard interrupts the draw: the puller waits it out with what it drew (`BotShelterPlan::PausesDraw`); no answer of `Decide`
        Healer,     // the healer is out of reach behind: the puller stands until it closed up (`BotPullLead::Waits`); no answer of `Decide`
        Member,     // a member is held away from the party: the puller goes no farther until it is back (`BotHeldMember::Waits`); no answer of `Decide`
        Trail,      // a drawn creature far behind would cut past creatures nobody has pulled (`BotTrailWait::Waits`); no answer of `Decide`
        Health      // the puller's health is low: it stands until it is back (`BotPullApproach::WaitsForHealth`); no answer of `Decide`
    };

    inline char const* WaitName(Wait wait)
    {
        switch (wait)
        {
            case Wait::None:   return "none";
            case Wait::Hazard: return "hazard";
            case Wait::Party:  return "party";
            case Wait::Prison: return "prison";
            case Wait::Leave:  return "leave";
            case Wait::Cover:  return "cover";
            case Wait::Healer: return "healer";
            case Wait::Member: return "member";
            case Wait::Trail:  return "trail";
            case Wait::Health: return "health";
        }
        return "?";
    }

    struct View
    {
        bool LegJails = false;      // the leg's pack holds a jailer or stands beside one
        bool Waiting = false;       // the puller waits for its party before this leg already
        bool JailerFights = false;  // a jailer fights the party already
        float LegYd = 0.0f;         // the puller's distance to the nearest creature of the leg
        bool HazardMeets = false;   // an instance hazard would meet the puller on the way
        bool AtStand = false;       // the leg's creature stands where the gather is brought to: the puller walks there with or without it
        bool Beside = false;        // the leg's creatures are brought to the jailer's fight: a further leg of its gather or the next pull, no boss
        bool UnderWay = false;      // the puller is on a leg beyond WALK_ON_YD it has gone on to
        int32 PrisonMs = -1;        // to the landing of the next prison (below 0: not known)
        bool Prisoned = false;      // a prison holds a member
        uint32 StoodMs = 0;         // stood for this prison already: one that does not come is not waited for longer than PRISON_PAUSE_MS
        uint32 Dealers = 0;         // living damage dealers
        uint32 Near = 0;            // of them within NEAR_YD of the puller
        uint32 Close = 0;           // of them within CLOSE_YD
        uint32 PartyMs = 0;         // waited for the party before this leg
        uint32 HeldMs = 0;          // all waits of the gather
        uint32 FoughtHeldMs = 0;    // of them those since its first creature fought (`HeldFighting`)
    };

    /// The waits of a gather that count against a further leg: those since its first creature fought. A hazard the party waited out before that kept
    /// no drawn creature waiting. \a contactHeldMs is what the gather had waited at that contact; a walk that is no gather, or has fought nothing yet
    /// (\a contact false), counts all of \a heldMs.
    constexpr uint32 HeldFighting(bool contact, uint32 heldMs, uint32 contactHeldMs)
    {
        return contact ? heldMs - std::min(heldMs, contactHeldMs) : heldMs;
    }

    /// How long the walk to the leg stands still for a prison that lands before its end.
    constexpr uint32 PauseMs(View const& view)
    {
        return view.PrisonMs >= 0 && float(view.PrisonMs) >= view.LegYd / WALK_YD_S * 1000.0f ? 0 : PRISON_PAUSE_MS;
    }

    /// The puller's milliseconds to where it draws the leg from.
    constexpr uint32 DrawWalkMs(View const& view) { return uint32(std::max(0.0f, view.LegYd - DRAW_YD) / WALK_YD_S * 1000.0f); }

    /// Whether the leg is drawn before the next prison lands: nobody is held, and the walk to the draw ends first.
    constexpr bool DrawnBeforePrison(View const& view, uint32 followMs)
    {
        return !view.Prisoned && view.PrisonMs >= 0 && uint32(view.PrisonMs) >= DrawWalkMs(view) + followMs;
    }

    /// What members within NEAR_YD of the puller need to close up on it once it stands.
    constexpr uint32 CLOSE_UP_MS = uint32((NEAR_YD - CLOSE_YD) / WALK_YD_S * 1000.0f);

    constexpr Wait Decide(View const& view)
    {
        uint32 const need = std::min(view.Dealers, DEALERS);
        if (view.JailerFights)
        {
            if (view.LegYd <= DRAW_YD)
                return Wait::None;
            // The party beside the puller comes along to a leg it draws before the prison lands: they stand together there as well.
            bool const drawn = view.Close >= need && DrawnBeforePrison(view, 0);
            bool const prison = view.StoodMs < PRISON_PAUSE_MS && !drawn
                && (view.Prisoned || (view.PrisonMs >= 0 && uint32(view.PrisonMs) <= PRISON_STAND_MS));
            if (view.UnderWay)
                return prison && view.FoughtHeldMs < HELD_MAX_MS ? Wait::Prison : Wait::None;
            if (view.LegYd > WALK_ON_YD)
            {
                if (!view.Beside || (!view.AtStand && ((view.PrisonMs < 0 && !view.Prisoned) || view.HazardMeets || view.FoughtHeldMs >= HELD_MAX_MS)))
                    return Wait::Leave;
                if (prison)
                    return Wait::Prison;
            }
            // Members near behind it have closed up at the leg before the prison lands.
            if (view.Close >= need || (view.Near >= need && DrawnBeforePrison(view, CLOSE_UP_MS)))
                return Wait::None;
            // No wait in the open for a hazard to come: the party and the shelter are at the stand.
            if (view.AtStand && (view.HazardMeets || view.PartyMs >= FOLLOW_MS))
                return Wait::None;
            return view.PartyMs < FOLLOW_MS ? Wait::Party : Wait::Leave;
        }
        if (!view.LegJails || view.HeldMs >= HELD_MAX_MS)
            return Wait::None;
        if (view.HazardMeets)
            return Wait::Hazard;
        if (view.LegYd <= HOLD_YD + (view.Waiting ? HOLD_SLACK_YD : 0.0f) && view.Near < need && view.PartyMs < PARTY_MS)
            return Wait::Party;
        return Wait::None;
    }

    /// Whether a jailer that fights the party holds the puller's walk to a further creature. The last creatures of a fight the puller walked
    /// on from (\a allLeft: no other jailer fights) die to the dealers behind it, unless the next pull is brought to them (\a overlap).
    constexpr bool Holds(bool fights, bool allLeft, bool overlap) { return fights && (overlap || !allLeft); }

    /// The share of its health at which a jailer counts as dead for the next pull: the dealers end it before the puller
    /// stands at the next pack.
    inline constexpr float NEARLY_DEAD_PCT = 5.0f;
    constexpr bool NearlyDead(float healthPct) { return healthPct <= NEARLY_DEAD_PCT; }

    /// Whether the puller draws the next pull while a jailer fights the party: it does not. The prisons and strikes
    /// of such a creature leave the party no room for a second pack; the next pull waits for its death, or until it is
    /// `NearlyDead`: the tanks of stored runs set out as it falls.
    constexpr bool DrawsNext(bool jailerFights) { return !jailerFights; }

    /// Whether a member strikes a creature while the puller draws a gather: a prison that holds a member (\a prison) wherever the gather's wait point lies, since
    /// it draws nothing; any other creature by the gather's own rule (\a gatherAllows).
    constexpr bool StrikesInDraw(bool prison, bool gatherAllows) { return prison || gatherAllows; }

    /// Whether the decision to go on stands for the rest of the leg: the puller is as near as it waits, so the party it leaves
    /// behind on the last yards does not stop it again.
    constexpr bool Settles(View const& view) { return view.JailerFights ? !view.UnderWay && view.LegYd <= WALK_ON_YD : view.LegYd <= HOLD_YD; }

    /// The party gathers on its tank for a prison no earlier than this before it lands. The members' prisons then stand within one area cast of each other.
    /// Players do the same: they stand together before and after it, and leave the strike's area together.
    constexpr int32 MUSTER_LEAD_MS = 6000;
    /// A strike this soon after a prison meets the members still held by it: Pulverize 1240280 lands
    /// 8 s after Glacial Tomb 1241463, and a member whose tomb lies inside its area has to be free before that.
    constexpr int32 CLEAR_HOLD_MS = 10000;
    /// Whether the party gathers for a jailer's next prison, which lands in \a prisonMs: not while its strike runs (\a striking) or comes first, in
    /// \a strikeMs (negative: not known), since the party leaves the strike's area together.
    constexpr bool Musters(int32 prisonMs, int32 strikeMs, bool striking)
    {
        return prisonMs >= 0 && prisonMs <= MUSTER_LEAD_MS && !striking && (strikeMs < 0 || prisonMs <= strikeMs);
    }

    /// A tank with this much of its health left after the strike goes on through the stun that comes with it: its prison is broken after those of the members the
    /// strike kills.
    constexpr float OUTLIVES_PCT = 40.0f;
    constexpr bool Outlives(float leftPct) { return leftPct >= OUTLIVES_PCT; }

    /// Whether its walk of \a yd out of the area waits for nothing any more: the prison, or the strike when that lands first, comes within a second of its end.
    constexpr bool LeavesNow(int32 prisonMs, int32 strikeMs, float yd, float speed)
    {
        int32 const landsMs = prisonMs >= 0 && prisonMs < strikeMs ? prisonMs : strikeMs;
        return float(landsMs) <= std::max(yd, 0.0f) / std::max(speed, 1.0f) * 1000.0f + 1000.0f;
    }
}

#endif // TRINITYCORE_BOT_PULL_JAIL_H
