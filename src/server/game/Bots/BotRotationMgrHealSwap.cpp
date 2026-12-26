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
// BotRotationMgr: heal target resolution, the next heal of a rotation, peel heals in flight and the heal swap.

#include "BotRotationMgr.h"
#include "BotConfig.h"
#include "BotPerf.h"
#include "BotAI.h"
#include "BotCombatMetrics.h"
#include "BotDungeonMgr.h"
#include "BotEncounter.h"
#include "BotPullPlanOrders.h"
#include "BotInstanceController.h"
#include "BotOrderEmit.h"
#include "BotTacticPlanner.h"
#include "SpellAuras.h"
#include "BotHazardMgr.h"
#include "BotHealPredict.h"
#include "BotHealProjectMath.h"
#include "BotConsumables.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotQuestMgr.h"
#include "BotVendorMgr.h"
#include "BotAggroMap.h"
#include "CellImpl.h"
#include "DB2Stores.h"
#include "DisableMgr.h"
#include "Group.h"
#include "GroupMgr.h"
#include "GameTime.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Item.h"
#include "SpellAuraEffects.h"
#include "Log.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Player.h"
#include "CreatureAIImpl.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "Map.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "ThreatManager.h"
#include "Timer.h"
#include <algorithm>
#include <limits>
#include <cmath>
#include <mutex>
#include <map>
#include <unordered_map>
#include <set>

#include "BotRotationMgrInternal.h"

using namespace BotRotationDetail;


namespace
{


    // The bot's own in-flight *cast-time* heal - the spell it
    // is preparing that puts health back on a party member. Exactly this is what
    // the swap policy may cancel: an instant heal leaves no window to act in, a
    // channel is a stream of ticks rather than one cast, and a non-heal cast is
    // none of the healer's business.
    Spell* InFlightHealCast(Player* bot)
    {
        if (!bot->IsNonMeleeSpellCast(false))
            return nullptr;

        for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
        {
            Spell* const spell = bot->GetCurrentSpell(CurrentSpellTypes(i));
            if (!spell || !spell->m_spellInfo)
                continue;

            // Only a cast in PREPARING has a remaining time to weigh against the
            // floor, and only a cast-time one has a window at all.
            if (spell->getState() != SPELL_STATE_PREPARING || spell->GetCastTime() <= 0)
                continue;
            if (!IsDirectHealingSpell(spell->m_spellInfo))
                continue;

            return spell;
        }

        return nullptr;
    }

    /// Whether \a info does nothing for its target but restore health at once, to that target alone: a heal over time, an absorb, an aura it
    /// leaves or a chain to others is worth its cast on a member at full health too, and so is Discipline's (its heals leave Atonement).
    bool OnlyRestoresNow(Player const* bot, SpellInfo const* info)
    {
        static constexpr uint32 ATONEMENT = 81749;
        static constexpr uint32 HOLY_SHOCK = 20473;
        static constexpr uint32 RAID_MEMBERS = 10;
        if (!info || bot->HasSpell(ATONEMENT))
            return false;
        // Holy Shock heals by its script. In a raid its rows take it on every charge, overheal included.
        if (info->Id == HOLY_SHOCK)
            return !bot->GetGroup() || bot->GetGroup()->GetMembersCount() < RAID_MEMBERS;
        if (!IsDirectHealingSpell(info))
            return false;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (effect.IsAura() || effect.IsTargetingArea() || effect.ChainTargets > 1)
                return false;
        }
        return true;
    }

}

bool BotRotationMgr::BeaconOn(Player const* healer, Unit const* member)
{
    // Beacon of Light, Beacon of Faith, Beacon of Virtue, Beacon of the Savior
    static constexpr std::array<uint32, 4> BEACONS = { 53563, 156910, 200025, 1244893 };
    return std::ranges::any_of(BEACONS, [&](uint32 beacon) { return member->HasAura(beacon, healer->GetGUID()); });
}

bool BotRotationMgr::HealsForMore(Player const* bot, uint32 spellId, Unit const* member)
{
    static constexpr uint32 FLASH_OF_LIGHT = 19750;
    static constexpr uint32 MOMENT_OF_COMPASSION = 387786;
    // the Lightsmith's party rotation alone aims its Flash of Light so
    static constexpr uint32 HOLY_BULWARK = 432459;
    static constexpr uint32 RAID_MEMBERS = 10;
    if (spellId != FLASH_OF_LIGHT || !member || !(bot->HasAura(MOMENT_OF_COMPASSION) || bot->HasSpell(MOMENT_OF_COMPASSION)) || !bot->HasSpell(HOLY_BULWARK))
        return false;
    if (Group const* const group = bot->GetGroup(); group && group->GetMembersCount() >= RAID_MEMBERS)
        return false;
    return BeaconOn(bot, member);
}

BotRotationMgr::HealPick BotRotationMgr::ResolvePartyHealTarget(Player* bot, uint8 healBandPct, uint32 healSpellId) const
{
    HealPick pick;

    // An ungrouped bot's candidate set is itself: the same band / projection / in-flight / range
    // rules run over that one member, so a solo healer heals itself like a grouped one heals its party.
    Group* const group = bot->GetGroup();

    float const range = HealRange(bot);
    // The rule's band: 100 means the rule asks for no band at all, which is how a
    // "keep this up on everyone" rule (a HoT whose aura gate is the real rule)
    // says so.
    float const band = float(healBandPct);

    bool healthy = false, full = false, inFlight = false, outOfRange = false, interfered = false;
    SpellInfo const* const healInfo = healSpellId ? sSpellMgr->GetSpellInfo(healSpellId, DIFFICULTY_NONE) : nullptr;
    bool const needsRoom = OnlyRestoresNow(bot, healInfo);
    int32 castMs = needsRoom ? int32(healInfo->CalcCastTime()) : 0;
    if (castMs > 0)
        bot->ModSpellCastTime(healInfo, castMs);
    float bestScore = -1.0f;
    float bestNowScore = -1.0f;
    HealPick bonus;
    float bonusScore = -1.0f;

    auto const consider = [&](Player* const member)
    {
        if (!member || member->GetMap() != bot->GetMap() || !member->IsAlive())
            return;

        // The member is banded and ranked on its projected health `Bot.Heal.PredictMs`
        // ahead (equal to the health now with the key at 0). The health now still bands and ranks
        // the counterfactual pick below, which is only ever logged.
        float const nowPct = member->GetHealthPct();
        float const projectedPct = ProjectedHealthPct(bot, member);
        bool const hurtNow = nowPct < band;
        if (projectedPct >= band && !hurtNow)
        {
            healthy = true;
            return;
        }
        if (needsRoom && !BotHealProjectMath::HealLandsWithRoom(nowPct, projectedPct, uint32(std::max(castMs, 0)), sBotHealPredict->GetPredictMs()))
        {
            full = true;
            return;
        }

        // "A heal is already on them": a heal some other party member - the human
        // included - is already casting at them, or the rule's own aura gate said
        // so (that half is the rule's guard now, `not own_aura_up(...)`), so a
        // second heal here lands as overheal, which is the one thing this gate
        // exists to stop.
        if (IsHealInFlightOn(bot, member))
        {
            inFlight = true;
            return;
        }

        if (!bot->IsWithinDistInMap(member, range) || !bot->IsWithinLOSInMap(member))
        {
            outOfRange = true;
            return;
        }

        // A targeting-interference aura on the healer or the member refuses every heal between them
        // (SPELL_FAILED_VISION_OBSCURED).
        if (InterferenceRefuses(bot, member))
        {
            interfered = true;
            return;
        }

        // The member with the highest urgency score (`BotHealProjectMath::HealUrgency`) wins; a tie keeps the first member the
        // group walk reached (strict `>`), so the loop order stays deterministic.
        float rolePoints;
        char const* why;
        if (sBotLfgMgr->IsPartyTank(member))
        {
            rolePoints = BotHealProjectMath::HEAL_TANK_POINTS;
            why = "it is the party's tank";
        }
        else if (!sBotMgr->IsBotLoggedIn(member->GetGUID()))
        {
            rolePoints = BotHealProjectMath::HEAL_PLAYER_POINTS;
            why = "it is a player";
        }
        else if (IsPartyHealer(member))
        {
            rolePoints = BotHealProjectMath::HEAL_HEALER_POINTS;
            why = "it is a healer";
        }
        else
        {
            rolePoints = 0.0f;
            why = "it has the highest urgency score";
        }

        // The pick by the health now alone (the selection without the projection), for the log.
        if (hurtNow)
        {
            float const nowScore = BotHealProjectMath::HealUrgency(nowPct, nowPct, rolePoints);
            if (!pick.NowPick || nowScore > bestNowScore)
            {
                pick.NowPick = member;
                pick.NowPickNowPct = nowPct;
                pick.NowPickProjectedPct = projectedPct;
                bestNowScore = nowScore;
            }
        }

        if (projectedPct >= band)
        {
            healthy = true;
            return;
        }

        ++pick.Candidates;

        float const score = BotHealProjectMath::HealUrgency(projectedPct, nowPct, rolePoints);
        if (!pick.Target || score > bestScore)
        {
            pick.Target = member;
            pick.Why = why;
            pick.TargetNowPct = nowPct;
            pick.TargetProjectedPct = projectedPct;
            bestScore = score;
        }
        if ((!bonus.Target || score > bonusScore) && HealsForMore(bot, healSpellId, member))
        {
            bonus.Target = member;
            bonus.TargetNowPct = nowPct;
            bonus.TargetProjectedPct = projectedPct;
            bonusScore = score;
        }
    };

    if (group)
    {
        for (GroupReference const& reference : group->GetMembers())
            consider(reference.GetSource());
    }
    else
        consider(bot);

    if (bonus.Target && bonus.Target != pick.Target
        && BotHealProjectMath::TakesBonusMember(bestScore, pick.TargetProjectedPct, pick.TargetNowPct, bonusScore))
    {
        pick.Target = bonus.Target;
        pick.Why = "the spell heals it for more";
        pick.TargetNowPct = bonus.TargetNowPct;
        pick.TargetProjectedPct = bonus.TargetProjectedPct;
    }

    if (!pick.Target)
        pick.Reason = full ? "every member projected below its band stands at full health now" : healthy ? (group ? "nobody in the party is below its band" : "it is above its band")
            : inFlight ? (group ? "a heal is already in flight on every hurt member" : "a heal is already in flight on it")
            : outOfRange ? (group ? "every hurt member is out of range" : "it is out of line of sight")
            : interfered ? "a targeting-interference aura refuses the heal on every hurt member"
            : "there is nobody else in the party on this map";

    return pick;
}

SpellInfo const* BotRotationMgr::NextRotationHeal(Player* bot, BotRotationDsl::Program const& program, Unit* target,
    uint32 gcdBeforeMs, RotationHealRefusal* refusal) const
{
    // The heal swap policy's instant-only half and its clock half, over the DSL rotation: the first rule
    // whose action is a heal that can land on *another* party member and whose own guard is true
    // **with \a target as its target** - the rule's `target_hp_pct` band, its aura gates and its
    // power gate read the member the swap is re-aiming at, which is what "the rule the rotation would
    // use on the new member" means. Inside the heal reach (`HealRange`) with line of sight, and ready: off the
    // spell's own cooldown, and off the *global* cooldown or - for a swap, \a gcdBeforeMs > 0 -
    // within \a gcdBeforeMs of it. Null when no rule of the rotation can.
    //
    // The clock half exists because the two clocks are not the same thing. The per-tick path leaves
    // \a gcdBeforeMs at 0 and keeps the loop's own rule (a rule whose global cooldown has not come
    // up is not "next"), but the rule a swap weighs is one whose cooldown is the *in-flight cast's*:
    // every instant heal shares the cast's cooldown category (133, started when the cast started),
    // so "off the global cooldown" alone refuses every instant rule of every shipped rotation until
    // the cast has all but landed. An instant whose cooldown ends before the cast would
    // have landed is a heal that arrives earlier, not a stutter: the two 2000 ms heals a shipped
    // rotation carries (Holy Light 82326, Enveloping Mist 124682) leave 500 ms of room.
    //
    // A rule held back by its own cooldown, a band, an aura or a power gate is *not* recorded in
    // \a refusal - none of those is a clock the swap can beat. \a refusal names the first rule the
    // global cooldown alone held back, and how much of that cooldown was still running, which is
    // what lets the swap's decline line say which clock refused it instead of the bare `spell 0`
    // ("no rule of the rotation at all").
    //
    // The caller requires the answer to be an instant cast, so a swap never trades a
    // nearly-finished cast-time heal for another cast-time heal. The heal rotations are authored
    // instant-first (the `HEALER_STEPS` comment in `tools/rotation-compiler/compile_rotations.py`
    // and the rows it emitted into `contrib/bots/rotations/native/*` spell the order out: the cheap
    // instant heals first, the slow fillers behind them), which is what makes the rule this
    // returns the one the loop's next tick picks.
    float const range = HealRange(bot);
    BotRotationDsl::Context ctx(bot, bot->GetVictim(), *this);

    for (BotRotationDsl::Rule const& rule : program.Rules())
    {
        BotRotationDsl::Action const& action = rule.Action;
        if (action.Kind == BotRotationDsl::ActionKind::StartAttack)
            continue;

        // The rule has to be one the loop could aim at *this* member: the two party selectors are
        // the heal-target kinds, `self`/`none` and the enemy kinds cannot land on another member.
        if (action.Target != BotRotationDsl::TargetKind::PartyMember
            && action.Target != BotRotationDsl::TargetKind::LowestAlly)
            continue;

        SpellInfo const* const spellInfo = sSpellMgr->GetSpellInfo(action.SpellId, DIFFICULTY_NONE);
        if (!spellInfo || spellInfo->IsPassive() || !IsDirectHealingSpell(spellInfo))
            continue;
        if (!bot->HasSpell(action.SpellId))
            continue;

        // The rule is evaluated for *this* member: `StepTarget` is what the rule's own target-side
        // gates read, and the band its `target_hp_pct` gate names is the party selection's band.
        ctx.StepTarget = target;
        ctx.HealBandPct = 100;
        if (rule.Guard)
            BotRotationDsl::FindHealBand(*rule.Guard, ctx.HealBandPct);

        // A shipped heal rule carries `ready(<spell>)` *inside* its guard, so the readiness test is
        // the guard and the clock clause has to reach it through the context rather than through a
        // test beside it. First the loop's own rule (empty clause). Then - for a swap - the same
        // guard with this rule's cooldown out of the way, which is what tells "the clock held
        // it back" apart from "a band, an aura, the power gate or its own cooldown held it back".
        ctx.Clock = {};
        bool const guardHolds = BotRotationDsl::Program::Match(rule, ctx);
        if (!guardHolds)
        {
            if (!gcdBeforeMs)
                continue;

            ctx.Clock.SpellId = action.SpellId;
            ctx.Clock.IgnoreGcd = true;
            bool const clockIsTheOnlyObstacle = BotRotationDsl::Program::Match(rule, ctx);
            ctx.Clock = {};
            if (!clockIsTheOnlyObstacle)
                continue;
        }

        if (!bot->IsWithinDistInMap(target, range) || !bot->IsWithinLOSInMap(target) || InterferenceRefuses(bot, target))
            continue;

        // The clock the swap buys time on, and the one it never can: the spell's *own* cooldown is
        // asked first and refused whatever \a gcdBeforeMs says.
        if (!bot->GetSpellHistory()->IsReady(spellInfo))
            continue;
        if (BotAI::ShellHoldsCast(bot, spellInfo))
            continue;
        if (bot->GetSpellHistory()->HasGlobalCooldown(spellInfo))
        {
            uint32 const gcdLeftMs = uint32(bot->GetSpellHistory()->GetRemainingGlobalCooldown(spellInfo).count());
            if (!gcdBeforeMs || gcdLeftMs >= gcdBeforeMs)
            {
                // The rule is held back by the clock, not by its own cooldown (asked above), and not
                // by a band, an aura, the power gate or another cooldown either - the guard held as
                // it stands, or held once this cooldown was out of the way - so the swap's decline
                // line can name it.
                if (refusal && !refusal->SpellId)
                    *refusal = RotationHealRefusal{ action.SpellId, gcdLeftMs };
                continue;
            }
        }

        return spellInfo;
    }

    return nullptr;
}

bool BotRotationMgr::IsHealInFlightOn(Player* bot, Unit* target) const
{
    Group* const group = bot->GetGroup();
    if (!group || !target)
        return false;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member == bot || member->GetMap() != bot->GetMap())
            continue;
        if (!member->IsNonMeleeSpellCast(false))
            continue;

        for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
        {
            Spell* const spell = member->GetCurrentSpell(CurrentSpellTypes(i));
            if (!spell || !spell->m_spellInfo)
                continue;
            if (spell->m_targets.GetUnitTargetGUID() != target->GetGUID())
                continue;

            // Same effect set the reference's `IsTargetOfHealingSpell` predicate
            // tests: anything that puts health *back* counts as a heal in flight.
            SpellInfo const* const info = spell->m_spellInfo;
            if (info->HasEffect(SPELL_EFFECT_HEAL) || info->HasEffect(SPELL_EFFECT_HEAL_PCT)
                || info->HasEffect(SPELL_EFFECT_HEAL_MAX_HEALTH) || info->HasEffect(SPELL_EFFECT_HEAL_MECHANICAL))
                return true;
        }
    }

    return false;
}

bool BotRotationMgr::TryHealSwap(Player* bot, uint32 now)
{
    // The heal swap policy - and the one piece of the rotation
    // that runs *while the bot is casting*. The healer is committed to a
    // cast-time heal on one member, and a second member falls far enough below
    // that one that finishing the cast is the wrong thing to do. The block sits
    // at the top of `UpdateBot`, ahead of the `UNIT_STATE_CASTING` early-return:
    // that return is exactly what otherwise freezes the healer on its original
    // target for the whole cast. Cancelling here lets the ordinary rotation run in
    // the same tick, and it re-aims at the member that now needs it.
    //
    // Off by default (`Bot.Heal.SwapEnabled = 0`): the policy ships behind the
    // A/B its round decided, so an unmodified server heals exactly as before.
    if (!sBotConfig->Heal.SwapEnabled)
        return false;

    // The in-instance healer's two halves: the bot is the party's
    // healer, the switch that can turn the healer off is on, and the party stands
    // inside an instance - the same gate every `PartyMember` rule has.
    if (!sBotConfig->Heal.Enabled)
        return false;
    if (!bot->GetMap() || !bot->GetMap()->Instanceable() || !IsPartyHealer(bot))
        return false;

    Spell* const cast = InFlightHealCast(bot);
    if (!cast)
        return false;

    Group* const group = bot->GetGroup();
    if (!group)
        return false;


    // Never twice for one cast instance: the cast a swap was already spent on.
    // The cast is gone once it is cancelled, but a refused cancel (an immune or
    // uninterruptible cast) leaves it running, and this is what stops the tick
    // that follows from trying again.
    if (StateFor(bot).LastSwapCastId == cast->m_castId)
        return false;

    // Never chain cancels: two swaps by the same bot stay an interval apart.
    if (now < StateFor(bot).NextSwapMs)
        return false;

    // Never below the floor: a cast with less than `SwapFloorMs` left is about to
    // land, so abandoning it trades a heal that is nearly in for one that has not
    // started.
    uint32 const floorMs = uint32(sBotConfig->Heal.SwapFloorMs);
    if (cast->GetRemainingCastTime() < int32(floorMs))
        return false;

    // The member the cast is aimed at - the *old* target of the swap. Only a
    // party member is a comparison base: a self cast, an untargeted cast or a
    // friendly non-member is not the run's business.
    Unit* const from = cast->m_targets.GetUnitTarget();
    if (!from || !from->IsPlayer())
        return false;

    float const delta = float(sBotConfig->Heal.SwapDeltaPct);
    float const range = HealRange(bot);
    float const fromPct = from->GetHealthPct();

    // One pass over the party: prove the cast's target is one of them, and find
    // the member at least `SwapDeltaPct` further down that is not already covered
    // - "a heal is in flight on them" is the selector's own anti-overheal test,
    // so a swap never lands a second heal where one is already coming.
    bool fromIsMember = (from == bot);
    Player* to = nullptr;
    float worst = 101.0f;
    uint32 notFarEnough = 0, outOfRange = 0, covered = 0;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member->GetMap() != bot->GetMap())
            continue;

        if (member == from)
        {
            fromIsMember = true;
            continue;
        }

        if (member == bot || !member->IsAlive())
            continue;
        if (member->GetHealthPct() > fromPct - delta)
        {
            ++notFarEnough;
            continue;
        }
        if (!bot->IsWithinDistInMap(member, range) || !bot->IsWithinLOSInMap(member) || InterferenceRefuses(bot, member))
        {
            ++outOfRange;
            continue;
        }
        if (IsHealInFlightOn(bot, member))
        {
            ++covered;
            continue;
        }

        if (member->GetHealthPct() < worst)
        {
            worst = member->GetHealthPct();
            to = member;
        }
    }

    bool const debug = sBotConfig->Rotation.Debug;

    if (!fromIsMember)
        return false;

    if (!to)
    {
        // Declining is invisible from the outside - "the healer never swapped" and
        // "it never had a cast worth swapping" read the same in the log - so say
        // which half held, once per bot (the skip log's throttle, like the rest of
        // the manager's diagnostics), behind the same `Bot.Rotation.Debug` switch.
        if (debug && SkipLogOnce(bot, 0xF0000050u))
            BotEvent("Combat", "heal", "swap_declined").Bot(bot).UInt("spell", cast->m_spellInfo->Id).Str("target", from->GetName())
                .Real("target_hp", fromPct).UInt("delta", uint32(delta)).UInt("not_far_enough", notFarEnough)
                .UInt("out_of_range", outOfRange).UInt("covered", covered).Emit();
        return false;
    }

    // Instant-only, with the clock clause that makes it reachable. The rule the rotation would use on
    // the new member must be an instant cast - the cancel must never trade a nearly-finished
    // cast-time heal for another cast-time heal - and, when that instant's own *global* cooldown is
    // still running, the cooldown must end before the cast this would abandon had landed. The
    // second half is the margin `NextRotationHeal` is given: that rule's category (133, every instant
    // heal's) is the in-flight cast's own, started when that cast started, so "off the GCD" alone
    // refuses every instant rule of every shipped rotation until the cast has all but landed. An instant
    // whose cooldown ends before the cast does is a heal that arrives earlier, not a stutter: for
    // the 2000 ms casts a shipped rotation carries (Holy Light 82326, Enveloping Mist 124682), the
    // cooldown is over 500 ms before they land.
    BotRotationDsl::Program const* const rotation = ResolveRotationProgram(bot, GetRotationSpec(bot));
    if (!rotation)
        return false;

    int32 const remainingMs = cast->GetRemainingCastTime();
    RotationHealRefusal refusal;
    SpellInfo const* const replacement = NextRotationHeal(bot, *rotation, to, uint32(remainingMs), &refusal);
    if (!replacement || replacement->IsChanneled() || replacement->CalcCastTime() > 0)
    {
        if (debug && SkipLogOnce(bot, 0xF0000051u))
        {
            // Which half of the gate held, in the policy's own terms: a rule that is not an
            // instant, a rule on a global cooldown that outlasts the cast's own landing time, or
            // nothing the rotation can put on the member at all. The middle one is the case the
            // clock clause turns into a swap whenever the cooldown ends *first*, and it is why the
            // line no longer prints a bare `spell 0`, which reads as "no rule of the rotation at all".
            std::string why;
            if (replacement)
                why = fmt::format("the rotation's next heal for it (spell {}) is not an instant cast", replacement->Id);
            else if (refusal.SpellId)
                why = fmt::format("the rotation's next heal for it (spell {}) is on its global cooldown for another {} ms - past the {} ms the in-flight cast has left",
                    refusal.SpellId, refusal.GcdLeftMs, uint32(remainingMs));
            else
                why = "no rule of its rotation can reach it";

            BotEvent("Combat", "heal", "swap_kept").Bot(bot).Str("to", to->GetName()).Real("to_hp", to->GetHealthPct())
                .Str("from", from->GetName()).Real("from_hp", fromPct).Str("why", why).UInt("spell", cast->m_spellInfo->Id).Emit();
        }
        return false;
    }

    // Everything the log line and the two state fields need, read *before* the
    // interrupt: `InterruptNonMeleeSpells` ends the cast and the `Spell` object
    // is freed by the time it returns.
    uint32 const cancelledId = cast->m_spellInfo->Id;
    ObjectGuid const castId = cast->m_castId;

    // The admitted rule's own global cooldown, read here for the same reason as the rest of this
    // block - and because interrupting a PREPARING cast clears the global cooldown it started
    // (`Spell::cancel` -> `CancelGlobalCooldown`), which is also why the re-aimed instant goes out
    // at once rather than at the end of the cooldown this reads. Non-zero means the rule was
    // admissible *because* that cooldown ends before the cast would have landed, i.e. the clock
    // clause is what fired; a rule that was simply ready reads 0.
    uint32 const replacementGcdLeftMs = uint32(bot->GetSpellHistory()->GetRemainingGlobalCooldown(replacement).count());

    // The cast this swap is spent on, and the throttle that stops the next one.
    // The gap since the *previous* cancel is `next - interval` (the field the
    // last swap stored), which the log line carries so the "never chain cancels"
    // bound is checkable from the log and not only by construction.
    uint32 const intervalMs = uint32(sBotConfig->Heal.SwapIntervalMs);
    uint32 const sinceLastMs = StateFor(bot).NextSwapMs ? now - (StateFor(bot).NextSwapMs - intervalMs) : 0;
    StateFor(bot).LastSwapCastId = castId;
    StateFor(bot).NextSwapMs = now + intervalMs;

    bot->InterruptNonMeleeSpells(false, cancelledId, false);

    // The tail of the line names the clock clause when it is what fired: the rule was on the global
    // cooldown the in-flight cast owns, and it was taken anyway because that cooldown ends before
    // the cast would have landed. A rule that was simply ready reads exactly as it did before.
    BotEvent("Combat", "heal", "swap").Bot(bot).Str("cast_id", castId.ToString()).Str("to", to->GetName()).Real("to_hp", to->GetHealthPct())
        .UInt("delta", uint32(delta)).Str("from", from->GetName()).Real("from_hp", fromPct).UInt("cancelled_spell", cancelledId)
        .Real("left_s", float(remainingMs) / 1000.0f).UInt("replacement_spell", replacement->Id)
        .UInt("replacement_gcd_left_ms", replacementGcdLeftMs).UInt("remaining_ms", uint32(remainingMs)).UInt("since_last_ms", sinceLastMs).Emit();

    return true;
}
