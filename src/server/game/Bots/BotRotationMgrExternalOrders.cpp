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

#include "BotBurstOrders.h"
#include "BotCooldownBoard.h"
#include "BotPullApproachOrders.h"
#include "BotSoakPlanner.h"
#include "BotTankRelief.h"
#include "BotRotationMgr.h"
#include "BotEncounterReport.h"
#include "BotAI.h"
#include "BotAfterTankOrders.h"
#include "BotBlowHeal.h"
#include "BotDefensiveOrders.h"
#include "BotEventLog.h"
#include "BotExternalPlanner.h"
#include "BotKickPlanner.h"
#include "BotPullPlanOrders.h"
#include "Timer.h"
#include "BotInstanceController.h"
#include "BotOrderEmit.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotTimeline.h"
#include "GameTime.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "BotCastTiming.h"
#include "BotDefensiveAura.h"
#include "BotRotationMgrInternal.h"
#include "BotPlanMemo.h"
#include "BotSoakOrders.h"
#include <algorithm>
#include <array>
#include <limits>

using namespace BotRotationDetail;

namespace
{
    /// The externals whose aura covers a member whoever cast them (a human's included), beside the spells of the party
    /// healers' external rows: Pain Suppression, Ironbark, Life Cocoon, Blessing of Sacrifice, Guardian Spirit, Time
    /// Dilation, Blessing of Protection, Blessing of Spellwarding.
    constexpr std::array<uint32, 8> BOT_EXTERNAL_AURAS = { 33206, 102342, 116849, 6940, 47788, 357170, 1022, 204018 };
    /// The tank walls whose aura (`BotDefensiveAura::Of`), cast by the tank on itself, covers it, beside the spells of its own `self_deadly` rows:
    /// Shield Wall, Last Stand, Survival Instincts, Barkskin, Guardian of Ancient Kings, Ardent Defender, Icebound
    /// Fortitude, Vampiric Blood, Fortifying Brew, Metamorphosis, Fiery Brand.
    constexpr std::array<uint32, 11> BOT_TANK_WALLS = { 871, 12975, 61336, 22812, 86659, 31850, 48792, 55233, 115203, 187827, 204021 };
    /// The reach an external with no range in its spell data is given.
    constexpr float BOT_EXTERNAL_DEFAULT_RANGE = 40.0f;
    /// The recovery an external with none in its spell data is ranked by.
    constexpr uint32 BOT_EXTERNAL_DEFAULT_RECOVERY_MS = 120000;
    /// The longest global cooldown: a recovery up to this is not an external's own.
    constexpr uint32 BOT_EXTERNAL_GCD_MS = 1500;
    /// A heal answers a hit that a member missing this much health or less outlives from full health with this much above the floor.
    constexpr float BOT_EXTERNAL_HEAL_MISSING_PCT = 50.0f;
    constexpr float BOT_EXTERNAL_HEAL_MARGIN_PCT = 5.0f;

    /// A member falls to the first raid damage window when it falls no more than this before its first hit.
    constexpr uint32 BOT_EXTERNAL_FIRST_SLACK_MS = 500;
    /// An external is back for a raid damage window when it is ready this long before the first hit.
    constexpr uint32 BOT_EXTERNAL_READY_LEAD_MS = 500;

    struct ExternalRow
    {
        uint32 Spell = 0;
        bool SelfOk = true;
    };

    /// The externals \a program casts: the spells of its reservation rows (`first(party_members, deadly and
    /// deadly_by_ability ...)`), and whether those rows let the healer pick itself; then those only the controller's order casts
    /// (`assigned_external_target`).
    std::vector<ExternalRow> ExternalRowsOf(BotRotationDsl::Program const& program)
    {
        std::vector<ExternalRow> out;
        for (uint32 gate : { uint32(BotRotationDsl::G_ElemDeadlyByAbility), uint32(BotRotationDsl::G_AssignedExternalTarget) })
        {
            for (uint32 const index : program.TargetRules(gate))
            {
                BotRotationDsl::Rule const& rule = program.Rules()[index];
                if (!rule.Action.SpellId)
                    continue;
                if (std::any_of(out.begin(), out.end(), [&](ExternalRow const& row) { return row.Spell == rule.Action.SpellId; }))
                    continue;
                out.push_back({ rule.Action.SpellId, !ExprReferencesGate(*rule.Action.TargetExpr, BotRotationDsl::G_ElemIsSelf) });
            }
        }
        return out;
    }

    /// The spells \a program casts on the bot from the rows that ask for \a gate.
    std::vector<uint32> OwnSpellsOf(BotRotationDsl::Program const& program, uint32 gate)
    {
        std::vector<uint32> out;
        for (uint32 const index : program.GuardRules(gate))
        {
            BotRotationDsl::Rule const& rule = program.Rules()[index];
            if (rule.Action.SpellId && !rule.Action.TargetExpr
                && (rule.Action.Target == BotRotationDsl::TargetKind::None || rule.Action.Target == BotRotationDsl::TargetKind::Self)
                && ExprAsksGate(*rule.Guard, gate)
                && std::find(out.begin(), out.end(), rule.Action.SpellId) == out.end())
                out.push_back(rule.Action.SpellId);
        }
        return out;
    }

    /// The walls \a program casts on the bot from its `self_deadly` rows. A strike that only throws creatures back (`bot_peel_spell`) takes
    /// nothing off a hit under way: its row still casts it, no order counts on it.
    std::vector<uint32> WallSpellsOf(BotRotationDsl::Program const& program)
    {
        std::vector<uint32> walls = OwnSpellsOf(program, BotRotationDsl::G_SelfDeadly);
        std::vector<uint32> const& pushes = BotAfterTankOrders::PushSpells();
        std::erase_if(walls, [&](uint32 spell) { return std::find(pushes.begin(), pushes.end(), spell) != pushes.end(); });
        return walls;
    }

    BotRotationDsl::Program const* ProgramOf(Player* player)
    {
        if (!player || !sBotMgr->IsBotLoggedIn(player->GetGUID()))
            return nullptr;
        uint32 const spec = sBotRotationMgr->GetRotationSpec(player);
        return spec ? sBotRotationMgr->ResolveRotationProgram(player, spec) : nullptr;
    }

    struct Cover
    {
        uint32 EndMs = 0;
        uint32 Spell = 0;
        ObjectGuid Caster;
    };

    /// The external or (for a tank) own wall standing on \a member longest.
    Cover CoverOf(Unit const* member, bool tank, std::vector<uint32> const& externals, std::vector<uint32> const& walls, uint32 nowMs)
    {
        Cover cover;
        auto const consider = [&](uint32 spell, bool own)
        {
            for (auto [itr, end] = member->GetAppliedAuras().equal_range(BotDefensiveAura::Of(spell)); itr != end; ++itr)
            {
                Aura const* const aura = itr->second->GetBase();
                if (own && aura->GetCasterGUID() != member->GetGUID())
                    continue;
                int32 const left = aura->GetDuration();
                uint32 const endMs = nowMs + uint32(left > 0 ? left : 10000);
                if (!cover.EndMs || BotKickPlan::After(endMs, cover.EndMs))
                    cover = { endMs, spell, aura->GetCasterGUID() };
            }
        };
        for (uint32 spell : BOT_EXTERNAL_AURAS)
            consider(spell, false);
        for (uint32 spell : externals)
            if (std::find(BOT_EXTERNAL_AURAS.begin(), BOT_EXTERNAL_AURAS.end(), spell) == BOT_EXTERNAL_AURAS.end())
                consider(spell, false);
        if (tank)
        {
            for (uint32 spell : BOT_TANK_WALLS)
                consider(spell, true);
            for (uint32 spell : walls)
                if (std::find(BOT_TANK_WALLS.begin(), BOT_TANK_WALLS.end(), spell) == BOT_TANK_WALLS.end())
                    consider(spell, true);
        }
        return cover;
    }

    float ReachOf(SpellInfo const* info, Player* bot)
    {
        float const range = info ? info->GetMaxRange(true, bot) : 0.0f;
        return range > 0.0f ? range : BOT_EXTERNAL_DEFAULT_RANGE;
    }

    /// The time \a info takes to come back once spent: its cooldown, or the recovery of a charge for a spell with
    /// charges (Pain Suppression, Life Cocoon). A value no longer than a global cooldown is the category's, not the
    /// external's own.
    uint32 RecoveryMsOf(SpellInfo const* info, Player const* bot)
    {
        if (!info)
            return BOT_EXTERNAL_DEFAULT_RECOVERY_MS;
        uint32 recovery = BotRotationDetail::ModifiedCooldownMs(info, bot);
        if (info->ChargeCategoryId)
            if (int32 const charge = bot->GetSpellHistory()->GetChargeRecoveryTime(info->ChargeCategoryId); charge > 0)
                recovery = std::max<uint32>(recovery, uint32(charge));
        return recovery > BOT_EXTERNAL_GCD_MS ? recovery : BOT_EXTERNAL_DEFAULT_RECOVERY_MS;
    }

    /// The raid damage windows of \a party still to come after the pull's first, each with the members but the tank that neither their
    /// whole-fight plan nor a defensive or external standing through it answers. One that only more health or the shield of a trinket
    /// is planned for is `Guarded`.
    std::vector<BotExternalPlan::RaidTurn> RaidTurnsOf(BotInstanceController& controller, ObjectGuid party, std::vector<Player*> const& members, uint32 nowMs)
    {
        std::vector<BotExternalPlan::RaidTurn> out;
        auto const& board = controller.CooldownBoard();
        auto const turns = board.RaidTurns.find(party);
        if (turns == board.RaidTurns.end() || turns->second.empty())
            return out;
        std::vector<BotCooldownBoard::ThrowWindow> const throws = board.FightWindows(party);
        std::vector<BotCooldownBoard::UpcomingSpan const*> spans;
        for (BotCooldownBoard::UpcomingSpan const& span : turns->second)
        {
            SpellInfo const* const hit = sSpellMgr->GetSpellInfo(span.HitSpell ? span.HitSpell : span.Spell, DIFFICULTY_NONE);
            if (span.First || span.PastEnd || !hit || !BotExternalPlan::After(span.LandMs, nowMs))
                continue;
            BotExternalPlan::RaidTurn turn;
            turn.LandMs = span.LandMs;
            turn.SchoolMask = hit->GetSchoolMask();
            out.push_back(std::move(turn));
            spans.push_back(&span);
        }
        for (Player* const member : members)
        {
            BotRotationDsl::Program const* const program = ProgramOf(member);
            if (!program || !member->IsAlive() || sBotLfgMgr->IsPartyTank(member))
                continue;
            std::vector<BotDefensivePlan::Defensive> const defensives = OwnDefensivesOf(member, WallSpellsOf(*program), nowMs);
            std::vector<BotDefensivePlan::FightUse> const fight = FightPlanOf(member, throws, turns->second, defensives, nowMs, false);
            uint32 standsMs = ExternalAuraEndMs(member, nowMs);
            uint32 healthMs = 0;        // more health stands until then
            for (BotDefensivePlan::Defensive const& defensive : defensives)
                if (defensive.MoreHealth)
                    healthMs = defensive.StandsUntilMs;
                else if (defensive.StandsUntilMs && (!standsMs || BotExternalPlan::After(defensive.StandsUntilMs, standsMs)))
                    standsMs = defensive.StandsUntilMs;
            for (std::size_t i = 0; i < out.size(); ++i)
            {
                if ((standsMs && !BotExternalPlan::After(out[i].LandMs, standsMs)) || SpanDamageOn(member, *spans[i], nowMs) < float(member->GetMaxHealth()))
                    continue;
                auto const use = std::find_if(fight.begin(), fight.end(), [&](BotDefensivePlan::FightUse const& planned) { return planned.StartMs == out[i].LandMs; });
                bool const moreHealth = use != fight.end() && std::any_of(defensives.begin(), defensives.end(),
                    [&](BotDefensivePlan::Defensive const& defensive) { return defensive.Spell == use->Spell && defensive.MoreHealth; });
                if (use != fight.end() && !moreHealth)
                    continue;
                out[i].Members.push_back({ member->GetGUID(), BotAI::ResolveCombatPosture(member) == BotAI::CombatPosture::Melee && !sBotRotationMgr->IsPartyHealer(member),
                    spans[i]->Shielded || moreHealth || (healthMs && !BotExternalPlan::After(out[i].LandMs, healthMs)) });
            }
        }
        return out;
    }

    BotExternalPlan::Reason ExternalOrderRefusal(Player* bot, uint32 spell, Unit* target)
    {
        using Reason = BotExternalPlan::Reason;
        if (!bot->IsAlive())
            return Reason::Dead;
        if (bot->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
            return Reason::Stunned;
        if (bot->HasAuraType(SPELL_AURA_MOD_SILENCE))
            return Reason::Silenced;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
        if (!info || !bot->HasSpell(spell))
            return Reason::NotKnown;
        if (BotRotationDetail::ReadyInMs(bot, info))
            return Reason::Cooldown;
        if (!target || !target->IsAlive() || !target->IsInWorld() || target->GetMap() != bot->GetMap())
            return Reason::TargetDead;
        if (target != bot && (!bot->IsWithinDistInMap(target, ReachOf(info, bot)) || !bot->IsWithinLOSInMap(target)))
            return Reason::Range;
        if (InterferenceRefuses(bot, target))
            return Reason::Interference;
        return Reason::None;
    }
}

namespace BotRotationDetail
{
    bool TargetBars(SpellInfo const* info, Unit const* target)
    {
        return info->ExcludeTargetAuraSpell && target->HasAura(info->ExcludeTargetAuraSpell);
    }

    bool IgnoresBar(Player const* bot, SpellInfo const* info) { return bot->HasAuraTypeWithAffectMask(SPELL_AURA_ABILITY_IGNORE_AURASTATE, info); }

    uint32 BarredMs(Player const* bot, SpellInfo const* info)
    {
        // The mark that bars a spell goes with Forbearance, whose own duration is the shorter one.
        constexpr uint32 FORBEARANCE = 25771;
        Aura const* const forbearance = bot->GetAura(FORBEARANCE);
        int32 leftMs = 0;
        for (uint32 const forbids : { IgnoresBar(bot, info) ? 0u : info->ExcludeCasterAuraSpell, info->ExcludeTargetAuraSpell })
            if (Aura const* const aura = forbids ? bot->GetAura(forbids) : nullptr)
                leftMs = std::max(leftMs, forbearance && forbearance->GetDuration() > 0 ? std::min(aura->GetDuration(), forbearance->GetDuration()) : aura->GetDuration());
        return uint32(leftMs);
    }

    uint32 AnsweredSchools(SpellInfo const* info)
    {
        uint32 schools = 0;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsAura(SPELL_AURA_SCHOOL_IMMUNITY) || effect.IsAura(SPELL_AURA_SPLIT_DAMAGE_PCT) || effect.IsAura(SPELL_AURA_SCHOOL_ABSORB)
                || (effect.IsAura(SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN) && effect.CalcValue() < 0))
                schools |= uint32(effect.MiscValue);
        return schools;
    }

    BotRotationDsl::Program const* RotationProgramOf(Player* player) { return ProgramOf(player); }

    std::vector<uint32> SelfDeadlySpellsOf(BotRotationDsl::Program const& program) { return WallSpellsOf(program); }

    std::vector<uint32> TankHitSpellsOf(BotRotationDsl::Program const& program)
    {
        std::vector<uint32> out = OwnSpellsOf(program, BotRotationDsl::G_TankHitMs);
        std::vector<uint32> const walls = WallSpellsOf(program);
        // Only what stands on the tank as an aura of its own can answer a hit.
        std::erase_if(out, [&](uint32 spell)
        {
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
            return std::find(walls.begin(), walls.end(), spell) != walls.end() || !info || !info->HasAura(SPELL_AURA_SCHOOL_ABSORB);
        });
        return out;
    }

    uint32 ExternalAuraEndMs(Unit const* member, uint32 nowMs, uint32* spell /*= nullptr*/)
    {
        Cover const cover = CoverOf(member, false, {}, {}, nowMs);
        if (spell)
            *spell = cover.Spell;
        return cover.EndMs;
    }

    uint32 ModifiedCooldownMs(SpellInfo const* info, Player const* bot)
    {
        struct Cooldown;
        return BotPlanMemo::Of<Cooldown>(bot, info->Id | uint64(info->Difficulty) << 32, [&]() -> uint32
        {
            int32 cooldown = int32(info->RecoveryTime), category = int32(info->CategoryRecoveryTime);
            if (cooldown > 0)
                bot->ApplySpellMod(info, SpellModOp::Cooldown, cooldown);
            if (category > 0 && !info->HasAttribute(SPELL_ATTR6_NO_CATEGORY_COOLDOWN_MODS))
                bot->ApplySpellMod(info, SpellModOp::Cooldown, category);
            return uint32(std::max({ cooldown, category, 0 }));
        });
    }

    uint32 StandsMs(SpellInfo const* info, Player const* caster)
    {
        struct Duration;
        return BotPlanMemo::Of<Duration>(caster, info->Id | uint64(info->Difficulty) << 32, [&]() -> uint32
        {
            int32 duration = info->GetMaxDuration();
            if (duration > 0)
                caster->ApplySpellMod(info, SpellModOp::Duration, duration);
            return uint32(std::max(0, duration));
        });
    }

    SpellInfo const* CastOf(Player const* player, SpellInfo const* info)
    {
        SpellInfo const* const cast = static_cast<Unit const*>(player)->GetCastSpellInfo(info).SpellInfo;
        return cast && !cast->IsPassive() ? cast : info;
    }

    uint32 ReadyInMs(Player const* player, SpellInfo const* info)
    {
        SpellHistory const* const history = player->GetSpellHistory();
        auto const leftOf = [&](SpellInfo const* spell) -> uint32
        {
            if (history->IsReady(spell))
                return 0;
            int64 left = std::chrono::duration_cast<Milliseconds>(history->GetRemainingCooldown(spell)).count();
            if (spell->ChargeCategoryId)
                left = std::max<int64>(left, std::chrono::duration_cast<Milliseconds>(history->GetNextChargeRemaining(spell->ChargeCategoryId)).count());
            return uint32(std::clamp<int64>(left, 1, std::numeric_limits<int32>::max()));
        };
        SpellInfo const* const cast = CastOf(player, info);
        return BotCastTiming::ReadyInMs(leftOf(info), cast != info, cast != info ? leftOf(cast) : 0);
    }

    uint32 SpellRecoveryMs(SpellInfo const* info, Player const* bot) { return RecoveryMsOf(info, bot); }

    char const* ExternalRowKind(BotRotationDsl::Rule const& rule)
    {
        if (!rule.Action.SpellId)
            return nullptr;
        if (rule.Action.TargetExpr)
        {
            if (ExprReferencesGate(*rule.Action.TargetExpr, BotRotationDsl::G_AssignedExternalTarget))
                return "assigned";
            if (ExprReferencesGate(*rule.Action.TargetExpr, BotRotationDsl::G_ElemDeadlyByAbility))
                return "reserve";
        }
        if (rule.Guard && ExprReferencesGate(*rule.Guard, BotRotationDsl::G_TargetExternalClaimed))
            return "threshold";
        return nullptr;
    }
}

namespace BotRotationDetail
{
    float RedirectEndPct(Player* caster, SpellInfo const* info)
    {
        float endPct = 0.0f;
        for (SpellEffectInfo const& part : info->GetEffects())
            if (part.IsEffect(SPELL_EFFECT_DUMMY))
                endPct = float(part.CalcValue(caster));
        return endPct;
    }
}

namespace
{
    /// What the redirect of \a info hands \a caster over the stretch a defensive is weighed on, % of its maximum health: its share of all that is expected at \a member.
    float HandedAheadPct(Player* caster, Player const* member, SpellInfo const* info)
    {
        float sharePct = 0.0f;
        for (SpellEffectInfo const& part : info->GetEffects())
            if (part.IsAura(SPELL_AURA_SPLIT_DAMAGE_PCT))
                sharePct = std::max(sharePct, float(part.CalcValue(caster)));
        return BotDefensiveOrders::AheadPctOf(member, BotDefensiveValue::WEIGHED_MS) * sharePct / 100.0f * float(member->GetMaxHealth())
            / float(std::max<uint64>(1, caster->GetMaxHealth()));
    }

    /// Whether \a caster does not live through the redirect \a info on \a member for as long as it stands, by the projection of the gather \a member tanks:
    /// the redirect ends at its own mark, and what strikes the caster itself goes on.
    bool FallsUnderRedirect(Player* caster, Player const* member, SpellInfo const* info, float floorPct)
    {
        std::optional<float> const leavesPct = BotDefensiveOrders::RedirectLeavesPct(caster, member, info);
        return leavesPct && *leavesPct < floorPct;
    }

    /// The health \a caster is left with by all that is expected at it over that stretch, at \a projectedPct at most, and by the boss's hit it is
    /// likely drawn for while the redirect \a info stands.
    float LeftAheadPct(Player const* caster, SpellInfo const* info, float projectedPct)
    {
        return std::min({ projectedPct, caster->GetHealthPct() - BotDefensiveOrders::AheadPctOf(caster, BotDefensiveValue::WEIGHED_MS),
            caster->GetHealthPct() - BotRotationDetail::DrawnAheadPct(caster, uint32(std::max<int32>(0, info->GetDuration()))) });
    }
}

bool BotRotationMgr::RedirectFells(Player* caster, Player const* member, SpellInfo const* info, float savedPct, std::optional<float> floorPct /*= {}*/) const
{
    // What a redirect takes off the member goes to its caster, unless that is immune.
    if (caster == member || !info->HasAura(SPELL_AURA_SPLIT_DAMAGE_PCT))
        return false;
    float const endPct = RedirectEndPct(caster, info);
    if (FallsUnderRedirect(caster, member, info, floorPct.value_or(std::max(endPct, float(sBotTimeline->DeadlyFloorPct())))))
        return true;
    if (caster->IsImmunedToDamage(SPELL_SCHOOL_MASK_ALL))
        return false;
    BotTimeline::View const own = TimelineViewOf(caster);
    float const ownPct = LeftAheadPct(caster, info, own.Present ? own.StayingLowestPct : caster->GetHealthPct());
    float const handedPct = std::max(HandedAheadPct(caster, member, info), std::max(0.0f, savedPct) * float(member->GetMaxHealth()) / float(std::max<uint64>(1, caster->GetMaxHealth())));
    return BotExternalPlan::CasterFalls(caster->GetHealthPct(), ownPct, handedPct, endPct, floorPct.value_or(float(sBotTimeline->DeadlyFloorPct())));
}

bool BotRotationMgr::RedirectPressFells(Player* caster, Player* member, SpellInfo const* info) const
{
    if (caster == member || !info->HasAura(SPELL_AURA_SPLIT_DAMAGE_PCT))
        return false;
    if (FallsUnderRedirect(caster, member, info, std::max(RedirectEndPct(caster, info), float(sBotTimeline->DeadlyFloorPct()))))
        return true;
    if (caster->IsImmunedToDamage(SPELL_SCHOOL_MASK_ALL))
        return false;
    BotTimeline::View const own = TimelineViewOf(caster);
    BotTimeline::View const view = TimelineViewOf(member);
    BotTimeline::View after;
    if (!own.Present || !view.Present || !ProtectionEffect(caster, member, info, 0, after))
        return false;
    float const handedPct = std::max(HandedAheadPct(caster, member, info), std::max(0.0f, after.StayingLowestPct - view.StayingLowestPct) * float(member->GetMaxHealth())
        / float(std::max<uint64>(1, caster->GetMaxHealth())));
    return BotExternalPlan::PressFells(caster->GetHealthPct(), LeftAheadPct(caster, info, own.StayingLowestPct), handedPct, RedirectEndPct(caster, info),
        float(sBotTimeline->DeadlyFloorPct()));
}

bool BotRotationMgr::OwnAnswerReady(Player* player, BotRotationDsl::Program const& program, uint32 nowMs) const
{
    if (!sBotTimeline->PredictedDefensive())
        return false;
    for (BotDefensivePlan::Defensive const& defensive : OwnDefensivesOf(player, WallSpellsOf(program), nowMs))
    {
        BotTimeline::View after;
        if (!defensive.ReadyInMs && !defensive.StandsUntilMs
            && ProtectionEffect(player, player, sSpellMgr->GetSpellInfo(defensive.Spell, DIFFICULTY_NONE), 0, after) && !after.DeadlyStaying)
            return true;
    }
    return false;
}

void BotRotationMgr::WeighAnswers(Player* player, BotTimeline::View const& view, uint32 nowMs, std::vector<BotExternalPlan::Agent>& agents,
    BotExternalPlan::Member& member) const
{
    float const floorPct = float(sBotTimeline->DeadlyFloorPct());
    float const missingPct = 100.0f - member.HealthPct;
    member.HealAnswers = view.StayingByAbility && missingPct <= BOT_EXTERNAL_HEAL_MISSING_PCT
        && view.StayingLowestPct + missingPct >= floorPct + BOT_EXTERNAL_HEAL_MARGIN_PCT;

    if (BotRotationDsl::Program const* const program = ProgramOf(player))
        member.OwnAnswers = OwnAnswerReady(player, *program, nowMs);

    for (BotExternalPlan::Agent& agent : agents)
    {
        Player* const caster = agent.Party == member.Party && agent.Alive ? ObjectAccessor::GetPlayer(*player, agent.Bot) : nullptr;
        if (!caster)
            continue;
        for (BotExternalPlan::External& external : agent.Externals)
        {
            SpellInfo const* const info = external.ReadyInMs ? nullptr : sSpellMgr->GetSpellInfo(external.Spell, DIFFICULTY_NONE);
            BotTimeline::View after;
            // A spell whose protection the projection does not read is not weighed.
            if (!info || !ProtectionEffect(caster, player, info, 0, after))
                continue;
            BotExternalPlan::Effect effect;
            effect.Target = member.Guid;
            effect.AfterPct = after.StayingLowestPct;
            effect.Answers = !after.DeadlyStaying;
            effect.CasterFalls = RedirectFells(caster, player, info, after.StayingLowestPct - view.StayingLowestPct);
            effect.CasterDies = effect.CasterFalls && RedirectFells(caster, player, info, after.StayingLowestPct - view.StayingLowestPct, 0.0f);
            external.Effects.push_back(effect);
        }
    }
}

void BotRotationMgr::PlanExternalOrders(BotInstanceController& controller, Map* map)
{
    BotExternalPlan::Lane board = controller.ExternalLane();
    BotExternalPlan::Config const config;
    uint32 const now = GameTime::GetGameTimeMS();
    BotExternalPlan::Snapshot snapshot;
    snapshot.NowMs = now;

    if (sBotTimeline->ExternalReserve())
    {
        for (ObjectGuid const& groupGuid : controller.RunGroups())
        {
            Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
            if (!group)
                continue;
            std::vector<Player*> members;
            bool engaged = false;
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource())
                    if (member->IsInWorld() && member->GetMap() == map)
                    {
                        members.push_back(member);
                        if (member->IsAlive() && (member->IsInCombat() || BleedsOut(member)))
                            engaged = true;
                    }
            if (members.empty() || !engaged)
                continue;
            snapshot.Parties.push_back(groupGuid);

            // The healers and their externals; their spells are covers too.
            std::vector<uint32> externalSpells;
            Player* projector = nullptr;
            for (Player* const member : members)
            {
                BotRotationDsl::Program const* const program = ProgramOf(member);
                if (!program)
                    continue;
                std::vector<ExternalRow> const rows = ExternalRowsOf(*program);
                if (rows.empty())
                    continue;
                BotExternalPlan::Agent agent;
                agent.Bot = member->GetGUID();
                agent.Name = member->GetName();
                agent.Party = groupGuid;
                agent.Alive = member->IsAlive();
                agent.CanAct = !member->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING)
                    && !member->HasAuraType(SPELL_AURA_MOD_SILENCE);
                if (agent.Alive && !member->IsImmunedToDamage(SPELL_SCHOOL_MASK_ALL))
                {
                    BotTimeline::View const own = TimelineViewOf(member);
                    // One with an answer of its own ready meets its own hits with that.
                    agent.Falls = own.Present && own.DeadlyStaying && (own.StayingByAbility || !sBotLfgMgr->IsPartyTank(member)) && !OwnAnswerReady(member, *program, now);
                    agent.Dies = agent.Falls && own.StayingLowestPct <= 0.0f;
                }
                float reach = 0.0f;
                for (ExternalRow const& row : rows)
                {
                    SpellInfo const* const info = sSpellMgr->GetSpellInfo(row.Spell, DIFFICULTY_NONE);
                    if (std::find(externalSpells.begin(), externalSpells.end(), row.Spell) == externalSpells.end())
                        externalSpells.push_back(row.Spell);
                    if (!info || !member->HasSpell(row.Spell))
                        continue;
                    BotExternalPlan::External external;
                    external.Spell = row.Spell;
                    // Its own Divine Shield answers more than a Blessing of Protection that bars it for as long.
                    external.SelfOk = row.SelfOk && !ImmunityBarredBy(member, *program, info);
                    external.TankOk = !info->HasAura(SPELL_AURA_SCHOOL_IMMUNITY);
                    external.FullHeal = info->HasEffect(SPELL_EFFECT_HEAL_MAX_HEALTH);
                    for (Player* const target : members)
                        if (TargetBars(info, target))
                            external.Barred.push_back(target->GetGUID());
                    external.RecoveryMs = RecoveryMsOf(info, member);
                    external.DurationMs = uint32(std::max<int32>(info->GetMaxDuration(), 0));
                    external.SchoolMask = AnsweredSchools(info);
                    external.Redirects = info->HasAura(SPELL_AURA_SPLIT_DAMAGE_PCT);
                    external.Pacifies = info->HasAura(SPELL_AURA_MOD_PACIFY) || info->HasAura(SPELL_AURA_MOD_PACIFY_SILENCE);
                    external.ReadyInMs = BotRotationDetail::ReadyInMs(member, info);
                    reach = std::max(reach, ReachOf(info, member));
                    agent.Externals.push_back(external);
                }
                if (agent.Alive && reach > 0.0f)
                    for (Player* const target : members)
                        if (target->IsAlive() && (target == member || (member->IsWithinDistInMap(target, reach) && member->IsWithinLOSInMap(target))))
                            (InterferenceRefuses(member, target) ? agent.Across : agent.InReach).push_back(target->GetGUID());
                if (!projector && agent.Alive)
                    projector = member;
                snapshot.Agents.push_back(std::move(agent));
            }
            // The raid damage windows still to come: the members nothing of their own answers get the healers' externals, which are kept for them.
            std::vector<BotExternalPlan::Agent> partyAgents;
            for (BotExternalPlan::Agent const& agent : snapshot.Agents)
                if (agent.Party == groupGuid)
                    partyAgents.push_back(agent);
            std::vector<BotExternalPlan::RaidUse> raidUses;
            std::vector<BotExternalPlan::RaidTurn> const raidTurns = RaidTurnsOf(controller, groupGuid, members, now);
            if (!partyAgents.empty())
                raidUses = BotExternalPlan::PlanRaidTurns(partyAgents, raidTurns, now, BOT_EXTERNAL_READY_LEAD_MS);
            controller.CooldownBoard().OpenHits[groupGuid] = BotExternalPlan::OpenAtNext(raidTurns, raidUses);
            for (BotExternalPlan::Agent& agent : snapshot.Agents)
                if (agent.Party == groupGuid)
                    for (BotExternalPlan::External& external : agent.Externals)
                    {
                        external.KeptForMs = BotExternalPlan::KeptForTurn(raidUses, agent.Bot, external.Spell, now);
                        // The guard plan's next use keeps it the same way.
                        if (Player const* const healer = external.KeptForMs ? nullptr : ObjectAccessor::GetPlayer(map, agent.Bot))
                            if (std::optional<uint32> const keptMs = BotBurstOrders::GuardKeptMs(controller, healer, BotBurstPlan::Action::Spell, external.Spell))
                            {
                                external.KeptForMs = std::max<uint32>(1, *keptMs);
                                external.KeptForGuard = true;
                            }
                    }
            // One that also keeps the aura of touch circles off its member goes out while such circles wait, unless a cure of one member after
            // another answers them.
            for (BotSoakPlan::TouchField const& field : controller.SoakLane().Fields())
            {
                SpellInfo const* const touch = field.Party == groupGuid && controller.SoakLane().OpenMs(groupGuid, field.Aura, getMSTime())
                    ? sSpellMgr->GetSpellInfo(field.Aura, map->GetDifficultyID()) : nullptr;
                if (!touch || GroupCureUp(controller, members, uint8(touch->Dispel)))
                    continue;
                for (BotExternalPlan::RaidUse& use : raidUses)
                    if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(use.Spell, DIFFICULTY_NONE); info && BotSoakOrders::KeepsOff(info, touch)
                        && BotExternalPlan::GoesForTouches(use, uint32(std::max(info->GetMaxDuration(), 0)), now))
                        use.FireMs = now;
            }
            uint32 firstLandMs = 0;
            if (auto const turns = controller.CooldownBoard().RaidTurns.find(groupGuid); turns != controller.CooldownBoard().RaidTurns.end())
                for (BotCooldownBoard::UpcomingSpan const& span : turns->second)
                    if (span.First)
                        firstLandMs = span.LandMs;
            for (BotOrder::Order const& order : controller.CooldownLane().Orders())
                if (order.Party == groupGuid && order.Why != BotExternalPlan::Reason::Own && BotOrder::IsUnfired(order.State))
                {
                    snapshot.GroupOrdered.push_back(groupGuid);
                    break;
                }

            for (Player* const player : members)
            {
                BotExternalPlan::Member member;
                member.Guid = player->GetGUID();
                member.Name = player->GetName();
                member.Party = groupGuid;
                member.Alive = player->IsAlive();
                member.Tank = sBotLfgMgr->IsPartyTank(player);
                if (member.Alive)
                {
                    // A cast the member still has the time to walk out of is not its hit.
                    BotTimeline::ListPtr list;
                    BotTimeline::View const view = TimelineViewOf(player, nullptr, &list);
                    member.DeadlyAny = view.Present && view.DeadlyStaying;
                    member.Deadly = member.DeadlyAny && (view.StayingByAbility || !member.Tank);
                    member.HealthPct = player->GetHealthPct();
                    member.ProjectedPct = member.Deadly ? view.StayingLowestPct : ProjectedHealthPct(projector ? projector : player, player);
                    std::vector<uint32> walls;
                    if (member.Tank)
                        if (BotRotationDsl::Program const* const program = ProgramOf(player))
                            walls = WallSpellsOf(*program);
                    Cover const cover = CoverOf(player, member.Tank, externalSpells, walls, now);
                    member.CoverEndMs = cover.EndMs;
                    member.CoverSpell = cover.Spell;
                    member.CoverCaster = cover.Caster;
                    if (member.Deadly && list)
                    {
                        member.CrossMs = list->BuiltMs + view.StayingCrossMs;
                        if (view.StayingDriver >= 0)
                            member.DriverSpell = list->Entries[uint32(view.StayingDriver)].SpellId;
                        if (cover.EndMs)
                        {
                            BotTimeline::View const under = ViewUnderCover(player, cover.Spell, cover.EndMs);
                            member.ThroughCover = under.DeadlyStaying && (under.StayingByAbility || !member.Tank);
                        }
                        member.Drained = AuraLossOf(player).LowestPct <= 0.0f;
                        WeighAnswers(player, view, now, snapshot.Agents, member);
                    }
                    if (member.Tank)
                        for (uint32 spell : walls)
                        {
                            SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
                            if (info && player->HasSpell(spell) && player->GetSpellHistory()->IsReady(info) && !player->HasAura(spell))
                                member.WallReady = true;
                        }
                    member.AskedMs = board.AskedMs(member.Guid, now, config.AskHoldMs, &member.AskedBy);
                    // A member an external row asked for that nothing is projected to kill waits for that window as well.
                    member.FirstHit = firstLandMs && !member.Tank && (member.CrossMs ? !BotExternalPlan::After(firstLandMs, member.CrossMs + BOT_EXTERNAL_FIRST_SLACK_MS)
                        : BotExternalPlan::After(firstLandMs, now));
                    for (BotExternalPlan::RaidUse const& use : raidUses)
                        if (use.Target == member.Guid && !BotExternalPlan::After(use.FireMs, now) && BotExternalPlan::After(use.LandMs, now))
                        {
                            member.PlannedBot = use.Bot;
                            member.PlannedSpell = use.Spell;
                            break;
                        }
                    // The plan of a tank's gather puts an external on it for the seconds in which the most strikes it.
                    if (member.Tank && !member.PlannedSpell)
                        if (auto const [helper, spell] = BotDefensiveOrders::ExternalFor(controller, player); spell)
                        {
                            member.PlannedBot = helper;
                            member.PlannedSpell = spell;
                            member.PlannedBeside = true;
                        }
                    // The tank of a pack that its own answers did not lift falls now.
                    if (member.Tank && BotPullApproachOrders::ReliefDue(player, BotTankRelief::EXTERNAL_AFTER_MS))
                    {
                        member.Relief = !member.Deadly;
                        member.Deadly = true;
                        if (!member.CrossMs || BotExternalPlan::After(member.CrossMs, now + config.LateMs))
                            member.CrossMs = now + config.LateMs;
                    }
                    // One that loses the last of its health is in need whatever strikes it, and its fall is as near as its health lasts.
                    if (BotRotationDetail::FallsNow(player))
                    {
                        uint32 const deadMs = now + BotBlowHeal::RunsOutMs(member.HealthPct,
                            BotDefensiveOrders::LostPctOf(player) * 1000.0f / float(BotDefensiveValue::LOST_MS), 0.0f);
                        member.Deadly = true;
                        member.Relief = false;
                        if (!member.CrossMs || BotExternalPlan::After(member.CrossMs, deadMs))
                            member.CrossMs = deadMs;
                    }
                    // A boss hit planned on this member (the cooldown lane's upcoming tank hits) lands soon: it is asked for
                    // ahead, so the external stands when the hit lands.
                    if (!member.AskedMs)
                        if (auto const hits = controller.CooldownBoard().TankHits.find(groupGuid); hits != controller.CooldownBoard().TankHits.end())
                            for (BotCooldownBoard::TankHit const& hit : hits->second)
                                if (hit.AskExternal && hit.Member == member.Guid && !BotExternalPlan::After(hit.LandMs, now + 2000) && !BotExternalPlan::After(now, hit.LandMs + 500))
                                    member.AskedMs = now;
                }
                snapshot.Members.push_back(std::move(member));
            }
        }
    }

    board.Sweep(snapshot, config);
    std::vector<BotExternalPlan::Need> needs = BotExternalPlan::FindNeeds(snapshot, board, config);
    // The healer the pull plan assigned to the external window open now is asked first.
    for (BotExternalPlan::Need& need : needs)
        need.Planned = BotPullPlanOrders::PlannedBot(controller, need.Party, BotPullPlan::EntryKind::External, 0, 0, getMSTime());
    std::vector<BotExternalPlan::Order> orders = BotExternalPlan::PlanExternals(snapshot, board, config, needs);
    // One row per need and reason it was left for: the hit is answered by something else, or its caster would die of the answer.
    for (BotExternalPlan::Need& need : needs)
    {
        if (need.Why == BotExternalPlan::Wait::None || need.Why == need.Told)
            continue;
        need.Told = need.Why;
        BotExternalPlan::Member const* const member = snapshot.FindMember(need.Target);
        BotEvent event("Group", "controller", "external_wait");
        if (Player const* const player = ObjectAccessor::GetPlayer(map, need.Target))
            event.Bot(player);
        event.By("framework").Str("target", member ? member->Name : "").UInt("party", need.Party.GetCounter())
            .Str("why", BotExternalPlan::WaitName(need.Why)).Str("need", BotOrder::NeedName(need.Kind))
            .UInt("driver_spell", member ? member->DriverSpell : 0).Real("projected_pct", member ? member->ProjectedPct : 0.0f)
            .Int("cross_in_ms", member && member->CrossMs ? BotExternalPlan::Diff(member->CrossMs, now) : -1).Emit();
    }
    board.Commit(snapshot, std::move(orders), std::move(needs));
    BotOrder::EmitChanges(controller.OrderBoard(), map);
}

void BotRotationMgr::RunExternalOrders(Player* bot)
{
    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    BotExternalPlan::Config const config;
    uint32 const now = GameTime::GetGameTimeMS();
    struct Mine { uint64 Id; BotExternalPlan::OrderState State; uint32 Spell; ObjectGuid Target; uint32 StateMs; };
    std::vector<Mine> mine;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
        {
            if (ai)
                ai->SetExternalOrder(0);
            return;
        }
        for (BotExternalPlan::Order const& order : controller->ExternalLane().Orders())
            if (order.Bot == bot->GetGUID() && order.Why != BotExternalPlan::Reason::Own && BotExternalPlan::IsUnfired(order.State))
                mine.push_back({ order.Id, order.State, order.Spell, order.Target, order.StateMs });
    }

    std::vector<std::pair<uint64, BotExternalPlan::Reason>> answers;
    for (Mine const& order : mine)
    {
        Unit* const target = ObjectAccessor::GetUnit(*bot, order.Target);
        BotExternalPlan::Reason refusal = ExternalOrderRefusal(bot, order.Spell, target);
        if (refusal == BotExternalPlan::Reason::None && order.State == BotExternalPlan::OrderState::Accepted
            && BotExternalPlan::Diff(now, order.StateMs) > int64(config.FireTimeoutMs))
            refusal = BotExternalPlan::Reason::Busy;
        if (order.State == BotExternalPlan::OrderState::Issued || refusal != BotExternalPlan::Reason::None)
            answers.emplace_back(order.Id, refusal);
    }

    uint32 holdSpell = 0;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
            return;
        BotOrder::Board& orders = controller->OrderBoard();
        for (auto const& [id, refusal] : answers)
            orders.Ack(id, refusal, now);
        BotOrder::EmitChanges(orders, bot->GetMap());
        for (BotExternalPlan::Order const& order : controller->ExternalLane().Orders())
            if (order.Bot == bot->GetGUID() && order.Why != BotExternalPlan::Reason::Own
                && (order.State == BotExternalPlan::OrderState::Accepted || order.State == BotExternalPlan::OrderState::Fired))
                holdSpell = order.Spell;
    }
    if (ai)
        ai->SetExternalOrder(holdSpell);
    PressExternalOrder(bot);
}

std::optional<bool> BotRotationMgr::ExternalOrderGate(Player* bot, Unit* target, uint32 spell)
{
    if (!bot || !target || !target->IsPlayer())
        return std::nullopt;
    Group const* const group = bot->GetGroup();
    if (!group)
        return std::nullopt;
    ObjectGuid const party = group->GetGUID();
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return std::nullopt;
    BotExternalPlan::Lane board = controller->ExternalLane();
    if (!board.Planned(party))
        return std::nullopt;
    BotExternalPlan::Config const config;
    uint32 const now = GameTime::GetGameTimeMS();

    // An external or the tank's own wall standing on the member covers it, whoever cast it.
    std::vector<uint32> externals;
    if (BotRotationDsl::Program const* const program = ProgramOf(bot))
        for (ExternalRow const& row : ExternalRowsOf(*program))
            externals.push_back(row.Spell);
    Player* const member = target->ToPlayer();
    bool const tank = sBotLfgMgr->IsPartyTank(member);
    std::vector<uint32> walls;
    if (tank)
        if (BotRotationDsl::Program const* const program = ProgramOf(member))
            walls = WallSpellsOf(*program);
    if (Cover const cover = CoverOf(member, tank, externals, walls, now); cover.EndMs)
        if (BotTimeline::View const under = ViewUnderCover(member, cover.Spell, cover.EndMs); !under.DeadlyStaying || (tank && !under.StayingByAbility))
            return true;

    board.Ask(party, target->GetGUID(), bot->GetGUID(), now);
    if (BotExternalPlan::Order const* const open = board.OpenOrderOn(target->GetGUID(), now, config.OutcomeMs))
        return !(open->Bot == bot->GetGUID() && open->Why != BotExternalPlan::Reason::Own && BotExternalPlan::IsUnfired(open->State));
    // The row's own cast weighs what a redirect hands the bot as the planner does.
    if (SpellInfo const* const info = spell ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr; info && info->HasAura(SPELL_AURA_SPLIT_DAMAGE_PCT))
    {
        BotTimeline::View const view = TimelineViewOf(member);
        BotTimeline::View after;
        if (view.Present && ProtectionEffect(bot, member, info, 0, after) && RedirectFells(bot, member, info, after.StayingLowestPct - view.StayingLowestPct))
            return true;
    }
    if (BotExternalPlan::Need const* const need = board.NeedOf(target->GetGUID()))
    {
        // The planner leaves the need to something else for now.
        if (need->Why != BotExternalPlan::Wait::None)
            return true;
        // The planner found no healer for it: the row's own cast answers it.
        if (need->NoCandidate)
            return false;
    }
    // The planner orders the need on its next tick; a need it has not ordered after the grace falls back to the row.
    uint32 const first = board.FirstAskMs(target->GetGUID());
    return !(first && BotExternalPlan::Diff(now, first) >= int64(config.AskGraceMs));
}

std::pair<uint32, Unit*> BotRotationMgr::AssignedExternal(Player* bot) const
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return { 0, nullptr };
    BotExternalPlan::Order const* const order = controller->ExternalLane().AcceptedOrderOf(bot->GetGUID());
    if (!order)
        return { 0, nullptr };
    Unit* const target = ObjectAccessor::GetUnit(*bot, order->Target);
    if (!target || !target->IsAlive())
        return { 0, nullptr };
    return { order->Spell, target };
}

uint64 BotRotationMgr::FireExternalOrder(Player* bot, Unit* target, SpellInfo const* info)
{
    Group const* const group = bot->GetGroup();
    if (!group || !info || !target)
        return 0;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return 0;
    uint64 const id = controller->ExternalLane().Fire(bot->GetGUID(), bot->GetName(), group->GetGUID(), target->GetGUID(),
        target->GetName(), info->Id, GameTime::GetGameTimeMS());
    BotExternalPlan::Order const* const order = controller->ExternalLane().Find(id);
    BotEncounterReport::NoteHealCooldownOrder(bot->GetMap(), bot, info->Id, id, order && order->Why != BotExternalPlan::Reason::Own);
    BotOrder::EmitChanges(controller->OrderBoard(), bot->GetMap());
    return id;
}

void BotRotationMgr::NoteExternalOutcome(Player* bot, uint32 spellId, Unit const* target)
{
    if (!bot || !target)
        return;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return;
    controller->ExternalLane().Outcome(bot->GetGUID(), spellId, target->GetGUID(), GameTime::GetGameTimeMS());
    BotOrder::EmitChanges(controller->OrderBoard(), bot->GetMap());
}

bool BotRotationMgr::ExternalAfterOwn(Player* bot) const
{
    if (!bot)
        return false;
    Group const* const group = bot->GetGroup();
    if (!group)
        return false;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    return controller && controller->ExternalLane().Planned(group->GetGUID());
}

void BotRotationMgr::ExternalsOf(Player* member, std::vector<std::tuple<uint32, uint32, uint32>>& out) const
{
    BotRotationDsl::Program const* const program = ProgramOf(member);
    if (!program)
        return;
    for (ExternalRow const& row : ExternalRowsOf(*program))
    {
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(row.Spell, DIFFICULTY_NONE);
        if (!info || !member->HasSpell(row.Spell))
            continue;
        uint32 readyIn = 0;
        readyIn = BotRotationDetail::ReadyInMs(member, info);
        out.emplace_back(row.Spell, RecoveryMsOf(info, member), readyIn);
    }
}
