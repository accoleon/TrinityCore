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
#include "BotConsumables.h"
#include "BotCooldownBoard.h"
#include "BotDefensiveAura.h"
#include "BotDispelPlanner.h"
#include "BotGatherCapacity.h"
#include "BotPerf.h"
#include "BotPullPlanBoard.h"
#include "BotRotationMgr.h"
#include "BotAI.h"
#include "BotCooldownPlanner.h"
#include "BotEncounter.h"
#include "BotEncounterReport.h"
#include "BotEventLog.h"
#include "BotHealProjectMath.h"
#include "BotInstanceController.h"
#include "BotOrderEmit.h"
#include "BotPullPlanOrders.h"
#include "BotSoakOrders.h"
#include "BotSoakPlanner.h"
#include "BotTakenDamage.h"
#include "ChallengeModeRun.h"
#include "Timer.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotTimeline.h"
#include "GameTime.h"
#include "Group.h"
#include "GroupMgr.h"
#include "InstanceScript.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "BotRotationMgrInternal.h"
#include <cstdlib>
#include "StringFormat.h"
#include "BotHazardMgr.h"
#include "BotHealPredict.h"
#include "ScriptedCreature.h"
#include <algorithm>
#include <ranges>

using namespace BotRotationDetail;

namespace
{
    /// A group-deadly window stays open this long after the deadly count was last reached (the old healers-first hold).
    constexpr uint32 BOT_COOLDOWN_DEADLY_HOLD_MS = 1500;
    /// The effect length a cooldown with no duration of its own (an instant heal) covers its party for.
    constexpr uint32 BOT_COOLDOWN_DEFAULT_EFFECT_MS = 6000;
    /// An ability that costs two or more members this share of their maximum health is a hit on the whole party (`PartyStrike`); its
    /// group cooldown is ordered this long before it lands.
    constexpr float BOT_COOLDOWN_STRIKE_PCT = 80.0f;
    constexpr uint32 BOT_COOLDOWN_STRIKE_LEAD_MS = 1000;
    /// A cooldown against magic is ordered this long before a burst's first throw: its few seconds then reach the last one.
    constexpr uint32 BOT_COOLDOWN_GUARD_LEAD_MS = 1000;
    /// A raid damage window whose strike leaves a member this share of its maximum health needs no defensive of the member's own (`SparedBy`): the
    /// healer raises it through the ticks that follow.
    constexpr float BOT_DEFENSIVE_SPARED_PCT = 25.0f;
    /// With no member within reach of an engaged boss, the party's members are searched again this often.
    constexpr uint32 BOT_COOLDOWN_POLICY_SCAN_MS = 500;
    /// The recovery a cooldown with none in its spell data is ranked by.
    constexpr uint32 BOT_COOLDOWN_DEFAULT_RECOVERY_MS = 180000;

    struct GroupCooldownRow
    {
        uint32 Spell = 0;
        bool Raid = false;
        bool Deadly = false;
    };

    uint32 EffectMsOf(SpellInfo const* info)
    {
        int32 const duration = info ? info->GetDuration() : 0;
        return duration > 0 ? uint32(std::clamp(duration, 4000, 15000)) : BOT_COOLDOWN_DEFAULT_EFFECT_MS;
    }

    uint32 RecoveryMsOf(SpellInfo const* info, Player const* bot)
    {
        uint32 recovery = info ? BotRotationDetail::ModifiedCooldownMs(info, bot) : 0;
        if (info && info->ChargeCategoryId)
            recovery = std::max<uint32>(recovery, uint32(std::max<int32>(0, bot->GetSpellHistory()->GetChargeRecoveryTime(info->ChargeCategoryId))));
        return recovery ? recovery : BOT_COOLDOWN_DEFAULT_RECOVERY_MS;
    }

    /// Whether \a order answers a hit that kills one marked member (`BotCooldownBoard::MarkedHits`).
    bool AnswersMarked(BotCooldownBoard const& board, BotCooldownPlan::Order const& order)
    {
        auto const marked = board.MarkedHits.find(order.Party);
        return marked != board.MarkedHits.end() && std::any_of(marked->second.begin(), marked->second.end(),
            [&](BotCooldownPlan::PartyStrike const& hit) { return hit.Key() == order.Cooldown.WindowKey; });
    }

    /// What \a caster's group cooldown \a spell does for \a member against a hit, a \a physical one or not. One whose worth is not in its data
    /// (a heal, a link of the members' health) does nothing here.
    BotCooldownPlan::GroupGuard GroupGuardOf(Player const* caster, Player const* member, uint32 spell, bool physical)
    {
        constexpr uint32 RallyingCry = 97462, AuraMastery = 31821, DevotionAura = 465, AntiMagicZone = 51052, AntiMagicZoneAura = 145629;
        BotCooldownPlan::GroupGuard guard;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
        if (!info || (physical && ProtectsFromMagicOnly(spell)))
            return guard;
        if (spell == RallyingCry && info->GetEffects().size() > EFFECT_1)
        {
            // `spell_warr_rallying_cry`: outside a raid its own amount counts more.
            guard.HealthPct = float(info->GetEffect(EFFECT_0).CalcValue(caster));
            if (Group const* const group = caster->GetGroup(); !group || !group->isRaidGroup())
                guard.HealthPct += float(CalculatePct(info->GetEffect(EFFECT_0).CalcBaseValue(nullptr, nullptr, 0, -1), info->GetEffect(EFFECT_1).CalcValue()));
        }
        else if (spell == AuraMastery)
        {
            if (member->HasAura(DevotionAura))
                guard.Share = std::max(0.0f, -float(info->GetEffect(EFFECT_0).CalcValue(caster)) / 100.0f);
        }
        else
            guard.Share = BotRotationDetail::DefensiveShare(spell == AntiMagicZone ? AntiMagicZoneAura : spell);
        return guard;
    }

    BotCooldownPlan::Reason CooldownOrderRefusal(Player* bot, uint32 spell)
    {
        using Reason = BotCooldownPlan::Reason;
        if (!bot->IsAlive())
            return Reason::Dead;
        if (bot->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
            return Reason::Stunned;
        if (bot->HasAuraType(SPELL_AURA_MOD_SILENCE))
            return Reason::Silenced;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
        if (!info || !bot->HasSpell(spell))
            return Reason::NotKnown;
        if (!bot->GetSpellHistory()->IsReady(info))
            return Reason::Cooldown;
        return Reason::None;
    }
}

namespace
{
    /// A planned raid cooldown's order is issued this long before its window begins, so it is up when the damage lands.
    constexpr uint32 BOT_COOLDOWN_PLAN_LEAD_MS = 2000;
    /// A boss event seen again within this of its last due time is the same event (a cast in progress pushes it back).
    constexpr uint32 BOT_COOLDOWN_PLAN_SAME_EVENT_MS = 5000;
    // A cooldown of the guard plan answers a window when it goes out this long before its first hit or after it.
    constexpr uint32 BOT_GUARD_COVER_BEFORE_MS = 3000;
    constexpr uint32 BOT_GUARD_COVER_AFTER_MS = 4000;
    // A member's own defensive answers a window when it is back this long before the hit: the order goes out as soon as it is.
    constexpr uint32 BOT_DEFENSIVE_READY_LEAD_MS = 500;
    /// A planned window whose start moved more than this is planned again.
    constexpr uint32 BOT_COOLDOWN_PLAN_MOVE_MS = 3000;
    /// The damage of a window led by a follow-up hit row is answered for this long from its landing.
    constexpr uint32 BOT_COOLDOWN_PLAN_HIT_WINDOW_MS = 8000;
    /// A window whose expected damage on one member is at least this share of the living members' mean health projected at
    /// its start takes a second raid cooldown.
    constexpr float BOT_COOLDOWN_PLAN_HEAVY_SHARE = 0.6f;
    /// A window projected at this share of the members' mean maximum health or more before any raid damage window of the
    /// pull landed is met at full health: it takes no raid cooldown.
    constexpr float BOT_COOLDOWN_PLAN_FULL_SHARE = 0.95f;
    constexpr uint32 SPELL_SPIRIT_LINK_TOTEM = 98008;
    /// A party hurt all at once is healed at least this share of its maximum health a second, its own healing included: the
    /// gather projection's model reads a party of which mostly the tank is hurt.
    constexpr float BOT_COOLDOWN_PLAN_BURST_HEAL_SHARE = 0.10f;
    /// A personal defensive is held for the first later window the bot is projected to end under this percent of its
    /// health without it.
    constexpr float BOT_DEFENSIVE_HOLD_FLOOR_PCT = 35.0f;
    /// The not yet issued rows are planned again once the living members' mean health fell this many percent since the plan.
    constexpr float BOT_COOLDOWN_PLAN_HEALTH_DROP_PCT = 15.0f;
    /// A member at or under this health percent may die now (`DiesNow`): the reactive window may then spend a cooldown a planned row holds.
    constexpr float BOT_COOLDOWN_DIE_NOW_PCT = 25.0f;
    /// ... and one the plan holds for a coming raid damage window only for a member at or under this: above it most members a window
    /// still burns are healed through, and the window met without the cooldown takes more of them.
    constexpr float BOT_COOLDOWN_HELD_DIE_NOW_PCT = 15.0f;
    /// The boss's health loss is read as its rate once it was watched this long.
    constexpr uint32 BOT_COOLDOWN_FIGHT_SETTLE_MS = 15000;
    /// While the boss's death cannot be projected yet, this many later turns of a repeating window are expected.
    constexpr uint32 BOT_COOLDOWN_PLAN_UNKNOWN_TURNS = 3;
    /// Throws of one spell this close to each other are one burst (`BotCooldownBoard::ThrowWindow`).
    constexpr Milliseconds BOT_THROW_BURST_GAP = 5s;

    /// What a raid cooldown planned for a raid damage window is counted to save each member of it, % of its maximum health.
    constexpr float BOT_RAID_COOLDOWN_SAVES_PCT = 10.0f;
    /// The share of a raid damage window counted as answered for a member with a defensive of its own or a shield planned for it.
    constexpr float BOT_COOLDOWN_PLAN_ANSWERED_COVER = 0.5f;
    /// The healers' trinkets that shield every member are used from this long to this long before the window lands (`_shared/trinkets.dsl`).
    constexpr uint32 BOT_PARTY_SHIELD_FIRST_MS = 8000;
    constexpr uint32 BOT_PARTY_SHIELD_LAST_MS = 2500;
    /// What the pull's first window counts among those to shield: every member meets it at full health.
    constexpr float BOT_PARTY_SHIELD_FIRST_WINDOW = 0.25f;
    /// A throw lands about this long after it is cast: its flight across a melee group.
    constexpr uint32 BOT_THROW_FLIGHT_MS = 600;
    /// A global cooldown spent this long before a burst's first throw is not back when that throw lands.
    constexpr uint32 BOT_THROW_BURST_LEAD_MS = 900;

    /// A raid damage window that lands this soon after the pull is its opening (`BotRotationMgr::RaidDamageMs`).
    constexpr uint32 BOT_RAID_DAMAGE_OPENING_MS = 20000;

    struct Upcoming
    {
        BotCooldownPlan::UpcomingWindow Window;
        uint32 DueMs = 0;
        uint32 LandMs = 0;              // its first hit
        ObjectGuid Caster;
        float Unreduced = 0.0f;         // its damage before any member's passing reductions
        uint32 HitSpell = 0;            // the cast whose hits deal it
        uint32 HitsMs = 0;              // how long they land, from LandMs
        uint32 EveryMs = 0;             // the cast comes back this long after DueMs (`ScriptedCastTimeline::UpcomingCast::Every`); 0: not declared
    };

    /// The damage of one cast of \a spell by \a boss on \a member as its spell data gives it: its hit and the hits its periodic
    /// trigger effects deal over its duration, before absorbs and the member's passing reductions.
    float SpellDataDamage(Creature* boss, Player* member, uint32 spell, Difficulty difficulty)
    {
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, difficulty);
        if (!info)
            return 0.0f;
        bool learned = false;
        float damage = UnreducedHitDamage(boss, info, member, nullptr, learned);
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (SpellInfo const* const hit = PeriodicTriggerHit(effect); hit && info->GetDuration() > 0)
                damage += UnreducedHitDamage(boss, hit, member, nullptr, learned)
                    * float(std::max<uint32>(1, uint32(info->GetDuration()) / std::max<uint32>(1, effect.ApplyAuraPeriod)));
        return damage;
    }

    /// The part of all the damage of a cast of \a info that its strike deals as it lands, the ticks of its own aura over \a hitsMs the rest: 1 without
    /// such ticks, 0 without a strike.
    float StrikeShareOf(SpellInfo const* info, uint32 hitsMs)
    {
        float strike = 0.0f, ticks = 0.0f;
        if (info)
            for (SpellEffectInfo const& effect : info->GetEffects())
            {
                if (effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE))
                    strike += std::max(float(effect.CalcValue()), 0.0f);
                else if (effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE) && effect.ApplyAuraPeriod)
                    ticks += std::max(float(effect.CalcValue()), 0.0f) * float(std::max<uint32>(1, hitsMs / effect.ApplyAuraPeriod));
            }
        return ticks > 0.0f ? strike / (strike + ticks) : 1.0f;
    }

    /// The share \a member's passing reductions leave of a window's damage by \a caster, over its hits.
    float WindowTakenShare(Unit const* member, Unit const* caster, uint32 hitSpell, uint32 landMs, uint32 hitsMs, uint32 now)
    {
        uint32 const inMs = uint32(std::max<int64>(0, BotCooldownPlan::Diff(landMs, now)));
        return BotTakenDamage::CurveOf(member, caster, LearnedCastKind(caster->GetEntry(), hitSpell, caster->GetMap()->GetDifficultyID()), inMs, inMs + hitsMs)
            .MeanOver(inMs, inMs + hitsMs);
    }

    /// How much harder than its mean \a hit of \a caster may land on \a member.
    float HardestRollShareOf(Player const* member, Unit const* caster, SpellInfo const* hit)
    {
        return sBotHealPredict->HardestRollShare(member->GetGUID(), caster->GetEntry(), hit->Id, uint8(caster->GetMap()->GetDifficultyID()));
    }

    /// Whether every throw of \a window together takes the whole health of \a member: a single one at its hardest roll, as several together
    /// come close to their mean.
    bool BurstKills(Player const* member, BotCooldownBoard::ThrowWindow const& window, uint32 now)
    {
        Unit const* const caster = ObjectAccessor::GetUnit(*member, window.Caster);
        SpellInfo const* const hit = window.Burst.StartMs == window.Burst.EndMs ? sSpellMgr->GetSpellInfo(window.HitSpell, DIFFICULTY_NONE) : nullptr;
        return caster && window.Unreduced * (hit ? HardestRollShareOf(member, caster, hit) : 1.0f) * WindowTakenShare(member, caster, window.HitSpell, window.Burst.StartMs,
            window.Burst.EndMs - window.Burst.StartMs, now) >= float(member->GetMaxHealth());
    }

    /// The member whose reductions weigh a window's hit (`BotCooldownPlan::HitMember` over the party on \a anchor's map): the
    /// one \a aimed names when the cast is aimed at one unit, else one for the party; else \a anchor.
    Player* HitWeigher(Player* anchor, Unit const* aimed)
    {
        Group const* const group = anchor->GetGroup();
        if (!group)
            return anchor;
        std::vector<Player*> players;
        std::vector<BotCooldownPlan::Weighable> members;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == anchor->GetMap())
            {
                players.push_back(member);
                members.push_back({ member->IsAlive(), sBotLfgMgr->IsPartyTank(member), member == aimed });
            }
        std::optional<std::size_t> const chosen = BotCooldownPlan::HitMember(members);
        return chosen ? players[*chosen] : anchor;
    }

    /// The living members of \a anchor's party on its map.
    uint32 LivingMembers(Player* anchor)
    {
        Group const* const group = anchor->GetGroup();
        if (!group)
            return 1;
        uint32 alive = 0;
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const member = reference.GetSource(); member && member->IsAlive() && member->GetMap() == anchor->GetMap())
                ++alive;
        return alive;
    }

    /// Whether a spell reflection turns \a hit back at its caster: the test of the core's `Spell` constructor.
    bool CanBeReflected(SpellInfo const* hit)
    {
        return ((hit->DmgClass == SPELL_DAMAGE_CLASS_MAGIC && !hit->HasAttribute(SPELL_ATTR0_IS_ABILITY)) || hit->HasAttribute(SPELL_ATTR7_ALLOW_SPELL_REFLECTION))
            && !hit->HasAttribute(SPELL_ATTR1_NO_REFLECTION) && !hit->HasAttribute(SPELL_ATTR0_NO_IMMUNITIES) && !hit->IsPassive();
    }

    constexpr uint32 REFLECT_STANDS_MS = 4500;          // Spell Reflection's 5 s less the time from the press to the first cast
    constexpr float REFLECT_MIN_CHANCE = 0.5f;

    /// What a Spell Reflection does to \a cast on \a mapId: the guide's `reflect` lines, on a map without them the spell's own data (a spell
    /// that chains to other members is still interrupted).
    BotInstanceController::Reflect ReflectOf(SpellInfo const* cast, uint32 mapId)
    {
        using Reflect = BotInstanceController::Reflect;
        if (Reflect const listed = BotInstanceController::ReflectOf(mapId, cast->Id); listed != Reflect::Unlisted)
            return listed;
        if (!CanBeReflected(cast) || cast->IsPositive() || cast->IsAffectingArea())
            return Reflect::No;
        return std::ranges::any_of(cast->GetEffects(), [](SpellEffectInfo const& effect) { return effect.ChainTargets > 1; }) ? Reflect::Kicked : Reflect::Yes;
    }

    /// Milliseconds until \a bot walks into the circle its soak order sends it to, when \a turnedBack holds for what the circle puts on it.
    template <typename TurnedBack>
    std::optional<uint32> ReflectableTouchMs(Player* bot, TurnedBack const& turnedBack)
    {
        Group const* const group = bot->GetGroup();
        BotEncounter::Policy const* const policy = group ? BotEncounter::ActivePolicy(bot) : nullptr;
        if (!policy || policy->Soaks.empty())
            return {};
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
            return {};
        BotSoakPlan::Lane const lane = controller->SoakLane();
        BotOrder::Order const* const order = lane.Planned(group->GetGUID()) ? lane.OpenOrderOf(bot->GetGUID()) : nullptr;
        if (!order)
            return {};
        auto const rule = std::ranges::find_if(policy->Soaks, [order](BotEncounter::SoakRule const& soak)
            { return soak.AtAreaTrigger && soak.CastSpell == order->Spell && soak.PreferLowAura; });
        if (rule == policy->Soaks.end() || !turnedBack(sSpellMgr->GetSpellInfo(rule->PreferLowAura, bot->GetMap()->GetDifficultyID())))
            return {};
        WorldObject const* const circle = ObjectAccessor::GetWorldObject(*bot, order->Target);
        if (!circle)
            return {};
        float const walkYd = std::max(bot->GetExactDist2d(circle) - order->Soak.Radius, 0.0f);
        return uint32(walkYd / std::max(bot->GetSpeed(MOVE_RUN), 1.0f) * 1000.0f);
    }

    /// The chance that \a cast of \a enemy is aimed at \a bot.
    float AimChance(BotRotationDetail::PredictedCast const& cast, Unit const* enemy, Player const* bot)
    {
        float const chance = float(cast.Chance) / 100.0f;
        bool const victim = enemy->GetVictim() == bot;
        switch (cast.Target)
        {
            case BotRotationDetail::PT_CAST_BAR:
                return cast.Unit == bot->GetGUID() ? chance : 0.0f;
            case BotRotationDetail::PT_VICTIM:
                return victim ? chance : 0.0f;
            case BotRotationDetail::PT_RANDOM:
            case BotRotationDetail::PT_RANDOM_NOT_TOP:
            {
                bool const notTop = cast.Target == BotRotationDetail::PT_RANDOM_NOT_TOP;
                float const range = cast.MaxDist > 0.0f ? cast.MaxDist : cast.Info->GetMaxRange(false);
                if ((notTop && victim) || !enemy->IsWithinCombatRange(bot, range))
                    return 0.0f;
                uint32 drawn = 0;
                for (MapReference const& reference : bot->GetMap()->GetPlayers())
                    if (Player const* const member = reference.GetSource(); member && member->IsAlive() && member->IsInSameGroupWith(bot)
                        && !(notTop && enemy->GetVictim() == member) && enemy->IsWithinCombatRange(member, range))
                        ++drawn;
                return chance * std::min(1.0f, float(std::max<uint32>(1, cast.Targets)) / float(std::max<uint32>(1, drawn)));
            }
            default:
                return 0.0f;
        }
    }

    /// Whether \a member dies without a raid cooldown: at or under `BOT_COOLDOWN_DIE_NOW_PCT`, and the periodic damage already on it
    /// takes the rest, the healing it receives counted. A hit still to land is no reason: the member may walk out of it, a throw
    /// may be drawn at another.
    bool DiesNow(Player* member)
    {
        return member->IsAlive() && member->GetHealthPct() <= BOT_COOLDOWN_DIE_NOW_PCT && sBotRotationMgr->AuraLossOf(member).LowestPct <= 0.0f;
    }

    bool MemberDiesNow(Group const* group, float atPct = BOT_COOLDOWN_DIE_NOW_PCT)
    {
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->GetHealthPct() <= atPct && DiesNow(member))
                return true;
        return false;
    }

    /// Whether the plan of \a party keeps \a bot's \a spell for a coming window or a later turn of a boss event.
    bool HeldByPlan(BotCooldownBoard const& board, ObjectGuid party, ObjectGuid bot, uint32 spell, uint32 now)
    {
        auto const holds = [&](std::map<ObjectGuid, std::vector<BotCooldownPlan::PlanEntry>> const& rows)
        {
            auto const found = rows.find(party);
            return found != rows.end() && BotCooldownPlan::HoldsOwnCooldowns(found->second, bot, spell, now, BOT_COOLDOWN_PLAN_LEAD_MS);
        };
        return holds(board.Sequence) || holds(board.Later);
    }

    /// What \a group's living members on \a map lose now, where its group cooldowns wait for it (`BotCooldownPlan::DamageLanded`,
    /// `KeptInReserve`): a party under ten members of a dungeon with no encounter boss's fight in progress. A raid's rows read the
    /// raid's health themselves, a boss's damage windows are planned.
    std::optional<BotCooldownPlan::Pressure> GatherPressure(Group const* group, Map const* map)
    {
        InstanceMap const* const instance = map->ToInstanceMap();
        if (!instance || group->GetMembersCount() >= 10
            || (instance->GetInstanceScript() && instance->GetInstanceScript()->IsEncounterInProgress()))
            return std::nullopt;
        BotCooldownPlan::Pressure pressure;
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const member = reference.GetSource(); member && member->IsInWorld() && member->IsAlive() && member->GetMap() == map)
                pressure.Add(BotRotationMgr::LostPct(member), member->GetHealthPct());
        return pressure;
    }

    /// Whether the damage already on \a group kills in a boss's fight in progress of a dungeon: one member dies now, or `ReserveDying` at `ReserveLowPct` or
    /// less outlive it by no heal that comes. No step kept for a later blow is worth them.
    bool AurasKillParty(Group const* group, Map const* map)
    {
        if (!map->IsDungeon() || group->GetMembersCount() >= 10)
            return false;
        uint32 dying = 0;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->IsAlive() && member->GetMap() == map
                && member->GetHealthPct() <= BotCooldownPlan::ReserveLowPct && sBotRotationMgr->AuraLossOf(member).LowestPct <= 0.0f)
            {
                ++dying;
                if (member->GetHealthPct() <= BOT_COOLDOWN_DIE_NOW_PCT)
                    return true;
            }
        return dying >= BotCooldownPlan::ReserveDying;
    }

    /// Whether a circle that evens health (Spirit Link Totem) gives the lowest of \a members enough: another within reach of the same circle stands well above it.
    bool LinkLiftsLowest(std::vector<Player*> const& members)
    {
        constexpr float ABOVE_PCT = 35.0f;
        constexpr float CIRCLE_YD = 15.0f;
        Player const* lowest = nullptr;
        for (Player const* const member : members)
            if (member->IsAlive() && (!lowest || member->GetHealthPct() < lowest->GetHealthPct()))
                lowest = member;
        return lowest && std::any_of(members.begin(), members.end(), [&](Player const* member)
        {
            return member->IsAlive() && member->GetHealthPct() >= lowest->GetHealthPct() + ABOVE_PCT && member->GetExactDist2d(lowest) <= CIRCLE_YD;
        });
    }

    /// Whether the guide's guard plan needs \a bot's group cooldown \a spell for a later gather, and the party does not die without it now.
    /// The party's healer that dies (\a healerFalls) keeps none for later: dead it casts neither.
    bool KeptForGuard(BotInstanceController& controller, Player const* bot, uint32 spell, std::optional<BotCooldownPlan::Pressure> const& pressure, bool healerFalls = false)
    {
        if (healerFalls || (pressure && (pressure->Dying >= BotCooldownPlan::ReserveDying || BotCooldownPlan::Overwhelmed(*pressure))))
            return false;
        std::optional<uint32> const keptMs = BotBurstOrders::GuardKeptMs(controller, bot, BotBurstPlan::Action::Spell, spell);
        return keptMs && *keptMs > BOT_COOLDOWN_GUARD_LEAD_MS && (pressure || !bot->GetGroup() || !AurasKillParty(bot->GetGroup(), bot->GetMap()));
    }

    /// The windows and tank hits of a boss whose script declares its casts (`ScriptedCastTimeline`) instead of running them from
    /// its EventMap: a declared cast a guide `raid_cooldown` rule names gives the rule's window, one at the boss's victim a tank
    /// hit. A cast the EventMap already gave a window for is left to it.
    void CollectTimelineWindows(Player* anchor, ObjectGuid party, uint32 now, Creature* boss, BotEncounter::Policy const& policy,
        std::vector<Upcoming>& windows, std::vector<BotCooldownBoard::TankHit>& tankHits)
    {
        ScriptedCastTimeline const* const timeline = dynamic_cast<ScriptedCastTimeline const*>(boss->AI());
        if (!timeline)
            return;
        std::vector<ScriptedCastTimeline::UpcomingCast> casts;
        timeline->GetUpcomingCasts(casts);
        Difficulty const difficulty = boss->GetMap()->GetDifficultyID();
        std::size_t const before = windows.size();
        for (ScriptedCastTimeline::UpcomingCast const& cast : casts)
        {
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(cast.SpellId, difficulty);
            if (!info)
                continue;
            uint32 const due = now + uint32(std::max<int64>(cast.Due.count(), 0));
            uint32 const castEnd = due + uint32(std::max<int32>(int32(info->CalcCastTime()), 0));
            uint32 const land = castEnd + uint32(cast.FirstHit.count());
            uint64 const key = (uint64(boss->GetGUID().GetCounter()) << 16) | (cast.SpellId & 0xFFFF);
            auto const rule = std::find_if(policy.RaidCooldowns.begin(), policy.RaidCooldowns.end(),
                [&](BotEncounter::RaidCooldownRule const& r) { return r.CastSpell == cast.SpellId; });
            if (rule == policy.RaidCooldowns.end())
            {
                if (cast.Kind == ScriptedCastTimeline::Target::Victim && cast.Unit.IsEmpty())
                    if (Unit* const victim = boss->GetVictim(); victim && victim->IsPlayer())
                    {
                        bool learned = false;
                        SpellInfo const* const hit = cast.HitSpellId ? sSpellMgr->GetSpellInfo(cast.HitSpellId, difficulty) : info;
                        float const damage = hit ? UnreducedHitDamage(boss, hit, victim->ToPlayer(), nullptr, learned) : 0.0f;
                        tankHits.push_back({ victim->GetGUID(), land, cast.SpellId, key, due,
                            BotCooldownPlan::DeclaredDamage(damage, cast.DamageShare, cast.Hits), true, (hit ? hit : info)->GetSchoolMask() != SPELL_SCHOOL_MASK_NORMAL });
                    }
                continue;
            }
            if (std::any_of(windows.begin(), windows.begin() + before, [&](Upcoming const& other)
                { return other.Caster == boss->GetGUID() && other.Window.DriverSpell == cast.SpellId; }))
                continue;
            Upcoming upcoming;
            upcoming.DueMs = due;
            upcoming.Caster = boss->GetGUID();
            upcoming.Window.Key = key;
            upcoming.Window.Caster = boss->GetGUID();
            upcoming.Window.Party = party;
            upcoming.Window.DriverSpell = cast.SpellId;
            // A rule's window counts from the cast's completion (`BotEncounter::RaidCooldownWindow`).
            upcoming.Window.StartMs = castEnd + rule->FromMs;
            upcoming.Window.EndMs = castEnd + rule->ToMs;
            upcoming.LandMs = BotCooldownPlan::After(upcoming.Window.StartMs, land) ? upcoming.Window.StartMs : land;
            upcoming.Window.DamageMs = int32(cast.HitInterval.count()) * int32(std::max<uint32>(cast.Hits, 1) - 1);
            Unit const* const aimed = !cast.Unit.IsEmpty() ? ObjectAccessor::GetUnit(*boss, cast.Unit)
                : cast.Kind == ScriptedCastTimeline::Target::Victim ? boss->GetVictim() : nullptr;
            Player* const weigher = HitWeigher(anchor, aimed);
            bool learned = false;
            SpellInfo const* const hit = cast.HitSpellId ? sSpellMgr->GetSpellInfo(cast.HitSpellId, difficulty) : info;
            float const damage = hit ? UnreducedHitDamage(boss, hit, weigher, nullptr, learned) : 0.0f;
            upcoming.HitSpell = hit ? hit->Id : cast.SpellId;
            upcoming.HitsMs = uint32(cast.HitInterval.count()) * (std::max<uint32>(cast.Hits, 1) - 1);
            upcoming.Unreduced = BotCooldownPlan::DeclaredDamage(damage, hit ? ScriptShareLeft(weigher, hit, cast.DamageShare,
                uint32(std::max<int64>(0, BotCooldownPlan::Diff(upcoming.LandMs, now)))) : cast.DamageShare, cast.Hits);
            upcoming.Window.Weight = std::max(1.0f, upcoming.Unreduced
                * WindowTakenShare(weigher, boss, upcoming.HitSpell, upcoming.LandMs, upcoming.HitsMs, now));
            upcoming.EveryMs = uint32(std::max<int64>(cast.Every.count(), 0));
            // A cast at some random members leaves the others as they are.
            if (cast.Kind == ScriptedCastTimeline::Target::Random && cast.Unit.IsEmpty())
                upcoming.Window.Struck = std::min(1.0f, float(std::max<uint32>(cast.Targets, 1)) / float(std::max<uint32>(LivingMembers(anchor), 1)));
            windows.push_back(upcoming);
        }
    }

    /// The share of a raid damage window's damage that is not physical: the school of its hits as the plan read them, else of the cast
    /// \a driverSpell that opens it. A spell that deals no damage itself says nothing of its hits' school: 1, not known.
    float WindowMagicShare(BotCooldownBoard const& board, ObjectGuid party, ObjectGuid boss, uint32 driverSpell, Difficulty difficulty)
    {
        uint32 hitSpell = driverSpell;
        if (auto const events = board.WindowEvents.find(party); events != board.WindowEvents.end())
            for (auto const& [key, event] : events->second)
                if (event.Boss == boss && event.Last.DriverSpell == driverSpell && event.LastSpan.HitSpell)
                    hitSpell = event.LastSpan.HitSpell;
        SpellInfo const* const hit = sSpellMgr->GetSpellInfo(hitSpell, difficulty);
        bool const deals = hit && (hit->HasEffect(SPELL_EFFECT_SCHOOL_DAMAGE) || hit->HasEffect(SPELL_EFFECT_WEAPON_PERCENT_DAMAGE)
            || hit->HasAura(SPELL_AURA_PERIODIC_DAMAGE));
        return deals && hit->GetSchoolMask() == SPELL_SCHOOL_MASK_NORMAL ? 0.0f : 1.0f;
    }

    /// One later turn of a raid damage window, not scheduled yet: the window, its span and when its event is due.
    struct LaterTurn
    {
        BotCooldownPlan::UpcomingWindow Window;
        BotCooldownBoard::UpcomingSpan Span;
    };

    /// The later turns of \a event while its boss lives (\a leftMs from \a now; `BotCooldownPlan::ExpectedRepeats`): of every pending window
    /// of a cast whose script declares how often it comes back, else of the last window at the repeat read from its due times.
    std::vector<LaterTurn> LaterTurnsOf(BotCooldownBoard::WindowEvent const& event, uint32 leftMs, uint32 now, bool slack)
    {
        std::vector<LaterTurn> out;
        auto const add = [&](BotCooldownPlan::UpcomingWindow const& window, BotCooldownBoard::UpcomingSpan const& span, uint32 everyMs)
        {
            for (BotCooldownPlan::UpcomingWindow const& turn : BotCooldownPlan::ExpectedRepeats(window, everyMs, leftMs, now, slack))
            {
                uint32 const later = turn.StartMs - window.StartMs;
                LaterTurn next{ turn, span };
                next.Span.StartMs += later;
                next.Span.EndMs += later;
                next.Span.DueMs += later;
                next.Span.LandMs += later;
                out.push_back(next);
            }
        };
        if (!event.DeclaredEveryMs)
            add(event.Last, event.LastSpan, event.Repeat.EveryMs);
        for (auto const& [window, span] : event.Pending)
            add(window, span, event.DeclaredEveryMs);
        return out;
    }

    /// The bursts of throws at random members that \a boss declares (`ScriptedCastTimeline`: two or more casts of one spell at
    /// several random players, one after another), and their later turns while the boss is expected to live (\a leftMs from now;
    /// 0: not known yet, the declared ones alone). A single cast that draws most of the members goes to \a drawn, at its hit.
    void CollectThrowWindows(Player* anchor, uint32 now, Creature* boss, uint32 leftMs, std::vector<BotCooldownBoard::ThrowWindow>& out,
        std::vector<BotCooldownBoard::ThrowWindow>& lastThrows, std::vector<BotCooldownBoard::ThrowWindow>& drawn)
    {
        ScriptedCastTimeline const* const timeline = dynamic_cast<ScriptedCastTimeline const*>(boss->AI());
        if (!timeline)
            return;
        std::vector<ScriptedCastTimeline::UpcomingCast> casts;
        timeline->GetUpcomingCasts(casts);
        std::erase_if(casts, [](ScriptedCastTimeline::UpcomingCast const& cast)
        {
            return cast.Kind != ScriptedCastTimeline::Target::Random || cast.Targets < 2 || !cast.Unit.IsEmpty();
        });
        std::stable_sort(casts.begin(), casts.end(), [](auto const& a, auto const& b) { return a.SpellId != b.SpellId ? a.SpellId < b.SpellId : a.Due < b.Due; });
        Difficulty const difficulty = boss->GetMap()->GetDifficultyID();
        for (size_t first = 0; first < casts.size();)
        {
            bool const soonest = !first || casts[first - 1].SpellId != casts[first].SpellId;
            size_t last = first;
            while (last + 1 < casts.size() && casts[last + 1].SpellId == casts[first].SpellId && casts[last + 1].Due - casts[last].Due <= BOT_THROW_BURST_GAP)
                ++last;
            ScriptedCastTimeline::UpcomingCast const& cast = casts[first];
            SpellInfo const* const hit = sSpellMgr->GetSpellInfo(cast.HitSpellId ? cast.HitSpellId : cast.SpellId, difficulty);
            uint32 const throws = uint32(last - first + 1);
            if (hit && (throws > 1 || cast.DuringCasts))
            {
                bool learned = false;
                BotCooldownBoard::ThrowWindow window;
                window.Burst = { now + uint32(std::max<int64>(cast.Due.count(), 1)), now + uint32(std::max<int64>(casts[last].Due.count(), 1)) };
                window.Caster = boss->GetGUID();
                window.Spell = cast.SpellId;
                window.HitSpell = hit->Id;
                window.Unreduced = UnreducedHitDamage(boss, hit, anchor, nullptr, learned) * float(throws);
                window.Targets = cast.Targets;
                if (throws == 1)
                {
                    lastThrows.push_back(window);
                    first = last + 1;
                    continue;
                }
                // The running channel and the next one are both declared: the next one comes only while the boss lives, and only the last
                // declared one repeats.
                window.Burst.Chance = BotCooldownPlan::DeclaredTurnChance(soonest, BotCooldownPlan::Diff(window.Burst.EndMs, now), leftMs);
                if (window.Burst.Chance <= 0.0f)
                {
                    first = last + 1;
                    continue;
                }
                out.push_back(window);
                bool const next = last + 1 == casts.size() || casts[last + 1].SpellId != cast.SpellId;
                uint32 const every = uint32(cast.Every.count());
                for (uint32 turn = 1; next && every && turn <= BotCooldownPlan::MaxExpectedRepeats; ++turn)
                {
                    BotCooldownBoard::ThrowWindow later = window;
                    later.Burst.StartMs += turn * every;
                    later.Burst.EndMs += turn * every;
                    later.Burst.Chance = BotCooldownPlan::TurnChance(BotCooldownPlan::Diff(later.Burst.EndMs, now), leftMs);
                    if (later.Burst.Chance <= 0.0f)
                        break;
                    out.push_back(later);
                }
            }
            else if (float const chance = hit ? BotDefensivePlan::DrawnChance(cast.Targets, LivingMembers(anchor)) : 0.0f; chance > 0.0f)
            {
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(cast.SpellId, difficulty);
                bool learned = false;
                BotCooldownBoard::ThrowWindow window;
                uint32 const hitMs = now + uint32(std::max<int64>(cast.Due.count() + cast.FirstHit.count() + (info ? info->CalcCastTime() : 0), 1));
                window.Burst = { hitMs, hitMs };
                window.Caster = boss->GetGUID();
                window.Spell = cast.SpellId;
                window.HitSpell = hit->Id;
                window.Unreduced = UnreducedHitDamage(boss, hit, anchor, nullptr, learned) * cast.DamageShare;
                window.Targets = cast.Targets;
                uint32 const every = uint32(cast.Every.count());
                for (uint32 turn = 0; turn <= (every ? BotCooldownPlan::MaxExpectedRepeats : 0); ++turn)
                {
                    BotCooldownBoard::ThrowWindow due = window;
                    due.Burst.StartMs += turn * every;
                    due.Burst.EndMs = due.Burst.StartMs;
                    int64 const inMs = BotCooldownPlan::Diff(due.Burst.StartMs, now);
                    due.Burst.Chance = chance * (turn ? BotCooldownPlan::TurnChance(inMs, leftMs) : BotCooldownPlan::DeclaredTurnChance(soonest, inMs, leftMs));
                    if (due.Burst.Chance <= 0.0f)
                        break;
                    drawn.push_back(due);
                }
            }
            first = last + 1;
        }
    }

    /// The upcoming raid damage windows and tank hits of the bosses engaged with \a anchor, over the whole pending
    /// EventMap of each: a pending event whose `bot_boss_event_cast` cast row (its first site that is not `other`) is a
    /// guide `raid_cooldown` rule's cast gives the rule's window after the cast; one with follow-up hit rows (`other`
    /// rows at a later site) gives a window from the cast's end, or a tank hit when the cast is at the boss's victim.
    void CollectUpcoming(Player* anchor, ObjectGuid party, uint32 now, std::vector<Upcoming>& windows,
        std::vector<BotCooldownBoard::TankHit>& tankHits)
    {
        BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(anchor);
        if (!policy)
            return;
        for (Creature* const boss : BotEncounter::EngagedBosses(anchor, *policy))
        {
            BossAI const* const ai = dynamic_cast<BossAI const*>(boss->AI());
            if (!ai)
                continue;
            std::string const script = boss->GetScriptName();
            EventMap const& events = ai->GetBossEvents();
            ScriptedCastTimeline const* const declared = dynamic_cast<ScriptedCastTimeline const*>(boss->AI());
            Difficulty const difficulty = boss->GetMap()->GetDifficultyID();
            double const damageFactor = ChallengeModeRun::GetDamageFactor(boss);
            for (EventMap::PendingEvent const& pending : events.GetPendingEvents())
            {
                if (!events.IsPhaseActive(pending.Phase))
                    continue;
                auto const* const casts = sBotHealPredict->BossEventCasts(script, pending.Id);
                if (!casts)
                    continue;
                std::vector<BotCooldownPlan::EventCast> eventCasts;
                for (BotHealPredict::BossCast const& cast : *casts)
                    eventCasts.push_back({ cast.SpellId, cast.Site, cast.Target != BotHealPredict::BossTarget::Other });
                std::optional<std::size_t> const opening = BotCooldownPlan::OpeningCast(eventCasts, declared ? declared->GetEventSpell(pending.Id) : 0);
                if (!opening)
                    continue;
                uint32 const castSpell = (*casts)[*opening].SpellId;
                uint8 const castSite = (*casts)[*opening].Site;
                BotHealPredict::BossTarget const castTarget = (*casts)[*opening].Target;
                // The follow-up hits: the `other` rows after the cast row.
                std::vector<uint32> hits;
                for (BotHealPredict::BossCast const& cast : *casts)
                    if (cast.Target == BotHealPredict::BossTarget::Other && cast.Site > castSite)
                        hits.push_back(cast.SpellId);
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(castSpell, difficulty);
                uint32 const due = now + uint32(std::max<int64>(pending.Due.count(), 0));
                uint32 const land = due + (info ? uint32(std::max<int32>(int32(info->CalcCastTime()), 0)) : 0);
                uint64 const key = (uint64(boss->GetGUID().GetCounter()) << 16) | (pending.Id & 0xFFFF);
                Upcoming upcoming;
                upcoming.DueMs = due;
                upcoming.Caster = boss->GetGUID();
                upcoming.Window.Key = key;
                upcoming.Window.Caster = boss->GetGUID();
                upcoming.Window.Party = party;
                upcoming.Window.DriverSpell = castSpell;
                auto const rule = std::find_if(policy->RaidCooldowns.begin(), policy->RaidCooldowns.end(),
                    [&](BotEncounter::RaidCooldownRule const& r) { return r.CastSpell == castSpell; });
                if (rule != policy->RaidCooldowns.end())
                {
                    upcoming.Window.StartMs = land + rule->FromMs;
                    upcoming.Window.EndMs = land + rule->ToMs;
                }
                else if (castTarget == BotHealPredict::BossTarget::Victim)
                {
                    if (Unit* const victim = boss->GetVictim(); victim && victim->IsPlayer())
                    {
                        float damage = SpellDataDamage(boss, victim->ToPlayer(), castSpell, difficulty);
                        std::set<uint32> counted{ castSpell };
                        for (uint32 const hit : hits)
                            if (counted.insert(hit).second)
                                damage += SpellDataDamage(boss, victim->ToPlayer(), hit, difficulty);
                        // An external is asked for a cast with follow-up hits; a plain one is for the tank's own mitigation.
                        tankHits.push_back({ victim->GetGUID(), land, castSpell, key, due, damage, !hits.empty(),
                            info && info->GetSchoolMask() != SPELL_SCHOOL_MASK_NORMAL });
                    }
                    continue;
                }
                else if (hits.empty())
                    continue;
                else
                {
                    upcoming.Window.StartMs = land;
                    upcoming.Window.EndMs = land + BOT_COOLDOWN_PLAN_HIT_WINDOW_MS;
                }
                upcoming.LandMs = BotCooldownPlan::After(upcoming.Window.StartMs, land) ? upcoming.Window.StartMs : land;
                // The window's weight: the expected damage on one member inside it, from the learned damage of the event's spells.
                // It is the damage before any member's passing reductions, then what those of the member it is weighed on leave.
                std::vector<BotCooldownPlan::WindowSpell> spells;
                upcoming.HitSpell = castSpell;
                float hardest = 0.0f;
                std::vector<uint32> counted;
                std::vector<uint32> eventSpells{ castSpell };
                eventSpells.insert(eventSpells.end(), hits.begin(), hits.end());
                for (uint32 const spell : eventSpells)
                {
                    if (std::find(counted.begin(), counted.end(), spell) != counted.end())
                        continue;
                    counted.push_back(spell);
                    BotCooldownPlan::WindowSpell row;
                    row.Cast = spell == castSpell;
                    float hitsPerCast = 0.0f;
                    uint32 casts = 0, hitCount = 0;
                    row.HasCast = sBotHealPredict->LearnedCast(boss->GetEntry(), spell, uint8(difficulty), damageFactor, row.Total, hitsPerCast, row.DurationMs, casts);
                    row.HasHit = sBotHealPredict->Learned(boss->GetEntry(), spell, uint8(difficulty), damageFactor, row.Average, hitCount);
                    spells.push_back(row);
                    if (float const most = std::max(row.HasCast ? row.Total : 0.0f, row.HasHit ? row.Average : 0.0f); most > hardest)
                    {
                        hardest = most;
                        upcoming.HitSpell = spell;
                        upcoming.HitsMs = row.HasCast ? uint32(row.DurationMs) : 0;
                    }
                }
                float weight = BotCooldownPlan::WindowDamage(spells, BotCooldownPlan::Diff(upcoming.Window.EndMs, upcoming.Window.StartMs) > 0
                    ? uint32(BotCooldownPlan::Diff(upcoming.Window.EndMs, upcoming.Window.StartMs)) : 0);
                Player* const weigher = HitWeigher(anchor, castTarget == BotHealPredict::BossTarget::Victim ? boss->GetVictim() : nullptr);
                // Nothing learned yet (the party's first pull of this boss): what the spells' data says.
                if (weight <= 0.0f)
                {
                    for (uint32 const spell : counted)
                        weight += SpellDataDamage(boss, weigher, spell, difficulty);
                    upcoming.HitsMs = info ? uint32(std::max<int32>(0, info->GetDuration())) : 0;
                }
                upcoming.HitsMs = std::min(upcoming.HitsMs, uint32(std::max<int64>(0, BotCooldownPlan::Diff(upcoming.Window.EndMs, upcoming.LandMs))));
                upcoming.Unreduced = std::max(weight, 1.0f);
                upcoming.Window.Weight = std::max(1.0f, upcoming.Unreduced
                    * WindowTakenShare(weigher, boss, upcoming.HitSpell, upcoming.LandMs, upcoming.HitsMs, now));
                windows.push_back(upcoming);
            }
            CollectTimelineWindows(anchor, party, now, boss, *policy, windows, tankHits);
        }
    }

    /// The healer the party's pull plan assigned to the group cooldown window of \a driverSpell starting \a startMs (game time;
    /// \a now the game time now), and its planned cooldown.
    ObjectGuid PulledPlanBot(BotInstanceController& controller, ObjectGuid party, uint32 driverSpell, uint32 startMs, uint32 now, uint32* botSpell)
    {
        uint32 const at = getMSTime() + uint32(std::max<int64>(0, BotCooldownPlan::Diff(startMs, now)));
        return BotPullPlanOrders::PlannedBot(controller, party, BotPullPlan::EntryKind::GroupCooldown, driverSpell, 0, at, botSpell);
    }

    /// Whether \a member's rotation takes a form it knows for a hit on the whole party (a row on `party_hit_ms`).
    bool TakesFormForPartyHit(Player* member)
    {
        BotRotationDsl::Program const* const program = RotationProgramOf(member);
        return program && std::ranges::any_of(program->GuardRules(BotRotationDsl::G_PartyHitMs), [&](uint32 index)
        {
            BotRotationDsl::Rule const& rule = program->Rules()[index];
            if (rule.Action.Kind != BotRotationDsl::ActionKind::Cast || !rule.Action.SpellId || !member->HasSpell(rule.Action.SpellId))
                return false;
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(rule.Action.SpellId, DIFFICULTY_NONE);
            return info && info->HasAura(SPELL_AURA_MOD_SHAPESHIFT);
        });
    }

    bool LiveEntry(BotCooldownPlan::PlanEntry const& entry)
    {
        return entry.Status == BotCooldownPlan::PlanStatus::Planned || entry.Status == BotCooldownPlan::PlanStatus::Issued;
    }

    void LogPlanEntry(Map* map, ObjectGuid party, BotCooldownPlan::PlanEntry const& entry, char const* what, uint32 now)
    {
        BotEvent("Group", "controller", "cooldown_plan").By("framework")
            .UInt("instance", map ? map->GetInstanceId() : 0).UInt("party", party.GetCounter()).Str("what", what)
            .UInt("entry", entry.Id).UInt("driver", entry.Row.DriverSpell).Int("eta_ms", BotCooldownPlan::Diff(entry.Row.StartMs, now))
            .Int("length_ms", BotCooldownPlan::Diff(entry.Row.EndMs, entry.Row.StartMs)).Real("weight", entry.Row.Weight)
            .Real("projected", entry.Row.Projected).Real("cover", entry.Row.Cover)
            .Str("bot", entry.Row.BotName).UInt("bot_guid", entry.Row.Bot.GetCounter()).UInt("spell", entry.Row.Spell)
            .Str("status", BotCooldownPlan::PlanStatusName(entry.Status)).Str("reason", entry.Reason).Emit();
    }

    /// The group cooldowns \a program casts from rows gated by `group_cooldown_claimed`, and which windows their rows answer.
    std::vector<GroupCooldownRow> GroupCooldownRowsOf(BotRotationDsl::Program const& program)
    {
        std::vector<GroupCooldownRow> out;
        for (uint32 const index : program.GuardRules(BotRotationDsl::G_GroupCooldownClaimed))
        {
            BotRotationDsl::Rule const& rule = program.Rules()[index];
            if (!rule.Action.SpellId)
                continue;
            auto it = std::find_if(out.begin(), out.end(), [&](GroupCooldownRow const& row) { return row.Spell == rule.Action.SpellId; });
            if (it == out.end())
            {
                out.push_back({ rule.Action.SpellId, false, false });
                it = std::prev(out.end());
            }
            if (ExprReferencesGate(*rule.Guard, BotRotationDsl::G_RaidCooldownWindow))
                it->Raid = true;
            if (ExprReferencesGate(*rule.Guard, BotRotationDsl::G_DeadlyCount))
                it->Deadly = true;
        }
        return out;
    }
}

std::vector<BotCooldownBoard::ThrowWindow> BotCooldownBoard::FightWindows(ObjectGuid party) const
{
    std::vector<ThrowWindow> out;
    for (auto const* const windows : { &ThrowWindows, &DrawnWindows })
        if (auto const found = windows->find(party); found != windows->end())
            out.insert(out.end(), found->second.begin(), found->second.end());
    return out;
}

float BotRotationDetail::StandingAbsorb(Unit const* member, uint32 schoolMask)
{
    float absorb = 0.0f;
    for (AuraEffect const* const effect : member->GetAuraEffectsByType(SPELL_AURA_SCHOOL_ABSORB))
        if (uint32(effect->GetMiscValue()) & schoolMask)
            absorb += float(std::max<int32>(0, effect->GetAmountAsInt()));
    return absorb;
}

float BotRotationDetail::SpanDamageOn(Unit* member, BotCooldownBoard::UpcomingSpan const& span, uint32 nowMs)
{
    Unit const* const caster = ObjectAccessor::GetUnit(*member, span.Caster);
    return caster ? span.Unreduced * WindowTakenShare(member, caster, span.HitSpell, span.LandMs, span.HitsMs, nowMs) : span.Unreduced;
}

bool BotRotationDetail::SparedBy(Player* member, BotCooldownBoard::UpcomingSpan const& span, uint32 nowMs)
{
    Group const* const group = member->GetGroup();
    int64 const inMs = BotCooldownPlan::Diff(span.LandMs, nowMs);
    if (!group || group->GetMembersCount() > MAX_GROUP_SIZE || sBotLfgMgr->IsPartyTank(member) || inMs <= 0)
        return false;
    float const maxHealth = float(std::max<uint64>(1, member->GetMaxHealth()));
    SpellInfo const* const hit = sSpellMgr->GetSpellInfo(span.HitSpell, member->GetMap()->GetDifficultyID());
    if (!hit)
        return false;
    float const damage = SpanDamageOn(member, span, nowMs);
    float const healed = damage - BotHealProjectMath::HealOverWindow(maxHealth, span.HitsMs, damage);
    float const strikeShare = StrikeShareOf(hit, span.HitsMs);
    // Hits spread over the window have no strike ahead of the heals.
    float const strike = strikeShare < 1.0f ? damage * strikeShare : healed;
    // One further off is met at full health; a strike's member may be hurt by then.
    if (inMs > int64(sBotTimeline->HorizonMs()))
        return strikeShare >= 1.0f && maxHealth - strike >= maxHealth * BOT_DEFENSIVE_SPARED_PCT / 100.0f;
    float const ticking = std::max(0.0f, member->GetHealthPct() - sBotRotationMgr->AuraLossOf(member).LowestPct) * maxHealth / 100.0f;
    float const health = float(member->GetHealth()) + StandingAbsorb(member, hit->GetSchoolMask()) - ticking;
    return health - strike >= maxHealth * BOT_DEFENSIVE_SPARED_PCT / 100.0f && health >= healed;
}

std::vector<BotDefensivePlan::FightUse> BotRotationDetail::FightPlanOf(Player* member, std::vector<BotCooldownBoard::ThrowWindow> const& windows,
    std::vector<BotCooldownBoard::UpcomingSpan> const& raid, std::vector<BotDefensivePlan::Defensive> const& defensives, uint32 nowMs, bool weighed)
{
    float const maxHealth = float(member->GetMaxHealth());
    std::vector<BotDefensivePlan::BurstWindow> bursts, raidWindows;
    for (BotCooldownBoard::ThrowWindow const& window : windows)
        if (BurstKills(member, window, nowMs))
            bursts.push_back(window.Burst);
    uint32 firstMs = 0;
    // A healer heals itself between the hits of a window: its defensives go to what kills it at once.
    bool const healer = sBotRotationMgr->IsPartyHealer(member);
    for (BotCooldownBoard::UpcomingSpan const& span : raid)
        if (SpanDamageOn(member, span, nowMs) - (healer ? BotHealProjectMath::HealBetweenHits(maxHealth, span.HitsMs, 0.0f) : 0.0f) >= maxHealth)
        {
            bool const spared = weighed && SparedBy(member, span, nowMs);
            // Hits spread over a window that the heals between them make up for kill nobody: no defensive is kept for it.
            if (spared && StrikeShareOf(sSpellMgr->GetSpellInfo(span.HitSpell, member->GetMap()->GetDifficultyID()), span.HitsMs) >= 1.0f)
                continue;
            raidWindows.push_back({ .StartMs = span.LandMs, .EndMs = span.LandMs + span.HitsMs, .Served = span.Served, .First = span.First, .Shielded = span.Shielded, .PastEnd = span.PastEnd,
                .Spared = spared });
            if (span.First)
                firstMs = span.LandMs;
        }
    // An immunity takes nothing from a hit that passes immunities.
    std::vector<BotDefensivePlan::Defensive> own = defensives;
    if (std::any_of(raid.begin(), raid.end(), [](BotCooldownBoard::UpcomingSpan const& span)
        { SpellInfo const* const hit = sSpellMgr->GetSpellInfo(span.HitSpell, DIFFICULTY_NONE); return hit && hit->HasAttribute(SPELL_ATTR0_NO_IMMUNITIES); }))
        for (BotDefensivePlan::Defensive& defensive : own)
            if (defensive.Share >= 1.0f)
                defensive.Share = 0.0f;
    return BotDefensivePlan::PlanFight(std::move(bursts), own, nowMs, BOT_DEFENSIVE_READY_LEAD_MS, std::move(raidWindows),
        TakesFormForPartyHit(member), firstMs);
}

bool BotRotationDetail::ProtectsFromMagicOnly(uint32 spell)
{
    // The aura its area gives the members inside.
    constexpr uint32 AntiMagicZone = 51052, AntiMagicZoneAura = 145629;
    SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell == AntiMagicZone ? AntiMagicZoneAura : BotDefensiveAura::Of(spell), DIFFICULTY_NONE);
    if (!info)
        return false;
    bool magic = false;
    for (SpellEffectInfo const& effect : info->GetEffects())
        if ((effect.IsAura(SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN) && effect.CalcValue() < 0) || effect.IsAura(SPELL_AURA_SCHOOL_ABSORB)
            || effect.IsAura(SPELL_AURA_SCHOOL_IMMUNITY))
        {
            if (effect.MiscValue & SPELL_SCHOOL_MASK_NORMAL)
                return false;
            magic = true;
        }
    return magic;
}

float BotRotationDetail::DefensiveShare(uint32 spell)
{
    SpellInfo const* const info = sSpellMgr->GetSpellInfo(BotDefensiveAura::Of(spell), DIFFICULTY_NONE);
    float share = 0.0f;
    // An immunity to magic takes all of it, unless the member cannot act under it (Ice Block).
    if (info && !info->HasAura(SPELL_AURA_MOD_STUN) && !info->HasAura(SPELL_AURA_MOD_PACIFY) && !info->HasAura(SPELL_AURA_MOD_PACIFY_SILENCE))
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsAura(SPELL_AURA_SCHOOL_IMMUNITY) && (effect.MiscValue & SPELL_SCHOOL_MASK_MAGIC) == SPELL_SCHOOL_MASK_MAGIC)
                return 1.0f;
    if (info)
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsAura(SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN) || effect.IsAura(SPELL_AURA_MOD_AOE_DAMAGE_AVOIDANCE)
                || effect.IsAura(SPELL_AURA_MOD_CREATURE_AOE_DAMAGE_AVOIDANCE))
                share = std::max(share, -float(effect.CalcValue()) / 100.0f);
    return std::clamp(share, 0.0f, 1.0f);
}

bool BotRotationDetail::AnswersSpellHits(SpellInfo const* info)
{
    bool narrow = false;
    for (SpellEffectInfo const& effect : info->GetEffects())
    {
        if (effect.IsAura(SPELL_AURA_MOD_AOE_DAMAGE_AVOIDANCE) || effect.IsAura(SPELL_AURA_MOD_CREATURE_AOE_DAMAGE_AVOIDANCE)
            || effect.IsAura(SPELL_AURA_MOD_DODGE_PERCENT) || effect.IsAura(SPELL_AURA_MOD_PARRY_PERCENT))
            narrow = true;
        else if (effect.IsAura(SPELL_AURA_SCHOOL_IMMUNITY) || effect.IsAura(SPELL_AURA_SCHOOL_ABSORB)
            || effect.IsAura(SPELL_AURA_MOD_ATTACKER_SPELL_HIT_CHANCE)
            || (effect.IsAura(SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN) && effect.CalcValue() < 0 && (effect.MiscValue & SPELL_SCHOOL_MASK_MAGIC)))
            return true;
    }
    return !narrow;
}

namespace
{
    /// The living \a agents' mean absorb now and the mean share their best own defensive takes from a window of \a lengthMs starting
    /// \a startMs: one that stands or is ready by then and that the member's whole-fight plan does not keep for a window after it.
    BotCooldownPlan::OwnGuard OwnGuardOf(std::vector<BotCooldownPlan::Agent> const& agents, Map* map,
        std::vector<BotCooldownBoard::ThrowWindow> const& throws, std::vector<BotCooldownBoard::UpcomingSpan> const& turns,
        uint32 startMs, uint32 lengthMs, uint32 now)
    {
        BotCooldownPlan::OwnGuard guard;
        uint32 alive = 0;
        for (BotCooldownPlan::Agent const& agent : agents)
        {
            Player* const member = agent.Alive ? ObjectAccessor::GetPlayer(map, agent.Bot) : nullptr;
            if (!member)
                continue;
            ++alive;
            for (AuraEffect const* const absorb : member->GetAuraEffectsByType(SPELL_AURA_SCHOOL_ABSORB))
                guard.Absorb += float(std::max<int32>(0, absorb->GetAmountAsInt()));
            BotRotationDsl::Program const* const program = RotationProgramOf(member);
            if (!program)
                continue;
            std::vector<BotDefensivePlan::Defensive> const defensives = OwnDefensivesOf(member, SelfDeadlySpellsOf(*program), now);
            std::vector<BotDefensivePlan::FightUse> const fight = FightPlanOf(member, throws, turns, defensives, now, false);
            float best = 0.0f;
            for (BotDefensivePlan::Defensive const& defensive : defensives)
                if (!BotCooldownPlan::After(now + defensive.ReadyInMs, startMs)
                    && !BotDefensivePlan::KeptForFight(defensive.Spell, fight, startMs, 0))
                    best = std::max(best, defensive.Share
                        * (lengthMs && defensive.DurationMs ? std::min(1.0f, float(defensive.DurationMs) / float(lengthMs)) : 1.0f));
            guard.Cover += best;
        }
        if (alive)
        {
            guard.Absorb /= float(alive);
            guard.Cover /= float(alive);
        }
        return guard;
    }

    /// One member's whole-fight plan and the share each of its own defensives takes from a party-wide hit.
    struct FightCover
    {
        std::vector<BotDefensivePlan::Defensive> Defensives;
        std::vector<BotDefensivePlan::FightUse> Uses;
    };

    /// The mean share of the window landing \a landMs that the own defensives \a fights plan for it answer. Every member that has one
    /// counts the same, however much it takes: a raid cooldown is for the members with nothing.
    float CoverAt(std::vector<FightCover> const& fights, uint32 landMs)
    {
        float cover = 0.0f;
        for (FightCover const& fight : fights)
        {
            float best = 0.0f;
            for (BotDefensivePlan::FightUse const& use : fight.Uses)
                if (std::abs(BotCooldownPlan::Diff(use.StartMs, landMs)) <= int64(BOT_COOLDOWN_PLAN_SAME_EVENT_MS))
                    for (BotDefensivePlan::Defensive const& defensive : fight.Defensives)
                        if (defensive.Spell == use.Spell)
                            best = std::max(best, defensive.MoreHealth ? defensive.Share : BOT_COOLDOWN_PLAN_ANSWERED_COVER);
            cover += best;
        }
        return fights.empty() ? 0.0f : cover / float(fights.size());
    }

    /// Whether one of \a shields is planned for the window landing \a landMs.
    bool ShieldPlannedAt(std::vector<BotDefensivePlan::GuardUse> const& shields, uint32 landMs)
    {
        return std::any_of(shields.begin(), shields.end(), [&](BotDefensivePlan::GuardUse const& shield)
            { return std::abs(BotCooldownPlan::Diff(shield.Use.StartMs, landMs)) <= int64(BOT_COOLDOWN_PLAN_SAME_EVENT_MS); });
    }
}

namespace
{
    /// The trinkets of \a party's healers that shield every member, planned over the raid damage windows \a turns and the casts that
    /// draw most of the members (`BotCooldownBoard::DrawnWindows`): each on the windows where the most members are expected to be hit with no
    /// defensive of their own, as often as it is back, the first of the raid damage windows that are alike.
    void PlanPartyShields(BotCooldownBoard& cooldowns, Map* map, ObjectGuid party, std::vector<BotCooldownPlan::Agent> const& agents,
        std::vector<BotCooldownBoard::UpcomingSpan> const& turns, uint32 now)
    {
        std::vector<BotDefensivePlan::GuardHolder> holders;
        std::vector<Player*> members;
        for (BotCooldownPlan::Agent const& agent : agents)
        {
            Player* const member = agent.Party == party && agent.Alive ? ObjectAccessor::GetPlayer(map, agent.Bot) : nullptr;
            if (!member)
                continue;
            if (!sBotLfgMgr->IsPartyTank(member))
                members.push_back(member);
            if (agent.Healer)
                if (std::optional<BotConsumables::PartyShield> const shield = BotConsumables::PartyShieldTrinket(member))
                    holders.push_back({ agent.Bot, { .Spell = shield->Spell, .ReadyInMs = shield->ReadyInMs,
                        .RecoveryMs = shield->RecoveryMs - std::min(shield->RecoveryMs, BOT_PARTY_SHIELD_FIRST_MS - BOT_PARTY_SHIELD_LAST_MS) } });
        }
        std::vector<BotDefensivePlan::GuardUse>& shields = cooldowns.PartyShields[party];
        // One that cools down past the window it was planned for was used for it.
        std::erase_if(shields, [&](BotDefensivePlan::GuardUse const& shield)
        {
            int64 const inMs = BotCooldownPlan::Diff(shield.Use.StartMs, now);
            return inMs <= 0 || inMs > int64(BOT_PARTY_SHIELD_FIRST_MS) || std::none_of(holders.begin(), holders.end(), [&](BotDefensivePlan::GuardHolder const& holder)
                { return holder.Bot == shield.Bot && int64(holder.Guard.ReadyInMs) > inMs; });
        });
        std::vector<BotCooldownBoard::ThrowWindow> const& drawn = cooldowns.DrawnWindows[party];
        if (holders.empty() || (turns.empty() && drawn.empty()) || members.empty())
            return;

        std::vector<uint32> open(turns.size(), 0);
        std::vector<uint32> openDrawn(drawn.size(), 0);
        for (Player* const member : members)
        {
            BotRotationDsl::Program const* const program = RotationProgramOf(member);
            std::vector<BotDefensivePlan::Defensive> const defensives = program
                ? OwnDefensivesOf(member, SelfDeadlySpellsOf(*program), now) : std::vector<BotDefensivePlan::Defensive>();
            std::vector<BotDefensivePlan::FightUse> const fight = FightPlanOf(member, cooldowns.FightWindows(party), turns, defensives, now, false);
            for (std::size_t i = 0; i < turns.size(); ++i)
                if (SpanDamageOn(member, turns[i], now) >= float(member->GetMaxHealth())
                    && std::none_of(defensives.begin(), defensives.end(), [&](BotDefensivePlan::Defensive const& defensive)
                    {
                        return !defensive.MoreHealth && ((defensive.StandsUntilMs && !BotCooldownPlan::After(turns[i].LandMs, defensive.StandsUntilMs))
                            || std::any_of(fight.begin(), fight.end(), [&](BotDefensivePlan::FightUse const& use)
                                { return use.Spell == defensive.Spell && use.StartMs == turns[i].LandMs; }));
                    }))
                    ++open[i];
            for (std::size_t i = 0; i < drawn.size(); ++i)
                if (BurstKills(member, drawn[i], now)
                    && std::none_of(defensives.begin(), defensives.end(), [&](BotDefensivePlan::Defensive const& defensive)
                        { return defensive.StandsUntilMs && !BotCooldownPlan::After(drawn[i].Burst.StartMs, defensive.StandsUntilMs); })
                    && std::none_of(fight.begin(), fight.end(), [&](BotDefensivePlan::FightUse const& use) { return use.StartMs == drawn[i].Burst.StartMs; }))
                    ++openDrawn[i];
        }
        std::vector<BotDefensivePlan::BurstWindow> windows;
        for (std::size_t i = 0; i < turns.size(); ++i)
            if (open[i] && !turns[i].PastEnd && !ShieldPlannedAt(shields, turns[i].LandMs))
                windows.push_back({ turns[i].LandMs, turns[i].LandMs + turns[i].HitsMs,
                    BotDefensivePlan::ShieldWorth(open[i], uint32(members.size()), turns[i].First ? BOT_PARTY_SHIELD_FIRST_WINDOW : 1.0f, uint32(i)) });
        for (std::size_t i = 0; i < drawn.size(); ++i)
            if (openDrawn[i] && !ShieldPlannedAt(shields, drawn[i].Burst.StartMs))
                windows.push_back({ drawn[i].Burst.StartMs, drawn[i].Burst.EndMs, float(openDrawn[i]) / float(members.size()) * drawn[i].Burst.Chance });
        for (BotDefensivePlan::GuardUse const& use : BotDefensivePlan::PlanGuards(std::move(windows), holders, now, BOT_PARTY_SHIELD_LAST_MS))
            shields.push_back(use);
    }

    /// The cooldowns against magic alone (Anti-Magic Zone) on the bursts of magic throws that kill a member every throw hits: planned over
    /// the fight, ordered as the burst begins, and kept from any other use that would leave them recovering then.
    void PlanPartyGuards(BotCooldownBoard& cooldowns, BotCooldownPlan::Lane const& lane, Map* map, ObjectGuid party, float leastMax, uint32 now,
        BotCooldownPlan::Snapshot& snapshot, std::vector<BotCooldownPlan::Order>& planned)
    {
        std::vector<BotDefensivePlan::BurstWindow> bursts;
        std::map<uint32, uint32> drivers;       // a burst's start -> its cast
        for (BotCooldownBoard::ThrowWindow const& window : cooldowns.ThrowWindows[party])
            if (SpellInfo const* const hit = sSpellMgr->GetSpellInfo(window.HitSpell, map->GetDifficultyID());
                hit && hit->GetSchoolMask() != SPELL_SCHOOL_MASK_NORMAL && BotDefensivePlan::BurstNeedsGuard(window.Unreduced, leastMax))
            {
                bursts.push_back(window.Burst);
                drivers[window.Burst.StartMs] = window.Spell;
            }

        std::vector<BotCooldownBoard::GuardOrder>& orders = cooldowns.GuardOrders[party];
        std::erase_if(orders, [&](BotCooldownBoard::GuardOrder const& guard)
        {
            return !BotCooldownPlan::After(guard.Guard.EndMs, now);
        });
        // The throws left of a burst whose guard is out are that guard's.
        std::erase_if(bursts, [&](BotDefensivePlan::BurstWindow const& burst)
        {
            return std::any_of(orders.begin(), orders.end(), [&](BotCooldownBoard::GuardOrder const& guard)
                { return !BotCooldownPlan::After(burst.StartMs, guard.Guard.EndMs); });
        });

        std::vector<BotDefensivePlan::GuardHolder> holders;
        for (BotCooldownPlan::Agent const& agent : snapshot.Agents)
            if (agent.Party == party && agent.Alive)
                for (BotCooldownPlan::Cooldown const& cooldown : agent.Cooldowns)
                    if (cooldown.MagicOnly)
                        holders.push_back({ agent.Bot, { .Spell = cooldown.Spell, .ReadyInMs = cooldown.ReadyInMs, .DurationMs = cooldown.EffectMs, .RecoveryMs = cooldown.RecoveryMs } });
        std::vector<BotDefensivePlan::GuardUse>& guards = cooldowns.Guards[party];
        guards = BotDefensivePlan::PlanGuards(std::move(bursts), holders, now, BOT_COOLDOWN_GUARD_LEAD_MS);

        for (BotCooldownPlan::Agent& agent : snapshot.Agents)
        {
            if (agent.Party != party)
                continue;
            for (BotCooldownPlan::Cooldown& cooldown : agent.Cooldowns)
            {
                if (!cooldown.MagicOnly || cooldown.ReadyInMs)
                    continue;
                auto const due = std::find_if(guards.begin(), guards.end(), [&](BotDefensivePlan::GuardUse const& guard)
                {
                    return guard.Bot == agent.Bot && guard.Use.Spell == cooldown.Spell && !BotCooldownPlan::After(guard.Use.StartMs, now + BOT_COOLDOWN_GUARD_LEAD_MS);
                });
                if (due == guards.end())
                {
                    cooldown.Reserved = cooldown.Reserved || BotDefensivePlan::GuardKept(guards, agent.Bot, cooldown.Spell, now, BOT_COOLDOWN_GUARD_LEAD_MS);
                    continue;
                }
                cooldown.Reserved = true;
                if (!agent.CanAct || std::any_of(lane.Orders().begin(), lane.Orders().end(), [&](BotCooldownPlan::Order const& order)
                    { return order.Bot == agent.Bot && order.Why != BotCooldownPlan::Reason::Own && BotCooldownPlan::IsUnfired(order.State); }))
                    continue;
                BotCooldownBoard::GuardOrder guard{ (uint64(1) << 61) | (uint64(map->GetInstanceId()) << 32) | ++cooldowns.NextPlanEntry, *due, drivers[due->Use.StartMs] };
                BotCooldownPlan::Order order;
                order.Kind = BotCooldownPlan::OrderKind::GroupCooldown;
                order.Party = party;
                order.Bot = agent.Bot;
                order.BotName = agent.Name;
                order.Spell = cooldown.Spell;
                order.Cooldown.EffectMs = cooldown.EffectMs;
                order.Cooldown.WindowKey = guard.Key;
                order.Cooldown.Window = BotCooldownPlan::WindowKind::RaidCooldown;
                order.Cooldown.DriverSpell = guard.DriverSpell;
                order.Cooldown.WindowStartMs = due->Use.StartMs;
                order.Cooldown.WindowEndMs = due->EndMs;
                planned.push_back(std::move(order));
                orders.push_back(guard);
                BotEvent("Group", "controller", "cooldown_plan").By("framework").UInt("instance", map->GetInstanceId())
                    .UInt("party", party.GetCounter()).Str("what", "guard_issued").UInt("driver", guard.DriverSpell)
                    .Int("eta_ms", BotCooldownPlan::Diff(due->Use.StartMs, now)).Int("length_ms", BotCooldownPlan::Diff(due->EndMs, due->Use.StartMs))
                    .Str("bot", agent.Name).UInt("bot_guid", agent.Bot.GetCounter()).UInt("spell", cooldown.Spell).Emit();
            }
        }
        // Its window stays open for its order while that is open or was cast; one that failed leaves the burst to the members' own defensives.
        for (BotCooldownBoard::GuardOrder const& guard : orders)
        {
            bool failed = false;
            for (BotCooldownPlan::Order const& order : lane.Orders())
                if (order.Cooldown.WindowKey == guard.Key && !order.Cooldown.FiredMs && !BotCooldownPlan::IsOpen(order.State))
                    failed = true;
            if (failed)
                continue;
            BotCooldownPlan::Window window;
            window.Key = guard.Key;
            window.Party = party;
            window.Kind = BotCooldownPlan::WindowKind::RaidCooldown;
            window.DriverSpell = guard.DriverSpell;
            window.StartMs = guard.Guard.Use.StartMs - BOT_COOLDOWN_GUARD_LEAD_MS;
            window.EndMs = guard.Guard.EndMs;
            snapshot.Windows.push_back(window);
        }
    }
}

void BotRotationMgr::PlanCooldownOrders(BotInstanceController& controller, Map* map)
{
    BotPerf::Scope const perfScope(BotPerf::Id::CooldownPlan);
    BotCooldownBoard& cooldowns = controller.CooldownBoard();
    BotCooldownPlan::Lane board = controller.CooldownLane();
    BotCooldownPlan::Config const config;
    uint32 const now = GameTime::GetGameTimeMS();
    BotCooldownPlan::Snapshot snapshot;
    snapshot.NowMs = now;
    std::map<ObjectGuid, std::vector<Upcoming>> upcomingByParty;   // the engaged parties' upcoming windows
    std::map<ObjectGuid, std::vector<BotCooldownBoard::TankHit>> tankHitsByParty;
    struct PartyHealth { float MeanPct = 100.0f; float MeanHealth = 0.0f; float MeanMax = 0.0f; float LeastMax = 0.0f; float Lasting = 0.0f; float LowPct = 100.0f; uint32 Alive = 0; double OwnHealing = 0.0; };
    std::map<ObjectGuid, PartyHealth> healthByParty;    // the living members' health

    if (sBotTimeline->GroupCooldown())
    {
        for (ObjectGuid const& groupGuid : controller.RunGroups())
        {
            Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
            if (!group)
                continue;
            std::vector<Player*> members;
            Player* anchor = nullptr;
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource())
                    if (member->IsInWorld() && member->GetMap() == map && sBotMgr->IsBotLoggedIn(member->GetGUID()))
                    {
                        members.push_back(member);
                        if (!anchor && member->IsAlive() && member->IsInCombat())
                            anchor = member;
                    }
            if (members.empty())
                continue;
            snapshot.Parties.push_back(groupGuid);

            // The party's windows open now: the engaged encounter's raid damage events (read from a member within reach of
            // the engaged boss: the last one that was, else the first found) and the group-deadly window.
            Player* policyAnchor = nullptr;
            if (anchor)
            {
                auto const cached = cooldowns.PolicyAnchor.find(groupGuid);
                for (Player* const member : members)
                    if (cached != cooldowns.PolicyAnchor.end() && member->GetGUID() == cached->second && member->IsAlive()
                        && member->IsInCombat() && BotEncounter::ActivePolicy(member))
                        policyAnchor = member;
                auto const nextScan = cooldowns.PolicyScanMs.find(groupGuid);
                if (!policyAnchor && (nextScan == cooldowns.PolicyScanMs.end() || !BotCooldownPlan::After(nextScan->second, now)))
                {
                    for (Player* const member : members)
                        if (member->IsAlive() && member->IsInCombat() && BotEncounter::ActivePolicy(member))
                        {
                            policyAnchor = member;
                            break;
                        }
                    cooldowns.PolicyScanMs[groupGuid] = now + BOT_COOLDOWN_POLICY_SCAN_MS;
                }
                if (policyAnchor)
                    cooldowns.PolicyAnchor[groupGuid] = policyAnchor->GetGUID();
            }
            if (policyAnchor)
            {
                upcomingByParty[groupGuid];
                CollectUpcoming(policyAnchor, groupGuid, now, upcomingByParty[groupGuid], tankHitsByParty[groupGuid]);
                for (BotEncounter::OpenRaidCooldown const& open : BotEncounter::RaidCooldownWindows(policyAnchor))
                {
                    // A window the sequence plan holds is answered by its planned order.
                    auto const& sequence = cooldowns.Sequence[groupGuid];
                    if (BotCooldownPlan::AnsweredByPlan(sequence, open.Boss, open.StartMs, BOT_COOLDOWN_PLAN_SAME_EVENT_MS))
                        continue;
                    // A window met at full health takes no raid cooldown.
                    if (auto const spans = cooldowns.FreshSpans.find(groupGuid); spans != cooldowns.FreshSpans.end()
                        && std::any_of(spans->second.begin(), spans->second.end(), [&](std::pair<uint32, uint32> const& span)
                        {
                            return std::abs(BotCooldownPlan::Diff(span.first, open.StartMs)) <= int64(BOT_COOLDOWN_PLAN_SAME_EVENT_MS);
                        }))
                        continue;
                    // A cast at some members only is answered before it lands, by a planned order: open, its hit has fallen.
                    if (auto const events = cooldowns.WindowEvents.find(groupGuid); events != cooldowns.WindowEvents.end()
                        && std::any_of(events->second.begin(), events->second.end(), [&](std::pair<uint64 const, BotCooldownBoard::WindowEvent> const& event)
                        {
                            return event.second.Boss == open.Boss && event.second.Last.DriverSpell == open.CastSpell && event.second.Last.Struck < 1.0f;
                        }))
                        continue;
                    BotCooldownPlan::Window window;
                    window.Key = (uint64(open.CastMs) << 24) | (open.CastSpell & 0xFFFFFF);
                    window.Party = groupGuid;
                    window.Kind = BotCooldownPlan::WindowKind::RaidCooldown;
                    window.DriverSpell = open.CastSpell;
                    window.StartMs = open.StartMs;
                    window.EndMs = open.EndMs;
                    window.MagicShare = WindowMagicShare(cooldowns, groupGuid, open.Boss, open.CastSpell, map->GetDifficultyID());
                    snapshot.Windows.push_back(window);
                }
            }
            // A boss's hit on one marked member that kills it with everything it has standing takes a group cooldown it outlives the hit under,
            // one held for a later window too.
            std::vector<BotCooldownPlan::PartyStrike>& marked = cooldowns.MarkedHits[groupGuid];
            std::erase_if(marked, [&](BotCooldownPlan::PartyStrike const& hit) { return !BotCooldownPlan::After(hit.EndMs, now); });
            if (policyAnchor)
                for (Player* const member : members)
                {
                    if (!member->IsAlive() || sBotLfgMgr->IsPartyTank(member))
                        continue;
                    for (BotDefensivePlan::DeclaredHit const& hit : DeclaredRandomHits(member))
                    {
                        if (!hit.Own || hit.InMs > BOT_COOLDOWN_STRIKE_LEAD_MS)
                            continue;
                        SpellInfo const* const info = sSpellMgr->GetSpellInfo(hit.Spell, map->GetDifficultyID());
                        float const absorbPct = StandingAbsorb(member, info ? info->GetSchoolMask() : uint32(SPELL_SCHOOL_MASK_ALL)) * 100.0f
                            / float(std::max<uint64>(1, member->GetMaxHealth()));
                        BotCooldownPlan::Window window;
                        for (Player* const caster : members)
                            if (uint32 const spec = caster->IsAlive() ? GetRotationSpec(caster) : 0)
                                if (BotRotationDsl::Program const* const program = ResolveRotationProgram(caster, spec))
                                    for (GroupCooldownRow const& row : GroupCooldownRowsOf(*program))
                                        if (caster->HasSpell(row.Spell) && BotCooldownPlan::SavesMarked(member->GetHealthPct(), absorbPct, hit.Pct, hit.MeanPct,
                                            GroupGuardOf(caster, member, row.Spell, hit.Physical)))
                                            window.Savers.emplace_back(caster->GetGUID(), row.Spell);
                        if (window.Savers.empty())
                            continue;
                        uint32 const landMs = now + hit.InMs;
                        BotCooldownPlan::NoteStrike(marked, member->GetGUID(), hit.Spell, landMs, landMs + BOT_COOLDOWN_STRIKE_LEAD_MS);
                        auto const strike = std::find_if(marked.begin(), marked.end(), [&](BotCooldownPlan::PartyStrike const& noted)
                            { return noted.Caster == member->GetGUID() && noted.Spell == hit.Spell; });
                        window.Key = strike->Key();
                        window.Party = groupGuid;
                        window.Kind = BotCooldownPlan::WindowKind::GroupDeadly;
                        window.DriverSpell = hit.Spell;
                        window.StartMs = strike->LandMs;
                        window.EndMs = strike->EndMs;
                        window.Strike = true;
                        window.Marked = true;
                        window.MagicShare = hit.Physical ? 0.0f : 1.0f;
                        snapshot.Windows.push_back(std::move(window));
                    }
                }
            // A projection of a gather whose damage has not landed opens no window.
            std::optional<BotCooldownPlan::Pressure> const pressure = GatherPressure(group, map);
            // A hit on the whole party does, once a member falls under it whatever its healer casts: it gets one group cooldown. One that all outlive by
            // their healing gets none, the cooldown is there for the next.
            bool struck = false;
            bool strikeAhead = false;
            std::vector<BotCooldownPlan::PartyStrike>& strikes = cooldowns.Strikes[groupGuid];
            std::erase_if(strikes, [&](BotCooldownPlan::PartyStrike const& strike)
            {
                Creature const* const caster = map->GetCreature(strike.Caster);
                return !pressure || !caster || !caster->IsAlive() || !caster->IsInCombat();
            });
            if (pressure && anchor)
            {
                for (BotTimeline::PartyHit const& hit : PartyHits(anchor, BOT_COOLDOWN_STRIKE_PCT))
                    if (hit.Casting && hit.Caster.IsCreature())
                        BotCooldownPlan::NoteStrike(strikes, hit.Caster, hit.SpellId, now + hit.InMs, now + hit.EndInMs);
                bool const falls = !strikes.empty() && (BotCooldownPlan::NeedsSecond(*pressure) || FallsPastHealing(controller, groupGuid, map));
                for (BotCooldownPlan::PartyStrike& strike : strikes)
                    if (bool const due = strike.Due(now, BOT_COOLDOWN_STRIKE_LEAD_MS); due && (strike.Fells || falls))
                    {
                        strike.Fells = true;
                        BotCooldownPlan::Window window;
                        window.Key = strike.Key();
                        window.Party = groupGuid;
                        window.Kind = BotCooldownPlan::WindowKind::GroupDeadly;
                        window.DriverSpell = strike.Spell;
                        window.StartMs = strike.LandMs;
                        window.EndMs = strike.EndMs;
                        window.Strike = true;
                        SpellInfo const* const hit = sSpellMgr->GetSpellInfo(strike.Spell, map->GetDifficultyID());
                        window.MagicShare = hit && hit->GetSchoolMask() == SPELL_SCHOOL_MASK_NORMAL ? 0.0f : 1.0f;
                        snapshot.Windows.push_back(window);
                        struck = true;
                    }
                    else if (due || strike.Ahead(now, BOT_COOLDOWN_STRIKE_LEAD_MS))
                        strikeAhead = true;
            }
            bool const killed = anchor && !pressure && AurasKillParty(group, map);
            bool const reached = killed || (anchor && TimelineDeadlyCount(anchor) >= sBotTimeline->GroupCooldownMembers()
                && (!pressure || BotCooldownPlan::DamageLanded(*pressure)));
            if (reached)
            {
                cooldowns.DeadlyLastMs[groupGuid] = now;
                cooldowns.DeadlySince.try_emplace(groupGuid, now);
            }
            else if (auto const last = cooldowns.DeadlyLastMs.find(groupGuid);
                last != cooldowns.DeadlyLastMs.end() && BotCooldownPlan::Diff(now, last->second) >= int64(BOT_COOLDOWN_DEADLY_HOLD_MS))
            {
                cooldowns.DeadlyLastMs.erase(last);
                cooldowns.DeadlySince.erase(groupGuid);
            }
            {
                PartyHealth health;
                uint32 alive = 0;
                float pct = 0.0f, hp = 0.0f, max = 0.0f, lasting = 0.0f;
                for (Player* const member : members)
                    if (member->IsAlive())
                    {
                        ++alive;
                        pct += member->GetHealthPct();
                        hp += float(member->GetHealth());
                        max += float(member->GetMaxHealth());
                        health.LeastMax = alive == 1 ? float(member->GetMaxHealth()) : std::min(health.LeastMax, float(member->GetMaxHealth()));
                        // A member at or under the floor that outlives what is on it does not die now.
                        health.LowPct = std::min(health.LowPct, DiesNow(member) ? member->GetHealthPct()
                            : std::max(member->GetHealthPct(), BOT_COOLDOWN_DIE_NOW_PCT + 1.0f));
                        lasting += AuraLossOf(member).LossPct / 100.0f * float(member->GetMaxHealth());
                    }
                if (alive)
                {
                    health.MeanPct = pct / float(alive);
                    health.MeanHealth = hp / float(alive);
                    health.MeanMax = max / float(alive);
                    health.Lasting = lasting / float(alive);
                }
                health.Alive = alive;
                health.OwnHealing = BotGatherCapacity::OthersOwnHealing(controller, groupGuid, members);
                healthByParty[groupGuid] = health;
            }
            auto const& guardSequence = cooldowns.Sequence[groupGuid];
            bool const plannedSoon = std::any_of(guardSequence.begin(), guardSequence.end(), [&](BotCooldownPlan::PlanEntry const& entry)
            {
                return LiveEntry(entry) && !BotCooldownPlan::After(entry.Row.StartMs, now + BOT_COOLDOWN_PLAN_LEAD_MS)
                    && BotCooldownPlan::After(entry.Row.EndMs, now);
            });
            auto const freshSpans = cooldowns.FreshSpans.find(groupGuid);
            bool const freshHeld = !killed && freshSpans != cooldowns.FreshSpans.end()
                && BotCooldownPlan::ReactiveHeld(freshSpans->second, healthByParty[groupGuid].LowPct, BOT_COOLDOWN_DIE_NOW_PCT, now);
            if (auto const since = cooldowns.DeadlySince.find(groupGuid); !plannedSoon && !freshHeld && since != cooldowns.DeadlySince.end())
            {
                BotCooldownPlan::Window window;
                window.Key = uint64(since->second) << 24;
                window.Party = groupGuid;
                window.Kind = BotCooldownPlan::WindowKind::GroupDeadly;
                window.StartMs = since->second;
                window.EndMs = cooldowns.DeadlyLastMs[groupGuid] + BOT_COOLDOWN_DEADLY_HOLD_MS;
                window.Overwhelmed = pressure && BotCooldownPlan::Overwhelmed(*pressure);
                window.MagicShare = anchor ? PartyMagicShare(anchor, sBotTimeline->HorizonMs()) : 1.0f;
                window.Uneven = killed && LinkLiftsLowest(members);
                snapshot.Windows.push_back(window);
            }
            uint32 readyCooldowns = 0;
            for (Player* const member : members)
            {
                BotCooldownPlan::Agent agent;
                agent.Bot = member->GetGUID();
                agent.Name = member->GetName();
                agent.Party = groupGuid;
                agent.Healer = IsPartyHealer(member);
                agent.Alive = member->IsAlive();
                agent.CanAct = !member->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING)
                    && !member->HasAuraType(SPELL_AURA_MOD_SILENCE);
                uint32 const spec = GetRotationSpec(member);
                BotRotationDsl::Program const* const program = spec ? ResolveRotationProgram(member, spec) : nullptr;
                if (program)
                    for (GroupCooldownRow const& row : GroupCooldownRowsOf(*program))
                    {
                        SpellInfo const* const info = sSpellMgr->GetSpellInfo(row.Spell, DIFFICULTY_NONE);
                        if (!info || !member->HasSpell(row.Spell))
                            continue;
                        BotCooldownPlan::Cooldown cooldown;
                        cooldown.Spell = row.Spell;
                        cooldown.Raid = row.Raid;
                        cooldown.Deadly = row.Deadly;
                        cooldown.MagicOnly = ProtectsFromMagicOnly(row.Spell);
                        cooldown.Evens = row.Spell == SPELL_SPIRIT_LINK_TOTEM;
                        cooldown.RecoveryMs = RecoveryMsOf(info, member);
                        cooldown.EffectMs = EffectMsOf(info);
                        cooldown.ReadyInMs = BotRotationDetail::ReadyInMs(member, info);
                        // The guide's guard step keeps its spell for its own gather, unless a member falls under a hit on the whole party now.
                        if (!cooldown.ReadyInMs && !struck && KeptForGuard(controller, member, row.Spell, pressure))
                            continue;
                        cooldown.Reserved = !cooldown.ReadyInMs && pressure && BotCooldownPlan::KeptInReserve(board, agent.Bot, *pressure, now);
                        if (!cooldown.ReadyInMs && cooldown.Deadly && agent.Alive)
                            ++readyCooldowns;
                        agent.Cooldowns.push_back(cooldown);
                    }
                snapshot.Agents.push_back(std::move(agent));
            }
            cooldowns.LastKept.erase(groupGuid);
            if (pressure && (BotCooldownPlan::KeepsLast(readyCooldowns, !strikes.empty(), *pressure)
                || (strikeAhead && !BotCooldownPlan::NeedsSecond(*pressure))))
            {
                if (!struck)
                    cooldowns.LastKept.insert(groupGuid);
                std::erase_if(snapshot.Windows, [&](BotCooldownPlan::Window const& window)
                    { return window.Party == groupGuid && window.Kind == BotCooldownPlan::WindowKind::GroupDeadly && !window.Strike; });
            }
            else if (pressure && BotCooldownPlan::NeedsSecond(*pressure))
                for (BotCooldownPlan::Window& window : snapshot.Windows)
                    if (window.Party == groupGuid && window.Strike)
                        window.Overwhelmed = true;
        }
    }

    // The sequence plan: each engaged party's upcoming raid damage windows get one planned raid cooldown each, planned
    // at the pull, again when a window appears, moves or goes, a planned healer dies or spends its cooldown off the
    // plan; the planned order is issued shortly before its window.
    std::vector<BotCooldownPlan::Order> planned;
    for (ObjectGuid const& party : snapshot.Parties)
    {
        std::vector<BotCooldownPlan::PlanEntry>& sequence = cooldowns.Sequence[party];
        auto const engaged = upcomingByParty.find(party);
        if (engaged == upcomingByParty.end())
        {
            for (BotCooldownPlan::PlanEntry& entry : sequence)
                if (LiveEntry(entry))
                {
                    entry.Status = BotCooldownPlan::PlanStatus::Cancelled;
                    entry.Reason = "pull_end";
                    LogPlanEntry(map, party, entry, "outcome", now);
                }
            sequence.clear();
            cooldowns.Considered.erase(party);
            cooldowns.UpcomingSpans.erase(party);
            cooldowns.ThrowWindows.erase(party);
            cooldowns.DrawnWindows.erase(party);
            cooldowns.Guards.erase(party);
            cooldowns.GuardOrders.erase(party);
            cooldowns.PartyShields.erase(party);
            cooldowns.OpenHits.erase(party);
            cooldowns.LastThrows.erase(party);
            cooldowns.BurstUntilMs.erase(party);
            cooldowns.RaidTurns.erase(party);
            cooldowns.PlanHealthPct.erase(party);
            cooldowns.WindowEvents.erase(party);
            cooldowns.Later.erase(party);
            cooldowns.HealPerMemberSec.erase(party);
            cooldowns.FirstWindowMs.erase(party);
            cooldowns.FreshSpans.erase(party);
            cooldowns.TankHits.erase(party);
            cooldowns.TankHitsLogged.erase(party);
            cooldowns.LastPending.erase(party);
            cooldowns.Running.erase(party);
            continue;
        }
        std::vector<Upcoming> const& upcoming = engaged->second;
        std::vector<BotCooldownPlan::DueWindow>& running = cooldowns.Running[party];
        {
            std::vector<BotCooldownPlan::DueWindow> pendingNow;
            for (Upcoming const& seen : upcoming)
                pendingNow.push_back({ seen.Window, seen.DueMs });
            BotCooldownPlan::KeepRunning(running, cooldowns.LastPending[party], pendingNow, now, BOT_COOLDOWN_PLAN_LEAD_MS, BOT_COOLDOWN_PLAN_SAME_EVENT_MS);
            cooldowns.LastPending[party] = std::move(pendingNow);
        }
        std::vector<BotCooldownBoard::TankHit>& tankHits = tankHitsByParty[party];
        BotDefensivePlan::KeepLandingHits(tankHits, cooldowns.TankHits[party], now, BOT_COOLDOWN_PLAN_SAME_EVENT_MS);
        cooldowns.TankHits[party] = tankHits;
        for (BotCooldownBoard::TankHit const& hit : tankHits)
        {
            if (!hit.AskExternal)
                continue;
            auto& logged = cooldowns.TankHitsLogged[party];
            uint64 const id = hit.Key ^ (uint64(hit.LandMs / 1000) << 40);
            if (std::find(logged.begin(), logged.end(), id) != logged.end())
                continue;
            logged.push_back(id);
            BotEvent("Group", "controller", "external_plan").By("framework").UInt("instance", map->GetInstanceId())
                .UInt("party", party.GetCounter()).UInt("spell", hit.Spell).UInt("member_guid", hit.Member.GetCounter())
                .Int("eta_ms", BotCooldownPlan::Diff(hit.LandMs, now)).Emit();
        }
        auto& windowEvents = cooldowns.WindowEvents[party];
        std::set<uint64> pending;
        for (Upcoming const& seen : upcoming)
        {
            BotCooldownBoard::WindowEvent& event = windowEvents[seen.Window.Key];
            if (pending.insert(seen.Window.Key).second)
                event.Pending.clear();
            BotCooldownPlan::NoteEventDue(event.Repeat, seen.DueMs, now, BOT_COOLDOWN_PLAN_SAME_EVENT_MS);
            event.Last = seen.Window;
            event.LastSpan = { seen.Window.StartMs, seen.Window.EndMs, seen.Window.Weight, false, seen.DueMs, seen.LandMs,
                seen.Window.DriverSpell, seen.Caster, seen.Unreduced, seen.HitSpell, seen.HitsMs };
            event.DeclaredEveryMs = seen.EveryMs;
            if (seen.EveryMs)
                event.Pending.emplace_back(event.Last, event.LastSpan);
            if (event.Boss != seen.Caster)
            {
                event.Boss = seen.Caster;
                event.SinceMs = now;
                Creature const* const boss = map->GetCreature(seen.Caster);
                event.BossHealth = boss ? boss->GetHealth() : 0;
            }
        }
        {
            auto& throws = cooldowns.ThrowWindows[party];
            throws.clear();
            auto& lastThrows = cooldowns.LastThrows[party];
            lastThrows.clear();
            auto& drawn = cooldowns.DrawnWindows[party];
            drawn.clear();
            std::set<ObjectGuid> bosses;
            if (Player* const anchor = ObjectAccessor::GetPlayer(map, cooldowns.PolicyAnchor[party]))
            {
                for (auto const& [eventKey, event] : windowEvents)
                    if (Creature* const boss = map->GetCreature(event.Boss); boss && boss->IsAlive() && bosses.insert(event.Boss).second)
                        CollectThrowWindows(anchor, now, boss, BotCooldownPlan::FightLeftMs(boss->GetHealth(),
                            event.BossHealth > boss->GetHealth() ? event.BossHealth - boss->GetHealth() : 0,
                            uint32(std::max<int64>(0, BotCooldownPlan::Diff(now, event.SinceMs))), BOT_COOLDOWN_FIGHT_SETTLE_MS), throws, lastThrows, drawn);
                // A boss with no raid damage window throws too: its health was not watched, so the declared bursts alone.
                if (BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(anchor))
                    for (Creature* const boss : BotEncounter::EngagedBosses(anchor, *policy))
                        if (boss->IsAlive() && bosses.insert(boss->GetGUID()).second)
                            CollectThrowWindows(anchor, now, boss, 0, throws, lastThrows, drawn);
            }
            std::vector<BotDefensivePlan::BurstWindow> bursts;
            for (BotCooldownBoard::ThrowWindow const& window : throws)
                bursts.push_back(window.Burst);
            uint32& until = cooldowns.BurstUntilMs[party];
            until = BotDefensivePlan::BurstUntilMs(bursts, until, now, BOT_THROW_BURST_LEAD_MS, BOT_THROW_FLIGHT_MS);
        }
        // The time a boss has left at the rate it lost health so far; while it is not known the fight lasts some turns more, so the
        // next window does not take every cooldown.
        auto const leftMsOf = [&](BotCooldownBoard::WindowEvent const& event, Creature const* boss)
        {
            uint32 const left = BotCooldownPlan::FightLeftMs(boss->GetHealth(),
                event.BossHealth > boss->GetHealth() ? event.BossHealth - boss->GetHealth() : 0,
                uint32(std::max<int64>(0, BotCooldownPlan::Diff(now, event.SinceMs))), BOT_COOLDOWN_FIGHT_SETTLE_MS);
            uint32 const every = event.DeclaredEveryMs ? event.DeclaredEveryMs : event.Repeat.EveryMs;
            return left || !every ? left
                : uint32(std::max<int64>(0, BotCooldownPlan::Diff(event.Last.EndMs, now)))
                    + BOT_COOLDOWN_PLAN_UNKNOWN_TURNS * every / uint32(std::max<std::size_t>(event.Pending.size(), 1));
        };
        auto& turns = cooldowns.RaidTurns[party];
        turns.clear();
        for (auto const& [eventKey, event] : windowEvents)
        {
            Creature const* const boss = map->GetCreature(event.Boss);
            // A window that strikes some of the members only is no turn of the whole party.
            if (!boss || !boss->IsAlive() || event.Last.Struck < 1.0f)
                continue;
            if (event.Pending.empty() && BotCooldownPlan::After(event.LastSpan.LandMs, now))
                turns.push_back(event.LastSpan);
            for (auto const& [window, span] : event.Pending)
                if (BotCooldownPlan::After(span.LandMs, now))
                    turns.push_back(span);
            for (LaterTurn const& next : LaterTurnsOf(event, leftMsOf(event, boss), now, true))
                if (BotCooldownPlan::After(next.Span.StartMs, now))
                {
                    turns.push_back(next.Span);
                    turns.back().PastEnd = next.Window.PastEnd;
                }
        }
        // The boss schedules an event's next turn as its cast begins: the turn being cast is still to land, and the members' own
        // defensives planned for it are not free for the next one.
        if (auto const spans = cooldowns.UpcomingSpans.find(party); spans != cooldowns.UpcomingSpans.end())
        {
            std::vector<uint32> lands;
            for (BotCooldownBoard::UpcomingSpan const& turn : turns)
                lands.push_back(turn.LandMs);
            for (BotCooldownBoard::UpcomingSpan const& span : spans->second)
                if (BotCooldownPlan::StillLanding(span.DueMs, span.LandMs, lands, now, BOT_COOLDOWN_PLAN_SAME_EVENT_MS))
                    turns.push_back(span);
        }
        if (uint32 const firstLand = cooldowns.FirstWindowMs[party]; !turns.empty() && (!firstLand || BotCooldownPlan::After(firstLand, now)))
            std::min_element(turns.begin(), turns.end(), [](BotCooldownBoard::UpcomingSpan const& a, BotCooldownBoard::UpcomingSpan const& b)
            {
                return BotCooldownPlan::After(b.LandMs, a.LandMs);
            })->First = true;
        PlanPartyShields(cooldowns, map, party, snapshot.Agents, turns, now);
        // Every member is shielded at a drawn cast the trinket is planned for: its own defensive is worth less there.
        for (BotCooldownBoard::ThrowWindow& window : cooldowns.DrawnWindows[party])
            if (ShieldPlannedAt(cooldowns.PartyShields[party], window.Burst.StartMs))
                window.Burst.Chance *= BOT_COOLDOWN_PLAN_ANSWERED_COVER;
        for (BotCooldownBoard::UpcomingSpan& turn : turns)
            turn.Served = turn.Shielded = ShieldPlannedAt(cooldowns.PartyShields[party], turn.LandMs);
        for (BotCooldownBoard::UpcomingSpan& turn : turns)
            for (std::vector<BotCooldownPlan::PlanEntry> const* const rows : { &sequence, &cooldowns.Later[party] })
                turn.Served |= std::any_of(rows->begin(), rows->end(), [&](BotCooldownPlan::PlanEntry const& entry)
                {
                    return (LiveEntry(entry) || entry.Status == BotCooldownPlan::PlanStatus::Fired)
                        && std::abs(BotCooldownPlan::Diff(entry.Row.StartMs, turn.StartMs)) <= int64(BOT_COOLDOWN_PLAN_SAME_EVENT_MS);
                });
        // The guard plan's cooldowns answer the window they go out at: a member's own defensive is worth more at one without.
        std::vector<uint32> const covers = BotBurstOrders::PartyCoversIn(controller, map, party);
        for (BotCooldownBoard::UpcomingSpan& turn : turns)
            turn.Served |= std::any_of(covers.begin(), covers.end(), [&](uint32 inMs)
            {
                int64 const after = int64(inMs) - BotCooldownPlan::Diff(turn.LandMs, now);
                return after >= -int64(BOT_GUARD_COVER_BEFORE_MS) && after <= int64(BOT_GUARD_COVER_AFTER_MS);
            });
        std::vector<BotCooldownPlan::PlanEntry>& later = cooldowns.Later[party];
        std::erase_if(later, [&](BotCooldownPlan::PlanEntry const& entry)
        {
            return !BotCooldownPlan::After(entry.Row.StartMs, now + BOT_COOLDOWN_PLAN_LEAD_MS);
        });
        std::vector<BotCooldownPlan::Agent> agents;
        for (BotCooldownPlan::Agent const& agent : snapshot.Agents)
            if (agent.Party == party)
                agents.push_back(agent);
        auto const agentOf = [&](ObjectGuid bot) -> BotCooldownPlan::Agent const*
        {
            for (BotCooldownPlan::Agent const& agent : agents)
                if (agent.Bot == bot)
                    return &agent;
            return nullptr;
        };

        std::string reason;
        auto const close = [&](BotCooldownPlan::PlanEntry& entry, BotCooldownPlan::PlanStatus status, std::string const& why)
        {
            entry.Status = status;
            entry.Reason = why;
            LogPlanEntry(map, party, entry, "outcome", now);
        };
        // The rows of one window (a heavy window takes more than one) all match its event.
        std::vector<bool> matched(upcoming.size(), false);
        for (BotCooldownPlan::PlanEntry& entry : sequence)
        {
            if (entry.Status == BotCooldownPlan::PlanStatus::Replanned || entry.Status == BotCooldownPlan::PlanStatus::Cancelled)
                continue;
            size_t found = upcoming.size();
            for (size_t i = 0; i < upcoming.size(); ++i)
                if (upcoming[i].Window.Key == entry.SourceKey
                    && std::abs(BotCooldownPlan::Diff(upcoming[i].DueMs, entry.DueMs)) <= int64(BOT_COOLDOWN_PLAN_SAME_EVENT_MS))
                {
                    found = i;
                    break;
                }
            if (found < upcoming.size())
            {
                matched[found] = true;
                if (entry.Status != BotCooldownPlan::PlanStatus::Planned)
                    continue;
                Upcoming const& seen = upcoming[found];
                if (std::abs(BotCooldownPlan::Diff(seen.Window.StartMs, entry.Row.StartMs)) > int64(BOT_COOLDOWN_PLAN_MOVE_MS))
                {
                    close(entry, BotCooldownPlan::PlanStatus::Replanned, "window_moved");
                    reason = "window_moved";
                    continue;
                }
                entry.DueMs = seen.DueMs;
                entry.Row.DriverSpell = seen.Window.DriverSpell;
                entry.Row.StartMs = seen.Window.StartMs;
                entry.Row.EndMs = seen.Window.EndMs;
            }
            else if (entry.Status == BotCooldownPlan::PlanStatus::Planned && BotCooldownPlan::After(entry.DueMs, now + 500))
            {
                // The event left the EventMap before it was due: its window will not come.
                close(entry, BotCooldownPlan::PlanStatus::Cancelled, "window_gone");
                continue;
            }
            if (entry.Status != BotCooldownPlan::PlanStatus::Planned)
                continue;
            BotCooldownPlan::Agent const* const agent = agentOf(entry.Row.Bot);
            if (!agent || !agent->Alive)
            {
                close(entry, BotCooldownPlan::PlanStatus::Replanned, "healer_died");
                reason = "healer_died";
                continue;
            }
            for (BotCooldownPlan::Cooldown const& cooldown : agent->Cooldowns)
                if (cooldown.Spell == entry.Row.Spell && cooldown.ReadyInMs
                    && BotCooldownPlan::After(now + cooldown.ReadyInMs, BotCooldownPlan::ServedUntil(entry.Row.StartMs, entry.Row.EndMs)))
                {
                    close(entry, BotCooldownPlan::PlanStatus::Replanned, "spent_off_plan");
                    reason = "spent_off_plan";
                }
        }
        PartyHealth const health = healthByParty[party];
        // The healing one member other than the tank receives a second, from the gather projection's model: what the healer can
        // give when every living member needs it, and the member's own on top, which follows the party's damage and not its loss.
        float healPerSec = 0.0f;
        if (auto const gather = controller.GatherCapacity().Parties.find(party); gather != controller.GatherCapacity().Parties.end() && health.Alive)
            healPerSec = BotCooldownPlan::MemberHealPerSec(gather->second.Fit.PartyHeal * gather->second.Fit.Scale,
                health.OwnHealing, health.Alive);
        cooldowns.HealPerMemberSec[party] = healPerSec;
        // The pull met its first raid damage window once that window hit; the ones after it are never the first.
        uint32& firstWindow = cooldowns.FirstWindowMs[party];
        bool met = firstWindow && !BotCooldownPlan::After(firstWindow, now);
        if (!met)
            for (Upcoming const& seen : upcoming)
                if (!firstWindow || BotCooldownPlan::After(firstWindow, seen.LandMs))
                    firstWindow = seen.LandMs;
        BotCooldownPlan::OwnGuard guard;
        if (!met)
        {
            uint32 longest = 0;
            for (Upcoming const& seen : upcoming)
                longest = std::max(longest, uint32(std::max<int64>(0, BotCooldownPlan::Diff(seen.Window.EndMs, seen.Window.StartMs))));
            guard = OwnGuardOf(agents, map, cooldowns.FightWindows(party), turns, firstWindow, longest, now);
            guard.HealPerSec = BOT_COOLDOWN_PLAN_BURST_HEAL_SHARE * health.MeanMax;
        }
        // The first window's hits have not landed: whether \a listed still holds it decides if one of them is met first.
        auto const metIn = [&](std::vector<BotCooldownPlan::UpcomingWindow> const& listed)
        {
            return met || std::none_of(listed.begin(), listed.end(), [&](BotCooldownPlan::UpcomingWindow const& window)
            {
                return std::abs(BotCooldownPlan::Diff(window.StartMs, firstWindow)) <= int64(BOT_COOLDOWN_PLAN_SAME_EVENT_MS);
            });
        };
        auto& fresh = cooldowns.FreshSpans[party];
        std::erase_if(fresh, [&](std::pair<uint32, uint32> const& span) { return !BotCooldownPlan::After(span.second, now); });
        auto const keepFresh = [&](BotCooldownPlan::UpcomingWindow const& window)
        {
            auto const same = std::find_if(fresh.begin(), fresh.end(), [&](std::pair<uint32, uint32> const& span)
            {
                return std::abs(BotCooldownPlan::Diff(span.first, window.StartMs)) <= int64(BOT_COOLDOWN_PLAN_SAME_EVENT_MS);
            });
            if (same != fresh.end())
                *same = { window.StartMs, window.EndMs };
            else
                fresh.emplace_back(window.StartMs, window.EndMs);
        };
        {
            std::vector<BotCooldownPlan::UpcomingWindow> projected;
            for (Upcoming const& seen : upcoming)
                if (BotCooldownPlan::After(seen.Window.EndMs, now))
                    projected.push_back(seen.Window);
            BotCooldownPlan::ProjectWindows(projected, health.MeanHealth, health.MeanMax, healPerSec, now, metIn(projected),
                BOT_COOLDOWN_PLAN_FULL_SHARE, BOT_COOLDOWN_PLAN_HEAVY_SHARE, guard);
            auto& spans = cooldowns.UpcomingSpans[party];
            // A window whose boss event ran left the EventMap: it stays the current window to its end.
            std::erase_if(spans, [&](BotCooldownBoard::UpcomingSpan const& span)
            {
                return BotCooldownPlan::After(span.DueMs, now + 500) || !BotCooldownPlan::After(span.EndMs, now)
                    || std::any_of(projected.begin(), projected.end(), [&](BotCooldownPlan::UpcomingWindow const& window)
                    {
                        return window.DriverSpell == span.Spell
                            && std::abs(BotCooldownPlan::Diff(window.StartMs, span.StartMs)) <= int64(BOT_COOLDOWN_PLAN_SAME_EVENT_MS);
                    });
            });
            for (BotCooldownPlan::UpcomingWindow const& window : projected)
            {
                auto const source = std::find_if(upcoming.begin(), upcoming.end(), [&](Upcoming const& seen)
                {
                    return seen.Window.Key == window.Key && seen.Window.StartMs == window.StartMs;
                });
                if (source != upcoming.end() && window.Struck >= 1.0f)
                    spans.push_back({ window.StartMs, window.EndMs, window.Weight, window.Fresh, source->DueMs, source->LandMs,
                        window.DriverSpell, source->Caster, source->Unreduced, source->HitSpell, source->HitsMs });
                if (window.Fresh)
                    keepFresh(window);
            }
        }
        // The party's health fell since the plan: the windows not yet issued are weighed again against it, and one left without a
        // cooldown (the members' own defensives were to answer it) is looked at again.
        if (reason.empty())
            if (auto const planned = cooldowns.PlanHealthPct.find(party); planned != cooldowns.PlanHealthPct.end()
                && planned->second - health.MeanPct >= BOT_COOLDOWN_PLAN_HEALTH_DROP_PCT
                && (std::find(matched.begin(), matched.end(), false) != matched.end()
                    || std::any_of(sequence.begin(), sequence.end(), [](BotCooldownPlan::PlanEntry const& entry) { return entry.Status == BotCooldownPlan::PlanStatus::Planned; })))
                reason = "party_health";
        auto& considered = cooldowns.Considered[party];
        bool const first = considered.empty() && sequence.empty();
        for (size_t i = 0; i < upcoming.size(); ++i)
            if (!matched[i] && std::none_of(considered.begin(), considered.end(), [&](std::pair<uint64, uint32> const& seen)
                {
                    return seen.first == upcoming[i].Window.Key
                        && std::abs(BotCooldownPlan::Diff(seen.second, upcoming[i].DueMs)) <= int64(BOT_COOLDOWN_PLAN_SAME_EVENT_MS);
                }))
                reason = first ? "pull" : (reason.empty() ? "new_window" : reason);

        if (!reason.empty())
        {
            if (!met)
                BotEvent("Group", "controller", "cooldown_plan").By("framework").UInt("instance", map->GetInstanceId())
                    .UInt("party", party.GetCounter()).Str("what", "guard").UInt("driver", 0).Int("eta_ms", BotCooldownPlan::Diff(firstWindow, now))
                    .Real("weight", 0.0f).Real("projected", health.MeanHealth).Real("absorb", guard.Absorb).Real("cover", guard.Cover)
                    .Real("heal_per_sec", healPerSec).Str("reason", reason).Emit();
            considered.clear();
            for (Upcoming const& seen : upcoming)
                considered.emplace_back(seen.Window.Key, seen.DueMs);
            // Every row not issued yet is planned again with the windows still ahead.
            std::vector<BotCooldownPlan::UpcomingWindow> windows;
            std::vector<BotCooldownPlan::PlanRow> fixed;
            std::vector<std::pair<uint64, uint32>> sources;   // window key -> due
            for (BotCooldownPlan::PlanEntry& entry : sequence)
            {
                if (entry.Status == BotCooldownPlan::PlanStatus::Issued || entry.Status == BotCooldownPlan::PlanStatus::Fired)
                {
                    BotCooldownPlan::PlanRow row = entry.Row;
                    row.WindowKey = entry.SourceKey ^ (uint64(entry.DueMs / 1000) << 40);
                    fixed.push_back(row);
                    continue;
                }
                if (entry.Status == BotCooldownPlan::PlanStatus::Planned)
                    close(entry, BotCooldownPlan::PlanStatus::Replanned, reason);
                // A window whose event already ran is still ahead: it is no longer pending, so it comes from its row.
                if ((entry.Reason != "window_gone") && !BotCooldownPlan::After(entry.DueMs, now + 500)
                    && BotCooldownPlan::After(BotCooldownPlan::ServedUntil(entry.Row.StartMs, entry.Row.EndMs), now) && entry.Status == BotCooldownPlan::PlanStatus::Replanned)
                {
                    uint64 const key = entry.SourceKey ^ (uint64(entry.DueMs / 1000) << 40);
                    if (std::none_of(windows.begin(), windows.end(), [&](BotCooldownPlan::UpcomingWindow const& w) { return w.Key == key; }))
                    {
                        windows.push_back({ key, party, entry.Row.Caster, entry.Row.DriverSpell, entry.Row.StartMs, entry.Row.EndMs, entry.Row.Weight });
                        windows.back().DamageMs = entry.Row.DamageMs;
                        windows.back().Struck = entry.Row.Struck;
                        // The row holds the damage known when it was planned: a turn that landed since may have shown more, and the
                        // later turns are weighed with that.
                        if (auto const event = windowEvents.find(entry.SourceKey); event != windowEvents.end())
                            windows.back().Weight = std::max(windows.back().Weight, event->second.Last.Weight);
                        sources.emplace_back(key, entry.DueMs);
                    }
                }
            }
            // The pending windows, and the one of a cast in progress that has no row yet.
            std::vector<BotCooldownPlan::DueWindow> ahead = cooldowns.LastPending[party];
            ahead.insert(ahead.end(), running.begin(), running.end());
            for (BotCooldownPlan::DueWindow const& seen : ahead)
            {
                uint64 const key = seen.Window.Key ^ (uint64(seen.DueMs / 1000) << 40);
                if (std::any_of(windows.begin(), windows.end(), [&](BotCooldownPlan::UpcomingWindow const& w) { return w.Key == key; }))
                    continue;
                bool held = false;
                for (BotCooldownPlan::PlanEntry const& entry : sequence)
                    if ((entry.Status == BotCooldownPlan::PlanStatus::Issued || entry.Status == BotCooldownPlan::PlanStatus::Fired)
                        && entry.SourceKey == seen.Window.Key
                        && std::abs(BotCooldownPlan::Diff(seen.DueMs, entry.DueMs)) <= int64(BOT_COOLDOWN_PLAN_SAME_EVENT_MS))
                        held = true;
                if (held || !BotCooldownPlan::After(seen.Window.EndMs, now))
                    continue;
                BotCooldownPlan::UpcomingWindow window = seen.Window;
                window.Key = key;
                windows.push_back(window);
                sources.emplace_back(key, seen.DueMs);
            }
            std::erase_if(sequence, [](BotCooldownPlan::PlanEntry const& entry) { return !LiveEntry(entry) && entry.Status != BotCooldownPlan::PlanStatus::Fired; });
            later.clear();
            for (BotCooldownPlan::UpcomingWindow& window : windows)
                window.Planned = PulledPlanBot(controller, party, window.DriverSpell, window.StartMs, now, &window.PlannedSpell);
            // The later turns of the events a guide `raid_cooldown` rule or the boss data gives a window for, up to the boss's
            // projected death: the cooldowns are planned over the whole fight. A pull plan already does that.
            if (std::none_of(windows.begin(), windows.end(), [](BotCooldownPlan::UpcomingWindow const& window) { return !window.Planned.IsEmpty(); }))
                for (auto const& [eventKey, event] : windowEvents)
                {
                    Creature const* const boss = map->GetCreature(event.Boss);
                    if (!boss || !boss->IsAlive())
                        continue;
                    for (LaterTurn& turn : LaterTurnsOf(event, leftMsOf(event, boss), now, true))
                    {
                        if (!BotCooldownPlan::After(turn.Window.StartMs, now + BOT_COOLDOWN_PLAN_LEAD_MS))
                            continue;
                        turn.Window.Key = eventKey ^ (uint64(turn.Span.DueMs / 1000) << 40);
                        windows.push_back(turn.Window);
                    }
                }
            // Each window's party health is projected from now: the damage already on the members, the earlier windows', the healing
            // between them.
            BotCooldownPlan::ProjectWindows(windows, std::max(0.0f, health.MeanHealth - health.Lasting), health.MeanMax, healPerSec, now, metIn(windows),
                BOT_COOLDOWN_PLAN_FULL_SHARE, BOT_COOLDOWN_PLAN_HEAVY_SHARE, guard);
            // The windows are weighed by the own defensives' plan that knows no raid cooldown: one that follows this plan's rows would
            // move with them, and the rows with it.
            std::vector<BotCooldownBoard::UpcomingSpan> unserved = turns;
            for (BotCooldownBoard::UpcomingSpan& turn : unserved)
                turn.Served = false;
            std::vector<FightCover> fights;
            for (BotCooldownPlan::Agent const& agent : agents)
                if (Player* const member = agent.Alive ? ObjectAccessor::GetPlayer(map, agent.Bot) : nullptr; member && !sBotLfgMgr->IsPartyTank(member))
                    if (BotRotationDsl::Program const* const program = RotationProgramOf(member))
                    {
                        FightCover fight;
                        fight.Defensives = OwnDefensivesOf(member, SelfDeadlySpellsOf(*program), now);
                        fight.Uses = FightPlanOf(member, cooldowns.FightWindows(party), unserved, fight.Defensives, now, false);
                        fights.push_back(std::move(fight));
                    }
            for (BotCooldownPlan::UpcomingWindow& window : windows)
                window.Cover = std::max(CoverAt(fights, window.StartMs),
                    ShieldPlannedAt(cooldowns.PartyShields[party], window.StartMs) ? BOT_COOLDOWN_PLAN_ANSWERED_COVER : 0.0f);
            for (BotCooldownPlan::UpcomingWindow const& window : windows)
            {
                if (window.Fresh)
                    keepFresh(window);
                if (window.Fresh)
                    BotEvent("Group", "controller", "cooldown_plan").By("framework")
                        .UInt("instance", map->GetInstanceId()).UInt("party", party.GetCounter()).Str("what", "fresh")
                        .UInt("driver", window.DriverSpell).Int("eta_ms", BotCooldownPlan::Diff(window.StartMs, now))
                        .Real("weight", window.Weight).Real("projected", window.Projected).Real("absorb", guard.Absorb)
                        .Real("cover", guard.Cover).Str("reason", reason).Emit();
            }
            cooldowns.PlanHealthPct[party] = health.MeanPct;
            for (BotCooldownPlan::PlanRow& row : BotCooldownPlan::PlanSequence(windows, agents, now, BOT_COOLDOWN_PLAN_LEAD_MS, fixed))
            {
                BotCooldownPlan::PlanEntry entry;
                entry.Id = ++cooldowns.NextPlanEntry;
                for (auto const& [key, due] : sources)
                    if (key == row.WindowKey)
                        entry.DueMs = due;
                uint64 const key = row.WindowKey;
                entry.SourceKey = key & ((uint64(1) << 40) - 1);
                entry.Row = std::move(row);
                entry.Row.WindowKey = (uint64(1) << 62) | (uint64(map->GetInstanceId()) << 32) | entry.Id;
                entry.Reason = reason;
                bool const expected = std::any_of(windows.begin(), windows.end(), [&](BotCooldownPlan::UpcomingWindow const& window)
                {
                    return window.Expected && window.Key == key;
                });
                LogPlanEntry(map, party, entry, expected ? "expected" : "plan", now);
                (expected ? later : sequence).push_back(std::move(entry));
            }
        }

        // Issue the rows whose window is close, keep the issued rows' windows open and read their outcome.
        for (BotCooldownPlan::PlanEntry& entry : sequence)
        {
            if (entry.Status == BotCooldownPlan::PlanStatus::Planned && !BotCooldownPlan::After(entry.Row.StartMs - BOT_COOLDOWN_PLAN_LEAD_MS, now))
            {
                // A cooldown that comes back after its order's moment is waited for while it still serves the window.
                if (BotCooldownPlan::Agent const* const holder = agentOf(entry.Row.Bot); holder
                    && BotCooldownPlan::After(BotCooldownPlan::ServedUntil(entry.Row.StartMs, entry.Row.EndMs), now)
                    && std::any_of(holder->Cooldowns.begin(), holder->Cooldowns.end(), [&](BotCooldownPlan::Cooldown const& cooldown)
                    {
                        return cooldown.Spell == entry.Row.Spell && cooldown.ReadyInMs;
                    }))
                    continue;
                // The pull plan's healer for the window, re-planned since this row was planned, takes it when its raid
                // cooldown is ready now.
                uint32 plannedSpell = 0;
                ObjectGuid const plannedBot = PulledPlanBot(controller, party, entry.Row.DriverSpell, entry.Row.StartMs, now, &plannedSpell);
                if (!plannedBot.IsEmpty() && plannedBot != entry.Row.Bot)
                    if (BotCooldownPlan::Agent const* const agent = agentOf(plannedBot); agent && agent->Alive && agent->Healer && agent->CanAct)
                    {
                        BotCooldownPlan::Cooldown const* pick = nullptr;
                        for (BotCooldownPlan::Cooldown const& cooldown : agent->Cooldowns)
                            if (cooldown.Raid && !cooldown.ReadyInMs && (!pick || cooldown.Spell == plannedSpell))
                                pick = &cooldown;
                        if (pick)
                        {
                            entry.Row.Bot = agent->Bot;
                            entry.Row.BotName = agent->Name;
                            entry.Row.Spell = pick->Spell;
                            entry.Row.RecoveryMs = pick->RecoveryMs;
                            entry.Row.EffectMs = pick->EffectMs;
                            entry.Reason = "pull_plan";
                            LogPlanEntry(map, party, entry, "plan", now);
                        }
                    }
                BotCooldownPlan::Order order;
                order.Kind = BotCooldownPlan::OrderKind::GroupCooldown;
                order.Party = party;
                order.Bot = entry.Row.Bot;
                order.BotName = entry.Row.BotName;
                order.Spell = entry.Row.Spell;
                order.Cooldown.EffectMs = entry.Row.EffectMs;
                order.Cooldown.WindowKey = entry.Row.WindowKey;
                order.Cooldown.Window = BotCooldownPlan::WindowKind::RaidCooldown;
                order.Cooldown.DriverSpell = entry.Row.DriverSpell;
                order.Cooldown.WindowStartMs = entry.Row.StartMs;
                order.Cooldown.WindowEndMs = entry.Row.EndMs;
                order.Cooldown.Rank = 0;
                planned.push_back(std::move(order));
                entry.Status = BotCooldownPlan::PlanStatus::Issued;
                LogPlanEntry(map, party, entry, "issued", now);
            }
            if (entry.Status == BotCooldownPlan::PlanStatus::Issued)
            {
                // A fired order of the window serves it whoever holds it; else the planned bot's latest order.
                BotCooldownPlan::Order const* latest = nullptr;
                for (BotCooldownPlan::Order const& order : board.Orders())
                    if (order.Cooldown.WindowKey == entry.Row.WindowKey && order.Cooldown.FiredMs
                        && (!latest || latest->Bot != entry.Row.Bot || order.Bot == entry.Row.Bot))
                        latest = &order;
                if (!latest)
                    for (BotCooldownPlan::Order const& order : board.Orders())
                        if (order.Cooldown.WindowKey == entry.Row.WindowKey && order.Bot == entry.Row.Bot && (!latest || order.Id > latest->Id))
                            latest = &order;
                if (latest && (latest->State == BotCooldownPlan::OrderState::Fired || latest->State == BotCooldownPlan::OrderState::Landed
                    || latest->State == BotCooldownPlan::OrderState::Missed))
                {
                    entry.Status = BotCooldownPlan::PlanStatus::Fired;
                    entry.Reason = latest->Bot == entry.Row.Bot ? "fired" : Trinity::StringFormat("fired_by:{}", latest->BotName);
                    LogPlanEntry(map, party, entry, "outcome", now);
                }
                else if (latest && BotCooldownPlan::IsFailed(latest->State) && latest->Bot == entry.Row.Bot)
                {
                    entry.Status = BotCooldownPlan::PlanStatus::Cancelled;
                    entry.Reason = Trinity::StringFormat("order_{}", BotCooldownPlan::ReasonName(latest->Why));
                    LogPlanEntry(map, party, entry, "outcome", now);
                }
                else if (!BotCooldownPlan::After(entry.Row.EndMs, now))
                {
                    entry.Status = BotCooldownPlan::PlanStatus::Cancelled;
                    entry.Reason = "window_closed";
                    LogPlanEntry(map, party, entry, "outcome", now);
                }
            }
            if ((entry.Status == BotCooldownPlan::PlanStatus::Issued || entry.Status == BotCooldownPlan::PlanStatus::Fired)
                && BotCooldownPlan::After(entry.Row.EndMs, now))
            {
                BotCooldownPlan::Window window;
                window.Key = entry.Row.WindowKey;
                window.Party = party;
                window.Kind = BotCooldownPlan::WindowKind::RaidCooldown;
                window.DriverSpell = entry.Row.DriverSpell;
                window.StartMs = entry.Row.StartMs - BOT_COOLDOWN_PLAN_LEAD_MS;
                window.EndMs = entry.Row.EndMs;
                window.MagicShare = WindowMagicShare(cooldowns, party, entry.Row.Caster, entry.Row.DriverSpell, map->GetDifficultyID());
                snapshot.Windows.push_back(window);
            }
        }
        std::erase_if(sequence, [&](BotCooldownPlan::PlanEntry const& entry)
        {
            return !LiveEntry(entry) && !BotCooldownPlan::After(entry.Row.EndMs, now);
        });
        PlanPartyGuards(cooldowns, board, map, party, health.LeastMax, now, snapshot, planned);
    }

    board.Sweep(snapshot, config);
    for (BotCooldownPlan::Window& window : snapshot.Windows)
        window.Planned = PulledPlanBot(controller, window.Party, window.DriverSpell, std::max(window.StartMs, now), now, nullptr);
    // A cooldown a planned row needs is not the reactive planner's to spend, unless a member dies now: then it is spent once no
    // other one is ready.
    for (BotCooldownPlan::Agent& agent : snapshot.Agents)
        if (auto const sequence = cooldowns.Sequence.find(agent.Party); sequence != cooldowns.Sequence.end())
        {
            auto const health = healthByParty.find(agent.Party);
            bool const dies = health != healthByParty.end() && health->second.LowPct <= BOT_COOLDOWN_HELD_DIE_NOW_PCT;
            for (BotCooldownPlan::Cooldown& cooldown : agent.Cooldowns)
                if (!cooldown.ReadyInMs && HeldByPlan(cooldowns, agent.Party, agent.Bot, cooldown.Spell, now))
                {
                    cooldown.Held = true;
                    cooldown.ReadyInMs = dies ? 0 : 1;
                }
        }
    // The guard plan's next use keeps a cooldown the same way.
    for (BotCooldownPlan::Agent& agent : snapshot.Agents)
        if (Player* const member = ObjectAccessor::GetPlayer(map, agent.Bot))
            for (BotCooldownPlan::Cooldown& cooldown : agent.Cooldowns)
                if (!cooldown.ReadyInMs && GuardSpellHeld(member, cooldown.Spell, member))
                {
                    cooldown.Held = true;
                    cooldown.ReadyInMs = 1;
                }
    std::vector<std::pair<ObjectGuid, uint64>> noCandidate;
    std::vector<BotCooldownPlan::Order> orders = BotCooldownPlan::PlanCooldowns(snapshot, board, config, noCandidate);
    // A window whose planned order is issued this tick is that order's: the reactive planner gives it none.
    std::erase_if(orders, [&](BotCooldownPlan::Order const& order)
    {
        return std::any_of(planned.begin(), planned.end(), [&](BotCooldownPlan::Order const& mine)
        {
            return mine.Party == order.Party && mine.Cooldown.WindowKey == order.Cooldown.WindowKey;
        });
    });
    for (BotCooldownPlan::Order& order : planned)
        orders.push_back(std::move(order));
    board.Commit(snapshot, std::move(orders), std::move(noCandidate));
    BotOrder::EmitChanges(controller.OrderBoard(), map);
}

uint32 BotRotationMgr::BurstLeftMs(BotInstanceController& controller, ObjectGuid party) const
{
    auto const& bursts = controller.CooldownBoard().BurstUntilMs;
    auto const found = bursts.find(party);
    return found == bursts.end() || !found->second ? 0 : uint32(std::max<int64>(0, BotCooldownPlan::Diff(found->second, GameTime::GetGameTimeMS())));
}

std::vector<BotSoakPlan::PartyHit> BotRotationMgr::ComingHits(BotInstanceController& controller, Player* member, float& healPctPerSec) const
{
    std::vector<BotSoakPlan::PartyHit> out;
    Group const* const group = member->GetGroup();
    if (!group)
        return out;
    ObjectGuid const party = group->GetGUID();
    uint32 const now = GameTime::GetGameTimeMS();
    BotCooldownBoard const& board = controller.CooldownBoard();
    float const maxHealth = float(std::max<uint64>(1, member->GetMaxHealth()));
    auto const heal = board.HealPerMemberSec.find(party);
    healPctPerSec = 100.0f * std::max(BOT_COOLDOWN_PLAN_BURST_HEAL_SHARE, heal != board.HealPerMemberSec.end() ? heal->second / maxHealth : 0.0f);
    std::vector<BotCooldownBoard::UpcomingSpan> turns;
    if (auto const found = board.RaidTurns.find(party); found != board.RaidTurns.end())
        turns = found->second;
    BotCooldownBoard::UpcomingSpan const* next = nullptr;
    for (BotCooldownBoard::UpcomingSpan const& span : turns)
        if (!span.PastEnd && BotCooldownPlan::After(span.LandMs, now) && (!next || BotCooldownPlan::After(next->LandMs, span.LandMs)))
            next = &span;

    std::vector<BotCooldownBoard::ThrowWindow> throws;
    if (auto const found = board.ThrowWindows.find(party); found != board.ThrowWindows.end())
        throws = found->second;
    if (!next && throws.empty())
        return out;
    std::vector<BotDefensivePlan::Defensive> defensives;
    std::vector<BotDefensivePlan::FightUse> uses;
    if (BotRotationDsl::Program const* const program = RotationProgramOf(member))
    {
        defensives = OwnDefensivesOf(member, SelfDeadlySpellsOf(*program), now);
        uses = FightPlanOf(member, board.FightWindows(party), turns, defensives, now);
    }
    auto const healthShares = HealthSharesOf(sBotHealPredict->Read(member->GetGUID()), maxHealth);
    float const physical = healthShares.first;
    float const other = healthShares.second;
    // The share of a hit landing \a landMs that takes the member's health.
    auto const lossShare = [&](uint32 landMs, uint32 hitSpell)
    {
        float planned = 0.0f;
        for (BotDefensivePlan::FightUse const& use : uses)
            if (std::abs(BotCooldownPlan::Diff(use.StartMs, landMs)) <= int64(BOT_COOLDOWN_PLAN_SAME_EVENT_MS))
                for (BotDefensivePlan::Defensive const& defensive : defensives)
                    // One that stands until then is in the damage already.
                    if (defensive.Spell == use.Spell && (!defensive.StandsUntilMs || !BotCooldownPlan::After(defensive.StandsUntilMs, landMs)))
                        planned = std::max(planned, defensive.Share);
        SpellInfo const* const hit = sSpellMgr->GetSpellInfo(hitSpell, member->GetMap()->GetDifficultyID());
        return (1.0f - planned) * (hit && hit->GetSchoolMask() == SPELL_SCHOOL_MASK_NORMAL ? physical : other);
    };

    if (auto const found = board.LastThrows.find(party); found != board.LastThrows.end())
        throws.insert(throws.end(), found->second.begin(), found->second.end());
    uint32 alive = 0;
    for (GroupReference const& reference : group->GetMembers())
        if (Player const* const mate = reference.GetSource(); mate && mate->IsAlive() && mate->GetMap() == member->GetMap())
            ++alive;
    for (BotCooldownBoard::ThrowWindow const& window : throws)
    {
        Unit const* const caster = ObjectAccessor::GetUnit(*member, window.Caster);
        if (!caster || (next && !BotCooldownPlan::After(next->LandMs, window.Burst.StartMs)))
            continue;
        uint32 const spanMs = window.Burst.EndMs - window.Burst.StartMs;
        float const damage = window.Unreduced * WindowTakenShare(member, caster, window.HitSpell, window.Burst.StartMs, spanMs, now)
            * std::min(1.0f, float(window.Targets) / float(std::max<uint32>(alive, 1))) * lossShare(window.Burst.StartMs, window.HitSpell);
        out.push_back({ uint32(std::max<int64>(0, BotCooldownPlan::Diff(window.Burst.StartMs, now))), spanMs + BOT_THROW_FLIGHT_MS, damage * 100.0f / maxHealth });
    }
    std::sort(out.begin(), out.end(), [](BotSoakPlan::PartyHit const& a, BotSoakPlan::PartyHit const& b) { return a.InMs < b.InMs; });
    if (!next)
        return out;

    auto const planned = [&](std::map<ObjectGuid, std::vector<BotCooldownPlan::PlanEntry>> const& rows)
    {
        auto const found = rows.find(party);
        return found != rows.end() && std::any_of(found->second.begin(), found->second.end(), [&](BotCooldownPlan::PlanEntry const& entry)
        {
            return LiveEntry(entry) && std::abs(BotCooldownPlan::Diff(entry.Row.StartMs, next->StartMs)) <= int64(BOT_COOLDOWN_PLAN_SAME_EVENT_MS);
        });
    };
    float lossPct = SpanDamageOn(member, *next, now) * lossShare(next->LandMs, next->HitSpell) * 100.0f / maxHealth;
    if (planned(board.Sequence) || planned(board.Later))
        lossPct -= BOT_RAID_COOLDOWN_SAVES_PCT;
    uint32 const landInMs = uint32(BotCooldownPlan::Diff(next->LandMs, now));
    // A strike whose aura ticks on takes its part in one moment. The absorbs that swallow a share of small hits are nothing beside it.
    float const strike = next->HitsMs ? StrikeShareOf(sSpellMgr->GetSpellInfo(next->HitSpell, member->GetMap()->GetDifficultyID()), next->HitsMs) : 1.0f;
    if (strike > 0.0f && strike < 1.0f)
    {
        SpellInfo const* const hit = sSpellMgr->GetSpellInfo(next->HitSpell, member->GetMap()->GetDifficultyID());
        float const healthShare = std::max(hit && hit->GetSchoolMask() == SPELL_SCHOOL_MASK_NORMAL ? physical : other, 0.01f);
        out.push_back({ landInMs, 0, std::max(lossPct * strike / healthShare, 1.0f) });
        lossPct *= 1.0f - strike;
    }
    out.push_back({ landInMs, next->HitsMs, std::max(lossPct, 1.0f) });
    return out;
}

void BotRotationMgr::RunCooldownOrders(Player* bot)
{
    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    BotCooldownPlan::Config const config;
    uint32 const now = GameTime::GetGameTimeMS();
    struct Mine { uint64 Id; BotCooldownPlan::OrderState State; uint32 Spell; uint32 StateMs; bool Held; };
    std::vector<Mine> mine;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
        {
            if (ai)
                ai->SetGroupCooldownOrder(0);
            return;
        }
        for (BotCooldownPlan::Order const& order : controller->CooldownLane().Orders())
            if (order.Bot == bot->GetGUID() && order.Why != BotCooldownPlan::Reason::Own && BotCooldownPlan::IsUnfired(order.State))
                mine.push_back({ order.Id, order.State, order.Spell, order.StateMs, order.Cooldown.Window == BotCooldownPlan::WindowKind::GroupDeadly
                    && HeldByPlan(controller->CooldownBoard(), order.Party, order.Bot, order.Spell, now)
                    && !AnswersMarked(controller->CooldownBoard(), order) });
    }

    std::vector<std::pair<uint64, BotCooldownPlan::Reason>> answers;
    for (Mine const& order : mine)
    {
        BotCooldownPlan::Reason refusal = CooldownOrderRefusal(bot, order.Spell);
        if (refusal == BotCooldownPlan::Reason::None && order.State == BotCooldownPlan::OrderState::Accepted
            && BotCooldownPlan::Diff(now, order.StateMs) > int64(config.FireTimeoutMs))
            refusal = BotCooldownPlan::Reason::Busy;
        // A cooldown the plan holds for a later window goes back to it once no member dies without it: a heal came first.
        if (refusal == BotCooldownPlan::Reason::None && order.Held && !MemberDiesNow(bot->GetGroup(), BOT_COOLDOWN_HELD_DIE_NOW_PCT))
            refusal = BotCooldownPlan::Reason::Held;
        if (order.State == BotCooldownPlan::OrderState::Issued || refusal != BotCooldownPlan::Reason::None)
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
        for (BotCooldownPlan::Order const& order : controller->CooldownLane().Orders())
            if (order.Bot == bot->GetGUID() && order.Why != BotCooldownPlan::Reason::Own
                && (order.State == BotCooldownPlan::OrderState::Accepted || order.State == BotCooldownPlan::OrderState::Fired))
                holdSpell = order.Spell;
    }
    if (ai)
        ai->SetGroupCooldownOrder(holdSpell);
}

bool BotRotationMgr::LossAhead(Player* member) const
{
    float const nowPct = member->GetHealthPct();
    if (AuraLossOf(member).LowestPct + 1.0f < nowPct)
        return true;
    BotTimeline::View const view = TimelineViewOf(member);
    return view.Present && view.LowestPct + 1.0f < nowPct;
}

bool BotRotationMgr::SelfCureDue(Player* bot, Group const* group, uint32 spell) const
{
    for (BotDispelPlan::SelfCure const& cure : BotDispelPlan::SelfCures)
    {
        if (cure.Spell != spell || AuraLossOf(bot, cure.Type).LossPct < BotDispelPlan::Config().SelfCureLossPct)
            continue;
        for (AuraApplication const* const application : bot->GetAppliedAuras() | std::views::values)
        {
            SpellInfo const* const info = application->GetBase()->GetSpellInfo();
            if (application->IsPositive() || info->Dispel != cure.Type
                || (!info->HasAura(SPELL_AURA_PERIODIC_DAMAGE) && !sBotHealPredict->DummyTickSpell(info->Id)))
                continue;
            uint32 bearers = 0;
            uint32 healers = 0;
            for (GroupReference const& reference : group->GetMembers())
                if (Player const* const member = reference.GetSource(); member && member->IsAlive() && member->GetMap() == bot->GetMap())
                {
                    bearers += member->HasAura(info->Id) ? 1 : 0;
                    healers += IsPartyHealer(member) ? 1 : 0;
                }
            if (BotDispelPlan::SelfCureFirst(bearers, healers))
                return true;
        }
    }
    return false;
}

bool BotRotationMgr::DefensiveHeldForWindow(Player* bot, uint32 spell) const
{
    if (!spell || !bot->IsInCombat())
        return false;
    Group const* const group = bot->GetGroup();
    if (!group || sBotLfgMgr->IsPartyTank(bot))
        return false;
    // The bot's own cure of an aura the healers' cures come late for: that loss is certain, the window's is shared.
    if (SelfCureDue(bot, group, spell))
        return false;
    uint32 const now = GameTime::GetGameTimeMS();
    std::vector<BotDefensivePlan::DamageWindow> windows;
    std::vector<BotCooldownBoard::ThrowWindow> throws;
    std::vector<BotCooldownBoard::UpcomingSpan> turns;
    BotDefensivePlan::HoldInput in;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
            return false;
        BotCooldownBoard const& board = controller->CooldownBoard();
        if (auto const spans = board.UpcomingSpans.find(group->GetGUID()); spans != board.UpcomingSpans.end())
            for (BotCooldownBoard::UpcomingSpan const& span : spans->second)
                windows.push_back({ span.StartMs, span.EndMs, SpanDamageOn(bot, span, now), span.Fresh });
        if (auto const heal = board.HealPerMemberSec.find(group->GetGUID()); heal != board.HealPerMemberSec.end())
            in.HealPerSec = heal->second;
        throws = board.FightWindows(group->GetGUID());
        if (auto const found = board.RaidTurns.find(group->GetGUID()); found != board.RaidTurns.end())
            turns = found->second;
    }
    if (windows.empty() && throws.empty() && turns.empty())
        return false;

    std::vector<uint32> spells;
    if (uint32 const spec = GetRotationSpec(bot))
        if (BotRotationDsl::Program const* const program = ResolveRotationProgram(bot, spec))
            spells = SelfDeadlySpellsOf(*program);
    if (std::find(spells.begin(), spells.end(), spell) == spells.end())
        spells.push_back(spell);
    std::vector<BotDefensivePlan::Defensive> const defensives = OwnDefensivesOf(bot, spells, now);

    in.NowMs = now;
    in.Health = float(bot->GetHealth());
    in.MaxHealth = float(std::max<uint64>(1, bot->GetMaxHealth()));
    in.LeadMs = BOT_COOLDOWN_PLAN_LEAD_MS;
    in.FloorPct = BOT_DEFENSIVE_HOLD_FLOOR_PCT;
    in.DieNowPct = BOT_COOLDOWN_DIE_NOW_PCT;
    BotTimeline::View const view = TimelineViewOf(bot);
    float const projectedPct = ProjectedHealthPct(bot, bot);
    // The auras on the member that nobody removes are a known loss past the projections' horizons.
    float const auraPct = AuraLossOf(bot).LowestPct;
    in.Danger = bot->GetHealthPct() <= BOT_DEFENSIVE_HOLD_FLOOR_PCT || projectedPct <= BOT_DEFENSIVE_HOLD_FLOOR_PCT
        || auraPct <= BOT_DEFENSIVE_HOLD_FLOOR_PCT || (view.Present && view.Deadly);
    float const presentPct = std::min(auraPct, view.Present ? std::min(projectedPct, view.LowestPct) : projectedPct);
    in.PresentLowest = std::max(0.0f, presentPct) / 100.0f * in.MaxHealth;
    in.LossAhead = LossAhead(bot);
    in.HitAhead = !view.Present || view.Driver >= 0;
    // The timeline counts every expected throw, so a projection alone does not spend a planned defensive on a member with more than
    // half its health. Low health with no hit or periodic loss ahead of it is the healer's to raise, not the defensive's to guard.
    auto const own = std::find_if(defensives.begin(), defensives.end(), [&](BotDefensivePlan::Defensive const& one) { return one.Spell == spell; });
    if (BotDefensivePlan::KeepsPlanned(in) && BotDefensivePlan::KeptForFight(spell, FightPlanOf(bot, throws, turns, defensives, now), now, in.LeadMs,
        own != defensives.end() ? std::optional<uint32>(own->AgainInMs) : std::nullopt))
        return true;
    return BotDefensivePlan::HeldForWindow(spell, defensives, std::move(windows), in);
}

uint32 BotRotationMgr::AssignedGroupCooldown(Player* bot) const
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return 0;
    BotCooldownPlan::Order const* const order = controller->CooldownLane().AcceptedOrderOf(bot->GetGUID());
    return order ? order->Spell : 0;
}

std::optional<bool> BotRotationMgr::CooldownOrderGate(Player* bot, uint32 spell) const
{
    Group const* const group = bot->GetGroup();
    if (!group)
        return std::nullopt;
    ObjectGuid const party = group->GetGUID();
    std::optional<BotCooldownPlan::Pressure> const pressure = GatherPressure(group, bot->GetMap());
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
            return std::nullopt;
        BotCooldownPlan::Lane const board = controller->CooldownLane();
        if (!board.Planned(party))
            return std::nullopt;
        // The bot's accepted order casts its own spell: another raid cooldown of the bot stays for its own window.
        if (BotCooldownPlan::Order const* const order = board.AcceptedOrderOf(bot->GetGUID()))
            return spell && order->Spell != spell;
        uint32 const now = GameTime::GetGameTimeMS();
        bool const healerFalls = IsPartyHealer(bot) && bot->GetHealthPct() <= BotCooldownPlan::ReserveLowPct && BotRotationDetail::DiesSoon(bot);
        if (spell && KeptForGuard(*controller, bot, spell, pressure, healerFalls))
            return true;
        // One planned on a later burst of throws waits for it.
        if (auto const guards = controller->CooldownBoard().Guards.find(party); spell && !healerFalls && guards != controller->CooldownBoard().Guards.end()
            && BotDefensivePlan::GuardKept(guards->second, bot->GetGUID(), spell, now, BOT_COOLDOWN_GUARD_LEAD_MS))
            return true;
        // A gather's group cooldown answers health being lost, and the bot's next one is left for later in the fight.
        if (pressure && (!BotCooldownPlan::DamageLanded(*pressure) || (!healerFalls && BotCooldownPlan::KeptInReserve(board, bot->GetGUID(), *pressure, now))))
            return true;
        // The party's last one waits for the next hit on all of it.
        if (pressure && !healerFalls && controller->CooldownBoard().LastKept.contains(party))
            return true;
        auto const sequence = controller->CooldownBoard().Sequence.find(party);
        // The bot's own planned row keeps its cooldown for its window: no own cast that would leave it recovering then.
        if (sequence != controller->CooldownBoard().Sequence.end()
            && BotCooldownPlan::HoldsOwnCooldowns(sequence->second, bot->GetGUID(), spell, now, BOT_COOLDOWN_PLAN_LEAD_MS))
            return true;
        // Nor one that a later turn of a boss event is planned to, while no member dies now.
        if (auto const later = controller->CooldownBoard().Later.find(party); later != controller->CooldownBoard().Later.end()
            && BotCooldownPlan::HoldsOwnCooldowns(later->second, bot->GetGUID(), spell, now, BOT_COOLDOWN_PLAN_LEAD_MS)
            && !MemberDiesNow(group, BOT_COOLDOWN_HELD_DIE_NOW_PCT))
            return true;
        // A planned window is due (from its order's lead to its end): its planned order answers it, no own cast in it.
        // Damage the plan does not hold keeps the own rows and the reactive windows outside that span.
        if (sequence != controller->CooldownBoard().Sequence.end())
            for (BotCooldownPlan::PlanEntry const& entry : sequence->second)
                if (LiveEntry(entry) && !BotCooldownPlan::After(entry.Row.StartMs, now + BOT_COOLDOWN_PLAN_LEAD_MS)
                    && BotCooldownPlan::After(entry.Row.EndMs, now))
                    return true;
        // A boss whose guide plans raid cooldowns (`raid_cooldown` rules) is engaged and the planner has not read it yet (its
        // policy anchor is found on a scan every `BOT_COOLDOWN_POLICY_SCAN_MS`): no own cast until the plan stands, so a
        // pull's own rows do not spend the cooldowns its windows are planned to.
        if (bot->IsInCombat() && (sequence == controller->CooldownBoard().Sequence.end() || sequence->second.empty()))
            if (BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(bot); policy && !policy->RaidCooldowns.empty())
            {
                auto const anchor = controller->CooldownBoard().PolicyAnchor.find(party);
                Player const* const anchorPlayer = anchor != controller->CooldownBoard().PolicyAnchor.end()
                    ? ObjectAccessor::FindConnectedPlayer(anchor->second) : nullptr;
                if (!anchorPlayer || !anchorPlayer->IsInCombat() || !anchorPlayer->IsAlive())
                    return true;
            }
        // A window met at full health is ahead or running: no raid cooldown before its end unless a member would die now.
        if (auto const spans = controller->CooldownBoard().FreshSpans.find(party); spans != controller->CooldownBoard().FreshSpans.end()
            && std::any_of(spans->second.begin(), spans->second.end(), [&](std::pair<uint32, uint32> const& span)
            {
                return BotCooldownPlan::After(span.second, now);
            }))
            if (!MemberDiesNow(group))
                return true;
        // A group cooldown's effect still runs on the party: one raid cooldown at a time, as the reactive planner keeps. A healer that dies through it
        // waits for its own alone.
        if (healerFalls ? board.FiredWithin(bot->GetGUID(), BotCooldownPlan::OverwhelmedMs, now) : board.EffectRunning(party, now, pressure && BotCooldownPlan::Overwhelmed(*pressure)))
            return true;
        bool noCandidate = false;
        if (board.OpenWindow(party, noCandidate))
        {
            // A cooldown against magic alone is not the bot's own answer to physical damage either.
            if (noCandidate && !(spell && board.OpenOnlyPhysical(party) && ProtectsFromMagicOnly(spell)))
                return std::nullopt;
            return true;
        }
    }
    // A window the planner opens on its next tick (it plans every 100 ms) already holds the rows back.
    if (BotEncounter::RaidCooldownWindow(bot, BotRotationDetail::BOT_RAID_WINDOW_LEAD_MS) || TimelineDeadlyCount(bot) >= sBotTimeline->GroupCooldownMembers())
        return true;
    return std::nullopt;
}

void BotRotationMgr::NoteGroupCooldownOutcome(Player* bot, Unit const* target)
{
    if (!bot || !target)
        return;
    if (target != bot)
    {
        Player const* const member = target->ToPlayer();
        if (!member || !bot->GetGroup() || member->GetGroup() != bot->GetGroup())
            return;
    }
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return;
    controller->CooldownLane().Outcome(bot->GetGUID(), GameTime::GetGameTimeMS());
    BotOrder::EmitChanges(controller->OrderBoard(), bot->GetMap());
}

uint64 BotRotationMgr::FireCooldownOrder(Player* bot, SpellInfo const* info)
{
    Group const* const group = bot->GetGroup();
    if (!group || !info)
        return 0;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return 0;
    uint64 const id = controller->CooldownLane().Fire(bot->GetGUID(), bot->GetName(), group->GetGUID(), info->Id, EffectMsOf(info),
        GameTime::GetGameTimeMS());
    BotCooldownPlan::Order const* const order = controller->CooldownLane().Find(id);
    BotEncounterReport::NoteHealCooldownOrder(bot->GetMap(), bot, info->Id, id, order && order->Why != BotCooldownPlan::Reason::Own);
    BotOrder::EmitChanges(controller->OrderBoard(), bot->GetMap());
    return id;
}

void BotRotationMgr::RaidCooldownsOf(Player* member, std::vector<std::tuple<uint32, uint32, uint32>>& out) const
{
    if (!member || !sBotMgr->IsBotLoggedIn(member->GetGUID()))
        return;
    uint32 const spec = GetRotationSpec(member);
    BotRotationDsl::Program const* const program = spec ? ResolveRotationProgram(member, spec) : nullptr;
    if (!program)
        return;
    for (GroupCooldownRow const& row : GroupCooldownRowsOf(*program))
    {
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(row.Spell, DIFFICULTY_NONE);
        if (!row.Raid || !info || !member->HasSpell(row.Spell))
            continue;
        uint32 readyIn = 0;
        readyIn = BotRotationDetail::ReadyInMs(member, info);
        out.emplace_back(row.Spell, RecoveryMsOf(info, member), readyIn);
    }
}

int32 BotRotationMgr::TankHitMs(Player* bot, float pct, bool magic) const
{
    Group const* const group = bot->GetGroup();
    if (!group || !bot->IsInCombat())
        return -1;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return -1;
    auto const& hits = controller->CooldownBoard().TankHits;
    auto const found = hits.find(group->GetGUID());
    return found == hits.end() ? -1
        : BotDefensivePlan::NextTankHitMs(found->second, bot->GetGUID(), pct / 100.0f * float(bot->GetMaxHealth()), GameTime::GetGameTimeMS(), magic);
}

int32 BotRotationMgr::TouchShellMs(Player* bot, uint32 spell) const
{
    Group const* const group = bot->GetGroup();
    SpellInfo const* const shell = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
    if (!group || !shell || !bot->IsInCombat())
        return -1;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return -1;
    BotSoakPlan::Lane const lane = controller->SoakLane();
    bool const answers = std::ranges::any_of(lane.Fields(), [&](BotSoakPlan::TouchField const& field)
    {
        SpellInfo const* const touch = field.Party == group->GetGUID() ? sSpellMgr->GetSpellInfo(field.Aura, bot->GetMap()->GetDifficultyID()) : nullptr;
        return touch && BotSoakOrders::KeepsOff(shell, touch);
    });
    return answers ? lane.NextTouchMs(bot->GetGUID(), group->GetGUID(), getMSTime()) : -1;
}

float BotRotationDetail::DrawnAheadPct(Player const* member, uint32 withinMs)
{
    Group const* const group = member->GetGroup();
    BotControllerRef const controller = group ? BotControllerRef::OfObject(member) : BotControllerRef();
    if (!controller || sBotLfgMgr->IsPartyTank(member))
        return 0.0f;
    auto const windows = controller->CooldownBoard().DrawnWindows.find(group->GetGUID());
    if (windows == controller->CooldownBoard().DrawnWindows.end())
        return 0.0f;
    uint32 const now = GameTime::GetGameTimeMS();
    float heaviest = 0.0f;
    for (BotCooldownBoard::ThrowWindow const& window : windows->second)
    {
        int64 const inMs = BotCooldownPlan::Diff(window.Burst.StartMs, now);
        Unit const* const caster = ObjectAccessor::GetUnit(*member, window.Caster);
        SpellInfo const* const hit = sSpellMgr->GetSpellInfo(window.HitSpell, DIFFICULTY_NONE);
        if (inMs < 0 || inMs > int64(withinMs) || window.Burst.Chance < 0.5f || !caster || !hit)
            continue;
        heaviest = std::max(heaviest, window.Unreduced * HardestRollShareOf(member, caster, hit) * WindowTakenShare(member, caster, window.HitSpell, window.Burst.StartMs, 0, now));
    }
    return heaviest * 100.0f / float(std::max<uint64>(1, member->GetMaxHealth()));
}

namespace
{
    /// The chance that a cast bar's spell strikes \a bot: certain for its target; a spell that goes on to other members strikes one of those beside
    /// its target, each as likely.
    float CastReachChance(Spell const* cast, Player* bot)
    {
        constexpr float ARC_YD = 12.5f;
        Unit* const target = cast->m_targets.GetUnitTarget();
        if (target == bot)
            return 1.0f;
        int32 arcs = 0;
        for (SpellEffectInfo const& effect : cast->m_spellInfo->GetEffects())
            arcs = std::max(arcs, effect.ChainTargets - 1);
        Group const* const group = bot->GetGroup();
        if (arcs <= 0 || !target || !group || !target->IsWithinDist(bot, ARC_YD))
            return 0.0f;
        int32 beside = 0;
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const member = reference.GetSource(); member != target && member->IsAlive() && member->IsInMap(target) && target->IsWithinDist(member, ARC_YD))
                ++beside;
        return beside ? std::min(1.0f, float(arcs) / float(beside)) : 0.0f;
    }

    /// Whether a Spell Reflection turns \a cast back on \a mapId, a cast the party still interrupts too.
    bool TurnedBack(SpellInfo const* cast, uint32 mapId)
    {
        using Reflect = BotInstanceController::Reflect;
        Reflect const reflect = cast ? ReflectOf(cast, mapId) : Reflect::No;
        return reflect == Reflect::Yes || reflect == Reflect::Kicked;
    }

    /// The hits a Spell Reflection of \a bot turns back, each as milliseconds until it strikes and its chance to be aimed at the bot: the open
    /// casts but \a except of the creatures it fights, and those predicted within \a withinMs.
    std::vector<std::pair<uint32, float>> ReflectableHits(Player* bot, uint32 withinMs, Spell const* except)
    {
        uint32 const mapId = bot->GetMapId();
        std::vector<std::pair<uint32, float>> hits;
        for (auto const& [guid, reference] : bot->GetCombatManager().GetPvECombatRefs())
        {
            Unit* const enemy = reference->GetOther(bot);
            if (!enemy->IsAlive())
                continue;
            if (Spell const* const cast = enemy->GetCurrentSpell(CURRENT_GENERIC_SPELL); cast && cast != except && cast->getState() == SPELL_STATE_PREPARING
                && TurnedBack(cast->m_spellInfo, mapId))
                if (float const chance = CastReachChance(cast, bot); chance > 0.0f)
                    hits.emplace_back(uint32(std::max<int32>(0, cast->GetRemainingCastTime())), chance);
            std::vector<BotRotationDetail::PredictedCast> casts;
            BotRotationDetail::CollectPredictedCasts(enemy, withinMs, casts);
            for (BotRotationDetail::PredictedCast const& cast : casts)
                if (TurnedBack(cast.Info, mapId))
                    if (float const chance = AimChance(cast, enemy, bot); chance > 0.0f)
                        hits.emplace_back(cast.LandMs, chance);
        }
        return hits;
    }

    /// Whether the one charge of \a member's Spell Reflection is more likely than not gone when \a cast ends in \a leftMs.
    bool ReflectionSpentBefore(Player* member, Spell const* cast, uint32 leftMs)
    {
        float kept = 1.0f;
        for (auto const& [inMs, chance] : ReflectableHits(member, leftMs, cast))
            if (inMs < leftMs)
                kept *= 1.0f - chance;
        return 1.0f - kept >= REFLECT_MIN_CHANCE;
    }
}

bool BotRotationMgr::Reflectable(Player* bot, uint32 withinMs) const
{
    // Every spell counts by its chance to be aimed at the bot: a cast bar's target is known, a throw is drawn among several members.
    std::vector<std::pair<uint32, float>> hits = ReflectableHits(bot, withinMs + REFLECT_STANDS_MS, nullptr);
    if (std::optional<uint32> const touchMs = ReflectableTouchMs(bot, [mapId = bot->GetMapId()](SpellInfo const* info) { return TurnedBack(info, mapId); }))
        hits.emplace_back(*touchMs, 1.0f);
    std::sort(hits.begin(), hits.end());

    // The reflection goes up for the first hit from which on, while it stands, the bot is hit more likely than not.
    for (std::size_t first = 0; first < hits.size() && hits[first].first <= withinMs; ++first)
    {
        float missed = 1.0f;
        for (std::size_t next = first; next < hits.size() && hits[next].first < hits[first].first + REFLECT_STANDS_MS; ++next)
            missed *= 1.0f - hits[next].second;
        if (1.0f - missed >= REFLECT_MIN_CHANCE)
            return true;
    }
    return false;
}

Player* BotRotationMgr::ReflectorOf(Spell const* cast)
{
    static constexpr uint32 SpellReflection = 23920;
    if (!cast || !cast->m_spellInfo || cast->getState() != SPELL_STATE_PREPARING || cast->IsTriggered())
        return nullptr;
    Unit* const target = cast->m_targets.GetUnitTarget();
    Player* const member = target ? target->ToPlayer() : nullptr;
    if (!member || !member->IsAlive() || !member->HasSpell(SpellReflection) || !sBotMgr->IsBotLoggedIn(member->GetGUID()))
        return nullptr;

    // It turns back the casts of the creatures it fights (`Reflectable`): before that its rotation does not press.
    Unit* const caster = cast->GetCaster()->ToUnit();
    if (!caster || !member->GetCombatManager().IsInCombatWith(caster))
        return nullptr;

    SpellInfo const* const info = cast->m_spellInfo;
    if (ReflectOf(info, member->GetMapId()) != BotInstanceController::Reflect::Yes)
        return nullptr;

    // The core rolls the reflection as the cast ends, and the first hit it turns back spends it: a cast that ends behind another one more likely
    // than not aimed at the member is not left to it.
    int32 const leftMs = std::max<int32>(0, cast->GetRemainingCastTime());
    if (ReflectionSpentBefore(member, cast, uint32(leftMs)))
        return nullptr;
    if (Aura const* const reflection = member->GetAura(SpellReflection); reflection && reflection->GetDuration() > leftMs)
        return member;
    if (member->HasUnitState(UNIT_STATE_CONTROLLED) || member->HasAuraType(SPELL_AURA_MOD_PACIFY_SILENCE))
        return nullptr;
    return BotRotationDetail::ReadyInMs(member, sSpellMgr->AssertSpellInfo(SpellReflection, DIFFICULTY_NONE)) == 0 ? member : nullptr;
}

std::vector<BotDefensivePlan::DeclaredHit> BotRotationMgr::DeclaredRandomHits(Player* bot) const
{
    std::vector<BotDefensivePlan::DeclaredHit> out;
    if (!bot->IsInCombat())
        return out;
    std::vector<Unit*> enemies;
    AddTimelineCasters(bot, bot->GetMap(), enemies);
    float const maxHealth = float(std::max<uint64>(1, bot->GetMaxHealth()));
    // The charges the party's plan gives the bot are aimed at it.
    for (BotHazard::ChargeHit const& charge : BotHazard::ChargeHitsOn(bot->GetGUID()))
        if (Creature* const summoner = ObjectAccessor::GetCreature(*bot, charge.Summoner))
            if (SpellInfo const* const hit = sSpellMgr->GetSpellInfo(charge.SpellId, bot->GetMap()->GetDifficultyID()))
            {
                bool learned = false;
                BotDefensivePlan::DeclaredHit declared;
                declared.InMs = uint32(std::max<int64>(charge.LandsAtMs - GameTime::GetGameTimeMS(), 0));
                declared.Own = true;
                declared.MeanPct = EstimateHitDamage(summoner, hit, bot, nullptr, learned, declared.InMs) * 100.0f / maxHealth;
                declared.Pct = declared.MeanPct * HardestRollShareOf(bot, summoner, hit);
                declared.Caster = charge.Summoner;
                declared.Physical = hit->GetSchoolMask() == SPELL_SCHOOL_MASK_NORMAL;
                declared.Spell = hit->Id;
                out.push_back(declared);
            }
    for (Unit* const enemy : enemies)
    {
        std::vector<ScriptedCastTimeline::UpcomingCast> casts;
        dynamic_cast<ScriptedCastTimeline const*>(enemy->ToCreature()->AI())->GetUpcomingCasts(casts);
        Difficulty const difficulty = enemy->GetMap()->GetDifficultyID();
        for (ScriptedCastTimeline::UpcomingCast const& cast : casts)
        {
            bool const own = cast.Unit == bot->GetGUID();
            if (!own && (!cast.Unit.IsEmpty() || cast.Kind != ScriptedCastTimeline::Target::Random || cast.Targets < 2))
                continue;
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(cast.SpellId, difficulty);
            SpellInfo const* const hit = cast.HitSpellId ? sSpellMgr->GetSpellInfo(cast.HitSpellId, difficulty) : info;
            if (!info || !hit)
                continue;
            BotDefensivePlan::DeclaredHit declared;
            declared.InMs = uint32(std::max<int64>(0, (cast.Due + cast.FirstHit).count())) + uint32(std::max<int32>(0, int32(info->CalcCastTime())));
            declared.Own = own;
            declared.Spell = hit->Id;
            if (own)
            {
                bool learned = false;
                declared.MeanPct = EstimateHitDamage(enemy, hit, bot, nullptr, learned, declared.InMs) * 100.0f / maxHealth;
                declared.Pct = declared.MeanPct * HardestRollShareOf(bot, enemy, hit);
                declared.Caster = enemy->GetGUID();
                declared.Physical = hit->GetSchoolMask() == SPELL_SCHOOL_MASK_NORMAL;
            }
            out.push_back(declared);
        }
    }
    return out;
}

bool BotRotationMgr::TrinketHeld(Player* bot) const
{
    Group const* const group = bot->GetGroup();
    if (!group)
        return false;
    std::optional<BotConsumables::PartyShield> const shield = BotConsumables::PartyShieldTrinket(bot);
    if (!shield)
        return false;
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return false;
    auto const shields = controller->CooldownBoard().PartyShields.find(group->GetGUID());
    return shields != controller->CooldownBoard().PartyShields.end()
        && BotDefensivePlan::GuardKept(shields->second, bot->GetGUID(), shield->Spell, GameTime::GetGameTimeMS(), BOT_PARTY_SHIELD_FIRST_MS);
}

int32 BotRotationMgr::RaidDamageMs(Player* bot) const
{
    Group const* const group = bot->GetGroup();
    if (!group || !bot->IsInCombat())
        return -1;
    uint32 const now = GameTime::GetGameTimeMS();
    std::vector<Upcoming> windows;
    std::vector<BotCooldownBoard::TankHit> tankHits;
    CollectUpcoming(bot, group->GetGUID(), now, windows, tankHits);
    if (windows.empty())
        return -1;

    uint32 sincePull = BOT_RAID_DAMAGE_OPENING_MS;
    if (BotControllerRef const controller = BotControllerRef::OfObject(bot))
    {
        auto const& parties = controller->PullPlanBoard().Parties;
        if (auto const plan = parties.find(group->GetGUID()); plan != parties.end() && plan->second.Engaged)
            sincePull = GetMSTimeDiffToNow(plan->second.PullMs);
    }

    int64 next = -1;
    for (Upcoming const& upcoming : windows)
    {
        // Raid damage lands on the whole party.
        if (upcoming.Window.Struck < 1.0f)
            continue;
        // No damage lands before the cast ends, wherever the window begins.
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(upcoming.Window.DriverSpell, bot->GetMap()->GetDifficultyID());
        uint32 const castEnd = upcoming.DueMs + (info ? uint32(std::max<int32>(int32(info->CalcCastTime()), 0)) : 0);
        int64 const landsIn = std::max(BotCooldownPlan::Diff(upcoming.Window.StartMs, now), BotCooldownPlan::Diff(castEnd, now));
        if (landsIn >= 0 && int64(sincePull) + landsIn >= int64(BOT_RAID_DAMAGE_OPENING_MS) && (next < 0 || landsIn < next))
            next = landsIn;
    }
    return int32(next);
}
