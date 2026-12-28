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


#include "BotRotationMgr.h"
#include "AreaTrigger.h"
#include "BotAI.h"
#include "BotAuraLoss.h"
#include "BotCooldownBoard.h"
#include "BotDispelPlanner.h"
#include "BotEncounter.h"
#include "BotHealerReach.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotOrderEmit.h"
#include "BotPullApproachOrders.h"
#include "BotRootOrders.h"
#include "BotSoakPlanner.h"
#include "GameTime.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "BotRotationMgrInternal.h"
#include "BotPlanMemo.h"
#include "BotShelterOrders.h"
#include <algorithm>
#include <optional>

using namespace BotRotationDetail;

namespace
{
    /// The reach a dispel with no range in its spell data is given.
    constexpr float BOT_DISPEL_DEFAULT_RANGE = 40.0f;

    /// How far ahead an aura's ticks are counted as a known loss.
    constexpr uint32 BOT_AURA_LOSS_MAX_MS = 20000;

    /// In how many ms \a member is out of the ground area whose creature \a caster keeps the lasting \a effect on it while it stands inside, at a run; 0: no
    /// such area holds the effect, or the member cannot walk.
    uint32 LeavesAreaMs(Player const* member, Unit* caster, AuraEffect const* effect)
    {
        if (!caster || !effect->GetBase()->IsPermanent() || member->HasUnitState(UNIT_STATE_CONTROLLED))
            return 0;
        uint32 leavesMs = 0;
        for (AreaTrigger const* const area : caster->GetAreaTriggers([](AreaTrigger const* at) { return !at->HasAreaTriggerFlag(AreaTriggerFieldFlags::Attached); }))
            if (area->GetInsideUnits().contains(member->GetGUID()))
            {
                float const outYd = area->GetMaxSearchRadius() + member->GetCombatReach() - area->GetExactDist2d(member);
                leavesMs = std::max(leavesMs, uint32(std::max(1.0f, 1000.0f * outYd / std::max(1.0f, member->GetSpeed(MOVE_RUN)))));
            }
        return leavesMs;
    }

    /// How far ahead the ticks on the party are read for who dies of them unless it is healed: a few of the healer's global cooldowns.
    constexpr uint32 BOT_DISPEL_STRUCK_MS = 8000;

    /// A bearer that still collects an aura is left without a cure while it has this much health, and until a party-wide hit is this near.
    constexpr float BOT_DISPEL_GATHER_FLOOR_PCT = 45.0f;
    constexpr uint32 BOT_DISPEL_GATHER_HIT_MS = 2500;

    /// What the tank loses to its enemies' strikes beside a hit on the whole party, % of its maximum health.
    constexpr float BOT_DISPEL_TANK_STRUCK_PCT = 15.0f;

    /// What \a application's ticks cost \a player at \a hits, its stacks counted as one aura. \a leftPct: the health the strikes among them leave it, \a cleanPct: with
    /// the aura off.
    float RiskAtHits(Player const* player, BotDispelPlan::Application const& application, std::vector<BotSoakPlan::PartyHit> const& hits, float healPctPerSec,
        float& leftPct, float& cleanPct)
    {
        constexpr uint32 PeriodMs = 1000;
        BotSoakPlan::Member member;
        member.HealthPct = player->GetHealthPct();
        member.HealPctPerSec = healPctPerSec;
        member.Hits = hits;
        uint32 const leftMs = uint32(std::max(application.RemainingMs, 1));
        member.Touches = { { application.Aura, 1, leftMs, application.LossPct * float(PeriodMs) / float(leftMs), PeriodMs, 0 } };
        std::vector<float> const lowest = BotSoakPlan::LowestAtHits(member, application.Aura, std::nullopt);
        BotSoakPlan::Member clean = member;
        clean.Touches.clear();
        std::vector<float> const without = BotSoakPlan::LowestAtHits(clean, application.Aura, std::nullopt);
        for (std::size_t i = 0; i < hits.size(); ++i)
            if (!hits[i].SpanMs)
            {
                leftPct = std::min(leftPct, lowest[i]);
                cleanPct = std::min(cleanPct, without[i]);
            }
        return BotSoakPlan::CarryRisk(member, application.Aura, BotSoakPlan::Config());
    }

    /// The dispel spells \a program casts at an assigned order: the spells of its `assigned_dispel_target` rows.
    std::vector<uint32> DispelRowsOf(BotRotationDsl::Program const& program)
    {
        std::vector<uint32> out;
        for (uint32 const index : program.TargetRules(BotRotationDsl::G_AssignedDispelTarget))
            if (uint32 const spell = program.Rules()[index].Action.SpellId; spell && std::find(out.begin(), out.end(), spell) == out.end())
                out.push_back(spell);
        return out;
    }

    BotRotationDsl::Program const* ProgramOf(Player* player)
    {
        if (!player || !sBotMgr->IsBotLoggedIn(player->GetGUID()))
            return nullptr;
        uint32 const spec = sBotRotationMgr->GetRotationSpec(player);
        return spec ? sBotRotationMgr->ResolveRotationProgram(player, spec) : nullptr;
    }

    float ReachOf(SpellInfo const* info, Player* bot)
    {
        if (BotDispelPlan::GroupCure const* const group = info ? BotDispelPlan::FindGroupCure(info->Id) : nullptr)
            return group->Radius;
        float const range = info ? info->GetMaxRange(true, bot) : 0.0f;
        return range > 0.0f ? range : BOT_DISPEL_DEFAULT_RANGE;
    }

    /// The types \a info removes for \a bot: every dispel effect that takes something off (its value with the caster's
    /// spell mods, as the cast guard reads it), as `1 << DispelType`.
    uint32 ReadTypeMask(SpellInfo const* info, Player* bot)
    {
        if (BotDispelPlan::GroupCure const* const group = BotDispelPlan::FindGroupCure(info->Id))
        {
            info = sSpellMgr->GetSpellInfo(group->Cure, DIFFICULTY_NONE);
            if (!info)
                return 0;
        }
        uint32 mask = 0;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_DISPEL)
                && BotRotationDsl::DispelEffectValue(bot, info, effect, nullptr) > 0.0)
                mask |= SpellInfo::GetDispelMask(DispelType(effect.MiscValue));
        return mask;
    }

    /// `ReadTypeMask`, read once in one planning.
    uint32 TypeMaskOf(SpellInfo const* info, Player* bot)
    {
        struct TypeMask;
        return BotPlanMemo::Of<TypeMask>(bot, info->Id | uint64(info->Difficulty) << 32, [&] { return ReadTypeMask(info, bot); });
    }

    /// Whether \a info cures nobody but its caster, on a cooldown of its own beside the global one: every dispel effect of it targets the caster.
    bool OwnOnly(SpellInfo const* info)
    {
        bool any = false;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_DISPEL))
            {
                if (effect.TargetA.GetTarget() != TARGET_UNIT_CASTER)
                    return false;
                any = true;
            }
        return any && !info->StartRecoveryTime;
    }

    /// Whether a silence or a pacify on \a bot stops \a info.
    bool Silenced(Player const* bot, SpellInfo const* info)
    {
        bool const both = bot->HasAuraType(SPELL_AURA_MOD_PACIFY_SILENCE);
        return ((both || bot->HasAuraType(SPELL_AURA_MOD_SILENCE)) && (info->PreventionType & SPELL_PREVENTION_TYPE_SILENCE) != 0)
            || ((both || bot->HasAuraType(SPELL_AURA_MOD_PACIFY)) && (info->PreventionType & SPELL_PREVENTION_TYPE_PACIFY) != 0);
    }

    /// Whether \a bearer or, with a cure for any member, another of \a members has a dispel row that takes an aura of \a type off \a bearer.
    bool AnyoneCures(std::vector<Player*> const& members, Player const* bearer, uint8 type)
    {
        for (Player* const member : members)
            if (BotRotationDsl::Program const* const program = ProgramOf(member))
                for (uint32 const spell : DispelRowsOf(*program))
                    if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE); info && member->HasSpell(spell)
                        && (member == bearer || !OwnOnly(info)) && (TypeMaskOf(info, member) & (1u << type)))
                        return true;
        return false;
    }

    /// Whether \a target bears an aura of a type in \a mask whose walk-out hold has not released (`BotEncounter::DispelHeld`).
    bool DispelHeldOn(Unit* target, uint32 mask)
    {
        if (!target || !target->IsPlayer())
            return false;
        for (auto const& entry : target->GetAppliedAuras())
        {
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.first, DIFFICULTY_NONE);
            if (info && info->Dispel >= DISPEL_MAGIC && info->Dispel <= DISPEL_POISON && (mask & (1u << info->Dispel))
                && !entry.second->IsPositive() && BotEncounter::DispelHeld(target, entry.first))
                return true;
        }
        return false;
    }

    /// How \a member stands to \a aura of \a source, which bars targeting between it and \a other.
    BotDispelPlan::Side SideOf(Player* member, Player const* other, std::vector<Player*> const& members, uint32 aura, ObjectGuid source)
    {
        BotDispelPlan::Side side;
        side.Tank = sBotLfgMgr->IsPartyTank(member);
        side.Inside = member->HasAura(aura, source);
        BotAI* const ai = dynamic_cast<BotAI*>(member->GetAI());
        side.Walks = ai && ai->CanCross(other, source);
        side.Mates = uint32(std::ranges::count_if(members, [&](Player const* one)
            { return one != member && one != other && one->IsAlive() && one->HasAura(aura, source) == side.Inside; }));
        return side;
    }

    /// Adds to \a crossings the walks to prisoners a freeing cast does not reach. Each takes the place of a walk for a cure of the same two: the jailer's strike
    /// lands first.
    void AddFreeCrossings(BotInstanceController& controller, std::vector<ObjectGuid> const& parties, std::vector<BotDispelPlan::Crossing>& crossings)
    {
        for (ObjectGuid const& party : parties)
        {
            auto const state = controller.RootState().Parties.find(party);
            if (state == controller.RootState().Parties.end())
                continue;
            for (auto const& [caster, walk] : state->second.Walks)
            {
                std::erase_if(crossings, [&](BotDispelPlan::Crossing const& one)
                    { return one.Dispeller == caster || one.Bearer == caster || one.Dispeller == walk.Target || one.Bearer == walk.Target; });
                BotDispelPlan::Crossing crossing;
                crossing.Bearer = walk.Target;
                crossing.Dispeller = caster;
                crossing.BarAura = walk.BarAura;
                crossing.Source = walk.Source;
                crossing.Striker = walk.Jailer;
                crossing.SinceMs = walk.SinceMs;
                crossing.Frees = true;
                crossings.push_back(crossing);
            }
        }
    }

    /// Adds to \a crossings the walk of each party's healer to a member no heal reaches across the edge of an aura that bars targeting, or that member's
    /// walk to the healer; a party with a walk for a cure keeps to that one.
    void AddHealCrossings(BotInstanceController& controller, Map* map, std::vector<ObjectGuid> const& parties, BotDispelPlan::Lane const& lane,
        BotDispelPlan::Config const& config, uint32 nowMs, std::vector<BotDispelPlan::Crossing>& crossings)
    {
        for (ObjectGuid const& party : parties)
        {
            Group* const group = sGroupMgr->GetGroupByGUID(party);
            if (!group || group->isRaidGroup() || !controller.FindRun(party))
                continue;
            std::vector<Player*> members;
            Player* healer = nullptr;
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == map && member->IsAlive())
                {
                    members.push_back(member);
                    if (!healer && sBotRotationMgr->IsPartyHealer(member))
                        healer = member;
                }
            BotAI const* const ai = healer && healer->IsInCombat() ? dynamic_cast<BotAI const*>(healer->GetAI()) : nullptr;
            if (!ai || std::ranges::any_of(crossings, [&](BotDispelPlan::Crossing const& one)
                { return std::ranges::any_of(members, [&one](Player const* member) { return member->GetGUID() == one.Bearer || member->GetGUID() == one.Dispeller; }); }))
                continue;
            float const reach = sBotRotationMgr->HealRange(healer);
            std::vector<BotDispelPlan::Patient> patients;
            for (Player* const member : members)
            {
                if (member == healer || !member->IsInCombat())
                    continue;
                bool const far = !healer->IsWithinDistInMap(member, reach) || !healer->IsWithinLOSInMap(member);
                bool const held = BotPullApproachOrders::Imprisoned(member);
                // One the shelter from an instance hazard keeps away comes when that is over; the healer leaves its own shelter for none out of its reach.
                if (far && BotShelterOrders::Seeking(held ? healer : member))
                    continue;
                BotDispelPlan::Patient patient;
                patient.Far = far;
                patient.Held = held;
                patient.HealerWalks = held && healer->GetExactDist2d(member) <= BotHealerReach::GO_SPAN_YD && ai->CanCross(member, ObjectGuid::Empty);
                patient.Member = member->GetGUID();
                patient.HealthPct = member->GetHealthPct();
                BotTimeline::View const view = sBotRotationMgr->TimelineViewOf(member);
                patient.Falls = view.Present && view.DeadlyStaying && (view.StayingByAbility || !sBotLfgMgr->IsPartyTank(member));
                ObjectGuid source;
                if (uint32 const bar = ai->InterferenceBetween(member, source))
                    patient.Bar = BotDispelPlan::Barred{ patient.Member, bar, source, SideOf(healer, member, members, bar, source), SideOf(member, healer, members, bar, source) };
                else if (far && !held)
                    continue;
                patients.push_back(std::move(patient));
            }
            auto const under = std::ranges::find_if(lane.Crossings(), [healer](BotDispelPlan::Crossing const& one) { return one.Heals && one.Dispeller == healer->GetGUID(); });
            if (std::optional<BotDispelPlan::Crossing> const crossing = BotDispelPlan::PlanHealCrossing(healer->GetGUID(), healer->GetHealthPct(), patients,
                under != lane.Crossings().end() ? &*under : nullptr, nowMs, config))
                crossings.push_back(*crossing);
        }
    }

    BotDispelPlan::Reason DispelOrderRefusal(Player* bot, uint32 spell, Unit* target)
    {
        using Reason = BotDispelPlan::Reason;
        if (!bot->IsAlive())
            return Reason::Dead;
        if (bot->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
            return Reason::Stunned;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
        if (!info || !bot->HasSpell(spell))
            return Reason::NotKnown;
        if (Silenced(bot, info))
            return Reason::Silenced;
        if (!bot->GetSpellHistory()->IsReady(info))
            return Reason::Cooldown;
        if (!target || !target->IsAlive() || !target->IsInWorld() || target->GetMap() != bot->GetMap())
            return Reason::TargetDead;
        if (target != bot && !bot->IsWithinDistInMap(target, ReachOf(info, bot)))
            return Reason::Range;
        if (target != bot && !bot->IsWithinLOSInMap(target))
            return Reason::LineOfSight;
        if (target != bot && !info->HasAttribute(SPELL_ATTR2_IGNORE_LINE_OF_SIGHT) && InterferenceRefuses(bot, target))
            return Reason::Interference;
        // An encounter's carried aura leaves its area where the debuff ends, dispelled or not: the cure waits while the
        // bearer stands where the walk-out hold has not released, whatever it was when the order was issued.
        if (DispelHeldOn(target, TypeMaskOf(info, bot)))
            return Reason::Held;
        return Reason::None;
    }
}

void BotRotationMgr::PlanDispelOrders(BotInstanceController& controller, Map* map)
{
    BotDispelPlan::Lane board = controller.DispelLane();
    BotDispelPlan::Config const config;
    uint32 const now = GameTime::GetGameTimeMS();
    BotDispelPlan::Snapshot snapshot;
    snapshot.NowMs = now;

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
                    if (member->IsAlive() && member->IsInCombat())
                        engaged = true;
                }
        if (members.empty() || !engaged)
            continue;
        snapshot.Parties.push_back(groupGuid);
        uint32 const burstMs = BurstLeftMs(controller, groupGuid);

        // Who dies of the ticks it carries unless it is healed.
        std::vector<BotDispelPlan::Struck> struck;
        for (Player* const player : members)
        {
            if (!player->IsAlive())
                continue;
            std::vector<HostilePeriodicTick> carried;
            CollectHostilePeriodicTicks(player, BOT_DISPEL_STRUCK_MS, carried);
            if (carried.empty())
                continue;
            BotDispelPlan::Struck member;
            member.Member = player->GetGUID();
            float const maxHealth = float(std::max<uint64>(1, player->GetMaxHealth()));
            member.HealthPct = player->GetHealthPct() + float(player->GetTotalAuraModifier(SPELL_AURA_SCHOOL_ABSORB)) * 100.0f / maxHealth;
            std::vector<BotAuraLoss::Ticks> all;
            for (HostilePeriodicTick const& tick : carried)
            {
                all.push_back({ tick.Amount, tick.FirstMs, uint32(tick.PeriodMs), tick.Ticks, tick.LastShare, tick.LastMs, 0, tick.Taken });
                member.EndsMs = std::max(member.EndsMs, tick.Ticks ? tick.TickMs(tick.Ticks - 1) : tick.LastMs);
            }
            member.LossPct = BotAuraLoss::Loss(all) * 100.0f / maxHealth;
            struck.push_back(member);
        }

        // The debuff applications: every harmful aura of a dispel type on a living member.
        std::vector<Player*> bearers;
        for (Player* const player : members)
        {
            BotDispelPlan::Member member;
            member.Guid = player->GetGUID();
            member.Name = player->GetName();
            member.Party = groupGuid;
            member.Subgroup = group->GetMemberGroup(player->GetGUID());
            member.Alive = player->IsAlive();
            snapshot.Members.push_back(std::move(member));
            if (!player->IsAlive())
                continue;
            bool any = false;
            std::optional<std::vector<HostilePeriodicTick>> ticks;
            std::optional<std::vector<BotSoakPlan::PartyHit>> hits;
            float healPctPerSec = 0.0f;
            float const maxHealth = float(std::max<uint64>(1, player->GetMaxHealth()));
            for (auto const& entry : player->GetAppliedAuras())
            {
                // The application's own flag decides what a friendly dispel is offered (`Unit::GetDispellableAuraList`), not
                // its spell's: a harmful-flagged aura the caster applied to itself as a buff is not dispellable.
                if (entry.second->IsPositive())
                    continue;
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.first, DIFFICULTY_NONE);
                if (!info || !BotDispelPlan::PlannedType(info->Dispel))
                    continue;
                // A bleed is a need only where a cure for it stands: few spells take one off.
                if (info->Dispel == BotDispelPlan::TYPE_BLEED && !AnyoneCures(members, player, BotDispelPlan::TYPE_BLEED))
                    continue;
                Aura const* const aura = entry.second->GetBase();
                BotDispelPlan::Application application;
                application.Bearer = player->GetGUID();
                application.Aura = info->Id;
                application.Caster = aura->GetCasterGUID();
                application.Type = uint8(info->Dispel);
                application.RemainingMs = aura->GetDuration();
                application.Stacks = aura->GetStackAmount();
                if (!ticks)
                    CollectHostilePeriodicTicks(player, BOT_AURA_LOSS_MAX_MS, ticks.emplace());
                std::vector<BotAuraLoss::Ticks> own;
                for (HostilePeriodicTick const& tick : *ticks)
                    if (tick.Effect->GetBase() == aura)
                        own.push_back({ tick.Amount, tick.FirstMs, uint32(tick.PeriodMs), tick.Ticks, tick.LastShare, tick.LastMs, 0, tick.Taken });
                application.LossPct = BotAuraLoss::Loss(own) * 100.0f / maxHealth;
                application.LeftPct = player->GetHealthPct() - application.LossPct;
                std::vector<BotAuraLoss::Ticks> unserved = own;
                for (BotAuraLoss::Ticks& tick : unserved)
                    tick.RemovedMs = config.RecoveryMs;
                application.UnservedLossPct = BotAuraLoss::Loss(unserved) * 100.0f / maxHealth;
                application.BurstMs = burstMs;
                application.StruckMs = BotDispelPlan::StruckLeftMs(struck, application.Bearer);
                application.Fronts = std::ranges::count_if(player->getAttackers(), [](Unit const* unit) { return unit->IsAlive() && unit->IsCreature(); })
                    >= int64(BotDispelPlan::FRONT_CREATURES);
                application.Healer = IsPartyHealer(player);
                application.Exposed = BotAI::ResolveCombatPosture(player) == BotAI::CombatPosture::Healer
                    || std::any_of(struck.begin(), struck.end(), [&](BotDispelPlan::Struck const& member)
                {
                    return member.Member == application.Bearer && member.LossPct >= config.HeavyLossPct;
                });
                if (burstMs)
                {
                    for (BotAuraLoss::Ticks& tick : own)
                        tick.RemovedMs = burstMs;
                    application.BurstLossPct = BotAuraLoss::Loss(own) * 100.0f / maxHealth;
                }
                if (application.LossPct > 0.0f && application.RemainingMs > 0)
                {
                    if (!hits)
                        hits = ComingHits(controller, player, healPctPerSec);
                    if (!hits->empty())
                    {
                        application.HitRisk = RiskAtHits(player, application, *hits, healPctPerSec, application.HitLeftPct, application.HitCleanPct);
                        if (sBotLfgMgr->IsPartyTank(player))
                            application.HitLeftPct -= BOT_DISPEL_TANK_STRUCK_PCT;
                        if (player->GetHealthPct() >= BOT_DISPEL_GATHER_FLOOR_PCT && hits->back().InMs > BOT_DISPEL_GATHER_HIT_MS)
                        {
                            BotSoakPlan::Lane const soaks = controller.SoakLane();
                            application.Gathers = soaks.Gathers(player->GetGUID(), application.Aura, getMSTime());
                            application.OpenMs = std::min(soaks.OpenMs(groupGuid, application.Aura, getMSTime()), hits->back().InMs - BOT_DISPEL_GATHER_HIT_MS);
                        }
                    }
                }
                for (BotDispelPlan::SelfCure const& cure : BotDispelPlan::SelfCures)
                    if (cure.Type == application.Type && player->HasSpell(cure.Spell) && sBotMgr->IsBotLoggedIn(player->GetGUID()))
                        if (SpellInfo const* const cureInfo = sSpellMgr->GetSpellInfo(cure.Spell, DIFFICULTY_NONE))
                            // A cure its row holds for a raid damage window is not coming: the healer does not wait for it.
                            application.SelfCure = player->GetSpellHistory()->IsReady(cureInfo)
                                && !(application.LossPct >= config.SelfCureLossPct && DefensiveHeldForWindow(player, cure.Spell));
                for (AuraEffect const* const effect : aura->GetAuraEffects())
                    if (effect && effect->GetAmount() < 0 && (effect->GetAuraType() == SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT
                        || effect->GetAuraType() == SPELL_AURA_MOD_INCREASE_HEALTH))
                    {
                        application.LowersHealth = true;
                        application.LoweredPct += effect->GetAuraType() == SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT ? -float(effect->GetAmount())
                            : -float(effect->GetAmount()) * 100.0f / maxHealth;
                    }
                // A cure removes every aura of its type: a listed aura of the type keeps them all, and an encounter's
                // carried aura whose walk-out has not released keeps its own.
                bool const blocked = BotRotationDsl::DoNotDispelAuraOn(player, DispelType(info->Dispel)) != 0;
                if (blocked)
                {
                    bool held = BotEncounter::DispelHeld(player, info->Id);
                    for (auto const& other : player->GetAppliedAuras())
                    {
                        SpellInfo const* const otherInfo = held ? nullptr : sSpellMgr->GetSpellInfo(other.first, DIFFICULTY_NONE);
                        if (otherInfo && otherInfo->Dispel == info->Dispel && BotEncounter::DispelHeld(player, other.first))
                            held = true;
                    }
                    application.Held = held;
                    application.Skip = !held;
                }
                snapshot.Applications.push_back(application);
                any = true;
            }
            if (any)
                bearers.push_back(player);
        }

        // The bots with a dispel row and what they reach.
        for (Player* const member : members)
        {
            BotRotationDsl::Program const* const program = ProgramOf(member);
            if (!program)
                continue;
            std::vector<uint32> const rows = DispelRowsOf(*program);
            if (rows.empty())
                continue;
            BotDispelPlan::Agent agent;
            agent.Bot = member->GetGUID();
            agent.Name = member->GetName();
            agent.Party = groupGuid;
            agent.Subgroup = group->GetMemberGroup(member->GetGUID());
            agent.Alive = member->IsAlive();
            agent.CanAct = !member->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING)
                && !member->HasAuraType(SPELL_AURA_MOD_SILENCE);
            agent.Healer = IsPartyHealer(member);
            float reach = 0.0f;
            for (uint32 const spell : rows)
            {
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
                if (!info || !member->HasSpell(spell))
                    continue;
                BotDispelPlan::Dispeller dispeller;
                dispeller.Spell = spell;
                dispeller.TypeMask = TypeMaskOf(info, member);
                dispeller.RecoveryMs = SpellRecoveryMs(info, member);
                if (BotDispelPlan::GroupCure const* const cure = BotDispelPlan::FindGroupCure(spell))
                    dispeller.GroupRadiusYd = cure->Radius;
                if (!dispeller.TypeMask)
                    continue;
                dispeller.ReadyInMs = BotRotationDetail::ReadyInMs(member, info);
                dispeller.OwnOnly = OwnOnly(info);
                dispeller.Usable = !member->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING) && !Silenced(member, info);
                if (!dispeller.OwnOnly)
                    reach = std::max(reach, ReachOf(info, member));
                agent.Spells.push_back(dispeller);
            }
            if (agent.Spells.empty())
                continue;
            if (agent.Alive)
                for (Player* const bearer : bearers)
                    if (bearer != member && member->IsWithinDistInMap(bearer, reach) && member->IsWithinLOSInMap(bearer))
                    {
                        ObjectGuid source;
                        BotAI const* const ai = dynamic_cast<BotAI const*>(member->GetAI());
                        if (uint32 const bar = ai ? ai->InterferenceBetween(bearer, source) : 0)
                            agent.Bars.push_back({ bearer->GetGUID(), bar, source, SideOf(member, bearer, members, bar, source), SideOf(bearer, member, members, bar, source) });
                        else
                            agent.InReach.push_back({ bearer->GetGUID(), member->GetExactDist(bearer) });
                    }
            snapshot.Agents.push_back(std::move(agent));
        }
    }

    board.Sweep(snapshot, config);
    std::vector<BotDispelPlan::Need> needs = BotDispelPlan::FindNeeds(snapshot, board, config);
    board.Yield(snapshot, needs, config);
    std::vector<BotDispelPlan::Order> orders = BotDispelPlan::PlanDispels(snapshot, board, config, needs);
    BotDispelPlan::ProjectRemovals(snapshot, board, config, orders, needs);
    std::vector<BotDispelPlan::Crossing> crossings = BotDispelPlan::PlanCrossings(snapshot, board, config, orders, needs);
    AddFreeCrossings(controller, snapshot.Parties, crossings);
    AddHealCrossings(controller, map, snapshot.Parties, board, config, now, crossings);
    board.Cross(std::move(crossings));
    board.Commit(snapshot, std::move(orders), std::move(needs));
    BotOrder::EmitChanges(controller.OrderBoard(), map);
}

bool BotRotationMgr::GroupCureUp(BotInstanceController& controller, std::vector<Player*> const& members, uint8 type) const
{
    constexpr uint32 LastPulseMs = 1500;
    uint32 const now = GameTime::GetGameTimeMS();
    for (Player* const member : members)
    {
        if (!member->IsAlive())
            continue;
        for (BotDispelPlan::GroupCure const& cure : BotDispelPlan::GroupCures)
            if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(cure.Spell, DIFFICULTY_NONE); info && member->HasSpell(cure.Spell)
                && (TypeMaskOf(info, member) & (1u << type)) && !BotRotationDetail::ReadyInMs(member, info))
                return true;
    }
    // One cast lately still pulses.
    return std::ranges::any_of(controller.DispelLane().Orders(), [&](BotDispelPlan::Order const& order)
    {
        BotDispelPlan::GroupCure const* const cure = BotDispelPlan::FindGroupCure(order.Spell);
        return cure && order.Dispel.FiredMs && BotDispelPlan::Diff(now, order.Dispel.FiredMs) + LastPulseMs < int64(cure->LengthMs)
            && std::ranges::any_of(members, [&order](Player const* member) { return member->GetGUID() == order.Bot; });
    });
}

int64 BotRotationMgr::DispelDueMs(Player* bearer, uint32 aura) const
{
    BotControllerRef const controller = BotControllerRef::OfObject(bearer);
    if (!controller)
        return 0;
    return controller->DispelLane().DueMs(bearer->GetGUID(), aura, GameTime::GetGameTimeMS(), BotDispelPlan::Config());
}

void BotRotationDetail::CollectCures(Player* member, uint32 dispelType, std::vector<BotSoakPlan::Cure>& out)
{
    BotRotationDsl::Program const* const program = ProgramOf(member);
    if (!program || !dispelType)
        return;
    for (uint32 const spell : DispelRowsOf(*program))
    {
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
        if (!info || !member->HasSpell(spell) || OwnOnly(info) || !(TypeMaskOf(info, member) & (1u << dispelType)))
            continue;
        BotSoakPlan::Cure const cure{ BotRotationDetail::ReadyInMs(member, info), SpellRecoveryMs(info, member) };
        out.insert(out.end(), BotDispelPlan::FindGroupCure(spell) ? MAX_GROUP_SIZE : 1, cure);
    }
}

BotRotationMgr::AuraLoss BotRotationMgr::AuraLossOf(Player* bot, uint32 dispelType, uint32 schoolMask) const
{
    AuraLoss out;
    float const maxHealth = float(std::max<uint64>(1, bot->GetMaxHealth()));
    out.LowestPct = bot->GetHealthPct();
    std::vector<HostilePeriodicTick> ticks;
    CollectHostilePeriodicTicks(bot, BOT_AURA_LOSS_MAX_MS, ticks);
    std::erase_if(ticks, [&](HostilePeriodicTick const& tick)
    {
        SpellInfo const* const info = tick.Effect->GetSpellInfo();
        return (dispelType && info->Dispel != dispelType) || (info->GetSchoolMask() & ~schoolMask);
    });
    if (ticks.empty())
        return out;

    uint32 const now = GameTime::GetGameTimeMS();
    float healPerSec = 0.0f;
    std::vector<BotDispelPlan::Need> needs;
    if (Group const* const group = bot->GetGroup())
        if (BotControllerRef const controller = BotControllerRef::OfObject(bot))
        {
            for (BotDispelPlan::Need const& need : controller->DispelLane().Needs())
                if (need.Bearer == bot->GetGUID() && need.RemovedMs)
                    needs.push_back(need);
            healPerSec = controller->CooldownBoard().OfParty(group->GetGUID()).Fight.HealPerMemberSec;
        }
    std::vector<BotAuraLoss::Ticks> auras;
    for (HostilePeriodicTick const& tick : ticks)
    {
        // A ground area's effect ends as its bearer steps out of the area.
        BotAuraLoss::Ticks aura{ tick.Amount, tick.FirstMs, uint32(tick.PeriodMs), tick.Ticks, tick.LastShare, tick.LastMs,
            LeavesAreaMs(bot, tick.Caster, tick.Effect), tick.Taken };
        for (BotDispelPlan::Need const& need : needs)
            if (need.Aura == tick.Effect->GetId() && need.Caster == tick.Effect->GetCasterGUID())
                aura.RemovedMs = uint32(std::max<int64>(1, BotDispelPlan::Diff(need.RemovedMs, now)));
        auras.push_back(aura);
    }
    out.LossPct = BotAuraLoss::Loss(auras) * 100.0f / maxHealth;
    out.LowestPct = BotAuraLoss::Lowest(auras, float(bot->GetHealth()), maxHealth, healPerSec) * 100.0f / maxHealth;
    return out;
}

void BotRotationMgr::RunDispelOrders(Player* bot)
{
    BotDispelPlan::Config const config;
    uint32 const now = GameTime::GetGameTimeMS();
    struct Mine { uint64 Id; BotDispelPlan::OrderState State; uint32 Spell; ObjectGuid Target; uint32 StateMs; };
    std::vector<Mine> mine;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
            return;
        for (BotDispelPlan::Order const& order : controller->DispelLane().Orders())
            if (order.Bot == bot->GetGUID() && order.Why != BotDispelPlan::Reason::Own && BotDispelPlan::IsUnfired(order.State))
                mine.push_back({ order.Id, order.State, order.Spell, order.Target, order.StateMs });
    }
    if (mine.empty())
        return;

    std::vector<std::pair<uint64, BotDispelPlan::Reason>> answers;
    for (Mine const& order : mine)
    {
        Unit* const target = ObjectAccessor::GetUnit(*bot, order.Target);
        BotDispelPlan::Reason refusal = DispelOrderRefusal(bot, order.Spell, target);
        if (refusal == BotDispelPlan::Reason::None && order.State == BotDispelPlan::OrderState::Accepted
            && BotDispelPlan::Diff(now, order.StateMs) > int64(bot->HasUnitState(UNIT_STATE_CASTING) ? config.CastTimeoutMs : config.FireTimeoutMs))
            refusal = BotDispelPlan::Reason::Busy;
        if (order.State == BotDispelPlan::OrderState::Issued || refusal != BotDispelPlan::Reason::None)
            answers.emplace_back(order.Id, refusal);
    }

    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return;
    BotOrder::Board& orders = controller->OrderBoard();
    for (auto const& [id, refusal] : answers)
        orders.Ack(id, refusal, now);
    BotOrder::EmitChanges(orders, bot->GetMap());
}

bool BotRotationMgr::DispelClaimed(Player* bot, Unit const* member)
{
    if (!bot || !member || !member->IsPlayer())
        return false;
    Group const* const group = bot->GetGroup();
    if (!group)
        return false;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return false;
    BotDispelPlan::Lane board = controller->DispelLane();
    if (!board.Planned(group->GetGUID()))
        return false;
    BotDispelPlan::Config const config;
    return board.Claimed(member->GetGUID(), GameTime::GetGameTimeMS(), config) || (!IsPartyHealer(bot) && board.OnlyLight(member->GetGUID(), config));
}

std::pair<uint32, Unit*> BotRotationMgr::AssignedDispel(Player* bot) const
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return { 0, nullptr };
    BotDispelPlan::Order const* const order = controller->DispelLane().AcceptedOrderOf(bot->GetGUID());
    if (!order)
        return { 0, nullptr };
    Unit* const target = ObjectAccessor::GetUnit(*bot, order->Target);
    if (!target || !target->IsAlive())
        return { 0, nullptr };
    // The cast re-checks the walk-out hold; the executor's next pass refuses the order for it.
    if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(order->Spell, DIFFICULTY_NONE); info && DispelHeldOn(target, TypeMaskOf(info, bot)))
        return { 0, nullptr };
    return { order->Spell, target };
}

double BotRotationMgr::AssignedDispelLossPct(Player* bot) const
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return 0.0;
    BotDispelPlan::Lane const lane = controller->DispelLane();
    BotDispelPlan::Order const* const order = lane.AcceptedOrderOf(bot->GetGUID());
    return order ? lane.LossOf(*order) : 0.0;
}

std::pair<uint32, ObjectGuid> BotRotationMgr::AssignedDispelAura(Player* bot) const
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    BotDispelPlan::Order const* const order = controller ? controller->DispelLane().AcceptedOrderOf(bot->GetGUID()) : nullptr;
    return order ? std::pair(order->Dispel.Aura, order->Dispel.AuraCaster) : std::pair(0u, ObjectGuid::Empty);
}

bool BotRotationMgr::DeadlyDispelWaits(Player* bot) const
{
    auto const [spell, bearer] = AssignedDispel(bot);
    if (!spell)
        return false;
    SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
    return info && info->StartRecoveryTime && AssignedDispelLossPct(bot) >= double(bearer->GetHealthPct())
        && DispelOrderRefusal(bot, spell, bearer) == BotDispelPlan::Reason::None;
}

uint64 BotRotationMgr::FireDispelOrder(Player* bot, Unit* target, SpellInfo const* info)
{
    Group const* const group = bot->GetGroup();
    if (!group || !info || !target)
        return 0;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return 0;
    uint64 const id = controller->DispelLane().Fire(bot->GetGUID(), bot->GetName(), group->GetGUID(), target->GetGUID(),
        target->GetName(), info->Id, GameTime::GetGameTimeMS());
    BotOrder::EmitChanges(controller->OrderBoard(), bot->GetMap());
    return id;
}

uint64 BotRotationMgr::NoteDispelOutcome(Unit* dispeller, uint32 spellId, Unit* target, std::vector<BotDispelPlan::Attempt> const& attempts, bool triggered)
{
    Player* const bot = dispeller ? dispeller->ToPlayer() : nullptr;
    if (!bot || !target)
        return 0;
    // A human's dispel is cover: recorded as its own, it cancels the bots' orders on the auras it removed. Its passive
    // procs are not recorded.
    bool const human = !sBotMgr->IsBotLoggedIn(bot->GetGUID());
    if (human && triggered)
        return 0;
    Group const* const group = bot->GetGroup();
    if (!group)
        return 0;
    BotControllerRef const controller = BotControllerRef::OfObject(target);
    if (!controller)
        return 0;
    uint64 const id = controller->DispelLane().Outcome(bot->GetGUID(), bot->GetName(), group->GetGUID(), spellId, target->GetGUID(),
        target->GetName(), attempts, GameTime::GetGameTimeMS(), triggered, human);
    BotOrder::EmitChanges(controller->OrderBoard(), target->GetMap());
    return id;
}

void BotRotationMgr::NoteDispelAuraEnd(Player* bearer, Aura const* aura, uint8 removeMode)
{
    if (!bearer || !aura)
        return;
    // A dispel's own removal is closed by the cast's outcome (`NoteDispelOutcome`), which names the order that took it.
    if (removeMode == AURA_REMOVE_BY_ENEMY_SPELL)
        return;
    BotControllerRef const controller = BotControllerRef::OfObject(bearer);
    if (!controller)
        return;
    controller->DispelLane().AuraEnded(bearer->GetGUID(), aura->GetId(), aura->GetCasterGUID(), removeMode == AURA_REMOVE_BY_DEATH,
        GameTime::GetGameTimeMS());
    BotOrder::EmitChanges(controller->OrderBoard(), bearer->GetMap());
}
