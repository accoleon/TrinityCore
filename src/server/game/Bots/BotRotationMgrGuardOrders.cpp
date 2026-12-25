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
#include "BotPullApproachOrders.h"
#include "BotAuraLoss.h"
#include "BotBlowHeal.h"
#include "BotBurstOrders.h"
#include "BotConsumables.h"
#include "BotAI.h"
#include "BotDungeonMgr.h"
#include "BotEventLog.h"
#include "BotInstanceController.h"
#include "BotOrderEmit.h"
#include "BotQuestMgr.h"
#include "BotRotationMgrInternal.h"
#include "BotTankRelief.h"
#include "BotTimeline.h"
#include "GameTime.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Spell.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "Timer.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <mutex>

using namespace BotRotationDetail;

namespace
{
    using BotBurstPlan::Action;
    using BotBurstPlan::Cover;

    BotBlowHeal::Config const BLOW;
    constexpr uint32 PARTY_MEMBERS = 5;
    // The melee of a pack takes a member's health in many swings: such a death counts from this health on. A hit that kills counts at any.
    constexpr float MELEE_DEATH_PCT = 60.0f;
    constexpr uint32 LONG_DEFENSIVE_MS = 120000;
    constexpr uint32 LONGEST_DEFENSIVE_MS = 180000;
    // A defensive that is back this soon answers the damage that already runs; one a bleed takes the member below half its health for is not kept.
    constexpr uint32 SHORT_DEFENSIVE_MS = 60000;
    constexpr float SHORT_DEFENSIVE_PCT = 50.0f;
    // A healer keeps this much of its health past the auras on it: it heals the others with the same casts.
    constexpr float HEALER_SPARE_PCT = 20.0f;
    // A member at this much of its health takes little of a heal in before the next hit on it.
    constexpr float HEALED_PCT = 90.0f;
    // The healer stands for a death this near.
    constexpr uint32 STAND_FOR_MS = 5000;
    constexpr uint32 SPELL_SPIRIT_LINK_TOTEM = 98008;
    constexpr uint32 SPELL_ANTI_MAGIC_ZONE = 51052;

    bool CanAct(Player const* player)
    {
        return !player->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING)
            && !player->HasAuraType(SPELL_AURA_MOD_SILENCE) && !player->HasAuraType(SPELL_AURA_MOD_PACIFY_SILENCE);
    }

    uint32 CastLeftMs(Player const* bot)
    {
        uint32 leftMs = 0;
        for (CurrentSpellTypes const slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
            if (Spell const* const current = bot->GetCurrentSpell(slot))
                leftMs = std::max(leftMs, uint32(std::max<int32>(0, current->GetTimer())));
        return leftMs;
    }

    /// Whether a damage event strikes its member for sure: no pick of one of several, no cast that may not come, and no melee swing, which the healing of the fight answers.
    bool Certain(BotTimeline::List const& list, BotTimeline::PathEvent const& event)
    {
        if (event.Entry < 0 || uint32(event.Entry) >= list.Entries.size())
            return true;
        BotTimeline::Entry const& entry = list.Entries[uint32(event.Entry)];
        return entry.SpellId && entry.Chance >= 100 && (event.TargetIndex >= entry.Targets.size() || entry.Targets[event.TargetIndex].SplitOver <= 1);
    }

    /// The direct heals of \a bot's rotation that it can cast on a member now, each as the spell its button casts (Healing Wave in place of
    /// Healing Surge for a Restoration shaman).
    std::vector<SpellInfo const*> HealsOf(Player* bot)
    {
        std::vector<SpellInfo const*> heals;
        BotRotationDsl::Program const* const program = RotationProgramOf(bot);
        if (!program)
            return heals;
        bool const moving = bot->isMoving();
        for (BotRotationDsl::Rule const& rule : program->Rules())
        {
            if (rule.Action.Kind != BotRotationDsl::ActionKind::Cast)
                continue;
            SpellInfo const* const button = sSpellMgr->GetSpellInfo(rule.Action.SpellId, DIFFICULTY_NONE);
            if (!button || !bot->HasSpell(button->Id))
                continue;
            SpellInfo const* const info = static_cast<Unit const*>(bot)->GetCastSpellInfo(button).SpellInfo;
            if (!info || info->IsPassive() || (!IsDirectHealingSpell(info) && !ScriptHealOf(bot, info)) || std::find(heals.begin(), heals.end(), info) != heals.end())
                continue;
            if (!bot->GetSpellHistory()->IsReady(info) || (moving && info->CalcCastTime()))
                continue;
            std::vector<SpellPowerCost> const costs = info->CalcPowerCost(bot, info->GetSchoolMask());
            if (std::any_of(costs.begin(), costs.end(), [&](SpellPowerCost const& cost) { return cost.Power != POWER_HEALTH && bot->GetPower(cost.Power) < cost.Amount; }))
                continue;
            // A cooldown of the plan, and a long one of the rotation, answers its own blow.
            if (info->RecoveryTime > 60000 || BotBurstOrders::GuardKeptMs(bot, Action::Spell, info->Id))
                continue;
            heals.push_back(info);
        }
        return heals;
    }

    uint32 HealCastMs(Player* bot, SpellInfo const* info)
    {
        int32 castMs = info->CalcCastTime();
        if (castMs <= 0)
            return 0;
        bot->ModSpellCastTime(info, castMs);
        return uint32(std::max<int32>(0, castMs));
    }

    std::vector<float> HealAmounts(Player* bot, SpellInfo const* info, Player* target, std::vector<Player*> const& members, uint32 castMs, uint32 landMs)
    {
        std::vector<HealHit> hits;
        CollectHealEffects(bot, info, target, members, castMs, 0, false, landMs, 1.0f, 0, hits);
        if (SpellInfo const* const more = ScriptHealOf(bot, info))
            CollectHealEffects(bot, more, target, members, castMs, 0, false, landMs, 1.0f, 0, hits);
        std::vector<float> amounts(members.size(), 0.0f);
        for (HealHit const& hit : hits)
            for (std::size_t i = 0; i < members.size(); ++i)
                if (members[i] == hit.Member)
                    amounts[i] += hit.Amount;
        return amounts;
    }

    /// The healing of the timeline's \a member that is under way: the heals being cast and the ticks of those that run, as beats from now.
    void AddHealsUnderWay(BotTimeline::List const& list, BotTimeline::Member const& member, uint32 ageMs, bool casting, std::vector<BotBlowHeal::Beat>& beats)
    {
        for (BotTimeline::HealPart const& part : member.Parts)
        {
            std::string_view const kind = part.Kind;
            if ((kind != "hot" && !(kind == "cast" && casting)) || !part.Ticks)
                continue;
            uint32 const everyMs = part.Ticks > 1 && list.HorizonMs > part.AtMs ? (list.HorizonMs - part.AtMs) / part.Ticks : 0;
            for (uint32 k = 0; k < part.Ticks; ++k)
                if (uint32 const atMs = part.AtMs + k * everyMs; atMs > ageMs)
                    beats.push_back({ atMs - ageMs, -part.Amount / float(part.Ticks) });
        }
    }

    /// The living healer of \a member's party that reaches it now; null when there is none or it cannot act.
    Player* HealerOf(Player* member)
    {
        Group* const group = member->GetGroup();
        if (!group || group->GetMembersCount() > PARTY_MEMBERS)
            return nullptr;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const one = reference.GetSource(); one && one->GetMap() == member->GetMap() && one->IsAlive() && sBotRotationMgr->IsPartyHealer(one))
                return CanAct(one) && (one == member || (one->IsWithinDistInMap(member, 40.0f) && one->IsWithinLOSInMap(member))) ? one : nullptr;
        return nullptr;
    }

    /// The first heal \a healer lands on \a member from now, as a beat with its amount.
    std::optional<BotBlowHeal::Beat> NextHeal(Player* healer, Player* member)
    {
        uint32 const busyMs = CastLeftMs(healer);
        std::optional<BotBlowHeal::Beat> next;
        std::vector<Player*> const on = { member };
        for (SpellInfo const* const info : HealsOf(healer))
        {
            uint32 const castMs = HealCastMs(healer, info);
            uint32 const gcdMs = uint32(std::max<int64>(0, healer->GetSpellHistory()->GetRemainingGlobalCooldown(info).count()));
            uint32 const atMs = std::max(busyMs, gcdMs) + castMs + BLOW.LandSlackMs;
            float const amount = HealAmounts(healer, info, member, on, castMs, castMs + 1).front();
            if (amount > 0.0f && (!next || atMs < next->Ms || (atMs == next->Ms && amount > next->Amount)))
                next = BotBlowHeal::Beat{ atMs, amount };
        }
        return next;
    }

    /// Whether \a member dies within seconds for sure: by hits certain to strike it, against the healing under way and the healer's next heal.
    bool Dies(Player* member)
    {
        if (!member || !member->IsAlive())
            return false;
        BotTimeline::ListPtr list;
        BotTimeline::View const view = sBotRotationMgr->TimelineViewOf(member, nullptr, &list);
        uint32 const now = GameTime::GetGameTimeMS();
        if (!list || !view.Present || !view.DeadlyStaying || view.StayingLowestPct > 0.0f
            || BotOrder::Diff(list->BuiltMs + view.StayingCrossMs, now) > int64(BLOW.NearMs))
            return false;
        auto const projected = std::find_if(list->Members.begin(), list->Members.end(), [&](BotTimeline::Member const& one) { return one.Guid == member->GetGUID(); });
        if (projected == list->Members.end())
            return false;

        uint32 const ageMs = now - list->BuiltMs;
        bool const melee = member->GetHealthPct() <= MELEE_DEATH_PCT;
        std::vector<BotBlowHeal::Beat> beats;
        float absorb = 0.0f;
        for (BotTimeline::PathEvent const& event : projected->Events)
            if (event.Kind == 2)
                absorb += event.Amount;
            else if (event.Kind == 0 && event.Ms > ageMs
                && (Certain(*list, event) || (melee && event.Entry >= 0 && !list->Entries[uint32(event.Entry)].SpellId)))
                beats.push_back({ event.Ms - ageMs, event.Amount });
        Player* const healer = HealerOf(member);
        AddHealsUnderWay(*list, *projected, ageMs, healer && healer->GetCurrentSpell(CURRENT_GENERIC_SPELL), beats);
        float const health = float(member->GetHealth());
        float const max = float(std::max<uint64>(1, member->GetMaxHealth()));
        if (!BotBlowHeal::DiesSoon(health, max, absorb, beats, std::nullopt, BLOW))
            return false;
        // The healer has one next heal: it is the member's that is lowest.
        if (!healer || std::any_of(list->Members.begin(), list->Members.end(), [&](BotTimeline::Member const& other)
            {
                Player const* const one = other.Guid != member->GetGUID() ? ObjectAccessor::GetPlayer(*member, other.Guid) : nullptr;
                return one && one->IsAlive() && one->GetHealthPct() < member->GetHealthPct();
            }))
            return true;
        return BotBlowHeal::DiesSoon(health, max, absorb, std::move(beats), NextHeal(healer, member), BLOW);
    }

    /// Whether \a member has another answer than the kept \a spell: a defensive of its own that stands, or a ready one its plan leaves free.
    bool CoveredWithout(Player* member, uint32 spell)
    {
        BotRotationDsl::Program const* const program = RotationProgramOf(member);
        if (!program)
            return false;
        for (BotDefensivePlan::Defensive const& own : OwnDefensivesOf(member, SelfDeadlySpellsOf(*program), GameTime::GetGameTimeMS()))
            if (own.Spell != spell && (own.StandsUntilMs || (!own.ReadyInMs && !BotBurstOrders::GuardKeptMs(member, Action::Spell, own.Spell))))
                return true;
        return false;
    }

    /// Whether \a spell of \a bot is one its plans keep for a moment: an own defensive, an external or group cooldown, or a spell the guard plan names.
    bool KeptByPlans(Player* bot, uint32 spell)
    {
        if (bot->GetGroup() && BotBurstOrders::GuardNames(bot, spell).value_or(false))
            return true;
        BotRotationDsl::Program const* const program = RotationProgramOf(bot);
        if (!program)
            return false;
        std::vector<uint32> const own = SelfDeadlySpellsOf(*program);
        if (std::find(own.begin(), own.end(), spell) != own.end())
            return true;
        std::vector<std::tuple<uint32, uint32, uint32>> others;
        sBotRotationMgr->ExternalsOf(bot, others);
        sBotRotationMgr->RaidCooldownsOf(bot, others);
        return std::any_of(others.begin(), others.end(), [&](auto const& one) { return std::get<0>(one) == spell; });
    }

    /// Whether the auras on \a member, whose rest is known, call for its own \a spell now: a short one before they take it below half its health,
    /// a long one when they would take all of it, or leave a healer too little.
    bool AurasCallFor(Player* member, uint32 recoveryMs)
    {
        float const lowestPct = sBotRotationMgr->AuraLossOf(member).LowestPct;
        return lowestPct + 1.0f < member->GetHealthPct()
            && lowestPct <= (recoveryMs <= SHORT_DEFENSIVE_MS ? SHORT_DEFENSIVE_PCT : sBotRotationMgr->IsPartyHealer(member) ? HEALER_SPARE_PCT : 0.0f);
    }

    /// Whether \a bot's cast in progress keeps a member alive or stops an enemy: its own guard does not break it.
    bool CastSaves(Player* bot)
    {
        for (CurrentSpellTypes const slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
            if (Spell const* const current = bot->GetCurrentSpell(slot))
            {
                SpellInfo const* const info = current->GetSpellInfo();
                if (info->HasEffect(SPELL_EFFECT_INTERRUPT_CAST) || info->HasAura(SPELL_AURA_MOD_STUN))
                    return true;
                if (SpellHealsOrShields(info))
                {
                    Unit* const target = current->m_targets.GetUnitTarget();
                    Player* const healed = target ? target->ToPlayer() : bot;
                    if (Dies(healed))
                        return true;
                    // The order counts this very heal as landed: the member's auras still take it without the heal.
                    if (healed && healed->IsAlive() && healed->GetHealthPct() < HEALED_PCT && AurasCallFor(healed, SHORT_DEFENSIVE_MS))
                        return true;
                }
            }
        return false;
    }

    /// The one-rule program of a guard step that covers the party, parsed once and kept for the server's life.
    BotRotationDsl::Program const* PartyProgram(uint32 spell)
    {
        static std::mutex mutex;
        static std::map<uint32, std::unique_ptr<BotRotationDsl::Program>> programs;
        std::lock_guard<std::mutex> lock(mutex);
        std::unique_ptr<BotRotationDsl::Program>& slot = programs[spell];
        if (!slot)
        {
            slot = std::make_unique<BotRotationDsl::Program>();
            // An area on the ground goes where its circle holds the most members, any other to the bot itself.
            uint32 const radius = spell == SPELL_SPIRIT_LINK_TOTEM ? 10 : spell == SPELL_ANTI_MAGIC_ZONE ? 8 : 0;
            uint32 const range = spell == SPELL_SPIRIT_LINK_TOTEM ? 40 : 30;
            std::string const text = radius
                ? Trinity::StringFormat("when knows({0}) and ready({0}) and affordable({0}) and ally_link_count({1}, {2}) >= 1 -> cast_at {0} at ally_link({1}, {2})", spell, radius, range)
                : Trinity::StringFormat("when knows({0}) and ready({0}) and affordable({0}) -> cast {0}", spell);
            std::string error;
            if (!BotRotationDsl::Parse(text, *slot, error))
            {
                TC_LOG_ERROR("misc", "BotRotationMgr: guard program '{}' does not parse: {}", text, error);
                slot = std::make_unique<BotRotationDsl::Program>();
            }
        }
        return slot->Empty() ? nullptr : slot.get();
    }

}

bool BotRotationMgr::GuardSpellHeld(Player* bot, uint32 spell, Player* saved) const
{
    // Earth Elemental comes at the moments of the plan that names it, not for a death that is near.
    if (spell == BotRotationDetail::EARTH_ELEMENTAL && BotBurstOrders::GuardNames(bot, spell).value_or(false))
        return true;
    // The controller ordered it now: that is its moment.
    if (AssignedGroupCooldown(bot) == spell)
        return false;
    // The tank of a pack that is about to lose more than it has: what is kept for later goes now, one after the other.
    if (Player* const subject = saved ? saved : bot; BotPullApproachOrders::ReliefDue(subject))
    {
        if (!KeptByPlans(bot, spell))
            return false;
        // Its longest defensive is the last answer of a tank that defers its damage: the stun, the shield and the healing go before it.
        SpellInfo const* const wall = subject == bot ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr;
        bool const wallWaits = wall && BotRotationDetail::SpellRecoveryMs(wall, bot) >= LONGEST_DEFENSIVE_MS && !BotPullApproachOrders::ReliefGrave(subject) && !Dies(subject);
        return BotTankRelief::Holds(true, wallWaits, wallWaits || CoveredWithout(subject, spell));
    }
    SpellInfo const* const own = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
    uint32 const recoveryOfMs = own ? BotRotationDetail::SpellRecoveryMs(own, bot) : 0;
    bool const onItself = (!saved || saved == bot) && AurasCallFor(bot, recoveryOfMs);
    if (onItself && recoveryOfMs <= SHORT_DEFENSIVE_MS)
        return false;
    if (!BotBurstOrders::GuardKeptMs(bot, Action::Spell, spell))
    {
        // A long defensive the party's guard plan does not name is one its reference run did without, and one of three minutes comes at the
        // plan's moments: both wait for a death that is near.
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
        uint32 const recoveryMs = info ? std::max(info->RecoveryTime, info->CategoryRecoveryTime) : 0;
        std::optional<bool> const named = recoveryMs >= LONG_DEFENSIVE_MS ? BotBurstOrders::GuardNames(bot, spell) : std::nullopt;
        if (!named || (*named && recoveryMs < LONGEST_DEFENSIVE_MS))
            return false;
        BotRotationDsl::Program const* const program = RotationProgramOf(bot);
        if (!program)
            return false;
        std::vector<uint32> const own = SelfDeadlySpellsOf(*program);
        return std::find(own.begin(), own.end(), spell) != own.end() && ((!onItself && !Dies(bot)) || CoveredWithout(bot, spell));
    }
    std::vector<std::tuple<uint32, uint32, uint32>> raid;
    RaidCooldownsOf(bot, raid);
    if (std::none_of(raid.begin(), raid.end(), [&](auto const& one) { return std::get<0>(one) == spell; }))
        return (!onItself && !Dies(saved ? saved : bot)) || CoveredWithout(saved ? saved : bot, spell);
    if (Group* const group = bot->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->GetMap() == bot->GetMap() && Dies(member))
                return false;
    return true;
}

bool BotRotationMgr::GuardItemHeld(Player* bot, Action what) const
{
    return BotBurstOrders::GuardKeptMs(bot, what, 0) && !BotPullApproachOrders::ReliefDue(bot) && !Dies(bot);
}

void BotRotationMgr::RunGuardOrders(Player* bot)
{
    if (!bot->IsAlive())
        return;
    std::vector<BotBurstOrders::Press> const presses = BotBurstOrders::DueOf(bot, BotBurstPlan::Kind::Guard);
    if (presses.empty())
        return;
    for (BotBurstOrders::Press const& press : presses)
    {
        auto const held = [&](std::string why) { BotBurstOrders::NoteHeld(bot, press.Id, std::move(why)); };
        if (!CanAct(bot))
            return held("stunned");
        uint32 const castLeftMs = CastLeftMs(bot);
        bool const breaks = castLeftMs && BotBurstPlan::BreaksCast(press.LateMs, castLeftMs, CastSaves(bot));
        if (press.What == Action::HealthPotion || press.What == Action::Healthstone)
        {
            BotConsumables::Category const category = press.What == Action::HealthPotion ? BotConsumables::Category::HealPotion : BotConsumables::Category::Healthstone;
            if (castLeftMs && !breaks)
            {
                held("casting");
                continue;
            }
            if (breaks)
                bot->InterruptNonMeleeSpells(false);
            uint32 item = 0, spell = 0;
            if (BotConsumables::Use(bot, category, bot->IsInCombat(), item, spell) == BotConsumables::UseResult::Used)
            {
                sBotQuestMgr->NoteConsumable(bot, category, spell);
                BotBurstOrders::NotePress(bot, press.What, spell, false);
            }
            else
                held("no_item_ready");
            continue;
        }
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(press.Spell, DIFFICULTY_NONE);
        if (!info)
            continue;
        if (bot->GetSpellHistory()->HasGlobalCooldown(info))
        {
            held("global_cooldown");
            continue;
        }
        if (press.For == Cover::Party)
        {
            if (castLeftMs && !breaks)
            {
                held("casting");
                continue;
            }
            BotRotationDsl::Program const* const program = PartyProgram(press.Spell);
            if (!program)
                continue;
            if (breaks)
                bot->InterruptNonMeleeSpells(false);
            BotRotationState& state = StateFor(bot);
            state.BurstStep = true;
            bool const pressed = RunDslRotation(bot, *program, false);
            state.BurstStep = false;
            if (!pressed)
                held(state.IdleWhy.empty() ? "not_ready" : state.IdleWhy);
            else
                OnTimelineGroupCooldownCast(bot, info);
            continue;
        }
        Player* const target = press.Target.IsEmpty() ? bot : ObjectAccessor::GetPlayer(*bot, press.Target);
        if (!target || !target->IsAlive())
        {
            held("target_dead");
            continue;
        }
        // An own cooldown that is cast at an enemy (a guardian summoned beside it) goes at the one the bot fights.
        bool const atEnemy = target == bot && (info->GetExplicitTargetMask() & TARGET_FLAG_UNIT_ENEMY) && !(info->GetExplicitTargetMask() & TARGET_FLAG_UNIT_ALLY);
        Unit* const at = atEnemy ? bot->GetVictim() : target;
        if (!at)
        {
            held("no_enemy_in_reach");
            continue;
        }
        SpellCastResult result;
        {
            BotCastSiteScope const castSite(BotCastSite::Rotation);
            result = bot->CastSpell(at, press.Spell);
            if (result == SPELL_FAILED_SPELL_IN_PROGRESS && breaks)
            {
                bot->InterruptNonMeleeSpells(false);
                result = bot->CastSpell(at, press.Spell);
            }
        }
        if (result != SPELL_CAST_OK)
        {
            held(Trinity::StringFormat("cast_result_{}", uint32(result)));
            continue;
        }
        BotBurstOrders::NotePress(bot, Action::Spell, press.Spell, false);
        if (press.For == Cover::Member)
            OnTimelineExternalCast(bot, target, info, false);
        else
            OnTimelineDefensiveCast(bot, info);
    }
}

void BotRotationMgr::PlanBlowOrders(BotInstanceController& controller, Map* map)
{
    uint32 const now = GameTime::GetGameTimeMS();
    BotOrder::Board& board = controller.OrderBoard();
    std::vector<uint64> seen;
    for (ObjectGuid const& groupGuid : controller.RunGroups())
    {
        Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
        if (!group || group->GetMembersCount() > PARTY_MEMBERS)
            continue;
        Player* healer = nullptr;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->GetMap() == map && member->IsAlive() && member->IsInCombat() && IsPartyHealer(member))
                healer = member;
        if (!healer)
            continue;
        BotTimeline::ListPtr const list = AcquireTimeline(healer);
        if (!list)
            continue;
        uint32 const ageMs = now - list->BuiltMs;
        bool const healing = healer->GetCurrentSpell(CURRENT_GENERIC_SPELL) != nullptr;
        auto const measured = controller.CooldownBoard().HealPerMemberSec.find(groupGuid);
        float const measuredPerSec = measured != controller.CooldownBoard().HealPerMemberSec.end() ? measured->second : 0.0f;
        for (BotTimeline::Member const& member : list->Members)
        {
            // The list may be older than the last heal or hit: the member's health is read now.
            Player* const player = ObjectAccessor::GetPlayer(map, member.Guid);
            if (!player || !player->IsAlive() || player->HasAuraType(SPELL_AURA_SPIRIT_OF_REDEMPTION))
                continue;
            float const health = float(player->GetHealth());
            auto const strikesIn = [&](BotTimeline::PathEvent const& event) { return event.Kind == 0 && event.Ms > ageMs && Certain(*list, event); };
            // The first known blow on the member: a cast the server has announced, certain to strike it.
            BotTimeline::Entry const* blow = nullptr;
            BotTimeline::Target const* on = nullptr;
            for (BotTimeline::Entry const& entry : list->Entries)
                if (std::string_view const source = entry.Source; entry.SpellId && entry.Chance >= 100 && (source == "cast_bar" || source == "boss_event"))
                    for (BotTimeline::Target const& target : entry.Targets)
                        if (target.Member == member.Guid && target.SplitOver <= 1 && target.ImpactMs > ageMs && !target.OnAura
                            && target.HitAt(0) * 100.0f >= BLOW.MinPct * float(member.MaxHealth) && (!on || target.ImpactMs < on->ImpactMs))
                        {
                            blow = &entry;
                            on = &target;
                        }
            BotBlowHeal::Member before;
            before.Health = health;
            before.Max = float(std::max<uint64>(1, member.MaxHealth));
            for (BotTimeline::PathEvent const& event : member.Events)
                if (event.Kind == 2)
                    before.Absorb += event.Amount;
            uint32 blowMs = 0;
            uint32 const spell = blow ? blow->SpellId : 0;
            if (blow)
            {
                blowMs = on->ImpactMs;
                int32 const index = int32(blow - list->Entries.data());
                std::vector<BotBlowHeal::Beat> after;
                for (BotTimeline::PathEvent const& event : member.Events)
                    if (strikesIn(event) && !(event.Entry == index && event.Ms <= blowMs))
                    {
                        if (event.Ms <= blowMs)
                            before.Loss += event.Amount;
                        else
                            after.push_back({ event.Ms - blowMs, event.Amount });
                    }
                // The ticks past what the timeline looks ahead: the blow's own still count.
                for (uint32 k = 1; k < on->HitCount(); ++k)
                    if (uint32 const atMs = k * on->HitIntervalMs(); blowMs + atMs > list->HorizonMs)
                        after.push_back({ atMs, on->HitAt(k) });
                // The healer turns to itself first; the others get what the party's members were healed for so far.
                BotBlowHeal::Flow flow{ measuredPerSec, BLOW.GcdMs };
                if (player == healer)
                    if (std::optional<BotBlowHeal::Beat> const own = NextHeal(healer, healer))
                        flow = { std::max(measuredPerSec, own->Amount * 1000.0f / float(std::max(own->Ms, BLOW.GcdMs))), std::min(own->Ms, 2 * BLOW.GcdMs) };
                before.Blow = BotBlowHeal::TrainOf(on->HitAt(0), after, flow);
            }
            // Without one ahead, the damage under way that takes the member's whole health, the ticks of what already struck it among it: the
            // hit that would kill it is the blow.
            else
            {
                std::vector<BotBlowHeal::Beat> beats;
                for (BotTimeline::PathEvent const& event : member.Events)
                    if (strikesIn(event))
                        beats.push_back({ event.Ms - ageMs, event.Amount });
                // The rest of the auras on it past what the timeline looks ahead is as certain.
                std::vector<HostilePeriodicTick> ticks;
                CollectHostilePeriodicTicks(player, BLOW.DrainMs, ticks);
                std::vector<std::pair<uint32, float>> later;
                for (HostilePeriodicTick const& tick : ticks)
                    BotAuraLoss::Landing({ tick.Amount, tick.FirstMs, uint32(tick.PeriodMs), tick.Ticks, tick.LastShare, tick.LastMs, 0, tick.Taken }, later);
                std::sort(later.begin(), later.end());
                for (auto const& [atMs, amount] : later)
                    if (atMs + ageMs > list->HorizonMs)
                        beats.push_back({ atMs, amount });
                std::optional<std::size_t> const last = BotBlowHeal::DrainedBy(health, before.Max, before.Absorb, beats, BLOW);
                if (!last)
                    continue;
                blowMs = beats[*last].Ms + ageMs;
                before.Blow = beats[*last].Amount;
                for (std::size_t i = 0; i < *last; ++i)
                    before.Loss += beats[i].Amount;
            }
            for (BotTimeline::HealPart const& part : member.Parts)
                if (std::string_view const kind = part.Kind; ((kind == "cast" && healing) || kind == "hot") && part.AtMs > ageMs && part.AtMs < blowMs)
                    before.Heals += part.Ticks > 1 && list->HorizonMs > part.AtMs
                        ? part.Amount * std::min(1.0f, float(blowMs - part.AtMs) / float(list->HorizonMs - part.AtMs)) : part.Amount;
            BotBlowHeal::Standing const standing = BotBlowHeal::StandingOf(before, BLOW);
            uint32 const landMs = list->BuiltMs + blowMs;

            BotOrder::Order* order = nullptr;
            for (BotOrder::Order const& one : board.Of(BotOrder::OrderKind::Blow))
                if (one.Target == member.Guid && one.Blow.Spell == spell && BotOrder::IsUnfired(one.State) && std::abs(BotOrder::Diff(one.Blow.LandMs, landMs)) < 4000)
                    order = board.Find(one.Id);
            if (!order)
            {
                if (standing.Short <= 0.0f)
                    continue;
                BotOrder::Order fresh;
                fresh.Kind = BotOrder::OrderKind::Blow;
                fresh.Bot = healer->GetGUID();
                fresh.BotName = healer->GetName();
                fresh.Party = groupGuid;
                fresh.Target = member.Guid;
                fresh.Blow.Spell = spell;
                fresh.Blow.LandMs = landMs;
                order = &board.Issue(std::move(fresh), now);
            }
            order->Blow.LandMs = landMs;
            order->Blow.SeenMs = now;
            order->Blow.Damage = before.Blow;
            order->Blow.Max = before.Max;
            order->Blow.Health = before.Health;
            order->Blow.Absorb = before.Absorb;
            order->Blow.Before = standing.Before;
            order->Blow.Need = standing.Need;
            order->Blow.Short = standing.Short;
            order->Blow.Beyond = standing.Beyond;
            seen.push_back(order->Id);
        }
    }

    // A blow that lands, or is called off, ends its order: filled when the member stood above it at the last look.
    std::vector<uint64> ended;
    for (BotOrder::Order const& order : board.Of(BotOrder::OrderKind::Blow))
        if (BotOrder::IsUnfired(order.State) && std::find(seen.begin(), seen.end(), order.Id) == seen.end())
            ended.push_back(order.Id);
    for (uint64 const id : ended)
        if (BotOrder::Order* const order = board.Find(id))
        {
            // One look without the blow is no end: the timeline is built again several times a second.
            if (BotOrder::Diff(order->Blow.LandMs, now) > 0 && BotOrder::Diff(now, order->Blow.SeenMs) < 600)
                continue;
            bool const landed = BotOrder::Diff(order->Blow.LandMs, now) <= 500;
            if (!landed)
                board.SetState(*order, BotOrder::OrderState::Expired, BotOrder::Reason::TargetGone, now);
            else if (order->Blow.Short <= 0.0f)
                board.SetState(*order, BotOrder::OrderState::Fired, BotOrder::Reason::None, now);
            else
                board.SetState(*order, BotOrder::OrderState::Expired, BotOrder::Reason::Deadline, now);
        }
}

bool BotRotationMgr::CastAssignedDispel(Player* bot, uint32 spell, Unit* bearer)
{
    SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
    if (!info || !bot->GetSpellHistory()->IsReady(info))
        return false;
    // It waits for the global cooldown: a heal now would take the dispel's time.
    if (bot->GetSpellHistory()->HasGlobalCooldown(info))
        return true;
    SpellCastResult result;
    {
        BotCastSiteScope const castSite(BotCastSite::Rotation);
        result = bot->CastSpell(bearer, spell);
    }
    if (result != SPELL_CAST_OK)
        return false;
    uint64 const orderId = FireDispelOrder(bot, bearer, info);
    BotEvent("Combat", "rotation", "dispel_cast").Bot(bot).UInt("spell", spell).Str("target", bearer->GetName()).UInt("target_guid", bearer->GetGUID().GetCounter())
        .Str("row", "before_blow_heal").UInt("order_id", orderId).Emit();
    return true;
}

bool BotRotationMgr::RunBlowOrders(Player* bot, bool casting)
{
    if (!bot->IsAlive() || !CanAct(bot))
        return false;
    // The cooldown it was ordered to channel heals every member: no heal of one starts before it.
    if (BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI()); !casting && ai && ai->StandsForGroupCooldown())
        return false;
    if (uint32 const ordered = casting ? 0 : AssignedGroupCooldown(bot))
        if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(ordered, DIFFICULTY_NONE); info && bot->GetSpellHistory()->IsReady(info))
            return false;
    uint32 const now = GameTime::GetGameTimeMS();
    std::vector<Player*> members;
    std::vector<float> shorts;
    std::vector<float> runs;            // the damage a second that runs on each
    std::vector<uint32> lands;
    uint32 landMs = 0;
    {
        BotControllerRef const controller = BotControllerRef::OfObject(bot);
        if (!controller)
            return false;
        BotOrder::Board& board = controller->OrderBoard();
        std::vector<uint64> issued;
        for (BotOrder::Order const& order : board.Of(BotOrder::OrderKind::Blow))
        {
            if (order.Bot != bot->GetGUID() || !BotOrder::IsUnfired(order.State) || !BotOrder::After(order.Blow.LandMs, now))
                continue;
            if (order.State == BotOrder::OrderState::Issued)
                issued.push_back(order.Id);
            Player* const member = ObjectAccessor::GetPlayer(*bot, order.Target);
            if (!member || !member->IsAlive())
                continue;
            members.push_back(member);
            shorts.push_back(order.Blow.Short);
            uint32 const inMs = uint32(BotOrder::Diff(order.Blow.LandMs, now));
            lands.push_back(inMs);
            runs.push_back(order.Blow.Spell ? 0.0f : order.Blow.Damage);
            landMs = landMs ? std::min(landMs, inMs) : inMs;
        }
        for (uint64 const id : issued)
            board.Ack(id, BotOrder::Reason::None, now);
        if (!issued.empty())
            BotOrder::EmitChanges(board, bot->GetMap());
    }
    if (std::none_of(shorts.begin(), shorts.end(), [](float missing) { return missing > 0.0f; }))
        return false;

    std::vector<BotBlowHeal::Heal> heals;
    uint32 fastestMs = landMs + 1;
    for (SpellInfo const* const info : HealsOf(bot))
    {
        uint32 const castMs = HealCastMs(bot, info);
        for (std::size_t i = 0; i < members.size(); ++i)
        {
            if (shorts[i] <= 0.0f || (members[i] != bot && (!bot->IsWithinDistInMap(members[i], info->GetMaxRange(true, bot)) || !bot->IsWithinLOSInMap(members[i]))))
                continue;
            std::vector<float> amounts = HealAmounts(bot, info, members[i], members, castMs, landMs);
            for (std::size_t k = 0; k < amounts.size(); ++k)
                if (runs[k] > 0.0f || members[k]->GetHealthPct() >= HEALED_PCT)
                {
                    float const full = amounts[k];
                    amounts[k] = BotBlowHeal::TakenIn(full, float(members[k]->GetHealth()), float(members[k]->GetMaxHealth()), runs[k], castMs);
                    if (BotBlowHeal::Wasted(amounts[k], full, lands[k], BLOW)
                        || BotBlowHeal::WaitsForLoss(float(members[k]->GetHealth()), float(members[k]->GetMaxHealth()), castMs, lands[k], BLOW))
                        amounts[k] = 0.0f;
                }
            heals.push_back({ info->Id, i, castMs, std::move(amounts) });
            fastestMs = std::min(fastestMs, castMs);
        }
    }
    if (casting)
    {
        Spell const* const current = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        if (!current || CastSaves(bot))
            return false;
        Unit* const target = current->m_targets.GetUnitTarget();
        uint32 const leftMs = uint32(std::max<int32>(0, current->GetTimer()));
        std::vector<float> const amounts = SpellHealsOrShields(current->GetSpellInfo())
            ? HealAmounts(bot, current->GetSpellInfo(), target ? target->ToPlayer() : bot, members, leftMs, landMs) : std::vector<float>();
        if (!BotBlowHeal::DropsCast(shorts, amounts, leftMs, fastestMs, landMs, BLOW))
            return false;
        BotEvent("Combat", "rotation", "blow_heal").Bot(bot).Str("what", "drops_cast").UInt("spell", current->GetSpellInfo()->Id).UInt("cast_left_ms", leftMs)
            .UInt("land_in_ms", landMs).Emit();
        bot->InterruptNonMeleeSpells(false);
        return true;
    }

    std::size_t const self = std::size_t(std::find(members.begin(), members.end(), bot) - members.begin());
    std::vector<bool> const first = BotBlowHeal::FirstOf(lands, BLOW);
    std::vector<float> firstShorts = shorts;
    for (std::size_t i = 0; i < firstShorts.size(); ++i)
        if (!first[i])
            firstShorts[i] = 0.0f;
    auto const [dispel, bearer] = AssignedDispel(bot);
    float const lossPoints = dispel ? float(AssignedDispelLossPct(bot)) * float(bearer->GetMaxHealth()) / 100.0f : 0.0f;
    while (!heals.empty())
    {
        std::optional<std::size_t> best = BotBlowHeal::Pick(firstShorts, heals, landMs, BLOW, self);
        // Nothing helps the first ones: the later ones are healed meanwhile.
        if (!best)
            best = BotBlowHeal::Pick(shorts, heals, *std::max_element(lands.begin(), lands.end()), BLOW, self);
        if (!best)
            break;
        BotBlowHeal::Heal const heal = heals[*best];
        if (lossPoints > 0.0f && BotBlowHeal::DispelFirst(lossPoints, heal, shorts, lands, BLOW) && CastAssignedDispel(bot, dispel, bearer))
            return true;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(heal.Spell, DIFFICULTY_NONE);
        // It waits for the global cooldown: another cast now would take the heal's time.
        if (bot->GetSpellHistory()->HasGlobalCooldown(info))
            return true;
        // An instant heal lands within the cast: the row shows the health it was ordered at.
        float const orderedPct = members[heal.Target]->GetHealthPct();
        SpellCastResult result;
        {
            BotCastSiteScope const castSite(BotCastSite::Rotation);
            result = bot->CastSpell(members[heal.Target], heal.Spell);
        }
        if (result == SPELL_CAST_OK)
        {
            BotEvent("Combat", "rotation", "blow_heal").Bot(bot).Str("what", "cast").UInt("spell", heal.Spell).Str("target", members[heal.Target]->GetName())
                .UInt("cast_ms", heal.CastMs).UInt("land_in_ms", landMs).Real("short", shorts[heal.Target]).Real("heals", heal.Amounts[heal.Target])
                .Real("hp_pct", orderedPct).Emit();
            return true;
        }
        std::erase_if(heals, [&](BotBlowHeal::Heal const& one) { return one.Spell == heal.Spell && one.Target == heal.Target; });
    }
    return false;
}

bool BotRotationMgr::HealsForLife(Player const* bot) const
{
    BotControllerRef const controller = BotControllerRef::OfObject(bot);
    if (!controller)
        return false;
    uint32 const now = GameTime::GetGameTimeMS();
    for (BotOrder::Order const& order : controller->OrderBoard().Of(BotOrder::OrderKind::Blow))
        if (order.Bot == bot->GetGUID() && BotOrder::IsUnfired(order.State) && BotOrder::After(order.Blow.LandMs, now) && BotOrder::Diff(order.Blow.LandMs, now) <= int64(STAND_FOR_MS) && order.Blow.Short > 0.0f)
            if (Player const* const member = ObjectAccessor::GetPlayer(*bot, order.Target); member && member->IsAlive()
                && (member == bot || (bot->IsWithinDistInMap(member, 40.0f) && bot->IsWithinLOSInMap(member))))
                return true;
    return false;
}
