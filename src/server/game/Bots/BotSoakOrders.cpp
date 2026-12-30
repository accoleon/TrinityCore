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

#include "BotSoakOrders.h"
#include "AreaTrigger.h"
#include "BotAI.h"
#include "BotCooldownBoard.h"
#include "BotEncounter.h"
#include "BotEventLog.h"
#include "BotHazardMgr.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotOrderEmit.h"
#include "BotPullPlanOrders.h"
#include "BotRotationMgr.h"
#include "BotRotationMgrInternal.h"
#include "BotHealPredict.h"
#include "BotSoakPlanner.h"
#include "BotTankOrders.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Timer.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <list>
#include <map>

namespace
{
    /// How far from a member of the party a soak caster is looked for.
    constexpr float BOT_SOAK_SEARCH_YD = 150.0f;
    /// A cast for the whole party is looked for this far ahead in its caster's schedule: the longest walk into a circle.
    constexpr uint32 BOT_SOAK_PROJECT_MS = 10000;
    /// A touch circle nobody has an order for is touched about this much later.
    constexpr uint32 BOT_SOAK_OPEN_MS = 1500;

    /// How long an immunity that keeps \a touch off \a player stands yet, 0 with none.
    uint32 ImmuneLeftMs(Player const* player, SpellInfo const* touch)
    {
        int32 leftMs = 0;
        for (AuraType const type : { SPELL_AURA_SCHOOL_IMMUNITY, SPELL_AURA_MOD_IMMUNE_AURA_APPLY_SCHOOL, SPELL_AURA_DISPEL_IMMUNITY })
            for (AuraEffect const* const effect : player->GetAuraEffectsByType(type))
                if (BotSoakOrders::KeepsOff(effect->GetSpellInfo(), touch))
                    leftMs = std::max(leftMs, effect->GetBase()->GetDuration());
        return uint32(leftMs);
    }

    /// Whether \a player has an immunity of `TouchShells` ready that keeps \a touch off it.
    bool ShellReady(Player const* player, SpellInfo const* touch)
    {
        return std::any_of(std::begin(BotSoakPlan::TouchShells), std::end(BotSoakPlan::TouchShells), [&](uint32 spell)
        {
            SpellInfo const* const shell = player->HasSpell(spell) ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr;
            return shell && player->GetSpellHistory()->IsReady(shell) && BotSoakOrders::KeepsOff(shell, touch);
        });
    }

    /// The immunity of `SideShells` that keeps a spell of \a outside's school off \a player, standing or ready, and how long it holds.
    std::pair<uint32, uint32> SideShellOf(Player const* player, SpellInfo const* outside)
    {
        for (uint32 const spell : BotSoakPlan::SideShells)
        {
            SpellInfo const* const shell = player->HasSpell(spell) ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr;
            if (!shell || !BotSoakOrders::KeepsOff(shell, outside))
                continue;
            if (Aura const* const aura = player->GetAura(spell))
                return { spell, uint32(std::max(aura->GetDuration(), 0)) };
            if (player->GetSpellHistory()->IsReady(shell) && !(shell->ExcludeTargetAuraSpell && player->HasAura(shell->ExcludeTargetAuraSpell)))
                return { spell, uint32(std::max(shell->GetMaxDuration(), 0)) };
        }
        return { 0, 0 };
    }
}

namespace BotSoakOrders
{
    bool KeepsOff(SpellInfo const* immunity, SpellInfo const* touch)
    {
        if (touch->HasAttribute(SPELL_ATTR0_NO_IMMUNITIES))
            return false;
        for (SpellEffectInfo const& effect : immunity->GetEffects())
        {
            bool const school = (effect.IsAura(SPELL_AURA_SCHOOL_IMMUNITY) || effect.IsAura(SPELL_AURA_MOD_IMMUNE_AURA_APPLY_SCHOOL))
                && !touch->HasAttribute(SPELL_ATTR2_NO_SCHOOL_IMMUNITIES) && (uint32(effect.MiscValue) & touch->GetSchoolMask()) == touch->GetSchoolMask();
            if (school || (effect.IsAura(SPELL_AURA_DISPEL_IMMUNITY) && touch->Dispel && uint32(effect.MiscValue) == touch->Dispel))
                return true;
        }
        return false;
    }

    void Plan(BotInstanceController& controller, Map* map)
    {
        BotSoakPlan::Lane lane = controller.SoakLane();
        BotSoakPlan::Config const config;
        BotSoakPlan::Snapshot snapshot;
        snapshot.NowMs = getMSTime();
        std::map<ObjectGuid, ObjectGuid> touchCasters;  // the creature that made each areatrigger circle
        std::vector<BotSoakPlan::TouchField> fields;

        for (ObjectGuid const& groupGuid : controller.RunGroups())
        {
            Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
            if (!group)
                continue;
            std::vector<Player*> members;
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource())
                    if (member->IsInWorld() && member->GetMap() == map)
                        members.push_back(member);

            // The engaged encounter, read from the first living member in combat near one of its bosses.
            BotEncounter::Policy const* policy = nullptr;
            Player* anchor = nullptr;
            Creature* boss = nullptr;
            for (Player* const member : members)
                if (member->IsAlive() && member->IsInCombat())
                    if (BotEncounter::Policy const* const found = BotEncounter::ActivePolicy(member, &boss))
                    {
                        policy = found;
                        anchor = member;
                        break;
                    }
            if (!policy || policy->Soaks.empty())
                continue;
            snapshot.Parties.push_back(groupGuid);
            for (BotEncounter::SoakRule const& rule : policy->Soaks)
            {
                if (!rule.AtAreaTrigger || !rule.PreferLowAura || members.size() > config.TankSoakMembers)
                    continue;
                // The caster throws its circles with its burst.
                BotSoakPlan::TouchField field{ groupGuid, rule.PreferLowAura };
                for (BotCooldownBoard::ThrowWindow const& window : controller.CooldownBoard().OfParty(groupGuid).Fight.ThrowWindows)
                    if (window.Caster.GetEntry() == rule.CasterEntry && BotSoakPlan::After(window.Burst.StartMs, snapshot.NowMs)
                        && (!field.NextMs || BotSoakPlan::After(field.NextMs, window.Burst.StartMs)))
                        field.NextMs = window.Burst.StartMs;
                fields.push_back(field);
            }

            for (Player* const player : members)
            {
                BotSoakPlan::Member member;
                member.Guid = player->GetGUID();
                member.Name = player->GetName();
                member.Party = groupGuid;
                member.Bot = sBotMgr->IsBotLoggedIn(player->GetGUID());
                member.Alive = player->IsAlive();
                member.CanMove = !player->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_ROOT | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING);
                member.Tank = sBotLfgMgr->IsPartyTank(player);
                if (ChrSpecializationEntry const* const spec = sChrSpecializationStore.LookupEntry(uint32(player->GetPrimarySpecialization())))
                    member.Tank = member.Tank || spec->Role == uint8(ChrSpecializationRole::Tank);
                member.Healer = sBotRotationMgr->IsPartyHealer(player);
                member.X = player->GetPositionX();
                member.Y = player->GetPositionY();
                member.RunSpeed = player->GetSpeed(MOVE_RUN);
                member.HealthPct = player->GetHealthPct();
                if (boss && boss->IsAlive())
                {
                    constexpr float CastWorkYd = 30.0f;
                    member.WorkStands = BotAI::ResolveCombatPosture(player) != BotAI::CombatPosture::Melee;
                    member.BossCasts = boss->HasUnitState(UNIT_STATE_CASTING);
                    member.WorkX = boss->GetPositionX();
                    member.WorkY = boss->GetPositionY();
                    member.WorkYd = member.WorkStands ? CastWorkYd : player->GetMeleeRange(boss);
                }
                for (BotEncounter::SoakRule const& rule : policy->Soaks)
                    if (rule.PreferLowAura && member.StacksOf(rule.PreferLowAura) == 0)
                    {
                        uint32 stacks = 0;
                        auto const [first, last] = player->GetAppliedAuras().equal_range(rule.PreferLowAura);
                        for (auto it = first; it != last; ++it)
                            stacks += it->second->GetBase()->GetStackAmount();
                        member.AuraStacks.emplace_back(rule.PreferLowAura, stacks);
                    }
                snapshot.Members.push_back(std::move(member));
            }

            for (BotEncounter::SoakRule const& rule : policy->Soaks)
            {
                std::list<Creature*> found;
                anchor->GetCreatureListWithEntryInGrid(found, rule.CasterEntry, BOT_SOAK_SEARCH_YD);
                for (Creature* const caster : found)
                {
                    if (!caster->IsAlive())
                        continue;
                    if (rule.AtAreaTrigger)
                    {
                        // Each areatrigger the caster's spell created is a circle round itself, answered until it is gone.
                        for (AreaTrigger* const areaTrigger : caster->GetAreaTriggers(rule.CastSpell))
                        {
                            if (!areaTrigger->IsInWorld() || areaTrigger->IsRemoved())
                                continue;
                            BotSoakPlan::Cast cast;
                            cast.Party = groupGuid;
                            cast.Caster = areaTrigger->GetGUID();
                            touchCasters[cast.Caster] = caster->GetGUID();
                            cast.CasterEntry = caster->GetEntry();
                            cast.CastId = areaTrigger->GetGUID();
                            cast.Spell = rule.CastSpell;
                            cast.Radius = rule.Radius;
                            cast.RuleSoakers = rule.Soakers;
                            cast.AtCaster = true;
                            cast.Standing = true;
                            cast.PreferLowAura = rule.PreferLowAura;
                            cast.RemainingMs = areaTrigger->GetDuration();
                            cast.AgeMs = areaTrigger->GetTimeSinceCreated();
                            cast.X = areaTrigger->GetPositionX();
                            cast.Y = areaTrigger->GetPositionY();
                            for (BotHazard::PendingImpactInfo const& impact : BotHazard::PendingImpactsOf(map->GetId(), map->GetInstanceId(), 0))
                                if (std::hypot(impact.X - cast.X, impact.Y - cast.Y) <= impact.Radius + rule.Radius)
                                    cast.UnderImpact = true;
                            snapshot.Casts.push_back(cast);
                        }
                        continue;
                    }
                    BotSoakPlan::Cast cast;
                    cast.Party = groupGuid;
                    cast.Caster = caster->GetGUID();
                    cast.CasterEntry = caster->GetEntry();
                    cast.Spell = rule.CastSpell;
                    cast.Radius = rule.Radius;
                    cast.RuleSoakers = rule.Soakers;
                    cast.AtCaster = rule.AtCaster;
                    cast.PreferLowAura = rule.PreferLowAura;
                    Spell const* const spell = SoakCastOf(caster, rule.CastSpell);
                    if (!spell)
                    {
                        // A circle for the whole party is known before its cast: whoever stands too far off to walk in during
                        // the cast sets out ahead of it.
                        uint32 const alive = uint32(std::count_if(members.begin(), members.end(), [](Player const* member) { return member->IsAlive(); }));
                        SpellInfo const* const info = BotSoakPlan::WholeParty(cast, alive) ? sSpellMgr->GetSpellInfo(rule.CastSpell, map->GetDifficultyID()) : nullptr;
                        uint32 dueMs = std::numeric_limits<uint32>::max();
                        if (info)
                            for (BotTankAt::CastDue const& due : BotTankOrders::CastsDue(caster))
                                if (due.Spell == rule.CastSpell)
                                    dueMs = std::min(dueMs, due.InMs);
                        if (dueMs > BOT_SOAK_PROJECT_MS)
                            continue;
                        cast.Projected = true;
                        cast.RemainingMs = int32(dueMs + info->CalcCastTime());
                        cast.CastId = lane.ProjectionKey(cast.Caster, cast.Spell, snapshot.NowMs + uint32(cast.RemainingMs),
                            ObjectGuid::Create<HighGuid::Cast>(SPELL_CAST_SOURCE_NORMAL, map->GetId(), rule.CastSpell, map->GenerateLowGuid<HighGuid::Cast>()));
                        cast.X = caster->GetPositionX();
                        cast.Y = caster->GetPositionY();
                        snapshot.Casts.push_back(cast);
                        continue;
                    }
                    lane.EndProjection(cast.Caster, cast.Spell);
                    cast.CastId = spell->m_castId;
                    cast.RemainingMs = spell->GetRemainingCastTime();
                    cast.Planned = BotPullPlanOrders::PlannedSoakers(controller, groupGuid, rule.CastSpell, caster->GetEntry(), snapshot.NowMs);
                    if (rule.AtCaster)
                    {
                        cast.X = caster->GetPositionX();
                        cast.Y = caster->GetPositionY();
                    }
                    else
                    {
                        Unit* const markedUnit = spell->m_targets.GetUnitTarget();
                        Player* const marked = markedUnit ? markedUnit->ToPlayer() : nullptr;
                        if (!marked || !marked->IsAlive() || marked->GetGroup() != group || marked->GetMap() != map)
                            continue;
                        cast.Marked = marked->GetGUID();
                        cast.X = marked->GetPositionX();
                        cast.Y = marked->GetPositionY();
                    }
                    snapshot.Casts.push_back(cast);
                }
            }
        }

        // The way of each member to a circle for one that stands, and to the one for the whole party a cast makes: round what hurts between, as
        // its walk will go.
        for (BotSoakPlan::Cast& cast : snapshot.Casts)
        {
            uint32 const alive = uint32(std::count_if(snapshot.Members.begin(), snapshot.Members.end(), [&cast](BotSoakPlan::Member const& member) { return member.Party == cast.Party && member.Alive; }));
            WorldObject const* const circle = cast.Standing && cast.RuleSoakers == 1 && !cast.PreferLowAura ? static_cast<WorldObject const*>(map->GetAreaTrigger(cast.Caster))
                : !cast.Standing && cast.AtCaster && BotSoakPlan::WholeParty(cast, alive) ? map->GetCreature(cast.Caster) : nullptr;
            if (!circle)
                continue;
            for (BotSoakPlan::Member const& member : snapshot.Members)
                if (member.Party == cast.Party && member.Bot && member.Alive && std::hypot(member.X - cast.X, member.Y - cast.Y) > cast.Radius)
                    if (Player* const player = ObjectAccessor::GetPlayer(map, member.Guid))
                        cast.Ways.emplace_back(member.Guid, BotAI::WayYards(player, circle));
        }

        // A small party's touch circles: what a touch does to each member, and the hit on the whole party it may still tick into.
        for (BotSoakPlan::Cast& cast : snapshot.Casts)
        {
            Creature* const caster = cast.Standing && cast.PreferLowAura ? map->GetCreature(touchCasters[cast.Caster]) : nullptr;
            SpellInfo const* const touch = caster ? sSpellMgr->GetSpellInfo(cast.PreferLowAura, map->GetDifficultyID()) : nullptr;
            if (!touch || std::count_if(snapshot.Members.begin(), snapshot.Members.end(),
                [&cast](BotSoakPlan::Member const& member) { return member.Party == cast.Party; }) > config.TankSoakMembers)
                continue;
            cast.BurstMs = sBotRotationMgr->BurstLeftMs(controller, cast.Party);
            for (BotSoakPlan::Member const& member : snapshot.Members)
                if (Player* const player = member.Party == cast.Party && member.Alive && member.Bot ? ObjectAccessor::GetPlayer(map, member.Guid) : nullptr)
                    BotRotationDetail::CollectCures(player, touch->Dispel, cast.Cures);
            for (BotSoakPlan::Member& member : snapshot.Members)
            {
                if (member.Party != cast.Party || !member.Alive || member.TouchOf(cast.PreferLowAura))
                    continue;
                Player* const player = ObjectAccessor::GetPlayer(map, member.Guid);
                if (!player)
                    continue;
                member.ImmuneMs = ImmuneLeftMs(player, touch);
                member.ShellReady = member.Tank && member.Bot && !member.ImmuneMs && ShellReady(player, touch);
                if (member.Touches.empty())
                    member.Hits = sBotRotationMgr->ComingHits(controller, player, member.HealPctPerSec);
                BotSoakPlan::TouchAura aura;
                aura.Aura = cast.PreferLowAura;
                aura.Stacks = member.StacksOf(cast.PreferLowAura);
                aura.DurationMs = uint32(std::max(touch->GetMaxDuration(), 0));
                aura.InitialTick = touch->HasAttribute(SPELL_ATTR5_EXTRA_INITIAL_PERIOD);
                float const maxHealth = float(std::max<uint64>(1, player->GetMaxHealth()));
                auto const [physical, other] = BotRotationDetail::HealthSharesOf(sBotHealPredict->Read(member.Guid), maxHealth);
                aura.TickPct = BotRotationDetail::AuraTickDamage(caster, touch, player, aura.PeriodMs) * 100.0f / maxHealth
                    * (touch->GetSchoolMask() == SPELL_SCHOOL_MASK_NORMAL ? physical : other);
                auto const [first, last] = player->GetAppliedAuras().equal_range(cast.PreferLowAura);
                for (auto it = first; it != last; ++it)
                    aura.LeftMs = std::max(aura.LeftMs, uint32(std::max(it->second->GetBase()->GetDuration(), 0)));
                member.Touches.push_back(aura);
            }
        }

        // What waits outside the whole party's circle is of its cast's school: an immunity to that carries a member through it.
        for (BotSoakPlan::Cast const& cast : snapshot.Casts)
        {
            uint32 const alive = uint32(std::count_if(snapshot.Members.begin(), snapshot.Members.end(), [&cast](BotSoakPlan::Member const& member) { return member.Party == cast.Party && member.Alive; }));
            SpellInfo const* const outside = BotSoakPlan::WholeParty(cast, alive) ? sSpellMgr->GetSpellInfo(cast.Spell, map->GetDifficultyID()) : nullptr;
            if (!outside)
                continue;
            for (BotSoakPlan::Member& member : snapshot.Members)
                if (Player* const player = member.Party == cast.Party && member.Alive && member.Bot ? ObjectAccessor::GetPlayer(map, member.Guid) : nullptr)
                    std::tie(member.SideShell, member.SideShellMs) = SideShellOf(player, outside);
        }

        // Until when circles nobody has touched stand or fall.
        for (BotSoakPlan::TouchField& field : fields)
        {
            uint32 openMs = 0;
            for (BotSoakPlan::Cast const& cast : snapshot.Casts)
            {
                if (cast.Party != field.Party || cast.PreferLowAura != field.Aura || !cast.Standing)
                    continue;
                bool const taken = std::ranges::any_of(lane.Orders(), [&cast](BotSoakPlan::Order const& order)
                    { return order.Soak.CastId == cast.CastId && BotSoakPlan::IsOpen(order.State); });
                if (cast.BurstMs || !taken)
                    openMs = std::max(openMs, cast.BurstMs + BOT_SOAK_OPEN_MS);
            }
            if (openMs)
                field.OpenUntilMs = std::max<uint32>(snapshot.NowMs + openMs, 1);
        }
        lane.SetFields(std::move(fields));

        lane.Sweep(snapshot, config);
        std::vector<BotSoakPlan::Gathering> gathering;
        std::vector<BotSoakPlan::Unasked> unasked;
        std::vector<BotSoakPlan::Order> orders = BotSoakPlan::PlanSoaks(snapshot, lane, config, &gathering, &unasked);
        lane.SetGathering(std::move(gathering));
        lane.Commit(snapshot, std::move(orders));
        for (BotSoakPlan::Unasked const& circle : lane.NoteUnasked(unasked))
            if (BotSoakPlan::Cast const* const cast = snapshot.FindCast(circle.Caster, circle.CastId))
            {
                std::optional<BotSoakPlan::SideStand> const stand = BotSoakPlan::SideStandOf(*cast, snapshot, config);
                BotEvent("Group", "controller", "soak_unasked").Guid(circle.Caster).By("framework").UInt("spell", cast->Spell)
                    .UInt("cast_id", circle.CastId.GetCounter()).Str("why", circle.Why).Int("remaining_ms", cast->RemainingMs).Real("x", cast->X)
                    .Real("y", cast->Y).Real("outside_yd", stand ? stand->OutsideYd : 0.0f).UInt("instance_id", map->GetInstanceId()).Emit();
            }
        BotOrder::EmitChanges(controller.OrderBoard(), map);
    }

    Spell const* SoakCastOf(Creature const* caster, uint32 spellId)
    {
        // A channelled spell with a cast time holds the channel slot during that cast too (`Spell::GetCurrentContainer`).
        for (CurrentSpellTypes const slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
            if (Spell const* const spell = caster->GetCurrentSpell(slot); spell && spell->GetSpellInfo()->Id == spellId
                && (slot == CURRENT_GENERIC_SPELL || spell->getState() == SPELL_STATE_PREPARING))
                return spell;
        return nullptr;
    }

    bool IsWholePartyCircle(Player const* bot, uint32 spellId)
    {
        if (!spellId)
            return false;
        BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(bot);
        Group const* const group = bot->GetGroup();
        if (!policy || policy->Soaks.empty() || !group)
            return false;
        uint32 alive = 0;
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const member = reference.GetSource())
                if (member->IsAlive() && member->IsInMap(bot))
                    ++alive;
        return std::any_of(policy->Soaks.begin(), policy->Soaks.end(), [&](BotEncounter::SoakRule const& rule)
            { return rule.CastSpell == spellId && (rule.AtCaster || rule.AtAreaTrigger) && rule.Soakers > 1 && rule.Soakers >= alive; });
    }

    bool LeavesWholePartyCircle(Player const* bot, float x, float y)
    {
        constexpr uint32 LEAP_AND_BACK_MS = 3000;
        constexpr float INSIDE_YD = 1.0f;       // this far inside its edge at the least
        BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(bot);
        if (!policy)
            return false;
        auto const leaves = [&](Position const& centre, float radius)
        {
            return bot->GetExactDist2d(centre) <= radius && centre.GetExactDist2d(x, y) > radius - INSIDE_YD;
        };
        for (BotEncounter::SoakRule const& rule : policy->Soaks)
        {
            if (!IsWholePartyCircle(bot, rule.CastSpell))
                continue;
            std::list<Creature*> found;
            bot->GetCreatureListWithEntryInGrid(found, rule.CasterEntry, BOT_SOAK_SEARCH_YD);
            for (Creature* const caster : found)
            {
                if (!caster->IsAlive())
                    continue;
                if (rule.AtAreaTrigger)
                {
                    for (AreaTrigger const* const circle : caster->GetAreaTriggers(rule.CastSpell))
                        if (circle->IsInWorld() && !circle->IsRemoved() && leaves(*circle, rule.Radius))
                            return true;
                    continue;
                }
                if (!leaves(*caster, rule.Radius))
                    continue;
                if (SoakCastOf(caster, rule.CastSpell))
                    return true;
                for (BotTankAt::CastDue const& due : BotTankOrders::CastsDue(caster))
                    if (due.Spell == rule.CastSpell && due.InMs <= LEAP_AND_BACK_MS)
                        return true;
            }
        }
        return false;
    }

    bool IsSoakCast(uint32 spellId)
    {
        for (BotEncounter::Policy const& policy : BotEncounter::Policies())
            for (BotEncounter::SoakRule const& rule : policy.Soaks)
                if (rule.CastSpell == spellId && !rule.AtAreaTrigger)
                    return true;
        return false;
    }

    namespace
    {
        /// The radius of the soak rule of \a spellId round its caster \a casterEntry; 0 when no rule is.
        float CasterCircleRadius(uint32 casterEntry, uint32 spellId)
        {
            for (BotEncounter::Policy const& policy : BotEncounter::Policies())
                for (BotEncounter::SoakRule const& rule : policy.Soaks)
                    if (rule.CasterEntry == casterEntry && rule.CastSpell == spellId && rule.AtCaster)
                        return rule.Radius;
            return 0.0f;
        }
    }

    void NoteCastLanded(WorldObject* caster, ObjectGuid castId, uint32 spellId, std::vector<ObjectGuid> const& hit)
    {
        if (!caster || !caster->GetMap() || !caster->GetMap()->IsDungeon())
            return;
        BotControllerRef const controller = BotControllerRef::OfObject(caster);
        if (!controller)
            return;
        BotSoakPlan::Lane lane = controller->SoakLane();
        if (!lane.Tracks(caster->GetGUID(), castId))
            return;
        // A cast that only creates its area (an areatrigger round the caster) selects nobody: the players standing in the
        // rule's circle at its end are the ones it landed on.
        std::vector<ObjectGuid> standing;
        if (Unit const* const source = caster->ToUnit(); source && hit.empty())
            if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, caster->GetMap()->GetDifficultyID());
                info && info->HasEffect(SPELL_EFFECT_CREATE_AREATRIGGER))
                if (float const radius = CasterCircleRadius(source->GetEntry(), spellId))
                    for (MapReference const& reference : caster->GetMap()->GetPlayers())
                        if (Player const* const player = reference.GetSource())
                            if (player->IsAlive() && player->GetExactDist2d(caster) <= radius)
                                standing.push_back(player->GetGUID());
        std::vector<ObjectGuid> const& landedOn = standing.empty() ? hit : standing;
        BotSoakPlan::LandResult const result = lane.Land(caster->GetGUID(), castId, landedOn, getMSTime());
        BotOrder::EmitChanges(controller->OrderBoard(), caster->GetMap());
        if (!result.Tracked)
            return;
        Unit const* const unit = caster->ToUnit();
        BotEvent("Group", "controller", "soak").Guid(caster->GetGUID()).By("framework")
            .UInt("caster_entry", unit && unit->IsCreature() ? unit->GetEntry() : 0).UInt("cast_id", castId.GetCounter())
            .UInt("spell", spellId).UInt("planned", result.Planned).UInt("ordered", result.Ordered)
            .UInt("landed", result.Landed).UInt("missed", result.Missed).UInt("unordered", result.Unordered)
            .UInt("hits", uint32(landedOn.size())).Str("unasked", result.Unasked).Emit();
    }
}
