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

#ifndef TRINITYCORE_BOT_ASSIST_RULES_H
#define TRINITYCORE_BOT_ASSIST_RULES_H

#include "Define.h"
#include <tuple>
#include <vector>

/// The party assist's rules for a creature that attacks nobody, on plain values so they are tested offline.
namespace BotAssistRules
{
    /// A creature as the assist reads it.
    struct IdleView
    {
        bool HasVictim = false;         // it attacks someone
        bool PriorityAdd = false;       // an engaged encounter's priority add (`BotEncounter::IsPriorityAddInCombat`)
        bool KillFirst = false;         // the guide's `kill_first` names it
        bool InCombat = false;
        bool HoldsMember = false;       // a member of the party summoned it: a prison around that member
        bool Ordered = false;           // the member's accepted target order names it
        bool Harmless = false;          // it neither walks nor swings: whoever leads its threat, it strikes nobody
    };

    /// Whether the creature is one the party kills although it attacks nobody: a priority add, or a kill-first creature that
    /// fights the party or holds a member (a prison enters combat only at the first hit on it).
    constexpr bool KilledWhileIdle(IdleView const& view)
    {
        return view.PriorityAdd || (view.KillFirst && (view.InCombat || view.HoldsMember));
    }

    /// Whether no share of its threat holds a member off the creature: a kill-first one that stands rooted without a swing, whoever it has
    /// for a victim.
    constexpr bool NeedsNoThreat(IdleView const& view) { return view.KillFirst && view.InCombat && view.Harmless; }

    /// Whether a member other than the tank leaves the creature for the one that hits a member (\a memberHit).
    constexpr bool LeavesIdle(IdleView const& view, bool memberHit)
    {
        return memberHit && !view.HasVictim && !view.Ordered && !KilledWhileIdle(view);
    }

    /// Whether a damage dealer waits for the tank's first strike: its target attacks the tank (\a onTank) and of the creatures
    /// that do so beside it (\a pack, the target included) more than half carry no strike of the tank (\a unstruck, `BotStandOpener::HoldsByStrike`). A tank that
    /// pulled by walking in holds nothing: the first damage of another member turns the pack on it. Bounded by \a limitMs, so a
    /// tank that cannot strike leaves nobody idle.
    constexpr bool WaitsForTankStrike(bool onTank, uint32 unstruck, uint32 pack, uint32 waitedMs, uint32 limitMs)
    {
        return onTank && unstruck * 2 > pack && waitedMs < limitMs;
    }

    /// Whether a creature in combat with the party answers it. One with a threat list fights from the first threat on: until then it is only
    /// flagged for the fight by the member that chose it from afar, and it stands or walks its patrol, attacks nobody and never evades.
    constexpr bool AnswersFight(bool hasThreatList, bool engaged)
    {
        return !hasThreatList || engaged;
    }

    /// How long a flagged creature nobody strikes at keeps the party in combat: longer than a missile's flight to it.
    inline constexpr uint32 FLAGGED_MS = 3000;

    /// Whether the party's combat with a creature ends: it does not answer (\a answers), no member has it as its victim (\a wanted), and that
    /// has lasted \a sinceMs.
    constexpr bool EndsFlagged(bool answers, bool wanted, uint32 sinceMs)
    {
        return !answers && !wanted && sinceMs >= FLAGGED_MS;
    }

    /// Whether a member takes the creature its target order names: the party fights it (\a fought), or the member may open on it (\a mayOpen).
    constexpr bool TakesOrdered(bool fought, bool mayOpen)
    {
        return fought || mayOpen;
    }

    /// A target as the rule that drops one reads it.
    struct HeldView
    {
        bool Fought = false;            // it attacks a member, or a member attacks it
        bool Ordered = false;           // the member's accepted target order names it
        bool MayOpen = false;           // the member may open on it
        bool Tank = false;              // the member is the party's tank
        bool Threatened = false;        // a member is on its threat list
    };

    /// Whether a member keeps its target as one of the party's fight. Every pick passes it: the ordered one (`TakesOrdered`) and the tank's,
    /// which is made among the creatures with a member on their threat list, whoever they attack at the moment.
    constexpr bool KeepsTarget(HeldView const& view)
    {
        return view.Fought || (view.Ordered && TakesOrdered(view.Fought, view.MayOpen)) || (view.Tank && view.Threatened);
    }

    /// Tank and healer strike the enemy of a stand with the most health left, while the damage dealers' single-target abilities go to their priority
    /// enemy: of two alike ones the second would be left at the end. They leave one with \a held health for one with \a most only when that is this
    /// many times as much.
    constexpr double HEALTHIEST_RATIO = 1.2;
    constexpr bool LeavesForHealthiest(double held, double most) { return most > held * HEALTHIEST_RATIO; }

    /// Whether the tank at a stand is free for that: no creature in its reach attacks another member (\a loose), and the one it strikes is not about to
    /// leave it (\a slips). Its area abilities hold the rest.
    constexpr bool TankIsFree(bool loose, bool slips) { return !loose && !slips; }

    /// A creature of the pack a puller still gathers, as a member that waits for it reads it. Its pick and its drop read the same view.
    struct GatheredView
    {
        bool Attackable = false;        // alive, an enemy, without a no-damage mark, not set aside
        bool Drawn = false;             // the puller has struck it, or it attacks another member; outside the draw always
        bool Waited = false;            // it runs to the puller, or to the healer: a melee member lets it come
        bool InReach = false;           // the member's strikes reach it, or it stands in the wait point's fight
        bool InSight = false;
        bool MayOpen = false;           // the member may open on it (`BotDungeonMgr::OpenAllowed`)
    };

    enum class Gathered : uint8 { Strike, NotAttackable, NotDrawn, Waited, OutOfReach, OutOfSight, NotOpen };

    constexpr Gathered GatheredOf(GatheredView const& view)
    {
        return !view.Attackable ? Gathered::NotAttackable : !view.Drawn ? Gathered::NotDrawn : view.Waited ? Gathered::Waited
            : !view.InReach ? Gathered::OutOfReach : !view.InSight ? Gathered::OutOfSight : !view.MayOpen ? Gathered::NotOpen : Gathered::Strike;
    }

    constexpr char const* GatheredText(Gathered state)
    {
        switch (state)
        {
            case Gathered::Strike: return "strike";
            case Gathered::NotAttackable: return "not attackable";
            case Gathered::NotDrawn: return "not drawn yet";
            case Gathered::Waited: return "it is let come";
            case Gathered::OutOfReach: return "out of reach";
            case Gathered::OutOfSight: return "out of sight";
            case Gathered::NotOpen: return "not open";
        }
        return "";
    }

    /// A pack on the move passes the edges of reach, sight and draw from tick to tick: a member keeps the creature it strikes until the
    /// test its pick passed has failed this long without a break.
    inline constexpr uint32 GATHERED_KEEP_MS = 500;

    constexpr bool TakesGathered(Gathered state)
    {
        return state == Gathered::Strike;
    }

    ///  failedMs: since the test last passed.
    constexpr bool KeepsGathered(Gathered state, uint32 failedMs)
    {
        return TakesGathered(state) || (state != Gathered::NotAttackable && failedMs < GATHERED_KEEP_MS);
    }

    /// How long a target the member cannot strike stays out of its picks.
    inline constexpr uint32 SET_ASIDE_MS = 2000;
    /// And a summoner, which the party strikes until it is dead: the member looks for a place at it again as soon as the pack has shifted a step.
    inline constexpr uint32 SUMMONER_ASIDE_MS = 500;
    constexpr uint32 AsideMs(bool summoner) { return summoner ? SUMMONER_ASIDE_MS : SET_ASIDE_MS; }

    /// Whether a member leaves a target it cannot strike now for another enemy: not the tank, whose target it holds, not at a boss
    /// (\a encounter), whose creatures the mechanics choose, and only with another one in its reach.
    constexpr bool SetsAside(bool tank, bool encounter, bool otherInReach)
    {
        return !tank && !encounter && otherInReach;
    }

    /// An enemy the party fights, as a member reads it whose place a mechanic holds.
    struct HeldSpotView
    {
        bool InReach = false;           // its strikes reach it from where it stands
        bool Ordered = false;           // its accepted target order names it
        bool Focus = false;             // the guide's `focus` names it
        bool Held = false;              // it strikes it now
        uint32 Before = 0;              // the larger, the sooner its strike order (`BotStrikeOrder`) has it; an enemy the deaths of others enrage first
        bool Frees = false;             // its own prison, which holds it where a strike is about to land; no other prison is ordered
        uint64 Health = 0;
    };

    /// Whether a member whose feet the hazard escape leads (\a escaping) passes over an enemy it is not on (\a held): the one that carries
    /// the ground it leaves (\a carries). The ground its own target carries is no hazard to it: taking that enemy in passing would end the
    /// escape, and the order that sent it to another would begin it again.
    constexpr bool EscapePassesOver(bool escaping, bool carries, bool held) { return escaping && carries && !held; }

    /// How long a member led off its place keeps the target of its focus order out of its strikes' reach before it strikes what it passes: a step out of
    /// a danger and back is shorter, and a target changed there and back costs it the strikes on both.
    inline constexpr uint32 ORDER_KEEP_MS = 1500;

    /// Whether the member stays on the enemy it strikes (\a held) by its focus order (\a ordered) that it does not reach for \a outMs now, instead of
    /// another in its reach. Its own prison (\a freesOther) goes first.
    constexpr bool KeepsOrder(bool ordered, bool held, bool inReach, bool freesOther, uint32 outMs)
    {
        return ordered && held && !inReach && !freesOther && outMs < ORDER_KEEP_MS;
    }

    /// The enemy a member strikes that may not walk: of those in its reach the prison that keeps it in a strike, the ordered one, one the
    /// guide names, the one it strikes, the first of its strike order, the one with the most health; with none in reach the ordered one, then the one it strikes. The index
    /// in \a enemies, -1 for none.
    inline int32 HeldSpotPick(std::vector<HeldSpotView> const& enemies)
    {
        int32 best = -1;
        auto const rank = [](HeldSpotView const& view) { return std::make_tuple(view.InReach, view.InReach && view.Frees, view.Ordered, view.InReach && view.Focus, view.Held, view.Before, view.Health); };
        for (std::size_t i = 0; i < enemies.size(); ++i)
        {
            HeldSpotView const& view = enemies[i];
            if (!view.InReach && !view.Ordered && !view.Held)
                continue;
            if (best < 0 || rank(view) > rank(enemies[best]))
                best = int32(i);
        }
        return best;
    }
}

#endif // TRINITYCORE_BOT_ASSIST_RULES_H
