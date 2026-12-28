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
// BotRotationMgr: resurrect reach, the resurrection spells a bot knows and TryResurrectPartyMember.

#include "BotRotationMgr.h"
#include "BotConfig.h"
#include "BotPerf.h"
#include "BotAI.h"
#include "BotCombatMetrics.h"
#include "BotDungeonMgr.h"
#include "BotEncounter.h"
#include "BotPullPlanOrders.h"
#include "BotRecoveryRules.h"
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
#include "InstanceScript.h"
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
#include <memory>
#include <mutex>
#include <map>
#include <unordered_map>
#include <set>

#include "BotRotationMgrInternal.h"

using namespace BotRotationDetail;


namespace
{

    // How often the resurrection spell of a bot that knows none is looked for
    // again: the scan walks the whole spellbook, and "this class has not learned
    // its resurrection yet" is a state that changes with a level-up or a spec
    // change, not per tick.
    constexpr uint32 BOT_RESURRECT_RESCAN_MS = 60000;

    // Whether the spell is one of the two the core answers with a resurrection
    // *request*: `Spell::EffectResurrect` (`SPELL_EFFECT_RESURRECT`) and
    // `Spell::EffectResurrectWithAura` (`SPELL_EFFECT_RESURRECT_WITH_AURA`). The
    // third handler, `Spell::EffectResurrectNew`, has no entry in the effect table
    // in this revision, so nothing can reach it.
    bool HasResurrectEffect(SpellInfo const* spell)
    {
        for (SpellEffectInfo const& effect : spell->GetEffects())
            if (effect.IsEffect()
                && (effect.Effect == SPELL_EFFECT_RESURRECT || effect.Effect == SPELL_EFFECT_RESURRECT_WITH_AURA))
                return true;
        return false;
    }

    // Whether one of the bot's *other* party members is already casting a
    // resurrection at \a target. A resurrection's cast takes seconds and only
    // leaves a request when it lands, so the "already has a request" test does not
    // cover a healer mid-cast: without this two healers raise the same corpse, and
    // the core refuses the second request (the cast is wasted). The same
    // suppression `mod-playerbots` makes in `IsTargetOfResurrectSpell`.
    bool IsResurrectInFlightOn(Group* group, Player* bot, Player* target)
    {
        if (!group || !target)
            return false;

        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || member == bot || !member->IsNonMeleeSpellCast(false))
                continue;

            for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
            {
                Spell* const spell = member->GetCurrentSpell(CurrentSpellTypes(i));
                if (!spell || !spell->m_spellInfo)
                    continue;
                if (spell->m_targets.GetUnitTargetGUID() != target->GetGUID())
                    continue;
                if (HasResurrectEffect(spell->m_spellInfo))
                    return true;
            }
        }

        return false;
    }

    /// Whether the form \a bot is in refuses \a info. An aura of the caster lifts the form's refusal for the spells it names (`Spell::CheckCast`):
    /// Bear Form 5487 does for Rebirth 20484.
    bool FormRefuses(Player const* bot, SpellInfo const* info)
    {
        if (bot->GetShapeshiftForm() == FORM_NONE || info->CheckShapeshift(bot->GetShapeshiftForm()) == SPELL_CAST_OK)
            return false;
        return std::ranges::none_of(bot->GetAuraEffectsByType(SPELL_AURA_MOD_IGNORE_SHAPESHIFT),
            [info](AuraEffect const* effect) { return effect->IsAffectingSpell(info); });
    }

    /// What the core would answer to \a info cast at \a target by \a bot out of its form.
    SpellCastResult CastResultWithoutForm(Player* bot, Player* target, SpellInfo const* info)
    {
        SpellCastTargets targets;
        targets.SetUnitTarget(target);
        std::unique_ptr<Spell> const spell = std::make_unique<Spell>(bot, info, TRIGGERED_IGNORE_SHAPESHIFT);
        spell->InitExplicitTargets(targets);
        return spell->CheckCast(true);
    }
}

float BotRotationMgr::ResurrectRange(Player* bot, bool inCombat)
{
    float const fallback = sBotConfig->Resurrect.Range;
    if (!bot)
        return fallback;
    ResurrectSpells const spells = GetResurrectSpells(bot);
    float best = 0.0f;
    for (uint32 const spellId : { inCombat ? 0u : spells.OutOfCombat, spells.BattleRes })
        if (spellId)
            if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE))
                best = std::max(best, info->GetMaxRange(true, bot));
    return best > 0.0f ? best : fallback;
}

BotRotationMgr::ResurrectSpells BotRotationMgr::GetResurrectSpells(Player* bot)
{
    // `ResurrectSpellOf` asks this of other party members (humans included), so the
    // cache is not the asking bot's own state: read and write it under `_resurrectMutex`, and do
    // the spellbook scan outside the lock.
    ObjectGuid const guid = bot->GetGUID();
    ResurrectSpells known;
    {
        std::lock_guard<std::mutex> lock(_resurrectMutex);
        auto const itr = _resurrectSpells.find(guid);
        if (itr != _resurrectSpells.end())
            known = itr->second;
    }

    uint32 const now = getMSTime();
    bool scan = !known.Scanned
        || (known.OutOfCombat && !bot->HasSpell(known.OutOfCombat))
        || (known.BattleRes && !bot->HasSpell(known.BattleRes));
    if (!scan && !known.OutOfCombat && !known.BattleRes
        && getMSTimeDiff(known.LastScanMs, now) >= BOT_RESURRECT_RESCAN_MS)
        scan = true;

    if (!scan)
        return known;

    known = ResurrectSpells{};
    known.Scanned = true;
    known.LastScanMs = now;

    // The bot's *own* spellbook, not a table of ids: whatever class and spec it
    // is, its resurrection - the right rank, the spec variant, a future class's -
    // is exactly what this bot has learned. The effect list is the same data the
    // core's two answerable handlers switch on.
    for (auto const& [spellId, playerSpell] : bot->GetSpellMap())
    {
        if (playerSpell.state == PLAYERSPELL_REMOVED || !playerSpell.active)
            continue;

        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!info || info->IsPassive() || !HasResurrectEffect(info))
            continue;

        // The spell's own combat-usability flag, not a hand list: the flagged one
        // is the class's out-of-combat resurrection, the unflagged one its battle
        // res. The lowest id wins each slot so the pick is stable.
        uint32& slot = info->CanBeUsedInCombat(bot) ? known.BattleRes : known.OutOfCombat;
        if (!slot || spellId < slot)
            slot = spellId;
    }

    BotEvent("Combat", "rotation", "resurrect").Bot(bot).Str("what", "known").UInt("known_spells", bot->GetSpellMap().size())
        .UInt("out_of_combat", known.OutOfCombat).UInt("battle_res", known.BattleRes).Emit();

    {
        std::lock_guard<std::mutex> lock(_resurrectMutex);
        _resurrectSpells[guid] = known;
    }
    return known;
}

uint32 BotRotationMgr::ResurrectSpellOf(Player* player)
{
    if (!player)
        return 0;

    ResurrectSpells const spells = GetResurrectSpells(player);
    return spells.OutOfCombat ? spells.OutOfCombat : spells.BattleRes;
}

uint32 BotRotationMgr::BattleResSpellOf(Player* player)
{
    return player ? GetResurrectSpells(player).BattleRes : 0;
}

bool BotRotationMgr::KeepsFormFromRaising(Player* player)
{
    SpellInfo const* const info = player ? sSpellMgr->GetSpellInfo(BattleResSpellOf(player), DIFFICULTY_NONE) : nullptr;
    if (!info || !FormRefuses(player, info))
        return false;
    uint32 const attackers = uint32(std::count_if(player->getAttackers().begin(), player->getAttackers().end(),
        [](Unit const* attacker) { return attacker->IsCreature() && attacker->IsAlive(); }));
    return BotBattleResRules::KeepsForm(sBotLfgMgr->IsPartyTank(player) ? BotBattleResRules::Role::Tank : BotBattleResRules::Role::Damage, true, attackers);
}

bool BotRotationMgr::HealsFirst(Player const* bot) const
{
    constexpr float HealReachYards = 40.0f;
    Group const* const group = bot ? bot->GetGroup() : nullptr;
    if (!group || bot->IsInCombat() || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;
    float lowestPct = 100.0f;
    for (GroupReference const& reference : group->GetMembers())
        if (Player const* const member = reference.GetSource(); member && member->IsInWorld() && member->IsAlive()
            && member->GetMap() == bot->GetMap() && bot->IsWithinDistInMap(member, HealReachYards))
            lowestPct = std::min(lowestPct, member->GetHealthPct());
    return lowestPct < BotRecoveryRules::HEAL_FIRST_PCT
        && BotRecoveryRules::HealsFirst(IsPartyHealer(bot), bot->GetPowerPct(POWER_MANA), lowestPct);
}

bool BotRotationMgr::TryResurrectPartyMember(Player* bot, bool inCombat)
{
    if (!sBotConfig->Resurrect.Enabled)
        return false;

    // The in-instance party behaviour, the same gate the healer and peel kinds use
    //: outside an instance a dead groupmate is the corpse
    // recovery's business, not a cast this assistant makes.
    if (!bot->GetMap() || !bot->GetMap()->Instanceable())
        return false;

    // A resurrect is a cast like any other: nothing is started on top of an
    // in-flight cast or channel.
    if (bot->HasUnitState(UNIT_STATE_CASTING))
        return false;

    Group* const group = bot->GetGroup();
    if (!group)
        return false;

    // Nothing below acts without a dead member on the bot's map: the walk that picks one skips every other member.
    bool anyDead = false;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const member = reference.GetSource(); member && member != bot && !member->IsAlive() && member->IsInWorld()
            && member->GetMap() == bot->GetMap())
        {
            anyDead = true;
            break;
        }
    if (!anyDead)
        return false;

    // The dead wait for the living: a member low after the fight would die during the cast.
    if (!inCombat && HealsFirst(bot))
        return false;

    float const range = ResurrectRange(bot, inCombat);

    // While an encounter of an instance whose controller plans the battle res is in progress, every resurrection spends one
    // of its charges (a bot out of combat, just raised, included): the bot raises only the member its accepted order names,
    // so the controller chooses the raiser and the target and keeps the casts within the encounter's charges.
    std::optional<ObjectGuid> const ordered = BattleResOrderTarget(bot);
    if (ordered && ordered->IsEmpty())
        return false;

    Player* target = nullptr;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member == bot || member->IsAlive() || !member->IsInWorld()
            || member->GetMap() != bot->GetMap())
            continue;
        if (ordered && member->GetGUID() != *ordered)
            continue;

        // One pending request at a time - the core's own guard on all three
        // resurrect effects - so a member that already carries one is skipped
        // rather than cast at (the cast would be refused and the slot burnt).
        if (member->IsResurrectRequested())
            continue;

        // ... and nobody else is already *casting* at it (a cast leaves no request
        // until it lands), or two healers burn a ten-second cast on one corpse.
        if (IsResurrectInFlightOn(group, bot, member))
            continue;

        if (!bot->IsWithinDistInMap(member, range))
            continue;

        target = member;
        break;
    }

    if (!target)
        return false;

    ResurrectSpells const spells = GetResurrectSpells(bot);

    // The dead member is worth a line when the bot has nothing to raise it with:
    // a class that never learned its resurrection (a bot created before its spec
    // kit was taken, or below the ability's level) is otherwise indistinguishable
    // from a party with nobody dead.
    if (!spells.OutOfCombat && !spells.BattleRes)
    {
        if (SkipLogOnce(bot, 0xF0000040u))
            BotEvent("Combat", "rotation", "resurrect").Bot(bot).Str("what", "no_spell").Str("target", target->GetName()).Emit();
        return false;
    }

    // In combat only a spell the game allows there is considered at all
    // (`Spell::CheckCast` refuses a `SPELL_ATTR0_NOT_IN_COMBAT_ONLY_PEACEFUL` spell
    // mid-fight): that is the battle res. Out of combat the class's own
    // out-of-combat resurrection comes first - it is the one that is *for* this -
    // and the battle res is the fallback for a bot whose only resurrection is that
    // one (a druid's Rebirth works out of combat too).
    // In a keystone run every battle res spends one of the dungeon's shared charges, out of combat too: out of combat
    // it is cast only on the controller's order, never as the fallback.
    InstanceScript const* const script = bot->GetInstanceScript();
    bool const pooled = script && script->IsKeystoneCombatResurrection();
    uint32 const attempts[2] = { inCombat ? spells.BattleRes : spells.OutOfCombat,
                                 inCombat || (pooled && !ordered) ? 0u : spells.BattleRes };

    for (uint32 const spellId : attempts)
    {
        if (!spellId)
            continue;

        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!info)
            continue;
        if (!bot->GetSpellHistory()->IsReady(info) || BotAI::GlobalCooldownBars(bot, info))
            continue;

        // On its way out of harmful ground or a strike it stops for no raise: the walk ends the cast, and the stop ends the walk.
        if (BotAI::LeavesOnFoot(bot) && BotAI::CastHoldsInPlace(bot, info))
            continue;

        // The same two cast preconditions the rotation applies: a mounted caster can
        // cast nothing that is not mount-allowed, and the target must be in front. A bot in the air on a flight leg
        // casts after the landing (BotTravelMgr::OnFlightLeg).
        if (BotTravelMgr::OnFlightLeg(bot))
            continue;
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);
        BotAI::FaceForAction(bot, target);
        // A spell the bot's form refuses (a feral druid's Rebirth in Cat Form, SPELL_FAILED_NOT_SHAPESHIFT): a player's
        // client leaves the form before the cast. The form is left only for a cast the core accepts then (a corpse out of the spell's
        // sight refuses it, and the rotation takes the form again), and by a tank only while nothing attacks it.
        if (FormRefuses(bot, info))
        {
            if (inCombat && KeepsFormFromRaising(bot))
                continue;
            if (SpellCastResult const without = CastResultWithoutForm(bot, target, info); without != SPELL_CAST_OK)
            {
                BotEvent("Combat", "rotation", "resurrect").Bot(bot).Str("what", "keeps_form").Str("target", target->GetName())
                    .UInt("spell", spellId).UInt("result", uint32(without)).Emit();
                if (ordered)
                    RefuseBattleResOrder(bot, without == SPELL_FAILED_LINE_OF_SIGHT);
                continue;
            }
            BotEvent("Combat", "rotation", "resurrect").Bot(bot).Str("what", "unshift").Str("target", target->GetName())
                .UInt("spell", spellId).UInt("form", uint32(bot->GetShapeshiftForm())).Emit();
            bot->RemoveAurasByType(SPELL_AURA_MOD_SHAPESHIFT);
        }

        // The controller's battle res order is cast where the raiser stands: a cast time the move would refuse
        // (SPELL_FAILED_MOVING: a feral druid chasing its victim) stops the walk first, as a player stops to cast.
        int32 castMs = int32(info->CalcCastTime());
        bot->ModSpellCastTime(info, castMs);
        if (ordered && bot->isMoving() && castMs > 0 && !bot->CanCastSpellWhileMoving(info)
            && info->InterruptFlags.HasFlag(SpellInterruptFlags::Movement))
        {
            BotEvent("Combat", "rotation", "resurrect").Bot(bot).Str("what", "stop_to_cast").Str("target", target->GetName())
                .UInt("spell", spellId).Emit();
            bot->StopMoving();
        }

        SpellCastResult result;
        {
            BotCastSiteScope const castSite(BotCastSite::Resurrect);
            result = bot->CastSpell(static_cast<WorldObject*>(target), spellId);
        }
        if (result == SPELL_CAST_OK)
        {
            uint64 const orderId = ordered ? FireBattleResOrder(bot, target, spellId) : 0;
            BotEvent("Combat", "rotation", "resurrect").Bot(bot).Str("what", "raised").Str("target", target->GetName()).UInt("spell", spellId)
                .Bool("in_combat", inCombat).Real("distance", bot->GetDistance(target)).UInt("map", bot->GetMapId())
                .UInt("order_id", orderId).Emit();
            return true;
        }

        // Throttled like the rotation's own refusals: this is attempted on every tick
        // the party has a corpse, and the structural refusals are the interesting
        // ones to see once (out of the spell's own reach, or an encounter whose
        // battle-res charge is spent - SPELL_FAILED_TARGET_CANNOT_BE_RESURRECTED).
        if (SkipLogOnce(bot, spellId))
            BotEvent("Combat", "rotation", "resurrect").Bot(bot).Str("what", "refused").Str("target", target->GetName()).UInt("spell", spellId)
                .UInt("result", uint32(result)).Emit();
    }

    return false;
}
