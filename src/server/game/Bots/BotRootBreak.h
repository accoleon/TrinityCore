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

#ifndef TRINITYCORE_BOT_ROOT_BREAK_H
#define TRINITYCORE_BOT_ROOT_BREAK_H

#include "BotTurn.h"
#include "Define.h"
#include "SharedDefines.h"
#include <algorithm>
#include <cstddef>
#include <vector>

/// When a member held by an enemy root ends it with a spell that has a cooldown, on plain values. The party usually breaks a prison
/// in time, so the spell waits until the walk out of the strike has to begin.
namespace BotRootBreak
{
    /// A member that is free to cast has to end its root in this turn when the global cooldown of one more cast would take the freeing spell past its
    /// last moment.
    constexpr uint32 GLOBAL_COOLDOWN_MS = 1500;
    inline uint32 LastStepMs() { return BotTurn::LengthMs() + GLOBAL_COOLDOWN_MS; }

    /// Whether the root has to end now for the walk to beat the strike. \a strikeInMs is -1 with no strike coming at the member's
    /// spot, \a walkMs the time its walk to the strike's edge takes, \a rootLeftMs what is left of the root (-1: it has no end).
    inline bool Due(bool held, int32 strikeInMs, uint32 walkMs, int32 rootLeftMs)
    {
        if (!held || strikeInMs < int32(BotTurn::LengthMs()) || strikeInMs > int32(walkMs + LastStepMs()))
            return false;
        return rootLeftMs < 0 || rootLeftMs + int32(walkMs) > strikeInMs;
    }

    /// The freeing spell is another member's: a cast it has just begun comes first.
    constexpr uint32 HELPER_MS = 1000;
    /// Whether the root of a member outside its shelter has to end now: the hazard comes in \a untilHazardMs, the walk to the shelter takes
    /// \a walkMs. While the hazard is \a here every second outside costs health: any root longer than the cast to end it is ended.
    inline bool DueForShelter(bool here, uint32 untilHazardMs, uint32 walkMs, int32 rootLeftMs)
    {
        if (here)
            return rootLeftMs < 0 || rootLeftMs > int32(HELPER_MS + BotTurn::LengthMs());
        return Due(true, int32(untilHazardMs), walkMs + HELPER_MS, rootLeftMs);
    }

    /// Whether the helper finishes its heal, \a castLeftMs before its end, ahead of the cast that ends the prison: not when the prisoner stands in
    /// the strike and that lands, in \a strikeMs (-1: none is coming), before it could walk out after the heal, which takes it \a leaveMs. A strike too near to leave
    /// changes nothing.
    inline bool FinishesHeal(int32 castLeftMs, bool inStrike, int32 strikeMs, uint32 leaveMs)
    {
        return !inStrike || strikeMs < int32(leaveMs + BotTurn::LengthMs()) || strikeMs >= castLeftMs + int32(leaveMs + BotTurn::LengthMs());
    }

    /// Whether the helper's ordered dispel of an aura that kills its bearer takes the global cooldown before the cast that ends the prison: not
    /// when the prisoner stands in the strike and would no longer walk out of it after the dispel's global cooldown.
    inline bool DispelFirst(uint32 gcdMs, bool inStrike, int32 strikeMs, uint32 leaveMs)
    {
        return FinishesHeal(int32(gcdMs), inStrike, strikeMs, leaveMs);
    }

    // ---- The answer to prisons that hold members: who is freed by which cast ----------------------------------------------------

    /// What a spell that ends a root costs its caster.
    enum class Cost : uint8
    {
        Free,       // it has no better use
        Damage,     // a damage cooldown that also ends the root: it is worth as much here as anywhere
        Immunity,   // an immunity with other uses: at once, unless it is kept for the prison the strike follows (`KeptForStrike`)
        Life,       // what saves its caster from the worst hit: only as the strike comes and nothing else ends the prison
        Moves,      // it also throws its caster across the ground: only out of a strike
        Form        // a change of form: not for a tank, whose form is its armor
    };

    /// A member whose slows leave it less than this share of its run speed walks nowhere: it is held as by a root. Two slows of half
    /// its speed take all of it.
    constexpr float HELD_SPEED_RATE = 0.5f;
    /// A slow that ends sooner is over before a cast that ends it pays.
    constexpr int32 SLOW_LEAST_MS = 2000;
    /// Whether slows hold a member: \a slowLeftMs is what is left of the longest one (-1: it has no end).
    constexpr bool HeldBySlow(float speedRate, bool slowed, int32 slowLeftMs)
    {
        return slowed && speedRate < HELD_SPEED_RATE && (slowLeftMs < 0 || slowLeftMs > SLOW_LEAST_MS);
    }

    /// One member of the party as a wave of prisons has landed.
    struct Prisoner
    {
        bool Held = false;
        bool Slowed = false;        // slows hold it (`HeldBySlow`)
        bool Walks = false;         // it is slowed on the way to a circle it is ordered to
        bool Attacked = false;      // an enemy strikes it
        bool Freed = false;         // a cast that ends its prison is under way
        bool InStrike = false;      // the jailer's next strike reaches it where it is held
        bool Exposed = false;       // it is held outside its shelter as an instance hazard comes or runs
        bool Alone = false;         // the party's healer does not reach it: too far, out of sight, or none lives
        bool Tank = false;
        bool Outlives = false;      // Tank: the strike leaves it healthy (`BotPullApproachOrders::OutlivesStrike`)
        bool Leads = false;         // Tank: free now it leads the jailer away before the strike's cast begins (`LeadsAway`)
        bool Healer = false;
        bool Melee = false;
        float HealthPct = 100.0f;
        float PrisonPct = 100.0f;   // what is left of the prison's health
        uint32 LeaveMs = 0;         // InStrike: its walk out of the strike
        uint32 HeldMs = 0;          // how long its prison stands
    };

    /// A member a spell for others does not reach from where its caster stands, and the caster's walk to where it does.
    struct Across
    {
        std::size_t Member = 0;
        uint32 WalkMs = 0;
    };

    /// One spell a member has ready that ends a root.
    struct Release
    {
        std::size_t Caster = 0;
        uint32 Spell = 0;
        Cost Price = Cost::Free;
        bool ForAlly = false;                   // it may go to another member
        bool AlsoCaster = false;                // cast on another member it frees the caster too
        std::vector<std::size_t> InReach;       // the other members it reaches now
        bool EndsRoot = true;
        bool EndsSlow = false;
        bool Kept = false;                      // it is kept for a circle ahead (`BotBurstOrders::KeptForSoak`) and its caster lives without it
        uint32 RecoveryMs = 0;
        std::vector<Across> OutOfReach;         // the members an area's edge bars it from that its caster can walk to
        bool AwaitsStrike = false;              // it is kept for the prison the jailer's strike follows (`KeptForStrike`)
        bool ShedsArmor = false;                // it ends auras that guard its caster, a tank
    };

    struct Answer
    {
        std::size_t Caster = 0;
        std::size_t Target = 0;
        uint32 Spell = 0;
        bool Both = false;                      // it frees caster and target
        bool Walks = false;                     // its caster walks to where the cast reaches the target first
    };

    /// Whether a freeing cast refused with \a result is given out again while its member is still held: what refused it is where the two stand (an area no cast
    /// crosses the edge of, a wall, the range), and the next plan asks whom the spell reaches from there. Any other refusal ends the spell for this wave.
    constexpr bool AsksAgain(SpellCastResult result)
    {
        return result == SPELL_FAILED_VISION_OBSCURED || result == SPELL_FAILED_LINE_OF_SIGHT || result == SPELL_FAILED_OUT_OF_RANGE;
    }

    /// A prison with less left is broken before a cast at it has gone out.
    constexpr float NEARLY_BROKEN_PCT = 20.0f;
    /// The strike is this near when a member spends what saves its life on it.
    constexpr int32 LIFE_MS = 4500;
    /// The last moment a cast still brings \a member out of the jailer's strike: the cast and the walk.
    inline int32 LastCastMs(Prisoner const& member) { return int32(member.LeaveMs + BotTurn::LengthMs()); }
    /// A tank's cast that moves it waits for its last step before that: until then the party breaks most of the prisons.
    inline int32 TankMovesMs(Prisoner const& member) { return int32(member.LeaveMs + LastStepMs()); }
    /// A cast that is away this long misses the prisons that come meanwhile: it waits for a strike its caster would not leave otherwise.
    constexpr uint32 LONG_RECOVERY_MS = 45000;
    /// The longest walk to a prisoner outside its shelter that no strike threatens.
    constexpr uint32 EXPOSED_WALK_MS = 3000;
    /// A strike this near finds the prison still standing when nobody ends it.
    constexpr int32 CLEAR_MS = 10000;
    /// Whether the jailer's strike catches \a member where it is held unless its prison ends within \a leadMs. A tank it stuns
    /// avoids no swing of its pack and presses nothing.
    constexpr bool Caught(Prisoner const& member, int32 strikeMs, int32 leadMs)
    {
        return member.Held && member.InStrike && strikeMs >= 0 && strikeMs <= leadMs;
    }

    /// Whether a tank ends its prison by a cast that takes its own guard off it (`Release::ShedsArmor`): only out of a strike that kills it, at the last step before it.
    inline bool ShedsFor(Prisoner const& member, int32 strikeMs) { return !member.Outlives && Caught(member, strikeMs, TankMovesMs(member)); }

    /// Whether a tank of \a healthPct that is free now leads its jailer off the members held beside it: the cast of the strike, \a castMs long, begins once it has
    /// taken a few steps, and it is healthy enough to do without the guard its freeing cast ends.
    constexpr int32 LEAD_AWAY_MS = 1500;
    constexpr float LEAD_HEALTH_PCT = 60.0f;
    constexpr bool LeadsAway(float healthPct, int32 strikeMs, int32 castMs)
    {
        return healthPct >= LEAD_HEALTH_PCT && strikeMs >= castMs + LEAD_AWAY_MS && strikeMs <= CLEAR_MS;
    }

    /// Below this health a member ends its prison itself.
    constexpr float LOW_HEALTH_PCT = 50.0f;
    /// Whether \a release may be kept for the prison the strike follows: a cast for others, an immunity, or a caster's own with a long recovery. A damage
    /// cooldown is worth as much in any wave.
    inline bool MayAwaitStrike(Release const& release)
    {
        return release.ForAlly || release.Price == Cost::Immunity || (release.Price == Cost::Free && release.RecoveryMs >= LONG_RECOVERY_MS);
    }

    /// Whether a spell that ends a prison is kept while the jailer's strike, in \a strikeMs, is further than `CLEAR_MS`: another prison lands before
    /// that strike, in \a nextPrisonMs, and the spell, away for \a recoveryMs, would come back too late to walk out of the strike after it.
    constexpr bool KeptForStrike(uint32 recoveryMs, int32 strikeMs, int32 nextPrisonMs)
    {
        return strikeMs > CLEAR_MS && nextPrisonMs >= 0 && nextPrisonMs < strikeMs && int32(recoveryMs) + LIFE_MS > strikeMs;
    }

    /// Whether \a member is freed now by a spell kept for the strike: its prison alone endangers it.
    constexpr bool CannotAwaitStrike(Prisoner const& member) { return member.Exposed || member.Alone || member.HealthPct <= LOW_HEALTH_PCT; }

    /// Whether the caster of a freeing spell walks \a walkMs to \a member, which the spell does not reach: the member is freed in time to leave the jailer's strike,
    /// or stands outside its shelter and the way is short.
    inline bool WalksTo(Prisoner const& member, uint32 walkMs, int32 strikeMs)
    {
        if (!member.Held || member.Freed)
            return false;
        if (member.InStrike && strikeMs >= 0 && strikeMs <= CLEAR_MS)
            return int32(walkMs) + LastCastMs(member) <= strikeMs;
        return member.Exposed && walkMs <= EXPOSED_WALK_MS;
    }

    /// The casts that answer the prisons now, one for each caster and each prisoner at most. First the one that frees two, then every prisoner's own
    /// cooldown, then the ones for others, then the immunities (`Cost::Immunity`). One kept for later frees nobody. \a strikeMs: until the
    /// jailer's next strike lands (-1: not known). A cast for others goes to a prisoner its caster has to walk to (`WalksTo`) when that one needs it more
    /// than every member in reach. A member held by slows is answered after the prisoners and by what costs little: no immunity.
    inline std::vector<Answer> Answers(std::vector<Prisoner> members, std::vector<Release> const& releases, int32 strikeMs)
    {
        std::vector<Answer> out;
        std::vector<bool> spent(members.size(), false);
        auto const strikesOthers = [&]() { return std::ranges::any_of(members, [](Prisoner const& other) { return !other.Tank && other.Held && other.InStrike && !other.Freed; }); };
        auto const waits = [&](std::size_t i, Release const& release)
        {
            Prisoner const& member = members[i];
            if (member.Freed || (release.AwaitsStrike && member.Held && !CannotAwaitStrike(member))
                || (release.ShedsArmor && !ShedsFor(member, strikeMs) && !(member.Held && member.Leads && strikesOthers())))
                return false;
            return member.Held ? release.EndsRoot && (member.PrisonPct > NEARLY_BROKEN_PCT || Caught(member, strikeMs, LastCastMs(member))) : member.Slowed && release.EndsSlow;
        };
        // A tank's form is its armor: it leaves it only while nothing strikes it.
        auto const changesForm = [](Prisoner const& member) { return !member.Tank || (!member.Held && !member.Attacked); };
        auto const ownCast = [&](std::size_t i)
        {
            return !spent[i] && std::any_of(releases.begin(), releases.end(), [&](Release const& release)
            {
                return release.Caster == i && !release.ForAlly && !release.ShedsArmor && (release.Price == Cost::Free || release.Price == Cost::Damage
                        || (release.Price == Cost::Immunity && !release.Kept && !release.AwaitsStrike) || (release.Price == Cost::Form && changesForm(members[i])))
                    && (members[i].Held ? release.EndsRoot : release.EndsSlow);
            });
        };
        // The prisoner \a release goes to by a walk of its caster: one worth more than \a pick, the best it reaches from where it stands.
        auto const across = [&](Release const& release, std::size_t pick, auto const& worthOf)
        {
            std::size_t target = members.size();
            if (!members[release.Caster].Held && !members[release.Caster].Slowed)
                for (Across const& far : release.OutOfReach)
                    if (release.EndsRoot && WalksTo(members[far.Member], far.WalkMs, strikeMs)
                        && (pick == members.size() || worthOf(far.Member) > worthOf(pick)) && (target == members.size() || worthOf(far.Member) > worthOf(target)))
                        target = far.Member;
            return target;
        };
        auto const answer = [&](Release const& release, std::size_t target)
        {
            bool const both = target != release.Caster && release.AlsoCaster && waits(release.Caster, release);
            members[target].Freed = true;
            if (both)
                members[release.Caster].Freed = true;
            spent[release.Caster] = true;
            out.push_back({ release.Caster, target, release.Spell, both });
        };
        // Whom a cast for others frees first: the tank in a strike it does not outlive, then one with no cast of its own, in the strike, the healer, a member that fights at range (its prison stands
        // away from the others), a melee member, a tank no strike threatens last.
        auto const worth = [&](std::size_t i)
        {
            Prisoner const& member = members[i];
            return (member.Held ? 32 : 0) + (member.Held && member.Tank && member.InStrike && !member.Outlives ? 64 : 0) + (ownCast(i) ? 0 : 16) + (member.Tank ? 0 : 8) + (member.InStrike || member.Exposed ? 4 : 0) + (member.Healer ? 2 : member.Melee ? 0 : 1);
        };
        auto const best = [&](Release const& release, bool self)
        {
            std::size_t pick = members.size();
            for (std::size_t i = 0; i < members.size(); ++i)
                if (waits(i, release) && (i == release.Caster ? self : std::find(release.InReach.begin(), release.InReach.end(), i) != release.InReach.end())
                    && (pick == members.size() || worth(i) > worth(pick)))
                    pick = i;
            return pick;
        };
        // A cast kept for a circle ahead goes out while another member than the tank is held in the coming strike too: the damage dealers then have one prison less to break.
        auto const savesAnother = [&](std::size_t caster)
        {
            for (std::size_t i = 0; i < members.size(); ++i)
                if (i != caster && !members[i].Tank && !members[i].Freed && Caught(members[i], strikeMs, LIFE_MS))
                    return true;
            return false;
        };
        auto const own = [&](Cost price, auto const& when)
        {
            for (Release const& release : releases)
                if (release.Price == price && !release.ForAlly && (!release.Kept || (price == Cost::Life && savesAnother(release.Caster))) && !spent[release.Caster]
                    && waits(release.Caster, release) && when(members[release.Caster]))
                    answer(release, release.Caster);
        };

        for (Release const& release : releases)
            if (release.ForAlly && release.AlsoCaster && !spent[release.Caster] && waits(release.Caster, release))
                if (std::size_t const target = best(release, false); target < members.size())
                    answer(release, target);
        own(Cost::Damage, [](Prisoner const&) { return true; });
        for (Release const& release : releases)
            if (release.Price == Cost::Free && !release.ForAlly && !release.Kept && !spent[release.Caster] && waits(release.Caster, release))
                answer(release, release.Caster);
        own(Cost::Form, changesForm);
        for (Release const& release : releases)
            if (release.ForAlly && !spent[release.Caster])
            {
                std::size_t const target = best(release, true);
                if (std::size_t const far = across(release, target, worth); far < members.size())
                {
                    // The prison still stands until the cast: its own last answers and the damage dealers go on.
                    spent[release.Caster] = true;
                    out.push_back({ release.Caster, far, release.Spell, false, true });
                }
                else if (target < members.size())
                    answer(release, target);
            }
        own(Cost::Moves, [&](Prisoner const& member)
        {
            // A tank strikes nothing meanwhile: only when nobody else frees it in time.
            return member.Tank ? Caught(member, strikeMs, TankMovesMs(member)) : member.Held ? member.InStrike : member.Walks;
        });
        own(Cost::Immunity, [&](Prisoner const& member) { return member.Held; });
        // A tank under an immunity loses its pack to the others.
        own(Cost::Life, [&](Prisoner const& member) { return !member.Tank && Caught(member, strikeMs, LIFE_MS); });
        return out;
    }

    /// A spell that keeps a prison off its caster goes out this long before one lands: its caster acts once more before that, and every such spell stands longer.
    inline bool Prevents(bool imprisoned, int32 prisonMs) { return !imprisoned && prisonMs >= 0 && prisonMs <= int32(LastStepMs()); }

    /// A damage cooldown that ends a root is kept for a prison that lands this soon.
    constexpr int32 KEEP_MS = 8000;
    constexpr bool KeepsForPrison(bool imprisoned, int32 prisonMs) { return !imprisoned && prisonMs >= 0 && prisonMs <= KEEP_MS; }
}

#endif // TRINITYCORE_BOT_ROOT_BREAK_H
