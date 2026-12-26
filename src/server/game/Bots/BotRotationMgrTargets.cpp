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
// BotRotationMgr: where a rotation row gets its target (UnitFor, sets, enemy counts, nearby enemies and attackers).

#include "BotRotationMgr.h"
#include "BotConfig.h"
#include "BotPerf.h"
#include "BotAI.h"
#include "BotCombatMetrics.h"
#include "BotDungeonMgr.h"
#include "BotEncounter.h"
#include "BotPickUpRules.h"
#include "BotPullPlanOrders.h"
#include "BotInstanceController.h"
#include "BotOrderEmit.h"
#include "BotTacticPlanner.h"
#include "SpellAuras.h"
#include "BotHazardMgr.h"
#include "BotHealPredict.h"
#include "ChallengeModeRun.h"
#include "SmartScriptMgr.h"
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


// ---------------------------------------------------------------------------------------------
// The rotation DSL - the parser, the gate table and the evaluator.
//
// The rotation of a `bot_rotation_strategies` row is text (grammar:
// `tools/voidspark-compiler/dslcheck.py`, the reference parser; gate vocabulary:
// `tools/voidspark-compiler/aplmap.py`'s `GATES`). Everything below is read once per rotation at
// load and evaluated per rotation tick: no per-strategy C++ class, no re-parsing, and the engine
// facts the gates read are the ones the row-based rotations read (`TargetSource` is implemented by
// `BotRotationMgr` with the same helpers the per-tick loop uses).
//
// A rotation is all-or-nothing: every rule line must parse and every gate/symbol name must have an
// engine predicate here, or the loader refuses the rotation and names the line (see `Load`). A gate
// *absent* from this table is therefore engine surface to add - never a silently false rule.
// ---------------------------------------------------------------------------------------------
namespace BotRotationDsl
{

    // -----------------------------------------------------------------------------------------
    // The evaluator.
    // -----------------------------------------------------------------------------------------
    namespace
    {

        bool HasDispellableDebuff(Unit* unit)
        {
            if (!unit || DoNotDispelAuraOn(unit, DISPEL_NONE))
                return false;

            for (auto const& entry : unit->GetAppliedAuras())
            {
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.first, DIFFICULTY_NONE);
                if (info && !entry.second->IsPositive() && info->Dispel != DISPEL_NONE)
                    return true;
            }

            return false;
        }
    }
}

float BotRotationMgr::BlowOf(Unit* mob, Player* on, float& reachYd)
{
    reachYd = mob->GetMeleeRange(on);
    Creature const* const creature = mob->ToCreature();
    if (!creature || creature->CanMelee())
    {
        float landed = 0.0f;
        if (creature && sBotHealPredict->LandedSwingDamage(creature->GetEntry(), uint8(creature->GetMap()->GetDifficultyID()),
            BotHealPredict::SwingVictim::Of(on), ChallengeModeRun::GetDamageFactor(creature), landed))
            return landed;
        return UnreducedSwingDamage(mob, on);
    }
    // A shot repeated in place of a swing: its timer comes round within this.
    constexpr uint32 SHOT_REPEAT_MS = 4000;
    float blow = 0.0f;
    for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE))
    {
        if (holder.event.type != SMART_EVENT_UPDATE_IC || holder.action.type != SMART_ACTION_CAST || !holder.action.cast.spell
            || holder.target.type != SMART_TARGET_VICTIM || !holder.event.minMaxRepeat.repeatMax || holder.event.minMaxRepeat.repeatMax > SHOT_REPEAT_MS)
            continue;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(holder.action.cast.spell, creature->GetMap()->GetDifficultyID());
        if (!info)
            continue;
        bool learned = false;
        float const damage = UnreducedHitDamage(mob, info, on, nullptr, learned);
        if (damage <= blow)
            continue;
        blow = damage;
        reachYd = info->GetMaxRange(false, mob) + mob->GetCombatReach() + on->GetCombatReach();
    }
    return blow;
}

BotPickUpRules::Loose BotRotationMgr::LooseFactsOf(Player* bot, Unit* mob, Player* on) const
{
    BotPickUpRules::Loose facts;
    facts.OnHealer = IsPartyHealer(on);
    float reachYd = 0.0f;
    facts.SwingShare = BlowOf(mob, on, reachYd) / float(std::max<uint64>(1, on->GetHealth()));
    facts.VictimGapYd = mob->GetExactDist2d(on) - reachYd;
    facts.SpeedYdSec = mob->GetSpeed(MOVE_RUN);
    facts.TankYd = bot ? bot->GetDistance(mob) : 100.0f;
    return facts;
}

bool BotRotationMgr::TauntsAnotherFirst(Player* bot, Unit* victim, Player* on) const
{
    Unit* const other = ResolvePeelTarget(bot, BOT_DSL_ENEMY_RANGE);
    Player* const otherOn = other ? BotAI::LooseVictim(bot, other) : nullptr;
    return otherOn && BotPickUpRules::Before(LooseFactsOf(bot, other, otherOn), LooseFactsOf(bot, victim, on));
}

Unit* BotRotationMgr::ResolvePeelTarget(Player* bot, float range) const
{
    // Voidspark's `untaunted_enemy()`, read off the threat lists: a mob whose current
    // victim is a party member other than this bot (and not another party tank) - whatever this
    // bot's threat on it, because a mob the tank touched once and then lost is exactly the one to
    // taunt back. Excluded: the bot's own victim (the own-target rule, `target_loose`, covers it: `TauntsAnotherFirst`)
    // and a mob already under a taunt aura of the bot's. The order, inside the rule's radius, is
    // `BotPickUpRules::Before`.
    struct Candidate
    {
        Unit* Target = nullptr;
        BotPickUpRules::Loose Facts;
    };
    Candidate best;
    // The controller's tank lane gives each boss of its encounter its tank and taunts it: no peel taunt on those.
    BotEncounter::Policy const* const tankLane = [bot]() -> BotEncounter::Policy const*
    {
        BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(bot);
        return policy && policy->TankEachBoss ? policy : nullptr;
    }();

    for (Unit* const mob : BotAI::PartyFightEnemies(bot))
    {
        if (mob == bot->GetVictim() || !ThreatManager::CanHaveThreatList(mob))
            continue;
        if (tankLane && std::find(tankLane->BossEntries.begin(), tankLane->BossEntries.end(), mob->GetEntry()) != tankLane->BossEntries.end())
            continue;
        if (!bot->IsValidAttackTarget(mob) || !bot->IsWithinDistInMap(mob, range))
            continue;
        if (mob->HasAuraTypeWithCaster(SPELL_AURA_MOD_TAUNT, bot->GetGUID()))
            continue;
        // A taunt brings nothing that never walks (Starvation Effigy).
        if (Creature const* const creature = mob->ToCreature(); creature && creature->IsSessile())
            continue;
        // An encounter's walking add goes to its goal whatever its threat: a taunt on it is spent for nothing.
        if (BotEncounter::IsWalkingSpreadAdd(mob))
            continue;

        Player* const on = BotAI::LooseVictim(bot, mob);
        if (!on)
            continue;

        BotPickUpRules::Loose const facts = LooseFactsOf(bot, mob, on);
        if (!best.Target || BotPickUpRules::Before(facts, best.Facts))
            best = Candidate{ mob, facts };
    }

    return best.Target;
}

int64 BotRotationMgr::BotFactOf(Player* bot, BotRotationDsl::BotFact fact) const
{
    if (fact == BotRotationDsl::BotFact::Leaving)
        return sBotQuestMgr->IsLeaving(bot) ? 1 : 0;
    return 0;
}

int64 BotRotationMgr::ElementFactOf(Player* bot, Unit* unit, BotRotationDsl::ElementFact fact) const
{
    return fact == BotRotationDsl::ElementFact::Distance && bot && unit ? int64(bot->GetDistance(unit)) : 0;
}

// The `TargetSource` seam for `untaunted_enemy(range)`, so the gate body reaches
// the same peel scan `TargetKind::Untaunted` resolves through.
Unit* BotRotationMgr::PeelTargetFiltered(Player* bot, float range) const
{
    return ResolvePeelTarget(bot, range);
}

namespace
{

    uint32 CountNearbyEnemies(Player* bot, WorldObject* center, float range)
    {
        BotPerf::Scope const scanScope(BotPerf::Id::RotationEnemyScan);
        std::vector<Unit*> units;
        EnemyCountCheck check{ center, bot, range };
        Trinity::UnitListSearcher searcher(center, units, check);
        Cell::VisitGridObjects(center, searcher, range);

        uint32 count = 0;
        for (Unit* unit : units)
            if (bot->IsValidAttackTarget(unit))
                ++count;

        return count;
    }
}

namespace BotRotationDetail
{
    constexpr uint32 BOT_KICK_REACTION_MS = 250;

    /// Whether \a bot's move may take it out of its interrupt's reach of \a caster while it holds the kick: it is not when the
    /// reach has the yards to spare, nor while the bot chases the caster itself.
    bool MovesOutOfKick(Player* bot, Unit* caster)
    {
        constexpr float HOLD_S = 1.5f;
        if (!bot->isMoving())
            return false;
        uint32 left = 0;
        uint32 recovery = 0;
        if (SpellInfo const* const kick = sBotRotationMgr->KickSpellOf(bot, left, recovery);
            kick && kick->GetMaxRange(false, bot) - bot->GetDistance(caster) > bot->GetSpeed(MOVE_RUN) * HOLD_S)
            return false;
        BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI());
        MoveOwner const owner = ai ? ai->MoveOwnerLive() : MoveOwner::None;
        return bot->GetVictim() != caster
            || (owner != MoveOwner::None && owner != MoveOwner::Kick && owner != MoveOwner::Stand && owner != MoveOwner::Assist);
    }

    // The interrupt window of \a bot for \a caster's cast: while the bot holds the instance controller's kick order on it
    // (the order keeps every other kicker off the cast), the cast past its hold (`BotKickPlan::KickHoldMs`), which ends long
    // before the rank window's last moments, in which a hazard or a knockback can carry the kicker out of reach; else the
    // rank window.
    int64 KickWindowFor(Player* bot, Unit* caster, uint8& rank, bool& scheduled)
    {
        int64 const window = InterruptWindowMs(bot, rank, scheduled);
        if (caster && sBotRotationMgr->AssignedKickCaster(bot) == caster)
        {
            for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
                if (Spell const* const spell = caster->GetCurrentSpell(CurrentSpellTypes(i)))
                    if (spell->m_spellInfo && spell->m_spellInfo->CanBeInterrupted(bot, caster))
                    {
                        uint32 const castMs = uint32(std::max<int32>(0, spell->GetCastTime()));
                        // An order given in the middle of a cast is carried out after the time a player takes to read it.
                        // Near the cast's end it is carried out at once.
                        uint32 const age = sBotRotationMgr->KickOrderAgeMs(bot, caster);
                        if (age && age < BOT_KICK_REACTION_MS
                            && int64(spell->GetRemainingCastTime()) > BOT_INTERRUPT_MIN_REMAINING_MS + int64(BOT_KICK_REACTION_MS))
                            return 0;
                        bool const channel = spell->getState() == SPELL_STATE_CHANNELING;
                        uint32 hold = BotKickPlan::KickHoldMs(castMs, channel, MovesOutOfKick(bot, caster));
                        // Whatever it does, a player reads the cast bar first.
                        if (!channel && castMs > BOT_INTERRUPT_MIN_REMAINING_MS + 2 * BOT_KICK_REACTION_MS)
                            hold = std::max(hold, BOT_KICK_REACTION_MS);
                        if (hold)
                            return int64(castMs - hold);
                    }
            return std::numeric_limits<int32>::max();
        }
        return window;
    }

    Unit* FindNearbyAttacker(Player* bot, Unit* attacked)
    {
        Unit* best = nullptr;
        float bestDistance = 0.0f;

        for (Unit* attacker : (attacked ? attacked : bot)->getAttackers())
        {
            if (!attacker || !attacker->IsAlive())
                continue;
            if (!bot->IsValidAttackTarget(attacker))
                continue;

            float const distance = bot->GetDistance(attacker);
            if (!best || distance < bestDistance)
            {
                best = attacker;
                bestDistance = distance;
            }
        }

        return best;
    }
} // namespace BotRotationDetail

namespace
{
    // The nearest hostile unit near the bot: the DSL's `nearby_enemy` action target and the
    // head of the family's `nearby_enemies` set (`attacker` is `FindNearbyAttacker`, above).
    Unit* FindNearbyEnemy(Player* bot, float range)
    {
        std::vector<Unit*> units;
        EnemyCountCheck check{ bot, bot, range };
        Trinity::UnitListSearcher searcher(bot, units, check);
        Cell::VisitGridObjects(bot, searcher, range);

        Unit* best = nullptr;
        float bestDistance = 0.0f;
        for (Unit* unit : units)
        {
            if (!bot->IsValidAttackTarget(unit))
                continue;

            float const distance = bot->GetDistance(unit);
            if (!best || distance < bestDistance)
            {
                best = unit;
                bestDistance = distance;
            }
        }

        return best;
    }
}

// The DSL's engine facts. Every one of these is the *existing* resolver or
// scan the row-based walker uses, so a `lowest_ally` rule and a `lowest_ally` row cannot pick
// different members, and a `party_member` heal goes through `ResolvePartyHealTarget` itself.
Unit* BotRotationMgr::UnitFor(Player* bot, Unit* victim, BotRotationDsl::TargetKind kind, uint8 healBandPct, uint32 healSpellId) const
{
    switch (kind)
    {
        case BotRotationDsl::TargetKind::None:
        case BotRotationDsl::TargetKind::PointerGate:
            return nullptr;
        case BotRotationDsl::TargetKind::Self:
            return bot;
        case BotRotationDsl::TargetKind::Victim:
        case BotRotationDsl::TargetKind::CurrentTarget:
            return victim && victim->IsAlive() ? victim : nullptr;
        case BotRotationDsl::TargetKind::Untaunted:
            return ResolvePeelTarget(bot, BOT_DSL_ENEMY_RANGE);
        case BotRotationDsl::TargetKind::Interruptible:
        case BotRotationDsl::TargetKind::Kick:
        {
            // The cast the party's assignment gave this bot, whoever its victim is, once it
            // is inside the bot's window and the kick reaches it (a stepping-in bot first walks to it).
            if (Unit* const assigned = AssignedKickCaster(bot))
            {
                uint8 assignedRank = BOT_INTERRUPT_NO_RANK;
                bool scheduled = false;
                int64 remaining = 0;
                if (assigned->IsAlive() && KickInRange(KickUnit(bot, ReadyKickSpell(bot)), ReadyKickSpell(bot), assigned)
                    && FindInterruptibleCast(assigned, bot, KickWindowFor(bot, assigned, assignedRank, scheduled), remaining))
                    return assigned;
            }
            return victim && victim->IsAlive() && IsCastingInterruptible(victim, bot) ? victim : nullptr;
        }
        case BotRotationDsl::TargetKind::PartyMember:
        {
            // The in-instance healer's gate, on the selection itself so
            // no caller can reach the kind without it: the bot *is* the party's healer, the party
            // stands inside an instance, and `Bot.Heal.Enabled` (read here) is on - off means the operator who turned the healer off gets no heal
            // cast at all, not a healer that heals through a disabled switch. `Bot.Heal.OpenWorld` lifts only the instance term (default 0 keeps the old gate
            // byte-for-byte), so a healer can be asked to heal the party outdoors as well. An
            // ungrouped bot selects only itself, so neither the instance nor the OpenWorld term
            // applies to it.
            //
            // Then the member itself: the one with the highest urgency score among those inside
            // the rule's band, skipping anyone not actually hurt or already the
            // target of a heal in flight - `ResolvePartyHealTarget` is the authority (native's
            // `target_type = 3` rows reach the same selection), and the rule's own gates then apply
            // on top of the member it picked.
            bool const openWorld = sBotConfig->Heal.OpenWorld;
            if ((bot->GetGroup() && !openWorld && (!bot->GetMap() || !bot->GetMap()->Instanceable())) || !IsPartyHealer(bot)
                || !sBotConfig->Heal.Enabled)
                return nullptr;
            return ResolvePartyHealTarget(bot, healBandPct, healSpellId).Target;
        }
        case BotRotationDsl::TargetKind::LowestAlly:
            // Voidspark's `lowest_hp_on_map(...)`: the role/range-filtered scan below, with the
            // engine's own defaults (`map_id` 0 = any, `role` 0 = any, the family's 45-yard reach).
            return LowestHpOnMapFiltered(bot, 0, BOT_DSL_ALLY_RANGE, 0);
        case BotRotationDsl::TargetKind::LowestManaAlly:
        {
            Group* const group = bot->GetGroup();
            if (!group)
                return nullptr;

            Unit* best = nullptr;
            float bestPct = 101.0f;
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (!member || member == bot || !member->IsAlive() || member->GetMap() != bot->GetMap())
                    continue;
                if (member->GetPowerType() != POWER_MANA)   // a *mana* caster is who this gate means
                    continue;
                if (!bot->IsWithinDistInMap(member, BOT_DSL_ALLY_RANGE) || !bot->IsWithinLOSInMap(member)
                    || InterferenceRefuses(bot, member))
                    continue;

                float const pct = member->GetPowerPct(member->GetPowerType());
                if (!best || pct < bestPct)
                {
                    best = member;
                    bestPct = pct;
                }
            }

            return best;
        }
        case BotRotationDsl::TargetKind::GroupTank:
        {
            Group* const group = bot->GetGroup();
            if (!group)
                return nullptr;

            // On a map with an instance controller a healer takes one of the living tanks: its rank among the group's
            // healers on the map (dead ones too, in guid order) modulo the number of living tanks (in guid order).
            if (IsPartyHealer(bot) && BotControllerRef::OfObject(bot))
            {
                std::vector<Player*> tanks;
                std::vector<ObjectGuid> healers;
                for (GroupReference const& reference : group->GetMembers())
                {
                    Player* const member = reference.GetSource();
                    if (!member || member->GetMap() != bot->GetMap())
                        continue;
                    if (member->IsAlive() && sBotLfgMgr->IsPartyTank(member))
                        tanks.push_back(member);
                    else if (IsPartyHealer(member))
                        healers.push_back(member->GetGUID());
                }
                if (tanks.size() > 1)
                {
                    std::sort(tanks.begin(), tanks.end(), [](Player const* a, Player const* b) { return a->GetGUID() < b->GetGUID(); });
                    std::sort(healers.begin(), healers.end());
                    size_t const rank = size_t(std::find(healers.begin(), healers.end(), bot->GetGUID()) - healers.begin());
                    Player* const tank = tanks[rank % tanks.size()];
                    return InterferenceRefuses(bot, tank) ? nullptr : tank;
                }
            }

            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (member && member->IsAlive() && member->GetMap() == bot->GetMap() && sBotLfgMgr->IsPartyTank(member))
                    return InterferenceRefuses(bot, member) ? nullptr : member;
            }

            return nullptr;
        }
        case BotRotationDsl::TargetKind::Attacker:
            return FindNearbyAttacker(bot);
        case BotRotationDsl::TargetKind::NearbyEnemy:
            return FindNearbyEnemy(bot, BOT_DSL_ENEMY_RANGE);
        case BotRotationDsl::TargetKind::Focus:
        {
            // The bot's selected target is a GUID here, so the unit is looked up the way every
            // other selection in this file does.
            ObjectGuid const guid = bot->GetTarget();
            Unit* const target = !guid.IsEmpty() ? ObjectAccessor::GetUnit(*bot, guid) : nullptr;
            return target && target->IsAlive() && target->GetMap() == bot->GetMap() && bot->IsValidAttackTarget(target) ? target : nullptr;
        }
        case BotRotationDsl::TargetKind::DispelCandidate:
        {
            Group* const group = bot->GetGroup();
            if (!group)
                return nullptr;

            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (member && member->IsAlive() && member->GetMap() == bot->GetMap()
                    && bot->IsWithinDistInMap(member, BOT_HEAL_RANGE) && !InterferenceRefuses(bot, member)
                    && !sBotRotationMgr->DispelClaimed(bot, member) && BotRotationDsl::HasDispellableDebuff(member))
                    return member;
            }

            return nullptr;
        }
    }

    return nullptr;
}

Unit* BotRotationMgr::LowestHpOnMapFiltered(Player* bot, uint8 role, float range, uint32 mapId) const
{
    // Voidspark's `lowest_hp_on_map(map_id, role, range)`: the living member of the bot's party on
    // the bot's own map with the lowest health, inside \a range and in line of sight, optionally
    // restricted to \a role (0 = any) and to \a mapId (0 = any - the emitted argument is the bot's
    // own map id, so this is behaviour-preserving), never the bot itself and never a member at full
    // health ("not actually hurt" - the rotation's own `lowest_hp_on_map_guid != self_guid` clause and
    // the family's guard say the same). `role` follows the family's order: 1 tank, 2 healer, 3 damage.
    Group* const group = bot->GetGroup();
    if (!group)
        return nullptr;

    Unit* best = nullptr;
    float bestPct = 101.0f;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member == bot || !member->IsAlive() || member->GetMap() != bot->GetMap())
            continue;
        if (mapId != 0 && member->GetMapId() != mapId)
            continue;
        if (!bot->IsWithinDistInMap(member, range) || !bot->IsWithinLOSInMap(member) || InterferenceRefuses(bot, member))
            continue;

        if (role)
        {
            uint8 const memberRole = sBotLfgMgr->IsPartyTank(member) ? 1
                : (sBotRotationMgr->IsPartyHealer(member) ? 2 : 3);
            if (memberRole != role)
                continue;
        }

        float const pct = member->GetHealthPct();
        if (pct >= 100.0f)
            continue;
        if (!best || pct < bestPct)
        {
            best = member;
            bestPct = pct;
        }
    }

    return best;
}

uint32 BotRotationMgr::EnemiesWithin(Player* bot, WorldObject* center, float range) const
{
    return CountNearbyEnemies(bot, center, range);
}

void BotRotationMgr::CollectSet(Player* bot, Unit* /*victim*/, BotRotationDsl::Set set, std::vector<BotRotationDsl::Element>& out) const
{
    out.clear();

    switch (set)
    {
        case BotRotationDsl::Set::Attackers:
        case BotRotationDsl::Set::FightableAttackers:
        {
            for (Unit* attacker : bot->getAttackers())
            {
                if (!attacker)
                    continue;
                if (set != BotRotationDsl::Set::Attackers && !attacker->IsAlive())
                    continue;
                if (set == BotRotationDsl::Set::FightableAttackers && !bot->IsValidAttackTarget(attacker))
                    continue;

                out.push_back(BotRotationDsl::Element{ attacker, nullptr });
            }
            return;
        }
        case BotRotationDsl::Set::AliveNearbyEnemies:
        {
            std::vector<Unit*> units;
            EnemyCountCheck check{ bot, bot, AOE_COUNT_RANGE };
            Trinity::UnitListSearcher searcher(bot, units, check);
            Cell::VisitGridObjects(bot, searcher, AOE_COUNT_RANGE);

            for (Unit* unit : units)
                if (bot->IsValidAttackTarget(unit))
                    out.push_back(BotRotationDsl::Element{ unit, nullptr });
            return;
        }
        case BotRotationDsl::Set::OwnAuras:
        {
            for (auto const& entry : bot->GetAppliedAuras())
                out.push_back(BotRotationDsl::Element{ nullptr, entry.second->GetBase() });
            return;
        }
        case BotRotationDsl::Set::InTheWay:
        case BotRotationDsl::Set::Objectives:
        case BotRotationDsl::Set::PartyFights:
        case BotRotationDsl::Set::InRange:
            // The target blocks' sets - only the target layer's source collects them.
            return;
        case BotRotationDsl::Set::PartyMembers:
        {
            // The family's `ctx.group.members()` - the bot's party on its own map, the
            // bot included (a group's member list carries it), and the bot alone when ungrouped
            // (the solo branches). Dead members are skipped, exactly as the family's own loops do.
            bool grouped = false;
            if (Group* const group = bot->GetGroup())
                for (GroupReference const& reference : group->GetMembers())
                {
                    grouped = true;
                    Player* const member = reference.GetSource();
                    if (!member || member->GetMap() != bot->GetMap() || !member->IsAlive())
                        continue;
                    out.push_back(BotRotationDsl::Element{ member, nullptr });
                }
            if (!grouped)
                out.push_back(BotRotationDsl::Element{ bot, nullptr });
            return;
        }
    }
}
