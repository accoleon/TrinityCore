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

#include "BotRootOrders.h"
#include "BotAI.h"
#include "BotBurstOrders.h"
#include "BotEventLog.h"
#include "BotInstanceController.h"
#include "BotLeapLanding.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotPullApproachOrders.h"
#include "BotRootBreak.h"
#include "BotRotationMgr.h"
#include "BotSoakPlanner.h"
#include "BotSteer.h"
#include "BotRotationMgrInternal.h"
#include "BotShelterOrders.h"
#include "CellImpl.h"
#include "Creature.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "TemporarySummon.h"
#include "Timer.h"
#include <algorithm>
#include <array>
#include <optional>

namespace Rules = BotRootBreak;

namespace
{
    /// Whom a spell of the catalogue is cast at.
    enum class Aim : uint8 { Self, Ally, Enemy };
    /// What a spell of the catalogue ends.
    enum class Ends : uint8 { Root, Slow, Both };

    struct Row
    {
        uint32 Spell;
        Rules::Cost Price;
        Aim At = Aim::Self;
        uint32 Needs = 0;           // the talent without which it ends no root
        uint32 AlsoCaster = 0;      // the talent with which it frees its caster too when it is cast on another member
        uint32 Blocks = 0;          // an aura that forbids it, or keeps it from ending a root
        uint32 Becomes = 0;         // the spell a talent puts in its place that ends a root as well; any other one does not
        Ends What = Ends::Root;
    };

    constexpr uint32 CAT_FORM = 768, BEAR_FORM = 5487;

    /// The spells of the classes and races that end a root, by the client data and the logged casts that ended one, and those that end a slow. Not listed, since they end
    /// neither or belong to another plan: Wind Rush Totem 192077 (Jet Stream: it frees who passes it), Demonic Circle: Teleport 48020 without Soulburn, Shimmer 212653, Ice Cold 414658, Avatar 107574, Stampeding Roar 77764, Shadowmeld 58984, Aspect of the Turtle 186265.
    constexpr std::array<Row, 25> CATALOGUE =
    { {
        { 1044,   Rules::Cost::Free,     Aim::Ally,  0,      305394, 0, 0, Ends::Both }, // Blessing of Freedom; Unbound Freedom
        { 116841, Rules::Cost::Free,     Aim::Ally,  0,      0, 0, 0, Ends::Both }, // Tiger's Lust
        { 58875,  Rules::Cost::Free,     Aim::Self,  0,      0, 0, 0, Ends::Both }, // Spirit Walk
        { 212552, Rules::Cost::Moves,    Aim::Self,  0,      0, 0, 0, Ends::Both }, // Wraith Walk: its caster does nothing else meanwhile
        { 20589,  Rules::Cost::Free,     Aim::Self,  0,      0, 0, 0, Ends::Both }, // Escape Artist
        { 100,    Rules::Cost::Free,     Aim::Enemy, 444776, 0, 458386, 0, Ends::Both }, // Charge with Relentless Pursuit, once in 30 seconds
        { 227847, Rules::Cost::Damage,   Aim::Self,  0,      0, 0, 446035 }, // Bladestorm, and the one a Slayer has in its place
        { CAT_FORM, Rules::Cost::Form,    Aim::Self,  0,      0, 0, 0, Ends::Both }, // Cat Form
        { BEAR_FORM, Rules::Cost::Form,   Aim::Self,  0,      0, 0, 0, Ends::Both }, // Bear Form
        { 1953,   Rules::Cost::Moves }, // Blink; Shimmer in its place ends none
        { 781,    Rules::Cost::Moves,    Aim::Self,  109215, 0, 0, 0, Ends::Both }, // Disengage with Posthaste
        { 1856,   Rules::Cost::Immunity }, // Vanish
        { 31224,  Rules::Cost::Immunity }, // Cloak of Shadows
        { 642,    Rules::Cost::Life,     Aim::Self,  0,      0, 25771 }, // Divine Shield; Forbearance
        { 45438,  Rules::Cost::Life,     Aim::Self,  0,      0, 41425 }, // Ice Block; Hypothermia
        { 47585,  Rules::Cost::Life }, // Dispersion
        { 370960, Rules::Cost::Life }, // Emerald Communion
        { 53271,  Rules::Cost::Free,     Aim::Ally }, // Master's Call
        { 48265,  Rules::Cost::Free,     Aim::Self,  0,      0, 0, 0, Ends::Slow }, // Death's Advance: no slow takes its caster below its own speed
        { 586,    Rules::Cost::Free,     Aim::Self,  108942, 0, 0, 0, Ends::Slow }, // Fade with Phantasm
        { 18499,  Rules::Cost::Free,     Aim::Self,  1271925, 0, 0, 0, Ends::Slow }, // Berserker Rage with Fearless
        { 235450, Rules::Cost::Free,     Aim::Self,  386828, 0, 0, 0, Ends::Slow }, // Prismatic Barrier with Energized Barriers
        { 235313, Rules::Cost::Free,     Aim::Self,  386828, 0, 0, 0, Ends::Slow }, // Blazing Barrier with Energized Barriers
        { 11426,  Rules::Cost::Free,     Aim::Self,  386828, 0, 0, 0, Ends::Slow }, // Ice Barrier with Energized Barriers
        { 198793, Rules::Cost::Moves,    Aim::Self,  0,      0, 0, 0, Ends::Slow } // Vengeful Retreat
    } };

    /// The spells under which no harmful magic effect is applied to their caster: a prison that lands does not hold it. One that already does comes back as the spell ends.
    constexpr std::array<uint32, 1> PREVENTING = { 48707 }; // Anti-Magic Shell

    constexpr float PRISON_SEARCH_YD = 10.0f;
    /// A cast ordered this long ago and not begun is given to somebody else.
    constexpr uint32 ORDER_MS = 3000;
    /// The root is gone this long after the cast, or the cast ends none.
    constexpr uint32 EFFECT_MS = 600;
    /// A cast of its own that ends within this is not broken for the freeing one.
    constexpr uint32 SHORT_CAST_MS = 500;

    std::string NameOf(uint32 spell)
    {
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
        return info ? (*info->SpellName)[LOCALE_enUS] : "";
    }

    bool CanAct(Player const* member)
    {
        return !member->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING);
    }

    /// The slows on \a member with their amounts, for its rows, and what is left of the longest one (-1: it has no end); false: there is none.
    bool SlowsOf(Player const* member, int32& leftMs, std::string* names = nullptr)
    {
        bool slowed = false;
        leftMs = 0;
        for (AuraEffect const* const effect : member->GetAuraEffectsByType(SPELL_AURA_MOD_DECREASE_SPEED))
        {
            if (effect->GetAmount() >= 0)
                continue;
            int32 const left = effect->GetBase()->GetDuration();
            leftMs = !slowed ? left : leftMs < 0 || left < 0 ? -1 : std::max(leftMs, left);
            slowed = true;
            if (names)
                *names += Trinity::StringFormat("{}{} {} {}%", names->empty() ? "" : ", ", effect->GetId(), NameOf(effect->GetId()), effect->GetAmount());
        }
        return slowed;
    }

    bool SlowedDown(Player const* member)
    {
        int32 leftMs = 0;
        bool const slowed = SlowsOf(member, leftMs);
        return Rules::HeldBySlow(member->GetSpeedRate(MOVE_RUN), slowed, leftMs);
    }

    /// A prison or slows keep \a member where it stands.
    bool Kept(Player const* member) { return BotPullApproachOrders::Imprisoned(member) || SlowedDown(member); }

    /// Whether \a member is under way to a circle it is ordered to stand in.
    bool WalksToCircle(BotInstanceController& controller, Player const* member)
    {
        BotOrder::Order const* const order = controller.SoakLane().OpenOrderOf(member->GetGUID());
        return order && order->State != BotOrder::OrderState::Fired;
    }

    /// The centre of the circle \a bot is ordered to stand in; its own place when the circle forms on it.
    std::optional<Position> CircleOf(Player const* bot)
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        BotOrder::Order const* const order = controller ? controller->SoakLane().OpenOrderOf(bot->GetGUID()) : nullptr;
        if (!order)
            return std::nullopt;
        return order->Soak.Marked ? bot->GetPosition() : Position(order->Soak.X, order->Soak.Y, bot->GetPositionZ());
    }

    /// A row as slows take a member below `HELD_SPEED_RATE`, with every slow on it, and one as it is over it again.
    void NoteSlowed(BotRootOrders::State& state, Player* member, uint32 now)
    {
        int32 leftMs = 0;
        std::string names;
        bool const slow = member->GetSpeedRate(MOVE_RUN) < Rules::HELD_SPEED_RATE;
        auto const known = state.SlowSinceMs.find(member->GetGUID());
        if (slow == (known != state.SlowSinceMs.end()))
            return;
        SlowsOf(member, leftMs, &names);
        BotEvent("Group", "controller", "run_slowed").Bot(member).By("framework").Str("what", slow ? "begin" : "end").Real("rate", member->GetSpeedRate(MOVE_RUN))
            .Str("slows", names).Int("left_ms", leftMs).UInt("lasted_ms", slow ? 0 : getMSTimeDiff(known->second, now)).Bool("leg_ended", !slow && BotSteer::EndSlowedLeg(member)).Emit();
        if (slow)
            state.SlowSinceMs.emplace(member->GetGUID(), now);
        else
            state.SlowSinceMs.erase(known);
    }

    /// The spell \a member's button casts now, when it can pay for it and it is not on cooldown; null: it cannot.
    SpellInfo const* ReadySpell(Player* member, Row const& row)
    {
        SpellInfo const* const base = sSpellMgr->GetSpellInfo(row.Spell, DIFFICULTY_NONE);
        if (!base || !member->HasSpell(row.Spell) || (row.Needs && !member->HasAura(row.Needs)) || (row.Blocks && member->HasAura(row.Blocks)))
            return nullptr;
        // Entering the form it is in again ends a root as well as another form does, and costs no way back into it.
        if (row.Price == Rules::Cost::Form)
            if (ShapeshiftForm const form = member->GetShapeshiftForm();
                (form == FORM_CAT_FORM || form == FORM_BEAR_FORM) && row.Spell != (form == FORM_CAT_FORM ? CAT_FORM : BEAR_FORM))
                return nullptr;
        SpellInfo const* const info = static_cast<Unit const*>(member)->GetCastSpellInfo(base).SpellInfo;
        if (!info || (info->Id != row.Spell && info->Id != row.Becomes) || !member->GetSpellHistory()->IsReady(info))
            return nullptr;
        for (SpellPowerCost const& price : info->CalcPowerCost(member, info->GetSchoolMask()))
            if (price.Amount > 0 && price.Power != POWER_HEALTH && member->GetPower(price.Power) < price.Amount)
                return nullptr;
        return info;
    }

    /// A druid that enters the form it is in again ends its root and keeps the form: that costs nothing but the auras bound to it (`ShedsArmor`).
    Rules::Cost PriceOf(Player const* member, Row const& row)
    {
        ShapeshiftForm const own = row.Spell == CAT_FORM ? FORM_CAT_FORM : FORM_BEAR_FORM;
        return row.Price == Rules::Cost::Form && member->GetShapeshiftForm() == own ? Rules::Cost::Free : row.Price;
    }

    /// Whether entering its form again ends an aura that guards \a member: a timed one of its own that lasts no longer than the form (Ironfur, Frenzied Regeneration).
    bool ShedsArmor(Player const* member, Row const& row)
    {
        if (row.Price != Rules::Cost::Form)
            return false;
        Unit::AuraApplicationMap const& auras = member->GetAppliedAuras();
        return std::any_of(auras.begin(), auras.end(), [&](auto const& entry)
        {
            Aura const* const aura = entry.second->GetBase();
            return entry.second->IsPositive() && aura->GetDuration() > 0 && aura->IsRemovedOnShapeLost(const_cast<Player*>(member));
        });
    }

    /// An enemy of the party's fight \a member can cast \a info at from where it is held.
    Unit* EnemyFor(Player* member, SpellInfo const* info)
    {
        Unit* pick = nullptr;
        for (Unit* const enemy : BotAI::PartyFightEnemies(member))
        {
            float const yd = member->GetDistance(enemy);
            if (!enemy->IsAlive() || yd < info->GetMinRange(false) || yd > info->GetMaxRange(false, member) || !member->IsValidAttackTarget(enemy)
                || !member->IsWithinLOSInMap(enemy))
                continue;
            if (!pick || yd < member->GetDistance(pick))
                pick = enemy;
        }
        return pick;
    }

    float PrisonPct(Player* prisoner)
    {
        auto const holds = [prisoner](Unit* unit)
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            TempSummon const* const summon = creature && creature->IsAlive() ? creature->ToTempSummon() : nullptr;
            return summon && summon->GetSummonerGUID() == prisoner->GetGUID() && !creature->IsControlledByPlayer();
        };
        std::vector<Unit*> found;
        Trinity::UnitListSearcher searcher(prisoner->GetPhaseShift(), found, holds);
        Cell::VisitAllObjects(prisoner->GetPositionX(), prisoner->GetPositionY(), prisoner->GetMap(), searcher, PRISON_SEARCH_YD);
        return found.empty() ? 100.0f : found.front()->GetHealthPct();
    }

    /// The walk of \a caster to \a prisoner over the edge of the area that bars its cast; false: it cannot go now. The strike of the prisoner's jailer is timed by
    /// `BotRootBreak::WalksTo`.
    bool WalkTo(Player const* caster, BotAI const& ai, Player const* prisoner, BotRootOrders::Walk& walk)
    {
        constexpr float LEAST_PCT = 50.0f;
        if (caster->GetHealthPct() < LEAST_PCT || !BotPullApproachOrders::Imprisoned(prisoner))
            return false;
        Creature const* const jailer = BotPullApproachOrders::JailerOf(prisoner);
        walk.Target = prisoner->GetGUID();
        walk.Jailer = jailer ? jailer->GetGUID() : ObjectGuid::Empty;
        walk.BarAura = ai.InterferenceBetween(prisoner, walk.Source);
        return walk.BarAura && ai.CanCross(prisoner, walk.Source, walk.Jailer);
    }

    std::vector<Player*> LivingMembers(Group const* group, Map const* map)
    {
        std::vector<Player*> members;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->GetMap() == map && member->IsAlive())
                members.push_back(member);
        return members;
    }

}

void BotRootOrders::Plan(BotInstanceController& controller, Map* map)
{
    uint32 const now = getMSTime();
    State& state = controller.RootState();
    std::vector<ObjectGuid> const groups = controller.RunGroups();
    std::erase_if(state.Parties, [&](auto const& entry) { return std::find(groups.begin(), groups.end(), entry.first) == groups.end(); });
    for (ObjectGuid const& groupGuid : groups)
    {
        Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
        if (!group || group->isRaidGroup())
            continue;
        std::vector<Player*> const members = LivingMembers(group, map);
        Party& party = state.Parties[groupGuid];
        for (Player* const member : members)
            NoteSlowed(state, member, now);
        if (std::none_of(members.begin(), members.end(), Kept))
        {
            party = {};
            continue;
        }
        bool const fresh = !party.SinceMs;
        if (fresh)
            party.SinceMs = now ? now : 1;

        // What became of the casts ordered.
        for (auto itr = party.Orders.begin(); itr != party.Orders.end();)
        {
            Order const& order = itr->second;
            Player const* const target = ObjectAccessor::GetPlayer(map, order.Target);
            bool const held = target && target->IsAlive() && Kept(target);
            bool const late = getMSTimeDiff(order.FiredMs ? order.FiredMs : order.IssuedMs, now) > (order.FiredMs ? EFFECT_MS : ORDER_MS);
            if (held && late)
                party.Failed.emplace(itr->first, order.Spell);
            if (!held || late)
                itr = party.Orders.erase(itr);
            else
                ++itr;
        }

        std::vector<Rules::Prisoner> prisoners;
        std::vector<Rules::Release> releases;
        std::map<std::pair<std::size_t, std::size_t>, Walk> walks;      // caster and prisoner, by their places in `members`
        int32 strikeMs = -1;
        auto const healer = std::find_if(members.begin(), members.end(), [](Player const* member) { return sBotRotationMgr->IsPartyHealer(member); });
        for (std::size_t i = 0; i < members.size(); ++i)
        {
            Player* const member = members[i];
            Rules::Prisoner prisoner;
            prisoner.Held = BotPullApproachOrders::Imprisoned(member);
            prisoner.Tank = sBotLfgMgr->IsPartyTank(member);
            prisoner.Healer = BotAI::HoldsHealerPosture(member);
            prisoner.Melee = BotAI::ResolveCombatPosture(member) == BotAI::CombatPosture::Melee;
            prisoner.Slowed = SlowedDown(member);
            prisoner.Walks = prisoner.Slowed && WalksToCircle(controller, member);
            prisoner.Attacked = !member->getAttackers().empty();
            if (!prisoner.Held && prisoner.Slowed)
                prisoner.Freed = EndsSoon(controller, member);
            if (!prisoner.Held)
                party.HeldSinceMs.erase(member->GetGUID());
            if (prisoner.Held)
            {
                prisoner.HeldMs = getMSTimeDiff(party.HeldSinceMs.try_emplace(member->GetGUID(), now).first->second, now);
                prisoner.PrisonPct = PrisonPct(member);
                prisoner.Freed = EndsSoon(controller, member);
                prisoner.HealthPct = member->GetHealthPct();
                prisoner.Alone = healer == members.end()
                    || (*healer != member && (!(*healer)->IsWithinDistInMap(member, sBotRotationMgr->HealRange(*healer)) || !(*healer)->IsWithinLOSInMap(member)));
                prisoner.Exposed = !prisoner.Tank && BotShelterOrders::HeldOutside(member, -1);
                if (Creature const* const jailer = BotPullApproachOrders::JailerOf(member))
                {
                    float yd = 0.0f;
                    uint32 strike = 0;
                    int32 const ms = BotPullApproachOrders::JailerStrikesMs(jailer, &yd, &strike);
                    SpellInfo const* const strikeInfo = strike ? sSpellMgr->GetSpellInfo(strike, DIFFICULTY_NONE) : nullptr;
                    prisoner.Leads = prisoner.Tank && ms >= 0 && strikeInfo && jailer->GetVictim() == member
                        && Rules::LeadsAway(prisoner.HealthPct, ms, int32(strikeInfo->CalcCastTime()));
                    float const atYd = BotPullApproachOrders::JailerStrikeYd(jailer, member);
                    prisoner.InStrike = ms >= 0 && yd > 0.0f && atYd <= yd + member->GetCombatReach();
                    if (prisoner.InStrike)
                        prisoner.LeaveMs = uint32((yd + member->GetCombatReach() - atYd) / std::max(member->GetSpeed(MOVE_RUN), 1.0f) * 1000.0f);
                    prisoner.Outlives = prisoner.Tank && prisoner.InStrike && BotPullApproachOrders::OutlivesStrike(jailer, member);
                    if (ms >= 0 && (strikeMs < 0 || ms < strikeMs))
                        strikeMs = ms;
                }
            }
            prisoners.push_back(prisoner);
            if (!sBotMgr->IsBotLoggedIn(member->GetGUID()) || party.Orders.count(member->GetGUID()) || !CanAct(member))
                continue;
            for (Row const& row : CATALOGUE)
            {
                SpellInfo const* const info = party.Failed.count({ member->GetGUID(), row.Spell }) ? nullptr : ReadySpell(member, row);
                if (!info || (row.At == Aim::Enemy && ((!prisoner.Held && !prisoner.Slowed) || !EnemyFor(member, info))))
                    continue;
                Rules::Release release;
                release.Caster = i;
                release.Spell = row.Spell;
                release.Price = PriceOf(member, row);
                release.ShedsArmor = prisoner.Tank && ShedsArmor(member, row);
                release.ForAlly = row.At == Aim::Ally;
                release.EndsRoot = row.What != Ends::Slow;
                release.EndsSlow = row.What != Ends::Root;
                release.AlsoCaster = row.AlsoCaster && member->HasAura(row.AlsoCaster);
                release.Kept = BotBurstOrders::KeptForSoak(member, row.Spell) && !BotRotationDetail::DiesSoon(member);
                // The recovery of a spell with charges stands in its charge category.
                release.RecoveryMs = std::max({ info->RecoveryTime, info->CategoryRecoveryTime,
                    info->ChargeCategoryId ? uint32(std::max(0, member->GetSpellHistory()->GetChargeRecoveryTime(info->ChargeCategoryId))) : 0u });
                BotAI const* const ai = release.ForAlly ? dynamic_cast<BotAI const*>(member->GetAI()) : nullptr;
                if (release.ForAlly)
                    for (std::size_t other = 0; other < members.size(); ++other)
                    {
                        if (other == i || !member->IsWithinDistInMap(members[other], info->GetMaxRange(true, member)) || !member->IsWithinLOSInMap(members[other]))
                            continue;
                        if (!ai || !ai->InterferenceRefuses(members[other]))
                            release.InReach.push_back(other);
                        else if (Walk walk; WalkTo(member, *ai, members[other], walk))
                        {
                            release.OutOfReach.push_back({ other, uint32(member->GetExactDist2d(members[other]) / std::max(member->GetSpeed(MOVE_RUN), 1.0f) * 1000.0f) });
                            walks[{ i, other }] = walk;
                        }
                    }
                releases.push_back(std::move(release));
            }
        }

        // The first member in the jailer's fight knows its next prison.
        int32 nextPrisonMs = -1;
        for (std::size_t i = 0; i < members.size() && nextPrisonMs < 0; ++i)
            if (prisoners[i].Held)
                nextPrisonMs = BotPullApproachOrders::NextPrisonMs(members[i]);
        for (Rules::Release& release : releases)
            release.AwaitsStrike = Rules::MayAwaitStrike(release) && Rules::KeptForStrike(release.RecoveryMs, strikeMs, nextPrisonMs);

        if (fresh)
        {
            std::string ready;
            for (Rules::Release const& release : releases)
                ready += (ready.empty() ? "" : ", ") + members[release.Caster]->GetName() + ": " + NameOf(release.Spell)
                    + (release.AwaitsStrike ? " (kept for the strike)" : "");
            BotEvent("Group", "controller", "root_wave").By("framework").UInt("party", groupGuid.GetCounter())
                .UInt("held", uint32(std::count_if(prisoners.begin(), prisoners.end(), [](Rules::Prisoner const& prisoner) { return prisoner.Held; })))
                .UInt("slowed", uint32(std::count_if(prisoners.begin(), prisoners.end(), [](Rules::Prisoner const& prisoner) { return prisoner.Slowed; })))
                .UInt("in_strike", uint32(std::count_if(prisoners.begin(), prisoners.end(), [](Rules::Prisoner const& prisoner) { return prisoner.InStrike; })))
                .Int("strike_ms", strikeMs).Int("next_prison_ms", nextPrisonMs).Str("ready", ready).UInt("instance_id", map->GetInstanceId()).Emit();
        }
        std::map<ObjectGuid, Walk> const before = std::move(party.Walks);
        party.Walks.clear();
        for (Rules::Answer const& answer : Rules::Answers(prisoners, releases, strikeMs))
        {
            Player* const caster = members[answer.Caster];
            Player* const target = members[answer.Target];
            if (answer.Walks)
            {
                Walk& walk = party.Walks[caster->GetGUID()];
                walk = walks[{ answer.Caster, answer.Target }];
                walk.Spell = answer.Spell;
                auto const under = before.find(caster->GetGUID());
                walk.SinceMs = under != before.end() && under->second.Target == walk.Target ? under->second.SinceMs : now;
                if (walk.SinceMs == now)
                    BotEvent("Group", "controller", "root_walk").Bot(caster).By("framework").UInt("spell", answer.Spell).Str("name", NameOf(answer.Spell))
                        .Str("target", target->GetName()).UInt("bar_aura", walk.BarAura).Real("yd", caster->GetExactDist2d(target)).Int("strike_ms", strikeMs)
                        .Bool("in_strike", prisoners[answer.Target].InStrike).Bool("exposed", prisoners[answer.Target].Exposed)
                        .UInt("instance_id", map->GetInstanceId()).Emit();
                continue;
            }
            Order& order = party.Orders[caster->GetGUID()];
            order = { target->GetGUID(), answer.Spell, now, 0, answer.Both };
            BotEvent("Group", "controller", "root_order").Bot(caster).By("framework").UInt("spell", answer.Spell).Str("name", NameOf(answer.Spell))
                .Str("target", target->GetName()).Bool("both", answer.Both).UInt("after_ms", getMSTimeDiff(party.SinceMs, now)).Int("strike_ms", strikeMs)
                .Bool("in_strike", prisoners[answer.Target].InStrike).Bool("slowed", prisoners[answer.Target].Slowed).Real("prison_pct", prisoners[answer.Target].PrisonPct)
                .UInt("held_ms", prisoners[answer.Target].HeldMs)
                .UInt("instance_id", map->GetInstanceId()).Emit();
        }
        // The caster holds its place on the prisoner's side until its cast is out.
        for (auto const& [caster, walk] : before)
            if (auto const order = party.Orders.find(caster); order != party.Orders.end() && order->second.Target == walk.Target && !order->second.FiredMs)
                party.Walks.emplace(caster, walk);
    }
}

bool BotRootOrders::EndsSoon(BotInstanceController& controller, Player const* prisoner)
{
    Group const* const group = prisoner->GetGroup();
    if (!group)
        return false;
    auto const party = controller.RootState().Parties.find(group->GetGUID());
    return party != controller.RootState().Parties.end() && std::any_of(party->second.Orders.begin(), party->second.Orders.end(), [&](auto const& entry)
    {
        return entry.second.Target == prisoner->GetGUID() || (entry.second.Both && entry.first == prisoner->GetGUID());
    });
}

bool BotRootOrders::FreesItself(Player* tank)
{
    return sBotMgr->IsBotLoggedIn(tank->GetGUID()) && CanAct(tank) && std::ranges::any_of(CATALOGUE, [tank](Row const& row)
    {
        return row.Price == Rules::Cost::Form && PriceOf(tank, row) == Rules::Cost::Free && ReadySpell(tank, row);
    });
}

void BotRootOrders::Act(Player* bot)
{
    Group const* const group = bot->GetGroup();
    if (!group || !bot->IsAlive() || !CanAct(bot))
        return;
    for (uint32 const spell : PREVENTING)
    {
        SpellInfo const* const info = bot->HasSpell(spell) ? ReadySpell(bot, { spell, Rules::Cost::Immunity }) : nullptr;
        if (!info || BotAI::GlobalCooldownBars(bot, info) || BotBurstOrders::KeptForSoak(bot, spell))
            continue;
        int32 const prisonMs = BotPullApproachOrders::NextPrisonMs(bot);
        if (!Rules::Prevents(BotPullApproachOrders::Imprisoned(bot), prisonMs))
            continue;
        BotCastSiteScope const castSite(BotCastSite::Rotation);
        SpellCastResult const result = bot->CastSpell(bot, info->Id);
        BotEvent("Combat", "rotation", "root_prevent").Bot(bot).UInt("spell", info->Id).Str("name", NameOf(info->Id)).Int("prison_ms", prisonMs)
            .Int("cast_result", int32(result)).Emit();
    }
    Order order;
    uint32 sinceMs = 0;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
            return;
        auto const party = controller->RootState().Parties.find(group->GetGUID());
        if (party == controller->RootState().Parties.end())
            return;
        auto const own = party->second.Orders.find(bot->GetGUID());
        if (own == party->second.Orders.end() || own->second.FiredMs)
            return;
        order = own->second;
        sinceMs = party->second.SinceMs;
    }
    auto const row = std::find_if(CATALOGUE.begin(), CATALOGUE.end(), [&](Row const& one) { return one.Spell == order.Spell; });
    Player* const target = ObjectAccessor::GetPlayer(*bot, order.Target);
    if (row == CATALOGUE.end() || !target || !Kept(target))
        return;
    SpellInfo const* const base = sSpellMgr->GetSpellInfo(order.Spell, DIFFICULTY_NONE);
    Unit::GetCastSpellInfoResult const resolved = static_cast<Unit const*>(bot)->GetCastSpellInfo(base);
    SpellInfo const* const info = resolved.SpellInfo ? resolved.SpellInfo : base;
    if (BotAI::GlobalCooldownBars(bot, info))
        return;
    int32 strikeMs = -1;
    bool inStrike = false;
    uint32 leaveMs = 0;
    if (Creature const* const jailer = BotPullApproachOrders::Imprisoned(target) ? BotPullApproachOrders::JailerOf(target) : nullptr)
    {
        float yd = 0.0f;
        strikeMs = BotPullApproachOrders::JailerStrikesMs(jailer, &yd);
        float const atYd = BotPullApproachOrders::JailerStrikeYd(jailer, target);
        inStrike = strikeMs >= 0 && yd > 0.0f && atYd <= yd + target->GetCombatReach();
        if (inStrike)
            leaveMs = uint32((yd + target->GetCombatReach() - atYd) / std::max(target->GetSpeed(MOVE_RUN), 1.0f) * 1000.0f);
    }
    constexpr uint32 DispelGcdMs = 1500;
    if (info->StartRecoveryTime && Rules::DispelFirst(DispelGcdMs, inStrike, strikeMs, leaveMs) && sBotRotationMgr->DeadlyDispelWaits(bot))
        return;
    // A heal under way is finished while the prisoner still gets out after it, and any cast that ends in a moment.
    for (CurrentSpellTypes const slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
        if (Spell const* const current = bot->GetCurrentSpell(slot))
        {
            bool const heals = current->GetSpellInfo()->IsPositive();
            if ((heals && slot == CURRENT_GENERIC_SPELL && Rules::FinishesHeal(current->GetTimer(), inStrike, strikeMs, leaveMs)) || (current->GetTimer() > 0 && uint32(current->GetTimer()) <= SHORT_CAST_MS))
                return;
            bot->InterruptNonMeleeSpells(false);
            break;
        }
    Unit* const aim = row->At == Aim::Enemy ? EnemyFor(bot, info) : row->At == Aim::Ally ? static_cast<Unit*>(target) : bot;
    SpellCastResult result = SPELL_FAILED_BAD_TARGETS;
    // One that throws its caster along its facing goes toward the circle the bot is on its way to, where its landing is free.
    char const* landing = nullptr;
    if (aim == bot && BotLeapLanding::CarryOf(info).Yd > 0.0f)
    {
        std::optional<Position> const circle = CircleOf(bot);
        float facing = 0.0f;
        landing = BotLeapLanding::Refused(bot, info, { .Goal = circle ? &*circle : nullptr, .Escapes = true }, facing);
        if (!landing)
            BotLeapLanding::Turn(bot, facing);
    }
    if (landing)
        result = SPELL_FAILED_NOPATH;
    else if (aim)
    {
        BotCastSiteScope const castSite(BotCastSite::Rotation);
        if (row->At == Aim::Enemy)
            BotAI::FaceForAction(bot, aim);
        result = bot->CastSpell(aim, info->Id, CastSpellExtraArgs(resolved.TriggerFlag));
    }
    uint32 const now = getMSTime();
    if (BotControllerRef const controller = BotControllerRef::OfObject(bot))
        if (auto const party = controller->RootState().Parties.find(group->GetGUID()); party != controller->RootState().Parties.end())
        {
            if (result != SPELL_CAST_OK)
            {
                party->second.Orders.erase(bot->GetGUID());
                if (!Rules::AsksAgain(result))
                    party->second.Failed.emplace(bot->GetGUID(), order.Spell);
            }
            else if (auto const own = party->second.Orders.find(bot->GetGUID()); own != party->second.Orders.end())
                own->second.FiredMs = now ? now : 1;
        }
    BotEvent("Combat", "rotation", "root_free").Bot(bot).UInt("spell", info->Id).Str("name", NameOf(info->Id)).Str("target", target->GetName())
        .UInt("target_guid", target->GetGUID().GetCounter()).Bool("both", order.Both).UInt("after_ms", getMSTimeDiff(sinceMs, now)).Int("cast_result", int32(result))
        .Str("landing", landing ? landing : "")
        .Bool("still_held", Kept(target)).Bool("self_held", Kept(bot)).Emit();
}

bool BotRootOrders::Keeps(Player const* bot, uint32 spell)
{
    if (!spell || std::none_of(CATALOGUE.begin(), CATALOGUE.end(), [&](Row const& row) { return row.Spell == spell && row.Price == Rules::Cost::Damage; }))
        return false;
    return Rules::KeepsForPrison(BotPullApproachOrders::Imprisoned(bot), BotPullApproachOrders::NextPrisonMs(bot));
}

bool BotRootOrders::KeptForStrike(Player const* bot, uint32 spell)
{
    return std::any_of(CATALOGUE.begin(), CATALOGUE.end(), [&](Row const& row) { return row.Spell == spell && row.Price == Rules::Cost::Life; })
        && BotPullApproachOrders::NextPrisonMs(bot) >= 0;
}
