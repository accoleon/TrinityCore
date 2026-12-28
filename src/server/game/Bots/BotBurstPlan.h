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

#ifndef TRINITYCORE_BOT_BURST_PLAN_H
#define TRINITYCORE_BOT_BURST_PLAN_H

#include "Define.h"
#include <algorithm>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

/// The two plans of a dungeon route: its burst plan (`bot_dungeon_burst`), the moments of a key at which the party presses its major
/// cooldowns, damage potions, on-use trinkets and raid haste together, and its guard plan (`bot_dungeon_guard`), the moments of each
/// member's defensives, externals, healing cooldowns, health potions and healthstones. Both are windows with steps, and one engine plays them.
///
/// A window hangs on an anchor of the party's own run, the stand of the gather that holds a route pull or a boss's first blow, and never on
/// the clock of the key it was read from. `Advance` says which windows open now. What a member's next window needs is kept for it (`Keeps`).
/// A step waits for the member's step before it and is given up a bounded time after it was due (`Next`).
///
/// Plain numbers in, no world read: `BotBurstOrders` fills them, tests/game/BotBurstPlan.cpp checks them.
namespace BotBurstPlan
{
    /// Whether a member goes to no cast away from the pack: it has a press of the burst to make on that pack now or within \a BURST_NEAR_MS (\a dueInMs; none:
    /// nothing). The walk there and back takes the party's damage window with it.
    constexpr int64 BURST_NEAR_MS = 2000;
    constexpr bool StaysForBurst(std::optional<int64> dueInMs, bool atPack) { return dueInMs && *dueInMs <= BURST_NEAR_MS && !atPack; }

    enum class Kind : uint8 { Burst = 0, Guard = 1 };
    constexpr std::size_t KINDS = 2;
    TC_GAME_API char const* KindName(Kind kind);

    /// `bot_dungeon_burst.anchor` and `.action` (`bot_dungeon_guard.action` 1 and 2 are the last two).
    enum class Anchor : uint8 { Stand = 0, Boss = 1 };
    enum class Action : uint8 { Spell = 0, DamagePotion = 1, Trinket = 2, RaidHaste = 3, HealthPotion = 4, Healthstone = 5 };
    TC_GAME_API char const* AnchorName(Anchor anchor);
    TC_GAME_API char const* ActionName(Action action);

    struct Config
    {
        uint32 TryMs = 8000;            // a step is tried this long after it was due
        uint32 HasteTryMs = 30000;      // the raid haste this long: its caster may be held or on its way, and the whole party waits for it
        uint32 AfterMs = 3000;          // and at least this long after the step it waited for
        uint32 EarlyMs = 5000;          // a press this close before its step is the step's
        uint32 PrepareMs = 2000;        // what a step costs is not spent on anything else from this long before it is due
        uint32 GapMs = 6000;            // no creature fights the party this long: the fight is over
        uint32 AncientMs = 6000;        // the finisher Ancient Arts readied is kept for a step that waits for it from this long before
        uint32 SoonMs = 1500;           // a spell that is back this soon keeps its place before the member's next one
        uint32 MergeMs = 15000;         // two stands' windows closer than this are one stand of the party
        uint32 EarlyOpenMs = 15000;     // a window opened before its anchor waits this long out of combat past the anchor's projected time for it
        // When a pack is gathered (`BurstWaitSec`): the first strikes of a burst last this long, the seconds of Shadow Dance, and the soonest of its
        // cooldowns is back after this time.
        double BurstSec = 8.0;
        double BurstBackSec = 20.0;
        // A long cooldown is for a pack at high health, not for its last creatures nor for its last health.
        double PackLeft = 0.35;         // the creatures at the tank are this share of the most the pack counted
        double PackHealth = 0.45;       // with this mean share of their health
        uint32 ComeMs = 10000;          // the damage dealers come to the pack this long from its stand on, before the window opens
        uint32 StepGapMs = 3000;        // a member's next cooldown follows the one before it at a gathered pack by no more than this once it is ready
        uint32 BossPackMs = 10000;      // the first window of a boss waits this long after his first blow for the creatures carried to him
        uint32 CarryKeepMs = 25000;     // a pack drawn into a boss stands this long at most before it counts as fought where it stands
        uint32 BossOpenMs = 20000;      // what the logged members press for the first time this soon after a boss's first blow belongs to his opening
        double LateSec = 4.0;           // a cooldown that is back this long after its step is due is back in time: the step is tried longer
    };

    /// One press of one member.
    struct Step
    {
        uint32 Spec = 0;
        uint32 Number = 0;              // its place in the window
        Action What = Action::Spell;
        uint32 Spell = 0;               // of a `Spell` step
        uint32 OffsetMs = 0;            // from the window's start
        uint32 TargetSpec = 0;          // the member it is cast on; 0: the presser itself, or no target
    };

    struct Window
    {
        uint32 Number = 0;              // its place in the key
        Anchor At = Anchor::Stand;
        uint32 AnchorId = 0;            // a route pull, or a boss's entry
        int32 AnchorMs = 0;             // the window starts this long after its anchor (negative: before it)
        std::vector<Step> Steps;        // in the order of their number
        uint32 LeadMs = 0;              // of AnchorMs and the steps' offsets, the time the logged pack took to gather (`SetLeads`)

        /// Whether it is the opening of a boss: it starts with his first blow or a few seconds after it, and the creatures carried to him come with it.
        static constexpr int32 OPENING_MS = 5000;
        bool OpensBoss() const { return At == Anchor::Boss && AnchorMs >= 0 && AnchorMs <= OPENING_MS; }
        /// Whether it opens on a gathered pack: a stand's, or a boss's first with the pack carried to him.
        bool OpensOnPack() const { return At == Anchor::Stand || OpensBoss(); }
        /// Whether it is a stand's opening with the raid haste: the party's cooldowns are worth most under it, as at a boss, whatever stands there.
        bool OpensOnHaste() const
        {
            return At == Anchor::Stand && AnchorMs >= 0 && AnchorMs <= OPENING_MS
                && std::any_of(Steps.begin(), Steps.end(), [](Step const& step) { return step.What == Action::RaidHaste; });
        }
    };

    /// The windows of one route in the order of the key.
    struct Plan
    {
        std::vector<Window> Windows;
        std::set<std::pair<uint32, uint32>> OnCooldown;     // (specialization, spell): what the plan names and the rotation presses itself (`GoesOnCooldown`)

        /// Whether a member presses \a what in any window.
        bool HasAction(Action what) const;
    };

    /// Sets `Window::LeadMs` of \a plan's stand windows and of the openings of its bosses. The offsets of a log count from its tank's stand, a window that waits for its pack from the
    /// gathered pack, and the logged damage dealers begin with theirs gathered: their first spell or trinket at a pull is that moment. A first press
    /// more than `Config::MergeMs` after the stand waited for its cooldown, not for the pack, and gives none. \a waits: whether a step waits for the pack.
    TC_GAME_API void SetLeads(Plan& plan, std::function<bool(Step const&)> const& waits, Config const& config);

    /// Lays the opening of each boss of \a plan as the logged members would have pressed it with everything ready: the first use of a press within
    /// `Config::BossOpenMs` of his first blow waited for its cooldown, so it joins his opening window, and the steps there follow one another as at a
    /// gathered pack (`PackMoments`). A press the opening holds already keeps its later use where it is. \a waits: the damage dealers' steps, which alone move.
    TC_GAME_API void LayOpenings(Plan& plan, std::function<bool(Step const&)> const& waits, Config const& config);

    /// The moments of \a spec's steps at a pack that is gathered, by the number of the step, from the window's start: a member's first is at \a startMs
    /// (the pack), and each of its next cooldowns follows the one before by at most `Config::StepGapMs`. A longer wait of the logged member was for a
    /// cooldown that came back then, and a member that has it ready does not wait with the pack at its fullest. A second use of the same press keeps its
    /// distance to the first, and what goes with a cooldown stays with it.
    TC_GAME_API std::map<uint32, uint32> PackMoments(Window const& window, uint32 spec, uint32 startMs, Config const& config);

    enum class Phase : uint8
    {
        Ahead,      // its anchor has not happened
        Anchored,   // it starts `AnchorMs` after the anchor that happened, a stand's with `Facts::WaitsForPack` once the pack is gathered too
        Open,       // its orders are out
        Over        // it was played, or its place in the key is behind the party
    };

    /// Where the party is in one window.
    struct Progress
    {
        Phase At = Phase::Ahead;
        uint32 AnchoredMs = 0;
        uint32 StartMs = 0;
        uint32 PackMs = 0;              // Anchored: the pack was first gathered then (0: not yet)
        bool Stood = false;             // Anchored: what does not wait for the pack has been ordered
        bool Again = false;             // it was lost to a wipe: the next stand opens it, whichever that is
        bool Early = false;             // it opened before its anchor, which has not happened yet
        uint32 Openings = 0;
    };

    enum class PackIs : uint8 { Gathered, Away, Few, Worn };

    /// What the party does now. Times are `getMSTime()`.
    struct Facts
    {
        uint32 NowMs = 0;
        bool Fighting = false;          // a creature fights the party, or did less than `Config::GapMs` ago
        bool Wiped = false;             // the party has just wiped
        bool WaitsForPack = false;      // the windows of a stand open with the pack gathered (the burst plan)
        bool Gathered = false;          // it is (`Gathers`)
        PackIs Remains = PackIs::Away;  // what is left of it for a later window of the same stand (`Remains`)
        bool BossPackAway = false;      // creatures carried to a boss fight beside him and are not at the tank yet (`BossPackAway`)
        std::map<uint32, uint32> Stands;    // the route pulls that fight at a stand -> since when
        std::map<uint32, uint32> Parts;     // the route pulls that are away or dead while the rest of their gather stands -> since when
        std::map<uint32, uint32> Bosses;    // the bosses that fight the party -> their first blow
        std::set<uint32> Killed;            // the bosses killed so far
        std::map<std::size_t, uint32> Coming;   // the windows (by index) that start before their anchor, open or not -> its projected time
    };

    /// What fights the party, as the route's pulls.
    struct Standing
    {
        std::set<uint32> Fighting;      // the route pulls with a creature in the fight
        std::set<uint32> Gather;        // the route pulls of the guide's gathers those belong to
        bool Held = false;              // the tank holds the gather's stand
        bool Stands = false;            // what fights stands with the tank
        uint32 RestMs = 0;              // since when the party waits for the rest of the gather, as a duration (0: it does not)
        uint32 RestMaxMs = 0;           // and how long it does at most
    };

    /// The route pulls that stand. The stand of a part of a gather is that of its whole, once the party waits no more for the rest: the
    /// pull a window hangs on may be the part still away, or dead.
    TC_GAME_API std::set<uint32> StandingPulls(Standing const& standing);

    /// The pack at the party's stand. A creature on its way to the tank, or not drawn yet, is not there.
    struct Pack
    {
        bool Stands = false;            // the tank holds the stand, or what fights stands with it
        uint32 At = 0;                  // the creatures at the tank
        uint32 Fighting = 0;            // the creatures in the fight
        uint32 Undrawn = 0;             // those of the gather that do not fight yet
        uint32 Most = 0;                // the most that Fighting and Undrawn came to in this gather, or since its last creature died (`Follows`)
        double Health = 0.0;            // the mean share of their health the creatures at the tank have left
        uint32 StoodMs = 0;             // how long the stand has lasted
        double WaitSec = 0.0;           // the burst strikes more when it begins this much later (`BurstWaitSec`; 0: now is best)
        bool Boss = false;              // a boss is at the tank: it is worth the burst by itself, whatever is left of the creatures before it
        uint32 Bosses = 0;              // the bosses in the fight, at the tank or not
    };
    /// One creature of the fight as a burst at the tank finds it.
    struct Struck
    {
        double InSec = 0.0;             // it is in the reach of the party's strikes then (0: now)
        double LifeSec = 0.0;           // and dead then, by what it loses a second (0: not known)
    };
    /// The seconds after which a burst on \a pack is worth most, 0: now. A burst is worth the seconds each creature is struck in its first
    /// `Config::BurstSec`: from its arrival to its death. Each second of waiting brings its cooldowns back a second later, which costs that share
    /// of `Config::BurstBackSec` of its worth. The burst begins as one of the creatures arrives, or now.
    TC_GAME_API double BurstWaitSec(std::vector<Struck> const& pack, Config const& config);
    /// Whether what fights now is the next pack in the same fight and not the rest of the one that stood first at \a stoodMs (0: none did): the
    /// longest there of its creatures came at \a cameMs, once the drawn ones had stood `Config::GapMs`.
    TC_GAME_API bool Follows(uint32 cameMs, uint32 stoodMs, Config const& config);
    TC_GAME_API char const* PackName(PackIs pack);
    /// Whether \a pack is worth the damage dealers' burst now. One that is not may still become it, or the window waits for the next stand.
    TC_GAME_API PackIs Gathers(Pack const& pack, Config const& config);
    /// What \a pack is to a later window of the stand whose first one was played on it. That window holds the cooldowns that are back by then, which the
    /// logged party uses on the pack as it is, so its health does not count: `Gathered` while enough creatures stand at the tank, `Few` once the fight
    /// has no more than its last ones, `Away` while they are on their way.
    TC_GAME_API PackIs Remains(Pack const& pack, Config const& config);

    /// Whether \a pack was carried to a boss that fights and is not at the tank yet.
    TC_GAME_API bool BossPackAway(Pack const& pack, Config const& config);
    /// The seconds until the first blow on a boss: \a projectedSec by the fights ahead, which kill the pack that fights now first, or \a carriedInSec, the
    /// tank's way to him, when that pack is carried to him and is not killed first. Negative: not known, or not carried.
    TC_GAME_API double BossInSec(double projectedSec, double carriedInSec);
    /// The seconds until the first blow on the boss a pack is carried to: the way to him (\a walkSec), and no sooner than he can be attacked
    /// (\a attackableInSec, 0: not known or now). While something of no known length keeps the tank from him (\a held: he sleeps, the healer
    /// lacks the mana) the pack is fought where it stands for about CARRY_HELD_SEC.
    constexpr double CARRY_HELD_SEC = 20.0;
    constexpr double CarriedInSec(double walkSec, double attackableInSec, bool held)
    {
        double const waitSec = attackableInSec > 0.0 ? attackableInSec : held ? CARRY_HELD_SEC : 0.0;
        return waitSec > walkSec ? waitSec : walkSec;
    }

    /// `Stood`: the moment of a window that waits for its pack has come, and what does not wait is ordered; `Opened` follows with the pack gathered.
    /// `NotGathered`: the fight ended before that, and the window is ahead again. `Reached` and `Moved`: the anchor of a window opened before it has happened, or its projected time is another; the window starts by it.
    enum class Event : uint8 { Stood, Opened, NotGathered, Passed, FightOver, BossDead, Again, Reached, Moved };
    TC_GAME_API char const* EventName(Event event);

    struct Change
    {
        std::size_t Window = 0;         // its index in the plan
        Event What = Event::Opened;
        uint32 StartMs = 0;             // `Stood`, `Opened`: the start the offsets of the steps that go out with it count from
    };

    /// The first of a gather's windows opens at the stand of a part of it; a window that hangs on another pull of the gather waits for that
    /// pull, and is passed when that pull stood along with the first and the window has no longer distance to the stand than the first. A later window of
    /// the same stand, once the first was played in this fight, opens at its time with what is left of the pack (`Remains`), and is passed when only the
    /// last creatures are left, so that it keeps nothing for them.
    /// Moves \a progress (one entry a window) on to \a facts and returns what changed, in the order of the key.
    TC_GAME_API std::vector<Change> Advance(Plan const& plan, std::vector<Progress>& progress, Facts const& facts, Config const& config);

    /// Whether a press due since \a lateMs breaks the member's own cast that runs \a castLeftMs more: it does once waiting for the cast's end
    /// would take the press \a boundMs past its moment, and never a cast that \a saves a member or stops an enemy's.
    TC_GAME_API bool BreaksCast(uint32 lateMs, uint32 castLeftMs, bool saves, uint32 boundMs = 1500);

    /// How a guard step whose moment has come finds the member it covers.
    struct Danger
    {
        bool Saving = false;            // the step is a defensive, an external, a health potion or a healthstone, back after a minute or more
        bool BossMoment = false;        // it hangs on a boss's first blow: the moment is that of a known hit
        bool Stands = false;            // its aura is still on the member
        bool Endangered = false;        // the member's projection calls for it
    };
    /// Whether the step is pressed. A saving one is a permission: at a pack its moment passes while the member is in no danger, and the cooldown
    /// stays for a danger outside the window. None is spent over its own aura.
    constexpr bool Presses(Danger const& danger) { return !danger.Stands && (!danger.Saving || danger.BossMoment || danger.Endangered); }

    /// What a guard step is for: itself, one other member, or the party.
    enum class Cover : uint8 { Self, Member, Party };
    TC_GAME_API char const* CoverName(Cover cover);

    /// A member that may take a guard step over from one that cannot.
    struct StandIn
    {
        bool Able = false;              // alive, a bot, and not the member the step covers
        uint32 ReadyInMs = 0;           // of its best spell of the same kind
        bool Kept = false;              // its own plan needs that spell later
        uint32 RecoveryMs = 0;
    };
    /// The member of \a others that takes the step within \a leftMs: a free spell before a kept one, then the shortest recovery; nothing for
    /// a step that covers its presser alone, or with nobody able.
    TC_GAME_API std::optional<std::size_t> StandInOf(Cover cover, std::vector<StandIn> const& others, uint32 leftMs);

    /// How one of a member's cooldowns stands.
    struct Cooldown
    {
        double Sec = 0.0;               // from a use until it is back (one charge's)
        uint32 Charges = 1;             // the uses it holds when full
        uint32 Ready = 0;               // the uses it has now
        double NextSec = 0.0;           // until the next use is back (0: full)
    };

    /// \a cooldown as it stood before the use that was just made.
    TC_GAME_API Cooldown BeforeUse(Cooldown cooldown);

    /// Whether a use now leaves \a cooldown with a use ready in \a inSec.
    TC_GAME_API bool BackAfterUse(Cooldown const& cooldown, double inSec, Config const& config);

    /// Whether a use now leaves \a cooldown with every use it can hold in \a inSec.
    TC_GAME_API bool FullAfterUse(Cooldown const& cooldown, double inSec, Config const& config);

    /// The seconds until \a window starts, no sooner than now: from its anchor when that has happened, else from \a anchorInSec, the projected
    /// time of it (negative: not known, which counts as now).
    TC_GAME_API double StartsInSec(Window const& window, Progress const& progress, double anchorInSec, uint32 nowMs);

    /// Whether an immunity is kept for the circles of a boss that one member takes outside the whole party's: the boss is \a fought, or its fight
    /// begins in \a bossInSec (negative: not known, or behind the party), before the immunity is back from a use now (\a recoverySec).
    constexpr bool KeptForCircle(bool fought, double bossInSec, double recoverySec) { return fought || (bossInSec >= 0.0 && bossInSec < recoverySec); }

    /// Whether a cooldown that goes out whenever it is ready waits for a boss whose fight begins in \a bossInSec (negative: not known, or behind the
    /// party): the guides delay one by up to 15 percent of its recovery for a fight that is worth more. It opens the boss fight then, with the
    /// raid haste, in place of the end of the pack before it.
    constexpr double BOSS_WAIT_SHARE = 0.15;
    constexpr bool KeptForBoss(double bossInSec, double recoverySec) { return bossInSec >= 0.0 && bossInSec <= recoverySec * BOSS_WAIT_SHARE; }

    /// Whether a use on \a now creatures is worth more than the one it delays, \a inSec from now on \a then creatures: the seconds a wait would idle
    /// a cooldown of \a recoverySec over the ones it strikes now, against the seconds the use delays the later press over the ones of that.
    constexpr bool Outweighs(uint32 now, uint32 then, double inSec, double recoverySec)
    {
        return inSec * double(now ? now : 1) > (recoverySec - inSec) * double(then);
    }

    /// Whether a member that carries \a carried damage potions keeps them all for the \a ahead windows of its plan that still name one: a potion
    /// drunk between two windows would be missing at the last.
    constexpr bool KeepsPotions(uint32 carried, uint32 ahead) { return ahead && carried <= ahead; }

    /// Whether the fight now is safe without a cooldown it could still spend, before a gather of \a ahead creatures: at most half as many still \a fighting, or a
    /// gather whose projection, made without a hold, \a passes. The projection is made as a gather begins and says nothing of its last creatures.
    constexpr bool SafeWithout(std::size_t fighting, std::size_t ahead, bool passes) { return fighting * 2 <= ahead || passes; }

    /// Whether a use of \a what now would leave the member without it for its next window: \a startsInSec from now (`StartsInSec`). \a whole: the window's
    /// pack takes every use the cooldown holds, one right after the other (a Subtlety Rogue's second Shadow Dance follows the first).
    TC_GAME_API bool Keeps(Step const& step, double startsInSec, Cooldown const& cooldown, Config const& config, bool whole = false);

    /// One of a member's open steps, in the order of their moments.
    struct Pending
    {
        uint64 Id = 0;
        Action What = Action::Spell;
        uint32 Spell = 0;
        uint32 FireAtMs = 0;
        uint32 DeadlineMs = 0;
        uint32 ReadyInMs = 0;           // until its cooldown is back
        bool Alone = false;             // the cooldown it is pressed with is not up yet (`WaitsForPartner`)
    };

    /// The cooldown a step is pressed with and never alone: the step waits for its aura.
    struct Partner
    {
        uint32 Spell = 0;
        uint32 WaitMs = 0;              // no longer than this before the partner's cooldown is back
    };

    /// Whether the specialization's guides press \a what (\a spell) whenever it is ready or with another cooldown of its own: the rotation decides its moment,
    /// and neither plan orders it or keeps it for a window. A logged player's second for it says when that player had it back, not when it is due.
    constexpr bool GoesOnCooldown(uint32 spec, Action what, uint32 spell)
    {
        switch (spec)
        {
            case 65:    // Holy: Avenging Wrath, and Holy Armaments, whose button keeps Holy Bulwark for a boss's throws itself
                return what == Action::Spell && (spell == 31884 || spell == 432459);
            case 259:   // Assassination: Deathmark, Kingsbane with it, and the trinket and the potion that go with Deathmark
                return what == Action::Trinket || what == Action::DamagePotion || (what == Action::Spell && (spell == 360194 || spell == 385627));
            case 262:   // Elemental: Stormkeeper, Ancestral Swiftness, Ascendance, and the trinket and the potion that go with Ascendance
                return what == Action::Trinket || what == Action::DamagePotion || (what == Action::Spell && (spell == 191634 || spell == 443454 || spell == 114050));
            case 71:    // Arms: Colossus Smash, Avatar, Bladestorm
                return what == Action::Spell && (spell == 167105 || spell == 107574 || spell == 227847);
            case 103:   // Feral: Tiger's Fury, whose row waits for Incarnation itself
                return what == Action::Spell && spell == 5217;
            case 260:   // Outlaw: Adrenaline Rush, Between the Eyes, which Restless Blades brings back sooner than a plan can tell, and the potion that goes with Adrenaline Rush
                return what == Action::DamagePotion || (what == Action::Spell && (spell == 13750 || spell == 315341));
            case 250:   // Blood: Dancing Rune Weapon, Raise Dead, the trinket that goes with Dancing Rune Weapon, and Vampiric Blood, which Red Thirst returns
                return what == Action::Trinket || (what == Action::Spell && (spell == 49028 || spell == 46585 || spell == 55233));
            case 104:   // Guardian: Berserk, Incarnation, which Ursoc's Guidance returns for the Rage spent sooner than a plan can tell, and the trinket that goes with it
                return what == Action::Trinket || (what == Action::Spell && (spell == 50334 || spell == 102558));
            default:
                return false;
        }
    }

    /// The partner of a \a what (\a spell) of a member of specialization \a spec, none for a step that stands by itself.
    constexpr std::optional<Partner> PartnerOf(uint32 spec, Action what, uint32 spell)
    {
        constexpr uint32 SPEC_ARMS = 71;
        constexpr uint32 SPEC_GUARDIAN = 104;
        constexpr uint32 BLOOD_FURY = 20572;
        constexpr uint32 AVATAR = 107574;
        constexpr uint32 INCARNATION = 102558;
        if (spec == SPEC_ARMS && what == Action::Spell && spell == BLOOD_FURY)
            return Partner{ AVATAR, 120000 };
        if (spec == SPEC_GUARDIAN && what == Action::Trinket)
            return Partner{ INCARNATION, 60000 };
        return std::nullopt;
    }

    /// Whether a step waits for its \a partner, whose aura is \a up and whose cooldown is back in \a readyInMs.
    constexpr bool WaitsForPartner(Partner const& partner, bool up, uint32 readyInMs) { return !up && readyInMs <= partner.WaitMs; }

    /// The buff a member gives to the damage dealer that hits hardest, 0 for a press on the member itself: Power Infusion.
    constexpr bool GoesToDamageDealer(uint32 spell) { return spell == 10060; }

    /// Whether \a spell is one of the steps of a Subtlety Rogue that wait for the finisher Ancient Arts readies: Secret Technique and what is
    /// pressed for it (Goremaw's Bite, Shadow Blades, Shadow Dance). The Technique's clone and refill come only with it.
    constexpr bool WaitsForAncientArts(uint32 spell) { return spell == 280719 || spell == 426591 || spell == 121471 || spell == 185313; }

    /// Whether a Subtlety Rogue's burst has begun, so that a planned press of \a what no longer keeps this step of it: with Shadow Blades or
    /// Goremaw's Bite up all that follows them, in Shadow Dance the Secret Technique it is cast for. Shadow Blades join a burst that began up to \a dueLimitMs before their own press,
    /// which is due in \a dueInMs, and wait for a later window.
    constexpr bool BurstBegun(Action what, uint32 spell, bool shadowBlades, bool goremawsBite, bool shadowDance, uint32 dueInMs, uint32 dueLimitMs)
    {
        if (what == Action::Trinket || what == Action::DamagePotion)
            return shadowBlades;
        if (what != Action::Spell)
            return false;
        if (spell == 280719)
            return shadowBlades || goremawsBite || shadowDance;
        if (spell == 121471)
            return (goremawsBite || shadowDance) && dueInMs <= dueLimitMs;
        return (spell == 185313 && (shadowBlades || goremawsBite)) || (spell == 426591 && shadowBlades);
    }

    /// Whether \a spell only opens the seconds of the finishers behind it (Shadow Dance): it waits for their combo points and is not pressed
    /// during a global cooldown, though it costs neither.
    constexpr bool OpensFinishers(uint32 spell) { return spell == 185313; }

    /// Ancient Arts readies the finisher when an attack that builds combo points leaves this many of the stored ones.
    constexpr int32 ANCIENT_ARTS_STORED = 5;
    /// Whether \a spell readies the finisher itself: Goremaw's Bite builds combo points, and enough stay \a stored once the bar is full
    /// (\a missing: the points it lacks).
    constexpr bool ReadiesAncientArts(uint32 spell, int32 stored, int32 missing) { return spell == 426591 && stored - missing >= ANCIENT_ARTS_STORED; }
    /// How long a step waits for that finisher after it is due: for the builder that readies it, and hardly at all when too few points are
    /// stored for one to do so, which the member's strikes take seconds to bring.
    constexpr uint32 AncientArtsWaitMs(int32 stored, int32 missing) { return stored - missing >= ANCIENT_ARTS_STORED ? 2000 : 700; }

    /// Whether a ready cooldown goes out before the boss \a window that starts in \a startsInSec though it is not back at its start: the wait for the
    /// boss is longer than the use delays the press there. A window with the raid haste keeps its cooldowns beside it.
    TC_GAME_API bool GoesBeforeBoss(Window const& window, double startsInSec, Cooldown const& cooldown);

    /// The steps of \a pending tried now, in order. A spell waits for the spells before it; a potion and a trinket for them too, but
    /// nothing waits for a potion, a trinket or the raid haste, which cost no global cooldown, nor for a spell that is on cooldown.
    /// A step whose partner is not up is not tried and holds nobody up: the partner may be the step behind it.
    TC_GAME_API std::vector<Pending const*> Due(std::vector<Pending> const& pending, uint32 nowMs, Config const& config);

    /// The end of the tries of a step \a what: a bounded time after it was due, and after the end of the step before it (\a freeMs, 0: it waited
    /// for none; the raid haste waits for none).
    TC_GAME_API uint32 DeadlineOf(Action what, uint32 fireAtMs, uint32 freeMs, Config const& config);

    /// Whether the damage dealers strike the pack at the tank and nothing they would have to leave it for, in \a window of \a progress: from its
    /// stand on for as long as they need to come, from the tank's stand on when it opens with the gathered pack, and while its steps are tried.
    TC_GAME_API bool PackFirst(Window const& window, Progress const& progress, uint32 nowMs, Config const& config);
}

#endif // TRINITYCORE_BOT_BURST_PLAN_H
