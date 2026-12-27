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
// BotRotationMgr: the consumers of the party timeline (view, deadly count, external and defensive casts, kick assignment verdicts).

#include "BotRotationMgr.h"
#include "BotPerf.h"
#include "BotAI.h"
#include "BotCombatMetrics.h"
#include "BotDungeonMgr.h"
#include "BotEncounter.h"
#include "BotPullPlanOrders.h"
#include "BotGatherCapacity.h"
#include "BotCooldownPlanner.h"
#include "BotInstanceController.h"
#include "BotOrderEmit.h"
#include "BotTacticPlanner.h"
#include "SpellAuras.h"
#include "BotHazardMgr.h"
#include "BotHealPredict.h"
#include "BotConsumables.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotQuestMgr.h"
#include "BotVendorMgr.h"
#include "BotAggroMap.h"
#include "CellImpl.h"
#include "Config.h"
#include "DB2Stores.h"
#include "DisableMgr.h"
#include "Group.h"
#include "GroupMgr.h"
#include "InstanceScript.h"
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

#include "BotDefensiveAura.h"
#include "BotRotationMgrInternal.h"

using namespace BotRotationDetail;


// ---- The consumers of the survival projection. ----

namespace
{
    /// What \a info does for \a target when cast by \a healer, read from its effects and those of the aura it triggers (Spell
    /// Reflection): damage taken reduced for the effect's schools (SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN), a chance to resist
    /// spells (SPELL_AURA_MOD_ATTACKER_SPELL_HIT_CHANCE), area damage avoided, melee swings dodged or parried, damage
    /// redirected (SPELL_AURA_SPLIT_DAMAGE_PCT), an absorb (SPELL_AURA_SCHOOL_ABSORB, through the heal reader's shield
    /// amount) and a death turned into a share of the maximum health (a healing-modifier aura beside a dummy effect that
    /// names the share). True when it protects.
    bool ProtectionOf(Player* healer, Unit* target, SpellInfo const* info, BotTimeline::ExternalClaim& claim)
    {
        bool healingMod = false;
        float dummyPct = 0.0f;
        auto const reduction = [&](SpellInfo const* of, SpellEffectInfo const& effect)
        {
            if (!effect.IsAura())
                return;
            float const value = float(effect.CalcValue(healer, nullptr, target)) / 100.0f;
            uint32 const schools = uint32(effect.MiscValue) & SPELL_SCHOOL_MASK_ALL;
            switch (effect.ApplyAuraName)
            {
                case SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN:
                    if (value >= 0.0f)
                        break;
                    claim.Auras.push_back(of->Id);
                    if ((schools & SPELL_SCHOOL_MASK_ALL) == SPELL_SCHOOL_MASK_ALL)
                        claim.ReducePct += -value;
                    else if (schools == SPELL_SCHOOL_MASK_NORMAL)
                        claim.ReducePhysicalPct += -value;
                    else if ((schools & SPELL_SCHOOL_MASK_MAGIC) == SPELL_SCHOOL_MASK_MAGIC)
                        claim.ReduceMagicPct += -value;
                    break;
                case SPELL_AURA_SCHOOL_IMMUNITY:
                    claim.Immunity = true;
                    if (schools == SPELL_SCHOOL_MASK_ALL)
                        claim.ReducePct = 1.0f;
                    else if (schools == SPELL_SCHOOL_MASK_NORMAL)
                        claim.ReducePhysicalPct = 1.0f;
                    else if ((schools & SPELL_SCHOOL_MASK_MAGIC) == SPELL_SCHOOL_MASK_MAGIC)
                        claim.ReduceMagicPct = 1.0f;
                    break;
                case SPELL_AURA_MOD_ATTACKER_SPELL_HIT_CHANCE:
                    if (value < 0.0f && (schools & SPELL_SCHOOL_MASK_MAGIC) == SPELL_SCHOOL_MASK_MAGIC)
                        claim.ResistMagicPct += -value;
                    break;
                case SPELL_AURA_MOD_AOE_DAMAGE_AVOIDANCE:
                case SPELL_AURA_MOD_CREATURE_AOE_DAMAGE_AVOIDANCE:
                    if (value < 0.0f)
                    {
                        claim.ReduceAreaPct += -value;
                        claim.Auras.push_back(of->Id);
                    }
                    break;
                case SPELL_AURA_MOD_DODGE_PERCENT:
                case SPELL_AURA_MOD_PARRY_PERCENT:
                    if (value > 0.0f)
                        claim.AvoidMeleePct += value;
                    break;
                default:
                    break;
            }
        };
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            reduction(info, effect);
            if (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) && effect.TriggerSpell)
                if (SpellInfo const* const triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE); triggered && triggered->IsPositive())
                    for (SpellEffectInfo const& hit : triggered->GetEffects())
                        reduction(triggered, hit);
            if (effect.IsAura() && effect.ApplyAuraName == SPELL_AURA_SPLIT_DAMAGE_PCT)
                claim.SplitPct += float(effect.CalcValue(healer, nullptr, target)) / 100.0f;
            else if (effect.IsAura() && effect.ApplyAuraName == SPELL_AURA_MOD_HEALING_PCT)
                healingMod = true;
            else if (effect.IsEffect(SPELL_EFFECT_HEAL_MAX_HEALTH))
                claim.FullHeal = true;
            else if (effect.IsEffect(SPELL_EFFECT_DUMMY))
                dummyPct = float(effect.CalcValue(healer, nullptr, target));
        }
        if (uint32 const auraSpell = BotDefensiveAura::Of(info->Id); auraSpell != info->Id)
            if (SpellInfo const* const applied = sSpellMgr->GetSpellInfo(auraSpell, DIFFICULTY_NONE))
                for (SpellEffectInfo const& effect : applied->GetEffects())
                    reduction(applied, effect);
        if (healingMod && dummyPct > 0.0f && dummyPct <= 100.0f)
            claim.RescuePct = dummyPct / 100.0f;
        if (Player* const targetPlayer = target->ToPlayer())
            if (SpellHealsOrShields(info))
            {
                std::vector<HealHit> hits;
                CollectHealEffects(healer, info, target, { targetPlayer }, 0, 0, false, 60000, 1.0f, 0, hits);
                for (HealHit const& hit : hits)
                    if (hit.Shield && hit.Member == targetPlayer)
                        claim.Absorb += hit.Amount;
            }
        for (float* const share : { &claim.ReducePct, &claim.ReducePhysicalPct, &claim.ReduceMagicPct, &claim.ResistMagicPct, &claim.ReduceAreaPct, &claim.AvoidMeleePct, &claim.SplitPct })
            *share = std::min(*share, 1.0f);
        return claim.ReducePct > 0.0f || claim.ReducePhysicalPct > 0.0f || claim.ReduceMagicPct > 0.0f || claim.ResistMagicPct > 0.0f || claim.ReduceAreaPct > 0.0f
            || claim.AvoidMeleePct > 0.0f || claim.SplitPct > 0.0f || claim.Absorb > 0.0f || claim.RescuePct > 0.0f || claim.FullHeal;
    }

    /// Ms from the list's build until \a claim has answered \a entry on \a member: its last periodic tick, else its landing. An
    /// absorb is spent by the first hits, so it answers up to the landing only.
    uint32 AnsweredMs(BotTimeline::Entry const& entry, ObjectGuid member, BotTimeline::ExternalClaim const& claim)
    {
        uint32 last = 0;
        for (BotTimeline::Target const& target : entry.Targets)
            if (target.Member == member)
                last = std::max({ last, target.ImpactMs, target.Hits >= 1.5f && claim.Absorb <= 0.0f ? target.TickStartMs + target.DurationMs : 0u });
        return last;
    }

    std::string DriverTextOf(BotTimeline::Entry const& entry)
    {
        return Trinity::StringFormat("{} '{}' spell {} '{}' ({})", entry.SpellId ? "cast" : "melee", entry.CasterName, entry.SpellId,
            entry.SpellName, entry.Source);
    }

    std::pair<ObjectGuid, uint64> PartyKeyOf(Unit* member)
    {
        Player* const player = member->ToPlayer();
        Group const* const group = player ? player->GetGroup() : nullptr;
        return { group ? group->GetGUID() : member->GetGUID(), (uint64(member->GetMap()->GetInstanceId()) << 32) | member->GetMap()->GetId() };
    }
}

BotTimeline::View BotRotationMgr::TimelineViewOf(Unit* member, BotTimeline::ExternalClaim const* extra, BotTimeline::ListPtr* listOut, BotTimeline::View* afterOut) const
{
    BotTimeline::View view;
    if (!sBotTimeline->IsEnabled() || !member || !member->IsPlayer() || !member->IsAlive() || !member->GetMap())
        return view;
    BotTimeline::ListPtr const list = listOut && *listOut ? *listOut : AcquireTimeline(member);
    if (listOut)
        *listOut = list;
    if (!list)
        return view;
    uint32 index = 0;
    for (; index < list->Members.size(); ++index)
        if (list->Members[index].Guid == member->GetGUID())
            break;
    if (index >= list->Members.size())
        return view;
    uint32 const now = GameTime::GetGameTimeMS();
    uint32 const age = now - list->BuiltMs;
    auto const [partyKey, mapKey] = PartyKeyOf(member);
    std::vector<BotTimeline::ExternalClaim> claims = sBotTimeline->ClaimsFor(partyKey, mapKey, member->GetGUID(), now);
    // With \a afterOut the view is walked twice on the same kick decisions: as it stands, and with \a extra's effect.
    std::vector<BotTimeline::ExternalClaim> claimsWithExtra = claims;
    if (extra)
        claimsWithExtra.push_back(*extra);
    if (extra && !afterOut)
        claims = claimsWithExtra;

    // A cast bar entry is covered when its caster holds an open kick assignment (not yet kicked) whose kicker is ready
    // and reaches the caster (in range, or a step-in that arrives with the cast's last 350 ms).
    auto const kicked = [&](uint32 entryIndex) -> bool
    {
        BotTimeline::Entry const& entry = list->Entries[entryIndex];
        if (!sBotTimeline->KickAssign() || !entry.SpellId || !entry.Interruptible)
            return false;
        {
            // An instance with a controller: the cast is covered while an order on it is open and its kicker is alive.
            BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(member);
            if (kickBoard.Controlled())
            {
                for (BotKickPlan::Order const& order : kickBoard.Controller()->KickLane().Orders())
                    if (order.Target == entry.Caster && order.Spell == entry.SpellId && BotKickPlan::IsOpen(order.State))
                        if (Player const* const holder = ObjectAccessor::GetPlayer(*member, order.Bot); holder && holder->IsAlive())
                            return true;
                return false;
            }
        }
        if (!IsCastBarSource(entry))
        {
            // A predicted cast whose bar opens within the assignment's reaction time (500 ms) is covered when a party kicker
            // is ready and reaches the caster: the assignment is made the moment the bar exists.
            if (entry.DueMs > age + 500)
                return false;
            Unit* const caster = ObjectAccessor::GetUnit(*member, entry.Caster);
            Group const* const group = member->ToPlayer()->GetGroup();
            if (!caster || !caster->IsAlive() || !group)
                return false;
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const kicker = reference.GetSource())
                    if (kicker->IsAlive() && kicker->GetMap() == member->GetMap() && sBotMgr->IsBotLoggedIn(kicker->GetGUID()))
                        if (SpellInfo const* const kick = ReadyKickSpell(kicker))
                        {
                            std::string why;
                            if (EvaluateKicker(kicker, kick, caster, int64(entry.LandMs), why) != KICK_NONE)
                                return true;
                        }
            return false;
        }
        ObjectGuid holderGuid;
        {
            BotBoardRef<BotKickBoard> const kickBoard = KickBoardOf(member);
            auto const itr = kickBoard->InterruptClaims.find(entry.Caster);
            if (itr == kickBoard->InterruptClaims.end() || !itr->second.Assigned || itr->second.KickIssuedMs != 0 || itr->second.SpellId != entry.SpellId)
                return false;
            holderGuid = itr->second.Holder;
        }
        Player* const holder = ObjectAccessor::FindPlayer(holderGuid);
        Unit* const caster = ObjectAccessor::GetUnit(*member, entry.Caster);
        if (!holder || !caster || !caster->IsAlive())
            return false;
        SpellInfo const* const kick = ReadyKickSpell(holder);
        std::string why;
        int64 const remaining = int64(entry.LandMs) - int64(age);
        return kick && EvaluateKicker(holder, kick, caster, remaining, why) != KICK_NONE;
    };
    std::map<uint32, bool> memo;
    auto const memoKicked = [&](uint32 entryIndex) -> bool
    {
        auto const found = memo.find(entryIndex);
        if (found != memo.end())
            return found->second;
        return memo[entryIndex] = kicked(entryIndex);
    };
    BotPerf::CountCall(BotPerf::Id::TimelineWalk, afterOut != nullptr);
    BotTimeline::View const result = sBotTimeline->Evaluate(*list, index, now, memoKicked, claims);
    if (afterOut)
        *afterOut = sBotTimeline->Evaluate(*list, index, now, memoKicked, claimsWithExtra);
    return result;
}

bool BotRotationMgr::ProtectionEffect(Player* caster, Player* target, SpellInfo const* info, uint32 endMs, BotTimeline::View& after) const
{
    BotTimeline::ExternalClaim claim;
    if (!ProtectionOf(caster, target, info, claim))
        return false;
    SpellInfo const* const applied = sSpellMgr->GetSpellInfo(BotDefensiveAura::Of(info->Id), DIFFICULTY_NONE);
    int32 const duration = (applied ? applied : info)->GetMaxDuration();
    claim.EffectEndMs = endMs ? endMs : GameTime::GetGameTimeMS() + uint32(duration > 0 ? duration : 10000);
    BotPerf::CountCall(BotPerf::Id::ProtectionWeighed, false);
    // Only the projection with the protection is asked for: the one without it is not walked.
    after = TimelineViewOf(target, &claim);
    return after.Present;
}

BotTimeline::View BotRotationMgr::ViewUnderCover(Player* member, uint32 coverSpell, uint32 coverEndMs) const
{
    BotTimeline::View const view = TimelineViewOf(member);
    SpellInfo const* const info = coverSpell ? sSpellMgr->GetSpellInfo(coverSpell, DIFFICULTY_NONE) : nullptr;
    if (!info || !view.DeadlyStaying)
        return view;
    auto const [partyKey, mapKey] = PartyKeyOf(member);
    for (BotTimeline::ExternalClaim const& claim : sBotTimeline->ClaimsFor(partyKey, mapKey, member->GetGUID(), GameTime::GetGameTimeMS()))
        if (claim.ExternalSpell == coverSpell)
            return view;
    // An absorb that stands is on the path already.
    BotTimeline::View after;
    return !info->HasAura(SPELL_AURA_SCHOOL_ABSORB) && ProtectionEffect(member, member, info, coverEndMs, after) ? after : view;
}

uint32 BotRotationMgr::TimelineDeadlyCount(Unit* anchor) const
{
    if (!sBotTimeline->IsEnabled() || !anchor || !anchor->IsPlayer() || !anchor->GetMap())
        return 0;
    Group const* const group = anchor->ToPlayer()->GetGroup();
    uint32 count = 0;
    if (!group)
        return TimelineViewOf(anchor).DeadlyStaying ? 1 : 0;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const partyMember = reference.GetSource())
            if (partyMember->GetMap() == anchor->GetMap() && partyMember->IsAlive() && TimelineViewOf(partyMember).DeadlyStaying)
                ++count;
    return count;
}

bool BotRotationMgr::HasOtherPartyHealer(Player* bot) const
{
    if (Group const* const group = bot->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const partyMember = reference.GetSource())
                if (partyMember != bot && partyMember->IsAlive() && partyMember->GetMap() == bot->GetMap() && IsPartyHealer(partyMember)
                    && sBotMgr->IsBotLoggedIn(partyMember->GetGUID()))
                    return true;
    return false;
}

namespace
{
    // The pace a party covers the route at, for the forced pull's arrival (the cooldown reserve's pace).
    constexpr float FORCED_HOLD_YD_PER_S = 6.0f;
    constexpr float FORCED_HOLD_RELEASE_PCT = 50.0f;
}

bool BotRotationMgr::GroupCooldownBlocked(Player* bot, uint32 spell) const
{
    if (!sBotTimeline->GroupCooldown() || !bot->GetMap())
        return true;
    // Out of a boss fight, while the gather gate's forecast names a forced pack ahead that the party reaches within the
    // spell's cooldown, the instance controller keeps the group cooldown for that pull (the forced pull itself spends it). Its own
    // order for a window that comes before is carried out.
    if (spell && bot->GetMap()->IsDungeon())
        if (Group const* const group = bot->GetGroup())
            if (InstanceScript const* const instance = bot->GetInstanceScript(); !instance || !instance->IsEncounterInProgress())
                if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE))
                    if (BotControllerRef const controller = BotControllerRef::OfObject(bot);
                        controller && !BotGatherCapacity::ForcedFight(*controller, group->GetGUID()))
                        if (BotGatherCapacity::Ahead const* const ahead = BotGatherCapacity::ForcedAhead(*controller, group->GetGUID());
                            ahead && !ahead->Pulls.empty())
                        {
                            uint32 const recoveryMs = std::max(info->RecoveryTime, info->CategoryRecoveryTime);
                            float const aheadYd = bot->GetExactDist2d(ahead->X, ahead->Y);
                            uint32 const etaMs = uint32(aheadYd / FORCED_HOLD_YD_PER_S * 1000.0f);
                            // A member under FORCED_HOLD_RELEASE_PCT health now lets it go: the pull being fought needs it.
                            bool hurt = false;
                            for (GroupReference const& reference : group->GetMembers())
                                if (Player const* const member = reference.GetSource(); member && member->IsAlive()
                                    && member->GetMap() == bot->GetMap() && member->GetHealthPct() < FORCED_HOLD_RELEASE_PCT)
                                    hurt = true;
                            if (BotCooldownPlan::KeptForForced(etaMs, recoveryMs, hurt, AssignedGroupCooldown(bot) == spell))
                            {
                                if (sBotTimeline->Throttle(Trinity::StringFormat("fgc:{}:{}", bot->GetGUID().GetCounter(), spell), GameTime::GetGameTimeMS(), 30000))
                                    BotEvent("Combat", "cooldown", "reserve").Bot(bot).UInt("spell", spell).Str("why", "forced_group_cd")
                                        .UInt("cooldown_ms", recoveryMs).UInt("forced_pull", ahead->Pulls.front()).Real("forced_yd", aheadYd)
                                        .UInt("eta_ms", etaMs).Emit();
                                return true;
                            }
                        }
    // On a map with a controller the group cooldown board answers (its planner ranks the healers first).
    if (std::optional<bool> const planned = CooldownOrderGate(bot, spell))
        return *planned;
    uint32 const now = GameTime::GetGameTimeMS();
    auto const [partyKey, mapKey] = PartyKeyOf(bot);
    if (sBotTimeline->GroupClaimed(partyKey, mapKey, now))
        return true;
    // Healers first: a party healer that is alive has the first 1.5 s of a window to answer with its own cooldown.
    uint32 const since = sBotTimeline->NoteGroupDeadly(partyKey, mapKey, TimelineDeadlyCount(bot) >= sBotTimeline->GroupCooldownMembers(), now);
    if (since && !IsPartyHealer(bot) && now - since < 1500)
        if (Group const* const group = bot->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const partyMember = reference.GetSource())
                    if (partyMember != bot && partyMember->IsAlive() && partyMember->GetMap() == bot->GetMap() && IsPartyHealer(partyMember)
                        && sBotMgr->IsBotLoggedIn(partyMember->GetGUID()))
                        return true;
    return false;
}

void BotRotationMgr::OnTimelineExternalCast(Player* healer, Unit* target, SpellInfo const* info, bool reservationRow)
{
    if (!sBotTimeline->ExternalReserve() || !target || !target->IsPlayer() || !target->GetMap() || !info)
        return;
    BotTimeline::ExternalClaim claim;
    if (!ProtectionOf(healer, target, info, claim))
        return;
    if (!reservationRow && claim.ReducePct <= 0.0f && claim.SplitPct <= 0.0f)
        return;
    BotTimeline::ListPtr list;
    BotTimeline::View after;
    BotTimeline::View before;
    {
        // The claim's effect needs the driver first: walk once as it stands, then again with the effect below.
        before = TimelineViewOf(target, nullptr, &list);
    }
    // The hit the member stays in is the one answered; with none (a row on a health floor) the one it could still leave.
    int32 const driverIndex = before.StayingDriver >= 0 ? before.StayingDriver : before.Driver;
    if (!list || !before.Present || driverIndex < 0 || claim.FullHeal)
        return;
    BotTimeline::Entry const& driver = list->Entries[uint32(driverIndex)];
    uint32 const now = GameTime::GetGameTimeMS();
    auto const [partyKey, mapKey] = PartyKeyOf(target);
    claim.Party = partyKey;
    claim.MapKey = mapKey;
    claim.Caster = driver.Caster;
    claim.CasterEntry = driver.CasterEntry;
    claim.Spell = driver.SpellId;
    claim.DriverText = DriverTextOf(driver);
    claim.Target = target->GetGUID();
    claim.TargetName = target->GetName();
    claim.Healer = healer->GetGUID();
    claim.HealerName = healer->GetName();
    claim.ExternalSpell = info->Id;
    claim.ExternalName = (*info->SpellName)[LOCALE_enUS];
    claim.TakenMs = now;
    uint32 const impact = std::max(AnsweredMs(driver, target->GetGUID(), claim), driver.SpellId ? 0u : driver.DueMs);
    uint32 const age = now - list->BuiltMs;
    claim.ReleaseMs = list->BuiltMs + std::max(impact, age) + 700;
    int32 const duration = info->GetDuration();
    claim.EffectEndMs = now + uint32(duration > 0 ? duration : 10000);
    BotTimeline::View const base = TimelineViewOf(target, &claim, &list, &after);
    std::string const driverText = claim.DriverText;
    float const hitPct = base.DriverAlonePct;
    if (!sBotTimeline->TakeExternal(claim))
        return;
    BotEvent("Combat", "timeline", "external").Bot(healer).Str("target", target->GetName()).UInt("target_guid", target->GetGUID().GetCounter())
        .UInt("spell", info->Id).Str("spell_name", (*info->SpellName)[LOCALE_enUS]).Str("driver", driverText)
        .UInt("driver_spell", driver.SpellId).UInt("driver_caster_guid", driver.Caster.GetCounter()).Bool("by_ability", base.StayingDriver >= 0 ? base.StayingByAbility : base.ByAbility)
        .Bool("staying", base.DeadlyStaying).Int("cross_in_ms", base.DeadlyStaying ? int32(base.StayingCrossMs) - int32(now - list->BuiltMs) : -1)
        .Real("driver_pct", hitPct).Real("before_lowest_pct", base.ClaimedLowestPct).Real("after_lowest_pct", after.Present ? after.ClaimedLowestPct : base.ClaimedLowestPct)
        .Bool("before_deadly", base.DeadlyClaimed).Bool("after_deadly", after.Present ? after.DeadlyClaimed : base.DeadlyClaimed)
        .Real("reduce_pct", claim.ReducePct * 100.0f).Real("split_pct", claim.SplitPct * 100.0f).Real("absorb", claim.Absorb)
        .Real("rescue_pct", claim.RescuePct * 100.0f).Bool("reservation_row", reservationRow).Bool("self", target == healer)
        .Real("hp_pct", target->GetHealthPct()).Emit();
    sBotTimeline->AddWatch("external", { { target->GetGUID(), target->GetName() } }, healer->GetName(), info->Id, now, driverText);
}

void BotRotationMgr::OnTimelineDefensiveCast(Player* bot, SpellInfo const* info)
{
    if (!sBotTimeline->PredictedDefensive() || !info)
        return;
    // The defensive fires the bot's defensive order on the controller's board (or is recorded as its own).
    FireDefensiveOrder(bot, info);
    BotTimeline::ListPtr const list = AcquireTimeline(bot);
    BotTimeline::View const view = TimelineViewOf(bot);
    if (!list || !view.Present)
        return;
    int32 const driverIndex = view.StayingDriver >= 0 ? view.StayingDriver : view.Driver;
    std::string drivers = driverIndex >= 0 ? DriverTextOf(list->Entries[uint32(driverIndex)]) : std::string("-");
    uint32 const now = GameTime::GetGameTimeMS();
    BotEvent("Combat", "timeline", "defensive").Bot(bot).UInt("spell", info->Id).Str("spell_name", (*info->SpellName)[LOCALE_enUS])
        .Real("projection_pct", view.ClaimedLowestPct).Real("raw_projection_pct", view.LowestPct).Str("drivers", drivers)
        .Bool("by_ability", view.ByAbility).Bool("skipped_for_external", false).Real("hp_pct", bot->GetHealthPct()).Emit();
    sBotTimeline->AddWatch("defensive", { { bot->GetGUID(), bot->GetName() } }, bot->GetName(), info->Id, now, drivers);
    // The defensive stands as a claim on the member too: a second protection on the same predicted hit is not wanted.
    if (driverIndex >= 0)
    {
        BotTimeline::ExternalClaim claim;
        if (ProtectionOf(bot, bot, info, claim) && !claim.FullHeal)
        {
            BotTimeline::Entry const& driver = list->Entries[uint32(driverIndex)];
            auto const [partyKey, mapKey] = PartyKeyOf(bot);
            claim.Party = partyKey;
            claim.MapKey = mapKey;
            claim.Caster = driver.Caster;
            claim.CasterEntry = driver.CasterEntry;
            claim.Spell = driver.SpellId;
            claim.DriverText = drivers;
            claim.Target = bot->GetGUID();
            claim.TargetName = bot->GetName();
            claim.Healer = bot->GetGUID();
            claim.HealerName = bot->GetName();
            claim.ExternalSpell = info->Id;
            claim.ExternalName = (*info->SpellName)[LOCALE_enUS];
            claim.TakenMs = now;
            uint32 const impact = AnsweredMs(driver, bot->GetGUID(), claim);
            claim.ReleaseMs = list->BuiltMs + std::max(impact, now - list->BuiltMs) + 700;
            int32 const duration = info->GetDuration();
            claim.EffectEndMs = now + uint32(duration > 0 ? duration : 10000);
            sBotTimeline->TakeExternal(std::move(claim));
        }
    }
}

bool BotRotationMgr::DefensiveAnswers(Player* bot, uint32 spell) const
{
    SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
    BotTimeline::ExternalClaim claim;
    if (!info || !ProtectionOf(bot, bot, info, claim) || claim.Absorb > 0.0f || claim.RescuePct > 0.0f || claim.FullHeal)
        return true;
    BotTimeline::ListPtr list;
    BotTimeline::View const view = TimelineViewOf(bot, nullptr, &list);
    int32 const driverIndex = view.StayingDriver >= 0 ? view.StayingDriver : view.Driver;
    if (!list || !view.Present || driverIndex < 0)
        return true;
    return claim.ReductionOf(&list->Entries[uint32(driverIndex)]) > 0.0f;
}

void BotRotationMgr::OnTimelineGroupCooldownCast(Player* bot, SpellInfo const* info)
{
    if (!sBotTimeline->GroupCooldown() || !info || !bot->GetMap())
        return;
    uint64 const orderId = FireCooldownOrder(bot, info);
    uint32 const now = GameTime::GetGameTimeMS();
    auto const [partyKey, mapKey] = PartyKeyOf(bot);
    BotTimeline::GroupClaim claim;
    claim.Party = partyKey;
    claim.MapKey = mapKey;
    claim.Healer = bot->GetGUID();
    claim.HealerName = bot->GetName();
    claim.Spell = info->Id;
    claim.TakenMs = now;
    claim.ExpireMs = now + sBotTimeline->HorizonMs();
    std::vector<std::pair<ObjectGuid, std::string>> deadly;
    std::string names;
    if (Group const* const group = bot->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const partyMember = reference.GetSource())
                if (partyMember->GetMap() == bot->GetMap() && partyMember->IsAlive() && TimelineViewOf(partyMember).DeadlyStaying)
                {
                    deadly.emplace_back(partyMember->GetGUID(), partyMember->GetName());
                    names += (names.empty() ? "" : ",") + partyMember->GetName();
                }
    if (!sBotTimeline->TakeGroup(claim))
        return;
    BotEvent("Combat", "timeline", "group_cooldown").Bot(bot).UInt("spell", info->Id).Str("spell_name", (*info->SpellName)[LOCALE_enUS])
        .UInt("members_deadly", uint32(deadly.size())).Str("members", names).UInt("threshold", sBotTimeline->GroupCooldownMembers())
        .Bool("healer", IsPartyHealer(bot)).UInt("window_ms", sBotTimeline->HorizonMs()).UInt("order_id", orderId)
        .Real("party_incoming_6s_pct", PartyIncomingPct(bot, 6000)).UInt("pack_arrivals_3s", PackArrivals(bot, 3000)).Emit();
    if (!deadly.empty())
        sBotTimeline->AddWatch("group_cooldown", std::move(deadly), bot->GetName(), info->Id, now, names);
}

namespace
{
    std::vector<ObjectGuid> PartyTanksOf(Group const* group, Map const* map)
    {
        std::vector<ObjectGuid> tanks;
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const member = reference.GetSource())
                if (member->GetMap() == map && sBotLfgMgr->IsPartyTank(member))
                    tanks.push_back(member->GetGUID());
        return tanks;
    }
}

std::vector<BotTimeline::PartyHit> BotRotationMgr::PartyHits(Player* bot, float pct) const
{
    Group const* const group = bot->GetGroup();
    if (!group || !bot->IsInCombat())
        return {};
    BotTimeline::ListPtr const list = AcquireTimeline(bot);
    if (!list)
        return {};
    return BotTimeline::PartyHits(*list, pct, PartyTanksOf(group, bot->GetMap()), GameTime::GetGameTimeMS());
}

float BotRotationMgr::PartyMagicShare(Player* bot, uint32 withinMs) const
{
    Group const* const group = bot->GetGroup();
    BotTimeline::ListPtr const list = group && bot->IsInCombat() ? AcquireTimeline(bot) : nullptr;
    return list ? BotTimeline::MagicShare(*list, PartyTanksOf(group, bot->GetMap()), withinMs, GameTime::GetGameTimeMS()) : 1.0f;
}

int32 BotRotationMgr::PartyHitMs(Player* bot, float pct) const
{
    int32 next = -1;
    for (BotTimeline::PartyHit const& hit : PartyHits(bot, pct))
        if (next < 0 || int32(hit.InMs) < next)
            next = int32(hit.InMs);
    return next;
}

void BotRotationMgr::NoteDefensiveSkippedForExternal(Player* bot, BotTimeline::View const& view)
{
    uint32 const now = GameTime::GetGameTimeMS();
    if (!sBotTimeline->Throttle(Trinity::StringFormat("dskip:{}", bot->GetGUID().GetCounter()), now, 2000))
        return;
    BotTimeline::ListPtr const list = AcquireTimeline(bot);
    std::string drivers = list && view.Driver >= 0 ? DriverTextOf(list->Entries[uint32(view.Driver)]) : std::string("-");
    BotEvent("Combat", "timeline", "defensive").Bot(bot).UInt("spell", 0).Str("spell_name", "").Real("projection_pct", view.ClaimedLowestPct)
        .Real("raw_projection_pct", view.LowestPct).Str("drivers", drivers).Bool("by_ability", view.ByAbility)
        .Bool("skipped_for_external", true).Real("hp_pct", bot->GetHealthPct()).Emit();
}
