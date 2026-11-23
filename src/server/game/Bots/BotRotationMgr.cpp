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
#include "BotSpecMgr.h"
#include "BotAI.h"
#include "BotCombatMetrics.h"
#include "BotEventLog.h"
#include "BotHealPredict.h"
#include "BotTimeline.h"
#include "BotConsumables.h"
#include "BotDungeonMgr.h"
#include "BotTravelMgr.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotQuestMgr.h"
#include "CellImpl.h"
#include "CharacterCache.h"
#include "CharacterDatabase.h"
#include "Config.h"
#include "DB2Stores.h"
#include "Group.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Item.h"
#include "SpellAuraEffects.h"
#include "LFG.h"
#include "Log.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Player.h"
#include "CreatureAIImpl.h"
#include "ScriptedCreature.h"
#include "SmartAI.h"
#include "SmartScript.h"
#include "GameTime.h"
#include "Map.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "ThreatManager.h"
#include "Timer.h"
#include "Util.h"
#include <unordered_set>
#include <algorithm>
#include <array>
#include <bit>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <mutex>
#include <map>
#include <unordered_map>
#include <set>
#include <tuple>

namespace
{
    /// Item 1029: the fight a rotation row belongs to (the guide-step attempt and routed trip, 0 = none).
    BotEvent& FightSpan(BotEvent& ev, Player const* bot)
    {
        auto const ctx = sBotQuestMgr->GetCombatContext(bot);
        return ev.Span(ctx.Attempt, ctx.Trip);
    }
}

// Roadmap item 323, part 3 - **core file:line citations**. Every rotation refusal and every
// post-cast verification line carries the `file:line` it was emitted from, so "the bot cast
// nothing and the log says nothing" is diagnosable from `Bots.log` alone, without a rebuild and
// without stepping through the rotation. `__FILE_NAME__` is the compiler's trimmed source name
// (GCC/Clang); the fallback keeps other compilers building.
#ifndef __FILE_NAME__
#define __FILE_NAME__ __FILE__
#endif
#define BOT_ROTATION_STR2(x) #x
#define BOT_ROTATION_STR(x) BOT_ROTATION_STR2(x)
#define BOT_ROTATION_SITE __FILE_NAME__ ":" BOT_ROTATION_STR(__LINE__)

namespace
{
    // How often the rotation is allowed to run per bot (Player::Update ticks far
    // more often). Fast enough to cast on every global cooldown, slow enough to
    // keep the grid scans cheap.
    constexpr uint32 ROTATION_INTERVAL_MS = 200;

    // Item 1073: a spell on the universal global cooldown category (StartRecoveryCategory 133, Crusader Strike);
    // only its category is read, to ask how long the bot's running global cooldown has left.
    constexpr uint32 ROTATION_GCD_PROBE_SPELL = 35395;

    // Radius around the target used to count nearby enemies for the AoE gates.
    constexpr float AOE_COUNT_RANGE = 10.0f;

    // Health below which a rotation step with no condition row that is a heal is
    // considered worth casting (spells without a row have no HP gate of their own).
    constexpr float DEFAULT_HEAL_HP_PCT = 90.0f;

    // Roadmap item 96: how far from the healer a party member may stand and still
    // be picked as a heal target. Conservative under every heal's own range
    // (Renew and Power Word: Shield reach 40 yd), so it never refuses a cast the
    // spell itself would allow - the cast re-checks the real range. A healer does
    // not walk to a target that is out of range (it follows the party instead).
    constexpr float BOT_HEAL_RANGE = 30.0f;

    // Roadmap item 232 (the heal swap policy). The three numbers its round
    // decided (r22): the in-flight cast must still have at least this much left
    // before abandoning it can buy anything (a cast about to land is never
    // cancelled - "never below the floor"), the emergency member must be at least
    // this many percentage points below the member the cast is aimed at, and two
    // cancels by one bot must never follow each other closer than this.
    constexpr uint32 BOT_HEAL_SWAP_FLOOR_MS = 1000;
    constexpr uint8 BOT_HEAL_SWAP_DELTA_PCT = 30;
    constexpr uint32 BOT_HEAL_SWAP_INTERVAL_MS = 1500;

    // Roadmap item 247: how far from the bot a dead party member may be and still
    // be picked as a resurrection target. Conservative under every resurrection's
    // own range, like BOT_HEAL_RANGE is under the heals - the cast re-checks the
    // real range and reports the refusal. A bot does not walk to a corpse.
    constexpr float BOT_RESURRECT_RANGE = 30.0f;

    // How often the resurrection spell of a bot that knows none is looked for
    // again: the scan walks the whole spellbook, and "this class has not learned
    // its resurrection yet" is a state that changes with a level-up or a spec
    // change, not per tick.
    constexpr uint32 BOT_RESURRECT_RESCAN_MS = 60000;

    // Roadmap item 267 (the DSL): the two radii the grammar's own gate vocabulary names - the
    // family's `lowest_hp_on_map(map_id, unknown, x, y, z, 45)` reach (the target of `Intervene`,
    // and of the Rallying Cry guard) and the head of its `nearby_enemies` set.
    constexpr float BOT_DSL_ALLY_RANGE = 45.0f;
    constexpr float BOT_DSL_ENEMY_RANGE = 30.0f;

    // Item 266: `WoundedFriendCount`'s solo survival floor (Voidspark audit B22, patch
    // `208033-208049`). Ungrouped, a "wounded friend" is the bot itself, but only below this
    // percent - without the clamp a scratched solo healer's `count(party_members, hp_pct <= 92)`
    // stays 1 and freezes all its damage.
    constexpr uint8 BOT_DSL_SOLO_WOUNDED_CLAMP_PCT = 45;

    // Roadmap item 323 (follow-up): how long the core's own hit result for a missed cast stays
    // usable by the post-cast verification of that cast. The check resolves `cast time + 300 ms`
    // after the cast, and the core records the result when the spell reaches its target, so a
    // generous window costs nothing (one small record) and keeps a missile's travel time from
    // throwing the answer away.
    constexpr uint32 BOT_CAST_MISS_WINDOW_MS = 10000;

    // Cap on the records kept per bot, exactly like the pending-cast queue's.
    constexpr size_t BOT_CAST_MISS_QUEUE_MAX = 16;

    // Roadmap item 352 - the interrupt timing/pacing band (the family's
    // `interruptible_caster()`): skip a cast about to finish (the kick would land
    // after it) and one that has barely started (a human reads the cast bar
    // first). The per-bot jitter decorrelates a group's kicks so they stagger
    // across the cast instead of all firing on the first tick. The rank schedule
    // the family layers on top of this is not here: our engine has no rank source
    // (roadmap item 355), so this is the plan-less default.
    constexpr int64 BOT_INTERRUPT_MIN_REMAINING_MS = 350;
    constexpr int64 BOT_INTERRUPT_MAX_REMAINING_MS = 1200;
    constexpr uint64 BOT_INTERRUPT_JITTER_SPAN_MS = 800;

    // Roadmap item 355 - the interrupt **rank schedule**. The family's
    // `pve_order.interrupt_rank` picks the window a bot's kick may land in;
    // `RefreshInterruptRanks` assigns the rank (0..N-1 for the party's
    // interrupt-capable members, 0xFF for everyone else), and the window below
    // is read here. Rank 0 keeps the item-352 jitter cap - it is the plan-less
    // default, exactly like every bot outside a driven run.
    constexpr int64 BOT_INTERRUPT_RANK1_WINDOW_MS = 800;
    constexpr int64 BOT_INTERRUPT_RANK2_WINDOW_MS = 550;
    constexpr int64 BOT_INTERRUPT_OFF_RANK_WINDOW_MS = 450;
    constexpr uint8 BOT_INTERRUPT_NO_RANK = 0xFF;

    // Roadmap item 355 (the kick claim): how long past the enemy cast's own remaining time a
    // claim stays valid. The cast cannot outlive it, and the margin absorbs the tick granularity
    // between the kick being issued and the claim being swept, so a claim never blocks a backup
    // on a cast that is already over.
    constexpr uint32 BOT_INTERRUPT_CLAIM_EXPIRY_MARGIN_MS = 500;

    // Roadmap item 355 (miss release): how long after an accepted kick the claimed enemy cast is
    // given to stop before the kick is judged to have missed / been dodged / resisted. Past this a
    // still-running cast releases the claim so a backup can interrupt it.
    constexpr uint32 BOT_INTERRUPT_CLAIM_MISS_GRACE_MS = 150;

    // Roadmap item 323, part 3: the name of the core's own cast result a refusal carries, so a
    // refusal line reads as the core's reason rather than a bare number. Covers the results a
    // rotation cast actually hits; anything else prints numerically, which is still the core's
    // value from `Spell::CheckCast`.
    char const* SpellCastResultName(SpellCastResult result)
    {
        switch (result)
        {
            case SPELL_CAST_OK:                                return "SPELL_CAST_OK";
            case SPELL_FAILED_NOT_READY:                       return "SPELL_FAILED_NOT_READY";
            case SPELL_FAILED_OUT_OF_RANGE:                    return "SPELL_FAILED_OUT_OF_RANGE";
            case SPELL_FAILED_LINE_OF_SIGHT:                   return "SPELL_FAILED_LINE_OF_SIGHT";
            case SPELL_FAILED_NO_POWER:                        return "SPELL_FAILED_NO_POWER";
            case SPELL_FAILED_ALREADY_AT_FULL_HEALTH:          return "SPELL_FAILED_ALREADY_AT_FULL_HEALTH";
            case SPELL_FAILED_BAD_TARGETS:                     return "SPELL_FAILED_BAD_TARGETS";
            case SPELL_FAILED_TARGETS_DEAD:                    return "SPELL_FAILED_TARGETS_DEAD";
            case SPELL_FAILED_CASTER_DEAD:                     return "SPELL_FAILED_CASTER_DEAD";
            case SPELL_FAILED_AFFECTING_COMBAT:                return "SPELL_FAILED_AFFECTING_COMBAT";
            case SPELL_FAILED_SPELL_IN_PROGRESS:               return "SPELL_FAILED_SPELL_IN_PROGRESS";
            case SPELL_FAILED_MOVING:                          return "SPELL_FAILED_MOVING";
            case SPELL_FAILED_TARGET_AURASTATE:                return "SPELL_FAILED_TARGET_AURASTATE";
            case SPELL_FAILED_IMMUNE:                          return "SPELL_FAILED_IMMUNE";
            case SPELL_FAILED_TARGET_AFFECTING_COMBAT:         return "SPELL_FAILED_TARGET_AFFECTING_COMBAT";
            case SPELL_FAILED_TARGET_IN_COMBAT:                return "SPELL_FAILED_TARGET_IN_COMBAT";
            case SPELL_FAILED_NOT_IN_CONTROL:                  return "SPELL_FAILED_NOT_IN_CONTROL";
            case SPELL_FAILED_CASTER_AURASTATE:                return "SPELL_FAILED_CASTER_AURASTATE";
            case SPELL_FAILED_EQUIPPED_ITEM_CLASS:             return "SPELL_FAILED_EQUIPPED_ITEM_CLASS";
            case SPELL_FAILED_EQUIPPED_ITEM_CLASS_MAINHAND:    return "SPELL_FAILED_EQUIPPED_ITEM_CLASS_MAINHAND";
            case SPELL_FAILED_NOT_BEHIND:                      return "SPELL_FAILED_NOT_BEHIND";
            case SPELL_FAILED_UNIT_NOT_INFRONT:                return "SPELL_FAILED_UNIT_NOT_INFRONT";
            case SPELL_FAILED_NOT_INFRONT:                     return "SPELL_FAILED_NOT_INFRONT";
            case SPELL_FAILED_SPELL_UNAVAILABLE:               return "SPELL_FAILED_SPELL_UNAVAILABLE";
            case SPELL_FAILED_DONT_REPORT:                     return "SPELL_FAILED_DONT_REPORT";
            case SPELL_FAILED_AURA_BOUNCED:                    return "SPELL_FAILED_AURA_BOUNCED";
            case SPELL_FAILED_INTERRUPTED:                     return "SPELL_FAILED_INTERRUPTED";
            case SPELL_FAILED_TOO_CLOSE:                       return "SPELL_FAILED_TOO_CLOSE";
            case SPELL_FAILED_NOT_STANDING:                    return "SPELL_FAILED_NOT_STANDING";
            case SPELL_FAILED_ROOTED:                          return "SPELL_FAILED_ROOTED";
            case SPELL_FAILED_STUNNED:                         return "SPELL_FAILED_STUNNED";
            case SPELL_FAILED_UNIT_NOT_BEHIND:                 return "SPELL_FAILED_UNIT_NOT_BEHIND";
            default:                                           return nullptr;
        }
    }

    // Roadmap item 323 (follow-up): the name of the core's own *hit* result, for the verification
    // line that has to tell a legitimate no-effect (a miss, a resist, an immunity) from a cast
    // that applied nothing. The value comes from the core's own computation
    // (`Spell::TargetInfo::PreprocessTarget`, `Spell.cpp`), never from a second roll.
    char const* SpellMissInfoName(SpellMissInfo miss)
    {
        switch (miss)
        {
            case SPELL_MISS_NONE:    return "SPELL_MISS_NONE";
            case SPELL_MISS_MISS:    return "SPELL_MISS_MISS (the hit roll missed the target)";
            case SPELL_MISS_RESIST:  return "SPELL_MISS_RESIST (the target resisted the mechanic)";
            case SPELL_MISS_DODGE:   return "SPELL_MISS_DODGE";
            case SPELL_MISS_PARRY:   return "SPELL_MISS_PARRY";
            case SPELL_MISS_BLOCK:   return "SPELL_MISS_BLOCK";
            case SPELL_MISS_EVADE:   return "SPELL_MISS_EVADE (the target is evading attacks)";
            case SPELL_MISS_IMMUNE:  return "SPELL_MISS_IMMUNE (the target is immune to this spell)";
            case SPELL_MISS_IMMUNE2: return "SPELL_MISS_IMMUNE2 (the target is immune to this spell)";
            case SPELL_MISS_DEFLECT: return "SPELL_MISS_DEFLECT";
            case SPELL_MISS_ABSORB:  return "SPELL_MISS_ABSORB";
            case SPELL_MISS_REFLECT: return "SPELL_MISS_REFLECT (the spell was reflected)";
        }
        return "an unmapped SpellMissInfo";
    }

    // Item 1037: whether a spell moves its caster (a charge, a jump, a leap back). Started while the
    // caster is already on a charge or jump spline, it replaces that spline's movement generator
    // (`MotionMaster::DirectAdd` removes it with movementInform=false), so the first movement's
    // arrival cast (Heroic Leap's 52174 damage) never fires.
    bool SpellMovesCaster(SpellInfo const* info)
    {
        // Charge 100 has no charge effect of its own: `spell_warr_charge` casts Charge Effect 198337
        // (`Spell::EffectCharge`) from its dummy effect, so the spell is named here.
        if (info->Id == 100)
            return true;

        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            switch (effect.Effect)
            {
                case SPELL_EFFECT_CHARGE:
                case SPELL_EFFECT_CHARGE_DEST:
                case SPELL_EFFECT_JUMP:
                case SPELL_EFFECT_JUMP_DEST:
                case SPELL_EFFECT_JUMP_CHARGE:
                case SPELL_EFFECT_LEAP_BACK:
                    return true;
                default:
                    break;
            }
        }

        return false;
    }

    // Item 1140: a cast whose effects are scripted dummies or triggers aimed at an ally (Renewing Mist 115151: two dummies on
    // TARGET_UNIT_TARGET_ALLY, its script casts 119611) has no effect of its own to read; what it does is the aura its
    // triggered spell applies to that ally, matched to this cast by the triggered spell's original cast id.
    bool SpellEffectTriggersOnAlly(SpellInfo const* info)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsEffect(SPELL_EFFECT_DUMMY) && !effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL))
                continue;
            switch (effect.TargetA.GetTarget())
            {
                case TARGET_UNIT_TARGET_ALLY:
                case TARGET_UNIT_TARGET_PARTY:
                case TARGET_UNIT_TARGET_RAID:
                case TARGET_UNIT_TARGET_ANY:
                    return true;
                default:
                    break;
            }
        }
        return false;
    }

    // Roadmap item 323, part 1: whether a spell's effect is observable by the post-cast check - a
    // health change or an aura. A summon, a teleport, a dispel or a quest cast moves neither, so
    // those are *not* verified rather than reported as "did nothing": the check must not lie.
    bool SpellEffectIsObservable(SpellInfo const* info)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsEffect())
                continue;

            if (effect.ApplyAuraName != SPELL_AURA_NONE)
                return true;

            switch (effect.Effect)
            {
                case SPELL_EFFECT_SCHOOL_DAMAGE:
                case SPELL_EFFECT_HEAL:
                case SPELL_EFFECT_HEAL_MAX_HEALTH:
                case SPELL_EFFECT_HEALTH_LEECH:
                case SPELL_EFFECT_INSTAKILL:
                case SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL:
                case SPELL_EFFECT_WEAPON_PERCENT_DAMAGE:
                case SPELL_EFFECT_WEAPON_DAMAGE:
                case SPELL_EFFECT_NORMALIZED_WEAPON_DMG:
                    return true;
                // A scripted strike (Chaos Strike's dummy) or a trigger (Demon's Bite -> its damage
                // spell) aimed at the enemy target deals its damage through the spell it starts:
                // the target's health is still the observable outcome of the cast.
                case SPELL_EFFECT_DUMMY:
                case SPELL_EFFECT_TRIGGER_SPELL:
                    if (effect.TargetA.GetTarget() == TARGET_UNIT_TARGET_ENEMY)
                        return true;
                    break;
                // Item 1037: a jump that casts a spell on arrival (Heroic Leap 6544 -> 52174, its
                // weapon damage on the enemies around the landing) is observable through that
                // spell's damage on the victim. The spell comes from the effect's TriggerSpell or
                // from the jump_charge_params row its MiscValue names.
                case SPELL_EFFECT_JUMP_CHARGE:
                    if (effect.TriggerSpell)
                        return true;
                    if (JumpChargeParams const* params = sObjectMgr->GetJumpChargeParams(effect.MiscValue))
                        if (params->TriggerSpellId)
                            return true;
                    break;
                default:
                    break;
            }
        }

        return false;
    }

    // Item 1125: Purifying Brew 119582 is two DUMMY effects (`spell_monk_purifying_brew`): it moves no
    // health and applies no aura, its outcome is the Stagger it clears - the remaining-damage total
    // (EFFECT_1) of Light/Moderate/Heavy Stagger 124275/124274/124273. The check reads that pool.
    constexpr uint32 SPELL_PURIFYING_BREW = 119582;

    int64 StaggerPool(Unit const* unit)
    {
        for (uint32 tier : { 124275u, 124274u, 124273u })
            if (AuraEffect const* total = unit->GetAuraEffect(tier, EFFECT_1))
                return int64(total->GetAmount());
        return 0;
    }

    // Roadmap item 323 (follow-up): the missile-travel half of the core's own landing time, mirrored
    // from `Spell::AddUnitTarget` (`Spell.cpp`). The core stores `TimeDelay = floor(hitDelay * 1000)`
    // on the target, and `Spell::handle_delayed` applies the effect - and with it the hit that
    // `NoteSpellMiss` records - only once that delay has run out, with
    //   hitDelay = LaunchDelay + max(max(dist, 5) / Speed, MinDuration)  for Speed > 0, and
    //   hitDelay = LaunchDelay + max(Speed, MinDuration)                 for
    //                                                                    SPELL_ATTR9_MISSILE_SPEED_IS_DELAY_IN_SEC.
    // A self-cast has `TimeDelay` 0; a bouncy-chain missile's later targets also inherit their
    // predecessors' delays (a rotation cast never queues a separate target for one, so that arm is
    // not mirrored). At the ranged band this term is not slack: Frostbolt 116 (Speed 35) flies 20 yd
    // in 571 ms and Fireball 133 (Speed 45) in 444 ms - every one past a bare 300 ms, which is why a
    // landed ranged cast read as "the core applied nothing measurable".
    uint32 MissileTravelMs(WorldObject const* caster, WorldObject const* target, SpellInfo const* spellInfo)
    {
        if (!spellInfo || caster == target)
            return 0;

        float hitDelay = spellInfo->LaunchDelay;
        if (spellInfo->HasAttribute(SPELL_ATTR9_MISSILE_SPEED_IS_DELAY_IN_SEC))
            hitDelay += std::max(spellInfo->Speed, spellInfo->MinDuration);
        else if (spellInfo->Speed > 0.0f)
        {
            float const dist = std::max(caster->GetDistance(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ()), 5.0f);
            hitDelay += std::max(dist / spellInfo->Speed, spellInfo->MinDuration);
        }

        return hitDelay > 0.0f ? uint32(std::floor(hitDelay * 1000.0f)) : 0;
    }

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

    // How close to expiry a damage-over-time aura has to be before the rotation
    // re-applies it, capped at a quarter of the aura's own duration so a short
    // DoT (or a channel) cannot be refreshed on every tick.
    constexpr int32 DOT_REFRESH_WINDOW_MS = 3000;

    // Whether the spell keeps a damage-over-time aura on its target. Modern
    // retail DoTs also carry an initial direct hit (Vampiric Touch 34914 is
    // [APPLY_AURA, APPLY_AURA, 30, SCHOOL_DAMAGE]), so this cannot be tested as
    // "the spell has no direct damage" -- that would exempt exactly the spells
    // that need the gate.
    bool IsPeriodicDamageSpell(SpellInfo const* spellInfo)
    {
        return spellInfo->HasAura(SPELL_AURA_PERIODIC_DAMAGE)
            || spellInfo->HasAura(SPELL_AURA_PERIODIC_LEECH)
            || spellInfo->HasAura(SPELL_AURA_PERIODIC_DAMAGE_PERCENT);
    }

    // A running damage-over-time aura is what the spell is for, so it is left
    // alone until it is about to fall off; re-applying it mid-duration burns the
    // cast (live: Vampiric Touch 34914 and Shadow Word: Pain 589 were re-applied
    // on every 200 ms rotation tick).
    bool ShouldRefreshDot(Unit* victim, uint32 spellId)
    {
        if (!victim)
            return true;

        Aura* aura = victim->GetAura(spellId);
        if (!aura)
            return true;

        int32 const window = std::min<int32>(DOT_REFRESH_WINDOW_MS, std::max<int32>(1000, aura->GetMaxDuration() / 4));
        return aura->GetDuration() <= window;
    }

    // The upper bound of the item-352 band for \a bot: the shipped per-bot jitter cap,
    // replaced by the item-355 rank window when the bot is inside a driven run and not
    // in a battleground. \a rank and \a scheduled receive the rank it was read from and
    // whether a rank schedule was in force, for the probe line. Rank 1 waits for the last
    // 800 ms of the cast, rank >= 2 for the last 550 ms, an off-rotation member of the run
    // for the last 450 ms; rank 0 keeps the jitter cap, and outside a run no rank is
    // consulted at all - the no-run behaviour is byte for byte the item-352 band.
    int64 InterruptWindowMs(Unit* bot, uint8& rank, bool& scheduled)
    {
        int64 maxRemainingMs = BOT_INTERRUPT_MAX_REMAINING_MS
            + int64((uint64(bot->GetGUID().GetCounter()) * 2654435761ull) % BOT_INTERRUPT_JITTER_SPAN_MS);

        rank = BOT_INTERRUPT_NO_RANK;
        scheduled = false;
        if (Player* const botPlayer = bot->ToPlayer())
        {
            if (!botPlayer->InBattleground() && sBotDungeonMgr->IsDrivingRun(botPlayer))
            {
                rank = sBotRotationMgr->GetInterruptRank(bot->GetGUID());
                scheduled = true;
                if (rank == BOT_INTERRUPT_NO_RANK)
                    maxRemainingMs = BOT_INTERRUPT_OFF_RANK_WINDOW_MS;
                else if (rank == 1)
                    maxRemainingMs = BOT_INTERRUPT_RANK1_WINDOW_MS;
                else if (rank >= 2)
                    maxRemainingMs = BOT_INTERRUPT_RANK2_WINDOW_MS;
                // rank 0: the shipped per-bot jitter cap stays.
            }
        }
        return maxRemainingMs;
    }

    // The victim's current cast an interrupt could stop, already inside the band's
    // `[BOT_INTERRUPT_MIN_REMAINING_MS, maxRemainingMs]` remaining-time test. This is the
    // same test the interrupt effect itself performs (Spell::EffectInterruptCast): a spell
    // in the CHANNELING state, or one still PREPARING with a cast time, that its own
    // attributes allow interrupting. \a remainingMs receives the cast's remaining time; the
    // returned `Spell*` is the cast instance the claim and the kick line are keyed on.
    Spell* FindInterruptibleCast(Unit* victim, Unit* bot, int64 maxRemainingMs, int64& remainingMs)
    {
        for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
        {
            Spell* spell = victim->GetCurrentSpell(CurrentSpellTypes(i));
            if (!spell)
                continue;

            if ((spell->getState() == SPELL_STATE_CHANNELING
                || (spell->getState() == SPELL_STATE_PREPARING && spell->GetCastTime() > 0.0f))
                && spell->m_spellInfo->CanBeInterrupted(bot, victim))
            {
                int64 const remaining = int64(spell->GetRemainingCastTime());
                if (remaining < BOT_INTERRUPT_MIN_REMAINING_MS || remaining > maxRemainingMs)
                    continue;
                remainingMs = remaining;
                return spell;
            }
        }
        return nullptr;
    }

    // Whether the victim is in the middle of a cast an interrupt could stop. Roadmap item
    // 352 bands it in time on top of that test: a cast with less than
    // `BOT_INTERRUPT_MIN_REMAINING_MS` left is let finish (the kick would land after it) and
    // one with more than the per-bot cap left is left alone (a human reads the cast bar
    // first), so a group's kicks stagger across the cast. Roadmap item 355 layers the rank
    // schedule on top (see `InterruptWindowMs`) and then the **kick claim**: a cast another
    // bot has already committed its kick to is not this bot's to interrupt, so the whole
    // group never wastes a second kick on one cast.
    // Item 1033 phase B: whether \a bot's \a kick spell reaches \a caster from where the bot stands (a melee
    // kick is the melee range, a ranged one its spell range) with line of sight.
    bool KickInRange(Unit* bot, SpellInfo const* kick, Unit* caster)
    {
        float const range = kick ? kick->GetMaxRange(false, bot) : 0.0f;
        if (range <= 8.0f)
        {
            if (!bot->IsWithinMeleeRange(caster))
                return false;
        }
        else if (bot->GetDistance(caster) > range)
            return false;
        return bot->IsWithinLOSInMap(caster);
    }

    bool IsCastingInterruptible(Unit* victim, Unit* bot)
    {
        uint8 rank = BOT_INTERRUPT_NO_RANK;
        bool scheduled = false;
        int64 const maxRemainingMs = InterruptWindowMs(bot, rank, scheduled);

        int64 remainingMs = 0;
        Spell* const cast = FindInterruptibleCast(victim, bot, maxRemainingMs, remainingMs);
        if (!cast)
            return false;

        // Roadmap item 355 (the kick claim): a claimed cast belongs to the bot that already
        // committed a kick to it. The check releases a stale claim (a new cast on the victim,
        // a gone holder, a cast that outlived its remaining time) before answering, so a
        // backup can still take over when the holder never lands its kick.
        // Item 1033 phase B: a cast bar in the party's timeline is the assigned kicker's alone.
        int const verdict = sBotRotationMgr->KickAssignVerdict(victim, cast, bot);
        if (verdict == 2)
            return false;
        if (verdict == 0 && sConfigMgr->GetBoolDefault("Bot.Rotation.InterruptClaim", true)
            && sBotRotationMgr->InterruptCastIsClaimed(victim, cast, bot))
            return false;

        // Roadmap item 355: the item-352 probe, extended with the rank the bot was assigned
        // and the window that rank allowed. It is the acceptance measurement: every kick's
        // remaining time has to sit inside its rank's window, and the windows differ by rank.
        if (scheduled && sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false))
            BotEvent("Combat", "rotation", "interrupt").Bot(bot->ToPlayer()).Str("what", "band_probe").UInt("victim_entry", victim->GetEntry())
                .UInt("remaining_ms", remainingMs).UInt("rank", uint32(rank)).UInt("window_ms", maxRemainingMs).Emit();
        return true;
    }

    // Item 492: heals that work through a spell script, an areatrigger or a
    // cast-spawned spell the effect set cannot see. Cast spell -> the spell that heals.
    //   361469 Living Flame -> 361509   spell_evoker.cpp:505-520 (spell_evo_living_flame::HandleHitTarget)
    //   355913 Emerald Blossom -> 355916   spell_evoker.cpp:287-296 (at_evo_emerald_blossom::OnRemove)
    //   360995 Verdant Embrace -> 361195   spell_evoker.cpp:714-737 (spell_evo_verdant_embrace, SPELL_EVOKER_VERDANT_EMBRACE_HEAL)
    struct ScriptHealRow { uint32 Spell; uint32 HealSpell; };
    constexpr ScriptHealRow ScriptDrivenHeals[] =
    {
        { 361469, 361509 },
        { 355913, 355916 },
        { 360995, 361195 },
    };

    bool IsDirectHealingSpell(SpellInfo const* spellInfo)
    {
        return spellInfo->HasEffect(SPELL_EFFECT_HEAL)
            || spellInfo->HasEffect(SPELL_EFFECT_HEAL_PCT)
            || spellInfo->HasEffect(SPELL_EFFECT_HEAL_MAX_HEALTH)
            || spellInfo->HasEffect(SPELL_EFFECT_HEAL_MECHANICAL)
            || spellInfo->HasAura(SPELL_AURA_PERIODIC_HEAL);
    }

    // Whether a spell puts health back: the direct-heal effect set
    // `BotRotationMgr::IsHealInFlightOn` tests, plus the heal-over-time aura a
    // HoT rule casts. Roadmap item 228's load-time guard reads it. Item 492 widens
    // it by one level: a TRIGGER_SPELL / TRIGGER_MISSILE effect whose triggered
    // spell heals, and the script-driven table above.
    // Load-time guard ONLY: runtime gates (heal swap, heal_not_needed, party-heal loop) must use IsDirectHealingSpell, because dual-purpose spells like Living Flame (361469) would otherwise read as heals.
    bool IsHealSpell(SpellInfo const* spellInfo)
    {
        if (IsDirectHealingSpell(spellInfo))
            return true;

        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if (effect.Effect != SPELL_EFFECT_TRIGGER_SPELL && effect.Effect != SPELL_EFFECT_TRIGGER_MISSILE)
                continue;
            if (!effect.TriggerSpell)
                continue;
            SpellInfo const* triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE);
            if (triggered && IsDirectHealingSpell(triggered))
                return true;
        }

        for (ScriptHealRow const& row : ScriptDrivenHeals)
        {
            if (row.Spell != spellInfo->Id)
                continue;
            SpellInfo const* healInfo = sSpellMgr->GetSpellInfo(row.HealSpell, DIFFICULTY_NONE);
            if (healInfo && IsDirectHealingSpell(healInfo))
                return true;
        }

        return false;
    }

    // Defined after the gate enum (item 492: it reads `lowest_friend`).
    bool RotationHasHeal(BotRotationDsl::Program const& program);

    // Roadmap item 232: the bot's own in-flight *cast-time* heal - the spell it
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

    // The weapon-imbue and rogue-poison facts the DSL gates `weapon_imbued` /
    // `poison_class_up` ask for (the emitter writes them out for every rotation step
    // whose positive spell needed a gate): an enchant lives on the weapon and a
    // poison's aura carries only its own spell id, so both need the scans here.
    char const* WeaponSlotName(WeaponAttackType attackType)
    {
        switch (attackType)
        {
            case OFF_ATTACK:    return "off-hand";
            case RANGED_ATTACK: return "ranged";
            default:            return "main-hand";
        }
    }

    // Every spell in this build's compiled rotation carries at most one such
    // effect; the fixed buffer keeps the per-tick path allocation-free.
    constexpr size_t MAX_SPELL_WEAPON_ENCHANTS = 4;

    // The client's own poison classes, from SpellLabel.db2: the labels a rogue
    // poison's SpellLabel row carries (869 the lethal poisons - Deadly, Wound,
    // Instant, Amplifying, Slaughter - and 870 the non-lethal ones - Crippling,
    // Numbing, Atrophic). This is the client data's own split, the one
    // `spell_rogue.cpp`'s IsLethalPoison hand-copies, and it is what makes a
    // rogue poison recognisable without keeping an id list here.
    constexpr uint32 SPELL_LABEL_LETHAL_POISON     = 869;
    constexpr uint32 SPELL_LABEL_NON_LETHAL_POISON = 870;

    bool IsRoguePoisonLabel(uint32 labelId)
    {
        return labelId == SPELL_LABEL_LETHAL_POISON || labelId == SPELL_LABEL_NON_LETHAL_POISON;
    }

    // Poisons are self-auras in this client, not temporary weapon enchants. The
    // client distinguishes lethal and non-lethal poisons by SpellLabel; preserve
    // one of each without replacing the active aura with another of its class.
    uint32 GetRoguePoisonLabel(SpellInfo const* spellInfo)
    {
        for (uint32 labelId : spellInfo->Labels)
            if (IsRoguePoisonLabel(labelId))
                return labelId;

        return 0;
    }

    uint32 GetCarriedRoguePoison(Unit* unit, uint32 labelId)
    {
        for (auto const& entry : unit->GetAppliedAuras())
        {
            SpellInfo const* auraInfo = sSpellMgr->GetSpellInfo(entry.first, DIFFICULTY_NONE);
            if (auraInfo && GetRoguePoisonLabel(auraInfo) == labelId)
                return entry.first;
        }

        return 0;
    }

    struct WeaponEnchants
    {
        uint32 Count = 0;
        uint32 Ids[MAX_SPELL_WEAPON_ENCHANTS] = { };

        bool Empty() const { return Count == 0; }
    };

    // The temporary weapon-enchant ids a positive spell would apply: **its own**
    // SPELL_EFFECT_ENCHANT_ITEM_TEMPORARY effects, and nothing else. This is the
    // observable that makes an imbue visible to a server-side rotation, and it is
    // why a rotation names the spell that *carries* the enchant effect.
    //
    // Roadmap item 269 measured the two scripted shaman imbues and deleted the
    // bridge that used to stand here: **33757 Windfury Weapon and 318038
    // Flametongue Weapon each carry one SPELL_EFFECT_DUMMY and nothing else** (no
    // EffectTriggerSpell), and the enchant is applied by a core `SpellScript` -
    // `spell_sha_windfury_weapon` / `spell_sha_flametongue_weapon` in
    // spell_shaman.cpp - casting **334302 / 334294**, which each carry
    // SPELL_EFFECT_ENCHANT_ITEM_TEMPORARY (EffectMiscValue1 5401 / 5400 in this
    // client build). There is **no DB2 relation from the cast spell to the enchant
    // spell**: the script is registered by name, the imbue's SpellEffect row is
    // that single DUMMY, and the enchant entry links back only to the aura it
    // grants (319773/319778), which carries no id of the cast spell. Nothing was
    // therefore discoverable, and the 2-row id map that stood here was the last
    // hard-coded bridge in the engine: a rotation asks `weapon_imbued(334302)` /
    // `weapon_imbued(334294)` - the enchant spell - and this reader answers.
    WeaponEnchants GetSpellWeaponEnchants(SpellInfo const* spellInfo)
    {
        WeaponEnchants enchants;

        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if (effect.Effect != SPELL_EFFECT_ENCHANT_ITEM_TEMPORARY || effect.MiscValue <= 0)
                continue;

            if (enchants.Count < MAX_SPELL_WEAPON_ENCHANTS)
                enchants.Ids[enchants.Count++] = uint32(effect.MiscValue);
        }

        return enchants;
    }

    // Whether one of the bot's equipped weapons already carries one of the
    // enchant ids the spell would apply - the same check a human makes to know
    // that a rogue poison or a shaman imbue is up. Every weapon slot is tested
    // because the slot an imbue picks is a script detail too (Flametongue
    // enchants the off-hand for an Enhancement shaman and the main-hand
    // otherwise), and a weapon enchant persists on the item (3600 s in this
    // build), not on the bot.
    bool WeaponCarriesEnchant(Player* bot, WeaponEnchants const& enchants, uint32& foundId, char const*& foundSlot)
    {
        if (enchants.Empty())
            return false;

        WeaponAttackType const weapons[] = { BASE_ATTACK, OFF_ATTACK, RANGED_ATTACK };
        for (WeaponAttackType attackType : weapons)
        {
            Item* weapon = bot->GetWeaponForAttack(attackType, false);
            if (!weapon)
                continue;

            uint32 const held = weapon->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT);
            if (!held)
                continue;

            for (uint32 i = 0; i < enchants.Count; ++i)
            {
                if (held != enchants.Ids[i])
                    continue;

                foundId = held;
                foundSlot = WeaponSlotName(attackType);
                return true;
            }
        }

        return false;
    }

    std::string ToLower(std::string text)
    {
        std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return char(std::tolower(c)); });
        return text;
    }

    void TrimLowerInPlace(std::string& text)
    {
        std::string::size_type begin = text.find_first_not_of(" \t\r\n");
        if (begin == std::string::npos)
        {
            text.clear();
            return;
        }

        std::string::size_type end = text.find_last_not_of(" \t\r\n");
        text = ToLower(text.substr(begin, end - begin + 1));
    }

    // Roadmap item 344: the pointer-selection scans whose bodies live further down (they need the
    // grid searcher's `EnemyCountCheck`), reached from the DSL evaluator's gate bodies above them.
    Unit* FindCastingEnemyHealer(Player* bot, float range);
    Unit* FindEnemyWithoutAura(Player* bot, uint32 aura, float range);
    Player* FindDeadMember(Player* bot, uint32 mapId, bool priority);

}

// ---------------------------------------------------------------------------------------------
// Roadmap item 267: the rotation DSL - the parser, the gate table and the evaluator.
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
    // The comparison operators, in the grammar's precedence shape (`dslcheck.py`: `cmp := add
    // ( ('<='|'>='|'<'|'>'|'=='|'!=') add )?`).
    enum : uint32 { OpLt = 0, OpLe, OpGt, OpGe, OpEq, OpNe };

    // One id per gate name. The names are `aplmap.py`'s `GATES` plus the gates the mapper derives
    // from the family's pointer fields (`victim_hp`, `lowest_hp_on_map_hp`, ...) and the element
    // fields of a quantifier (`hp`, `max_hp`, ...).
    enum GateId : uint32
    {
        G_InCombat = 0, G_IsAlive, G_SelfHpPct, G_IsMoving, G_HazardEscaping, G_HasPet, G_SelfDispellable, G_MapId,
        G_AoePreference, G_CanCastWhileMoving, G_LastCastSpellId, G_SelfGuid,
        G_SelfPosX, G_SelfPosY, G_SelfPosZ,
        G_Power, G_PowerPct, G_MaxPower, G_Knows, G_Ready, G_Affordable, G_HasAura, G_AuraStacks, G_EffectValue, G_FindAura,
        G_HasMechanic, G_BuffsOnSelf,
        G_EnemiesWithin, G_Attackers, G_FightableAttackers, G_AliveNearbyEnemies, G_AliveAttackers,
        G_AttackerMaxHp, G_EnemyWithoutMyAura,
        G_Victim, G_VictimInfo, G_VictimHp, G_VictimMaxHp, G_TargetDispellable,
        G_InterruptibleCaster, G_KickTarget, G_UntauntedEnemy, G_TargetLoose, G_LooseEnemies,
        G_GroupTank, G_GroupMembers, G_GroupLowestHpPct, G_LowestHpOnMap, G_LowestHpOnMapOnline,
        G_LowestHpOnMapHp, G_LowestHpOnMapMaxHp, G_LowestHpOnMapHpPct, G_LowestHpOnMapGuid,
        G_DeadMember, G_DeadMemberPriority, G_DispelCandidate, G_LowestManaCaster,
        G_InBattleground, G_InArena, G_UnderPlayerAttack,
        // The gates `native`'s rotations carry (roadmap item 266's emitter): the engine's old
        // *derived* defaults written out explicitly, the level gate, and the target-side readings.
        G_SelfLevel, G_SelfPower, G_OwnAuraUp, G_SelfAuraRemaining, G_WeaponImbued, G_PoisonClassUp,
        G_HealNotNeeded,
        G_DotStillRunning, G_TargetAura, G_TargetAuraRemaining, G_TargetAuraStacks, G_TargetHpPct,
        G_TargetProjectedHpPct, G_TargetIncomingPct,
        G_TargetDistance, G_TargetEnemiesWithin,
        // Item 266: Voidspark's demanded value gates and the value-helper pointer selectors.
        G_CdRemaining, G_FindPetAura, G_GroupHasMechanic, G_GroupTankGuid, G_GroupTankHp,
        G_GroupTankMaxHp, G_InterruptibleCasterGuid, G_IsInInstance,
        G_LowestHpOnMapRole, G_LowestManaCasterHp, G_MeleeAttackersWithin, G_Movement,
        G_MovementIsMounted, G_Resting, G_ReadyForCombat, G_FirstGather, G_MovementIsFlying, G_PetCanBloodlust, G_PetGuid, G_PetHpPct,
        G_PetHasSpell, G_PetIsSummonOf, G_PetAuraRemaining, G_Charges,
        G_VictimInfoX, G_VictimInfoY, G_VictimInfoZ, G_KickTargetGuid, G_HamstringTargetHp,
        G_LowestManaCasterGuid, G_LowestManaCasterMana, G_LowestManaCasterMaxMana,
        G_LowestFriendGuid, G_LowestFriendValid, G_LowestFriendHpPct,
        G_CcTarget, G_DispelTarget, G_DispelCurse, G_DispelCursePoison, G_DispelDiseasePoison,
        G_DispelMagicCurse, G_DispelMagicDiseasePoison, G_DispelMagicPoison,
        G_DispelDiseasePoisonMagic,
        G_HammerOfJusticeTarget, G_HamstringTarget, G_LowestFriend, G_PrescienceTarget,
        G_Caught, G_Reach, G_Leaving, G_ApproachHold,
        // item 666: the consumables gates
        G_SelfManaPct, G_Eating, G_Drinking,
        // item 668: carried count of a use_item category (the conjure rules' stock gate)
        G_Carries,
        // element fields: only meaningful inside `any(<set>, ...)` / `count(<set>, ...)`
        G_ElemHp, G_ElemMaxHp, G_ElemHpPct, G_ElemGuid, G_ElemAlive, G_ElemSpellId, G_ElemStacks,
        G_ElemRemainingMs,
        // item 266 element fields (the `party_members` and `own_auras` elements)
        G_ElemMana, G_ElemMaxMana, G_ElemManaPct, G_ElemIsSelf, G_ElemIsHarmful, G_ElemDispelType,
        G_ElemDispellable,
        // `role` and `is_casting` are element fields too (`party_members` carries both): the name
        // maps to the element kind and `GateValue` answers the bot's own value with no element,
        // exactly like `max_hp`/`G_ElemMaxHp`. Without this a `role`/`is_casting` inside
        // `any(party_members, ...)` silently read the bot's own fact (the name collision).
        G_ElemRole, G_ElemIsCasting,
        G_ElemDurationMs,
        // item 810: the target blocks' element facts (the target source answers them)
        G_ElemDistance, G_ElemPack, G_ElemIsObjective, G_ElemAttackingMe, G_ElemLevelDiff,
        // item 995: the element's predicted incoming damage within N ms (`incoming_pct(ms)`)
        G_ElemIncomingPct,
        // item 1033 phase C: the survival projection's consumers
        G_SelfDeadly, G_TargetDeadly, G_TargetDeadlyByAbility, G_TargetExternalClaimed, G_GroupCooldownClaimed, G_DeadlyCount,
        G_GroupCooldownMembers, G_ElemDeadly, G_ElemDeadlyByAbility, G_ElemExternalClaimed
    };

    // `Arity` is the minimum number of arguments the gate's *body* reads (`0` = none, which is the
    // column's default, so only the rows whose body reads arguments carry the fourth initializer).
    // It is what stops a short call from being a rule that reads silently false: every body below
    // answers `node.Args.empty() ? 0`, so `has_aura()` - the same shape as the typo'd gate the
    // parser already refuses - would load as a condition that can never be true. The parser
    // refuses a call with fewer arguments than this column declares, and the rotation is refused
    // all-or-nothing exactly like an unknown gate.
    struct GateInfo { char const* Name; GateId Id; bool ElementField; uint8 Arity = 0; };

    // The gate vocabulary. `aplmap.py`'s `GATES` table declares 51 of these names; the rest are
    // the field-derived names the mapper emits (`victim_hp`/`victim_max_hp` off `victim_info`,
    // `lowest_hp_on_map_hp`/`_max_hp`/`_hp_pct`/`_guid`/`_online` off its own call, `kick_target`,
    // `dead_member_priority`, `dispel_candidate`) and the quantifier element fields.
    constexpr GateInfo GATES[] =
    {
        { "in_combat",               G_InCombat,             false },
        { "is_alive",                G_IsAlive,              false },
        { "self_hp_pct",             G_SelfHpPct,            false },
        { "self_mana_pct",           G_SelfManaPct,          false },
        { "eating",                  G_Eating,               false },
        { "drinking",                G_Drinking,             false },
        { "is_moving",               G_IsMoving,             false },
        { "hazard_escaping",         G_HazardEscaping,       false },
        { "has_pet",                 G_HasPet,               false },
        { "self_dispellable",        G_SelfDispellable,      false, 1 },
        { "map_id",                  G_MapId,                false },
        { "aoe_preference",          G_AoePreference,        false },
        { "role",                    G_ElemRole,             true  },
        { "can_cast_while_moving",   G_CanCastWhileMoving,   false },
        { "last_cast_spell_id",      G_LastCastSpellId,      false },
        { "self_guid",               G_SelfGuid,             false },
        { "self_pos_x",              G_SelfPosX,             false },
        { "self_pos_y",              G_SelfPosY,             false },
        { "self_pos_z",              G_SelfPosZ,             false },
        { "power",                   G_Power,                false },
        { "power_pct",               G_PowerPct,             false },
        { "max_power",               G_MaxPower,             false },
        { "knows",                   G_Knows,                false, 1 },
        { "ready",                   G_Ready,                false, 1 },
        { "affordable",              G_Affordable,           false, 1 },
        { "has_aura",                G_HasAura,              false, 1 },
        { "aura_stacks",             G_AuraStacks,           false, 1 },
        { "effect_value",            G_EffectValue,          false, 2 },
        { "find_aura",               G_FindAura,             false, 1 },
        { "has_mechanic",            G_HasMechanic,          false, 1 },
        { "buffs_on_self",           G_BuffsOnSelf,          false },
        { "enemies_within",          G_EnemiesWithin,        false },
        { "attackers",               G_Attackers,            false },
        { "fightable_attackers",     G_FightableAttackers,   false },
        { "alive_nearby_enemies",    G_AliveNearbyEnemies,   false },
        { "alive_attackers",         G_AliveAttackers,       false },
        { "attacker_max_hp",         G_AttackerMaxHp,        false },
        { "enemy_without_my_aura",   G_EnemyWithoutMyAura,   false, 1 },
        { "victim",                  G_Victim,               false },
        { "victim_info",             G_VictimInfo,           false },
        { "victim_hp",               G_VictimHp,             false },
        { "victim_max_hp",           G_VictimMaxHp,          false },
        { "target_dispellable",      G_TargetDispellable,    false, 1 },
        { "interruptible_caster",    G_InterruptibleCaster,  false },
        { "kick_target",             G_KickTarget,           false, 1 },
        { "untaunted_enemy",         G_UntauntedEnemy,       false },
        // Item 998: the tank's threat view - the victim is hitting another party member (and carries no taunt
        // of the bot's); how many enemies within the radius are hitting another party member.
        { "target_loose",            G_TargetLoose,          false },
        { "loose_enemies",           G_LooseEnemies,         false, 1 },
        { "group_tank",              G_GroupTank,            false },
        { "group_members",           G_GroupMembers,         false },
        { "group_lowest_hp_pct",     G_GroupLowestHpPct,     false },
        { "lowest_hp_on_map",        G_LowestHpOnMap,        false },
        { "lowest_hp_on_map_online", G_LowestHpOnMapOnline,  false },
        { "lowest_hp_on_map_hp",     G_LowestHpOnMapHp,      false },
        { "lowest_hp_on_map_max_hp", G_LowestHpOnMapMaxHp,   false },
        { "lowest_hp_on_map_hp_pct", G_LowestHpOnMapHpPct,   false },
        { "lowest_hp_on_map_guid",   G_LowestHpOnMapGuid,    false },
        { "dead_member",             G_DeadMember,           false },
        { "dead_member_priority",    G_DeadMemberPriority,   false },
        { "dispel_candidate",        G_DispelCandidate,      false, 1 },
        { "dispel_disease_poison_magic", G_DispelDiseasePoisonMagic, false },
        { "lowest_mana_caster",      G_LowestManaCaster,     false },
        { "in_battleground",         G_InBattleground,       false },
        { "in_arena",                G_InArena,              false },
        { "under_player_attack",     G_UnderPlayerAttack,    false },
        { "self_level",              G_SelfLevel,            false },
        { "self_power",              G_SelfPower,            false },
        { "own_aura_up",             G_OwnAuraUp,            false, 1 },
        { "self_aura_remaining",     G_SelfAuraRemaining,    false, 1 },  // emitter column `self_aura_remaining_max_ms`
        { "weapon_imbued",           G_WeaponImbued,         false, 1 },
        { "poison_class_up",         G_PoisonClassUp,        false, 1 },
        { "heal_not_needed",         G_HealNotNeeded,        false, 1 },
        { "dot_still_running",       G_DotStillRunning,      false, 1 },
        { "target_aura",             G_TargetAura,           false, 1 },
        { "target_aura_remaining",   G_TargetAuraRemaining,  false, 1 },
        { "target_aura_stacks",      G_TargetAuraStacks,     false, 1 },  // emitter column `target_aura_stacks`
        { "target_hp_pct",           G_TargetHpPct,          false },
        // Item 766: the step target's health `Bot.Heal.PredictMs` ahead (`ProjectedHealthPct`).
        { "target_projected_hp_pct", G_TargetProjectedHpPct, false },
        // Item 995: the enemy damage landing on the step target within N ms (cast bars and SmartAI
        // predicted casts), % of its max health; `lead_absorb|lead_external|lead_heal` read the
        // `Bot.Heal.LeadMs.*` key of that heal action type.
        { "target_incoming_pct",     G_TargetIncomingPct,    false, 1 },
        { "target_distance",         G_TargetDistance,       false },  // emitter column `min_range`
        { "target_enemies_within",   G_TargetEnemiesWithin,  false },
        // --- item 266: Voidspark's demanded gate surface (mapper emits; engine answers) ---------
        { "cd_remaining",            G_CdRemaining,          false, 1 },
        { "find_pet_aura",           G_FindPetAura,          false, 1 },
        { "group_has_mechanic",      G_GroupHasMechanic,     false, 1 },
        { "group_tank_guid",         G_GroupTankGuid,        false },
        { "group_tank_hp",           G_GroupTankHp,          false },
        { "group_tank_max_hp",       G_GroupTankMaxHp,       false },
        { "interruptible_caster_guid", G_InterruptibleCasterGuid, false },
        { "is_casting",              G_ElemIsCasting,        true  },
        { "is_in_instance",          G_IsInInstance,         false },
        { "lowest_hp_on_map_role",   G_LowestHpOnMapRole,    false },
        { "lowest_mana_caster_hp",   G_LowestManaCasterHp,   false },
        { "melee_attackers_within",  G_MeleeAttackersWithin, false, 1 },
        { "movement",                G_Movement,             false },
        { "movement_is_mounted",     G_MovementIsMounted,    false },
        { "resting",                 G_Resting,              false },
        // Item 669: the bot's own row's `ready` condition holds (`BotRotationMgr::IsReadyForCombat`).
        { "ready_for_combat",        G_ReadyForCombat,       false },
        { "first_gather",            G_FirstGather,          false },
        { "carries",                 G_Carries,              false, 1 },
        { "movement_is_flying",      G_MovementIsFlying,     false },
        { "pet_can_bloodlust",       G_PetCanBloodlust,      false },
        { "pet_guid",                G_PetGuid,              false },
        { "pet_hp_pct",              G_PetHpPct,             false },
        { "pet_has_spell",           G_PetHasSpell,          false, 1 },
        { "pet_is_summon_of",        G_PetIsSummonOf,        false, 1 },
        { "pet_aura_remaining",      G_PetAuraRemaining,     false, 1 },
        { "charges",                 G_Charges,              false, 1 },
        { "victim_info_x",           G_VictimInfoX,          false },
        { "victim_info_y",           G_VictimInfoY,          false },
        { "victim_info_z",           G_VictimInfoZ,          false },
        { "kick_target_guid",        G_KickTargetGuid,       false },
        { "hamstring_target_hp",     G_HamstringTargetHp,    false },
        { "lowest_mana_caster_guid", G_LowestManaCasterGuid, false },
        { "lowest_mana_caster_mana", G_LowestManaCasterMana, false },
        { "lowest_mana_caster_max_mana", G_LowestManaCasterMaxMana, false },
        { "lowest_friend_guid",      G_LowestFriendGuid,     false },
        { "lowest_friend_valid",     G_LowestFriendValid,    false },
        { "lowest_friend_hp_pct",    G_LowestFriendHpPct,    false },
        // the value-helper pointer selectors (mapper spec §1.2); as expressions they are their own
        // truthiness, as targets they go through the generic `at <pointer-gate>` path.
        { "cc_target",               G_CcTarget,             false },
        { "dispel_target",           G_DispelTarget,         false },
        { "dispel_curse",            G_DispelCurse,          false },
        { "dispel_curse_poison",     G_DispelCursePoison,    false },
        { "dispel_disease_poison",   G_DispelDiseasePoison,  false },
        { "dispel_magic_curse",      G_DispelMagicCurse,     false },
        { "dispel_magic_disease_poison", G_DispelMagicDiseasePoison, false },
        { "dispel_magic_poison",     G_DispelMagicPoison,    false },
        { "hammer_of_justice_target", G_HammerOfJusticeTarget, false },
        { "hamstring_target",        G_HamstringTarget,      false },
        { "lowest_friend",           G_LowestFriend,         false },
        { "prescience_target",       G_PrescienceTarget,     false },
        // --- item 266 element fields ---------------------------------------------------------
        { "mana",                    G_ElemMana,             true  },
        { "max_mana",                G_ElemMaxMana,          true  },
        { "mana_pct",                G_ElemManaPct,          true  },
        { "is_self",                 G_ElemIsSelf,           true  },
        { "is_harmful",              G_ElemIsHarmful,        true  },
        { "dispel_type",             G_ElemDispelType,       true  },
        { "dispellable",             G_ElemDispellable,      true, 1 },
        { "hp",                      G_ElemHp,               true  },
        { "max_hp",                  G_ElemMaxHp,            true  },
        { "hp_pct",                  G_ElemHpPct,            true  },
        { "guid",                    G_ElemGuid,             true  },
        { "alive",                   G_ElemAlive,            true  },
        { "spell_id",                G_ElemSpellId,          true  },
        { "stacks",                  G_ElemStacks,           true  },
        { "remaining_ms",            G_ElemRemainingMs,      true  },
        { "duration_ms",             G_ElemDurationMs,       true  },
        // Item 810: the target blocks' facts - `caught` is the bot's, the rest an element's.
        { "caught",                  G_Caught,               false },
        { "reach",                   G_Reach,                false },
        // Item 813: grab_and_go's leaving phase holds (`BotTargetMgr::UpdateGrab`); both evaluators answer it.
        { "leaving",                 G_Leaving,              false },
        // Item 1178: the approach lane planner holds the bot outside an avoid creature's reach (target blocks only).
        { "approach_hold",           G_ApproachHold,         false },
        { "distance",                G_ElemDistance,         true  },
        { "pack",                    G_ElemPack,             true  },
        { "is_objective",            G_ElemIsObjective,      true  },
        { "attacking_me",            G_ElemAttackingMe,      true  },
        { "level_diff",              G_ElemLevelDiff,        true  },
        // Item 995: a `party_members` element's predicted incoming damage within N ms, % of its max
        // health (the `target_incoming_pct` value of that member); `lead_*` symbols as there.
        { "incoming_pct",            G_ElemIncomingPct,      true, 1 },
        // Item 1033 phase C: the survival projection's consumers. `self_deadly`: the bot's own projection is deadly (after
        // the claimed externals); `deadly` / `target_deadly`: a party member's; `deadly_by_ability`: the driver is a boss
        // ability or a hit that alone takes the member below the floor, never melee attrition; `external_claimed`: a party
        // external or defensive already claims the member's predicted hit; `group_cooldown_claimed`: a group cooldown stands
        // for this window (or a party healer still has the first call); `deadly_count`: the members projected deadly;
        // `group_cooldown_members`: `Bot.Timeline.GroupCooldownMembers`. Each reads false/0 with its key at 0.
        { "self_deadly",             G_SelfDeadly,           false },
        { "target_deadly",           G_TargetDeadly,         false },
        { "target_deadly_by_ability", G_TargetDeadlyByAbility, false },
        { "target_external_claimed", G_TargetExternalClaimed, false },
        { "group_cooldown_claimed",  G_GroupCooldownClaimed, false },
        { "deadly_count",            G_DeadlyCount,          false },
        { "group_cooldown_members",  G_GroupCooldownMembers, false },
        { "deadly",                  G_ElemDeadly,           true  },
        { "deadly_by_ability",       G_ElemDeadlyByAbility,  true  },
        { "external_claimed",        G_ElemExternalClaimed,  true  }
    };

    // The enum constants a bare name may be: the family's globals plus the inner-enum values its
    // own vocabulary compares against. `unknown` is the family's "no such thing" rank (the second
    // argument of `lowest_hp_on_map(map_id, unknown, ...)`); `tank`/`healer`/`damage` are the
    // three values `role` answers with (their numbers are the family's own role order, spelled
    // here once: 1 tank, 2 healer, 3 damage).
    struct SymbolInfo { char const* Name; int64 Value; };
    constexpr SymbolInfo SYMBOLS[] =
    {
        { "true", 1 }, { "false", 0 }, { "unknown", 0 }, { "none", 0 }, { "self", 0 },
        { "tank", 1 }, { "healer", 2 }, { "damage", 3 }, { "dps", 3 },
        { "POWER_MANA", 0 }, { "POWER_RAGE", 1 }, { "POWER_FOCUS", 2 }, { "POWER_ENERGY", 3 },
        { "POWER_COMBO_POINTS", 4 }, { "POWER_RUNES", 5 }, { "POWER_RUNIC_POWER", 6 },
        { "POWER_SOUL_SHARDS", 7 }, { "POWER_LUNAR_POWER", 8 }, { "POWER_HOLY_POWER", 9 },
        { "POWER_ALTERNATE", 10 }, { "POWER_MAELSTROM", 11 }, { "POWER_CHI", 12 },
        { "POWER_INSANITY", 13 }, { "POWER_ARCANE_CHARGES", 16 }, { "POWER_FURY", 17 },
        { "POWER_PAIN", 18 }, { "POWER_ESSENCE", 19 },
        // Item 995: `target_incoming_pct(<lead>)` - the lead time of a heal action type, read from
        // `Bot.Heal.LeadMs.Absorb|External|Heal` when the gate is evaluated.
        { "lead_absorb", -1 }, { "lead_external", -2 }, { "lead_heal", -3 }
    };

    // The **derived-spell** vocabulary: a name in spell-id / expression position whose value is not
    // a constant but a fact about the bot that parses the rotation (`BotRotationMgr::
    // ResolveDerivedSpellId`). The reference grammar (`tools/voidspark-compiler/dslcheck.py`) reads
    // this table through `--check-engine` and declares the same names, so a derived token cannot
    // exist on one side only. `taunt` is deliberately NOT in `SYMBOLS[]` above: that table is
    // compile-time constants - the same value in every bot's evaluation - while a derived value is
    // resolved per bot, per evaluation.
    struct DerivedSpellInfo { char const* Name; BotRotationDsl::DerivedSpell Id; };
    constexpr DerivedSpellInfo DERIVED_SPELLS[] =
    {
        // The bot's class taunt: discovered from the class-ability data (`SkillLineAbility` +
        // `SPELL_EFFECT_ATTACK_ME`), never written down per class - see `ResolveDerivedSpellId`.
        { "taunt", BotRotationDsl::DerivedSpell::Taunt },
        // Item 266 value-helper picks (mapper spec §1.3): each resolves per bot to the first of an
        // ordered variant pair the bot knows (see `ResolveDerivedSpellId`'s variant table).
        { "demon_spikes",    BotRotationDsl::DerivedSpell::DemonSpikes },
        { "fiery_brand",     BotRotationDsl::DerivedSpell::FieryBrand },
        { "fel_devastation", BotRotationDsl::DerivedSpell::FelDevastation },
        { "sigil_of_flame",  BotRotationDsl::DerivedSpell::SigilOfFlame },
        { "throw_glaive",    BotRotationDsl::DerivedSpell::ThrowGlaive },
        { "corruption",      BotRotationDsl::DerivedSpell::Corruption },
        { "soulstone",       BotRotationDsl::DerivedSpell::Soulstone },
        { "immolate",        BotRotationDsl::DerivedSpell::Immolate },
        { "shadowstep",      BotRotationDsl::DerivedSpell::Shadowstep },
        { "roll_the_bones",  BotRotationDsl::DerivedSpell::RollTheBones },
        { "shuriken_storm",  BotRotationDsl::DerivedSpell::ShurikenStorm },
        { "bloodlust",       BotRotationDsl::DerivedSpell::Bloodlust },
        { "blade_dance",     BotRotationDsl::DerivedSpell::BladeDance }
    };

    // The aggregate sets (`any(<set>, <expr>)`): the family's loop shapes.
    struct SetInfo { char const* Name; Set Id; };
    constexpr SetInfo SETS[] =
    {
        { "attackers",              Set::Attackers },
        { "alive_attackers",        Set::AliveAttackers },
        { "fightable_attackers",    Set::FightableAttackers },
        { "alive_nearby_enemies",   Set::AliveNearbyEnemies },
        { "nearby_enemies",         Set::AliveNearbyEnemies },
        { "own_auras",              Set::OwnAuras },
        { "target_auras",           Set::TargetAuras },
        { "party_members",          Set::PartyMembers },
        // Item 810: the target blocks' candidate sets.
        { "in_the_way",             Set::InTheWay },
        { "objectives",             Set::Objectives },
        { "party_fights",           Set::PartyFights },
        // Item 811: the ranged stand-and-pull set.
        { "in_range",               Set::InRange }
    };

    // The grammar's action targets (`dslcheck.py`'s `TARGETS`).
    struct TargetInfo { char const* Name; TargetKind Kind; };
    constexpr TargetInfo TARGET_TABLE[] =
    {
        { "victim",          TargetKind::Victim },
        { "current_target",  TargetKind::CurrentTarget },
        { "untaunted",       TargetKind::Untaunted },
        { "interruptible",   TargetKind::Interruptible },
        { "kick",            TargetKind::Kick },
        { "lowest_ally",     TargetKind::LowestAlly },
        { "lowest_mana_ally", TargetKind::LowestManaAlly },
        { "group_tank",      TargetKind::GroupTank },
        { "attacker",        TargetKind::Attacker },
        { "nearby_enemy",    TargetKind::NearbyEnemy },
        { "self",            TargetKind::Self },
        { "focus",           TargetKind::Focus },
        { "party_member",    TargetKind::PartyMember },
        // Item 266: the pointer gates are resolvable `at <pointer-gate>` action targets too. They
        // carry no `TargetKind` of their own - `ParseTarget` stores the gate expression on the
        // action and the play path resolves it through `ResolveUnitGate`.
        { "victim_info",             TargetKind::PointerGate },
        { "untaunted_enemy",         TargetKind::PointerGate },
        { "interruptible_caster",    TargetKind::PointerGate },
        { "kick_target",             TargetKind::PointerGate },
        { "lowest_hp_on_map",        TargetKind::PointerGate },
        { "dead_member",             TargetKind::PointerGate },
        { "dead_member_priority",    TargetKind::PointerGate },
        { "dispel_candidate",        TargetKind::PointerGate },
        { "dispel_disease_poison_magic", TargetKind::PointerGate },
        { "lowest_mana_caster",      TargetKind::PointerGate },
        { "enemy_without_my_aura",   TargetKind::PointerGate },
        { "cc_target",               TargetKind::PointerGate },
        { "dispel_target",           TargetKind::PointerGate },
        { "dispel_curse",            TargetKind::PointerGate },
        { "dispel_curse_poison",     TargetKind::PointerGate },
        { "dispel_disease_poison",   TargetKind::PointerGate },
        { "dispel_magic_curse",      TargetKind::PointerGate },
        { "dispel_magic_disease_poison", TargetKind::PointerGate },
        { "dispel_magic_poison",     TargetKind::PointerGate },
        { "hammer_of_justice_target", TargetKind::PointerGate },
        { "hamstring_target",        TargetKind::PointerGate },
        { "lowest_friend",           TargetKind::PointerGate },
        { "prescience_target",       TargetKind::PointerGate }
    };

    Unit* Context::UnitFor(TargetKind kind) const
    {
        // The `party_member` selection depends on the rule's own band, so it is asked fresh per
        // rule (it is the same group scan the row-based walker makes per tick).
        if (kind == TargetKind::PartyMember)
            return Source.UnitFor(Bot, Victim, kind, HealBandPct);

        size_t const idx = size_t(kind);
        if (idx >= CACHE_SLOTS)
            return Source.UnitFor(Bot, Victim, kind);

        if (!_asked[idx])
        {
            _asked[idx] = true;
            _units[idx] = Source.UnitFor(Bot, Victim, kind);
        }

        return _units[idx];
    }

    void Program::CollectSpellIds(std::vector<uint32>& out) const
    {
        for (Rule const& rule : _rules)
            if (rule.Action.Kind != ActionKind::StartAttack && rule.Action.SpellId)
                out.push_back(rule.Action.SpellId);
    }

    // -----------------------------------------------------------------------------------------
    // The parser: `dslcheck.py`'s productions, token for token.
    // -----------------------------------------------------------------------------------------
    namespace
    {
        struct ParseError { std::string What; };

        struct Token
        {
            enum class Kind : uint8 { Name, Num, Arrow, Question, Colon, Op, Punct, End };
            Kind Type = Kind::End;
            std::string Text;
            int64 Number = 0;
        };

        bool IsNameStart(char c) { return std::isalpha(static_cast<unsigned char>(c)) || c == '_'; }
        bool IsNameChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }
        bool IsDigit(char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; }

        class Parser
        {
        public:
            explicit Parser(Program& out, ParseMode mode) : _out(out), _mode(mode) { }

            /// Parse one rule line into \a _out. Throws ParseError.
            void ParseLine(std::string_view line, uint32 lineNumber)
            {
                Tokenize(line);
                _index = 0;

                Expect("when");
                Expr const* const guard = ParseExpr();
                Expect("->");
                Action action = ParseAction();
                if (!AtEnd())
                    throw ParseError{ Trinity::StringFormat("trailing token '{}' after the action", Current().Text) };

                Rule rule;
                rule.Guard = guard;
                rule.Action = std::move(action);
                rule.Line = lineNumber;
                _out.AddRule(std::move(rule));
            }

        private:
            Token const& Current() const { return _tokens[std::min(_index, _tokens.size() - 1)]; }
            bool AtEnd() const { return _index >= _tokens.size() || Current().Type == Token::Kind::End; }

            void Expect(char const* text)
            {
                if (AtEnd() || Current().Text != text)
                    throw ParseError{ Trinity::StringFormat("expected '{}', got '{}'", text,
                        AtEnd() ? "<end of rule>" : Current().Text) };
                ++_index;
            }

            void Tokenize(std::string_view line)
            {
                _tokens.clear();
                size_t i = 0;
                while (i < line.size())
                {
                    char const c = line[i];
                    if (std::isspace(static_cast<unsigned char>(c)))
                    {
                        ++i;
                        continue;
                    }

                    if (c == '-')
                    {
                        if (i + 1 < line.size() && line[i + 1] == '>')
                        {
                            _tokens.push_back({ Token::Kind::Arrow, "->", 0 });
                            i += 2;
                            continue;
                        }
                        _tokens.push_back({ Token::Kind::Op, "-", 0 });
                        ++i;
                        continue;
                    }
                    if (c == '?') { _tokens.push_back({ Token::Kind::Question, "?", 0 }); ++i; continue; }
                    if (c == ':') { _tokens.push_back({ Token::Kind::Colon, ":", 0 }); ++i; continue; }
                    if (c == '(' || c == ')' || c == ',')
                    {
                        _tokens.push_back({ Token::Kind::Punct, std::string(1, c), 0 });
                        ++i;
                        continue;
                    }
                    if (c == '<' || c == '>' || c == '=' || c == '!')
                    {
                        std::string op(1, c);
                        if (i + 1 < line.size() && line[i + 1] == '=')
                        {
                            op.push_back('=');
                            i += 2;
                        }
                        else
                        {
                            if (c == '=')
                                throw ParseError{ "unexpected '=' (the comparison operators are ==, !=, <, <=, >, >=)" };
                            ++i;
                        }
                        _tokens.push_back({ Token::Kind::Op, op, 0 });
                        continue;
                    }
                    if (c == '+' || c == '*') { _tokens.push_back({ Token::Kind::Op, std::string(1, c), 0 }); ++i; continue; }
                    if (c == '/') { _tokens.push_back({ Token::Kind::Op, "/", 0 }); ++i; continue; }
                    if (IsDigit(c))
                    {
                        size_t const begin = i;
                        while (i < line.size() && IsDigit(line[i]))
                            ++i;
                        int64 const value = std::strtoll(std::string(line.substr(begin, i - begin)).c_str(), nullptr, 10);
                        _tokens.push_back({ Token::Kind::Num, std::string(line.substr(begin, i - begin)), value });
                        continue;
                    }
                    if (IsNameStart(c))
                    {
                        size_t const begin = i;
                        while (i < line.size() && IsNameChar(line[i]))
                            ++i;
                        _tokens.push_back({ Token::Kind::Name, std::string(line.substr(begin, i - begin)), 0 });
                        continue;
                    }

                    throw ParseError{ Trinity::StringFormat("no token at offset {}: '{}'", i, line.substr(i, 24)) };
                }

                _tokens.push_back({ Token::Kind::End, "", 0 });
            }

            // expr := ternary
            Expr const* ParseExpr()
            {
                Expr const* node = ParseOr();
                if (!AtEnd() && Current().Type == Token::Kind::Question)
                {
                    ++_index;
                    Expr const* const yes = ParseExpr();
                    if (AtEnd() || Current().Type != Token::Kind::Colon)
                        throw ParseError{ Trinity::StringFormat("expected ':', got '{}'", AtEnd() ? "<end of rule>" : Current().Text) };
                    ++_index;
                    Expr const* const no = ParseExpr();
                    Expr expr;
                    expr.Type = Expr::Kind::Ternary;
                    expr.Args = { node, yes, no };
                    node = _out.Alloc(std::move(expr));
                }
                return node;
            }

            Expr const* ParseOr()
            {
                Expr const* node = ParseAnd();
                while (!AtEnd() && Current().Text == "or")
                {
                    ++_index;
                    Expr expr;
                    expr.Type = Expr::Kind::Or;
                    expr.Args = { node, ParseAnd() };
                    node = _out.Alloc(std::move(expr));
                }
                return node;
            }

            Expr const* ParseAnd()
            {
                Expr const* node = ParseNot();
                while (!AtEnd() && Current().Text == "and")
                {
                    ++_index;
                    Expr expr;
                    expr.Type = Expr::Kind::And;
                    expr.Args = { node, ParseNot() };
                    node = _out.Alloc(std::move(expr));
                }
                return node;
            }

            Expr const* ParseNot()
            {
                if (!AtEnd() && Current().Text == "not")
                {
                    ++_index;
                    Expr expr;
                    expr.Type = Expr::Kind::Not;
                    expr.Args = { ParseNot() };
                    return _out.Alloc(std::move(expr));
                }

                return ParseComparison();
            }

            Expr const* ParseComparison()
            {
                Expr const* node = ParseSum();
                while (!AtEnd() && Current().Type == Token::Kind::Op)
                {
                    uint32 op = 0;
                    if (!ComparisonOp(Current().Text, op))
                        break;
                    ++_index;
                    Expr expr;
                    expr.Type = Expr::Kind::Cmp;
                    expr.Op = op;
                    expr.Args = { node, ParseSum() };
                    node = _out.Alloc(std::move(expr));
                }
                return node;
            }

            Expr const* ParseSum()
            {
                Expr const* node = ParseProduct();
                while (!AtEnd() && Current().Type == Token::Kind::Op
                    && (Current().Text == "+" || Current().Text == "-"))
                {
                    bool const add = Current().Text == "+";
                    ++_index;
                    Expr expr;
                    expr.Type = add ? Expr::Kind::Add : Expr::Kind::Sub;
                    expr.Args = { node, ParseProduct() };
                    node = _out.Alloc(std::move(expr));
                }
                return node;
            }

            Expr const* ParseProduct()
            {
                Expr const* node = ParseAtom();
                while (!AtEnd() && Current().Type == Token::Kind::Op
                    && (Current().Text == "*" || Current().Text == "/"))
                {
                    bool const mul = Current().Text == "*";
                    ++_index;
                    Expr expr;
                    expr.Type = mul ? Expr::Kind::Mul : Expr::Kind::Div;
                    expr.Args = { node, ParseAtom() };
                    node = _out.Alloc(std::move(expr));
                }
                return node;
            }

            Expr const* ParseAtom()
            {
                if (AtEnd())
                    throw ParseError{ "unexpected end of rule in an expression" };

                if (Current().Type == Token::Kind::Punct && Current().Text == "(")
                {
                    ++_index;
                    Expr const* const inner = ParseExpr();
                    if (AtEnd() || Current().Text != ")")
                        throw ParseError{ Trinity::StringFormat("expected ')', got '{}'", AtEnd() ? "<end of rule>" : Current().Text) };
                    ++_index;
                    return inner;
                }

                if (Current().Type == Token::Kind::Num)
                {
                    Expr expr;
                    expr.Type = Expr::Kind::Number;
                    expr.Number = Current().Number;
                    ++_index;
                    return _out.Alloc(std::move(expr));
                }

                if (Current().Type != Token::Kind::Name)
                    throw ParseError{ Trinity::StringFormat("unexpected '{}' in an expression", Current().Text) };

                std::string const name = Current().Text;
                ++_index;

                bool const called = !AtEnd() && Current().Type == Token::Kind::Punct && Current().Text == "(";

                // any(<set>, <expr>) / count(<set>, <expr>) / first(<set>, <expr>), and item 810's
                // rankings nearest / lowest_hp / edge(<set>, <expr>)
                if (called && IsQuantifier(name))
                {
                    ++_index;   // '('
                    if (AtEnd() || Current().Type != Token::Kind::Name)
                        throw ParseError{ Trinity::StringFormat("'{}'() needs a set name, got '{}'", name,
                            AtEnd() ? "<end of rule>" : Current().Text) };

                    uint32 set = 0;
                    if (!SetNamed(Current().Text, set))
                        throw ParseError{ Trinity::StringFormat("unknown set '{}'", Current().Text) };
                    ++_index;

                    if (AtEnd() || Current().Text != ",")
                        throw ParseError{ Trinity::StringFormat("'{}'() needs ',' after its set, got '{}'", name,
                            AtEnd() ? "<end of rule>" : Current().Text) };
                    ++_index;

                    Expr const* const element = ParseExpr();
                    if (AtEnd() || Current().Text != ")")
                        throw ParseError{ Trinity::StringFormat("expected ')', got '{}'", AtEnd() ? "<end of rule>" : Current().Text) };
                    ++_index;

                    Expr setExpr;
                    setExpr.Type = Expr::Kind::Number;
                    setExpr.Number = set;

                    Expr expr;
                    expr.Type = name == "any" ? Expr::Kind::Any
                        : name == "count" ? Expr::Kind::Count
                        : name == "nearest" ? Expr::Kind::Nearest
                        : name == "lowest_hp" ? Expr::Kind::LowestHp
                        : name == "edge" ? Expr::Kind::Edge
                        : Expr::Kind::First;
                    expr.Args = { _out.Alloc(std::move(setExpr)), element };
                    return _out.Alloc(std::move(expr));
                }

                // A name that is no gate at all: an enum constant (`unknown`, `tank`) when it is
                // bare, engine surface to add when it is called - refused by name, never read as
                // false (`dslcheck.py` is permissive about names, this evaluator is not).
                GateInfo const* const gateInfo = GateNamed(name);
                if (!gateInfo)
                {
                    if (called)
                        throw ParseError{ Trinity::StringFormat("unknown gate '{}' (engine surface to add)", name) };

                    // A **derived** spell before a constant symbol: `ready(taunt)` is how a rotation
                    // asks whether the bot's own class taunt is up, and a rotation that names one is
                    // recorded as referencing it (the id is resolved per bot at runtime).
                    if (DerivedSpellInfo const* const derived = DerivedNamed(name))
                    {
                        _out.NoteDerived(derived->Id);

                        Expr node;
                        node.Type = Expr::Kind::Derived;
                        node.Derived = derived->Id;
                        return _out.Alloc(std::move(node));
                    }

                    Expr symbol;
                    symbol.Type = Expr::Kind::Symbol;
                    symbol.Number = LookupSymbol(name);
                    return _out.Alloc(std::move(symbol));
                }

                // item 668: `carries(<category>)` takes a use_item category **name**
                // (drink|food|heal_potion|mana_potion|healthstone), resolved here to its number;
                // an unknown name refuses the rotation like an unknown set.
                if (called && gateInfo->Id == G_Carries)
                {
                    ++_index;   // '('
                    BotConsumables::Category category;
                    if (AtEnd() || Current().Type != Token::Kind::Name
                        || !BotConsumables::ParseCategory(Current().Text, category))
                        throw ParseError{ Trinity::StringFormat("'carries'() needs a category (drink|food|heal_potion|mana_potion|healthstone), got '{}'",
                            AtEnd() ? "<end of rule>" : Current().Text) };
                    ++_index;
                    if (AtEnd() || Current().Text != ")")
                        throw ParseError{ Trinity::StringFormat("expected ')', got '{}'", AtEnd() ? "<end of rule>" : Current().Text) };
                    ++_index;

                    Expr arg;
                    arg.Type = Expr::Kind::Number;
                    arg.Number = uint32(category);

                    Expr expr;
                    expr.Type = Expr::Kind::Gate;
                    expr.Gate = uint32(G_Carries);
                    expr.Args = { _out.Alloc(std::move(arg)) };
                    return _out.Alloc(std::move(expr));
                }

                Expr expr;
                expr.Type = Expr::Kind::Gate;
                expr.Gate = uint32(gateInfo->Id);
                if (called)
                {
                    ++_index;   // '('
                    if (!AtEnd() && Current().Text != ")")
                    {
                        expr.Args.push_back(ParseExpr());
                        while (!AtEnd() && Current().Text == ",")
                        {
                            ++_index;
                            expr.Args.push_back(ParseExpr());
                        }
                    }
                    if (AtEnd() || Current().Text != ")")
                        throw ParseError{ Trinity::StringFormat("expected ')', got '{}'", AtEnd() ? "<end of rule>" : Current().Text) };
                    ++_index;

                    // Every gate body answers `node.Args.empty() ? 0` (or reads `Args[0]` behind
                    // that test), so a call with fewer arguments than the body reads is a rule
                    // that is silently always false - the typo'd-gate failure class again. The
                    // table's fourth column is the body's own minimum: the body sets it, never the
                    // call sites (a declared arity that is too high would refuse a rotation the
                    // engine plays today). `Load` stamps the line onto this and refuses the
                    // rotation all-or-nothing, exactly like the unknown gate above.
                    if (expr.Args.size() < gateInfo->Arity)
                        throw ParseError{ Trinity::StringFormat("gate '{}' needs {} argument(s), got {}",
                            name, uint32(gateInfo->Arity), uint32(expr.Args.size())) };
                }

                return _out.Alloc(std::move(expr));
            }

            Action ParseAction()
            {
                if (AtEnd() || Current().Type != Token::Kind::Name)
                    throw ParseError{ Trinity::StringFormat("expected an action, got '{}'", AtEnd() ? "<end of rule>" : Current().Text) };

                std::string const verb = Current().Text;
                ++_index;

                Action action;
                // Item 266: the two id-less, target-less verbs (the mapper's `DoNothing` and
                // `DoCancelHealForSwap`), handled before the spell-id block below.
                if (verb == "noop")         { action.Kind = ActionKind::Noop; return action; }

                // Item 810: a target block engages, rests or holds (`noop`) and does nothing else; a
                // rotation never engages or rests (the target layer owns the victim).
                if (verb == "engage" || verb == "rest")
                {
                    if (_mode != ParseMode::Targeting)
                        throw ParseError{ Trinity::StringFormat("'{}' is a target-block verb, not a rotation action", verb) };
                    if (verb == "engage")
                    {
                        action.Kind = ActionKind::Engage;
                        action.Target = ParseTarget(&action.TargetExpr);
                        return action;
                    }
                    action.Kind = ActionKind::Rest;
                    // Item 669: `rest ready` holds until the bot's `ready_for_combat` condition is true.
                    if (!AtEnd() && Current().Type == Token::Kind::Name && Current().Text == "ready")
                    {
                        action.RestReady = true;
                        ++_index;
                        return action;
                    }
                    // Item 666: `rest mana <pct>` holds on the bot's mana (the name token before the number).
                    if (!AtEnd() && Current().Type == Token::Kind::Name && Current().Text == "mana")
                    {
                        action.RestMana = true;
                        ++_index;
                    }
                    if (AtEnd() || Current().Type != Token::Kind::Num || Current().Number < 1 || Current().Number > 100)
                        throw ParseError{ Trinity::StringFormat("'rest' needs 'ready' or a health percentage 1..100, got '{}'",
                            AtEnd() ? "<end of rule>" : Current().Text) };
                    action.RestPct = uint8(Current().Number);
                    ++_index;
                    return action;
                }
                if (_mode == ParseMode::Targeting)
                    throw ParseError{ Trinity::StringFormat("a target block only engages, rests or holds (noop), got '{}'", verb) };
                if (verb == "cancel_cast")  { action.Kind = ActionKind::CancelCast; return action; }
                // Item 669: `cancel_channel` - id-less and target-less, like `cancel_cast`.
                if (verb == "cancel_channel") { action.Kind = ActionKind::CancelChannel; return action; }

                // Item 666: `use_item <category>` - the strongest usable bag item of the category, on the bot.
                if (verb == "use_item")
                {
                    if (AtEnd() || Current().Type != Token::Kind::Name)
                        throw ParseError{ "use_item needs a category (drink, food, heal_potion, mana_potion or healthstone)" };
                    BotConsumables::Category category;
                    if (!BotConsumables::ParseCategory(Current().Text, category))
                        throw ParseError{ Trinity::StringFormat("unknown use_item category '{}' (expected drink, food, heal_potion, mana_potion or healthstone)", Current().Text) };
                    ++_index;
                    action.Kind = ActionKind::UseItem;
                    action.ItemCategory = uint8(category);
                    return action;
                }

                if (verb == "start_attack")
                {
                    action.Kind = ActionKind::StartAttack;
                    action.Chain.push_back(ParseTarget(nullptr));
                    while (!AtEnd() && Current().Text == "else")
                    {
                        ++_index;
                        action.Chain.push_back(ParseTarget(nullptr));
                    }
                    return action;
                }

                if (verb == "cast")         action.Kind = ActionKind::Cast;
                else if (verb == "pet_cast") action.Kind = ActionKind::PetCast;
                else if (verb == "cast_at")  action.Kind = ActionKind::CastAt;
                else
                    throw ParseError{ Trinity::StringFormat("unknown action '{}' (expected cast, pet_cast, cast_at, start_attack, use_item, noop, cancel_cast or cancel_channel)", verb) };

                // The id is a number or a **derived** spell's name (`cast taunt untaunted`): the
                // latter is stored as the kind, because its id depends on the bot and cannot be a
                // literal in a rotation row that every class plays. The rotation records the reference
                // so a consumer can ask whether it names one.
                if (!AtEnd() && Current().Type == Token::Kind::Name)
                    if (DerivedSpellInfo const* const derived = DerivedNamed(Current().Text))
                    {
                        action.Derived = derived->Id;
                        _out.NoteDerived(derived->Id);
                        ++_index;
                    }

                if (action.Derived == DerivedSpell::None)
                {
                    if (AtEnd() || Current().Type != Token::Kind::Num)
                        throw ParseError{ Trinity::StringFormat("'{}' needs a spell id, got '{}'", verb,
                            AtEnd() ? "<end of rule>" : Current().Text) };
                    action.SpellId = uint32(Current().Number);
                    ++_index;
                }

                if (action.Kind == ActionKind::CastAt)
                {
                    Expect("at");
                    action.Target = ParseTarget(&action.TargetExpr);
                }
                else if (!AtEnd() && !(Current().Type == Token::Kind::Name && Current().Text == "empower"))
                    action.Target = ParseTarget(&action.TargetExpr);

                ParseEmpower(action);
                return action;
            }

            /// Item 516: the optional trailing `empower N` (release rank of an empower spell).
            void ParseEmpower(Action& action)
            {
                if (AtEnd() || Current().Type != Token::Kind::Name || Current().Text != "empower")
                    return;
                if (action.Kind == ActionKind::PetCast)
                    throw ParseError{ "'empower' is only valid on cast and cast_at" };
                ++_index;
                if (AtEnd() || Current().Type != Token::Kind::Num)
                    throw ParseError{ "'empower' needs a rank number" };
                uint32 const rank = uint32(Current().Number);
                ++_index;
                if (!action.SpellId)
                    throw ParseError{ "'empower' needs a literal spell id" };
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(action.SpellId, DIFFICULTY_NONE);
                if (!info)
                    throw ParseError{ Trinity::StringFormat("'empower' on unknown spell {}", action.SpellId) };
                if (!info->IsEmpowerSpell())
                    throw ParseError{ Trinity::StringFormat("'empower {}' on spell {}, which is not an empower spell", rank, action.SpellId) };
                size_t const stages = info->EmpowerStageThresholds.size();
                if (rank < 1 || rank > stages)
                    throw ParseError{ Trinity::StringFormat("'empower {}' out of range for spell {} (1..{})", rank, action.SpellId, stages) };
                action.EmpowerRank = uint8(rank);
            }

            /// A target position. A named `TARGET_TABLE` row returns its `TargetKind`; a
            /// `PointerGate` row (or a `first(...)`/`any(...)`/`count(...)` quantifier) is stored
            /// as a gate expression in \a gateExpr (when the caller carries one) and returns
            /// `TargetKind::None` - the play path resolves it through `ResolveUnitGate`.
            TargetKind ParseTarget(Expr const** gateExpr)
            {
                if (AtEnd() || Current().Type != Token::Kind::Name)
                    throw ParseError{ Trinity::StringFormat("expected a target, got '{}'", AtEnd() ? "<end of rule>" : Current().Text) };

                std::string const name = Current().Text;
                for (TargetInfo const& info : TARGET_TABLE)
                {
                    if (name != info.Name)
                        continue;

                    if (info.Kind == TargetKind::PointerGate)
                    {
                        if (!gateExpr)
                            throw ParseError{ Trinity::StringFormat("target '{}' is not allowed in an attack chain", name) };
                        *gateExpr = ParseExpr();
                        return TargetKind::None;
                    }

                    ++_index;
                    return info.Kind;
                }

                if (gateExpr && IsQuantifier(name))
                {
                    *gateExpr = ParseExpr();
                    return TargetKind::None;
                }

                throw ParseError{ Trinity::StringFormat("unknown target '{}'", name) };
            }

            static bool IsQuantifier(std::string const& name)
            {
                return name == "any" || name == "count" || name == "first"
                    || name == "nearest" || name == "lowest_hp" || name == "edge";
            }

            static bool ComparisonOp(std::string const& text, uint32& op)
            {
                if (text == "<")  { op = OpLt; return true; }
                if (text == "<=") { op = OpLe; return true; }
                if (text == ">")  { op = OpGt; return true; }
                if (text == ">=") { op = OpGe; return true; }
                if (text == "==") { op = OpEq; return true; }
                if (text == "!=") { op = OpNe; return true; }
                return false;
            }

            static GateInfo const* GateNamed(std::string const& name)
            {
                for (GateInfo const& info : GATES)
                    if (name == info.Name)
                        return &info;
                return nullptr;
            }

            static DerivedSpellInfo const* DerivedNamed(std::string const& name)
            {
                for (DerivedSpellInfo const& info : DERIVED_SPELLS)
                    if (name == info.Name)
                        return &info;
                return nullptr;
            }

            static SymbolInfo const* SymbolNamed(std::string const& name)
            {
                for (SymbolInfo const& info : SYMBOLS)
                    if (name == info.Name)
                        return &info;
                return nullptr;
            }

            static int64 LookupSymbol(std::string const& name)
            {
                if (SymbolInfo const* const info = SymbolNamed(name))
                    return info->Value;

                throw ParseError{ Trinity::StringFormat("unknown symbol '{}'", name) };
            }

            static bool SetNamed(std::string const& name, uint32& set)
            {
                for (SetInfo const& info : SETS)
                {
                    if (name == info.Name)
                    {
                        set = uint32(info.Id);
                        return true;
                    }
                }
                return false;
            }

            std::vector<Token> _tokens;
            size_t _index = 0;
            Program& _out;
            ParseMode _mode;
        };
    }

    bool Parse(std::string_view text, Program& out, std::string& error, ParseMode mode)
    {
        Program program;
        Parser parser(program, mode);

        uint32 lineNumber = 0;
        std::string textCopy(text);
        std::string line;
        std::istringstream stream(textCopy);
        while (std::getline(stream, line))
        {
            ++lineNumber;

            std::string::size_type const begin = line.find_first_not_of(" \t\r\n");
            if (begin == std::string::npos)
                continue;
            std::string::size_type const end = line.find_last_not_of(" \t\r\n");
            std::string const trimmed = line.substr(begin, end - begin + 1);
            if (trimmed[0] == '#')
                continue;

            // Every rule's line number is stamped into the tree, so a refused rotation, a run-time
            // skip and the SQL row all name the same line.
            try
            {
                parser.ParseLine(trimmed, lineNumber);
            }
            catch (ParseError const& parseError)
            {
                error = Trinity::StringFormat("line {}: {}", lineNumber, parseError.What);
                return false;
            }
        }

        // A rotation is all-or-nothing: every *rule* line must parse (a comment-only document is a
        // policy-only row, not an error - see the loader).
        out = std::move(program);
        return true;
    }

    // -----------------------------------------------------------------------------------------
    // The evaluator.
    // -----------------------------------------------------------------------------------------
    namespace
    {
        struct Value
        {
            enum class Kind : uint8 { Number, Unit, Aura };

            Kind Type = Kind::Number;
            int64 Number = 0;
            Unit* UnitPtr = nullptr;
            Aura* AuraPtr = nullptr;

            bool Truthy() const
            {
                if (Type == Kind::Number)
                    return Number != 0;
                if (Type == Kind::Unit)
                    return UnitPtr != nullptr;
                return AuraPtr != nullptr;
            }

            int64 Int() const
            {
                if (Type == Kind::Number)
                    return Number;
                if (Type == Kind::Unit)
                    return UnitPtr ? int64(UnitPtr->GetGUID().GetRawValue(0)) : 0;
                return 0;
            }

            static Value Num(int64 value) { Value value_; value_.Number = value; return value_; }
            static Value Unit_(Unit* unit) { Value value; value.Type = Kind::Unit; value.UnitPtr = unit; return value; }
        };

        Value Evaluate(Expr const& node, Context& ctx, Element const* element);

        Unit* Rank(Expr const& node, Context& ctx);

        int64 EvalNumber(Expr const& node, Context& ctx, Element const* element)
        {
            return Evaluate(node, ctx, element).Int();
        }

        bool EvalTruth(Expr const& node, Context& ctx, Element const* element)
        {
            return Evaluate(node, ctx, element).Truthy();
        }

        Powers PowerArg(Expr const& node, Context& ctx, Element const* element)
        {
            if (node.Args.empty())
                return ctx.Bot->GetPowerType();

            Powers const power = Powers(EvalNumber(*node.Args[0], ctx, element));
            if (power < POWER_MANA || power >= MAX_POWERS)
                return ctx.Bot->GetPowerType();
            return power;
        }

        Aura* FindAura(Unit* unit, uint32 spellId)
        {
            return unit ? unit->GetAura(spellId) : nullptr;
        }

        bool AnyAuraWith(Unit* unit, uint32 spellId)
        {
            return FindAura(unit, spellId) != nullptr;
        }

        /// Item 769: `bot_dispel_skip` - harmful auras whose dispel backfires on the dispeller or the
        /// group. Filled once in `BotRotationMgr::Load`, read-only afterwards (no write on the tick path).
        std::unordered_set<uint32> DoNotDispelAuras;

        /// The one gate filter every dispel gate shares: the first listed aura \a unit carries whose dispel
        /// type is \a type (`DISPEL_NONE` = any type), or 0. A cure removes every aura of its type, so a
        /// unit carrying a listed aura of type T is not a type-T dispel target at all.
        uint32 DoNotDispelAuraOn(Unit const* unit, DispelType type)
        {
            if (!unit || DoNotDispelAuras.empty())
                return 0;

            for (auto const& entry : unit->GetAppliedAuras())
            {
                if (!DoNotDispelAuras.count(entry.first))
                    continue;
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.first, DIFFICULTY_NONE);
                if (info && info->Dispel != DISPEL_NONE && (type == DISPEL_NONE || info->Dispel == type))
                    return entry.first;
            }
            return 0;
        }

        bool HasDispellableDebuff(Unit* unit)
        {
            if (!unit || DoNotDispelAuraOn(unit, DISPEL_NONE))
                return false;

            for (auto const& entry : unit->GetAppliedAuras())
            {
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.first, DIFFICULTY_NONE);
                if (info && !info->IsPositive() && info->Dispel != DISPEL_NONE)
                    return true;
            }

            return false;
        }

        bool HasMechanic(Unit* unit, uint32 mechanic)
        {
            if (!unit)
                return false;

            for (auto const& entry : unit->GetAppliedAuras())
            {
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.first, DIFFICULTY_NONE);
                if (!info)
                    continue;

                for (SpellEffectInfo const& effect : info->GetEffects())
                    if (effect.IsEffect() && uint32(effect.Mechanic) == mechanic)
                        return true;
            }

            return false;
        }

        // --- item 266 value-helper selectors ------------------------------------------------
        //
        // Each mirrors one Voidspark picker (mapper spec §1.2). They reuse the same group walk
        // `UnitFor`/`CollectSet` use, so a pointer gate and the row engine cannot pick differently.

        /// Whether \a unit carries a harmful aura of \a type (the `dispel_candidate(DispelType::X)`
        /// step of a dispel walk).
        bool HasDebuffOfType(Unit* unit, DispelType type)
        {
            if (!unit || DoNotDispelAuraOn(unit, type))
                return false;

            for (auto const& entry : unit->GetAppliedAuras())
            {
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.first, DIFFICULTY_NONE);
                if (info && !info->IsPositive() && info->Dispel == type)
                    return true;
            }
            return false;
        }

        /// The first party member in \a order's dispel walk that carries a debuff of that type
        /// (`DispelTarget`/`DispelTargetWithPriority`): the ordered `dispel_candidate` scan.
        Unit* FindDispelTarget(Player* bot, std::initializer_list<DispelType> order)
        {
            Group* const group = bot->GetGroup();
            if (!group)
                return nullptr;

            for (DispelType const type : order)
                for (GroupReference const& reference : group->GetMembers())
                {
                    Player* const member = reference.GetSource();
                    if (!member || !member->IsAlive() || member->GetMap() != bot->GetMap())
                        continue;
                    if (!bot->IsWithinDistInMap(member, BOT_HEAL_RANGE))
                        continue;
                    if (HasDebuffOfType(member, type))
                        return member;
                }
            return nullptr;
        }

        /// `LowestFriendOrSelf`/`PickHealTarget`: the lower of the bot and its lowest-health member
        /// in reach (never null - the family defaults to self).
        Unit* FindLowestFriendOrSelf(Player* bot)
        {
            Unit* best = bot;
            float bestPct = bot->GetHealthPct();

            if (Group* const group = bot->GetGroup())
                for (GroupReference const& reference : group->GetMembers())
                {
                    Player* const member = reference.GetSource();
                    if (!member || !member->IsAlive() || member->GetMap() != bot->GetMap())
                        continue;
                    if (!bot->IsWithinDistInMap(member, BOT_DSL_ALLY_RANGE) || !bot->IsWithinLOSInMap(member))
                        continue;

                    float const pct = member->GetHealthPct();
                    if (pct < bestPct)
                    {
                        best = member;
                        bestPct = pct;
                    }
                }
            return best;
        }

        /// `PrescienceTarget`: the first non-self DPS member (the tank fallback is applied by the
        /// gate itself through `TargetKind::GroupTank`).
        Unit* FindPrescienceTarget(Player* bot)
        {
            Group* const group = bot->GetGroup();
            if (!group)
                return nullptr;

            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (!member || member == bot || !member->IsAlive() || member->GetMap() != bot->GetMap())
                    continue;
                if (sBotLfgMgr->IsPartyTank(member) || sBotRotationMgr->IsPartyHealer(member))
                    continue;
                return member;
            }
            return nullptr;
        }

        /// `PickOffTargetCC`: a genuine multi-attacker pull on the bot, preferring a casting
        /// attacker (the PvE half; the PvP healer/caster scan needs the snapshot's enemy roles).
        Unit* FindCcTarget(Player* bot)
        {
            std::vector<Unit*> attackers;
            for (Unit* attacker : bot->getAttackers())
                if (attacker && attacker->IsAlive())
                    attackers.push_back(attacker);

            if (attackers.size() < 2)
                return nullptr;

            for (Unit* attacker : attackers)
                if (IsCastingInterruptible(attacker, bot))
                    return attacker;
            return attackers.front();
        }

        /// The `lowest_hp_on_map(...)` selection with its leading arguments (`(map_id, role,
        /// range)`): the map id (0 = any) filters the member, as does the role (0 = any). Reuses the
        /// `TargetSource` scan `TargetKind::LowestAlly` resolves through.
        Unit* LowestHpOnMapUnit(Expr const& node, Context& ctx, Element const* element)
        {
            uint32 const mapId = node.Args.empty() ? 0 : uint32(EvalNumber(*node.Args[0], ctx, element));
            uint8 const role = node.Args.size() > 1 ? uint8(EvalNumber(*node.Args[1], ctx, element)) : 0;
            float const range = node.Args.size() > 2 ? float(EvalNumber(*node.Args[2], ctx, element)) : BOT_DSL_ALLY_RANGE;
            return ctx.Source.LowestHpOnMapFiltered(ctx.Bot, role, range, mapId);
        }

        /// `PickHamstringTarget`: the flag-carrier peel in a battleground, else `victim_info` - the
        /// engine's stand-in is the victim when there is one, else a unit already attacking the bot.
        Unit* HamstringTarget(Context& ctx)
        {
            Unit* const victim = ctx.UnitFor(TargetKind::Victim);
            return victim ? victim : ctx.UnitFor(TargetKind::Attacker);
        }

        /// Item 1033 phase C: the survival projection's gates for \a unit (a party member), 0 when its key is off.
        int64 TimelineGate(GateId gate, Unit* unit)
        {
            if (!sBotTimeline->ExternalReserve())
                return 0;
            BotTimeline::View const view = sBotRotationMgr->TimelineViewOf(unit);
            if ((view.Deadly || view.DeadlyIfNoKick) && sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false)
                && sBotTimeline->Throttle(Trinity::StringFormat("tg:{}:{}", unit->GetGUID().GetCounter(), int(gate)), GameTime::GetGameTimeMS(), 500))
                BotEvent("Debug", "timeline", "gate").By("framework").Str("unit", unit->GetName()).Int("gate", int(gate)).Bool("deadly", view.Deadly)
                    .Bool("deadly_if_no_kick", view.DeadlyIfNoKick).UInt("kicked_entries", view.KickedEntries).Bool("deadly_claimed", view.DeadlyClaimed).Bool("by_ability", view.ByAbility).Bool("claimed", view.Claimed)
                    .Int("driver", view.Driver).Real("driver_alone_pct", view.DriverAlonePct).Real("lowest_pct", view.LowestPct).Emit();
            if (!view.Present)
                return 0;
            switch (gate)
            {
                case G_ElemDeadly:
                case G_TargetDeadly:            return view.DeadlyClaimed ? 1 : 0;
                case G_ElemDeadlyByAbility:
                case G_TargetDeadlyByAbility:   return view.DeadlyClaimed && view.ByAbility ? 1 : 0;
                default:                        return view.Claimed ? 1 : 0;
            }
        }

        /// The element a quantifier's expression is evaluated against: its unit fields, or its
        /// aura's (`spell_id`, `stacks`, `remaining_ms`, `duration_ms`).
        Value ElementField(GateId gate, Element const& element, Context& ctx)
        {
            Unit* const unit = element.Unit;
            Aura* const aura = element.Aura;

            switch (gate)
            {
                case G_ElemHp:           return Value::Num(unit ? int64(unit->GetHealth()) : 0);
                case G_ElemMaxHp:        return Value::Num(unit ? int64(unit->GetMaxHealth()) : 0);
                case G_ElemHpPct:        return Value::Num(unit ? int64(unit->GetHealthPct()) : 0);
                case G_ElemGuid:         return Value::Num(unit ? int64(unit->GetGUID().GetRawValue(0)) : 0);
                case G_ElemAlive:        return Value::Num(unit && unit->IsAlive() ? 1 : 0);
                case G_ElemSpellId:      return Value::Num(aura ? int64(aura->GetId()) : 0);
                case G_ElemStacks:       return Value::Num(aura ? int64(aura->GetStackAmount()) : 0);
                case G_ElemRemainingMs:  return Value::Num(aura ? int64(std::max<int32>(0, aura->GetDuration())) : 0);
                // Item 266: the `party_members` / `own_auras` element fields.
                case G_ElemMana:         return Value::Num(unit ? int64(unit->GetPower(POWER_MANA)) : 0);
                case G_ElemMaxMana:      return Value::Num(unit ? int64(unit->GetMaxPower(POWER_MANA)) : 0);
                case G_ElemManaPct:      return Value::Num(unit ? int64(unit->GetPowerPct(POWER_MANA)) : 0);
                case G_ElemIsSelf:       return Value::Num(unit && unit == static_cast<Unit*>(ctx.Bot) ? 1 : 0);
                case G_ElemIsHarmful:
                {
                    SpellInfo const* const info = aura ? aura->GetSpellInfo() : nullptr;
                    return Value::Num(info && !info->IsPositive() ? 1 : 0);
                }
                case G_ElemDispelType:
                {
                    SpellInfo const* const info = aura ? aura->GetSpellInfo() : nullptr;
                    return Value::Num(info ? int64(info->Dispel) : 0);
                }
                case G_ElemRole:
                {
                    // The element unit's role, classified like `G_LowestHpOnMapRole` and spelled in
                    // the family's own order (1 tank, 2 healer, 3 damage). `party_members` is the
                    // set that reads it, so the element is a party member.
                    Player* const member = unit ? unit->ToPlayer() : nullptr;
                    if (!member)
                        return Value::Num(0);
                    if (sBotLfgMgr->IsPartyTank(member))
                        return Value::Num(1);
                    if (sBotRotationMgr->IsPartyHealer(member))
                        return Value::Num(2);
                    return Value::Num(3);
                }
                case G_ElemIsCasting:
                    // The element unit's own cast state - the party member a `party_members` rule
                    // is looking at, not the bot's (the collision this overload removes).
                    return Value::Num((unit && (unit->GetCurrentSpell(CURRENT_GENERIC_SPELL)
                        || unit->GetCurrentSpell(CURRENT_CHANNELED_SPELL)
                        || unit->HasUnitState(UNIT_STATE_CASTING))) ? 1 : 0);
                case G_ElemDurationMs:   return Value::Num(aura ? int64(aura->GetMaxDuration()) : 0);
                case G_ElemDeadly:
                case G_ElemDeadlyByAbility:
                case G_ElemExternalClaimed:
                    return Value::Num(unit ? TimelineGate(gate, unit) : 0);
                case G_ElemDistance:     return Value::Num(unit ? ctx.Source.ElementFactOf(ctx.Bot, unit, ElementFact::Distance) : 0);
                case G_ElemPack:         return Value::Num(unit ? ctx.Source.ElementFactOf(ctx.Bot, unit, ElementFact::Pack) : 0);
                case G_ElemIsObjective:  return Value::Num(unit ? ctx.Source.ElementFactOf(ctx.Bot, unit, ElementFact::IsObjective) : 0);
                case G_ElemAttackingMe:  return Value::Num(unit ? ctx.Source.ElementFactOf(ctx.Bot, unit, ElementFact::AttackingMe) : 0);
                case G_ElemLevelDiff:    return Value::Num(unit ? ctx.Source.ElementFactOf(ctx.Bot, unit, ElementFact::LevelDiff) : 0);
                default:                 return Value::Num(0);
            }
        }

        /// Item 995: `target_incoming_pct(ms)` / the element field `incoming_pct(ms)` - the predicted
        /// enemy damage landing on \a unit within `ms` (or a `lead_*` symbol's `Bot.Heal.LeadMs.*`), % of its max health.
        int64 IncomingPctGate(Player const* bot, Unit* unit, Expr const& node, Context& ctx, Element const* element)
        {
            if (node.Args.empty() || !sBotHealPredict->IsEnabled())
                return 0;
            int64 ms = EvalNumber(*node.Args[0], ctx, element);
            if (ms == -1)
                ms = sBotHealPredict->GetLeadMs(BotHealPredict::Lead::Absorb);
            else if (ms == -2)
                ms = sBotHealPredict->GetLeadMs(BotHealPredict::Lead::External);
            else if (ms == -3)
                ms = sBotHealPredict->GetLeadMs(BotHealPredict::Lead::Heal);
            if (ms <= 0)
                return 0;
            int64 const pct = int64(sBotRotationMgr->IncomingCastPct(bot, unit, uint32(ms)));
            // The largest value the gate has answered since boot, for reading how close a pull came to a threshold.
            static std::atomic<int64> largest{ 0 };
            int64 seen = largest.load(std::memory_order_relaxed);
            while (pct > seen && !largest.compare_exchange_weak(seen, pct, std::memory_order_relaxed))
            { }
            if (pct > seen)
                BotEvent("Debug", "heal", "incoming_largest").Bot(bot).UInt("pct", uint64(pct)).Str("unit", unit->GetName()).UInt("within_ms", uint64(ms)).Emit();
            return pct;
        }

        /// One gate. The mapping of each name onto an engine fact is the table above; the pointer
        /// gates ask the manager (`TargetSource`), so both rotation kinds read the same scan.
        Value GateValue(GateId gate, Expr const& node, Context& ctx, Element const* element)
        {
            Player* const bot = ctx.Bot;
            Unit* const victim = ctx.Victim;
            // The `target_*` gates read the rule's own target, falling back to the victim when the
            // action named none - the row walker's `gateTarget` rule, unchanged.
            Unit* const stepTarget = ctx.StepTarget ? ctx.StepTarget : victim;

            switch (gate)
            {
                // Roadmap item 795: a bot attacking a live enemy is fighting even before the core
                // flags it in combat - `Unit::Attack` from range sets the victim but no combat until a
                // swing or a hit lands, so without this a ranged opener gated on `in_combat` never fires.
                case G_InCombat:            return Value::Num(bot->IsInCombat()
                    || (victim && victim->IsAlive() && bot->IsValidAttackTarget(victim)) ? 1 : 0);
                case G_IsAlive:             return Value::Num(bot->IsAlive() ? 1 : 0);
                case G_Caught:              return Value::Num(ctx.Source.BotFactOf(bot, BotFact::Caught));
                case G_Reach:               return Value::Num(ctx.Source.BotFactOf(bot, BotFact::Reach));
                case G_Leaving:             return Value::Num(ctx.Source.BotFactOf(bot, BotFact::Leaving));
                case G_ApproachHold:        return Value::Num(ctx.Source.BotFactOf(bot, BotFact::ApproachHold));
                case G_SelfHpPct:           return Value::Num(int64(bot->GetHealthPct()));
                // Item 666: 100 for a bot without a mana pool, so a `self_mana_pct < N` rule never fires for it.
                case G_SelfManaPct:         return Value::Num(bot->GetMaxPower(POWER_MANA) > 0 ? int64(bot->GetPowerPct(POWER_MANA)) : 100);
                // Item 666: the aura of the bot's last `use_item food` / `use_item drink` is on it.
                case G_Eating:              return Value::Num(sBotQuestMgr->IsEating(bot) ? 1 : 0);
                case G_Drinking:            return Value::Num(sBotQuestMgr->IsDrinking(bot) ? 1 : 0);
                case G_IsMoving:            return Value::Num(bot->isMoving() ? 1 : 0);
                case G_HazardEscaping:
                {
                    BotAI* const hazardAi = dynamic_cast<BotAI*>(bot->GetAI());
                    return Value::Num(hazardAi && hazardAi->IsHazardEscaping() ? 1 : 0);
                }
                case G_HasPet:              return Value::Num(bot->GetPet() && bot->GetPet()->IsAlive() ? 1 : 0);
                case G_SelfDispellable:     return Value::Num(node.Args.empty() ? 0 : (HasDebuffOfType(bot, DispelType(uint32(EvalNumber(*node.Args[0], ctx, element)))) ? 1 : 0));
                case G_MapId:               return Value::Num(int64(bot->GetMapId()));
                case G_AoePreference:       return Value::Num(sConfigMgr->GetBoolDefault("Bot.Rotation.AoePreference", false) ? 1 : 0);
                // `role` as an element field: with no element the name answers the bot's own
                // role (`ElementField` handles the element inside `any`/`count`).
                case G_ElemRole:
                {
                    // The family's own role order: 1 tank, 2 healer, 3 damage.
                    if (sBotLfgMgr->IsPartyTank(bot))
                        return Value::Num(1);
                    if (sBotRotationMgr->IsPartyHealer(bot))
                        return Value::Num(2);
                    return Value::Num(3);
                }
                case G_CanCastWhileMoving:
                {
                    // This fork's spell attributes carry no "castable while moving" flag (the
                    // engine answers it through the spell's own cast time and channel state), so
                    // the gate reads the same fact the cast machinery does: nothing is being cast,
                    // or what is being cast is instant/channeled and so does not root the bot.
                    if (!bot->HasUnitState(UNIT_STATE_CASTING))
                        return Value::Num(1);

                    for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
                    {
                        Spell* const spell = bot->GetCurrentSpell(CurrentSpellTypes(i));
                        if (spell && spell->m_spellInfo
                            && (spell->GetCastTime() <= 0 || spell->m_spellInfo->IsChanneled()))
                            return Value::Num(1);
                    }
                    return Value::Num(0);
                }
                case G_LastCastSpellId:
                {
                    for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
                    {
                        Spell* const spell = bot->GetCurrentSpell(CurrentSpellTypes(i));
                        if (spell && spell->m_spellInfo)
                            return Value::Num(int64(spell->m_spellInfo->Id));
                    }
                    return Value::Num(0);
                }
                case G_SelfGuid:            return Value::Num(int64(bot->GetGUID().GetRawValue(0)));
                case G_SelfPosX:            return Value::Num(int64(bot->GetPositionX()));
                case G_SelfPosY:            return Value::Num(int64(bot->GetPositionY()));
                case G_SelfPosZ:            return Value::Num(int64(bot->GetPositionZ()));
                case G_Power:               return Value::Num(bot->GetPower(PowerArg(node, ctx, element)));
                case G_PowerPct:            return Value::Num(int64(bot->GetPowerPct(PowerArg(node, ctx, element))));
                case G_MaxPower:            return Value::Num(bot->GetMaxPower(PowerArg(node, ctx, element)));
                case G_Knows:               return Value::Num(node.Args.empty() ? 0 : (bot->HasSpell(uint32(EvalNumber(*node.Args[0], ctx, element))) ? 1 : 0)); // known = the base spell (the override is not learned)
                case G_Ready:
                {
                    if (node.Args.empty())
                        return Value::Num(0);

                    uint32 const spellId = uint32(EvalNumber(*node.Args[0], ctx, element));
                    SpellInfo const* const baseInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
                    if (!baseInfo)
                        return Value::Num(0);
                    // item 662: ready() asks about what the button casts now (the engine override)
                    SpellInfo const* const info = static_cast<Unit const*>(bot)->GetCastSpellInfo(baseInfo).SpellInfo;
                    if (!info)
                        return Value::Num(0);
                    // A passive override is never ready: Radiant Glory puts the passive 462048 on the
                    // Avenging Wrath 31884 button, and its absent cooldown must not read as "ready".
                    if (info->IsPassive())
                        return Value::Num(0);

                    SpellHistory* const history = bot->GetSpellHistory();
                    if (!history || !history->IsReady(info))
                        return Value::Num(0);

                    // A spell's *own* cooldown is never forgiven - it was asked about
                    // above. The *global* cooldown is the clock the swap's walk asks to
                    // have out of the way (roadmap item 232), and only for the one spell
                    // it named: with the clause set the cooldown is no obstacle, so the
                    // walk sees what *else* the rule's guard says; empty clause = the
                    // loop's rule, where a running cooldown is "not next".
                    if (history->HasGlobalCooldown(info)
                        && !(ctx.Clock.IgnoreGcd && ctx.Clock.SpellId == spellId))
                        return Value::Num(0);

                    return Value::Num(1);
                }
                // Item 1012: `affordable(id)` - the bot can pay every cost of what the button casts
                // now (the same override `ready` resolves), with its own cost modifiers counted
                // (`CalcPowerCost`: Rime's free Howling Blast, Sudden Doom's Death Coil, talents).
                // Runes are the ready runes `Spell::CheckRuneCost` counts; health must stay above
                // the cost (`Spell::CheckPower`); every other power is the plain amount. A spell
                // with no cost is affordable. `ready()` does not read the cost.
                case G_Affordable:
                {
                    if (node.Args.empty())
                        return Value::Num(0);

                    uint32 const spellId = uint32(EvalNumber(*node.Args[0], ctx, element));
                    SpellInfo const* const baseInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
                    if (!baseInfo)
                        return Value::Num(0);
                    SpellInfo const* const info = static_cast<Unit const*>(bot)->GetCastSpellInfo(baseInfo).SpellInfo;
                    if (!info || info->IsPassive())
                        return Value::Num(0);

                    for (SpellPowerCost const& cost : info->CalcPowerCost(bot, info->GetSchoolMask()))
                    {
                        if (cost.Amount <= 0)
                            continue;
                        if (cost.Power == POWER_HEALTH)
                        {
                            if (int64(bot->GetHealth()) <= cost.Amount)
                                return Value::Num(0);
                            continue;
                        }
                        if (cost.Power >= MAX_POWERS)
                            return Value::Num(0);
                        if (cost.Power == POWER_RUNES)
                        {
                            if (bot->GetClass() == CLASS_DEATH_KNIGHT
                                && int32(std::popcount(bot->GetRunesState())) < cost.Amount)
                                return Value::Num(0);
                            continue;
                        }
                        if (int32(bot->GetPower(cost.Power)) < cost.Amount)
                            return Value::Num(0);
                    }
                    return Value::Num(1);
                }
                // `has_aura(id)` is element-aware (roadmap item 266): inside a quantifier it asks
                // the element's unit (the beacon rule's "the member does not already carry it"),
                // outside one it is the bot's own aura exactly as before. `find_aura` stays
                // bot-scoped - the gathering/stack idiom reads the bot's own aura.
                case G_HasAura:
                {
                    if (node.Args.empty())
                        return Value::Num(0);
                    Unit* const holder = (element && element->Unit) ? element->Unit : bot;
                    return Value::Num(AnyAuraWith(holder, uint32(EvalNumber(*node.Args[0], ctx, element))) ? 1 : 0);
                }
                case G_FindAura:            return Value::Num(node.Args.empty() ? 0 : (AnyAuraWith(bot, uint32(EvalNumber(*node.Args[0], ctx, element))) ? 1 : 0));
                case G_AuraStacks:
                {
                    if (node.Args.empty())
                        return Value::Num(0);

                    Aura* const aura = FindAura(bot, uint32(EvalNumber(*node.Args[0], ctx, element)));
                    return Value::Num(aura ? int64(aura->GetStackAmount()) : 0);
                }
                // item 1135: `effect_value(spell, effect_index)` - the effect's amount as the bot would cast it now
                // (SpellEffectInfo::CalcValue with the bot as caster: level scaling, ScalingClass and spell modifiers);
                // 0 for an unknown spell or index.
                case G_EffectValue:
                {
                    if (node.Args.size() < 2)
                        return Value::Num(0);

                    SpellInfo const* const info = sSpellMgr->GetSpellInfo(uint32(EvalNumber(*node.Args[0], ctx, element)), DIFFICULTY_NONE);
                    int64 const index = EvalNumber(*node.Args[1], ctx, element);
                    if (!info || index < 0 || index >= int64(info->GetEffects().size()))
                        return Value::Num(0);

                    SpellEffectInfo const& effect = info->GetEffect(SpellEffIndex(index));
                    if (!effect.IsEffect())
                        return Value::Num(0);
                    return Value::Num(int64(effect.CalcValueAsInt(bot)));
                }
                case G_HasMechanic:         return Value::Num(node.Args.empty() ? 0 : (HasMechanic(bot, uint32(EvalNumber(*node.Args[0], ctx, element))) ? 1 : 0));
                case G_BuffsOnSelf:
                {
                    uint32 count = 0;
                    for (auto const& entry : bot->GetAppliedAuras())
                    {
                        SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.first, DIFFICULTY_NONE);
                        if (info && info->IsPositive())
                            ++count;
                    }
                    return Value::Num(count);
                }
                case G_EnemiesWithin:
                {
                    float const range = node.Args.empty() ? 10.0f : float(EvalNumber(*node.Args[0], ctx, element));
                    return Value::Num(ctx.Source.EnemiesWithin(bot, bot, range));
                }
                case G_Attackers:
                case G_AliveAttackers:
                case G_FightableAttackers:
                {
                    uint32 count = 0;
                    for (Unit* attacker : bot->getAttackers())
                    {
                        if (!attacker)
                            continue;
                        if (gate != G_Attackers && !attacker->IsAlive())
                            continue;
                        if (gate == G_FightableAttackers && !bot->IsValidAttackTarget(attacker))
                            continue;
                        ++count;
                    }
                    return Value::Num(count);
                }
                case G_AliveNearbyEnemies:
                {
                    std::vector<Element> units;
                    ctx.Source.CollectSet(bot, victim, Set::AliveNearbyEnemies, units);
                    return Value::Num(units.size());
                }
                case G_AttackerMaxHp:
                {
                    int64 maxHp = 0;
                    for (Unit* attacker : bot->getAttackers())
                        if (attacker && attacker->IsAlive())
                            maxHp = std::max(maxHp, int64(attacker->GetMaxHealth()));
                    return Value::Num(maxHp);
                }
                case G_EnemyWithoutMyAura:
                {
                    if (node.Args.empty())
                        return Value::Num(0);

                    uint32 const aura = uint32(EvalNumber(*node.Args[0], ctx, element));
                    // Roadmap item 344: read the search radius the rule carries. It used to be the
                    // fixed `AOE_COUNT_RANGE` set through `Set::AliveNearbyEnemies`, so an
                    // off-target DoT rule could never pick a hostile past 10 yards; the family's own
                    // `enemy_without_my_aura(id, range)` searches at its radius.
                    float const range = node.Args.size() > 1
                        ? float(EvalNumber(*node.Args[1], ctx, element)) : AOE_COUNT_RANGE;
                    return Value::Unit_(FindEnemyWithoutAura(bot, aura, range));
                }
                case G_Victim:
                case G_VictimInfo:          return Value::Unit_(ctx.UnitFor(TargetKind::Victim));
                case G_VictimHp:            return Value::Num(victim ? int64(victim->GetHealth()) : 0);
                case G_VictimMaxHp:         return Value::Num(victim ? int64(victim->GetMaxHealth()) : 0);
                case G_TargetDispellable:   return Value::Num(node.Args.empty() ? 0 : (victim && HasDebuffOfType(victim, DispelType(uint32(EvalNumber(*node.Args[0], ctx, element)))) ? 1 : 0));
                case G_InterruptibleCaster: return Value::Unit_(ctx.UnitFor(TargetKind::Interruptible));
                case G_KickTarget:
                {
                    // Voidspark's `kick_target(pvp, range)`: with the pvp flag, the nearest enemy
                    // player who can fill the healer role and is casting something interruptible
                    // (roadmap item 344, answer 1); outside pvp - and when that scan finds no one -
                    // the engine's own victim-while-interruptible pick, so PvE kicks are unchanged.
                    bool const inPvp = !node.Args.empty() && EvalNumber(*node.Args[0], ctx, element) != 0;
                    float const range = node.Args.size() > 1
                        ? float(EvalNumber(*node.Args[1], ctx, element)) : BOT_DSL_ENEMY_RANGE;
                    if (inPvp)
                        if (Unit* const healer = FindCastingEnemyHealer(bot, range))
                            return Value::Unit_(healer);
                    return Value::Unit_(ctx.UnitFor(TargetKind::Kick));
                }
                case G_UntauntedEnemy:
                {
                    // Voidspark's `untaunted_enemy(range)`: the peel pick inside the rule's radius
                    // (roadmap item 344, answer 2 - the family's own default is 30 yards).
                    float const range = node.Args.empty()
                        ? BOT_DSL_ENEMY_RANGE : float(EvalNumber(*node.Args[0], ctx, element));
                    return Value::Unit_(ctx.Source.PeelTargetFiltered(bot, range));
                }
                case G_TargetLoose:
                {
                    // Item 998: the bot's victim is alive, has a threat list, its current victim is a
                    // party member other than the bot (and not another party tank), and it carries no
                    // taunt aura of the bot's - the own-target taunt's gate.
                    if (!victim || !victim->IsAlive() || !ThreatManager::CanHaveThreatList(victim))
                        return Value::Num(0);
                    if (victim->HasAuraTypeWithCaster(SPELL_AURA_MOD_TAUNT, bot->GetGUID()))
                        return Value::Num(0);
                    return Value::Num(BotAI::LooseVictim(bot, victim) ? 1 : 0);
                }
                case G_LooseEnemies:
                {
                    // Item 998: how many threat-capable enemies of the party's fight within `range` yd
                    // of the bot have a party member other than the bot as their current victim.
                    float const range = node.Args.empty() ? 10.0f : float(EvalNumber(*node.Args[0], ctx, element));
                    int64 count = 0;
                    for (Unit* const mob : BotAI::PartyFightEnemies(bot))
                        if (ThreatManager::CanHaveThreatList(mob) && bot->IsValidAttackTarget(mob)
                            && bot->IsWithinDistInMap(mob, range) && BotAI::LooseVictim(bot, mob))
                            ++count;
                    return Value::Num(count);
                }
                case G_GroupTank:           return Value::Unit_(ctx.UnitFor(TargetKind::GroupTank));
                case G_GroupMembers:
                {
                    Group* const group = bot->GetGroup();
                    return Value::Num(group ? group->GetMembersCount() : 1);
                }
                case G_GroupLowestHpPct:
                {
                    float lowest = 101.0f;
                    if (Group* const group = bot->GetGroup())
                        for (GroupReference const& reference : group->GetMembers())
                            if (Player* const member = reference.GetSource())
                                if (member->IsAlive() && member->GetMap() == bot->GetMap())
                                    lowest = std::min(lowest, member->GetHealthPct());
                    return Value::Num(lowest > 100.0f ? 0 : int64(lowest));
                }
                case G_LowestHpOnMap:        return Value::Unit_(LowestHpOnMapUnit(node, ctx, element));
                case G_LowestHpOnMapOnline:
                {
                    Unit* const ally = LowestHpOnMapUnit(node, ctx, element);
                    return Value::Num(ally && ally->IsInWorld() ? 1 : 0);
                }
                case G_LowestHpOnMapHp:
                {
                    Unit* const ally = LowestHpOnMapUnit(node, ctx, element);
                    return Value::Num(ally ? int64(ally->GetHealth()) : 0);
                }
                case G_LowestHpOnMapMaxHp:
                {
                    Unit* const ally = LowestHpOnMapUnit(node, ctx, element);
                    return Value::Num(ally ? int64(ally->GetMaxHealth()) : 0);
                }
                case G_LowestHpOnMapHpPct:
                {
                    Unit* const ally = LowestHpOnMapUnit(node, ctx, element);
                    return Value::Num(ally ? int64(ally->GetHealthPct()) : 0);
                }
                case G_LowestHpOnMapGuid:
                {
                    Unit* const ally = LowestHpOnMapUnit(node, ctx, element);
                    return Value::Num(ally ? int64(ally->GetGUID().GetRawValue(0)) : 0);
                }
                case G_DeadMember:
                case G_DeadMemberPriority:
                {
                    // Voidspark's `dead_member(map_id)` / `dead_member_priority(map_id)` (roadmap
                    // item 344, answer 5): the map id filters the corpses (0 = any) and the priority
                    // form orders the pick tank -> healer -> the rest.
                    uint32 const mapId = node.Args.empty()
                        ? 0 : uint32(EvalNumber(*node.Args[0], ctx, element));
                    return Value::Unit_(FindDeadMember(bot, mapId, gate == G_DeadMemberPriority));
                }
                case G_DispelCandidate:
                {
                    // Voidspark's `dispel_candidate(type)` (roadmap item 344, answer 4): the
                    // argument is the core `DispelType` the rule wants; the bare call keeps the
                    // any-dispellable-debuff scan Detox's 3-type picker target needs.
                    if (node.Args.empty())
                        return Value::Unit_(ctx.UnitFor(TargetKind::DispelCandidate));
                    DispelType const type = DispelType(uint32(EvalNumber(*node.Args[0], ctx, element)));
                    return Value::Unit_(FindDispelTarget(bot, { type }));
                }
                case G_LowestManaCaster:    return Value::Unit_(ctx.UnitFor(TargetKind::LowestManaAlly));
                case G_InBattleground:      return Value::Num(bot->InBattleground() ? 1 : 0);
                case G_InArena:             return Value::Num(bot->InArena() ? 1 : 0);
                case G_UnderPlayerAttack:
                {
                    for (Unit* attacker : bot->getAttackers())
                        if (attacker && attacker->IsPlayer())
                            return Value::Num(1);
                    return Value::Num(0);
                }
                // --- the gates `native`'s rotations carry ---------------------------------------
                //
                // The five derived defaults are the *existing* engine helpers, not a rewrite: the
                // emitter writes out, per step, exactly what the retired row path decided for a
                // step with no condition row (`own_aura_up`, `weapon_imbued`, `poison_class_up`,
                // `heal_not_needed`, `dot_still_running`), so the rotation answers them with the same
                // code the rows did.
                case G_SelfLevel:     return Value::Num(bot->GetLevel());
                case G_SelfPower:     return Value::Num(bot->GetPower(bot->GetPowerType()));
                case G_OwnAuraUp:
                    return Value::Num(node.Args.empty() ? 0
                        : (bot->HasAura(uint32(EvalNumber(*node.Args[0], ctx, element))) ? 1 : 0));
                // The bot's own aura, read the way `G_TargetAuraRemaining` reads the target's:
                // 0 ms when the aura is absent, so `self_aura_remaining(id) <= N` is the
                // "refresh it before it lapses" test the emitter's `self_aura_remaining_max_ms`
                // column means.
                case G_SelfAuraRemaining:
                {
                    if (node.Args.empty())
                        return Value::Num(0);

                    Aura* const aura = FindAura(bot, uint32(EvalNumber(*node.Args[0], ctx, element)));
                    return Value::Num(aura ? int64(std::max<int32>(0, aura->GetDuration())) : 0);
                }
                case G_WeaponImbued:
                {
                    if (node.Args.empty())
                        return Value::Num(0);

                    SpellInfo const* const info = sSpellMgr->GetSpellInfo(uint32(EvalNumber(*node.Args[0], ctx, element)), DIFFICULTY_NONE);
                    if (!info)
                        return Value::Num(0);

                    WeaponEnchants const enchants = GetSpellWeaponEnchants(info);
                    uint32 found = 0;
                    char const* slot = "";
                    return Value::Num(WeaponCarriesEnchant(bot, enchants, found, slot) ? 1 : 0);
                }
                case G_PoisonClassUp:
                {
                    if (node.Args.empty())
                        return Value::Num(0);

                    SpellInfo const* const info = sSpellMgr->GetSpellInfo(uint32(EvalNumber(*node.Args[0], ctx, element)), DIFFICULTY_NONE);
                    if (!info)
                        return Value::Num(0);

                    uint32 const label = GetRoguePoisonLabel(info);
                    return Value::Num(label && GetCarriedRoguePoison(bot, label) ? 1 : 0);
                }
                case G_HealNotNeeded:
                {
                    if (node.Args.empty())
                        return Value::Num(0);

                    SpellInfo const* const info = sSpellMgr->GetSpellInfo(uint32(EvalNumber(*node.Args[0], ctx, element)), DIFFICULTY_NONE);
                    if (!info || !IsDirectHealingSpell(info))
                        return Value::Num(0);

                    return Value::Num(bot->GetHealthPct() >= DEFAULT_HEAL_HP_PCT ? 1 : 0);
                }
                case G_DotStillRunning:
                {
                    if (node.Args.empty())
                        return Value::Num(0);

                    uint32 const spellId = uint32(EvalNumber(*node.Args[0], ctx, element));
                    SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
                    Unit* const dotTarget = ctx.StepTarget ? ctx.StepTarget : victim;
                    if (!info || !dotTarget)
                        return Value::Num(0);

                    return Value::Num(IsPeriodicDamageSpell(info) && !ShouldRefreshDot(dotTarget, spellId) ? 1 : 0);
                }
                // --- target-side gates: the rule's own target (`gateTarget` in the row walker) ---
                case G_TargetAura:
                    return Value::Num(node.Args.empty() || !stepTarget
                        ? 0 : (stepTarget->HasAura(uint32(EvalNumber(*node.Args[0], ctx, element))) ? 1 : 0));
                case G_TargetAuraRemaining:
                {
                    if (node.Args.empty() || !stepTarget)
                        return Value::Num(0);

                    Aura* const aura = stepTarget->GetAura(uint32(EvalNumber(*node.Args[0], ctx, element)));
                    return Value::Num(aura ? int64(std::max<int32>(0, aura->GetDuration())) : 0);
                }
                // The same aura read as `G_TargetAuraRemaining`, answering stacks instead of ms
                // (`target_aura_stacks`).
                case G_TargetAuraStacks:
                {
                    if (node.Args.empty() || !stepTarget)
                        return Value::Num(0);

                    Aura* const aura = stepTarget->GetAura(uint32(EvalNumber(*node.Args[0], ctx, element)));
                    return Value::Num(aura ? int64(aura->GetStackAmount()) : 0);
                }
                // Item 766: a `party_member` rule's band reads the projected health, the number its
                // pick was banded on; every other rule reads the health now.
                case G_TargetHpPct:
                    if (stepTarget && ctx.PartyMemberStep && sBotHealPredict->IsEnabled())
                        return Value::Num(int64(sBotRotationMgr->ProjectedHealthPct(bot, stepTarget)));
                    return Value::Num(stepTarget ? int64(stepTarget->GetHealthPct()) : 0);
                case G_TargetProjectedHpPct:
                    return Value::Num(stepTarget ? int64(sBotRotationMgr->ProjectedHealthPct(bot, stepTarget)) : 0);
                case G_TargetIncomingPct:
                    return Value::Num(stepTarget ? IncomingPctGate(bot, stepTarget, node, ctx, element) : 0);
                case G_SelfDeadly:
                {
                    if (!sBotTimeline->PredictedDefensive())
                        return Value::Num(0);
                    BotTimeline::View const view = sBotRotationMgr->TimelineViewOf(bot);
                    if ((view.Deadly || view.DeadlyIfNoKick) && sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false)
                        && sBotTimeline->Throttle(Trinity::StringFormat("sg:{}", bot->GetGUID().GetCounter()), GameTime::GetGameTimeMS(), 500))
                        BotEvent("Debug", "timeline", "gate").Bot(bot).Str("unit", bot->GetName()).Str("gate", "self_deadly").Bool("deadly", view.Deadly)
                            .Bool("deadly_if_no_kick", view.DeadlyIfNoKick).UInt("kicked_entries", view.KickedEntries)
                            .Bool("deadly_claimed", view.DeadlyClaimed).Bool("by_ability", view.ByAbility).Bool("claimed", view.Claimed)
                            .Int("driver", view.Driver).Real("driver_alone_pct", view.DriverAlonePct).Real("lowest_pct", view.LowestPct).Emit();
                    if (view.Present && view.Deadly && !view.DeadlyClaimed)
                        sBotRotationMgr->NoteDefensiveSkippedForExternal(bot, view);
                    // A party healer has the first 500 ms of a deadly-by-ability window for an external, which lifts the
                    // projection for the bot's own defensive too; with no other healer the defensive does not wait.
                    if (view.Present && view.DeadlyClaimed && view.ByAbility && sBotTimeline->ExternalReserve())
                    {
                        uint32 const now = GameTime::GetGameTimeMS();
                        uint32 const since = sBotTimeline->NoteSince(Trinity::StringFormat("sd:{}", bot->GetGUID().GetCounter()), true, now);
                        if (now - since < 500 && sBotRotationMgr->HasOtherPartyHealer(bot))
                            return Value::Num(0);
                    }
                    else
                        sBotTimeline->NoteSince(Trinity::StringFormat("sd:{}", bot->GetGUID().GetCounter()), false, GameTime::GetGameTimeMS());
                    return Value::Num(view.Present && view.DeadlyClaimed ? 1 : 0);
                }
                case G_TargetDeadly:
                case G_TargetDeadlyByAbility:
                    return Value::Num(stepTarget ? TimelineGate(gate, stepTarget) : 0);
                case G_TargetExternalClaimed:
                    return Value::Num(stepTarget ? TimelineGate(G_ElemExternalClaimed, stepTarget) : 0);
                case G_ElemDeadly:
                case G_ElemDeadlyByAbility:
                case G_ElemExternalClaimed:
                    return Value::Num(TimelineGate(gate, element && element->Unit ? element->Unit : static_cast<Unit*>(bot)));
                case G_GroupCooldownClaimed:
                    return Value::Num(sBotRotationMgr->GroupCooldownBlocked(bot) ? 1 : 0);
                case G_DeadlyCount:
                {
                    if (!sBotTimeline->GroupCooldown())
                        return Value::Num(0);
                    uint32 const count = sBotRotationMgr->TimelineDeadlyCount(bot);
                    if (count && sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false)
                        && sBotTimeline->Throttle(Trinity::StringFormat("dc:{}", bot->GetGUID().GetCounter()), GameTime::GetGameTimeMS(), 500))
                        BotEvent("Debug", "timeline", "gate").Bot(bot).Str("gate", "deadly_count").UInt("count", count)
                            .UInt("threshold", sBotTimeline->GroupCooldownMembers()).Bool("blocked", sBotRotationMgr->GroupCooldownBlocked(bot)).Emit();
                    return Value::Num(int64(count));
                }
                case G_GroupCooldownMembers:
                    return Value::Num(sBotTimeline->GroupCooldown() ? int64(sBotTimeline->GroupCooldownMembers()) : 99);
                case G_ElemIncomingPct:
                    return Value::Num(element && element->Unit ? IncomingPctGate(bot, element->Unit, node, ctx, element) : 0);
                // Yards to the rule's own target, 0 when it has none (`min_range`).
                case G_TargetDistance: return Value::Num(stepTarget ? int64(bot->GetDistance(stepTarget)) : 0);
                case G_TargetEnemiesWithin:
                {
                    if (!stepTarget)
                        return Value::Num(0);

                    float const range = node.Args.empty() ? AOE_COUNT_RANGE : float(EvalNumber(*node.Args[0], ctx, element));
                    return Value::Num(ctx.Source.EnemiesWithin(bot, stepTarget, range));
                }
                // --- item 266: Voidspark's demanded value gates ---------------------------------
                case G_CdRemaining:
                {
                    if (node.Args.empty())
                        return Value::Num(0);
                    SpellInfo const* const info = sSpellMgr->GetSpellInfo(uint32(EvalNumber(*node.Args[0], ctx, element)), DIFFICULTY_NONE);
                    SpellHistory* const history = bot->GetSpellHistory();
                    return Value::Num((info && history) ? std::max<int32>(0, history->GetRemainingCooldown(info).count()) : 0);
                }
                case G_Charges:
                {
                    if (node.Args.empty())
                        return Value::Num(0);
                    SpellInfo const* const info = sSpellMgr->GetSpellInfo(uint32(EvalNumber(*node.Args[0], ctx, element)), DIFFICULTY_NONE);
                    return Value::Num(info ? bot->GetSpellHistory()->GetCharges(info->ChargeCategoryId) : 0);
                }
                case G_FindPetAura:
                {
                    Pet* const pet = bot->GetPet();
                    if (!pet || node.Args.empty())
                        return Value::Num(0);
                    return Value::Num(AnyAuraWith(pet, uint32(EvalNumber(*node.Args[0], ctx, element))) ? 1 : 0);
                }
                case G_PetAuraRemaining:
                {
                    Pet* const pet = bot->GetPet();
                    if (!pet || node.Args.empty())
                        return Value::Num(0);
                    Aura* const aura = pet->GetAura(uint32(EvalNumber(*node.Args[0], ctx, element)));
                    return Value::Num(aura ? int64(std::max<int32>(0, aura->GetDuration())) : 0);
                }
                case G_PetHasSpell:
                {
                    if (node.Args.empty())
                        return Value::Num(0);
                    Pet* const pet = bot->GetPet();
                    return Value::Num(pet && pet->HasSpell(uint32(EvalNumber(*node.Args[0], ctx, element))) ? 1 : 0);
                }
                case G_PetIsSummonOf:
                {
                    // The bot's pet has the creature entry the summon spell's SUMMON_PET effect
                    // makes: the entry is set in Pet::Create, unlike the spellbook that
                    // Pet::LoadPetFromDB fills asynchronously. Alive/loading state is ignored on
                    // purpose: Spell::EffectSummonPet refuses to re-summon over a same-entry pet.
                    if (node.Args.empty())
                        return Value::Num(0);
                    Pet* const pet = bot->GetPet();
                    SpellInfo const* const summon = pet ? sSpellMgr->GetSpellInfo(uint32(EvalNumber(*node.Args[0], ctx, element)), DIFFICULTY_NONE) : nullptr;
                    if (!summon)
                        return Value::Num(0);
                    for (SpellEffectInfo const& effect : summon->GetEffects())
                        if (effect.IsEffect(SPELL_EFFECT_SUMMON_PET))
                            return Value::Num(effect.MiscValue != 0 && pet->GetEntry() == uint32(effect.MiscValue) ? 1 : 0);
                    return Value::Num(0);
                }
                case G_PetCanBloodlust:
                {
                    Pet* const pet = bot->GetPet();
                    return Value::Num(pet && pet->HasSpell(264667) ? 1 : 0);
                }
                case G_PetGuid:             return Value::Unit_(bot->GetPet());
                case G_PetHpPct:
                {
                    Pet* const pet = bot->GetPet();
                    return Value::Num((pet && pet->GetMaxHealth() > 0) ? int64(pet->GetHealthPct()) : 0);
                }
                case G_GroupHasMechanic:
                {
                    if (node.Args.empty())
                        return Value::Num(0);
                    uint32 const mechanic = uint32(EvalNumber(*node.Args[0], ctx, element));
                    if (Group* const group = bot->GetGroup())
                        for (GroupReference const& reference : group->GetMembers())
                            if (Player* const member = reference.GetSource())
                                if (member->IsAlive() && member->GetMap() == bot->GetMap() && HasMechanic(member, mechanic))
                                    return Value::Num(1);
                    return Value::Num(0);
                }
                case G_GroupTankGuid:
                {
                    Unit* const tank = ctx.UnitFor(TargetKind::GroupTank);
                    return Value::Num(tank ? int64(tank->GetGUID().GetRawValue(0)) : 0);
                }
                case G_GroupTankHp:
                {
                    Unit* const tank = ctx.UnitFor(TargetKind::GroupTank);
                    return Value::Num(tank ? int64(tank->GetHealth()) : 0);
                }
                case G_GroupTankMaxHp:
                {
                    Unit* const tank = ctx.UnitFor(TargetKind::GroupTank);
                    return Value::Num(tank ? int64(tank->GetMaxHealth()) : 0);
                }
                case G_InterruptibleCasterGuid:
                {
                    Unit* const caster = ctx.UnitFor(TargetKind::Interruptible);
                    return Value::Num(caster ? int64(caster->GetGUID().GetRawValue(0)) : 0);
                }
                // `is_casting` as an element field: with no element the name answers the bot's
                // own cast state (`ElementField` on the element unit inside `any`/`count`).
                case G_ElemIsCasting:
                    return Value::Num((bot->GetCurrentSpell(CURRENT_GENERIC_SPELL)
                        || bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL)
                        || bot->HasUnitState(UNIT_STATE_CASTING)) ? 1 : 0);
                case G_IsInInstance:
                    return Value::Num(bot->GetMap() && bot->GetMap()->Instanceable() ? 1 : 0);
                case G_LowestHpOnMapRole:
                {
                    Unit* const ally = LowestHpOnMapUnit(node, ctx, element);
                    if (!ally)
                        return Value::Num(0);
                    // `LowestHpOnMapFiltered` only ever returns a party member.
                    Player* const member = static_cast<Player*>(ally);
                    if (sBotLfgMgr->IsPartyTank(member))
                        return Value::Num(1);
                    if (sBotRotationMgr->IsPartyHealer(member))
                        return Value::Num(2);
                    return Value::Num(3);
                }
                case G_LowestManaCasterHp:
                {
                    Unit* const caster = ctx.UnitFor(TargetKind::LowestManaAlly);
                    return Value::Num(caster ? int64(caster->GetHealth()) : 0);
                }
                case G_LowestManaCasterGuid:
                {
                    Unit* const caster = ctx.UnitFor(TargetKind::LowestManaAlly);
                    return Value::Num(caster ? int64(caster->GetGUID().GetRawValue(0)) : 0);
                }
                case G_LowestManaCasterMana:
                {
                    Unit* const caster = ctx.UnitFor(TargetKind::LowestManaAlly);
                    return Value::Num(caster ? int64(caster->GetPower(POWER_MANA)) : 0);
                }
                case G_LowestManaCasterMaxMana:
                {
                    Unit* const caster = ctx.UnitFor(TargetKind::LowestManaAlly);
                    return Value::Num(caster ? int64(caster->GetMaxPower(POWER_MANA)) : 0);
                }
                case G_MeleeAttackersWithin:
                {
                    float const range = node.Args.empty() ? 0.0f : float(EvalNumber(*node.Args[0], ctx, element));
                    uint32 count = 0;
                    for (Unit* attacker : bot->getAttackers())
                    {
                        if (!attacker || !attacker->IsAlive())
                            continue;
                        if (!bot->IsValidAttackTarget(attacker))
                            continue;
                        if (bot->GetDistance(attacker) > range)
                            continue;
                        ++count;
                    }
                    return Value::Num(count);
                }
                case G_Movement:
                {
                    int64 mask = 0;
                    if (bot->isMoving())  mask |= 1;
                    if (bot->IsMounted()) mask |= 2;
                    if (bot->IsFlying())  mask |= 4;
                    if (bot->IsInWater()) mask |= 8;
                    if (bot->IsInFlight()) mask |= 16;
                    return Value::Num(mask);
                }
                case G_MovementIsMounted:   return Value::Num(bot->IsMounted() ? 1 : 0);
                case G_Resting:             return Value::Num(sBotQuestMgr->IsResting(bot) ? 1 : 0);
                case G_ReadyForCombat:      return Value::Num(sBotRotationMgr->IsReadyForCombat(bot, ctx.Source) ? 1 : 0);
                case G_FirstGather:         return Value::Num(sBotDungeonMgr->IsFirstGather(bot) ? 1 : 0);
                case G_Carries:
                {
                    if (node.Args.empty())
                        return Value::Num(0);
                    uint32 const category = uint32(EvalNumber(*node.Args[0], ctx, element));
                    if (category >= uint32(BotConsumables::Category::Count))
                        return Value::Num(0);
                    return Value::Num(BotConsumables::Count(bot, BotConsumables::Category(category)));
                }
                case G_MovementIsFlying:    return Value::Num(bot->IsFlying() ? 1 : 0);
                case G_VictimInfoX:         return Value::Num(victim ? int64(victim->GetPositionX()) : 0);
                case G_VictimInfoY:         return Value::Num(victim ? int64(victim->GetPositionY()) : 0);
                case G_VictimInfoZ:         return Value::Num(victim ? int64(victim->GetPositionZ()) : 0);
                case G_KickTargetGuid:
                {
                    Unit* const target = ctx.UnitFor(TargetKind::Kick);
                    return Value::Num(target ? int64(target->GetGUID().GetRawValue(0)) : 0);
                }
                case G_HamstringTarget:     return Value::Unit_(HamstringTarget(ctx));
                case G_HamstringTargetHp:
                {
                    Unit* const target = HamstringTarget(ctx);
                    return Value::Num(target ? int64(target->GetHealth()) : 0);
                }
                case G_LowestFriend:        return Value::Unit_(FindLowestFriendOrSelf(bot));
                case G_LowestFriendGuid:    return Value::Num(int64(FindLowestFriendOrSelf(bot)->GetGUID().GetRawValue(0)));
                case G_LowestFriendHpPct:   return Value::Num(int64(FindLowestFriendOrSelf(bot)->GetHealthPct()));
                case G_LowestFriendValid:   return Value::Num(1);
                case G_CcTarget:            return Value::Unit_(FindCcTarget(bot));
                case G_PrescienceTarget:
                {
                    Unit* const dps = FindPrescienceTarget(bot);
                    return Value::Unit_(dps ? dps : ctx.UnitFor(TargetKind::GroupTank));
                }
                case G_HammerOfJusticeTarget:
                {
                    Unit* const caster = ctx.UnitFor(TargetKind::Interruptible);
                    return Value::Unit_(caster ? caster : ctx.UnitFor(TargetKind::Attacker));
                }
                case G_DispelTarget:        return Value::Unit_(FindDispelTarget(bot, { DISPEL_MAGIC, DISPEL_CURSE, DISPEL_POISON }));
                case G_DispelCurse:         return Value::Unit_(FindDispelTarget(bot, { DISPEL_CURSE }));
                case G_DispelCursePoison:   return Value::Unit_(FindDispelTarget(bot, { DISPEL_CURSE, DISPEL_POISON }));
                case G_DispelDiseasePoison: return Value::Unit_(FindDispelTarget(bot, { DISPEL_DISEASE, DISPEL_POISON }));
                case G_DispelDiseasePoisonMagic: return Value::Unit_(FindDispelTarget(bot, { DISPEL_DISEASE, DISPEL_POISON, DISPEL_MAGIC }));
                case G_DispelMagicCurse:    return Value::Unit_(FindDispelTarget(bot, { DISPEL_MAGIC, DISPEL_CURSE }));
                case G_DispelMagicDiseasePoison: return Value::Unit_(FindDispelTarget(bot, { DISPEL_MAGIC, DISPEL_DISEASE, DISPEL_POISON }));
                case G_DispelMagicPoison:   return Value::Unit_(FindDispelTarget(bot, { DISPEL_MAGIC, DISPEL_POISON }));
                // `max_hp` overload: with no element it is the bot's own (the element's is
                // `ElementField`, which `Evaluate` reaches first inside `any`/`count`).
                case G_ElemMaxHp:           return Value::Num(int64(bot->GetMaxHealth()));
                case G_ElemDispellable:
                {
                    if (node.Args.empty())
                        return Value::Num(0);
                    uint32 const type = uint32(EvalNumber(*node.Args[0], ctx, element));
                    if (element && element->Aura)
                    {
                        SpellInfo const* const info = element->Aura->GetSpellInfo();
                        return Value::Num(info && !info->IsPositive() && uint32(info->Dispel) == type && !DoNotDispelAuras.count(info->Id) ? 1 : 0);
                    }
                    Unit* const holder = (element && element->Unit) ? element->Unit : bot;
                    return Value::Num(HasDebuffOfType(holder, DispelType(type)) ? 1 : 0);
                }
                default:
                    return Value::Num(0);
            }
        }

        Value Evaluate(Expr const& node, Context& ctx, Element const* element)
        {
            switch (node.Type)
            {
                case Expr::Kind::Number:
                case Expr::Kind::Symbol:
                    return Value::Num(node.Number);
                // A derived spell atom (`ready(taunt)`, `knows(taunt)`): the id is the bot's, so
                // it is resolved here, through the same one resolver the cast path uses. The
                // resolution is cached per bot (one ability-store walk per bot, not one per gate),
                // so this is a map lookup in the steady state.
                case Expr::Kind::Derived:
                    return Value::Num(sBotRotationMgr->ResolveDerivedSpellId(ctx.Bot, node.Derived));
                case Expr::Kind::Gate:
                {
                    GateId const gate = GateId(node.Gate);
                    if (element && gate >= G_ElemHp && gate <= G_ElemLevelDiff && node.Args.empty())
                        return ElementField(gate, *element, ctx);

                    return GateValue(gate, node, ctx, element);
                }
                case Expr::Kind::Not:
                    return Value::Num(EvalTruth(*node.Args[0], ctx, element) ? 0 : 1);
                case Expr::Kind::Or:
                    return Value::Num((EvalTruth(*node.Args[0], ctx, element) || EvalTruth(*node.Args[1], ctx, element)) ? 1 : 0);
                case Expr::Kind::And:
                    return Value::Num((EvalTruth(*node.Args[0], ctx, element) && EvalTruth(*node.Args[1], ctx, element)) ? 1 : 0);
                case Expr::Kind::Ternary:
                    return EvalTruth(*node.Args[0], ctx, element)
                        ? Evaluate(*node.Args[1], ctx, element)
                        : Evaluate(*node.Args[2], ctx, element);
                case Expr::Kind::Cmp:
                {
                    int64 const left = EvalNumber(*node.Args[0], ctx, element);
                    int64 right = EvalNumber(*node.Args[1], ctx, element);
                    // Item 266's solo clamp: `WoundedFriendCount`'s ungrouped branch caps a
                    // `hp_pct <= N` threshold at the 45% survival floor. Restricted to that exact
                    // shape (a `<=` against the element's `hp_pct`), so an unrelated comparison in
                    // the same element expression is untouched.
                    if (ctx.SoloWoundedClamp && node.Op == OpLe && element && node.Args.size() == 2
                        && node.Args[0]->Type == Expr::Kind::Gate && node.Args[0]->Gate == G_ElemHpPct
                        && node.Args[1]->Type == Expr::Kind::Number
                        && right > BOT_DSL_SOLO_WOUNDED_CLAMP_PCT)
                        right = BOT_DSL_SOLO_WOUNDED_CLAMP_PCT;
                    switch (node.Op)
                    {
                        case OpLt: return Value::Num(left < right ? 1 : 0);
                        case OpLe: return Value::Num(left <= right ? 1 : 0);
                        case OpGt: return Value::Num(left > right ? 1 : 0);
                        case OpGe: return Value::Num(left >= right ? 1 : 0);
                        case OpEq: return Value::Num(left == right ? 1 : 0);
                        default:   return Value::Num(left != right ? 1 : 0);
                    }
                }
                case Expr::Kind::Add:
                    return Value::Num(EvalNumber(*node.Args[0], ctx, element) + EvalNumber(*node.Args[1], ctx, element));
                case Expr::Kind::Sub:
                    return Value::Num(EvalNumber(*node.Args[0], ctx, element) - EvalNumber(*node.Args[1], ctx, element));
                case Expr::Kind::Mul:
                    return Value::Num(EvalNumber(*node.Args[0], ctx, element) * EvalNumber(*node.Args[1], ctx, element));
                case Expr::Kind::Div:
                {
                    int64 const divisor = EvalNumber(*node.Args[1], ctx, element);
                    return Value::Num(divisor == 0 ? 0 : EvalNumber(*node.Args[0], ctx, element) / divisor);
                }
                case Expr::Kind::Nearest:
                case Expr::Kind::LowestHp:
                case Expr::Kind::Edge:
                    return Value::Unit_(Rank(node, ctx));
                case Expr::Kind::Any:
                case Expr::Kind::Count:
                case Expr::Kind::First:
                {
                    std::vector<Element> elements;
                    ctx.Source.CollectSet(ctx.Bot, ctx.Victim, Set(node.Args[0]->Number), elements);

                    // Item 266: the `party_members` quantifier arms the solo clamp when the bot is
                    // ungrouped (the set then collects the bot alone) and restores it afterwards.
                    bool const saved = ctx.SoloWoundedClamp;
                    ctx.SoloWoundedClamp = Set(node.Args[0]->Number) == Set::PartyMembers && !ctx.Bot->GetGroup();

                    int64 count = 0;
                    for (Element const& candidate : elements)
                        if (EvalTruth(*node.Args[1], ctx, &candidate))
                        {
                            if (node.Type == Expr::Kind::First)
                            {
                                ctx.SoloWoundedClamp = saved;
                                return Value::Unit_(candidate.Unit);
                            }
                            ++count;
                        }

                    ctx.SoloWoundedClamp = saved;

                    if (node.Type == Expr::Kind::First)
                        return Value::Unit_(nullptr);
                    return Value::Num(node.Type == Expr::Kind::Any ? (count ? 1 : 0) : count);
                }
            }

            return Value::Num(0);
        }

        // Item 810: a target block's ranking over the matching elements of a set. `nearest` and `lowest_hp`
        // are the smallest distance / health; `edge` takes the candidates within `Bot.Target.EdgeWindow`
        // yd of the nearest one and keeps the one with the fewest neighbours (`pack`), then the nearest -
        // so a pack is peeled from its edge instead of opened at its centre.
        Unit* Rank(Expr const& node, Context& ctx)
        {
            std::vector<Element> elements;
            ctx.Source.CollectSet(ctx.Bot, ctx.Victim, Set(node.Args[0]->Number), elements);

            struct Candidate { Unit* Unit; float Distance; };
            std::vector<Candidate> matching;
            for (Element const& candidate : elements)
                if (candidate.Unit && EvalTruth(*node.Args[1], ctx, &candidate))
                    matching.push_back({ candidate.Unit, ctx.Bot->GetDistance(candidate.Unit) });
            if (matching.empty())
                return nullptr;

            auto const nearest = std::min_element(matching.begin(), matching.end(),
                [](Candidate const& a, Candidate const& b) { return a.Distance < b.Distance; });
            if (node.Type == Expr::Kind::Nearest)
                return nearest->Unit;

            if (node.Type == Expr::Kind::LowestHp)
                return std::min_element(matching.begin(), matching.end(), [](Candidate const& a, Candidate const& b)
                {
                    return a.Unit->GetHealth() != b.Unit->GetHealth() ? a.Unit->GetHealth() < b.Unit->GetHealth()
                        : a.Distance < b.Distance;
                })->Unit;

            float const window = nearest->Distance + std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Target.EdgeWindow", 15.0f));
            Unit* best = nullptr;
            int64 bestPack = 0;
            float bestDistance = 0.0f;
            for (Candidate const& candidate : matching)
            {
                if (candidate.Distance > window)
                    continue;
                int64 const pack = ctx.Source.ElementFactOf(ctx.Bot, candidate.Unit, ElementFact::Pack);
                if (!best || pack < bestPack || (pack == bestPack && candidate.Distance < bestDistance))
                {
                    best = candidate.Unit;
                    bestPack = pack;
                    bestDistance = candidate.Distance;
                }
            }
            return best;
        }
    }

    // The generic `at <pointer-gate>` / `at first(...)` target resolver (roadmap item 266): the
    // expression's `Value::Unit_`. Reuses the evaluator's pointer-gate cases verbatim.
    Unit* ResolveUnitGate(Expr const& node, Context& ctx)
    {
        return Evaluate(node, ctx, nullptr).UnitPtr;
    }

    /// Item 995: whether a target expression picks its member on the element field `incoming_pct`
    /// (`first(party_members, incoming_pct(...) >= N)`): such a rule heals like a `party_member` one.
    bool TargetPicksOnIncoming(Expr const& node)
    {
        if (node.Type == Expr::Kind::Gate && (node.Gate == G_ElemIncomingPct || node.Gate == G_ElemDeadly
            || node.Gate == G_ElemDeadlyByAbility || node.Gate == G_ElemExternalClaimed))
            return true;
        for (Expr const* const arg : node.Args)
            if (TargetPicksOnIncoming(*arg))
                return true;
        return false;
    }

    /// The `party_member` band a rule's own guard names (`target_hp_pct <= N`): the same number
    /// the row engine hands `ResolvePartyHealTarget` as `condition.TargetHpMax`. Without it the
    /// candidate list would be filtered *after* the pick instead of before it, and a healer would
    /// aim at the lowest member rather than at the lowest member below its band.
    void FindHealBand(Expr const& node, uint8& band)
    {
        if (node.Type == Expr::Kind::Cmp && node.Op == OpLe && node.Args.size() == 2
            && node.Args[0]->Type == Expr::Kind::Gate
            && (node.Args[0]->Gate == G_TargetHpPct || node.Args[0]->Gate == G_TargetProjectedHpPct)
            && node.Args[1]->Type == Expr::Kind::Number)
        {
            band = uint8(std::min<int64>(100, std::max<int64>(0, node.Args[1]->Number)));
            return;
        }

        for (Expr const* const arg : node.Args)
            FindHealBand(*arg, band);
    }

    bool Program::Match(Rule const& rule, Context& ctx)
    {
        return rule.Guard && EvalTruth(*rule.Guard, ctx, nullptr);
    }
}

namespace
{
    // Roadmap item 669: the one line of `bot_rotations_dsl/_shared/ready.dsl`, the compiler's default
    // `ready` column - the engine's fallback for a row whose own condition is empty or refused.
    constexpr char const READY_DEFAULT[] = "self_hp_pct >= 80 and self_mana_pct >= 95";
}

BotRotationMgr* BotRotationMgr::instance()
{
    static BotRotationMgr instance;
    return &instance;
}

void BotRotationMgr::Load()
{
    if (_loaded)
        return;
    _loaded = true;

    // Roadmap item 669: the compiled default `ready` condition (`bot_rotations_dsl/_shared/ready.dsl`),
    // the fallback of a row whose own `ready` is empty or does not parse.
    {
        std::string error;
        if (!BotRotationDsl::Parse(Trinity::StringFormat("when {} -> noop", READY_DEFAULT), _defaultReady, error))
        {
            BotEvent("Debug", "startup", "rotation_rows").By("framework").Str("problem", "default_ready_does_not_parse").Str("condition", READY_DEFAULT)
                .Str("error", error).Emit();
        }
    }

    CharacterDatabasePreparedStatement* specStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ROTATION_SPEC);
    if (PreparedQueryResult specResult = CharacterDatabase.Query(specStmt))
    {
        do
        {
            Field* f = specResult->Fetch();
            _classDefaultSpec[f[0].GetUInt8()] = f[1].GetUInt32();
        } while (specResult->NextRow());
    }

    // Item 769: `bot_dispel_skip`, the harmful auras the dispel gates and the cast guard never dispel.
    {
        BotRotationDsl::DoNotDispelAuras.clear();
        if (PreparedQueryResult skipResult = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DISPEL_SKIP)))
            do
                BotRotationDsl::DoNotDispelAuras.insert(skipResult->Fetch()[0].GetUInt32());
            while (skipResult->NextRow());
        TC_LOG_INFO("server.loading", ">> Loaded {} bot_dispel_skip rows", BotRotationDsl::DoNotDispelAuras.size());
        BotEvent("Debug", "startup", "dispel_skip").By("framework").UInt("rows", uint32(BotRotationDsl::DoNotDispelAuras.size())).Emit();
    }

    // The strategies and their rotations (roadmap item 267): `bot_rotation_strategies` carries one
    // **policy** row per strategy (`spec_id = 0`) and one **rotation** row per (strategy, spec),
    // the rotation being the DSL text `BotRotationDsl` parses here - once, at load.
    uint32 dslRotations = 0;
    uint32 dslRules = 0;
    uint32 refusedRotations = 0;
    std::set<std::string> policySeen;

    CharacterDatabasePreparedStatement* strategyStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ROTATION_STRATEGIES);
    if (PreparedQueryResult strategyResult = CharacterDatabase.Query(strategyStmt))
    {
        // `ORDER BY name, spec_id` puts each strategy's policy row first, so a rotation row never
        // creates a strategy the policy is then missing from.
        do
        {
            Field* f = strategyResult->Fetch();
            std::string const name = f[0].GetString();
            if (name.empty())
                continue;

            uint32 const specId = f[1].GetUInt32();

            BotStrategy& strategy = _strategies[name];
            if (strategy.Name.empty())
            {
                strategy.Name = name;
                _strategyOrder.push_back(name);
            }

            // The policy is the strategy's own row (`spec_id = 0`): a strategy is described once,
            // not once per spec, and the columns are the ones `bot_rotation_strategies` carries.
            if (specId == 0)
            {
                if (!f[3].IsNull())
                    strategy.Policy.ThreatCeiling = f[3].GetFloat();
                if (!f[4].IsNull())
                    strategy.Policy.ThreatCeilingAoe = f[4].GetFloat();
                strategy.Policy.HoldTankSwing = f[5].GetUInt8() != 0;
                if (!f[6].IsNull())
                    strategy.Policy.WaitForAttackMs = int32(f[6].GetInt32());
                strategy.Policy.OutOfMeleeRotation = f[7].GetUInt8() != 0;
                policySeen.insert(name);
            }

            if (!f[8].IsNull())
            {
                std::string const posture = f[8].GetString();
                if (posture == "melee")
                    strategy.RangedPostureBySpec[specId] = false;
                else if (posture == "ranged")
                    strategy.RangedPostureBySpec[specId] = true;
                else
                {
                    BotEvent("Debug", "startup", "rotation_rows").By("framework").Str("problem", "bad_posture").Str("strategy", name).UInt("spec", specId)
                        .Str("posture", posture).Emit();
                }
            }

            // Item 1135: the row's `posture_from` - the spell its `posture` waits for (NULL: the posture holds always).
            if (!f[9].IsNull())
            {
                uint32 const postureFrom = f[9].GetUInt32();
                if (postureFrom && sSpellMgr->GetSpellInfo(postureFrom, DIFFICULTY_NONE))
                    strategy.PostureFromBySpec[specId] = postureFrom;
                else
                {
                    BotEvent("Debug", "startup", "rotation_rows").By("framework").Str("problem", "bad_posture_from").Str("strategy", name).UInt("spec", specId)
                        .UInt("posture_from", postureFrom).Emit();
                }
            }

            // Roadmap item 669: the row's `ready` condition, parsed once as one rule (`when <ready> ->
            // noop`). Every row keeps one - the policy row (spec 0) is the spec's fallback - and a row
            // whose text is empty or does not parse is named and plays the compiled default instead.
            {
                std::string const readyText = f[10].IsNull() ? std::string() : f[10].GetString();
                BotRotationDsl::Program ready;
                std::string error = readyText.empty() ? std::string("the column is empty") : std::string();
                if (error.empty() && BotRotationDsl::Parse(Trinity::StringFormat("when {} -> noop", readyText), ready, error)
                    && ready.Rules().size() == 1)
                    strategy.ReadyBySpec[specId] = std::move(ready);
                else
                {
                    BotEvent("Debug", "startup", "rotation_rows").By("framework").Str("problem", "ready_refused").Str("strategy", name).UInt("spec", specId)
                        .Str("ready", readyText).Str("error", error.empty() ? std::string("not one condition") : error).Str("default", READY_DEFAULT).Emit();
                    BotRotationDsl::Program fallback;
                    std::string ignored;
                    if (BotRotationDsl::Parse(Trinity::StringFormat("when {} -> noop", READY_DEFAULT), fallback, ignored))
                        strategy.ReadyBySpec[specId] = std::move(fallback);
                }
            }

            // The rotation text is parsed first: a policy row's rotation is its own comment block
            // (the compiler keeps a file's `#` lines), so whether a row *carries a rotation* is
            // `program.Empty()`, not "the text is empty".
            BotRotationDsl::Program program;
            std::string const rotation = f[11].GetString();
            if (!rotation.empty())
            {
                std::string error;
                if (!BotRotationDsl::Parse(rotation, program, error))
                {
                    // All-or-nothing per rotation: the line is named, the strategy and the spec are
                    // named, and the rotation is not played at all. A rule the evaluator cannot read
                    // is never a rule that silently reads false.
                    BotEvent("Debug", "startup", "rotation_rows").By("framework").Str("problem", "rotation_refused").Str("strategy", name).UInt("spec", specId)
                        .Str("error", error).Emit();
                    ++refusedRotations;
                    continue;
                }
            }

            if (specId == 0)
            {
                if (program.Empty())
                    continue;   // the policy row: comments and no rule

                BotEvent("Debug", "startup", "rotation_rows").By("framework").Str("problem", "policy_row_has_rotation").Str("strategy", name).Emit();
                ++refusedRotations;
                continue;
            }

            // A rotation with no rules is a **policy-only row**, not a refusal: `native`'s baseline
            // 100012 carries a header and zero rules (`bot_rotations_dsl/native/100012_*.dsl`),
            // and that empty rotation is the truth about that spec. The row contributes nothing
            // here, so the spec keeps walking the resolution chain (its own strategy's spec 0
            // policy, then the fallback) instead of being served an empty rotation - the difference
            // between "no rotation of its own" and "no rotation at all".
            if (program.Empty())
            {
                BotEvent("Debug", "startup", "rotation_rows").By("framework").Str("problem", "no_rule").Str("strategy", name).UInt("spec", specId).Emit();
                continue;
            }

            // The rotation's own spell list, in the shape every other consumer already reads
            // (`HasSpec`, the healer guard): the DSL is the executable rotation,
            // the list is the spells it can cast.
            std::vector<uint32> spellIds;
            program.CollectSpellIds(spellIds);

            std::vector<BotRotationStep>& steps = strategy.StepsBySpec[specId];
            steps.clear();
            for (uint32 spellId : spellIds)
            {
                BotRotationStep step;
                step.SpellId = spellId;
                steps.push_back(step);
            }

            dslRules += uint32(program.Rules().size());
            ++dslRotations;
            strategy.DslBySpec[specId] = std::move(program);
        } while (strategyResult->NextRow());
    }

    for (auto const& strategyEntry : _strategies)
        if (policySeen.find(strategyEntry.first) == policySeen.end())
        {
            BotEvent("Debug", "startup", "rotation_rows").By("framework").Str("problem", "no_policy_row").Str("strategy", strategyEntry.first).Emit();
        }

    // The config default, resolved against what is loaded: a name `bot_rotation_strategies`
    // does not carry (the table is empty, a typo, an older data set) falls back to
    // the first strategy rather than leaving every bot without a rotation.
    std::string configured = sConfigMgr->GetStringDefault("Bot.Rotation.Strategy", "native");
    TrimLowerInPlace(configured);
    if (!configured.empty() && _strategies.find(configured) != _strategies.end())
        _defaultStrategy = configured;
    else if (!_strategyOrder.empty())
        _defaultStrategy = _strategyOrder.front();

    // One line per strategy: what the strategy is, and how much of it there is.
    // The policy is printed verbatim because it is what the two strategies are
    // A/B'd on, and the rotation sizes are what says a strategy is not a stub.
    for (std::string const& name : _strategyOrder)
    {
        BotStrategy const& strategy = _strategies[name];
        uint32 const specs = uint32(strategy.StepsBySpec.size());
        uint32 const rows = [&strategy]
        {
            uint32 count = 0;
            for (auto const& specEntry : strategy.StepsBySpec)
                count += uint32(specEntry.second.size());
            return count;
        }();

        BotEvent("Debug", "startup", "rotation_strategy").By("framework").Str("strategy", name).Bool("config_default", name == _defaultStrategy)
            .UInt("steps", rows).UInt("specs", specs).Str("policy", DescribeStrategyPolicy(strategy.Policy)).Emit();
    }

    uint32 rotationCount = 0;
    uint32 stepCount = 0;
    for (auto const& strategyEntry : _strategies)
        for (auto const& specEntry : strategyEntry.second.StepsBySpec)
        {
            ++rotationCount;
            stepCount += uint32(specEntry.second.size());
        }

    BotEvent("Debug", "startup", "rotation_manager").By("framework").UInt("strategies", _strategies.size()).UInt("spec_rotations", rotationCount)
        .UInt("steps", stepCount).UInt("class_defaults", _classDefaultSpec.size()).UInt("dsl_rotations", dslRotations)
        .UInt("dsl_rules", dslRules).UInt("refused", refusedRotations).Str("default_strategy", _defaultStrategy).Emit();

    // The role -> spec map is derived from `ChrSpecialization.db2` + the class
    // defaults + the compiled rotations (roadmap item 94), so print it once: a
    // role a class cannot fill has no entry by construction, and which spec a tie
    // picked (priest healer, warrior damage) is otherwise only visible per bot,
    // per assignment, at runtime.
    std::string roleMap;
    for (uint32 charClass = 1; charClass < MAX_CLASSES; ++charClass)
    {
        std::string perClass;
        for (uint8 lfgRole : { uint8(lfg::PLAYER_ROLE_TANK), uint8(lfg::PLAYER_ROLE_HEALER), uint8(lfg::PLAYER_ROLE_DAMAGE) })
        {
            uint32 const specId = GetRoleSpec(uint8(charClass), lfgRole);
            if (!specId)
                continue;

            if (!perClass.empty())
                perClass.append("|");
            perClass.append(Trinity::StringFormat("{}->{}", lfg::GetRolesString(lfgRole), GetSpecName(specId)));
        }

        if (perClass.empty())
            continue;

        if (!roleMap.empty())
            roleMap.append(", ");
        roleMap.append(Trinity::StringFormat("{}:{}", charClass, perClass));
    }

    BotEvent("Debug", "startup", "role_spec_map").By("framework").Str("map", roleMap).Emit();

    // Roadmap item 228: a spec `GetRoleSpec` can seat as the party's healer but
    // whose rotation carries no heal rule is a healer that does nothing. The live
    // case was a holy paladin whose rotation was a stale clone (the compiler emits
    // it, so a stack that imported an older `rotations.sql` had the SBA damage
    // buttons and none of the heals): it is seated, follows the party and casts
    // no heal all run, which nothing else in the log names - the healer's own
    // "heals nothing: ..." line is only reached from a rule that exists. One line
    // per offending spec, at load, so the hole is loud before a run depends on
    // it. A class that cannot fill the healer role at all has no spec here to warn
    // about (`GetRoleSpec` returns 0 for it by construction).
    for (uint32 charClass = 1; charClass < MAX_CLASSES; ++charClass)
    {
        uint32 const specId = GetRoleSpec(uint8(charClass), uint8(lfg::PLAYER_ROLE_HEALER));
        if (!specId)
            continue;

        BotStrategy const* const owner = FindRotationStrategy(specId);
        if (!owner)
            continue;

        auto const rotation = owner->StepsBySpec.find(specId);
        BotRotationDsl::Program const* const program = owner->DslFor(specId);
        if (program && RotationHasHeal(*program))
            continue;

        BotEvent("Debug", "startup", "rotation_rows").By("framework").Str("problem", "healer_without_heal_rule").Str("spec_name", GetSpecName(specId))
            .UInt("class", charClass).UInt("spec", specId).Str("rotation", owner->Name)
            .UInt("steps", rotation == owner->StepsBySpec.end() ? 0 : uint32(rotation->second.size())).Emit();
    }
}

BotRotationState* BotRotationMgr::FindState(Player const* bot)
{
    if (!bot)
        return nullptr;

    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    return ai ? &ai->RotationState() : nullptr;
}

BotRotationState& BotRotationMgr::StateFor(Player const* bot)
{
    if (BotRotationState* const state = FindState(bot))
        return *state;

    // Never reached on the tick path (`UpdateBot` is called from `BotAI::UpdateAI` only); a
    // caller without a `BotAI` (a generated bot before its AI is attached, a charmed bot) gets a
    // state that remembers nothing, i.e. the answers of a bot that has just logged in.
    thread_local BotRotationState scratch;
    scratch.Reset();
    return scratch;
}

void BotRotationMgr::StopBot(ObjectGuid guid)
{
    // Item 438: the per-bot state lives on the bot's `BotAI` and dies with it on logout; a bot
    // stopped while it is still in the world is reset here, which is what erasing its entries
    // from the per-bot maps did. Called on the world thread (`BotMgr` logout), outside the map
    // update, so touching this bot's state is not a race with its tick.
    if (Player* const player = ObjectAccessor::FindConnectedPlayer(guid))
        if (BotRotationState* const state = FindState(player))
        {
            // The reset drops the pending checks; each says so rather than leaving its cast line open.
            for (PendingCast const& pending : state->PendingCasts)
                BotEvent("Combat", "rotation", "cast_unverified").Bot(player).UInt("spell", pending.SpellId).Str("site", pending.Site)
                    .Str("why", "dropped_unchecked_bot_stopped").Emit();
            state->Reset();
        }

    {
        std::lock_guard<std::mutex> lock(_resurrectMutex);
        _resurrectSpells.erase(guid);
    }
    std::lock_guard<std::mutex> lock(_interruptMutex);
    _interruptRank.erase(guid);
}

static bool ExprReferencesGate(BotRotationDsl::Expr const& expr, uint32 gate);

namespace
{
    // The target kinds a heal can land on: the two party selectors the engine
    // resolves (`party_member`'s tank-first/lowest-health pick and `lowest_ally`)
    // and `self`. Everything else aims at an enemy and cannot heal a member.
    bool IsFriendlyHealTargetKind(BotRotationDsl::TargetKind target)
    {
        return target == BotRotationDsl::TargetKind::Self
            || target == BotRotationDsl::TargetKind::PartyMember
            || target == BotRotationDsl::TargetKind::LowestAlly;
    }

    // Whether a rotation carries a rule that can heal a party member: a rule whose
    // action casts a heal at a friendly selector. Roadmap item 228 - a spec
    // `GetRoleSpec` can seat as the party's healer without one casts nothing but
    // damage when it is seated, which is the holy-paladin failure the load-time
    // guard names.
    bool RotationHasHeal(BotRotationDsl::Program const& program)
    {
        for (BotRotationDsl::Rule const& rule : program.Rules())
        {
            BotRotationDsl::Action const& action = rule.Action;
            if (action.Kind == BotRotationDsl::ActionKind::StartAttack)
                continue;

            SpellInfo const* const spellInfo = sSpellMgr->GetSpellInfo(action.SpellId, DIFFICULTY_NONE);
            if (!spellInfo || !IsHealSpell(spellInfo))
                continue;

            if (IsFriendlyHealTargetKind(action.Target))
                return true;

            // Item 492: `lowest_friend` is a pointer gate (ParseTarget stores it on TargetExpr and leaves Target None; a member, never an enemy), so a heal at
            // it counts like `lowest_ally`.
            if (action.TargetExpr
                && ExprReferencesGate(*action.TargetExpr, BotRotationDsl::G_LowestFriend))
                return true;
        }

        return false;
    }
}

// Roadmap item 355: whether a DSL expression mentions \a gate anywhere in its tree. The
// interrupt rank list is built from the rotation's *action targets*, and `kick_target`/
// `interruptible_caster` are pointer gates carried on the action's `TargetExpr`.
static bool ExprReferencesGate(BotRotationDsl::Expr const& expr, uint32 gate)
{
    if (expr.Type == BotRotationDsl::Expr::Kind::Gate && expr.Gate == gate)
        return true;

    for (BotRotationDsl::Expr const* const arg : expr.Args)
        if (arg && ExprReferencesGate(*arg, gate))
            return true;

    return false;
}

bool BotRotationMgr::RotationHasInterrupt(Player* bot) const
{
    uint32 const spec = GetRotationSpec(bot);
    if (!spec)
        return false;

    BotRotationDsl::Program const* const program = ResolveRotationProgram(bot, spec);
    if (!program)
        return false;

    for (BotRotationDsl::Rule const& rule : program->Rules())
    {
        BotRotationDsl::Action const& action = rule.Action;
        if (action.Target == BotRotationDsl::TargetKind::Interruptible
            || action.Target == BotRotationDsl::TargetKind::Kick)
            return true;

        for (BotRotationDsl::TargetKind const kind : action.Chain)
            if (kind == BotRotationDsl::TargetKind::Interruptible
                || kind == BotRotationDsl::TargetKind::Kick)
                return true;

        if (action.TargetExpr
            && (ExprReferencesGate(*action.TargetExpr, BotRotationDsl::G_InterruptibleCaster)
                || ExprReferencesGate(*action.TargetExpr, BotRotationDsl::G_KickTarget)))
            return true;

        // Roadmap item 355 (b): the native strategy writes its kick as `-> cast 6552 victim`
        // with `interruptible_caster` in the *condition*, not the action's target. The rank
        // source has to count it too, or a native-strategy party is never ranked and every
        // native bot falls back to the plan-less jitter cap.
        if (rule.Guard && ExprReferencesGate(*rule.Guard, BotRotationDsl::G_InterruptibleCaster))
            return true;
    }

    return false;
}

// Roadmap item 355: whether \a rule is an interrupt rule - an action whose target is
// `interruptible`/`kick`, or whose action target or condition carries the
// `interruptible_caster` pointer gate (the native strategy's shape). Only such a rule takes a
// claim, and only when its cast is really issued.
static bool RuleIsInterruptAction(BotRotationDsl::Rule const& rule)
{
    BotRotationDsl::Action const& action = rule.Action;
    if (action.Target == BotRotationDsl::TargetKind::Interruptible
        || action.Target == BotRotationDsl::TargetKind::Kick)
        return true;

    for (BotRotationDsl::TargetKind const kind : action.Chain)
        if (kind == BotRotationDsl::TargetKind::Interruptible
            || kind == BotRotationDsl::TargetKind::Kick)
            return true;

    if (action.TargetExpr
        && (ExprReferencesGate(*action.TargetExpr, BotRotationDsl::G_InterruptibleCaster)
            || ExprReferencesGate(*action.TargetExpr, BotRotationDsl::G_KickTarget)))
        return true;

    return rule.Guard && ExprReferencesGate(*rule.Guard, BotRotationDsl::G_InterruptibleCaster);
}

SpellInfo const* BotRotationMgr::ReadyKickSpell(Player* bot) const
{
    uint32 const spec = GetRotationSpec(bot);
    if (!spec)
        return nullptr;
    BotRotationDsl::Program const* const program = ResolveRotationProgram(bot, spec);
    if (!program)
        return nullptr;
    for (BotRotationDsl::Rule const& rule : program->Rules())
    {
        if (!RuleIsInterruptAction(rule) || !rule.Action.SpellId)
            continue;
        SpellInfo const* info = sSpellMgr->GetSpellInfo(rule.Action.SpellId, DIFFICULTY_NONE);
        if (info && bot->HasSpell(info->Id) && bot->GetSpellHistory()->IsReady(info))
            return info;
    }
    return nullptr;
}

bool BotRotationMgr::InterruptKickReady(Player* bot) const
{
    return ReadyKickSpell(bot) != nullptr;
}

void BotRotationMgr::ClaimInterruptCast(Player* bot, Unit* victim, Spell* cast, int64 remainingMs)
{
    std::lock_guard<std::mutex> interruptLock(_interruptMutex);
    if (!bot || !victim || !cast || cast->m_castId.IsEmpty())
        return;

    // Item 1033 phase B: the assignment already holds this cast for this bot; keep its record.
    if (auto const existing = _interruptClaims.find(victim->GetGUID());
        existing != _interruptClaims.end() && existing->second.CastId == cast->m_castId && existing->second.Holder == bot->GetGUID())
        return;

    InterruptClaim& claim = _interruptClaims[victim->GetGUID()];
    claim = InterruptClaim();
    claim.CastId = cast->m_castId;
    claim.VictimEntry = victim->GetEntry();
    claim.VictimGuidCounter = victim->GetGUID().GetCounter();
    claim.SpellId = cast->m_spellInfo ? cast->m_spellInfo->Id : 0;
    claim.Holder = bot->GetGUID();
    claim.HolderName = bot->GetName();
    claim.ExpireMs = getMSTime() + uint32(std::max<int64>(0, remainingMs)) + BOT_INTERRUPT_CLAIM_EXPIRY_MARGIN_MS;
    // A new cast instance is a new claim: the skip throttle of the old one does not carry over.
    claim.SkipLogged.clear();
}

void BotRotationMgr::MarkInterruptClaimKicked(Unit* victim)
{
    std::lock_guard<std::mutex> interruptLock(_interruptMutex);
    if (!victim)
        return;

    auto itr = _interruptClaims.find(victim->GetGUID());
    if (itr == _interruptClaims.end())
        return;

    itr->second.KickIssuedMs = getMSTime();
}

bool BotRotationMgr::InterruptInjectMiss(ObjectGuid castId, int64 remainingMs)
{
    std::lock_guard<std::mutex> interruptLock(_interruptMutex);
    if (castId.IsEmpty())
        return false;

    // One shot per cast instance: the first taker simulates the miss, a later taker really casts.
    if (_interruptInjected.find(castId) != _interruptInjected.end())
        return false;

    _interruptInjected[castId] = getMSTime() + uint32(std::max<int64>(0, remainingMs))
        + BOT_INTERRUPT_CLAIM_EXPIRY_MARGIN_MS;
    return true;
}

bool BotRotationMgr::InterruptCastIsClaimed(Unit* victim, Spell* cast, Unit* asker)
{
    std::lock_guard<std::mutex> interruptLock(_interruptMutex);
    if (!victim || !cast || !asker || !asker->ToPlayer())
        return false;

    auto itr = _interruptClaims.find(victim->GetGUID());
    if (itr == _interruptClaims.end())
        return false;

    InterruptClaim& claim = itr->second;

    auto release = [&](char const* reason)
    {
        BotEvent("Combat", "rotation", "interrupt").Str("what", "claim_release").UInt("victim_entry", claim.VictimEntry)
            .UInt("victim_guid", claim.VictimGuidCounter).UInt("cast_id", claim.CastId.GetCounter()).Str("holder", claim.HolderName)
            .Str("reason", reason).Emit();
        _interruptClaims.erase(itr);
    };

    // The enemy is not casting that instance any more (it finished, was interrupted, or a new
    // cast began): the claim is spent, and a backup may kick whatever is being cast now.
    if (claim.CastId != cast->m_castId)
    {
        release("cast-ended");
        return false;
    }

    // Roadmap item 355 (miss release): the holder's accepted kick has not stopped the cast after
    // the grace - the kick missed / was dodged / resisted. Free the claim so a backup can take it;
    // the holder is excluded (it must not immediately re-kick the cast it just spent, and it is
    // answered below as the current holder). The cast is still the claim's instance (checked above).
    if (claim.KickIssuedMs != 0
        && GetMSTimeDiffToNow(claim.KickIssuedMs) >= BOT_INTERRUPT_CLAIM_MISS_GRACE_MS
        && claim.Holder != asker->GetGUID())
    {
        // This asker yields the stale claim exactly as it would a live one, so the skip is logged
        // (it is the asker's own `interrupt-claim-skip`) before the release that follows it.
        if (claim.SkipLogged.insert(asker->GetGUID()).second)
            BotEvent("Combat", "rotation", "interrupt").Bot(asker->ToPlayer()).Str("what", "claim_skip").UInt("victim_entry", claim.VictimEntry)
                .UInt("victim_guid", claim.VictimGuidCounter).UInt("cast_id", claim.CastId.GetCounter()).Str("holder", claim.HolderName).Emit();
        release("kick-missed");
        return false;
    }

    // Safety net: the cast outlived its own remaining time, so nothing is left to interrupt.
    if (GetMSTimeDiffToNow(claim.ExpireMs) < 0x7FFFFFFFu)
    {
        release("expired");
        return false;
    }

    // The holder is gone (dead, despawned, logged out): its kick is not coming.
    Player* const holder = ObjectAccessor::FindConnectedPlayer(claim.Holder);
    if (!holder || !holder->IsAlive())
    {
        release("holder-gone");
        return false;
    }

    // The claimer already committed its own kick to this cast: it must not kick it twice.
    if (claim.Holder == asker->GetGUID())
        return true;

    // One line per (claim, bot): the predicate is evaluated every tick, and the interesting
    // fact is that this bot yielded, not how many ticks it kept yielding.
    if (claim.SkipLogged.insert(asker->GetGUID()).second)
        BotEvent("Combat", "rotation", "interrupt").Bot(asker->ToPlayer()).Str("what", "claim_skip").UInt("victim_entry", claim.VictimEntry)
            .UInt("victim_guid", claim.VictimGuidCounter).UInt("cast_id", claim.CastId.GetCounter()).Str("holder", claim.HolderName).Emit();

    return true;
}

void BotRotationMgr::ReleaseInterruptClaim(Unit* victim, char const* reason)
{
    std::lock_guard<std::mutex> interruptLock(_interruptMutex);
    if (!victim)
        return;

    auto itr = _interruptClaims.find(victim->GetGUID());
    if (itr == _interruptClaims.end())
        return;

    BotEvent("Combat", "rotation", "interrupt").Str("what", "claim_release").UInt("victim_entry", itr->second.VictimEntry)
        .UInt("victim_guid", itr->second.VictimGuidCounter).UInt("cast_id", itr->second.CastId.GetCounter())
        .Str("holder", itr->second.HolderName).Str("reason", reason).Emit();
    _interruptClaims.erase(itr);
}

void BotRotationMgr::ReleaseStaleInterruptClaims()
{
    std::lock_guard<std::mutex> interruptLock(_interruptMutex);
    for (auto itr = _interruptClaims.begin(); itr != _interruptClaims.end();)
    {
        if (GetMSTimeDiffToNow(itr->second.ExpireMs) >= 0x7FFFFFFFu)   // still in the future
        {
            ++itr;
            continue;
        }

        BotEvent("Combat", "rotation", "interrupt").Str("what", "claim_release").UInt("victim_entry", itr->second.VictimEntry)
            .UInt("victim_guid", itr->second.VictimGuidCounter).UInt("cast_id", itr->second.CastId.GetCounter())
            .Str("holder", itr->second.HolderName).Str("reason", "expired").Emit();
        itr = _interruptClaims.erase(itr);
    }

    // The fault injector's one-shot book is bounded the same way (roadmap item 355).
    for (auto itr = _interruptInjected.begin(); itr != _interruptInjected.end();)
    {
        if (GetMSTimeDiffToNow(itr->second) >= 0x7FFFFFFFu)   // still in the future
        {
            ++itr;
            continue;
        }
        itr = _interruptInjected.erase(itr);
    }
}

uint8 BotRotationMgr::GetInterruptRank(ObjectGuid guid) const
{
    std::lock_guard<std::mutex> interruptLock(_interruptMutex);
    auto const itr = _interruptRank.find(guid);
    return itr == _interruptRank.end() ? BOT_INTERRUPT_NO_RANK : itr->second;
}

void BotRotationMgr::RefreshInterruptRanks(Player* bot)
{
    Group* const group = bot->GetGroup();
    if (!group)
    {
        std::lock_guard<std::mutex> interruptLock(_interruptMutex);
        _interruptRank.erase(bot->GetGUID());
        return;
    }

    // The schedule is a property of a driven run, and only ever a PvE one: a
    // battleground is never the family's `pve_order`, so its members keep the
    // item-352 jitter cap.
    bool const inRun = !bot->InBattleground() && sBotDungeonMgr->IsDrivingRun(bot);

    std::vector<Player*> members;
    std::vector<ObjectGuid> capable;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld())
            continue;

        members.push_back(member);
        if (inRun && RotationHasInterrupt(member))
            capable.push_back(member->GetGUID());
    }

    // Item 438: the ranks are cross-bot (this bot's tick writes its party members' entries), so
    // the writes below take `_interruptMutex` - only after the rotation lookups above, which do not.
    std::lock_guard<std::mutex> interruptLock(_interruptMutex);
    if (!inRun)
    {
        for (Player* const member : members)
            _interruptRank.erase(member->GetGUID());
        _interruptRank.erase(bot->GetGUID());
        return;
    }

    // Stable order by guid, so the schedule cannot change between ticks.
    std::sort(capable.begin(), capable.end(), [](ObjectGuid const& a, ObjectGuid const& b)
    {
        return a.GetRawValue(0) < b.GetRawValue(0);
    });

    std::set<ObjectGuid> ranked;
    for (size_t i = 0; i < capable.size(); ++i)
    {
        _interruptRank[capable[i]] = uint8(i);
        ranked.insert(capable[i]);
    }

    for (Player* const member : members)
        if (!ranked.count(member->GetGUID()))
            _interruptRank[member->GetGUID()] = BOT_INTERRUPT_NO_RANK;
}

void BotRotationMgr::ClearBotRotation(ObjectGuid guid)
{
    std::unique_lock<std::shared_mutex> storedLock(_storedMutex);
    _storedRotation.erase(guid);
}

// --- strategies (roadmap item 221) -----------------------------------------

std::string BotRotationMgr::DescribeStrategyPolicy(BotStrategyPolicy const& policy)
{
    auto flag = [](bool value) { return value ? "yes" : "no"; };

    // "ceiling config" when the strategy leaves the column NULL: the number then
    // comes from the `Bot.Assist.*` key the conf documents.
    std::string ceiling = policy.ThreatCeiling && policy.ThreatCeilingAoe
        ? Trinity::StringFormat("ceiling {:.0f}%/{:.0f}%", *policy.ThreatCeiling * 100.0f, *policy.ThreatCeilingAoe * 100.0f)
        : std::string("ceiling config");
    std::string wait = policy.WaitForAttackMs
        ? Trinity::StringFormat("wait {} ms", *policy.WaitForAttackMs)
        : std::string("wait config");

    return Trinity::StringFormat("{}, {}; tank held {}, out-of-melee rotation {}",
        ceiling, wait, flag(policy.HoldTankSwing), flag(policy.OutOfMeleeRotation));
}

BotStrategy const* BotRotationMgr::ResolveStrategy(Player* bot) const
{
    return ResolveStrategyForGuid(bot ? bot->GetGUID() : ObjectGuid::Empty);
}

std::string BotRotationMgr::GetStrategyName(Player* bot) const
{
    BotStrategy const* strategy = ResolveStrategy(bot);
    return strategy ? strategy->Name : "none";
}

std::vector<std::string> BotRotationMgr::GetStrategyNames() const
{
    return _strategyOrder;
}

std::string BotRotationMgr::GetStoredBotStrategy(ObjectGuid guid) const
{
    std::shared_lock<std::shared_mutex> storedLock(_storedMutex);
    auto itr = _storedStrategy.find(guid);
    return itr == _storedStrategy.end() ? std::string() : itr->second;
}

Optional<std::string> BotRotationMgr::ParseStrategyName(std::string_view text, std::string& error) const
{
    std::string value(text);
    TrimLowerInPlace(value);

    if (value.empty() || value == "auto" || value == "default" || value == "none")
        return std::string();

    auto itr = _strategies.find(value);
    if (itr != _strategies.end())
        return itr->first;

    std::string known;
    for (std::string const& name : _strategyOrder)
    {
        if (!known.empty())
            known.append(", ");
        known.append(name);
    }

    error = Trinity::StringFormat("Unknown strategy '{}'. Loaded strategies: {}. Use 'auto' for the config default.",
        text, known.empty() ? std::string("none") : known);
    return {};
}

bool BotRotationMgr::SetBotStrategyByName(std::string const& name, std::string const& strategy, std::string& error)
{
    std::string normalizedName = name;
    if (!normalizePlayerName(normalizedName))
    {
        error = Trinity::StringFormat("'{}' is not a valid character name.", name);
        return false;
    }

    CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(normalizedName);
    if (!entry)
    {
        error = Trinity::StringFormat("No character named '{}' exists.", name);
        return false;
    }

    // A strategy with no rotation for the spec the bot plays would trade a working
    // rotation for a bot that only auto-attacks: refuse it up front, the same bar
    // `HasRotationForSpec` sets for the role map. A bot below the specialization
    // unlock level plays the class baseline, which only the compiled data has.
    auto strategyItr = _strategies.find(strategy);
    if (!strategy.empty())
    {
        if (strategyItr == _strategies.end())
        {
            error = Trinity::StringFormat("Unknown strategy '{}'.", strategy);
            return false;
        }

        // The rotation the bot *actually plays*: a live bot's own resolution
        // (its specialization, then the class default), and the offline path only
        // for a parked one - the class's default spec (warrior Fury) is not what a
        // live protector plays, and validating against it refused a protection
        // tank the tank strategy.
        Player* const live = ObjectAccessor::FindConnectedPlayer(entry->Guid);
        uint8 const charClass = entry->Class;
        uint8 const level = entry->Level;
        uint32 const spec = live ? GetRotationSpec(live)
                                 : GetRotationSpecForClass(entry->Guid, charClass, level, sBotSpecMgr->GetKnownSpec(entry->Guid));
        if (!spec || !strategyItr->second.HasSpec(spec))
        {
            error = Trinity::StringFormat(
                "Strategy '{}' compiles no rotation for '{}'s rotation '{}' (class {}, level {}): it would leave the bot auto-attacking only.",
                strategy, entry->Name, GetSpecName(spec), uint32(charClass), uint32(level));
            return false;
        }
    }

    {
        std::unique_lock<std::shared_mutex> storedLock(_storedMutex);
        _storedStrategy[entry->Guid] = strategy;
    }
    SaveBotRotation(entry->Guid, GetStoredBotRotation(entry->Guid), strategy);

    BotEvent("Combat", "rotation", "strategy_set").Guid(entry->Guid).By("gm").Str("what", "strategy").Str("strategy", strategy)
        .Str("effective", strategy.empty() ? _defaultStrategy : strategy).Emit();
    return true;
}

bool BotRotationMgr::RunsOutOfMeleeRotation(Player* bot) const
{
    BotStrategy const* strategy = ResolveStrategy(bot);
    return strategy && strategy->Policy.OutOfMeleeRotation;
}

Optional<bool> BotRotationMgr::StrategyRangedPosture(Player* bot) const
{
    BotStrategy const* owner = nullptr;
    if (!ResolveRotationProgram(bot, GetRotationSpec(bot), &owner) || !owner)
        return {};
    uint32 const spec = GetRotationSpec(bot);
    auto const itr = owner->RangedPostureBySpec.find(spec);
    if (itr == owner->RangedPostureBySpec.end())
        return {};
    // Item 1135: `posture_from <spell>` - the posture applies once the bot knows the spell (a Mistweaver's
    // `posture melee` from Ancient Teachings 388023); before that the row has no posture.
    auto const from = owner->PostureFromBySpec.find(spec);
    if (from != owner->PostureFromBySpec.end() && !bot->HasSpell(from->second))
        return {};
    return itr->second;
}

void BotRotationMgr::TrackOutOfMelee(Player* bot, Unit* victim, uint32 now)
{
    // Only the party's tank: it is the member whose role is to be in reach, so
    // "how much of the fight did it spend out of melee" is a property of its
    // tanking, not of every bot's movement.
    if (!sBotLfgMgr->IsPartyTank(bot))
        return;

    // The out-of-melee re-statement, and the interval the account is written on.
    constexpr uint32 MELEE_POSTURE_RELOG_MS = 10000;

    // Item 438: the book is this bot's own state, on its `BotAI`.
    Optional<MeleePosture>& book = StateFor(bot).Melee;

    // No victim (or out of combat): the fight is over. Report the book once, then
    // forget it, so the next fight starts from zero and the A/B gets one line per
    // fight rather than a running total it cannot attribute.
    if (!victim || !bot->IsInCombat())
    {
        if (!book)
            return;

        MeleePosture const& posture = *book;
        if (posture.LastMs && posture.CombatMs)
            BotEvent("Combat", "spacing", "out_of_melee").Bot(bot).Str("what", "summary").Str("strategy", GetStrategyName(bot))
                .Real("out_s", posture.OutMs / 1000.0f).Real("combat_s", posture.CombatMs / 1000.0f).UInt("closes", posture.Closes)
                .Str("enemy", posture.EnemyName.empty() ? "the enemy" : posture.EnemyName).Emit();

        book.reset();
        return;
    }

    if (!book || book->Enemy != victim->GetGUID())
    {
        // A fresh fight: flush the previous book first (a pull that ends by
        // switching target, not by leaving combat).
        if (book)
        {
            MeleePosture const& previous = *book;
            if (previous.LastMs && previous.CombatMs)
                BotEvent("Combat", "spacing", "out_of_melee").Bot(bot).Str("what", "summary").Str("strategy", GetStrategyName(bot))
                    .Real("out_s", previous.OutMs / 1000.0f).Real("combat_s", previous.CombatMs / 1000.0f).UInt("closes", previous.Closes)
                    .Str("enemy", previous.EnemyName.empty() ? "the enemy" : previous.EnemyName).Emit();
            *book = MeleePosture{};
        }
        else
            book.emplace();

        book->Enemy = victim->GetGUID();
        book->EnemyName = victim->GetName();
        book->LastMs = now;
        book->WasOut = false;
    }

    MeleePosture& posture = *book;
    // Clamped: a long stall (a debugger, a paused server) is not a fight.
    uint32 const elapsed = std::min<uint32>(getMSTimeDiff(posture.LastMs, now), 5000);
    posture.LastMs = now;
    posture.CombatMs += elapsed;

    bool const out = !bot->IsWithinMeleeRange(victim);
    if (out)
        posture.OutMs += elapsed;

    if (!out && posture.WasOut)
    {
        ++posture.Closes;
        BotEvent("Combat", "spacing", "out_of_melee").Bot(bot).Str("what", "closed").Str("strategy", GetStrategyName(bot))
            .Str("enemy", victim->GetName()).UInt("entry", victim->GetEntry())
            .Real("out_s", posture.OutMs / 1000.0f).Real("combat_s", posture.CombatMs / 1000.0f).Emit();
        posture.LastLogMs = now;
    }
    else if (out && (!posture.WasOut || getMSTimeDiff(posture.LastLogMs, now) >= MELEE_POSTURE_RELOG_MS))
    {
        posture.LastLogMs = now;
        BotEvent("Combat", "spacing", "out_of_melee").Bot(bot).Str("what", "out").Str("strategy", GetStrategyName(bot))
            .Str("enemy", victim->GetName()).UInt("entry", victim->GetEntry()).Real("distance", bot->GetDistance(victim))
            .Real("out_s", posture.OutMs / 1000.0f).Real("combat_s", posture.CombatMs / 1000.0f).Emit();
    }

    posture.WasOut = out;
}

BotStrategyPolicy const* BotRotationMgr::ResolvePolicy(Player* bot) const
{
    BotStrategy const* strategy = ResolveStrategy(bot);
    return strategy ? &strategy->Policy : nullptr;
}

bool BotRotationMgr::AnyStrategyHasSpec(uint32 specId) const
{
    for (auto const& strategyEntry : _strategies)
        if (strategyEntry.second.HasSpec(specId))
            return true;

    return false;
}

bool BotRotationMgr::HasRotationForSpec(uint32 specId) const
{
    // The strategy the bot would play comes first: a spec it compiles no rotation
    // for is not covered even when another strategy compiles one (that bot would
    // fall back to the default strategy's rotation, see `ResolveRotation`).
    auto def = _strategies.find(_defaultStrategy);
    if (def != _strategies.end() && def->second.HasSpec(specId))
        return true;

    return AnyStrategyHasSpec(specId);
}

BotStrategy const* BotRotationMgr::FindRotationStrategy(uint32 specId) const
{
    // Which rotation a bot that follows the config default plays: the default
    // strategy's when it compiles the spec, else any strategy that does. Shared
    // by `ResolveRotation` and the load-time heal guard (roadmap item 228), so the
    // guard can never disagree with the engine about *which* rotation a spec the
    // finder can seat as a healer would actually play.
    auto def = _strategies.find(_defaultStrategy);
    if (def != _strategies.end() && def->second.HasSpec(specId))
        return &def->second;

    for (auto const& strategyEntry : _strategies)
        if (strategyEntry.second.HasSpec(specId))
            return &strategyEntry.second;

    return nullptr;
}

std::vector<BotRotationStep> const* BotRotationMgr::ResolveRotation(Player* bot, uint32 specId) const
{
    // The bot's strategy's own rotation first: that is what "play this strategy"
    // means. `VoidSparkStrategy` only compiles the tank specs (the rotation is the
    // tank port), so a bot that is not the tank - or a spec the port does not
    // cover - keeps the config-default strategy's rotation instead of standing
    // still. A strategy that could silently empty a bot's rotation would be worse
    // than one that plays the default for a spec it does not own.
    if (BotStrategy const* strategy = ResolveStrategy(bot))
        if (strategy->HasSpec(specId))
            return &strategy->StepsBySpec.find(specId)->second;

    if (BotStrategy const* fallback = FindRotationStrategy(specId))
        return &fallback->StepsBySpec.find(specId)->second;

    return nullptr;
}

BotRotationDsl::Program const* BotRotationMgr::ResolveRotationProgram(Player* bot, uint32 specId, BotStrategy const** owner) const
{
    // The same choice `ResolveRotation` makes, on the rotation itself: the bot's own strategy's, else
    // the config-default strategy's, else any strategy's. The spell list and the rules are two
    // halves of one row, so the two cannot disagree about *which* strategy a spec plays.
    if (BotStrategy const* strategy = ResolveStrategy(bot))
        if (BotRotationDsl::Program const* program = strategy->DslFor(specId))
        {
            if (owner)
                *owner = strategy;
            return program;
        }

    BotStrategy const* const fallback = FindRotationStrategy(specId);
    if (owner)
        *owner = fallback;
    return fallback ? fallback->DslFor(specId) : nullptr;
}

bool BotRotationMgr::IsReadyForCombat(Player* bot) const
{
    return IsReadyForCombat(bot, *this);
}

bool BotRotationMgr::IsReadyForCombat(Player* bot, BotRotationDsl::TargetSource const& source) const
{
    if (!bot)
        return false;
    // The condition never names `ready_for_combat` (the compiler refuses it); a row that did anyway
    // must not recurse - the nested read answers false.
    thread_local bool evaluating = false;
    if (evaluating)
        return false;

    BotRotationDsl::Program const* ready = nullptr;
    uint32 const spec = GetRotationSpec(bot);
    BotStrategy const* owner = nullptr;
    if (!spec || !ResolveRotationProgram(bot, spec, &owner) || !owner)
        owner = ResolveStrategy(bot);
    if (owner)
    {
        auto itr = owner->ReadyBySpec.find(spec);
        if (itr == owner->ReadyBySpec.end())
            itr = owner->ReadyBySpec.find(0);
        if (itr != owner->ReadyBySpec.end())
            ready = &itr->second;
    }
    if (!ready || ready->Empty())
        ready = &_defaultReady;
    if (ready->Empty())
        return bot->GetHealthPct() >= 80.0f;

    evaluating = true;
    BotRotationDsl::Context ctx(bot, bot->GetVictim(), source);
    bool const result = BotRotationDsl::Program::Match(ready->Rules().front(), ctx);
    evaluating = false;
    return result;
}

bool BotRotationMgr::CancelChannel(Player* bot)
{
    if (!bot || !bot->IsAlive())
        return false;
    uint32 const heal = BotConsumables::RecuperateHealSpell();
    Spell const* const channel = bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
    uint32 const channelId = channel && channel->m_spellInfo ? channel->m_spellInfo->Id : 0;
    // In combat only the channel is cut (Mana Tea 115294): Recuperate's heal and the food / drink
    // auras belong to the out-of-combat rest, and an in-combat health / mana regen aura is someone's
    // buff, never a seat to stand up from.
    bool const inCombat = bot->IsInCombat();
    bool const healUp = !inCombat && heal && bot->HasAura(heal);

    // The food / drink auras (any health regen but Recuperate's heal, any mana regen).
    std::vector<uint32> sitAuras;
    if (!inCombat)
    {
        for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_OBS_MOD_HEALTH))
            if (eff->GetId() != heal)
                sitAuras.push_back(eff->GetId());
        for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_OBS_MOD_POWER))
            if (eff->GetMiscValue() == POWER_MANA)
                sitAuras.push_back(eff->GetId());
    }

    if (!channelId && !healUp && sitAuras.empty())
        return false;

    // The spell the line names: Recuperate's heal aura while it is up (the channel the rest is
    // waiting out), else the channel, else the food / drink aura.
    uint32 const named = healUp ? heal : channelId ? channelId : sitAuras.front();
    float const mana = bot->GetMaxPower(POWER_MANA) > 0 ? bot->GetPowerPct(POWER_MANA) : 100.0f;
    float const hp = bot->GetHealthPct();

    if (channelId)
    {
        if (inCombat)
            bot->InterruptSpell(CURRENT_CHANNELED_SPELL, false);
        else
            bot->InterruptNonMeleeSpells(false);
    }
    if (healUp)
        bot->RemoveAurasDueToSpell(heal);
    for (uint32 aura : sitAuras)
        bot->RemoveAurasDueToSpell(aura);
    if (!sitAuras.empty() && !bot->IsStandState())
        bot->SetStandState(UNIT_STAND_STATE_STAND);

    BotEvent("Combat", "rotation", "channel_cancel").Bot(bot).UInt("spell", named).Real("hp", hp).Real("mana", mana)
        .UInt("in_combat", inCombat ? 1 : 0).Emit();
    return true;
}

float BotRotationMgr::LongestRotationSpellRange(Player* bot, float minRange, float maxRange, uint32& spellId)
{
    spellId = 0;
    BotRotationDsl::Program const* const program = bot ? ResolveRotationProgram(bot, GetRotationSpec(bot)) : nullptr;
    if (!program)
        return 0.0f;

    float best = 0.0f;
    for (BotRotationDsl::Rule const& rule : program->Rules())
    {
        BotRotationDsl::Action const& action = rule.Action;
        if (action.Kind != BotRotationDsl::ActionKind::Cast && action.Kind != BotRotationDsl::ActionKind::CastAt)
            continue;

        // `None` too: a hostile spell with no explicit target (`cast 686`) lands on the victim.
        switch (action.Target)
        {
            case BotRotationDsl::TargetKind::None:
            case BotRotationDsl::TargetKind::Victim:
            case BotRotationDsl::TargetKind::CurrentTarget:
            case BotRotationDsl::TargetKind::Untaunted:
            case BotRotationDsl::TargetKind::Interruptible:
            case BotRotationDsl::TargetKind::Kick:
            case BotRotationDsl::TargetKind::Attacker:
            case BotRotationDsl::TargetKind::NearbyEnemy:
            case BotRotationDsl::TargetKind::Focus:
                break;
            default:
                continue;
        }

        uint32 const id = action.Derived != BotRotationDsl::DerivedSpell::None
            ? ResolveDerivedSpellId(bot, action.Derived)
            : action.SpellId;
        if (!id || !bot->HasSpell(id))
            continue;

        SpellInfo const* const info = sSpellMgr->GetSpellInfo(id, DIFFICULTY_NONE);
        if (!info || info->IsPositive())
            continue;

        float const range = info->GetMaxRange(false, bot);
        if (range <= minRange || range > maxRange || range <= best)
            continue;

        best = range;
        spellId = id;
    }

    return best;
}

uint32 BotRotationMgr::GetRotationSpec(Player* bot) const
{
    if (!bot)
        return 0;

    return SelectRotationSpec(bot->GetGUID(), bot->GetClass(), bot->GetLevel(), uint32(bot->GetPrimarySpecialization()));
}

uint32 BotRotationMgr::SelectRotationSpec(ObjectGuid guid, uint8 charClass, uint8 level, uint32 primarySpec, RotationReason* reason) const
{
    RotationReason dummy;
    RotationReason& why = reason ? *reason : dummy;
    why = RotationReason::None;

    // Before specializations unlock (level 10) the bot uses its class baseline
    // rotation: the auto-learned class abilities plus any low-level spells the
    // class's initial specialization ships. This supersedes both the real spec
    // (the initial one usually has no compiled list) and the class default
    // (which is a max-level rotation whose steps are all level-gated).
    if (level && level < BASELINE_MAX_LEVEL)
    {
        uint32 const baseline = GetBaselineSpec(charClass);
        if (HasRotationForSpec(baseline))
        {
            why = RotationReason::Baseline;
            return baseline;
        }
    }

    // The operator pin is taken as stored (`ParseRotationSpec` validated it when set).
    if (uint32 const storedSpec = GetStoredBotRotation(guid))
    {
        why = RotationReason::Pinned;
        return storedSpec;
    }

    if (HasRotationForSpec(primarySpec))
    {
        why = RotationReason::Specialization;
        return primarySpec;
    }

    auto def = _classDefaultSpec.find(charClass);
    if (def != _classDefaultSpec.end() && HasRotationForSpec(def->second))
    {
        why = RotationReason::ClassDefault;
        return def->second;
    }

    return 0;
}

BotStrategy const* BotRotationMgr::ResolveStrategyForGuid(ObjectGuid guid) const
{
    if (!guid.IsEmpty())
    {
        std::shared_lock<std::shared_mutex> storedLock(_storedMutex);
        auto stored = _storedStrategy.find(guid);
        if (stored != _storedStrategy.end() && !stored->second.empty())
        {
            auto itr = _strategies.find(stored->second);
            if (itr != _strategies.end())
                return &itr->second;
        }
    }

    auto def = _strategies.find(_defaultStrategy);
    if (def != _strategies.end())
        return &def->second;

    return _strategies.empty() ? nullptr : &_strategies.begin()->second;
}

BotStrategy const* BotRotationMgr::ResolveRotationOwner(ObjectGuid guid, uint32 specId) const
{
    if (BotStrategy const* strategy = ResolveStrategyForGuid(guid))
        if (strategy->DslFor(specId))
            return strategy;
    return FindRotationStrategy(specId);
}

std::string BotRotationMgr::DescribeRotation(std::string const& botName, ObjectGuid guid, uint8 charClass, uint8 level, uint32 primarySpec) const
{
    RotationReason reason = RotationReason::None;
    uint32 const spec = SelectRotationSpec(guid, charClass, level, primarySpec, &reason);

    std::string why;
    switch (reason)
    {
        case RotationReason::Baseline:
            why = Trinity::StringFormat("the class baseline below level {}", uint32(BASELINE_MAX_LEVEL));
            break;
        case RotationReason::Pinned:
            why = "pinned by the operator";
            break;
        case RotationReason::Specialization:
            why = "the bot's specialization";
            break;
        case RotationReason::ClassDefault:
            why = Trinity::StringFormat("the class default: specialization '{}' ({}) has no compiled rotation",
                GetSpecName(primarySpec), primarySpec);
            break;
        default:
            why = "no rotation is configured for the class";
            break;
    }

    BotStrategy const* const owner = spec ? ResolveRotationOwner(guid, spec) : nullptr;
    return Trinity::StringFormat("Bot '{}' rotation: {} ({}, {}; strategy '{}').",
        botName, GetSpecName(spec), spec, why, owner ? owner->Name : std::string("none"));
}

std::string BotRotationMgr::GetRotationName(Player* bot) const
{
    uint32 const spec = GetRotationSpec(bot);
    return GetSpecName(spec);
}

std::string BotRotationMgr::GetSpecName(uint32 specId)
{
    if (!specId)
        return "none";

    if (specId >= BASELINE_SPEC_BASE)
        return "baseline";

    if (ChrSpecializationEntry const* spec = sChrSpecializationStore.LookupEntry(specId))
    {
        char const* name = spec->Name[LOCALE_enUS];
        if (name && *name)
            return ToLower(name);
    }

    return Trinity::StringFormat("spec-{}", specId);
}

uint32 BotRotationMgr::GetStoredBotRotation(ObjectGuid guid) const
{
    std::shared_lock<std::shared_mutex> storedLock(_storedMutex);
    auto itr = _storedRotation.find(guid);
    return itr == _storedRotation.end() ? 0 : itr->second;
}

uint32 BotRotationMgr::GetRotationSpecForClass(ObjectGuid guid, uint8 charClass, uint8 level, uint32 primarySpec) const
{
    return SelectRotationSpec(guid, charClass, level, primarySpec);
}

uint32 BotRotationMgr::GetRoleSpec(uint8 charClass, uint8 lfgRole) const
{
    if (!lfgRole)
        return 0;

    uint32 defaultSpec = 0;
    auto def = _classDefaultSpec.find(charClass);
    if (def != _classDefaultSpec.end())
        defaultSpec = def->second;

    uint32 firstCandidate = 0;
    // The *selectable* specializations only: `OrderIndex` 0..3. The `Initial`
    // pseudo-spec sits at `INITIAL_SPECIALIZATION_INDEX` (4) - it is what a bot
    // (and any character with no spec yet) already has, and it ships no
    // Single Button Assistant list, so it is not a spec a role can map to.
    for (uint32 i = 0; i < INITIAL_SPECIALIZATION_INDEX; ++i)
    {
        ChrSpecializationEntry const* spec = sDB2Manager.GetChrSpecializationByIndex(charClass, i);
        if (!spec)
            continue;

        // The finder's role bit for a spec's role is `1 << (Role + 1)` - the
        // exact expression `BotLfgMgr::AllowedLfgRoles` builds the class's
        // capability mask from, so a role is filled here iff the class can
        // declare it there.
        if (!(lfgRole & (1 << (uint8(spec->GetRole()) + 1))))
            continue;

        // No compiled rotation for that spec: taking it would leave the bot with
        // no priority list at all.
        if (!HasRotationForSpec(spec->ID))
            continue;

        if (spec->ID == defaultSpec)
            return spec->ID;

        if (!firstCandidate)
            firstCandidate = spec->ID;
    }

    return firstCandidate;
}

uint32 BotRotationMgr::ApplyRoleSpec(Player* bot, uint8 lfgRole, uint32* previousSpec)
{
    if (previousSpec)
        *previousSpec = 0;

    if (!bot || !lfgRole)
        return 0;

    // Specializations do not exist before level 10, and the class baseline
    // rotation is the pre-spec path: leave both alone (the core's own
    // `InitTalentForLevel` resets the spec below `MIN_SPECIALIZATION_LEVEL`
    // anyway).
    if (bot->GetLevel() < BASELINE_MAX_LEVEL)
        return 0;

    uint32 specId = GetRoleSpec(bot->GetClass(), lfgRole);
    if (!specId)
        return 0;

    uint32 const current = uint32(bot->GetPrimarySpecialization());

    // A seat keeps the specialization the bot already has when that spec fills the
    // seat's role (a Fire mage seated as DPS stays Fire, a Holy Priest seated as
    // healer stays Holy); the class default is only for a bot whose spec does not
    // fill the role - the Initial placeholder included.
    {
        ChrSpecializationEntry const* now = sChrSpecializationStore.LookupEntry(current);
        if (now && now->ClassID == bot->GetClass() && (lfgRole & (1 << (uint8(now->GetRole()) + 1)))
            && now->OrderIndex < INITIAL_SPECIALIZATION_INDEX && HasRotationForSpec(current))
            specId = current;
    }

    switch (TakeSpecialization(bot, specId))
    {
        case BotSpecTake::Took:
            if (previousSpec)
                *previousSpec = current;
            BotEvent("Combat", "spec", "spec_set").Bot(bot).By("framework").UInt("from", current).UInt("to", specId)
                .Str("to_name", GetSpecName(specId)).Str("why", "lfg_role").Emit();
            return specId;

        case BotSpecTake::Already:
            return specId;

        // The per-bot override is an explicit operator decision and stays
        // authoritative: the rotation already follows it (`GetRotationSpec` reads
        // the override before the specialization), so the specialization is
        // deliberately not moved out from under it. Specializing here would pair a
        // spec with a rotation the operator did not ask for - and a Fury list on a
        // Protection-specced warrior is a list of abilities its spec does not use.
        case BotSpecTake::Pinned:
        {
            // One line per (bot, level), the throttle the rest of this file uses: the
            // role assignment is re-checked every tick.
            ObjectGuid const guid = bot->GetGUID();
            if (SkipLogOnce(bot, 0xF0000010u))
                BotEvent("Combat", "spec", "pinned_rotation").Bot(bot).Str("pinned", GetSpecName(GetStoredBotRotation(guid)))
                    .Str("spec", GetSpecName(current)).Str("lfg_role_spec", GetSpecName(specId)).Emit();
            return current == specId ? specId : 0;
        }

        // A respec is not done mid-fight (the core refuses a talent change in combat
        // for the same reason). The caller re-checks every tick, so a role picked
        // during a fight is applied as soon as it ends.
        case BotSpecTake::InCombat:
        {
            // One line per (bot, level): the assignment is retried every tick.
            if (SkipLogOnce(bot, 0xF0000011u))
                BotEvent("Combat", "spec", "deferred_in_combat").Bot(bot).Str("lfg_role_spec", GetSpecName(specId)).Emit();
            return 0;
        }

        case BotSpecTake::Unavailable:
        default:
            return 0;
    }
}

BotRotationMgr::BotSpecTake BotRotationMgr::TakeSpecialization(Player* bot, uint32 specId)
{
    if (!bot || !specId)
        return BotSpecTake::Unavailable;

    // Specializations do not exist before level 10, and the class baseline
    // rotation is the pre-spec path: leave both alone (the core's own
    // `InitTalentForLevel` resets the spec below `MIN_SPECIALIZATION_LEVEL`
    // anyway).
    if (bot->GetLevel() < BASELINE_MAX_LEVEL)
        return BotSpecTake::Unavailable;

    ChrSpecializationEntry const* spec = sChrSpecializationStore.LookupEntry(specId);
    if (!spec || spec->ClassID != bot->GetClass())
        return BotSpecTake::Unavailable;

    // The per-bot override is an explicit operator decision and stays
    // authoritative (see the `Pinned` note in `ApplyRoleSpec`).
    if (GetStoredBotRotation(bot->GetGUID()))
        return BotSpecTake::Pinned;

    // Idempotent, and the path a re-apply takes: the spec is already the one
    // asked for.
    if (uint32(bot->GetPrimarySpecialization()) == specId)
        return BotSpecTake::Already;

    // A respec is not done mid-fight (the core refuses a talent change in combat
    // for the same reason), and `ActivateTalentGroup` interrupts casts, drops
    // pets and re-sends the action bars. The caller re-checks every tick, so a
    // spec picked during a fight is applied as soon as it ends.
    if (bot->IsInCombat())
        return BotSpecTake::InCombat;

    // The core's own spec-change path: sets the primary specialization and the
    // talent group, then learns the spec's kit (`LearnSpecializationSpells()` -
    // the spec's abilities, passives, stances and mastery). There is no
    // `Player::SetSpecialization` on this branch; this is the call
    // `SPELL_EFFECT_TALENT_ACTIVATE_SPEC` reaches.
    bot->ActivateTalentGroup(spec);

    // `ActivateTalentGroup` returns early when the active talent group already is
    // the spec's `OrderIndex` (`Player.cpp`), without touching the primary
    // specialization. Report that as "could not take it" rather than as a change
    // that did not happen; the caller's own bookkeeping reads the spec back.
    if (uint32(bot->GetPrimarySpecialization()) != specId)
        return BotSpecTake::Unavailable;

    return BotSpecTake::Took;
}

uint32 BotRotationMgr::GetClassDefaultSpec(uint8 charClass) const
{
    auto itr = _classDefaultSpec.find(charClass);
    return itr == _classDefaultSpec.end() ? 0 : itr->second;
}

Optional<uint32> BotRotationMgr::ParseRotationSpec(std::string_view text, Player const* bot, std::string& error) const
{
    std::string value(text);
    TrimLowerInPlace(value);

    if (value.empty() || value == "auto" || value == "default" || value == "none")
        return 0u;

    if (std::all_of(value.begin(), value.end(), [](unsigned char c) { return std::isdigit(c); }))
        return uint32(strtoul(value.c_str(), nullptr, 10));

    if (value == "prot")
        value = "protection";
    else if (value == "bdk")
        value = "blood";

    for (ChrSpecializationEntry const* spec : sChrSpecializationStore)
    {
        if (!spec || spec->IsPetSpecialization())
            continue;
        if (bot && spec->ClassID != bot->GetClass())
            continue;

        char const* name = spec->Name[LOCALE_enUS];
        if (name && *name && ToLower(name) == value)
            return spec->ID;
    }

    error = Trinity::StringFormat("Unknown rotation spec '{}'. Use a spec name (e.g. fury/arms/protection) or an id.", text);
    return {};
}

bool BotRotationMgr::SetBotRotationByName(std::string const& name, uint32 specId, std::string& error)
{
    std::string normalizedName = name;
    if (!normalizePlayerName(normalizedName))
    {
        error = Trinity::StringFormat("'{}' is not a valid character name.", name);
        return false;
    }

    CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(normalizedName);
    if (!entry)
    {
        error = Trinity::StringFormat("No character named '{}' exists.", name);
        return false;
    }

    std::string strategy;
    {
        std::unique_lock<std::shared_mutex> storedLock(_storedMutex);
        _storedRotation[entry->Guid] = specId;
        auto storedStrategy = _storedStrategy.find(entry->Guid);
        if (storedStrategy != _storedStrategy.end())
            strategy = storedStrategy->second;
    }
    SaveBotRotation(entry->Guid, specId, strategy);

    BotEvent("Combat", "rotation", "strategy_set").Guid(entry->Guid).By("gm").Str("what", "rotation").UInt("spec", specId)
        .Str("strategy", strategy).Emit();
    return true;
}

void BotRotationMgr::LoadBotRotation(ObjectGuid guid)
{
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_BOT_ROTATION);
    stmt->setUInt64(0, guid.GetCounter());

    if (PreparedQueryResult result = CharacterDatabase.Query(stmt))
    {
        std::unique_lock<std::shared_mutex> storedLock(_storedMutex);
        _storedRotation[guid] = (*result)[0].GetUInt32();
        // The strategy override lives in the same row (roadmap item 221): the
        // operator's "play this bot differently" is one decision, not two.
        std::string strategy = (*result)[1].GetString();
        if (!strategy.empty() && _strategies.find(strategy) == _strategies.end())
        {
            BotEvent("Combat", "spec", "strategy_override").Guid(guid).Str("what", "unknown").Str("strategy", strategy).Emit();
            strategy.clear();
        }
        _storedStrategy[guid] = strategy;
        if (!strategy.empty())
            BotEvent("Combat", "spec", "strategy_override").Guid(guid).Str("what", "login").Str("strategy", strategy).Emit();
        return;
    }

    std::unique_lock<std::shared_mutex> storedLock(_storedMutex);
    _storedRotation[guid] = 0;
    _storedStrategy[guid].clear();
}

void BotRotationMgr::SaveBotRotation(ObjectGuid guid, uint32 specId, std::string const& strategy)
{
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_REP_CHARACTER_BOT_ROTATION);
    stmt->setUInt64(0, guid.GetCounter());
    stmt->setUInt32(1, specId);
    stmt->setString(2, strategy);
    CharacterDatabase.Execute(stmt);
}

bool BotRotationMgr::IsPartyHealer(Player const* bot) const
{
    if (!bot || !_loaded)
        return false;

    // A class that cannot fill the healer role at all is never the party's
    // healer: the finder will not seat one as a healer (`LFGMgr::FilterClassRoles`,
    // which `BotLfgMgr::AllowedLfgRoles` mirrors), so neither does this gate -
    // whatever a stale role record would say.
    if (!sBotLfgMgr->ClassCanFillHealer(bot))
        return false;

    // An explicit role - the finder's for this run, or the seat a fill put the
    // bot in - decides on its own, and it decides *both* ways: a bot a role is
    // held for is the party's healer when that role carries the healer bit and is
    // not one when it does not. The specialization is the fallback for a bot no
    // role is held for (an all-bot party, a solo run), never a second opinion
    // that can override the seat: a hybrid class may declare healer while specced
    // damage, and a damage-seated bot specced into a healer is not this run's
    // healer. `PLAYER_ROLE_LEADER` is queue bookkeeping, not a role, so it is
    // masked out before the role is asked whether it says anything at all.
    uint8 const role = uint8(sBotLfgMgr->GetRole(bot->GetGUID()) & uint8(~lfg::PLAYER_ROLE_LEADER));
    if (role)
        return (role & lfg::PLAYER_ROLE_HEALER) != 0;

    uint32 const spec = uint32(bot->GetPrimarySpecialization());
    ChrSpecializationEntry const* const entry = sChrSpecializationStore.LookupEntry(spec);
    return entry && entry->Role == uint8(ChrSpecializationRole::Healer);
}

namespace
{
    // Item 995: the effects whose amount is a hit on the target (periodic aura damage is out of scope).
    bool IsHitDamageEffect(SpellEffectInfo const& effect)
    {
        return effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE) || effect.IsEffect(SPELL_EFFECT_HEALTH_LEECH)
            || effect.IsEffect(SPELL_EFFECT_WEAPON_DAMAGE) || effect.IsEffect(SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL)
            || effect.IsEffect(SPELL_EFFECT_NORMALIZED_WEAPON_DMG) || effect.IsEffect(SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
    }

    bool IsAreaTarget(SpellImplicitTargetInfo const& target)
    {
        SpellTargetSelectionCategories const category = target.GetSelectionCategory();
        return category == TARGET_SELECT_CATEGORY_AREA || category == TARGET_SELECT_CATEGORY_CONE;
    }

    /// Item 995: one hit of \a caster's \a info on \a member - the learned store's average for the
    /// creature's entry, spell and difficulty once it has seen the spell land, else the SpellInfo
    /// estimate: the school-damage effects as `Spell::EffectSchoolDMG` computes them for this caster
    /// (the cast's own `Spell` when there is one), the weapon effects from the caster's weapon
    /// damage, scaled like `Unit::DealDamageMods`.
    float EstimateHitDamage(Unit* caster, SpellInfo const* info, Unit* member, Spell* spell, bool& learned, bool skipLearned = false)
    {
        learned = false;
        if (!skipLearned && caster->IsCreature() && caster->GetMap() && sBotHealPredict->IsIncomingEnabled())
        {
            float average = 0.0f;
            uint32 hits = 0;
            if (sBotHealPredict->Learned(caster->GetEntry(), info->Id, uint8(caster->GetMap()->GetDifficultyID()), average, hits))
            {
                learned = true;
                return average;
            }
        }

        float const levelScale = caster->GetDamageMultiplierForTarget(member);
        float const weapon = (float(*caster->m_unitData->MinDamage) + float(*caster->m_unitData->MaxDamage)) / 2.0f;
        float damage = 0.0f;
        float physical = 0.0f;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!IsHitDamageEffect(effect))
                continue;
            if (effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE) || effect.IsEffect(SPELL_EFFECT_HEALTH_LEECH))
            {
                int32 const base = int32(spell ? spell->CalculateDamage(effect, member) : effect.CalcValue(caster, nullptr, member));
                damage += float(caster->SpellDamageBonusDone(member, info, base, SPELL_DIRECT_DAMAGE, effect, 1, spell)) * levelScale;
            }
            else if (effect.IsEffect(SPELL_EFFECT_WEAPON_PERCENT_DAMAGE))
                physical += weapon * float(effect.CalcValue(caster, nullptr, member)) / 100.0f * levelScale;
            else
                physical += (weapon + float(effect.CalcValue(caster, nullptr, member))) * levelScale;
        }
        if (physical > 0.0f)
            damage += Unit::IsDamageReducedByArmor(info->GetSchoolMask())
                ? float(Unit::CalcArmorReducedDamage(caster, member, uint32(physical), info, BASE_ATTACK))
                : physical;
        return std::max(0.0f, damage);
    }

    /// Item 995, 1028: how a predicted cast picks its target, whichever script predicts it (a SmartAI
    /// target type or a boss script's cast call): the one input of the victim classifier below.
    /// PT_CAST_BAR: the cast in progress (its own unit target). PT_AREA: no single target (an area
    /// effect or a caster-centred spell).
    enum PredictTarget : int32 { PT_CAST_BAR = -1, PT_VICTIM = 0, PT_RANDOM, PT_RANDOM_NOT_TOP, PT_AREA };

    /// Item 995: the one victim classifier of the cast-bar term and the predicted-cast term - the
    /// share of the cast's damage that lands on \a member. An area effect (around the caster, its
    /// destination or its target, a cone included) hits every member inside its radius in full; a
    /// single target is the cast bar's unit target, or, before the cast, the SmartAI target: the
    /// caster's victim (PT_VICTIM) in full, a random hostile (PT_RANDOM,
    /// _NOT_TOP) split over the members in range. \a smartTarget == PT_CAST_BAR is a cast bar. \a splitOver
    /// receives the split's member count.
    float IncomingShare(Unit* caster, SpellInfo const* info, Unit* member, Group const* group,
        ObjectGuid unitTarget, WorldLocation const* dest, int32 smartTarget, float smartMaxDist, uint32& splitOver)
    {
        splitOver = 1;
        bool area = false;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!IsHitDamageEffect(effect))
                continue;
            for (SpellTargetIndex index : { SpellTargetIndex::TargetA, SpellTargetIndex::TargetB })
            {
                SpellImplicitTargetInfo const& target = index == SpellTargetIndex::TargetA ? effect.TargetA : effect.TargetB;
                if (!IsAreaTarget(target))
                    continue;
                float const radius = effect.CalcRadius(caster, index).Max;
                if (radius <= 0.0f)
                    continue;

                // The area's centre: the caster (its own position or a source at it), the cast's
                // destination, or the unit it is cast at (before the cast: the caster's victim).
                WorldObject const* centreUnit = nullptr;
                Position const* centre = nullptr;
                switch (target.GetReferenceType())
                {
                    case TARGET_REFERENCE_TYPE_CASTER:
                    case TARGET_REFERENCE_TYPE_SRC:
                        centreUnit = caster;
                        break;
                    case TARGET_REFERENCE_TYPE_DEST:
                        if (dest)
                            centre = dest;
                        else if (smartTarget == PT_VICTIM)
                            centreUnit = caster->GetVictim();
                        break;
                    case TARGET_REFERENCE_TYPE_TARGET:
                        if (smartTarget == PT_CAST_BAR)
                            centreUnit = unitTarget.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*caster, unitTarget);
                        else if (smartTarget == PT_VICTIM)
                            centreUnit = caster->GetVictim();
                        break;
                    default:
                        break;
                }
                if (!centre && !centreUnit)
                    continue;
                area = true;
                float const distance = centre ? member->GetExactDist(centre) : member->GetExactDist(centreUnit);
                if (distance <= radius)
                    return 1.0f;
            }
        }
        if (area)
            return 0.0f;

        if (smartTarget == PT_CAST_BAR)
            return !unitTarget.IsEmpty() && unitTarget == member->GetGUID() ? 1.0f : 0.0f;

        switch (smartTarget)
        {
            case PT_VICTIM:
                return caster->GetVictim() == member ? 1.0f : 0.0f;
            case PT_RANDOM:
            case PT_RANDOM_NOT_TOP:
            {
                float const range = smartMaxDist > 0.0f ? smartMaxDist : std::max(5.0f, info->GetMaxRange(false, caster));
                std::vector<Unit const*> inRange;
                auto const consider = [&](Unit const* unit)
                {
                    if (unit && unit->IsAlive() && unit->GetMap() == caster->GetMap() && caster->IsWithinDist(unit, range)
                        && caster->IsValidAttackTarget(unit))
                        inRange.push_back(unit);
                };
                if (group)
                {
                    for (GroupReference const& reference : group->GetMembers())
                        consider(reference.GetSource());
                }
                else
                    consider(member);
                // _NOT_TOP leaves the top of the threat list out while anyone else is there.
                if (smartTarget == PT_RANDOM_NOT_TOP && inRange.size() > 1)
                    std::erase(inRange, caster->GetVictim());
                if (std::find(inRange.begin(), inRange.end(), member) == inRange.end())
                    return 0.0f;
                splitOver = uint32(inRange.size());
                return 1.0f / float(splitOver);
            }
            default:
                return 0.0f;
        }
    }

    /// Item 995, 1028: one cast an engaged enemy's script will start - the event id, its spell, how it
    /// picks its target (a PredictTarget, filled by SmartAI or a boss script alike) and the time to its start.
    struct PredictedCast
    {
        uint32 EventId = 0;
        int32 Target = PT_AREA;
        float MaxDist = 0.0f;       // a random target's range (0: the spell's)
        uint32 BandPct = 0;         // HEALTH_PCT: the event's upper band
        uint32 Chance = 100;        // the event's own chance, %
        SpellInfo const* Info = nullptr;
        uint32 DueMs = 0;           // to the cast's start
        uint32 LandMs = 0;          // the start plus the spell's own cast time
        char const* Source = "";
        float HpPct = 0.0f;         // HEALTH_PCT: the caster's health now
        float DrainPctPerSec = 0.0f;
    };

    /// Item 1028: ms from a cast's end to its hit on \a member, as `Spell::AddUnitTarget` computes it: the spell's
    /// LaunchDelay, plus max(Speed, MinDuration) seconds when SPELL_ATTR9_MISSILE_SPEED_IS_DELAY_IN_SEC, else
    /// max(max(distance, 5 yd) / Speed, MinDuration) when the spell has a speed. The distance runs from the caster's
    /// position now to the member, or to \a dest for an area spell with a destination. None for a self cast.
    uint32 SpellHitDelayMs(Unit const* caster, SpellInfo const* info, Unit const* member, Position const* dest)
    {
        if (!caster || !member || caster == member)
            return 0;
        float delay = info->LaunchDelay;
        if (info->HasAttribute(SPELL_ATTR9_MISSILE_SPEED_IS_DELAY_IN_SEC))
            delay += std::max(info->Speed, info->MinDuration);
        else if (info->Speed > 0.0f)
        {
            float const distance = dest ? caster->GetDistance(dest->GetPositionX(), dest->GetPositionY(), dest->GetPositionZ())
                : caster->GetDistance(member->GetPositionX(), member->GetPositionY(), member->GetPositionZ());
            delay += std::max(std::max(distance, 5.0f) / info->Speed, info->MinDuration);
        }
        return uint32(std::floor(delay * 1000.0f));
    }

    /// Item 1028: the casts a BossAI/WorldBossAI script's EventMap will start within \a horizonMs: each
    /// pending phase-active event of the creature's ScriptName with rows in `bot_boss_event_cast`, one
    /// prediction per damaging spell. `BossAI::UpdateAI` runs nothing while the boss is casting, so an event
    /// waits for the cast in progress (\a busyMs) and for the casts of the events due before it. The table's target kind becomes a PredictTarget:
    /// victim, random (split over the members in range), aoe and self (the spell's own area; no area
    /// damage effect, no prediction), spellinfo as `UnitAI::DoCast(spell)` resolves it from the spell's
    /// AISpellInfo, other is skipped. A positive spell or one with no hit-damage effect or periodic damage aura (a buff, a pure aura) is skipped.
    void CollectBossEventCasts(Creature* creature, EventMap const& events, uint32 busyMs, uint32 horizonMs,
        std::vector<PredictedCast>& out)
    {
        std::string const scriptName = creature->GetScriptName();
        if (scriptName.empty())
            return;
        // The events run one at a time in due order: a cast with a cast time holds the next one until it ends
        // (`BossAI::UpdateAI` returns while the boss is casting), so each event starts at the later of its own
        // due time and the end of the casts before it.
        uint32 freeAtMs = busyMs;
        for (EventMap::PendingEvent const& pending : events.GetPendingEvents())
        {
            if (!events.IsPhaseActive(pending.Phase))
                continue;
            auto const* const casts = sBotHealPredict->BossEventCasts(scriptName, pending.Id);
            if (!casts)
                continue;
            uint32 const startMs = std::max<uint32>(uint32(pending.Due.count()), freeAtMs);
            for (BotHealPredict::BossCast const& boss : *casts)
            {
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(boss.SpellId, creature->GetMap()->GetDifficultyID());
                if (!info)
                    continue;
                freeAtMs = std::max<uint32>(freeAtMs, startMs + info->CalcCastTime());
                // Harmful and damaging: a hit-damage effect, or a periodic damage aura (a ground area such as
                // Rain of Fire included). Buffs (positive spells) and pure auras are skipped.
                bool damages = false;
                for (SpellEffectInfo const& effect : info->GetEffects())
                    damages = damages || IsHitDamageEffect(effect)
                        || (effect.IsAura() && (effect.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE
                            || effect.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE_PERCENT || effect.ApplyAuraName == SPELL_AURA_PERIODIC_LEECH));
                if (!damages || info->IsPositive())
                    continue;
                if (creature->IsSilenced(info->GetSchoolMask()) && info->PreventionType & SPELL_PREVENTION_TYPE_SILENCE)
                    continue;

                int32 target = PT_AREA;
                switch (boss.Target)
                {
                    case BotHealPredict::BossTarget::Victim:
                        target = PT_VICTIM;
                        break;
                    case BotHealPredict::BossTarget::Random:
                        target = PT_RANDOM;
                        break;
                    case BotHealPredict::BossTarget::Aoe:
                    case BotHealPredict::BossTarget::Self:
                        target = PT_AREA;
                        break;
                    case BotHealPredict::BossTarget::SpellInfo:
                    {
                        AISpellInfoType const* const aiInfo = GetAISpellInfo(boss.SpellId, creature->GetMap()->GetDifficultyID());
                        switch (aiInfo ? aiInfo->target : AITARGET_SELF)
                        {
                            case AITARGET_VICTIM:
                                target = PT_VICTIM;
                                break;
                            case AITARGET_ENEMY:
                                target = PT_RANDOM;
                                break;
                            case AITARGET_DEBUFF:
                                // The victim unless it carries the aura already, then a random enemy without it.
                                target = creature->GetVictim() && !creature->GetVictim()->HasAura(boss.SpellId) ? PT_VICTIM : PT_RANDOM;
                                break;
                            default:
                                target = PT_AREA;
                                break;
                        }
                        break;
                    }
                    case BotHealPredict::BossTarget::Other:
                        continue;
                }

                PredictedCast cast;
                cast.EventId = pending.Id;
                cast.Target = target;
                cast.Info = info;
                cast.Source = "boss_event";
                cast.DueMs = startMs;
                cast.LandMs = cast.DueMs + info->CalcCastTime();
                if (cast.LandMs > horizonMs)
                    continue;
                out.push_back(cast);
            }
        }
    }

    /// Item 995: the casts \a enemy's SmartAI timers will start within \a horizonMs (to the hit).
    /// SMART_EVENT_UPDATE_IC: the event's own timer (it only counts down while engaged); a due
    /// timer on a caster that is casting lands after the current cast unless the action interrupts
    /// it (SMARTCAST_INTERRUPT_PREVIOUS; `SmartScript::UpdateTimer` re-queues it otherwise).
    /// SMART_EVENT_HEALTH_PCT: the timer, or the time the caster's health drain (its own 5 s
    /// window) takes to reach the event's band, whichever is later. A stunned, silenced or pacified
    /// caster is skipped. Only SMART_ACTION_CAST events count.
    void CollectPredictedCasts(Unit* enemy, uint32 horizonMs, std::vector<PredictedCast>& out)
    {
        Creature* const creature = enemy->ToCreature();
        if (!creature || !creature->IsEngaged() || creature->IsInEvadeMode())
            return;
        if (creature->HasUnitState(UNIT_STATE_STUNNED) || creature->HasUnitFlag(UNIT_FLAG_PACIFIED))
            return;
        // The caster's own cast in progress: a due timer waits for it.
        uint32 busyMs = 0;
        for (CurrentSpellTypes type : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
            if (Spell* const current = creature->GetCurrentSpell(type))
                if (current->getState() == SPELL_STATE_PREPARING || current->getState() == SPELL_STATE_CHANNELING)
                    busyMs = std::max<uint32>(busyMs, uint32(std::max<int32>(0, current->GetTimer())));

        CreatureAI* const creatureAI = creature->AI();
        if (BossAI* const boss = dynamic_cast<BossAI*>(creatureAI))
        {
            CollectBossEventCasts(creature, boss->GetBossEvents(), busyMs, horizonMs, out);
            return;
        }
        if (WorldBossAI* const boss = dynamic_cast<WorldBossAI*>(creatureAI))
        {
            CollectBossEventCasts(creature, boss->GetBossEvents(), busyMs, horizonMs, out);
            return;
        }
        SmartAI* const ai = dynamic_cast<SmartAI*>(creatureAI);
        if (!ai)
            return;
        SmartScript* const script = ai->GetScript();

        for (SmartScriptHolder const& e : script->GetEvents())
        {
            if (e.GetActionType() != SMART_ACTION_CAST || !e.action.cast.spell)
                continue;
            if (!script->IsEventPhaseActive(e.event.event_phase_mask))
                continue;
            if ((e.event.event_flags & SMART_EVENT_FLAG_NOT_REPEATABLE) && e.runOnce)
                continue;
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(e.action.cast.spell, creature->GetMap()->GetDifficultyID());
            if (!info)
                continue;
            // A silenced caster casts nothing of the silenced schools.
            if (creature->IsSilenced(info->GetSchoolMask()) && info->PreventionType & SPELL_PREVENTION_TYPE_SILENCE)
                continue;

            PredictedCast cast;
            cast.EventId = e.event_id;
            cast.Info = info;
            switch (e.GetTargetType())
            {
                case SMART_TARGET_VICTIM:
                    cast.Target = PT_VICTIM;
                    break;
                case SMART_TARGET_HOSTILE_RANDOM:
                    cast.Target = PT_RANDOM;
                    cast.MaxDist = float(e.target.hostilRandom.maxDist);
                    break;
                case SMART_TARGET_HOSTILE_RANDOM_NOT_TOP:
                    cast.Target = PT_RANDOM_NOT_TOP;
                    cast.MaxDist = float(e.target.hostilRandom.maxDist);
                    break;
                default:
                    cast.Target = PT_AREA;
                    break;
            }
            cast.BandPct = e.event.minMaxRepeat.max;
            cast.Chance = e.event.event_chance && e.event.event_chance < 100 ? e.event.event_chance : 100;
            if (e.GetEventType() == SMART_EVENT_UPDATE_IC)
            {
                cast.Source = "update_ic";
                cast.DueMs = e.timer;
            }
            else if (e.GetEventType() == SMART_EVENT_HEALTH_PCT)
            {
                cast.Source = "health_pct";
                float const hpPct = creature->GetHealthPct();
                cast.HpPct = hpPct;
                uint32 const minPct = e.event.minMaxRepeat.min;
                uint32 const maxPct = e.event.minMaxRepeat.max;
                // `SmartScript::ProcessEvent` reads the health as a truncated integer percent.
                if (uint32(hpPct) < minPct)
                    continue;
                uint32 toBandMs = 0;
                if (uint32(hpPct) > maxPct)
                {
                    BotHealPredict::Window const window = sBotHealPredict->Read(creature->GetGUID());
                    if (!window.Damage || !window.CoveredMs)
                        continue;
                    float const drain = float(window.Damage) * 100.0f / float(std::max<uint64>(1, creature->GetMaxHealth()))
                        / std::max(1.0f, float(window.CoveredMs) / 1000.0f);
                    cast.DrainPctPerSec = drain;
                    if (drain <= 0.0f)
                        continue;
                    toBandMs = uint32((hpPct - float(maxPct + 1)) / drain * 1000.0f);
                }
                cast.DueMs = std::max(e.timer, toBandMs);
            }
            else
                continue;

            if (busyMs && !(e.action.cast.castFlags & SMARTCAST_INTERRUPT_PREVIOUS))
                cast.DueMs = std::max(cast.DueMs, busyMs);
            cast.LandMs = cast.DueMs + info->CalcCastTime();
            if (cast.LandMs > horizonMs)
                continue;
            out.push_back(cast);
        }
    }

    // ---- Item 1033: the party enemy ability timeline's builder and readers ----------------------------

    bool IsPeriodicDamageEffect(SpellEffectInfo const& effect)
    {
        return effect.IsAura() && (effect.ApplyAuraName == SPELL_AURA_PERIODIC_DAMAGE || effect.ApplyAuraName == SPELL_AURA_PERIODIC_LEECH);
    }

    bool SpellHasAreaHit(Unit* caster, SpellInfo const* info)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!IsHitDamageEffect(effect))
                continue;
            for (SpellTargetIndex index : { SpellTargetIndex::TargetA, SpellTargetIndex::TargetB })
            {
                SpellImplicitTargetInfo const& target = index == SpellTargetIndex::TargetA ? effect.TargetA : effect.TargetB;
                if (IsAreaTarget(target) && effect.CalcRadius(caster, index).Max > 0.0f)
                    return true;
            }
        }
        return false;
    }

    // Item 1033 phase B: the kick danger of one spell from its effects alone (no spell list): 2 = it heals
    // (HEAL, HEAL_PCT, HEAL_MAX_HEALTH, a periodic heal, a leech - HEALTH_LEECH and PERIODIC_LEECH count as heals; one
    // level of triggered spell), 3 = it puts a crowd-control aura on its target (stun, fear, confuse, polymorph,
    // charm, silence, pacify, root), 4 = anything else. Rank 1 (deadly) and the 4/5 split on damage are the
    // entry's. \a what names the effect that decided it.
    char const* HealEffectName(SpellInfo const* info, int depth)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            switch (effect.Effect)
            {
                case SPELL_EFFECT_HEAL:             return "HEAL";
                case SPELL_EFFECT_HEAL_PCT:         return "HEAL_PCT";
                case SPELL_EFFECT_HEAL_MAX_HEALTH:  return "HEAL_MAX_HEALTH";
                case SPELL_EFFECT_HEALTH_LEECH:     return "HEALTH_LEECH";
                default: break;
            }
            if (effect.IsAura(SPELL_AURA_PERIODIC_HEAL))
                return "PERIODIC_HEAL";
            if (effect.IsAura(SPELL_AURA_PERIODIC_LEECH))
                return "PERIODIC_LEECH";
            if (depth < 1 && effect.TriggerSpell
                && (effect.Effect == SPELL_EFFECT_TRIGGER_SPELL || effect.Effect == SPELL_EFFECT_TRIGGER_MISSILE
                    || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL)))
                if (SpellInfo const* const triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE))
                    if (char const* const name = HealEffectName(triggered, depth + 1))
                        return name;
        }
        return nullptr;
    }

    // What a hostile spell does to the player it hits that takes control from it, from its effects, auras and
    // mechanics (no spell list): stun, disorient, fear, horror, polymorph, charm, sleep, incapacitate, silence,
    // pacify, root, slow (movement, melee, ranged or casting speed), knockback, pull, and a damage-over-time aura.
    // Returns the deciding name or nullptr.
    char const* ControlName(SpellInfo const* info)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (effect.IsEffect(SPELL_EFFECT_KNOCK_BACK) || effect.IsEffect(SPELL_EFFECT_KNOCK_BACK_DEST))
                return "KNOCKBACK";
            if (effect.IsEffect(SPELL_EFFECT_PULL_TOWARDS) || effect.IsEffect(SPELL_EFFECT_PULL_TOWARDS_DEST))
                return "PULL";
            if (!effect.IsAura())
                continue;
            if (effect.IsAura(SPELL_AURA_MOD_STUN))      return "STUN";
            if (effect.IsAura(SPELL_AURA_MOD_FEAR) || effect.IsAura(SPELL_AURA_MOD_FEAR_2)) return "FEAR";
            if (effect.IsAura(SPELL_AURA_MOD_CONFUSE))   return "CONFUSE";
            if (effect.IsAura(SPELL_AURA_MOD_CHARM) || effect.IsAura(SPELL_AURA_AOE_CHARM)) return "CHARM";
            if (effect.IsAura(SPELL_AURA_MOD_SILENCE))   return "SILENCE";
            if (effect.IsAura(SPELL_AURA_MOD_PACIFY) || effect.IsAura(SPELL_AURA_MOD_PACIFY_SILENCE)) return "PACIFY";
            if (effect.IsAura(SPELL_AURA_MOD_ROOT) || effect.IsAura(SPELL_AURA_MOD_ROOT_2)) return "ROOT";
            if (effect.IsAura(SPELL_AURA_TRANSFORM) && (effect.Mechanic == MECHANIC_POLYMORPH || info->Mechanic == MECHANIC_POLYMORPH))
                return "POLYMORPH";
        }
        // A mechanic on a hostile spell that holds, disorients, frightens, sleeps or incapacitates.
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsAura() || info->IsPositiveEffect(uint8(effect.EffectIndex)))
                continue;
            for (uint32 const mechanic : { uint32(effect.Mechanic), uint32(info->Mechanic) })
                switch (mechanic)
                {
                    case MECHANIC_CHARM:        return "MECHANIC_CHARM";
                    case MECHANIC_DISORIENTED:  return "MECHANIC_DISORIENTED";
                    case MECHANIC_FEAR:         return "MECHANIC_FEAR";
                    case MECHANIC_HORROR:       return "MECHANIC_HORROR";
                    case MECHANIC_SLEEP:        return "MECHANIC_SLEEP";
                    case MECHANIC_KNOCKOUT:     return "MECHANIC_INCAPACITATE";
                    case MECHANIC_SAPPED:       return "MECHANIC_SAPPED";
                    case MECHANIC_POLYMORPH:    return "MECHANIC_POLYMORPH";
                    case MECHANIC_BANISH:       return "MECHANIC_BANISH";
                    case MECHANIC_SHACKLE:      return "MECHANIC_SHACKLE";
                    case MECHANIC_STUN:         return "MECHANIC_STUN";
                    case MECHANIC_FREEZE:       return "MECHANIC_FREEZE";
                    case MECHANIC_ROOT:         return "MECHANIC_ROOT";
                    case MECHANIC_SILENCE:      return "MECHANIC_SILENCE";
                    case MECHANIC_TURN:         return "MECHANIC_TURN";
                    default: break;
                }
        }
        // Slows: a negative speed or haste aura on a hostile spell (attack and cast slows count).
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsAura() || info->IsPositiveEffect(uint8(effect.EffectIndex)))
                continue;
            switch (effect.ApplyAuraName)
            {
                case SPELL_AURA_MOD_DECREASE_SPEED:
                case SPELL_AURA_MOD_SPELL_SLOW_NO_STACK:
                case SPELL_AURA_MOD_MELEE_SLOW_NO_STACK:
                case SPELL_AURA_MOD_MELEE_RANGED_CASTING_SLOW_NO_STACK:
                case SPELL_AURA_MOD_CASTING_SLOW_NO_STACK:
                case SPELL_AURA_MOD_RANGED_SLOW_NO_STACK:
                    return effect.ApplyAuraName == SPELL_AURA_MOD_DECREASE_SPEED ? "SLOW" : "SLOW_HASTE";
                case SPELL_AURA_MOD_INCREASE_SPEED:
                case SPELL_AURA_MOD_SPEED_NOT_STACK:
                    if (effect.CalcValueAsInt() < 0)
                        return "SLOW";
                    break;
                case SPELL_AURA_MOD_MELEE_HASTE:
                case SPELL_AURA_MOD_RANGED_HASTE:
                case SPELL_AURA_MOD_MELEE_RANGED_HASTE:
                case SPELL_AURA_MOD_CASTING_SPEED:
                    if (effect.CalcValueAsInt() < 0)
                        return "SLOW_HASTE";
                    break;
                default: break;
            }
        }
        // A damage-over-time aura on the player (a leech is a heal, ranked before this).
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE))          return "DOT:PERIODIC_DAMAGE";
            if (effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE_PERCENT))  return "DOT:PERIODIC_DAMAGE_PERCENT";
            if (effect.IsAura(SPELL_AURA_PERIODIC_LEECH))           return "DOT:PERIODIC_LEECH";
        }
        return nullptr;
    }

    // The danger rank of a spell on its own (2 heal, 3 crowd control, 4 otherwise) with the deciding effect.
    int SpellKickDanger(SpellInfo const* info, std::string& what)
    {
        if (char const* const heal = HealEffectName(info, 0))
        {
            what = std::string("heal:") + heal;
            return 2;
        }
        if (char const* const control = ControlName(info))
        {
            what = std::string("control:") + control;
            return 3;
        }
        what = "damage";
        return 4;
    }

    // An entry's danger rank (1 deadly, 2 heal, 3 crowd control, 4 damage on players, 5 the rest) and why.
    int EntryKickDanger(BotTimeline::Entry const& entry, SpellInfo const* info, std::string& reason)
    {
        if (entry.DeadlyIfUnkicked)
        {
            std::string names;
            for (BotTimeline::Target const& target : entry.Targets)
                if (target.DeadlyIfUnkicked)
                    names += (names.empty() ? "" : ",") + target.Name;
            reason = "deadly:" + names;
            return 1;
        }
        int const spellRank = SpellKickDanger(info, reason);
        if (spellRank < 4)
            return spellRank;
        for (BotTimeline::Target const& target : entry.Targets)
            if (target.HitDamage > 0.0f || target.Total > 0.0f)
            {
                reason = "damage";
                return 4;
            }
        reason = "other";
        return 5;
    }

    bool IsCastBarSource(BotTimeline::Entry const& entry)
    {
        return std::string_view(entry.Source) == "cast_bar";
    }

    /// One entry's damage on one member, the share landing within \a windowMs of a list that is \a ageMs old.
    /// \a periodic = 0: the direct hit alone, when it lands in the window (item 995's term).
    float TimelineDamageWithin(BotTimeline::Entry const& entry, BotTimeline::Target const& target, uint32 ageMs, uint32 windowMs, bool periodic)
    {
        auto const shift = [ageMs](uint32 value) { return value > ageMs ? value - ageMs : 0u; };
        if (!entry.SpellId)
        {
            if (!entry.InRange)
                return 0.0f;
            uint32 const next = shift(entry.DueMs);
            if (next > windowMs)
                return 0.0f;
            return target.HitDamage * float(1 + (windowMs - next) / std::max<uint32>(1, entry.IntervalMs));
        }
        if (!periodic)
            return shift(target.ImpactMs) <= windowMs ? target.HitDamage : 0.0f;
        if (target.Hits < 1.5f)
            return shift(target.ImpactMs) <= windowMs ? target.Total : 0.0f;
        uint32 const hits = uint32(std::lround(target.Hits));
        uint32 const interval = target.DurationMs / std::max<uint32>(1, hits);
        uint32 const first = shift(target.TickStartMs);
        if (first > windowMs)
            return 0.0f;
        uint32 const within = interval ? std::min<uint32>(hits, 1 + (windowMs - first) / interval) : hits;
        return target.Total * float(within) / float(hits);
    }

    /// One heal a party healer's cast in progress (or a hot/shield already on a member) lands on one member.
    struct HealHit
    {
        Player* Member = nullptr;
        float Amount = 0.0f;
        uint32 AtMs = 0;
        bool Shield = false;
        uint32 Ticks = 1;
        uint32 HealSpell = 0;           // the spell whose effect heals (a triggered spell differs from the cast)
        uint32 PeriodMs = 0;            // a hot's tick period
    };

    /// The members one effect of \a healer's \a info reaches: the cast's unit target for a single-target effect, the
    /// members inside the radius of the centre for an area effect (capped by the spell's target cap) and the chain's
    /// jumps (`ChainTargets`, each within the radius of the one before) for a chain effect. Chain jumps come in
    /// order, so the caller scales each by `ChainAmplitude`.
    std::vector<Player*> ResolveHealTargets(Player* healer, SpellInfo const* info, SpellEffectInfo const& effect, Unit* explicitTarget,
        std::vector<Player*> const& members)
    {
        std::vector<Player*> out;
        bool const useB = effect.TargetB.GetTarget() != 0;
        SpellImplicitTargetInfo const& pick = useB ? effect.TargetB : effect.TargetA;
        if (!pick.GetTarget())
            return out;
        SpellTargetIndex const index = useB ? SpellTargetIndex::TargetB : SpellTargetIndex::TargetA;
        bool const fromCaster = pick.GetReferenceType() == TARGET_REFERENCE_TYPE_CASTER
            || (useB && effect.TargetA.GetReferenceType() == TARGET_REFERENCE_TYPE_CASTER && !explicitTarget);
        Unit* const centre = fromCaster || !explicitTarget ? static_cast<Unit*>(healer) : explicitTarget;
        auto const isMember = [&](Unit* unit) -> Player*
        {
            for (Player* const member : members)
                if (member == unit)
                    return member;
            return nullptr;
        };
        switch (pick.GetSelectionCategory())
        {
            case TARGET_SELECT_CATEGORY_AREA:
            case TARGET_SELECT_CATEGORY_CONE:
            {
                float const radius = effect.CalcRadius(healer, index).Max;
                if (radius <= 0.0f)
                    return out;
                for (Player* const member : members)
                    if (centre->IsWithinDist(member, radius, true))
                        out.push_back(member);
                std::sort(out.begin(), out.end(), [centre, explicitTarget](Player* a, Player* b)
                {
                    if ((a == explicitTarget) != (b == explicitTarget))
                        return a == explicitTarget;
                    return centre->GetExactDistSq(a) < centre->GetExactDistSq(b);
                });
                if (info->MaxAffectedTargets && out.size() > info->MaxAffectedTargets)
                    out.resize(info->MaxAffectedTargets);
                return out;
            }
            default:
                break;
        }
        if (pick.GetTarget() == TARGET_UNIT_TARGET_CHAINHEAL_ALLY || effect.ChainTargets > 1)
        {
            {
                Player* current = isMember(explicitTarget);
                if (!current)
                    return out;
                float const radius = std::max(effect.CalcRadius(healer, index).Max, 0.0f);
                uint32 const count = uint32(std::max(1, effect.ChainTargets));
                out.push_back(current);
                while (out.size() < count)
                {
                    Player* next = nullptr;
                    float best = radius * radius;
                    for (Player* const member : members)
                    {
                        if (std::find(out.begin(), out.end(), member) != out.end())
                            continue;
                        float const distSq = current->GetExactDistSq(member);
                        if (distSq <= best)
                        {
                            best = distSq;
                            next = member;
                        }
                    }
                    if (!next)
                        break;
                    out.push_back(next);
                    current = next;
                }
                return out;
            }
        }
        if (fromCaster)
        {
            if (Player* const self = isMember(healer))
                out.push_back(self);
        }
        else if (Player* const target = isMember(explicitTarget))
            out.push_back(target);
        return out;
    }

    bool IsHealEffect(SpellEffectInfo const& effect)
    {
        return effect.IsEffect(SPELL_EFFECT_HEAL) || effect.IsEffect(SPELL_EFFECT_HEAL_PCT);
    }

    bool SpellHealsOrShields(SpellInfo const* info, uint32 depth = 0)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (IsHealEffect(effect) || (effect.IsAura() && (effect.ApplyAuraName == SPELL_AURA_PERIODIC_HEAL || effect.ApplyAuraName == SPELL_AURA_SCHOOL_ABSORB)))
                return true;
            if (depth < 2 && effect.TriggerSpell
                && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL_WITH_VALUE)
                    || (effect.IsAura() && effect.ApplyAuraName == SPELL_AURA_PERIODIC_TRIGGER_SPELL)))
                if (SpellInfo const* const triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE))
                    if (SpellHealsOrShields(triggered, depth + 1))
                        return true;
        }
        return false;
    }

    /// What \a info, cast by \a healer on \a explicitTarget and landing \a landMs from now (\a remainingMs of a channel
    /// or cast bar left), does for the party: every heal effect on the members it reaches (a chain jump scaled by the
    /// chain amplitude), the hot ticks and shield an applied aura holds inside \a horizonMs, and what a triggered spell
    /// or a periodic trigger (a channel's tick) does in turn. \a chance scales a proc's expected amount.
    void CollectHealEffects(Player* healer, SpellInfo const* info, Unit* explicitTarget, std::vector<Player*> const& members,
        uint32 landMs, uint32 remainingMs, bool channeled, uint32 horizonMs, float chance, uint32 depth, std::vector<HealHit>& out)
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            bool const hot = effect.IsAura() && effect.ApplyAuraName == SPELL_AURA_PERIODIC_HEAL;
            bool const shield = effect.IsAura() && effect.ApplyAuraName == SPELL_AURA_SCHOOL_ABSORB;
            bool const periodicTrigger = effect.IsAura() && effect.ApplyAuraName == SPELL_AURA_PERIODIC_TRIGGER_SPELL && effect.TriggerSpell;
            bool const trigger = effect.TriggerSpell && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL_WITH_VALUE));
            if (periodicTrigger)
            {
                SpellInfo const* const triggered = depth < 2 ? sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE) : nullptr;
                if (!triggered || !SpellHealsOrShields(triggered, depth + 1))
                    continue;
                uint32 const period = std::max<uint32>(1, effect.ApplyAuraPeriod);
                uint32 const span = channeled ? remainingMs : uint32(std::max<int32>(0, info->GetMaxDuration()));
                for (uint32 tick = period; tick <= span && landMs + tick <= horizonMs; tick += period)
                    CollectHealEffects(healer, triggered, explicitTarget, members, landMs + tick, 0, false, horizonMs, chance, depth + 1, out);
                continue;
            }
            if (trigger)
            {
                if (SpellInfo const* const triggered = depth < 2 ? sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE) : nullptr)
                    if (SpellHealsOrShields(triggered, depth + 1))
                        CollectHealEffects(healer, triggered, explicitTarget, members, landMs, 0, false, horizonMs, chance, depth + 1, out);
                continue;
            }
            if (!IsHealEffect(effect) && !hot && !shield)
                continue;
            std::vector<Player*> const victims = ResolveHealTargets(healer, info, effect, explicitTarget, members);
            float const amplitude = effect.ChainAmplitude > 0.0f ? effect.ChainAmplitude : 1.0f;
            float scale = 1.0f;
            SpellImplicitTargetInfo const& chainPick = effect.TargetB.GetTarget() ? effect.TargetB : effect.TargetA;
            bool const chain = chainPick.GetTarget() == TARGET_UNIT_TARGET_CHAINHEAL_ALLY || (effect.ChainTargets > 1 && !chainPick.IsArea());
            for (Player* const victim : victims)
            {
                float amount;
                if (effect.IsEffect(SPELL_EFFECT_HEAL_PCT))
                    amount = float(victim->CountPctFromMaxHealth(float(effect.CalcValue(healer))));
                else
                {
                    int32 value = healer->SpellHealingBonusDone(victim, info, effect.CalcValue(healer), hot ? DOT : HEAL, effect);
                    value = victim->SpellHealingBonusTaken(healer, info, value, hot ? DOT : HEAL);
                    amount = float(std::max(0, value));
                }
                amount *= scale * chance;
                if (chain)
                    scale *= amplitude;
                if (amount <= 0.0f)
                    continue;
                if (hot)
                {
                    uint32 const period = std::max<uint32>(1, effect.ApplyAuraPeriod);
                    uint32 const duration = uint32(std::max<int32>(0, info->GetMaxDuration()));
                    uint32 ticks = 0;
                    for (uint32 tick = period; tick <= duration && landMs + tick <= horizonMs; tick += period)
                        ++ticks;
                    if (ticks)
                        out.push_back({ victim, amount * float(ticks), landMs + period, false, ticks, info->Id, period });
                }
                else
                    out.push_back({ victim, amount, landMs, shield, 1, info->Id, 0 });
            }
        }
        if (depth)
            return;
        // The talent-added heals: an aura on the healer that procs a heal off this spell's family, as the
        // proc system would fire it, at the proc's chance.
        for (AuraType const type : { SPELL_AURA_PROC_TRIGGER_SPELL, SPELL_AURA_PROC_TRIGGER_SPELL_WITH_VALUE })
            for (AuraEffect const* const auraEffect : healer->GetAuraEffectsByType(type))
            {
                SpellProcEntry const* const proc = sSpellMgr->GetSpellProcEntry(auraEffect->GetSpellInfo());
                if (!proc || !proc->SpellFamilyName || proc->SpellFamilyName != info->SpellFamilyName || !(proc->SpellFamilyMask & info->SpellFamilyFlags))
                    continue;
                if (!(proc->ProcFlags & (PROC_FLAG_DEAL_HELPFUL_SPELL | PROC_FLAG_DEAL_HELPFUL_ABILITY | PROC_FLAG_DEAL_HELPFUL_PERIODIC)))
                    continue;
                if (!auraEffect->GetSpellEffectInfo().TriggerSpell)
                    continue;
                SpellInfo const* const triggered = sSpellMgr->GetSpellInfo(auraEffect->GetSpellEffectInfo().TriggerSpell, DIFFICULTY_NONE);
                if (!triggered || !SpellHealsOrShields(triggered))
                    continue;
                float const procChance = proc->Chance > 0.0f ? proc->Chance : float(auraEffect->GetSpellInfo()->ProcChance);
                float const factor = procChance > 0.0f ? std::min(procChance, 100.0f) / 100.0f : 1.0f;
                CollectHealEffects(healer, triggered, explicitTarget, members, landMs, 0, false, horizonMs, chance * factor, depth + 1, out);
            }
    }

    /// One party's list on one map: the enemy casts in progress and predicted, the melee streams, and each member's
    /// survival projection. Built on the thread of \a anchor's map.
    std::shared_ptr<BotTimeline::List> BuildTimeline(Group const* group, Player* anchor, ObjectGuid key, uint64 mapKey)
    {
        using TL = BotTimeline;
        Map* const map = anchor->GetMap();
        uint32 const now = GameTime::GetGameTimeMS();
        auto list = std::make_shared<TL::List>();
        list->Key = key;
        list->MapId = map->GetId();
        list->MapKey = mapKey;
        list->InstanceId = map->GetInstanceId();
        list->BuiltMs = now;
        bool const periodicCounting = sBotTimeline->PeriodicCounting();
        bool const predict = sBotHealPredict->IsIncomingEnabled();

        std::vector<Player*> members;
        if (group)
        {
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const partyMember = reference.GetSource())
                    if (partyMember->GetMap() == map && partyMember->IsAlive())
                        members.push_back(partyMember);
        }
        else if (anchor->IsAlive())
            members.push_back(anchor);

        // The farthest hit the list holds: the survival horizon and every look-ahead a reader asks.
        uint32 const horizonMs = std::max({ sBotTimeline->HorizonMs(), sBotHealPredict->GetPredictMs(),
            sBotHealPredict->GetLeadMs(BotHealPredict::Lead::Absorb), sBotHealPredict->GetLeadMs(BotHealPredict::Lead::External),
            sBotHealPredict->GetLeadMs(BotHealPredict::Lead::Heal) });
        list->HorizonMs = horizonMs;

        std::vector<Unit*> enemies;
        for (Player* const partyMember : members)
            for (Unit* attacker : partyMember->getAttackers())
                if (attacker && attacker->IsAlive() && attacker->GetMap() == map && std::find(enemies.begin(), enemies.end(), attacker) == enemies.end())
                    enemies.push_back(attacker);

        int8 interruptReady = -1;
        auto const partyInterruptReady = [&]() -> bool
        {
            if (interruptReady < 0)
            {
                interruptReady = 0;
                if (group)
                    for (GroupReference const& reference : group->GetMembers())
                    {
                        Player* const partyMember = reference.GetSource();
                        if (partyMember && partyMember->IsAlive() && partyMember->GetMap() == map
                            && sBotMgr->IsBotLoggedIn(partyMember->GetGUID()) && sBotRotationMgr->InterruptKickReady(partyMember))
                        {
                            interruptReady = 1;
                            break;
                        }
                    }
            }
            return interruptReady == 1;
        };

        uint8 const difficulty = uint8(map->GetDifficultyID());

        // One enemy ability's damage on every member: the victim share, the direct hit (item 995's term) and
        // the cast's whole damage with its periodic ticks and triggered hits.
        auto const fillTargets = [&](TL::Entry& entry, Unit* enemy, SpellInfo const* info, Spell* spell, uint32 landMs,
            int32 smartTarget, float maxDist, uint32 chance, uint32 channelRemainingMs)
        {
            bool const castTime = info->CalcCastTime() > 0;
            bool hasHit = false;
            uint32 periodMs = 0;
            for (SpellEffectInfo const& effect : info->GetEffects())
            {
                hasHit = hasHit || IsHitDamageEffect(effect);
                if (IsPeriodicDamageEffect(effect))
                    periodMs = std::max<uint32>(periodMs, effect.ApplyAuraPeriod ? effect.ApplyAuraPeriod : 1000);
            }
            entry.PeriodMs = periodMs;
            if (Creature const* const creature = enemy->ToCreature())
                entry.Boss = creature->IsDungeonBoss() || creature->isWorldBoss();
            if (!members.empty())
                entry.Interruptible = info->CanBeInterrupted(members.front(), enemy);
            bool const area = SpellHasAreaHit(enemy, info);
            for (Player* const member : members)
            {
                uint32 splitOver = 1;
                float const share = IncomingShare(enemy, info, member, group,
                    spell ? spell->m_targets.GetUnitTargetGUID() : ObjectGuid::Empty,
                    spell && spell->m_targets.HasDst() ? spell->m_targets.GetDstPos() : nullptr, smartTarget, maxDist, splitOver);
                if (share <= 0.0f)
                    continue;
                TL::Target target;
                target.Member = member->GetGUID();
                target.Name = member->GetName();
                target.Share = share;
                target.SplitOver = splitOver;
                WorldLocation const* const dest = spell && spell->m_targets.HasDst() ? spell->m_targets.GetDstPos() : nullptr;
                target.ImpactMs = landMs + SpellHitDelayMs(enemy, info, member, dest);
                if (target.ImpactMs > horizonMs && !periodMs)
                    continue;
                bool learned = false;
                float const raw = EstimateHitDamage(enemy, info, member, spell, learned);
                float const factor = share * (chance < 100 ? float(chance) / 100.0f : 1.0f);
                target.Halved = predict && castTime && info->CanBeInterrupted(member, enemy) && partyInterruptReady();
                float const half = target.Halved ? 0.5f : 1.0f;
                target.HitDamage = raw * factor * half;
                target.Learned = learned;
                target.Total = target.HitDamage;
                target.Hits = 1.0f;
                target.TickStartMs = target.ImpactMs;

                float total = 0.0f, hits = 0.0f, duration = 0.0f;
                uint32 casts = 0;
                if (enemy->IsCreature() && sBotHealPredict->LearnedCast(enemy->GetEntry(), info->Id, difficulty, total, hits, duration, casts))
                {
                    if (channelRemainingMs && duration > 0.0f)
                    {
                        float const fraction = std::clamp(float(channelRemainingMs) / duration, 0.0f, 1.0f);
                        total *= fraction;
                        hits = std::max(1.0f, hits * fraction);
                        duration = float(channelRemainingMs);
                    }
                    target.Total = total * factor * half;
                    target.Hits = std::max(1.0f, hits);
                    target.DurationMs = uint32(duration);
                    target.LearnedCast = true;
                    uint32 const interval = uint32(duration / target.Hits);
                    target.TickStartMs = channelRemainingMs ? interval : target.ImpactMs + (hasHit ? 0 : interval);
                }
                else if (periodMs)
                {
                    float const levelScale = enemy->GetDamageMultiplierForTarget(member);
                    float periodicTotal = 0.0f;
                    uint32 ticks = 0;
                    for (SpellEffectInfo const& effect : info->GetEffects())
                    {
                        if (!IsPeriodicDamageEffect(effect))
                            continue;
                        uint32 const period = effect.ApplyAuraPeriod ? effect.ApplyAuraPeriod : 1000;
                        int32 const durationMs = channelRemainingMs ? int32(channelRemainingMs) : info->GetDuration();
                        if (durationMs <= 0)
                            continue;
                        uint32 const count = std::max<uint32>(1, uint32(durationMs) / period);
                        int32 const base = int32(spell ? spell->CalculateDamage(effect, member) : effect.CalcValue(enemy, nullptr, member));
                        periodicTotal += float(enemy->SpellDamageBonusDone(member, info, base, DOT, effect, 1, spell)) * levelScale * float(count);
                        ticks = std::max(ticks, count);
                    }
                    target.Total = (raw + periodicTotal) * factor * half;
                    target.Hits = std::max(1.0f, float(ticks) + (raw > 0.0f ? 1.0f : 0.0f));
                    target.DurationMs = ticks * periodMs;
                    target.TickStartMs = channelRemainingMs ? periodMs : target.ImpactMs + (hasHit ? 0 : periodMs);
                }
                entry.Targets.push_back(std::move(target));
                entry.Interruptible = entry.Interruptible || entry.Targets.back().Halved || info->CanBeInterrupted(member, enemy);
            }
            entry.Shape = area ? TL::Shape::Area : periodMs ? TL::Shape::Periodic : TL::Shape::Single;
            if (!area && !periodMs)
                for (TL::Target const& target : entry.Targets)
                    if (target.Hits >= 1.5f)
                        entry.Shape = TL::Shape::MultiHit;
        };

        for (Unit* enemy : enemies)
        {
            // (a) A cast in progress.
            for (CurrentSpellTypes type : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
            {
                Spell* const spell = enemy->GetCurrentSpell(type);
                if (!spell)
                    continue;
                SpellState const state = spell->getState();
                if (state != SPELL_STATE_PREPARING && state != SPELL_STATE_CHANNELING)
                    continue;
                SpellInfo const* const info = spell->GetSpellInfo();
                uint32 const remaining = uint32(std::max<int32>(0, spell->GetTimer()));
                TL::Entry entry;
                entry.Caster = enemy->GetGUID();
                entry.CasterEntry = enemy->GetEntry();
                entry.CasterName = enemy->GetName();
                entry.SpellId = info->Id;
                entry.SpellName = (*info->SpellName)[LOCALE_enUS];
                entry.Source = "cast_bar";
                entry.DueMs = 0;
                entry.LandMs = remaining;
                entry.Channeled = type == CURRENT_CHANNELED_SPELL;
                fillTargets(entry, enemy, info, spell, remaining, PT_CAST_BAR, 0.0f, 100, entry.Channeled ? remaining : 0);
                bool damaging = false;
                for (TL::Target const& target : entry.Targets)
                    damaging = damaging || target.HitDamage > 0.0f || target.Total > 0.0f;
                // Item 1033 phase B: an interruptible heal or crowd-control cast with no damage is an entry too, so
                // the kick assignment ranks it.
                std::string kickWhat;
                if (!damaging && sBotTimeline->KickAssign() && SpellKickDanger(info, kickWhat) <= 3 && info->CanBeInterrupted(anchor, enemy))
                {
                    entry.Interruptible = true;
                    damaging = true;
                }
                if (damaging)
                    list->Entries.push_back(std::move(entry));
            }

            // (c) The casts the enemy's scripts will start.
            if (predict)
            {
                std::vector<PredictedCast> predicted;
                CollectPredictedCasts(enemy, horizonMs, predicted);
                for (PredictedCast const& p : predicted)
                {
                    TL::Entry entry;
                    entry.Caster = enemy->GetGUID();
                    entry.CasterEntry = enemy->GetEntry();
                    entry.CasterName = enemy->GetName();
                    entry.SpellId = p.Info->Id;
                    entry.SpellName = (*p.Info->SpellName)[LOCALE_enUS];
                    entry.Source = p.Source;
                    entry.EventId = p.EventId;
                    entry.TargetKind = p.Target;
                    entry.MaxDist = p.MaxDist;
                    entry.HpPct = p.HpPct;
                    entry.BandPct = p.BandPct;
                    entry.DrainPctPerSec = p.DrainPctPerSec;
                    entry.Chance = p.Chance;
                    entry.DueMs = p.DueMs;
                    entry.LandMs = p.LandMs;
                    fillTargets(entry, enemy, p.Info, nullptr, p.LandMs, p.Target, p.MaxDist, p.Chance, 0);
                    list->Entries.push_back(std::move(entry));
                }
            }

            // (b) The melee swing stream on a member.
            Unit* const victim = enemy->GetVictim();
            Player* victimMember = nullptr;
            for (Player* const member : members)
                if (member == victim)
                    victimMember = member;
            if (victimMember && enemy->IsEngaged())
            {
                TL::Entry entry;
                entry.Caster = enemy->GetGUID();
                entry.CasterEntry = enemy->GetEntry();
                entry.CasterName = enemy->GetName();
                entry.SpellId = 0;
                entry.SpellName = "melee";
                entry.Source = "melee";
                entry.DueMs = enemy->getAttackTimer(BASE_ATTACK);
                entry.LandMs = entry.DueMs;
                entry.IntervalMs = std::max<uint32>(1, enemy->GetBaseAttackTime(BASE_ATTACK));
                entry.InRange = enemy->HasUnitState(UNIT_STATE_MELEE_ATTACKING) && enemy->IsWithinMeleeRange(victimMember);
                float const levelScale = enemy->GetDamageMultiplierForTarget(victimMember);
                float const average = (float(*enemy->m_unitData->MinDamage) + float(*enemy->m_unitData->MaxDamage)) / 2.0f * levelScale;
                uint32 const reduced = Unit::IsDamageReducedByArmor(SPELL_SCHOOL_MASK_NORMAL)
                    ? Unit::CalcArmorReducedDamage(enemy, victimMember, uint32(std::max(0.0f, average)), nullptr, BASE_ATTACK)
                    : uint32(std::max(0.0f, average));
                TL::Target target;
                target.Member = victimMember->GetGUID();
                target.Name = victimMember->GetName();
                target.Share = 1.0f;
                target.ImpactMs = entry.DueMs;
                target.TickStartMs = entry.DueMs;
                target.HitDamage = float(reduced);
                float total = 0.0f, hits = 0.0f, duration = 0.0f;
                uint32 casts = 0;
                if (periodicCounting && enemy->IsCreature() && sBotHealPredict->LearnedCast(enemy->GetEntry(), 0, difficulty, total, hits, duration, casts))
                {
                    target.HitDamage = total;
                    target.LearnedCast = true;
                }
                // Every swing is not a landed hit: the learned share of landed swings for this creature and victim role.
                if (enemy->IsCreature())
                    target.HitDamage *= sBotHealPredict->LandedShare(enemy->GetEntry(), difficulty, sBotLfgMgr->IsPartyTank(victimMember));
                target.Total = target.HitDamage;
                entry.Targets.push_back(std::move(target));
                list->Entries.push_back(std::move(entry));
            }
        }

        // The survival projection of every member over the horizon.
        uint32 const survivalMs = sBotTimeline->HorizonMs();
        uint32 const windowMs = sBotTimeline->HealWindowMs();
        float const range = sConfigMgr->GetFloatDefault("Bot.Heal.Range", BOT_HEAL_RANGE);
        // A healer counts for a member while it is alive, inside Bot.Heal.Range, in line of sight and holds 10% mana.
        auto const canHeal = [range](Player* healer, Player* member)
        {
            if (!healer->IsAlive() || !healer->IsWithinDistInMap(member, range) || !healer->IsWithinLOSInMap(member))
                return false;
            int32 const maxMana = healer->GetMaxPower(POWER_MANA);
            return !maxMana || healer->GetPower(POWER_MANA) * 10 >= int32(maxMana);
        };

        // (a) Each party healer's heal cast in progress: the members it reaches and what it lands on each.
        struct CastHit { Player* Healer; HealHit Hit; SpellInfo const* Cast; };
        std::vector<CastHit> castHits;
        std::map<ObjectGuid, uint32> healerLandMs;      // the land time of each healer's heal cast in progress
        for (Player* const healer : members)
        {
            if (!sBotRotationMgr->IsPartyHealer(healer))
                continue;
            for (CurrentSpellTypes type : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
            {
                Spell* const spell = healer->GetCurrentSpell(type);
                if (!spell)
                    continue;
                SpellState const state = spell->getState();
                if (state != SPELL_STATE_PREPARING && state != SPELL_STATE_CHANNELING)
                    continue;
                SpellInfo const* const info = spell->GetSpellInfo();
                if (!SpellHealsOrShields(info))
                    continue;
                uint32 const remaining = uint32(std::max<int32>(0, spell->GetTimer()));
                bool const channeled = type == CURRENT_CHANNELED_SPELL;
                uint32& landMs = healerLandMs[healer->GetGUID()];
                landMs = std::max(landMs, remaining);
                std::vector<HealHit> hits;
                CollectHealEffects(healer, info, spell->m_targets.GetUnitTarget(), members, channeled ? 0 : remaining, remaining, channeled,
                    survivalMs, 1.0f, 0, hits);
                for (HealHit const& hit : hits)
                    if (canHeal(healer, hit.Member))
                        castHits.push_back({ healer, hit, info });
            }
        }

        for (Player* const member : members)
        {
            TL::Member projection;
            projection.Guid = member->GetGUID();
            projection.Name = member->GetName();
            projection.Health = member->GetHealth();
            projection.MaxHealth = std::max<uint64>(1, member->GetMaxHealth());

            // The damage landing on the member, hit by hit at its land time.
            using Ev = TL::PathEvent;   // Kind: 0 damage, 1 heal, 2 shield
            std::vector<Ev> events;
            for (uint32 i = 0; i < list->Entries.size(); ++i)
            {
                TL::Entry const& entry = list->Entries[i];
                for (uint32 t = 0; t < entry.Targets.size(); ++t)
                {
                    TL::Target const& target = entry.Targets[t];
                    if (target.Member != member->GetGUID())
                        continue;
                    if (!entry.SpellId)
                    {
                        if (!entry.InRange || target.HitDamage <= 0.0f)
                            continue;
                        for (uint32 at = entry.DueMs; at <= survivalMs; at += std::max<uint32>(1, entry.IntervalMs))
                            events.push_back({ at, 0, target.HitDamage, int32(i), t });
                    }
                    else if (!periodicCounting)
                    {
                        if (target.ImpactMs <= survivalMs && target.HitDamage > 0.0f)
                            events.push_back({ target.ImpactMs, 0, target.HitDamage, int32(i), t });
                    }
                    else if (target.Hits < 1.5f)
                    {
                        if (target.ImpactMs <= survivalMs && target.Total > 0.0f)
                            events.push_back({ target.ImpactMs, 0, target.Total, int32(i), t });
                    }
                    else
                    {
                        uint32 const hits = uint32(std::lround(target.Hits));
                        uint32 const interval = target.DurationMs / std::max<uint32>(1, hits);
                        for (uint32 k = 0; k < hits; ++k)
                        {
                            uint32 const at = target.TickStartMs + k * interval;
                            if (at <= survivalMs && target.Total > 0.0f)
                                events.push_back({ at, 0, target.Total / float(hits), int32(i), t });
                        }
                    }
                }
            }

            auto const addPart = [&](char const* kind, std::string const& healer, uint32 spell, std::string const& name, float amount, uint32 at, uint32 ticks)
            {
                TL::HealPart part;
                part.Kind = kind;
                part.Healer = healer;
                part.SpellId = spell;
                part.SpellName = name;
                part.Amount = amount;
                part.AtMs = at;
                part.Ticks = ticks;
                projection.Healing += amount;
                projection.Parts.push_back(std::move(part));
            };
            std::vector<ObjectGuid> healersCounted;
            auto const countHealer = [&](Player* healer)
            {
                if (std::find(healersCounted.begin(), healersCounted.end(), healer->GetGUID()) == healersCounted.end())
                    healersCounted.push_back(healer->GetGUID());
            };

            // (a) casts in progress that reach the member
            for (CastHit const& castHit : castHits)
            {
                if (castHit.Hit.Member != member)
                    continue;
                std::string name = (*castHit.Cast->SpellName)[LOCALE_enUS];
                if (castHit.Hit.HealSpell != castHit.Cast->Id)
                    name += Trinity::StringFormat(" via {}", castHit.Hit.HealSpell);
                addPart(castHit.Hit.Shield ? "shield" : "cast", castHit.Healer->GetName(), castHit.Cast->Id, name, castHit.Hit.Amount, castHit.Hit.AtMs, castHit.Hit.Ticks);
                countHealer(castHit.Healer);
                if (castHit.Hit.Shield)
                    events.push_back({ castHit.Hit.AtMs, 2, castHit.Hit.Amount, -1, 0 });
                else
                    for (uint32 k = 0; k < castHit.Hit.Ticks; ++k)
                        events.push_back({ castHit.Hit.AtMs + k * castHit.Hit.PeriodMs, 1, castHit.Hit.Amount / float(castHit.Hit.Ticks), -1, 0 });
            }

            // (b) hot ticks and absorb shields already on the member
            for (AuraEffect const* const auraEffect : member->GetAuraEffectsByType(SPELL_AURA_PERIODIC_HEAL))
            {
                Player* caster = nullptr;
                for (Player* const candidate : members)
                    if (candidate->GetGUID() == auraEffect->GetCasterGUID())
                        caster = candidate;
                int32 const period = auraEffect->GetPeriod();
                if (!caster || period <= 0)
                    continue;
                int32 const duration = auraEffect->GetBase()->GetDuration();
                int32 value = caster->SpellHealingBonusDone(member, auraEffect->GetSpellInfo(), auraEffect->GetAmountAsInt(), DOT,
                    auraEffect->GetSpellEffectInfo(), auraEffect->GetBase()->GetStackAmount(), nullptr, auraEffect);
                value = member->SpellHealingBonusTaken(caster, auraEffect->GetSpellInfo(), value, DOT);
                if (value <= 0)
                    continue;
                uint32 ticks = 0, first = 0;
                for (int32 at = std::max(1, auraEffect->GetPeriodicTimer()); at <= int32(survivalMs) && (duration < 0 || at <= duration); at += period)
                {
                    if (!ticks)
                        first = uint32(at);
                    events.push_back({ uint32(at), 1, float(value), -1, 0 });
                    ++ticks;
                }
                if (ticks)
                    addPart("hot", caster->GetName(), auraEffect->GetId(), (*auraEffect->GetSpellInfo()->SpellName)[LOCALE_enUS], float(value) * float(ticks), first, ticks);
            }
            for (AuraEffect const* const auraEffect : member->GetAuraEffectsByType(SPELL_AURA_SCHOOL_ABSORB))
            {
                if (auraEffect->GetAmount() <= 0)
                    continue;
                Unit* const caster = auraEffect->GetCaster();
                addPart("shield", caster ? caster->GetName() : std::string("?"), auraEffect->GetId(), (*auraEffect->GetSpellInfo()->SpellName)[LOCALE_enUS],
                    float(auraEffect->GetAmount()), 0, 1);
                events.push_back({ 0, 2, float(auraEffect->GetAmount()), -1, 0 });
            }

            // (c) the member's measured healing from the party's healers, over the window, for the rest of the horizon
            for (Player* const healer : members)
            {
                if (!sBotRotationMgr->IsPartyHealer(healer) || !canHeal(healer, member))
                    continue;
                uint64 amount = 0;
                if (!sBotTimeline->MeasuredHealing(healer->GetGUID(), member->GetGUID(), now, windowMs, amount))
                    continue;
                float const perMs = float(amount) / float(windowMs);
                constexpr uint32 STEP_MS = 250;
                // From the land time of the healer's own cast in progress (0 when it is not casting).
                auto const landItr = healerLandMs.find(healer->GetGUID());
                uint32 const fromMs = landItr != healerLandMs.end() ? landItr->second : 0;
                for (uint32 at = std::max(STEP_MS, (fromMs + STEP_MS - 1) / STEP_MS * STEP_MS); at <= survivalMs; at += STEP_MS)
                    events.push_back({ at, 1, perMs * float(STEP_MS), -1, 0 });
                addPart("measured", healer->GetName(), 0, "", perMs * float(survivalMs > fromMs ? survivalMs - fromMs : 0), fromMs, 1);
                countHealer(healer);
            }
            projection.Healers = uint32(healersCounted.size());
            for (char const* kind : { "cast", "hot", "shield", "measured" })
                for (TL::HealPart const& part : projection.Parts)
                    if (std::string_view(part.Kind) == kind)
                    {
                        projection.HealSource += projection.HealSource.empty() ? "" : "+";
                        projection.HealSource += kind;
                        break;
                    }
            if (projection.HealSource.empty())
                projection.HealSource = "none";

            // The path in time order: damage at each hit's land time, healing at its land/tick time, health capped at
            // the maximum at every step, shields absorbing before health.
            std::stable_sort(events.begin(), events.end(), [](Ev const& a, Ev const& b) { return a.Ms != b.Ms ? a.Ms < b.Ms : a.Kind == 0 && b.Kind != 0; });
            projection.Events = events;
            float const maxHealth = float(projection.MaxHealth);
            float const floorAbs = maxHealth * float(sBotTimeline->DeadlyFloorPct()) / 100.0f;
            // One walk of the path; \a unhalve doubles the halved damage of that entry (item 1033 phase B: the
            // entry as it lands when its kick is not made), -1 walks the list as it is.
            struct Walk { float Health = 0.0f, Lowest = 0.0f, Damage = 0.0f; int32 Crossing = -1; uint32 CrossingTarget = 0; };
            auto const walk = [&](int32 unhalve)
            {
                Walk w;
                w.Health = float(projection.Health);
                w.Lowest = w.Health;
                float shield = 0.0f;
                for (Ev const& ev : events)
                {
                    if (ev.Kind == 2)
                        shield += ev.Amount;
                    else if (ev.Kind == 1)
                        w.Health = std::min(maxHealth, w.Health + ev.Amount);
                    else
                    {
                        float amount = ev.Amount;
                        if (ev.Entry == unhalve && list->Entries[uint32(ev.Entry)].Targets[ev.TargetIndex].Halved)
                            amount *= 2.0f;
                        w.Damage += amount;
                        float const absorbed = std::min(shield, amount);
                        shield -= absorbed;
                        w.Health -= amount - absorbed;
                        w.Lowest = std::min(w.Lowest, w.Health);
                        if (w.Crossing < 0 && w.Health < floorAbs)
                        {
                            w.Crossing = ev.Entry;
                            w.CrossingTarget = ev.TargetIndex;
                        }
                        if (w.Health <= 0.0f)
                            break;
                    }
                }
                return w;
            };
            Walk const base = walk(-1);
            projection.DamageWithinHorizon = base.Damage;
            projection.ProjectionPct = base.Health * 100.0f / maxHealth;
            projection.LowestPct = base.Lowest * 100.0f / maxHealth;
            projection.Deadly = base.Lowest < floorAbs && projection.Health > 0;
            if (projection.Deadly && base.Crossing >= 0)
            {
                projection.Drivers.push_back(uint32(base.Crossing));
                list->Entries[uint32(base.Crossing)].Targets[base.CrossingTarget].Deadly = true;
                list->Entries[uint32(base.Crossing)].Deadly = true;
            }
            // Deadly if unkicked: an entry with halved damage on this member, walked at its full damage.
            for (uint32 i = 0; i < list->Entries.size(); ++i)
            {
                TL::Entry& entry = list->Entries[i];
                for (uint32 t = 0; t < entry.Targets.size(); ++t)
                {
                    TL::Target& target = entry.Targets[t];
                    if (target.Member != member->GetGUID() || projection.Health == 0)
                        continue;
                    if (!target.Halved)
                    {
                        if (target.Deadly)
                            target.DeadlyIfUnkicked = entry.DeadlyIfUnkicked = true;
                        continue;
                    }
                    Walk const full = walk(int32(i));
                    if (full.Lowest < floorAbs && (!projection.Deadly || full.Crossing == int32(i)))
                        target.DeadlyIfUnkicked = entry.DeadlyIfUnkicked = true;
                }
            }
            list->Members.push_back(std::move(projection));
        }
        // The kick danger rank of each interruptible entry and why (`.bots timeline`, the kick assignment).
        for (TL::Entry& entry : list->Entries)
            if (entry.Interruptible && entry.SpellId)
                if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.SpellId, map->GetDifficultyID()))
                    entry.KickRank = uint8(EntryKickDanger(entry, info, entry.KickReason));
        // What the party's members really did against the casts that read the projection (the follow-ups).
        for (Player* const member : members)
            sBotTimeline->Observe(member->GetGUID(), member->GetHealthPct(), true, now);
        if (group)
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const partyMember = reference.GetSource())
                    if (partyMember->GetMap() == map && !partyMember->IsAlive())
                        sBotTimeline->Observe(partyMember->GetGUID(), 0.0f, false, now);
        return list;
    }

    /// The fresh list of \a member's party on its map, built by the first reader of a refresh period.
    BotTimeline::ListPtr AcquireTimeline(Unit* member)
    {
        Player* const memberPlayer = member->ToPlayer();
        if (!memberPlayer || !member->GetMap())
            return nullptr;
        Group const* const group = memberPlayer->GetGroup();
        ObjectGuid const key = group ? group->GetGUID() : memberPlayer->GetGUID();
        uint64 const mapKey = (uint64(member->GetMap()->GetInstanceId()) << 32) | member->GetMap()->GetId();
        uint32 const now = GameTime::GetGameTimeMS();
        if (BotTimeline::ListPtr fresh = sBotTimeline->Fresh(key, mapKey, now))
            return fresh;
        std::shared_ptr<BotTimeline::List> list = BuildTimeline(group, memberPlayer, key, mapKey);
        sBotTimeline->Publish(list);
        return list;
    }
}

float BotRotationMgr::IncomingCastPct(Player const* bot, Unit* member, uint32 horizonMs, std::vector<HealProjection::Cast>* out,
    uint32 sumWithinMs) const
{
    if (!member || !member->IsAlive())
        return 0.0f;
    if (!sBotTimeline->IsEnabled() || !member->IsPlayer())
        return IncomingCastPctLegacy(bot, member, horizonMs, out, sumWithinMs);

    // Item 1033: every reader of a refresh period reads the party's one list.
    BotTimeline::ListPtr const list = AcquireTimeline(member);
    if (!list)
        return IncomingCastPctLegacy(bot, member, horizonMs, out, sumWithinMs);
    float const maxHealth = float(std::max<uint64>(1, member->GetMaxHealth()));
    bool const predict = sBotHealPredict->IsIncomingEnabled();
    bool const periodic = sBotTimeline->PeriodicCounting();
    uint32 const age = GameTime::GetGameTimeMS() - list->BuiltMs;
    Group const* const group = member->ToPlayer()->GetGroup();
    bool const logPredictions = bot && predict && sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false);

    float total = 0.0f;
    for (BotTimeline::Entry const& entry : list->Entries)
    {
        if (!entry.SpellId)
            continue;
        bool const castBar = IsCastBarSource(entry);
        if (!castBar)
        {
            if (!predict)
                continue;
            if (logPredictions)
                if (Unit* const caster = ObjectAccessor::GetUnit(*member, entry.Caster))
                    if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.SpellId, caster->GetMap()->GetDifficultyID()))
                        LogPredictedCast(bot, caster, info->Id, entry.Source, entry.EventId, entry.TargetKind,
                            entry.DueMs > age ? entry.DueMs - age : 0, entry.LandMs > age ? entry.LandMs - age : 0, entry.HpPct, entry.BandPct,
                            entry.DrainPctPerSec, group, entry.MaxDist);
        }
        BotTimeline::Target const* target = nullptr;
        for (BotTimeline::Target const& candidate : entry.Targets)
            if (candidate.Member == member->GetGUID())
                target = &candidate;
        if (!target)
            continue;
        uint32 const hitMs = target->ImpactMs > age ? target->ImpactMs - age : 0;
        uint32 const sumMs = std::min(sumWithinMs, horizonMs);
        float const listDamage = TimelineDamageWithin(entry, *target, age, horizonMs, periodic);
        // A direct hit (item 995's terms) is listed while it lands within the horizon.
        if (!periodic && hitMs > horizonMs)
            continue;
        if (periodic && listDamage <= 0.0f && hitMs > horizonMs)
            continue;
        if (castBar && listDamage <= 0.0f)
            continue;
        float const sumDamage = TimelineDamageWithin(entry, *target, age, sumMs, periodic);
        total += sumDamage * 100.0f / maxHealth;
        if (out)
        {
            HealProjection::Cast cast;
            cast.SpellId = entry.SpellId;
            cast.Caster = entry.CasterName;
            cast.Pct = listDamage * 100.0f / maxHealth;
            cast.InSeconds = float(castBar ? (entry.LandMs > age ? entry.LandMs - age : 0) : (entry.DueMs > age ? entry.DueMs - age : 0)) / 1000.0f;
            cast.LandsInSeconds = float(hitMs) / 1000.0f;
            cast.Source = castBar ? nullptr : entry.Source;
            cast.SplitOver = target->SplitOver;
            cast.Learned = target->Learned;
            cast.Halved = target->Halved;
            out->push_back(std::move(cast));
        }
    }
    return total;
}

float BotRotationMgr::IncomingCastPctLegacy(Player const* bot, Unit* member, uint32 horizonMs, std::vector<HealProjection::Cast>* out,
    uint32 sumWithinMs) const
{
    if (!member || !member->IsAlive())
        return 0.0f;
    float const maxHealth = float(std::max<uint64>(1, member->GetMaxHealth()));
    bool const predict = sBotHealPredict->IsIncomingEnabled();

    // The enemy set: every party member's attackers (the member's own when it has no party).
    std::vector<Unit*> enemies;
    auto const addAttackers = [&](Unit const* unit)
    {
        for (Unit* attacker : unit->getAttackers())
            if (attacker && attacker->IsAlive() && attacker->GetMap() == member->GetMap()
                && std::find(enemies.begin(), enemies.end(), attacker) == enemies.end())
                enemies.push_back(attacker);
    };
    Player const* const memberPlayer = member->ToPlayer();
    Group const* const group = memberPlayer ? memberPlayer->GetGroup() : (bot ? bot->GetGroup() : nullptr);
    if (group)
    {
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const partyMember = reference.GetSource())
                if (partyMember->GetMap() == member->GetMap())
                    addAttackers(partyMember);
    }
    else
        addAttackers(member);

    // Item 995 (4): an interruptible cast is expected at half its damage while a party bot has an
    // interrupt ready. Asked at most once per call.
    int8 interruptReady = -1;
    auto const partyInterruptReady = [&]() -> bool
    {
        if (interruptReady < 0)
        {
            interruptReady = 0;
            if (group)
                for (GroupReference const& reference : group->GetMembers())
                {
                    Player* const partyMember = reference.GetSource();
                    if (partyMember && partyMember->IsAlive() && partyMember->GetMap() == member->GetMap()
                        && sBotMgr->IsBotLoggedIn(partyMember->GetGUID()) && InterruptKickReady(partyMember))
                    {
                        interruptReady = 1;
                        break;
                    }
                }
        }
        return interruptReady == 1;
    };
    auto const halve = [&](Unit* caster, SpellInfo const* info) -> bool
    {
        return predict && info->CalcCastTime() > 0 && info->CanBeInterrupted(member, caster) && partyInterruptReady();
    };

    float total = 0.0f;
    for (Unit* enemy : enemies)
    {
        // (a) A cast in progress that lands on the member within the horizon.
        for (CurrentSpellTypes type : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
        {
            Spell* const spell = enemy->GetCurrentSpell(type);
            if (!spell)
                continue;
            SpellState const state = spell->getState();
            if (state != SPELL_STATE_PREPARING && state != SPELL_STATE_CHANNELING)
                continue;
            int32 const remainingMs = std::max<int32>(0, spell->GetTimer());
            SpellInfo const* const info = spell->GetSpellInfo();
            WorldLocation const* const dest = spell->m_targets.HasDst() ? spell->m_targets.GetDstPos() : nullptr;
            // The hit on the member is the cast's end plus the missile's flight to it.
            uint32 const hitMs = uint32(remainingMs) + SpellHitDelayMs(enemy, info, member, dest);
            if (hitMs > horizonMs)
                continue;
            uint32 splitOver = 1;
            float const share = IncomingShare(enemy, info, member, group, spell->m_targets.GetUnitTargetGUID(), dest, -1, 0.0f, splitOver);
            if (share <= 0.0f)
                continue;
            bool learned = false;
            float damage = EstimateHitDamage(enemy, info, member, spell, learned) * share;
            bool const halved = halve(enemy, info);
            if (halved)
                damage *= 0.5f;
            if (damage <= 0.0f)
                continue;

            float const pct = damage * 100.0f / maxHealth;
            if (hitMs <= sumWithinMs)
                total += pct;
            if (out)
            {
                HealProjection::Cast cast;
                cast.SpellId = info->Id;
                cast.Caster = enemy->GetName();
                cast.Pct = pct;
                cast.InSeconds = float(remainingMs) / 1000.0f;
                cast.LandsInSeconds = float(hitMs) / 1000.0f;
                cast.Learned = learned;
                cast.Halved = halved;
                out->push_back(std::move(cast));
            }
        }

        // (c) Item 995: the casts the enemy's SmartAI timers will start, landing within the horizon.
        if (!predict)
            continue;
        std::vector<PredictedCast> predicted;
        CollectPredictedCasts(enemy, horizonMs, predicted);
        for (PredictedCast const& p : predicted)
        {
            uint32 splitOver = 1;
            float const share = IncomingShare(enemy, p.Info, member, group, ObjectGuid::Empty, nullptr, p.Target, p.MaxDist, splitOver);
            if (bot && sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false))
                LogPredictedCast(bot, enemy, p.Info->Id, p.Source, p.EventId, p.Target, p.DueMs, p.LandMs,
                    p.HpPct, p.BandPct, p.DrainPctPerSec, group, p.MaxDist);
            if (share <= 0.0f)
                continue;
            bool learned = false;
            float damage = EstimateHitDamage(enemy, p.Info, member, nullptr, learned) * share;
            if (p.Chance < 100)
                damage *= float(p.Chance) / 100.0f;
            bool const halved = halve(enemy, p.Info);
            if (halved)
                damage *= 0.5f;
            float const pct = damage * 100.0f / maxHealth;
            uint32 const hitMs = p.LandMs + SpellHitDelayMs(enemy, p.Info, member, nullptr);
            if (hitMs > horizonMs)
                continue;
            if (hitMs <= sumWithinMs)
                total += pct;
            if (out)
            {
                HealProjection::Cast cast;
                cast.SpellId = p.Info->Id;
                cast.Caster = enemy->GetName();
                cast.Pct = pct;
                cast.InSeconds = float(p.DueMs) / 1000.0f;
                cast.LandsInSeconds = float(hitMs) / 1000.0f;
                cast.Source = p.Source;
                cast.SplitOver = splitOver;
                cast.Learned = learned;
                cast.Halved = halved;
                out->push_back(std::move(cast));
            }
        }
    }
    return total;
}

void BotRotationMgr::LogPredictedCast(Player const* bot, Unit* caster, uint32 spellId, char const* source, uint32 eventId,
    int32 smartTarget, uint32 dueMs, uint32 landMs, float hpPct, uint32 bandPct, float drainPctPerSec, Group const* group,
    float maxDist) const
{
    // One line per prediction: the caster, its event and the second the cast is due.
    uint32 const nowMs = GameTime::GetGameTimeMS();
    uint64 const key = (uint64(caster->GetGUID().GetCounter()) << 24) ^ (uint64(eventId) << 16) ^ uint64((nowMs + dueMs) / 1000)
        ^ (uint64(spellId) << 40);
    {
        std::lock_guard<std::mutex> lock(_predictLogMutex);
        auto& logged = _predictLogged[bot->GetGUID()];
        // Forget the predictions older than a minute.
        if (logged.size() > 64)
            std::erase_if(logged, [nowMs](auto const& entry) { return nowMs - entry.second > 60000; });
        if (!logged.emplace(key, nowMs).second)
            return;
    }

    SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, caster->GetMap()->GetDifficultyID());
    std::string victims;
    uint32 count = 0;
    uint32 hitMs = 0;   // the first victim's hit when the missile's flight puts it after the cast's end
    float const maxHealthScale = 100.0f;
    if (group && info)
    {
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const partyMember = reference.GetSource();
            if (!partyMember || !partyMember->IsAlive() || partyMember->GetMap() != caster->GetMap())
                continue;
            uint32 splitOver = 1;
            float const share = IncomingShare(caster, info, partyMember, group, ObjectGuid::Empty, nullptr, smartTarget, maxDist, splitOver);
            if (share <= 0.0f)
                continue;
            bool learned = false;
            float const damage = EstimateHitDamage(caster, info, partyMember, nullptr, learned) * share;
            // The absolute amounts behind the percentage: the learned store's average and hit count,
            // and the SpellInfo estimate (the store skipped), both before the victim share.
            float average = 0.0f;
            uint32 hits = 0;
            bool const seen = caster->IsCreature() && sBotHealPredict->Learned(caster->GetEntry(), spellId,
                uint8(caster->GetMap()->GetDifficultyID()), average, hits);
            bool unused = false;
            float const estimate = EstimateHitDamage(caster, info, partyMember, nullptr, unused, true);
            victims += Trinity::StringFormat("{}'{}' {:.1f}%{} [damage {:.0f}; store {}; SpellInfo estimate {:.0f}]",
                victims.empty() ? "" : ", ", partyMember->GetName(),
                damage * maxHealthScale / float(std::max<uint64>(1, partyMember->GetMaxHealth())), learned ? " learned" : "",
                damage, seen ? Trinity::StringFormat("avg {:.0f} over {} hits", average, hits) : std::string("empty"), estimate * share);
            uint32 const delayMs = SpellHitDelayMs(caster, info, partyMember, nullptr);
            if (delayMs)
            {
                victims += Trinity::StringFormat(" [hit_ms {}; distance {:.1f}]", landMs + delayMs, caster->GetDistance(partyMember));
                if (!hitMs)
                    hitMs = landMs + delayMs;
            }
            ++count;
        }
    }
    char const* const how = smartTarget == PT_VICTIM ? "victim"
        : smartTarget == PT_RANDOM ? "random hostile"
        : smartTarget == PT_RANDOM_NOT_TOP ? "random hostile not top"
        : "area";
    BotEvent ev("Combat", "heal", "enemy_timer");
    ev.Bot(bot).Str("caster", caster->GetName()).UInt("entry", caster->GetEntry()).Str("source", source).UInt("event", eventId)
        .UInt("spell", spellId).UInt("cast_ms", dueMs).UInt("land_ms", landMs).Str("target_kind", how);
    if (hitMs)
        ev.UInt("hit_ms", hitMs);
    if (std::string_view(source) == "health_pct")
        ev.Real("health_pct", hpPct).UInt("band_pct", bandPct).Real("drain_pct_per_sec", drainPctPerSec);
    if (count > 1 && (smartTarget == PT_RANDOM || smartTarget == PT_RANDOM_NOT_TOP))
        ev.UInt("split_over", count);
    ev.UInt("victim_count", count).Str("victims", victims.empty() ? std::string("nobody in the party") : victims).Emit();
}

float BotRotationMgr::ProjectedHealthPct(Player const* bot, Unit* member, HealProjection* out) const
{
    float const nowPct = member ? member->GetHealthPct() : 0.0f;
    if (out)
    {
        *out = HealProjection();
        out->NowPct = nowPct;
        out->ProjectedPct = nowPct;
    }
    if (!member || !member->IsAlive() || !sBotHealPredict->IsEnabled())
        return nowPct;

    float const maxHealth = float(std::max<uint64>(1, member->GetMaxHealth()));
    uint32 const lookAheadMs = sBotHealPredict->GetPredictMs();
    float const lookAheadS = float(lookAheadMs) / 1000.0f;
    bool const predict = sBotHealPredict->IsIncomingEnabled();

    // The net rate: (healing received - damage taken) over the time the window actually covers,
    // at least 1 s, so a member hit once a moment ago does not read as an infinite rate.
    BotHealPredict::Window const window = sBotHealPredict->Read(member->GetGUID());
    float const windowS = std::max(1.0f, float(window.CoveredMs) / 1000.0f);
    float const damagePct = float(window.Damage) * 100.0f / maxHealth;
    float const healPct = float(window.Heal) * 100.0f / maxHealth;
    float const netPctPerSec = (healPct - damagePct) / windowS;

    // (a) cast bars and (c) predicted casts landing within the look-ahead.
    // The heal line (\a out) lists the predicted casts of the longest lead time too (item 995); the
    // projection counts the look-ahead's.
    std::vector<HealProjection::Cast>* const casts = out ? &out->Casts : nullptr;
    uint32 const listMs = out && predict ? std::max({ lookAheadMs, sBotHealPredict->GetLeadMs(BotHealPredict::Lead::Absorb),
        sBotHealPredict->GetLeadMs(BotHealPredict::Lead::External), sBotHealPredict->GetLeadMs(BotHealPredict::Lead::Heal) }) : lookAheadMs;
    float const incomingPct = IncomingCastPct(bot, member, listMs, casts, lookAheadMs);

    // (b) The melee swings due within the look-ahead from an attacker on the member, inside its
    // reach: the first when the attack timer runs out, then one per attack speed. Each is the
    // attacker's average weapon damage after the member's armor.
    float swingPct = 0.0f;
    float swings = 0.0f;
    BotTimeline::ListPtr const timeline = sBotTimeline->IsEnabled() && member->IsPlayer() ? AcquireTimeline(member) : nullptr;
    if (timeline)
    {
        // Item 1033: the list's melee streams on the member, inside the attacker's reach.
        uint32 const age = GameTime::GetGameTimeMS() - timeline->BuiltMs;
        for (BotTimeline::Entry const& entry : timeline->Entries)
        {
            if (entry.SpellId || !entry.InRange)
                continue;
            for (BotTimeline::Target const& target : entry.Targets)
            {
                if (target.Member != member->GetGUID())
                    continue;
                uint32 const timer = entry.DueMs > age ? entry.DueMs - age : 0;
                uint32 const speed = std::max<uint32>(1, entry.IntervalMs);
                if (timer > lookAheadMs)
                    continue;
                float const count = predict ? std::max(1.0f, float(lookAheadMs) / float(speed))
                    : float(1 + (lookAheadMs - timer) / speed);
                swings += count;
                swingPct += count * target.HitDamage * 100.0f / maxHealth;
            }
        }
    }
    else
    for (Unit* enemy : member->getAttackers())
    {
        if (!enemy || !enemy->IsAlive() || enemy->GetMap() != member->GetMap())
            continue;
        if (enemy->GetVictim() != member || !enemy->HasUnitState(UNIT_STATE_MELEE_ATTACKING)
            || !enemy->IsWithinMeleeRange(member))
            continue;
        uint32 const timer = enemy->getAttackTimer(BASE_ATTACK);
        uint32 const speed = std::max<uint32>(1, enemy->GetBaseAttackTime(BASE_ATTACK));
        if (timer > lookAheadMs)
            continue;
        // Item 997: with the predicted casts on, the first swing due and then the attacker's swing
        // rate - max(1, look-ahead / speed) - so a look-ahead that happens to straddle two swings
        // does not read as twice the melee rate; item 766 (key off) counts every swing due.
        float const count = predict ? std::max(1.0f, float(lookAheadMs) / float(speed))
            : float(1 + (lookAheadMs - timer) / speed);
        float const levelScale = enemy->GetDamageMultiplierForTarget(member);
        float const average = (float(*enemy->m_unitData->MinDamage) + float(*enemy->m_unitData->MaxDamage)) / 2.0f * levelScale;
        uint32 const reduced = Unit::IsDamageReducedByArmor(SPELL_SCHOOL_MASK_NORMAL)
            ? Unit::CalcArmorReducedDamage(enemy, member, uint32(std::max(0.0f, average)), nullptr, BASE_ATTACK)
            : uint32(std::max(0.0f, average));
        swings += count;
        swingPct += float(count) * float(reduced) * 100.0f / maxHealth;
    }

    float projected;
    float damageRate = 0.0f, healRate = 0.0f, rateLoss = 0.0f, eventsLoss = 0.0f, loss = 0.0f;
    if (!predict)
    {
        // Item 766's projection (`Bot.Heal.IncomingPredict = 0`): the window's net rate plus every
        // cast bar and swing due.
        projected = std::clamp(nowPct + netPctPerSec * lookAheadS - incomingPct - swingPct, 0.0f, 100.0f);
    }
    else
    {
        // Item 997: the loss is the larger of the window's damage rate over the look-ahead and the
        // hits already due (cast bars, predicted casts, swings) - the window's rate already holds
        // the past hits of the same sources, so the two are never added. The rate leaves out the
        // window's opening hit (one hit a moment ago is the window's start, not a rate).
        float const rateDamagePct = float(window.Damage - window.FirstDamage) * 100.0f / maxHealth;
        float const rateHealPct = float(window.Heal - window.FirstHeal) * 100.0f / maxHealth;
        damageRate = rateDamagePct / windowS;
        healRate = rateHealPct / windowS;
        rateLoss = damageRate * lookAheadS;
        eventsLoss = incomingPct + swingPct;
        loss = std::max(rateLoss, eventsLoss);
        projected = std::clamp(nowPct - loss + healRate * lookAheadS, 0.0f, 100.0f);
    }

    if (out)
    {
        out->ProjectedPct = projected;
        out->NetPctPerSec = netPctPerSec;
        out->WindowDamagePct = damagePct;
        out->WindowHealPct = healPct;
        out->WindowSeconds = windowS;
        out->WindowHits = window.Hits;
        out->SwingPct = swingPct;
        out->Swings = swings;
        out->IncomingPredict = predict;
        out->DamageRatePctPerSec = damageRate;
        out->HealRatePctPerSec = healRate;
        out->RateLossPct = rateLoss;
        out->EventsLossPct = eventsLoss;
        out->LossPct = loss;
    }
    return projected;
}

BotRotationMgr::HealPick BotRotationMgr::ResolvePartyHealTarget(Player* bot, uint8 healBandPct) const
{
    HealPick pick;

    Group* const group = bot->GetGroup();
    if (!group)
    {
        pick.Reason = "it is not in a party";
        return pick;
    }

    float const range = sConfigMgr->GetFloatDefault("Bot.Heal.Range", BOT_HEAL_RANGE);
    // The rule's band: 100 means the rule asks for no band at all, which is how a
    // "keep this up on everyone" rule (a HoT whose aura gate is the real rule)
    // says so.
    float const band = float(healBandPct);

    bool healthy = false, inFlight = false, outOfRange = false;
    float bestScore = -1.0f;
    float bestNowScore = -1.0f;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member->GetMap() != bot->GetMap() || !member->IsAlive())
            continue;

        // Item 766: the member is banded and ranked on its projected health `Bot.Heal.PredictMs`
        // ahead (equal to the health now with the key at 0). The health now still bands and ranks
        // the counterfactual pick below, which is only ever logged.
        float const nowPct = member->GetHealthPct();
        float const projectedPct = ProjectedHealthPct(bot, member);
        bool const hurtNow = nowPct < band;
        if (projectedPct >= band && !hurtNow)
        {
            healthy = true;
            continue;
        }

        // "A heal is already on them": a heal some other party member - the human
        // included - is already casting at them, or the rule's own aura gate said
        // so (that half is the rule's guard now, `not own_aura_up(...)`), so a
        // second heal here lands as overheal, which is the one thing this gate
        // exists to stop.
        if (IsHealInFlightOn(bot, member))
        {
            inFlight = true;
            continue;
        }

        if (!bot->IsWithinDistInMap(member, range) || !bot->IsWithinLOSInMap(member))
        {
            outOfRange = true;
            continue;
        }

        // Roadmap item 207: the member with the highest urgency score wins, so a
        // tank at 70% no longer outranks a damage dealer at 15% (which the old
        // tank-first rule healed over and over). The role priority is what the
        // position is worth - 100 tank, 90 a real player, 80 a healer, 50 the
        // rest - and `(100 - health%)` is how hurt the member is. A tie keeps the
        // first member the group walk reached (strict `>`), so the loop order
        // stays deterministic.
        uint8 rolePriority;
        char const* why;
        if (sBotLfgMgr->IsPartyTank(member))
        {
            rolePriority = 100;
            why = "it is the party's tank";
        }
        else if (!sBotMgr->IsBotLoggedIn(member->GetGUID()))
        {
            rolePriority = 90;
            why = "it is a player";
        }
        else if (IsPartyHealer(member))
        {
            rolePriority = 80;
            why = "it is a healer";
        }
        else
        {
            rolePriority = 50;
            why = "it has the highest urgency score";
        }

        // The pick by the health now alone (the selection before item 766), for the log.
        if (hurtNow)
        {
            float const nowScore = float(rolePriority) + (100.0f - nowPct);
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
            continue;
        }

        ++pick.Candidates;

        float const score = float(rolePriority) + (100.0f - projectedPct);
        if (!pick.Target || score > bestScore)
        {
            pick.Target = member;
            pick.Why = why;
            pick.TargetNowPct = nowPct;
            pick.TargetProjectedPct = projectedPct;
            bestScore = score;
        }
    }

    if (!pick.Target)
        pick.Reason = healthy ? "nobody in the party is below its band"
            : inFlight ? "a heal is already in flight on every hurt member"
            : outOfRange ? "every hurt member is out of range"
            : "there is nobody else in the party on this map";

    return pick;
}

SpellInfo const* BotRotationMgr::NextRotationHeal(Player* bot, BotRotationDsl::Program const& program, Unit* target,
    uint32 gcdBeforeMs, RotationHealRefusal* refusal) const
{
    // Roadmap item 232's instant-only half and its clock half, over the DSL rotation: the first rule
    // whose action is a heal that can land on *another* party member and whose own guard is true
    // **with \a target as its target** - the rule's `target_hp_pct` band, its aura gates and its
    // power gate read the member the swap is re-aiming at, which is what "the rule the rotation would
    // use on the new member" means. Inside `Bot.Heal.Range` with line of sight, and ready: off the
    // spell's own cooldown, and off the *global* cooldown or - for a swap, \a gcdBeforeMs > 0 -
    // within \a gcdBeforeMs of it. Null when no rule of the rotation can.
    //
    // The clock half exists because the two clocks are not the same thing. The per-tick path leaves
    // \a gcdBeforeMs at 0 and keeps the loop's own rule (a rule whose global cooldown has not come
    // up is not "next"), but the rule a swap weighs is one whose cooldown is the *in-flight cast's*:
    // every instant heal shares the cast's cooldown category (133, started when the cast started),
    // so "off the global cooldown" alone refuses every instant rule of every shipped rotation until
    // the cast has all but landed - the unreachability the first A/B measured
    // (`docs/evidence/232-heal-swap-verify-b`). An instant whose cooldown ends before the cast would
    // have landed is a heal that arrives earlier, not a stutter: the two 2000 ms heals a shipped
    // rotation carries (Holy Light 82326, Enveloping Mist 124682) leave 500 ms of room.
    //
    // A rule held back by its own cooldown, a band, an aura or a power gate is *not* recorded in
    // \a refusal - none of those is a clock the swap can beat. \a refusal names the first rule the
    // global cooldown alone held back, and how much of that cooldown was still running, which is
    // what lets the swap's decline line say which clock refused it instead of the bare `spell 0`
    // ("no rule of the rotation at all") the first A/B measured.
    //
    // The caller requires the answer to be an instant cast, so a swap never trades a
    // nearly-finished cast-time heal for another cast-time heal. The heal rotations are authored
    // instant-first (the `HEALER_STEPS` comment in `tools/rotation-compiler/compile_rotations.py`
    // and the rows it emitted into `bot_rotations_dsl/native/*` spell the order out: the cheap
    // instant heals first, the slow fillers behind them), which is what makes the rule this
    // returns the one the loop's next tick picks.
    float const range = sConfigMgr->GetFloatDefault("Bot.Heal.Range", BOT_HEAL_RANGE);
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

        if (!bot->IsWithinDistInMap(target, range) || !bot->IsWithinLOSInMap(target))
            continue;

        // The clock the swap buys time on, and the one it never can: the spell's *own* cooldown is
        // asked first and refused whatever \a gcdBeforeMs says.
        if (!bot->GetSpellHistory()->IsReady(spellInfo))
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

Unit* BotRotationMgr::ResolvePeelTarget(Player* bot, float range) const
{
    // Voidspark's `untaunted_enemy()`, read off the threat lists (item 998): a mob whose current
    // victim is a party member other than this bot (and not another party tank) - whatever this
    // bot's threat on it, because a mob the tank touched once and then lost is exactly the one to
    // taunt back. Excluded: the bot's own victim (the own-target rule, `target_loose`, covers it)
    // and a mob already under a taunt aura of the bot's. The order: on the healer first, then the
    // nearest, inside the rule's radius (roadmap item 344, answer 2).
    struct Candidate
    {
        Unit* Target = nullptr;
        bool OnHealer = false;
        float Distance = 0.0f;
    };
    Candidate best;

    for (Unit* const mob : BotAI::PartyFightEnemies(bot))
    {
        if (mob == bot->GetVictim() || !ThreatManager::CanHaveThreatList(mob))
            continue;
        if (!bot->IsValidAttackTarget(mob) || !bot->IsWithinDistInMap(mob, range))
            continue;
        if (mob->HasAuraTypeWithCaster(SPELL_AURA_MOD_TAUNT, bot->GetGUID()))
            continue;

        Player* const on = BotAI::LooseVictim(bot, mob);
        if (!on)
            continue;

        bool const onHealer = IsPartyHealer(on);
        float const distance = bot->GetDistance(mob);
        if (!best.Target || (onHealer && !best.OnHealer)
            || (onHealer == best.OnHealer && distance < best.Distance))
            best = Candidate{ mob, onHealer, distance };
    }

    return best.Target;
}

int64 BotRotationMgr::BotFactOf(Player* bot, BotRotationDsl::BotFact fact) const
{
    if (fact == BotRotationDsl::BotFact::Leaving)
        return sBotQuestMgr->IsLeaving(bot) ? 1 : 0;
    return 0;
}

// Roadmap item 344: the `TargetSource` seam for `untaunted_enemy(range)`, so the gate body reaches
// the same peel scan `TargetKind::Untaunted` resolves through.
Unit* BotRotationMgr::PeelTargetFiltered(Player* bot, float range) const
{
    return ResolvePeelTarget(bot, range);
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
    // Roadmap item 232, the heal swap policy - and the one piece of the rotation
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
    if (!sConfigMgr->GetBoolDefault("Bot.Heal.SwapEnabled", false))
        return false;

    // The in-instance healer's two halves (items 96/231): the bot is the party's
    // healer, the switch that can turn the healer off is on, and the party stands
    // inside an instance - the same gate every `PartyMember` rule has.
    if (!sConfigMgr->GetBoolDefault("Bot.Heal.Enabled", true))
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
    uint32 const floorMs = uint32(sConfigMgr->GetIntDefault("Bot.Heal.SwapFloorMs", BOT_HEAL_SWAP_FLOOR_MS));
    if (cast->GetRemainingCastTime() < int32(floorMs))
        return false;

    // The member the cast is aimed at - the *old* target of the swap. Only a
    // party member is a comparison base: a self cast, an untargeted cast or a
    // friendly non-member is not the run's business.
    Unit* const from = cast->m_targets.GetUnitTarget();
    if (!from || !from->IsPlayer())
        return false;

    float const delta = float(sConfigMgr->GetIntDefault("Bot.Heal.SwapDeltaPct", BOT_HEAL_SWAP_DELTA_PCT));
    float const range = sConfigMgr->GetFloatDefault("Bot.Heal.Range", BOT_HEAL_RANGE);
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
        if (!bot->IsWithinDistInMap(member, range) || !bot->IsWithinLOSInMap(member))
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

    bool const debug = sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false);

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
    // refuses every instant rule of every shipped rotation until the cast has all but landed - the
    // unreachability the first A/B measured (`docs/evidence/232-heal-swap-verify-b`). An instant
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
    uint32 const intervalMs = uint32(sConfigMgr->GetIntDefault("Bot.Heal.SwapIntervalMs", BOT_HEAL_SWAP_INTERVAL_MS));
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

namespace
{
    char const* DerivedSpellName(BotRotationDsl::DerivedSpell spell)
    {
        for (BotRotationDsl::DerivedSpellInfo const& info : BotRotationDsl::DERIVED_SPELLS)
            if (info.Id == spell)
                return info.Name;
        return "?";
    }

    /// The class taunt of \a bot, discovered from the class-ability data.
    ///
    /// The measurement that decides its shape (client DB2 build 69933, `dev-tools/wowdb2`): five of
    /// the six class taunts are class abilities that carry `SPELL_EFFECT_ATTACK_ME` themselves - 355
    /// warrior, 62124 paladin, 56222 death knight, 6795 druid, 185245 demon hunter - so the walk
    /// below finds them with no id written down anywhere.
    ///
    /// **Monk Provoke (115546) is the one exception**, and it is measured, not assumed: 115546 IS the
    /// class ability (its `SkillLineAbility` row carries class mask 0x200) but its *only* effect is
    /// `SPELL_EFFECT_DUMMY` with no `EffectTriggerSpell`, while the taunt effect
    /// (`SPELL_EFFECT_ATTACK_ME`) lives on **116189**, which the core's monk script casts and which
    /// has **no `SkillLineAbility` row at all**. There is no data relation from the monk's ability to
    /// its taunt, so the walk finds nothing for a monk: the constant below is that gap, said once,
    /// instead of 115546 pasted into the monk's rotations where it would read as a fact about the
    /// rotation rather than about the client data.
    constexpr uint32 MONK_PROVOKE = 115546;

    uint32 DiscoverClassTaunt(Player* bot)
    {
        if (bot->GetClass() == CLASS_MONK)
            return MONK_PROVOKE;

        int32 const classBit = int32(1) << (bot->GetClass() - 1);

        // A row without a class mask takes its class from its skill line, so the class's skill
        // lines come from the rows that do carry the mask - the same derivation
        // `GetResurrectSpells` makes from `SkillLineAbility`.
        std::set<uint16> classSkillLines;
        for (SkillLineAbilityEntry const* ability : sSkillLineAbilityStore)
            if (ability->ClassMask & classBit)
                classSkillLines.insert(ability->SkillLine);

        uint32 found = 0;
        for (SkillLineAbilityEntry const* ability : sSkillLineAbilityStore)
        {
            if (!ability->Spell)
                continue;
            if (!(ability->ClassMask & classBit)
                && !(!ability->ClassMask && classSkillLines.count(ability->SkillLine)))
                continue;

            SpellInfo const* const info = sSpellMgr->GetSpellInfo(uint32(ability->Spell), DIFFICULTY_NONE);
            if (!info || info->IsPassive() || info->BaseLevel > bot->GetLevel()
                || !info->HasEffect(SPELL_EFFECT_ATTACK_ME) || !bot->HasSpell(info->Id))
                continue;

            // The lowest id wins, so the pick is stable across builds and rows.
            if (!found || uint32(ability->Spell) < found)
                found = uint32(ability->Spell);
        }

        return found;
    }

    /// Item 266: the ordered variant pair a derived value-helper pick resolves through (mapper spec
    /// §1.3). `Mode` mirrors the helper's own body: 0 = `knows(primary) ? primary : knows(secondary)
    /// ? secondary : 0` (`PickKnown`, `KnownCorruption`, ...); 1 = primary when known **and** ready,
    /// else secondary when known (`DoBladeDance`); 2 = the first of the pair that is known **and**
    /// ready (`BestShadowstepSpell`/`BestRollTheBonesSpell`/`BestShurikenStormSpell`).
    struct DerivedSpec { uint32 Primary; uint32 Secondary; uint8 Mode; };
    constexpr DerivedSpec DERIVED_SPECS[] =
    {
        { 0, 0, 0 },                 // None
        { 0, 0, 0 },                 // Taunt (discovered separately)
        { 321028, 203720, 0 },       // demon_spikes: Vengeance variant, legacy 203720
        { 320962, 204021, 0 },       // fiery_brand
        { 320639, 212084, 0 },       // fel_devastation
        { 320794, 204596, 0 },       // sigil_of_flame
        { 204157, 185123, 0 },       // throw_glaive
        { 146739, 172, 0 },          // corruption: modern, legacy
        { 231811, 20707, 0 },        // soulstone
        { 193541, 348, 0 },          // immolate: Destro, generic
        { 394932, 36554, 2 },        // shadowstep: Assassination, base (known && ready)
        { 1214909, 315508, 2 },      // roll_the_bones: modern, classic (known && ready)
        { 1279401, 197835, 2 },      // shuriken_storm: modern, classic (known && ready)
        { 2825, 32182, 0 },          // bloodlust: Bloodlust, Heroism
        { 320402, 188499, 1 }        // blade_dance: Havoc when known && ready, else base
    };

    uint32 ResolveDerivedVariant(Player* bot, DerivedSpec const& spec)
    {
        auto known = [&](uint32 id) { return id != 0 && bot->HasSpell(id); };
        auto ready = [&](uint32 id)
        {
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(id, DIFFICULTY_NONE);
            SpellHistory* const history = bot->GetSpellHistory();
            return info && history && history->IsReady(info);
        };

        switch (spec.Mode)
        {
            case 2:
                if (known(spec.Primary) && ready(spec.Primary))
                    return spec.Primary;
                if (known(spec.Secondary) && ready(spec.Secondary))
                    return spec.Secondary;
                return 0;
            case 1:
                if (known(spec.Primary) && ready(spec.Primary))
                    return spec.Primary;
                return known(spec.Secondary) ? spec.Secondary : 0;
            default:
                if (known(spec.Primary))
                    return spec.Primary;
                return known(spec.Secondary) ? spec.Secondary : 0;
        }
    }
}

uint32 BotRotationMgr::ResolveDerivedSpellId(Player* bot, BotRotationDsl::DerivedSpell spell)
{
    if (!bot || uint8(spell) == 0 || uint8(spell) >= uint8(BotRotationDsl::DerivedSpell::Count))
        return 0;

    DerivedSpells& known = StateFor(bot).Derived;

    // A ready-dependent pick (`Mode` 1/2) answers about *this* tick, so it is never cached: the
    // cache only holds the known-spell picks, whose answer moves with a level-up.
    bool const readyDependent = DERIVED_SPECS[uint8(spell)].Mode != 0;
    if (!readyDependent && (!known.Scanned || known.Level != bot->GetLevel()))
    {
        // First ask, or the bot's level moved: the ability-level gate is part of the answer, so
        // every slot is recomputed in one scan. The walk is a per-bot cost, not a per-tick one.
        known = DerivedSpells{};
        known.Level = bot->GetLevel();
        known.Scanned = true;

        // Item 998: the variant walk starts after the Taunt slot. Its `DERIVED_SPECS` row is the
        // empty `{0, 0, 0}` placeholder, so walking it overwrote the discovered class taunt with 0
        // and `ready(taunt)` / `cast taunt` never fired for any tank.
        known.Id[uint8(BotRotationDsl::DerivedSpell::Taunt)] = DiscoverClassTaunt(bot);
        for (uint8 slot = uint8(BotRotationDsl::DerivedSpell::Taunt) + 1; slot < uint8(BotRotationDsl::DerivedSpell::Count); ++slot)
            if (DERIVED_SPECS[slot].Mode == 0)
                known.Id[slot] = ResolveDerivedVariant(bot, DERIVED_SPECS[slot]);
    }

    uint32 const resolved = readyDependent
        ? ResolveDerivedVariant(bot, DERIVED_SPECS[uint8(spell)])
        : known.Id[uint8(spell)];

    // `Bot.Rotation.Debug`: one line per (bot, derived spell, level) - the level resets the
    // throttle with the answer, since a level-up can move the resolved id. This is what makes the
    // per-class matrix provable from the log without a single fight.
    if (sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false)
        && SkipLogOnce(bot, 0xF0000030u | uint8(spell)))
        BotEvent("Combat", "rotation", "derived_spell").Bot(bot).Str("derived", DerivedSpellName(spell)).UInt("resolved", resolved).Emit();

    return resolved;
}

BotRotationMgr::ResurrectSpells BotRotationMgr::GetResurrectSpells(Player* bot)
{
    // Item 438: `ResurrectSpellOf` asks this of other party members (humans included), so the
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

bool BotRotationMgr::TryResurrectPartyMember(Player* bot, bool inCombat)
{
    if (!sConfigMgr->GetBoolDefault("Bot.Resurrect.Enabled", true))
        return false;

    // The in-instance party behaviour, the same gate the healer and peel kinds use
    // (roadmap items 96/221): outside an instance a dead groupmate is the corpse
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

    float const range = sConfigMgr->GetFloatDefault("Bot.Resurrect.Range", BOT_RESURRECT_RANGE);

    Player* target = nullptr;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member == bot || member->IsAlive() || !member->IsInWorld()
            || member->GetMap() != bot->GetMap())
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
    uint32 const attempts[2] = { inCombat ? spells.BattleRes : spells.OutOfCombat,
                                 inCombat ? 0u : spells.BattleRes };

    for (uint32 const spellId : attempts)
    {
        if (!spellId)
            continue;

        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!info)
            continue;
        if (!bot->GetSpellHistory()->IsReady(info) || bot->GetSpellHistory()->HasGlobalCooldown(info))
            continue;

        // The same two cast preconditions the rotation applies: a mounted caster can
        // cast nothing that is not mount-allowed, and the target must be in front.
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);
        BotAI::FaceForAction(bot, target);

        SpellCastResult result;
        {
            BotCastSiteScope const castSite(BotCastSite::Resurrect);
            result = bot->CastSpell(static_cast<WorldObject*>(target), spellId);
        }
        if (result == SPELL_CAST_OK)
        {
            BotEvent("Combat", "rotation", "resurrect").Bot(bot).Str("what", "raised").Str("target", target->GetName()).UInt("spell", spellId)
                .Bool("in_combat", inCombat).Real("distance", bot->GetDistance(target)).UInt("map", bot->GetMapId()).Emit();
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

namespace
{
    struct EnemyCountCheck
    {
        WorldObject const* Center;
        Unit const* Bot;
        float Range;

        bool operator()(Unit* unit) const
        {
            if (!unit || !unit->IsAlive())
                return false;
            if (!Center->IsWithinDist(unit, Range))
                return false;
            // Roadmap item 869: an ambient critter (the Beetles at Ruby Life Pools' landing
            // point) is attackable but is no enemy - counting it kept every
            // `enemies_within(15) == 0` rule (the first-gather table / Soulwell) false at
            // the run's landing for the whole hold. One that is fighting still counts.
            if (Creature const* const creature = unit->ToCreature())
                if (creature->GetCreatureType() == CREATURE_TYPE_CRITTER && !creature->IsInCombat())
                    return false;
            return !Bot->IsFriendlyTo(unit);
        }
    };

    uint32 CountNearbyEnemies(Player* bot, WorldObject* center, float range)
    {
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

    // Roadmap item 344, answer 3: a real hostile search at the rule's own radius, the first
    // attackable unit (grid order, as the old fixed-radius set walk) that is not already carrying
    // \a aura. The id filter is the family's `enemy_without_my_aura(id, range)`.
    Unit* FindEnemyWithoutAura(Player* bot, uint32 aura, float range)
    {
        std::vector<Unit*> units;
        EnemyCountCheck check{ bot, bot, range };
        Trinity::UnitListSearcher searcher(bot, units, check);
        Cell::VisitGridObjects(bot, searcher, range);

        for (Unit* unit : units)
            if (bot->IsValidAttackTarget(unit) && !unit->HasAura(aura))
                return unit;
        return nullptr;
    }

    // Roadmap item 469 (probe, Bot.Rotation.Debug only, no decision changes): the casting early
    // return in UpdateBot runs before the rotation's interrupt rule, so a casting bot cannot kick.
    // This logs, once per (victim cast instance, bot), an enemy cast the bot could have kicked.
    void ProbeInterruptMissedWhileCasting(Player* bot)
    {
        if (!sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false) || !sBotRotationMgr->RotationHasInterrupt(bot))
            return;

        uint8 rank = BOT_INTERRUPT_NO_RANK;
        bool scheduled = false;
        int64 const window = InterruptWindowMs(bot, rank, scheduled);

        static std::mutex probeMutex;
        static std::set<std::pair<uint64, uint64>> seen;

        std::vector<Unit*> units;
        EnemyCountCheck check{ bot, bot, 40.0f };
        Trinity::UnitListSearcher searcher(bot, units, check);
        Cell::VisitGridObjects(bot, searcher, 40.0f);

        for (Unit* unit : units)
        {
            if (!bot->IsValidAttackTarget(unit))
                continue;
            int64 remaining = 0;
            Spell* const cast = FindInterruptibleCast(unit, bot, window, remaining);
            if (!cast)
                continue;
            std::lock_guard<std::mutex> lock(probeMutex);
            if (seen.size() > 20000)
                seen.clear();
            if (!seen.emplace(cast->m_castId.GetCounter(), bot->GetGUID().GetCounter()).second)
                continue;
            Spell* const own = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL) ? bot->GetCurrentSpell(CURRENT_GENERIC_SPELL)
                : bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
            BotEvent("Combat", "rotation", "interrupt").Bot(bot).Str("what", "missed_casting").UInt("victim_entry", unit->GetEntry())
                .UInt("victim_guid", unit->GetGUID().GetCounter()).UInt("cast_id", cast->m_castId.GetCounter())
                .UInt("spell", cast->m_spellInfo ? cast->m_spellInfo->Id : 0).UInt("rank", uint32(rank)).UInt("remaining_ms", remaining)
                .UInt("own_spell", own && own->m_spellInfo ? own->m_spellInfo->Id : 0).Emit();
        }
    }

    // Roadmap item 469 (the exception): a casting bot may drop its own cast for a kick. True
    // when the bot has an interrupt rule whose kick spell is known and ready, an enemy cast is
    // inside this bot's window (claim honoured, via IsCastingInterruptible), and the bot's own
    // cast is not an item cast (the questing controller's channeled quest items, e.g. Milly's
    // Fire Extinguisher, must never be broken).
    bool CastingKickException(Player* bot)
    {
        if (!sConfigMgr->GetBoolDefault("Bot.Rotation.CastingKick", true))
            return false;

        for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
            if (Spell* own = bot->GetCurrentSpell(CurrentSpellTypes(i)))
                if (own->m_CastItem)
                    return false;

        // The rotation's kick rules resolve against the bot's current victim, so only a cast
        // on that victim can be kicked this tick; cancel at most once per cast instance.
        Unit* victim = bot->GetVictim();
        if (Unit* const assigned = sBotRotationMgr->AssignedKickCaster(bot))   // item 1033 phase B
            victim = assigned;
        if (!victim || !bot->IsValidAttackTarget(victim))
            return false;
        uint8 rank = BOT_INTERRUPT_NO_RANK;
        bool scheduled = false;
        int64 remaining = 0;
        Spell* const cast = FindInterruptibleCast(victim, bot, InterruptWindowMs(bot, rank, scheduled), remaining);
        if (!cast || !IsCastingInterruptible(victim, bot))
            return false;
        // The rotation walk last: it is the costly test, and most casting ticks have no kickable victim cast.
        if (!sBotRotationMgr->InterruptKickReady(bot))
            return false;
        static std::mutex cancelMutex;
        static std::set<std::pair<uint64, uint64>> cancelled;
        std::lock_guard<std::mutex> lock(cancelMutex);
        if (cancelled.size() > 20000)
            cancelled.clear();
        return cancelled.emplace(cast->m_castId.GetCounter(), bot->GetGUID().GetCounter()).second;
    }

    // Roadmap item 344, answer 1: the nearest ENEMY player who can fill the healer role
    // (`IsPartyHealer` answers for any player, its class/LFG-role/spec chain deciding) and is
    // casting something interruptible, inside \a range. The `kick_target` pvp pick.
    Unit* FindCastingEnemyHealer(Player* bot, float range)
    {
        std::vector<Unit*> units;
        EnemyCountCheck check{ bot, bot, range };
        Trinity::UnitListSearcher searcher(bot, units, check);
        Cell::VisitGridObjects(bot, searcher, range);

        Unit* best = nullptr;
        float bestDistance = 0.0f;
        for (Unit* unit : units)
        {
            Player* const player = unit->ToPlayer();
            if (!player || !player->IsAlive() || !bot->IsValidAttackTarget(player))
                continue;
            if (!sBotRotationMgr->IsPartyHealer(player) || !IsCastingInterruptible(player, bot))
                continue;

            float const distance = bot->GetDistance(player);
            if (!best || distance < bestDistance)
            {
                best = player;
                bestDistance = distance;
            }
        }
        return best;
    }

    // Roadmap item 344, answer 5: the party's dead in the bot's resurrect reach, filtered by
    // \a mapId (0 = any); \a priority orders the pick tank -> healer -> the rest (the family's own
    // `dead_member_priority`).
    Player* FindDeadMember(Player* bot, uint32 mapId, bool priority)
    {
        Group* const group = bot->GetGroup();
        if (!group)
            return nullptr;

        Player* first = nullptr;
        Player* firstTank = nullptr;
        Player* firstHealer = nullptr;
        std::string deadList;
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || member == bot || member->IsAlive() || member->GetMap() != bot->GetMap())
                continue;
            if (!bot->IsWithinDistInMap(member, BOT_RESURRECT_RANGE))
                continue;
            if (mapId != 0 && member->GetMapId() != mapId)
                continue;
            deadList += member->GetName() + " ";
            if (!first)
                first = member;
            if (!firstTank && sBotLfgMgr->IsPartyTank(member))
                firstTank = member;
            if (!firstHealer && sBotRotationMgr->IsPartyHealer(member))
                firstHealer = member;
        }

        if (!priority)
            return first;
        Player* const picked = firstTank ? firstTank : (firstHealer ? firstHealer : first);
        if (picked && sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false))
            BotEvent("Combat", "rotation", "resurrect").Bot(bot).Str("what", "dead_member_priority").Str("picked", picked->GetName())
                .Str("tank", firstTank ? firstTank->GetName() : "-").Str("healer", firstHealer ? firstHealer->GetName() : "-")
                .Str("first", first ? first->GetName() : "-").Str("dead_in_reach", deadList).Emit();
        return picked;
    }

    Unit* FindNearbyAttacker(Player* bot)
    {
        Unit* best = nullptr;
        float bestDistance = 0.0f;

        for (Unit* attacker : bot->getAttackers())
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
}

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

// The DSL's engine facts (roadmap item 267). Every one of these is the *existing* resolver or
// scan the row-based walker uses, so a `lowest_ally` rule and a `lowest_ally` row cannot pick
// different members, and a `party_member` heal goes through `ResolvePartyHealTarget` itself.
Unit* BotRotationMgr::UnitFor(Player* bot, Unit* victim, BotRotationDsl::TargetKind kind, uint8 healBandPct) const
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
            // Item 1033 phase B: the cast the party's assignment gave this bot, whoever its victim is, once it
            // is inside the bot's window and the kick reaches it (a stepping-in bot first walks to it).
            if (Unit* const assigned = AssignedKickCaster(bot))
            {
                uint8 assignedRank = BOT_INTERRUPT_NO_RANK;
                bool scheduled = false;
                int64 remaining = 0;
                if (assigned->IsAlive() && KickInRange(bot, ReadyKickSpell(bot), assigned)
                    && FindInterruptibleCast(assigned, bot, InterruptWindowMs(bot, assignedRank, scheduled), remaining))
                    return assigned;
            }
            return victim && victim->IsAlive() && IsCastingInterruptible(victim, bot) ? victim : nullptr;
        }
        case BotRotationDsl::TargetKind::PartyMember:
        {
            // The in-instance healer's gate (roadmap items 96 and 231), on the selection itself so
            // no caller can reach the kind without it: the bot *is* the party's healer, the party
            // stands inside an instance, and `Bot.Heal.Enabled` (documented and, before item 231,
            // never read) is on - off means the operator who turned the healer off gets no heal
            // cast at all, not a healer that heals through a disabled switch. Roadmap item 207's
            // `Bot.Heal.OpenWorld` lifts only the instance term (default 0 keeps the old gate
            // byte-for-byte), so a healer can be asked to heal the party outdoors as well.
            //
            // Then the member itself: the one with the highest urgency score among those inside
            // the rule's band (roadmap item 207), skipping anyone not actually hurt or already the
            // target of a heal in flight - `ResolvePartyHealTarget` is the authority (native's
            // `target_type = 3` rows reach the same selection), and the rule's own gates then apply
            // on top of the member it picked.
            bool const openWorld = sConfigMgr->GetBoolDefault("Bot.Heal.OpenWorld", false);
            if ((!openWorld && (!bot->GetMap() || !bot->GetMap()->Instanceable())) || !IsPartyHealer(bot)
                || !sConfigMgr->GetBoolDefault("Bot.Heal.Enabled", true))
                return nullptr;
            return ResolvePartyHealTarget(bot, healBandPct).Target;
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
                if (!bot->IsWithinDistInMap(member, BOT_DSL_ALLY_RANGE) || !bot->IsWithinLOSInMap(member))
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

            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (member && member->IsAlive() && member->GetMap() == bot->GetMap() && sBotLfgMgr->IsPartyTank(member))
                    return member;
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
                    && bot->IsWithinDistInMap(member, BOT_HEAL_RANGE) && BotRotationDsl::HasDispellableDebuff(member))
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
        if (!bot->IsWithinDistInMap(member, range) || !bot->IsWithinLOSInMap(member))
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

void BotRotationMgr::CollectSet(Player* bot, Unit* victim, BotRotationDsl::Set set, std::vector<BotRotationDsl::Element>& out) const
{
    out.clear();

    switch (set)
    {
        case BotRotationDsl::Set::Attackers:
        case BotRotationDsl::Set::AliveAttackers:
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
        case BotRotationDsl::Set::TargetAuras:
        {
            Unit* const owner = set == BotRotationDsl::Set::OwnAuras ? static_cast<Unit*>(bot) : victim;
            if (!owner)
                return;

            for (auto const& entry : owner->GetAppliedAuras())
                out.push_back(BotRotationDsl::Element{ nullptr, entry.second->GetBase() });
            return;
        }
        case BotRotationDsl::Set::InTheWay:
        case BotRotationDsl::Set::Objectives:
        case BotRotationDsl::Set::PartyFights:
        case BotRotationDsl::Set::InRange:
            // Item 810: the target blocks' sets - only the target layer's source collects them.
            return;
        case BotRotationDsl::Set::PartyMembers:
        {
            // Item 266: the family's `ctx.group.members()` - the bot's party on its own map, the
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

void BotRotationMgr::QueueCastVerification(Player* bot, Unit* target, uint32 spellId, SpellInfo const* spellInfo, char const* site, uint64 healthBefore,
    int32 powerBefore, int32 runesBefore, int64 poolBefore)
{
    // Every early return names its reason, so an accepted rotation cast always reaches a result line.
    char const* skipReason = nullptr;
    bool triggeredAuraOnly = false;
    if (!target)
        skipReason = "no target";
    else if (!spellInfo)
        skipReason = "no spell info";
    else if (poolBefore < 0 && !SpellEffectIsObservable(spellInfo))
    {
        triggeredAuraOnly = SpellEffectTriggersOnAlly(spellInfo);
        if (!triggeredAuraOnly)
            skipReason = "no observable effect (no aura, damage or heal effect)";
    }

    // Item 1140: the cast id the triggered spell carries as its original cast id. An instant cast is still the bot's current
    // generic spell (finished, or launched with a missile) right after CastSpell returns; a cast-time spell is the preparing one.
    ObjectGuid triggerCastId;
    if (triggeredAuraOnly)
    {
        if (Spell const* current = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL))
            if (current->m_spellInfo && current->m_spellInfo->Id == spellInfo->Id)
                triggerCastId = current->m_castId;
        if (triggerCastId.IsEmpty())
            skipReason = "no observable effect of its own and no cast id to match its triggered aura";
    }
    if (skipReason)
    {
        BotEvent("Combat", "rotation", "cast_unverified").Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip)
            .UInt("spell", spellId).Str("site", site).Str("why", skipReason).Int("power_before", powerBefore).Int("runes_before", runesBefore).Emit();
        return;
    }

    // An instant effect lands on the next tick; a cast-time spell lands when its cast finishes, and a
    // spell with a missile speed lands later still - `MissileTravelMs` is the core's own `TimeDelay`
    // term, mirrored above, and without it a ranged cast is always read before its effect lands.
    // 300 ms of slack on top lets the core's own effect application run before the check reads.
    int32 const castTime = spellInfo->CalcCastTime();
    uint32 const castMs = castTime > 0 ? uint32(castTime) : 0;
    uint32 const delay = castMs + MissileTravelMs(bot, target, spellInfo) + 300;

    // Item 933: a cast-time spell is tracked by the core's cast id, so the check can wait for the
    // cast's real end (a damage pushback moves it past `castMs`) and can tell a cast the core
    // cancelled (`NoteSpellCancel`) from one that completed and applied nothing.
    ObjectGuid castGuid;
    if (castMs)
        if (Spell const* running = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL))
            if (running->m_spellInfo && running->getState() == SPELL_STATE_PREPARING)
                castGuid = running->m_castId;

    std::deque<PendingCast>& queue = StateFor(bot).PendingCasts;
    if (queue.size() >= 16)
    {
        // The oldest pending check is discarded to make room; it says so instead of vanishing.
        BotEvent("Combat", "rotation", "cast_unverified").Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip)
            .UInt("spell", queue.front().SpellId).Str("site", queue.front().Site).Str("why", "dropped_unchecked_queue_full").Emit();
        queue.pop_front();
    }

    // A spell cast on an enemy is read as damage even when the core rates it positive (a scripted
    // strike's DUMMY effect, Chaos Strike): its outcome on that target is the health it removes.
    bool const positive = spellInfo->IsPositive() && !bot->IsValidAttackTarget(target);
    queue.push_back(PendingCast{ target->GetGUID(), spellId, healthBefore,
        positive, getMSTime(), delay, site, bot->GetDistance(target), castGuid, castMs, 0, nullptr, powerBefore, runesBefore, poolBefore,
        triggerCastId, triggeredAuraOnly });
}

void BotRotationMgr::NoteTriggeredAura(WorldObject* caster, ObjectGuid originalCastId, Unit const* target, uint32 auraSpellId)
{
    // Called for every aura a triggered spell applies; a non-bot pays the two tests below.
    if (originalCastId.IsEmpty() || !caster || caster->GetTypeId() != TYPEID_PLAYER || !target)
        return;
    Player* const bot = caster->ToPlayer();
    if (!bot->GetSession() || !bot->GetSession()->IsBotSession())
        return;
    BotRotationState* const state = FindState(bot);
    if (!state)
        return;

    std::lock_guard<std::mutex> lock(state->ObservedMissLock);
    if (state->ObservedTriggeredAuras.size() >= BOT_CAST_MISS_QUEUE_MAX)
        state->ObservedTriggeredAuras.pop_front();
    state->ObservedTriggeredAuras.push_back(BotRotationState::ObservedTriggeredAura{ originalCastId, target->GetGUID(), auraSpellId, getMSTime() });
}

namespace
{
    thread_local BotCastCancelSite tlCancelSite = BotCastCancelSite::Interrupt;
    thread_local uint32 tlCancelBySpell = 0;

    char const* BotCastCancelSiteName(uint8 site)
    {
        switch (BotCastCancelSite(site))
        {
            case BotCastCancelSite::Moving:   return "moving (Spell::update: the caster moved during a cast movement breaks)";
            case BotCastCancelSite::Replaced: return "replaced (Unit::SetCurrentCastSpell: a new generic cast)";
            case BotCastCancelSite::CastEnd:  return "cast end (Spell::_cast: the cast-end CheckCast failed)";
            default:                          return "interrupt (Unit::InterruptSpell/InterruptNonMeleeSpells)";
        }
    }

    // Item 1140: the aura a triggered spell of this cast id applied to this target, consumed; records past the miss window go.
    Optional<uint32> TakeObservedTriggeredAura(BotRotationState& state, ObjectGuid castId, ObjectGuid target)
    {
        if (castId.IsEmpty())
            return {};
        uint32 const now = getMSTime();
        Optional<uint32> found;
        std::lock_guard<std::mutex> lock(state.ObservedMissLock);
        for (auto entry = state.ObservedTriggeredAuras.begin(); entry != state.ObservedTriggeredAuras.end();)
        {
            if (!found && entry->OriginalCastId == castId && entry->Target == target)
            {
                found = entry->AuraSpellId;
                entry = state.ObservedTriggeredAuras.erase(entry);
                continue;
            }
            if (getMSTimeDiff(entry->Ms, now) > BOT_CAST_MISS_WINDOW_MS)
            {
                entry = state.ObservedTriggeredAuras.erase(entry);
                continue;
            }
            ++entry;
        }
        return found;
    }

    // Item 933: the cancel record for one cast id, consumed; nothing when the core never cancelled it.
    Optional<BotRotationState::ObservedCancel> TakeObservedCancel(BotRotationState& state, ObjectGuid castId)
    {
        if (castId.IsEmpty())
            return {};
        std::lock_guard<std::mutex> lock(state.ObservedMissLock);
        for (auto entry = state.ObservedCancels.begin(); entry != state.ObservedCancels.end(); ++entry)
        {
            if (entry->CastId != castId)
                continue;
            BotRotationState::ObservedCancel const found = *entry;
            state.ObservedCancels.erase(entry);
            return found;
        }
        return {};
    }
}

BotCastCancelScope::BotCastCancelScope(BotCastCancelSite site, uint32 bySpell)
    : _prevSite(tlCancelSite), _prevBySpell(tlCancelBySpell)
{
    tlCancelSite = site;
    tlCancelBySpell = bySpell;
}

BotCastCancelScope::~BotCastCancelScope()
{
    tlCancelSite = _prevSite;
    tlCancelBySpell = _prevBySpell;
}

BotCastCancelSite BotCastCancelScope::CurrentSite() { return tlCancelSite; }
uint32 BotCastCancelScope::CurrentBySpell() { return tlCancelBySpell; }

void BotRotationMgr::NoteSpellCancel(Spell const* spell, SpellCastResult result)
{
    // Called from `Spell::cancel` for every cancel of a preparing/launched cast; a non-bot pays
    // the two tests below.
    WorldObject* const caster = spell ? spell->GetCaster() : nullptr;
    if (!caster || caster->GetTypeId() != TYPEID_PLAYER)
        return;
    Player* const bot = caster->ToPlayer();
    if (!bot->GetSession() || !bot->GetSession()->IsBotSession())
        return;
    BotRotationState* const state = FindState(bot);
    if (!state)
        return;

    BotRotationState::ObservedCancel record{ spell->m_castId, spell->m_spellInfo->Id, result,
        spell->GetTimer(), spell->GetCastTime(), uint8(BotCastCancelScope::CurrentSite()),
        BotCastCancelScope::CurrentBySpell(), bot->isMoving(), getMSTime(), !bot->IsAlive() };

    if (sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false) && record.CastMs > 0)
        BotEvent("Combat", "rotation", "cast_cancelled").Bot(bot).UInt("spell", record.SpellId).Str("cancel_site", BotCastCancelSiteName(record.Site))
            .Str("result", SpellCastResultName(result) ? std::string(SpellCastResultName(result)) : std::to_string(uint32(result)))
            .UInt("left_ms", record.LeftMs).UInt("cast_ms", record.CastMs).Bool("moving", record.Moving).UInt("by_spell", record.BySpell).Emit();

    std::lock_guard<std::mutex> lock(state->ObservedMissLock);
    if (state->ObservedCancels.size() >= BOT_CAST_MISS_QUEUE_MAX)
        state->ObservedCancels.pop_front();
    state->ObservedCancels.push_back(record);
}

void BotRotationMgr::NoteSpellMiss(WorldObject* caster, ObjectGuid target, uint32 spellId, SpellMissInfo miss)
{
    // Called from the core's hit path for every unit of every cast that missed; the two cheap
    // tests below are the whole cost of a non-bot, so nothing here is on the hot path.
    if (miss == SPELL_MISS_NONE || !caster || caster->GetTypeId() != TYPEID_PLAYER)
        return;

    Player* const bot = caster->ToPlayer();
    if (!bot->GetSession() || !bot->GetSession()->IsBotSession())
        return;

    // Item 438: the bot's own state, under its narrow `ObservedMissLock` - this is the one
    // per-bot write made from the core's spell processing rather than from the bot's tick.
    BotRotationState* const state = FindState(bot);
    if (!state)
        return;

    // The miss counterpart of the `spellhit:` line (Bot.Debug.SpellHits): a triggered strike's
    // miss/dodge/parry is recorded under the triggered spell's id, which the log then names.
    if (sBotCombatMetrics->IsSpellHitsEnabled())
    {
        Unit const* const victim = ObjectAccessor::GetUnit(*bot, target);
        BotEvent("Combat", "rotation", "cast_miss").Bot(bot).UInt("spell", spellId)
            .Str("target", victim ? victim->GetName() : target.ToString()).Str("result", SpellMissInfoName(miss)).Emit();
    }

    std::lock_guard<std::mutex> missLock(state->ObservedMissLock);
    std::deque<ObservedMiss>& queue = state->ObservedMisses;
    if (queue.size() >= BOT_CAST_MISS_QUEUE_MAX)
        queue.pop_front();

    queue.push_back(ObservedMiss{ target, spellId, miss, getMSTime() });
}

SpellMissInfo BotRotationMgr::TakeObservedMiss(BotRotationState& state, ObjectGuid target, uint32 spellId)
{
    std::lock_guard<std::mutex> missLock(state.ObservedMissLock);
    std::deque<ObservedMiss>& queue = state.ObservedMisses;
    if (queue.empty())
        return SPELL_MISS_NONE;

    uint32 const now = getMSTime();
    SpellMissInfo found = SPELL_MISS_NONE;

    for (auto entry = queue.begin(); entry != queue.end();)
    {
        if (getMSTimeDiff(entry->Ms, now) > BOT_CAST_MISS_WINDOW_MS)
        {
            entry = queue.erase(entry);
            continue;
        }

        if (found == SPELL_MISS_NONE && entry->Target == target && entry->SpellId == spellId)
        {
            found = entry->Miss;
            entry = queue.erase(entry);
            continue;
        }

        ++entry;
    }

    return found;
}

void BotRotationMgr::VerifyPendingCasts(Player* bot)
{
    BotRotationState& state = StateFor(bot);
    std::deque<PendingCast>& queue = state.PendingCasts;
    if (queue.empty())
        return;

    uint32 const now = getMSTime();

    while (!queue.empty() && getMSTimeDiff(queue.front().EnqueueMs, now) >= queue.front().DelayMs)
    {
        PendingCast pending = queue.front();

        // Every deferral below re-reads later rather than reading an effect that has not landed
        // yet; together they are bounded so a stuck cast or charge is still reported.
        if (pending.Deferrals < 12)
        {
            uint32 const elapsed = getMSTimeDiff(pending.EnqueueMs, now);
            uint32 deferMs = 0;
            char const* deferredBy = nullptr;

            // Item 964: a charge (Charge 100 -> `spell_warr_charge` -> 198337 `Spell::EffectCharge`)
            // moves the bot along a spline and lands its effect (126664) on arrival: the hit moment
            // is the spline's duration. While the bot is still charging, read at the arrival
            // (+ the same 300 ms slack).
            // Item 1037: a jump (Heroic Leap 6544, `MotionMaster::MoveJump`) sets
            // UNIT_STATE_JUMPING and casts its arrival spell (52174) on landing: same arithmetic.
            if (bot->HasUnitState(UNIT_STATE_CHARGING | UNIT_STATE_JUMPING))
            {
                int32 const left = bot->movespline->Finalized() ? 0 : bot->movespline->Duration() - bot->movespline->timePassed();
                deferMs = uint32(std::max<int32>(left, 0)) + 300;
                deferredBy = bot->HasUnitState(UNIT_STATE_JUMPING) ? "the leap's arrival" : "the charge's arrival";
            }
            else if (!pending.CastId.IsEmpty())
            {
                if (Spell const* running = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL))
                {
                    if (running->m_castId == pending.CastId && running->getState() == SPELL_STATE_PREPARING)
                    {
                        // Item 933: a cast-time spell that is still being cast is read at its real
                        // end - each damage pushback (`Spell::Delayed`) moves the end later. Item 964:
                        // its missile still has to fly after that end (Steady Shot 56641, Speed 75),
                        // so the re-read keeps the missile term at the current distance.
                        Unit const* const target = ObjectAccessor::GetUnit(*bot, pending.Target);
                        deferMs = uint32(std::max<int32>(running->GetTimer(), 0))
                            + (target ? MissileTravelMs(bot, target, running->m_spellInfo) : 0) + 300;
                        deferredBy = "the cast's end and its missile";
                    }
                    else if (running->m_castId == pending.CastId && running->getState() == SPELL_STATE_LAUNCHED)
                    {
                        // Item 964: the cast completed and its missile is still in flight (the
                        // spell stays the current generic spell until its delayed hit finishes).
                        deferMs = 200;
                        deferredBy = "the missile in flight";
                    }
                }
            }

            if (deferMs)
            {
                PendingCast& front = queue.front();
                front.DelayMs = elapsed + deferMs;
                front.DeferredBy = deferredBy;
                ++front.Deferrals;
                break;
            }
        }

        queue.pop_front();

        // Item 933: the core cancelled the cast before it finished - it never ran, so it applied
        // nothing; that is the cast's real outcome, not the silent no-op the check is for.
        if (Optional<BotRotationState::ObservedCancel> const cancel = TakeObservedCancel(state, pending.CastId))
        {
            char const* const rn = SpellCastResultName(cancel->Result);
            // Item 964: the cast ran to its end and the core's cast-end `CheckCast(false)` refused it
            // (`Spell::_cast` -> `cleanupSpell`): it never launched, so it applied nothing - name the
            // core's result instead of reading it as a silent no-op.
            if (BotCastCancelSite(cancel->Site) == BotCastCancelSite::CastEnd)
            {
                Unit const* const target = ObjectAccessor::GetUnit(*bot, pending.Target);
                BotEvent("Combat", "rotation", "cast_unverified").Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip)
                    .UInt("spell", pending.SpellId).Str("site", pending.Site).Str("why", "failed_cast_end")
                    .Str("cancel_site", BotCastCancelSiteName(cancel->Site)).Str("result", rn ? std::string(rn) : std::to_string(uint32(cancel->Result)))
                    .UInt("cast_ms", cancel->CastMs).Bool("moving", cancel->Moving).Real("distance", target ? bot->GetDistance(target) : -1.0f)
                    .Real("cast_distance", pending.CastDistance).Bool("caster_dead", cancel->CasterDead).Emit();
                continue;
            }
            BotEvent("Combat", "rotation", "cast_unverified").Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip)
                .UInt("spell", pending.SpellId).Str("site", pending.Site).Str("why", "cancelled_by_core")
                .Str("cancel_site", BotCastCancelSiteName(cancel->Site)).Str("result", rn ? std::string(rn) : std::to_string(uint32(cancel->Result)))
                .UInt("left_ms", cancel->LeftMs).UInt("cast_ms", cancel->CastMs).Bool("moving", cancel->Moving)
                .UInt("by_spell", cancel->BySpell).Bool("caster_dead", cancel->CasterDead).Emit();
            continue;
        }

        Unit* const target = ObjectAccessor::GetUnit(*bot, pending.Target);
        if (!target)
        {
            BotEvent("Combat", "rotation", "cast_unverified").Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip)
                .UInt("spell", pending.SpellId).Str("site", pending.Site).Str("why", "target_gone").Emit();
            continue;
        }

        // Item 1125: a cast whose outcome is the bot's own Stagger pool (Purifying Brew) is read from
        // that pool. A purify clears at least half of it; one drain tick in the read window takes a
        // twentieth, so a drop of a quarter or more is the cast's own.
        if (pending.PoolBefore >= 0)
        {
            int64 const poolAfter = StaggerPool(bot);
            bool const cleared = pending.PoolBefore > 0 && poolAfter * 4 <= pending.PoolBefore * 3;
            BotEvent("Combat", "rotation", cleared ? "cast_verified" : "cast_unverified")
                .Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip)
                .UInt("spell", pending.SpellId).UInt("target_entry", target->GetEntry()).Str("target", target->GetName())
                .Int("pool_from", pending.PoolBefore).Int("pool_to", poolAfter).Str("site", pending.Site)
                .Str("why", cleared ? "" : (pending.PoolBefore > 0 ? "the Stagger pool did not drop by a quarter" : "no Stagger pool at the cast"))
                .UInt("read_ms", getMSTimeDiff(pending.EnqueueMs, now))
                .Int("power_before", pending.PowerBefore).Int("runes_before", pending.RunesBefore).Emit();
            continue;
        }

        // Item 1140: a scripted cast with no effect of its own (Renewing Mist 115151) is read only from the aura its triggered
        // spell applied to the target with this cast's id as the original cast id - a health change from anyone else's heal
        // cannot verify it.
        if (pending.TriggeredAuraOnly)
        {
            Optional<uint32> const triggeredAura = TakeObservedTriggeredAura(state, pending.TriggerCastId, pending.Target);
            if (triggeredAura)
                TakeObservedMiss(state, pending.Target, pending.SpellId);
            SpellMissInfo const coreMiss = triggeredAura ? SPELL_MISS_NONE : TakeObservedMiss(state, pending.Target, pending.SpellId);
            BotEvent("Combat", "rotation", triggeredAura ? "cast_verified" : "cast_unverified")
                .Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip)
                .UInt("spell", pending.SpellId).UInt("target_entry", target->GetEntry()).Str("target", target->GetName())
                .UInt("triggered_aura", triggeredAura ? *triggeredAura : 0).Bool("aura", bool(triggeredAura)).Str("site", pending.Site)
                .Str("why", triggeredAura ? std::string() : coreMiss != SPELL_MISS_NONE
                    ? Trinity::StringFormat("the core's hit result for this cast was {} - a legitimate no-effect, not a silent no-op", SpellMissInfoName(coreMiss))
                    : std::string("no aura from the cast's triggered spell on the target"))
                .UInt("read_ms", getMSTimeDiff(pending.EnqueueMs, now)).UInt("deferrals", pending.Deferrals)
                .Int("power_before", pending.PowerBefore).Int("runes_before", pending.RunesBefore).Emit();
            continue;
        }

        uint64 const healthAfter = target->GetHealth();
        bool const auraLanded = target->HasAura(pending.SpellId);
        bool const healthMoved = pending.Positive ? healthAfter > pending.HealthBefore : healthAfter < pending.HealthBefore;

        if (healthMoved || auraLanded)
        {
            // Consume the record this cast's own hit path may have written: a *partial* block still
            // delivers `PreprocessTarget`'s `MissCondition` into `NoteSpellMiss` *and* moves health,
            // so leaving it queued lets the next check for the same (target, spellId) read it back
            // as this later cast's reason. The record is per cast, so both branches resolve it.
            TakeObservedMiss(state, pending.Target, pending.SpellId);
            BotEvent("Combat", "rotation", "cast_verified").Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip)
                .UInt("spell", pending.SpellId).UInt("target_entry", target->GetEntry()).Str("target", target->GetName())
                .UInt("hp_from", pending.HealthBefore).UInt("hp_to", healthAfter).Bool("aura", auraLanded).Str("site", pending.Site)
                .Real("cast_distance", pending.CastDistance).Real("read_distance", bot->GetDistance(target)).UInt("deferrals", pending.Deferrals)
                .Str("deferred_by", pending.Deferrals ? (pending.DeferredBy ? pending.DeferredBy : "the cast's end") : "")
                .UInt("read_ms", getMSTimeDiff(pending.EnqueueMs, now))
                .Int("power_before", pending.PowerBefore).Int("runes_before", pending.RunesBefore).Emit();
            continue;
        }

        // The cast was accepted and applied nothing. Before that reads as the silent no-op this
        // check exists to expose, ask the record the *core's own* hit path wrote for this cast
        // (`NoteSpellMiss`, called from `Spell::TargetInfo::PreprocessTarget`): a roll that missed,
        // a resist or an immunity is a legitimate no-effect and must not look like the defect. No
        // record means the core concluded a hit and the effect still moved nothing - the class the
        // check is for.
        SpellMissInfo const coreMiss = TakeObservedMiss(state, pending.Target, pending.SpellId);

        std::string why;
        if (coreMiss != SPELL_MISS_NONE)
            why = Trinity::StringFormat("the core's hit result for this cast was {} - a legitimate no-effect, not a silent no-op",
                SpellMissInfoName(coreMiss));
        else if (target->GetHealth() == target->GetMaxHealth())
            why = "the core applied nothing measurable (no health change and no aura): the target is at full health";
        else if (!target->IsAlive())
            why = "the core applied nothing measurable (no health change and no aura): the target is dead";
        else
            why = "the core applied nothing measurable (no health change and no aura)";


        BotEvent("Combat", "rotation", "cast_unverified").Bot(bot).Span(sBotQuestMgr->GetCombatContext(bot).Attempt, sBotQuestMgr->GetCombatContext(bot).Trip)
            .UInt("spell", pending.SpellId).UInt("target_entry", target->GetEntry()).Str("site", pending.Site).Str("why", why)
            .UInt("hp_from", pending.HealthBefore).UInt("hp_to", healthAfter)
            .UInt("read_ms", getMSTimeDiff(pending.EnqueueMs, now)).UInt("deferrals", pending.Deferrals).Emit();
    }

}

namespace
{
    // Item 668: the conjure log. A rotation cast of Conjure Refreshment (190336) or Create Healthstone
    // (6201) that the core accepts remembers the carried count of the item it makes; a later tick
    // that sees the count rise says so once (`conjured:`). Read from the bags only - no core hook.
    struct ConjureWatch
    {
        uint32 Spell = 0;
        std::array<uint32, 2> Items{};
        std::array<uint32, 2> Before{};
        uint32 StartMs = 0;
    };
    constexpr uint32 CONJURE_WATCH_MS = 15000;
    std::mutex ConjureLock;
    std::unordered_map<ObjectGuid, ConjureWatch> ConjureWatches;

    std::array<uint32, 2> ConjureItems(uint32 spellId)
    {
        switch (spellId)
        {
            case 190336: return { 80610, 0 };       // Conjure Refreshment -> Conjured Mana Pudding (solo)
            case 6201:   return { 5512, 235895 };   // Create Healthstone -> Healthstone / Bloodstone
            default:     return { 0, 0 };
        }
    }

    void NoteConjureCast(Player* bot, uint32 spellId)
    {
        std::array<uint32, 2> const items = ConjureItems(spellId);
        if (!items[0])
            return;
        ConjureWatch watch;
        watch.Spell = spellId;
        watch.Items = items;
        for (size_t i = 0; i < items.size(); ++i)
            watch.Before[i] = items[i] ? bot->GetItemCount(items[i]) : 0;
        watch.StartMs = getMSTime();
        std::lock_guard<std::mutex> lock(ConjureLock);
        ConjureWatches[bot->GetGUID()] = watch;
    }

    void CheckConjure(Player* bot)
    {
        ConjureWatch watch;
        {
            std::lock_guard<std::mutex> lock(ConjureLock);
            auto const itr = ConjureWatches.find(bot->GetGUID());
            if (itr == ConjureWatches.end())
                return;
            watch = itr->second;
        }

        bool risen = false;
        for (size_t i = 0; i < watch.Items.size(); ++i)
        {
            if (!watch.Items[i])
                continue;
            uint32 const now = bot->GetItemCount(watch.Items[i]);
            if (now > watch.Before[i])
            {
                risen = true;
                BotEvent("Items", "gear", "conjured").Bot(bot).UInt("spell", watch.Spell).UInt("item", watch.Items[i])
                    .UInt("count", now - watch.Before[i]).Emit();
            }
        }

        if (risen || GetMSTimeDiffToNow(watch.StartMs) > CONJURE_WATCH_MS)
        {
            std::lock_guard<std::mutex> lock(ConjureLock);
            ConjureWatches.erase(bot->GetGUID());
        }
    }
}

bool BotRotationMgr::RunDslRotation(Player* bot, BotRotationDsl::Program const& program, bool debug)
{
    BotRotationDsl::Context ctx(bot, bot->GetVictim(), *this);
    BotStrategy const* const strategy = ResolveStrategy(bot);
    std::string const strategyName = strategy ? strategy->Name : _defaultStrategy;

    // Item 1032: the first rule that wanted to cast and what stopped it, for `Combat.rotation.idle`.
    BotRotationState& idleState = StateFor(bot);
    idleState.IdleWhy.clear();
    idleState.IdleSpell = 0;
    idleState.IdleLine = 0;
    auto noteBlocked = [&idleState](std::string why, uint32 blockedSpell, uint32 line)
    {
        if (!idleState.IdleWhy.empty())
            return;
        idleState.IdleWhy = std::move(why);
        idleState.IdleSpell = blockedSpell;
        idleState.IdleLine = line;
    };

    for (BotRotationDsl::Rule const& rule : program.Rules())
    {
        // The early match reads the target-side gates on whatever `StepTarget` the previous rule
        // left (or the victim). A `party_member` or `group_tank` rule's health gate is about the
        // ally it is about to resolve, so the early match does not veto that rule: it is matched
        // after the target resolves (item 766: a projected band read on the victim refused Life
        // Cocoon whenever the healer had one, and Time Dilation / Blessing of Sacrifice read the
        // tank's projection the same way). The early answer still gates the rule's "heals nothing"
        // line, as before.
        ctx.PartyMemberStep = false;
        bool const earlyMatch = BotRotationDsl::Program::Match(rule, ctx);
        if (!earlyMatch && rule.Action.Target != BotRotationDsl::TargetKind::PartyMember
            && rule.Action.Target != BotRotationDsl::TargetKind::GroupTank)
            continue;

        BotRotationDsl::Action const& action = rule.Action;

        // Item 266: `noop` (the mapper's `DoNothing`) is an idle rule that consumes the tick, and
        // `cancel_cast` (the heal swap's `DoCancelHealForSwap`) drops the in-flight cast; both are
        // id-less and target-less, and both block later rules exactly like a cast.
        if (action.Kind == BotRotationDsl::ActionKind::Noop)
            return true;
        if (action.Kind == BotRotationDsl::ActionKind::CancelCast)
        {
            bot->InterruptNonMeleeSpells(false);
            return true;
        }
        // Item 669: `cancel_channel` ends the channel / stands the bot up; nothing to cancel falls
        // through to the next rule.
        if (action.Kind == BotRotationDsl::ActionKind::CancelChannel)
        {
            if (!CancelChannel(bot))
                continue;
            return true;
        }

        // Item 666: `use_item <category>` uses the strongest usable bag item of the category on the bot
        // itself. No item, a cooldown or the item's aura already up falls through to the next rule
        // (the tick is not consumed), like an unresolved cast.
        if (action.Kind == BotRotationDsl::ActionKind::UseItem)
        {
            BotConsumables::Category const category = BotConsumables::Category(action.ItemCategory);
            uint32 itemEntry = 0, itemSpell = 0;
            if (BotConsumables::Use(bot, category, bot->IsInCombat(), itemEntry, itemSpell) != BotConsumables::UseResult::Used)
                continue;
            sBotQuestMgr->NoteConsumable(bot, category, itemSpell);
            return true;
        }

        if (action.Kind == BotRotationDsl::ActionKind::StartAttack)
        {
            // `start_attack a else b else c`: the first kind that resolves wins (the grammar's own
            // chain), and the bot then swings at it - the same `Attack` + `MoveChase` the row-based
            // walker's engage does, including the mount gate (`Unit::Attack` refuses a mounted bot).
            Unit* target = nullptr;
            for (BotRotationDsl::TargetKind kind : action.Chain)
            {
                target = ctx.UnitFor(kind);
                if (target)
                    break;
            }
            if (!target)
                continue;

            // Roadmap item 795: the posture's engage (dismount, attack, chase).
            BotAI::EngageTarget(bot, target);
            if (debug)
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "start_attack").Str("strategy", strategyName)
                    .Str("target", target->GetName()).UInt("line", rule.Line).Emit();
            return true;
        }

        // The action's spell: a literal id, or the derived one resolved for *this* bot (a rotation's
        // `cast taunt` is the warrior's 355, the monk's 115546, ... - one rule, every class). A
        // derived spell the bot does not resolve (below the ability's level, a class with no taunt)
        // is not a match, exactly like an unknown literal id.
        uint32 const spellId = action.Derived == BotRotationDsl::DerivedSpell::None
            ? action.SpellId
            : sBotRotationMgr->ResolveDerivedSpellId(bot, action.Derived);
        if (!spellId)
            continue;

        SpellInfo const* const spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!spellInfo || spellInfo->IsPassive())
            continue;
        if (!bot->HasSpell(spellId))
            continue;

        // Item 662: resolve the engine override (Divine Toll -> Hammer of Light, ...) like the player
        // path. Item 641: resolved before the default target and the gates, because both must read the
        // spell that is actually cast - Divine Toll's 60 s cooldown is always running while its override
        // Hammer of Light is offered, and Divine Toll's DUMMY effects rate it positive (default target:
        // the bot), while Hammer of Light needs an enemy. With no override `castInfo` is `spellInfo`.
        uint32 castId = spellId;
        TriggerCastFlags castFlags = TRIGGERED_NONE;
        SpellInfo const* castInfo = spellInfo;
        {
            Unit::GetCastSpellInfoResult const resolved = static_cast<Unit const*>(bot)->GetCastSpellInfo(spellInfo);
            if (resolved.SpellInfo && resolved.SpellInfo->Id != spellId)
            {
                castId = resolved.SpellInfo->Id;
                castFlags = resolved.TriggerFlag;
                castInfo = resolved.SpellInfo;
            }
        }
        // A passive override is not castable (Radiant Glory: Avenging Wrath 31884 -> the passive
        // Radiant Glory 462048, which only marks the button) - not a match, before the target and gates.
        if (castInfo->IsPassive())
            continue;
        // The refusal lines name the resolved spell when it differs from the rotation's.
        std::string const gateSpell = castId == spellId
            ? std::to_string(spellId) : Trinity::StringFormat("{} (-> {})", spellId, castId);
        // Item 946: a seated bot casts only what its seat allows - the core's own answer (SpellInfo::CheckVehicle: the
        // seat's flags against the spell's, Crowley's Horse seat 5106 has no CAN_ATTACK/CAN_CAST bit), not a blanket
        // vehicle check, since some seats do cast. The rule is not a match, so the next one gets the tick; the core
        // would refuse the cast with SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW (215).
        if (bot->GetVehicle() && castInfo->CheckVehicle(bot) != SPELL_CAST_OK)
        {
            if (StateFor(bot).RefusalLogged.insert((uint64(castId) << 8) | 6u).second)
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "vehicle_seat")
                    .Str("strategy", strategyName).Str("spell", gateSpell)
                    .UInt("vehicle_entry", bot->GetVehicleBase() ? bot->GetVehicleBase()->GetEntry() : 0).Str("site", BOT_ROTATION_SITE).Emit();
            noteBlocked("vehicle_seat", castId, rule.Line);
            continue;
        }

        // The action's own target: resolved *before* the guard, because the rule's target-side
        // gates (`target_hp_pct`, `target_aura`, `target_enemies_within`, `dot_still_running`)
        // read it - the row walker's `gateTarget`. A kind that resolves to nothing this tick is
        // not a match (the next rule gets its chance), which is the row walker's `continue` for
        // every target kind it could not fill either.
        //
        // `party_member` is the one kind whose *selection* needs the rule's own band
        // (`target_hp_pct <= N`, native's healer rules carry theirs there), so the band is read
        // off the guard before the member is picked. A rule with no band is "no band" (100), never
        // the band an earlier rule of the walk left in the context (item 995: the bandless Power Word:
        // Shield row read Pain Suppression's 30).
        if (action.Target == BotRotationDsl::TargetKind::PartyMember
            || (action.TargetExpr && BotRotationDsl::TargetPicksOnIncoming(*action.TargetExpr)))
        {
            ctx.HealBandPct = 100;
            if (rule.Guard)
                BotRotationDsl::FindHealBand(*rule.Guard, ctx.HealBandPct);
        }

        // A generic `at <pointer-gate>` / `at first(...)` target carries its gate expression on the
        // action; a named target resolves through the cached `UnitFor`.
        Unit* target = action.TargetExpr ? BotRotationDsl::ResolveUnitGate(*action.TargetExpr, ctx)
                                         : ctx.UnitFor(action.Target);
        // Item 1033 phase B: an interrupt rule's kick goes to the cast the bot is assigned, not only its victim's.
        if (RuleIsInterruptAction(rule))
            if (Unit* const assigned = AssignedKickCaster(bot))
                if (assigned->IsAlive() && ctx.UnitFor(BotRotationDsl::TargetKind::Interruptible) == assigned)
                    target = assigned;
        Unit* castTarget = target;
        if (action.Target == BotRotationDsl::TargetKind::None && !action.TargetExpr)
        {
            // `cast <id>` with no target: the engine's derived default - the bot when the spell is
            // positive, else the current victim (the row walker's own derivation for a step with no
            // condition row). A hostile spell with nothing to cast it on is not a match.
            castTarget = castInfo->IsPositive()
                ? static_cast<Unit*>(bot)
                : ctx.UnitFor(BotRotationDsl::TargetKind::Victim);
            if (!castTarget)
                continue;
        }
        else if (!target)
        {
            // A `party_member` rule with nobody to heal is the healer's own "heals nothing" line
            // (roadmap items 96/231), logged on *change* rather than once per tick: it is the one
            // place both halves of the anti-overheal gate are visible ("nobody is below the band",
            // "a heal is already in flight"), which a human watching the party frame cannot see
            // any other way.
            if (action.Target == BotRotationDsl::TargetKind::PartyMember && earlyMatch)
            {
                HealPick const pick = ResolvePartyHealTarget(bot, ctx.HealBandPct);
                HealLogState& log = StateFor(bot).HealLog;
                if (log.Reason != pick.Reason)
                {
                    log.SpellId = spellId;
                    log.Target.Clear();
                    log.Reason = pick.Reason;
                    FightSpan(BotEvent("Combat", "heal", "nothing").Bot(bot), bot).Str("reason", pick.Reason).UInt("spell", spellId)
                        .UInt("band_pct", uint32(ctx.HealBandPct)).Emit();
                }
            }
            continue;
        }

        // `StepTarget` stays null for an action that named no target: the target-side gates then
        // read the victim, exactly as they do for a `self`/no-target action.
        ctx.StepTarget = target;

        ctx.PartyMemberStep = action.Target == BotRotationDsl::TargetKind::PartyMember;
        bool const matched = BotRotationDsl::Program::Match(rule, ctx);
        ctx.PartyMemberStep = false;
        if (!matched)
            continue;

        // Item 1037: a charge or leap is not started while one is already moving the bot (see
        // `SpellMovesCaster`); the walk goes on to the next rule, which is not a refusal.
        if (bot->HasUnitState(UNIT_STATE_JUMPING | UNIT_STATE_CHARGING) && SpellMovesCaster(castInfo))
            continue;

        if (action.Kind == BotRotationDsl::ActionKind::PetCast)
        {
            Pet* const pet = bot->GetPet();
            if (!pet)
                continue;
            if (Unit* const petTarget = pet->GetVictim())
                castTarget = petTarget;
        }

        if (!castTarget)
            castTarget = bot;

        // Roadmap item 323, part 3: a refusal names the `file:line` that made it, once per
        // (bot, spell, reason). The two checks below are the engine's own gates - the spell's own
        // cooldown and the global cooldown - and the cast-result line below carries the core's
        // own result. Without the citation a rotation that casts nothing is a silent no-op.
        // Item 855: during the route's pack retreat only instants start - a cast-time or channelled
        // spell roots the bot while the retreat's re-aim needs it to move.
        if ((castInfo->IsChanneled() || castInfo->CalcCastTime() > 0) && sBotQuestMgr->IsRetreating(bot))
        {
            if (StateFor(bot).RefusalLogged.insert((uint64(castId) << 8) | 5u).second)
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "retreat_cast_time")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).Emit();
            noteBlocked("retreat_cast_time", castId, rule.Line);
            continue;
        }
        // Item 470: while the in-instance hazard escape is under way, a spell that would hold the
        // bot in place does not start - the escape cancelled the last one, and a new one would
        // stop the point move again before it launches (MotionMaster runs before the AI tick).
        if (BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI());
            ai && ai->IsHazardEscaping() && BotAI::CastHoldsInPlace(bot, castInfo))
        {
            if (StateFor(bot).RefusalLogged.insert((uint64(castId) << 8) | 7u).second)
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "hazard_escape")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).Emit();
            noteBlocked("hazard_escape", castId, rule.Line);
            continue;
        }
        if (!bot->GetSpellHistory()->IsReady(castInfo))
        {
            if (StateFor(bot).RefusalLogged.insert((uint64(castId) << 8) | 1u).second)
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "ready")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).Emit();
            noteBlocked("ready", castId, rule.Line);
            continue;
        }
        if (bot->GetSpellHistory()->HasGlobalCooldown(castInfo))
        {
            if (StateFor(bot).RefusalLogged.insert((uint64(castId) << 8) | 2u).second)
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "gcd")
                    .Str("strategy", strategyName).Str("spell", gateSpell).Str("site", BOT_ROTATION_SITE).Emit();
            noteBlocked("gcd", castId, rule.Line);
            continue;
        }

        // Item 769: a dispel cure removes every aura of its type, so a target (or the bot itself)
        // carrying a listed do-not-dispel aura of a type this spell covers is not cast on; the rule
        // falls through like any other gate-false. Only an effect that removes something counts: its
        // value with the caster's spell mods is the count `Spell::EffectDispel` removes, so a 0-point
        // effect (Purify 527's disease effect without the talent) does not refuse the cure's live type.
        if (castTarget && castInfo->HasEffect(SPELL_EFFECT_DISPEL) && BotRotationDsl::DoNotDispelAuraOn(castTarget, DISPEL_NONE))
        {
            uint32 covered = 0;
            for (SpellEffectInfo const& effect : castInfo->GetEffects())
                if (effect.IsEffect(SPELL_EFFECT_DISPEL)
                    && bot->ApplyEffectModifiers(castInfo, effect.EffectIndex, effect.CalcValue(bot, nullptr, castTarget)) > 0.0)
                    covered |= SpellInfo::GetDispelMask(DispelType(effect.MiscValue));
            uint32 listed = 0;
            for (uint32 type = DISPEL_MAGIC; !listed && type < DISPEL_MAX; ++type)
                if (covered & (1u << type))
                    listed = BotRotationDsl::DoNotDispelAuraOn(castTarget, DispelType(type));
            if (listed)
            {
                if (StateFor(bot).RefusalLogged.insert((uint64(castId) << 8) | 9u).second)
                    FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "not_cast").Str("gate", "do_not_dispel")
                        .Str("strategy", strategyName).Str("spell", gateSpell).Str("target", castTarget->GetName()).UInt("aura", listed)
                        .Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line).Emit();
                noteBlocked("do_not_dispel", castId, rule.Line);
                continue;
            }
        }
        if (castTarget != bot)
        {
            BotAI::FaceForAction(bot, castTarget);
            // Roadmap item 517: a spell whose heal lands later with no explicit target (Verdant
            // Embrace: jump 373514 -> 396557 -> 361195) falls back to the caster's selection
            // (Spell::InitExplicitTargets), as a player's would. A player selects the ally it heals;
            // a bot that never selects heals itself.
            if (castTarget->IsPlayer() && bot->IsFriendlyTo(castTarget))
                bot->SetSelection(castTarget->GetGUID());
        }
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);

        // Roadmap item 355 (the kick claim): capture the enemy cast instance this rule is aimed
        // at *before* the kick lands - an instant interrupt clears the victim's cast inside the
        // CastSpell call, and with it the instance the claim and the kick line are keyed on.
        bool const interruptAction = RuleIsInterruptAction(rule);
        Spell* interruptCast = nullptr;
        ObjectGuid interruptCastId;
        uint32 interruptSpellId = 0;
        int64 interruptRemainingMs = 0;
        uint8 interruptRank = BOT_INTERRUPT_NO_RANK;
        if (interruptAction && castTarget && castTarget != bot)
        {
            bool scheduled = false;
            int64 const window = InterruptWindowMs(bot, interruptRank, scheduled);
            interruptCast = FindInterruptibleCast(castTarget, bot, window, interruptRemainingMs);
            if (interruptCast)
            {
                // An instant kick frees the victim's `Spell` inside the CastSpell call, so the
                // instance must be recorded before that call, not read after it.
                interruptCastId = interruptCast->m_castId;
                interruptSpellId = interruptCast->m_spellInfo ? interruptCast->m_spellInfo->Id : 0;
            }
        }

        // Take the claim here, immediately before the cast is issued - never on a mere predicate
        // evaluation. A cast the core then refuses releases it below, so a backup can still kick.
        bool const interruptClaimEnabled = sConfigMgr->GetBoolDefault("Bot.Rotation.InterruptClaim", true);
        bool const kickWasAssigned = interruptCast && AssignedKickCaster(bot) == castTarget;   // item 1033 phase B
        if (interruptCast && interruptClaimEnabled)
            sBotRotationMgr->ClaimInterruptCast(bot, castTarget, interruptCast, interruptRemainingMs);

        // Roadmap item 355 fault injection (`Bot.Debug.InterruptClaimMiss`): the first taker of a
        // cast claims it but does not cast, simulating a kick that was accepted and then missed.
        // Other bots then log `interrupt-claim-skip`, the claim is freed as `kick-missed` after the
        // grace, and a backup really casts on the same cast instance.
        if (interruptCast && interruptClaimEnabled
            && sConfigMgr->GetBoolDefault("Bot.Debug.InterruptClaimMiss", false)
            && sBotRotationMgr->InterruptInjectMiss(interruptCastId, interruptRemainingMs))
        {
            sBotRotationMgr->MarkInterruptClaimKicked(castTarget);
            BotEvent("Combat", "rotation", "interrupt").Bot(bot).Str("what", "claim_inject").UInt("victim_entry", castTarget->GetEntry())
                .UInt("victim_guid", castTarget->GetGUID().GetCounter()).UInt("cast_id", interruptCastId.GetCounter())
                .UInt("spell", interruptSpellId).UInt("rank", uint32(interruptRank)).UInt("remaining_ms", interruptRemainingMs).Emit();
            continue;
        }

        // An instant spell applies its damage inside `CastSpell`, so the verifier's baseline is read
        // here, before the cast, not after it.
        uint64 const healthBeforeCast = castTarget->GetHealth();
        uint64 const casterHealthBefore = bot->GetHealth();
        // Item 1012: the resource the cast spends, read before it (the cast's verification line carries it).
        int32 const powerBeforeCast = int32(bot->GetPower(bot->GetPowerType()));
        int32 const runesBeforeCast = bot->GetClass() == CLASS_DEATH_KNIGHT ? int32(std::popcount(bot->GetRunesState())) : -1;
        // Item 1125: Purifying Brew's outcome is the Stagger pool it clears, read before the cast.
        int64 const poolBeforeCast = castId == SPELL_PURIFYING_BREW ? StaggerPool(bot) : -1;

        // Item 766: the party heal line's projection, read before the cast (an instant heal lands
        // inside `CastSpell` and would already be in the member's window), and only when the line
        // will print. `healPick` is the selection as this rule saw it, for the `heal predict:` line.
        bool const partyHeal = action.Target == BotRotationDsl::TargetKind::PartyMember
            || (action.TargetExpr && BotRotationDsl::TargetPicksOnIncoming(*action.TargetExpr));
        HealProjection healProjection;
        HealPick healPick;
        bool healLineDue = false;
        if (partyHeal)
        {
            HealLogState const& log = StateFor(bot).HealLog;
            healLineDue = log.SpellId != spellId || log.Target != castTarget->GetGUID() || !log.Reason.empty();
            if (healLineDue)
            {
                ProjectedHealthPct(bot, castTarget, &healProjection);
                if (debug)
                    healPick = ResolvePartyHealTarget(bot, ctx.HealBandPct);
            }
        }

        if (castId != spellId)
            FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "override").UInt("spell", spellId).UInt("cast_id", castId).Emit();
        SpellCastResult const result = castId == spellId
            ? bot->CastSpell(static_cast<WorldObject*>(castTarget), spellId)
            : bot->CastSpell(static_cast<WorldObject*>(castTarget), castId, CastSpellExtraArgs(castFlags));
        if (spellId == 34428 && result == SPELL_CAST_OK) // Victory Rush: its AfterCast heals the caster 10% (118779)
            FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "victory_rush_heal").UInt("hp_from", casterHealthBefore)
                .UInt("hp_to", bot->GetHealth()).UInt("max_hp", bot->GetMaxHealth())
                .Int("gain", int64(bot->GetHealth()) - int64(casterHealthBefore)).UInt("ten_pct", bot->CountPctFromMaxHealth(10)).Emit();
        if (spellId == 1231411) // item 471: per-cast classification of the Recuperate rule (P1)
        {
            char const* const rn = SpellCastResultName(result);
            FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "recuperate")
                .Str("result", result == SPELL_CAST_OK ? std::string("success") : (rn ? std::string(rn) : std::to_string(uint32(result))))
                .Bool("mounted", bot->IsMounted()).Bool("resting", sBotQuestMgr->IsResting(bot)).Real("hp", bot->GetHealthPct()).Emit();
        }
        if (result == SPELL_CAST_OK)
            NoteConjureCast(bot, spellId);   // item 668
        if (result == SPELL_CAST_OK && rule.Guard)
        {
            // Item 1033 phase C: a row that reads the projection's gates takes its claim and reports it.
            if (ExprReferencesGate(*rule.Guard, BotRotationDsl::G_SelfDeadly))
                OnTimelineDefensiveCast(bot, castInfo);
            else if (ExprReferencesGate(*rule.Guard, BotRotationDsl::G_GroupCooldownClaimed))
                OnTimelineGroupCooldownCast(bot, castInfo);
            else if (castTarget->IsPlayer() && castTarget != bot)
            {
                bool const reservation = action.TargetExpr && (ExprReferencesGate(*action.TargetExpr, BotRotationDsl::G_ElemDeadly)
                    || ExprReferencesGate(*action.TargetExpr, BotRotationDsl::G_ElemDeadlyByAbility));
                OnTimelineExternalCast(bot, castTarget, castInfo, reservation);
            }
        }
        if (result == SPELL_CAST_OK)
        {
            // Item 516: hand the rule's `empower N` rank to the channel; `Spell::update` releases at N.
            if (action.EmpowerRank && castInfo->IsEmpowerSpell())
                for (CurrentSpellTypes type : { CURRENT_CHANNELED_SPELL, CURRENT_GENERIC_SPELL })
                    if (Spell* current = bot->GetCurrentSpell(type))
                        if (current->GetSpellInfo()->Id == castId)
                        {
                            current->SetEmpowerWantedRank(action.EmpowerRank);
                            break;
                        }

            // Roadmap item 355 (c): one line per interrupt actually cast - the acceptance's unit
            // of measurement, keyed on the enemy cast instance (`cast <castKey>`) so the A/B can
            // count kicks per cast. `claim claimed` is a kick this bot claimed; `off` is a kick
            // cast with the claim feature disabled.
            if (interruptCast)
            {
                BotEvent("Combat", "rotation", "interrupt").Bot(bot).Str("what", "kick").UInt("victim_entry", castTarget->GetEntry())
                    .UInt("victim_guid", castTarget->GetGUID().GetCounter()).UInt("cast_id", interruptCastId.GetCounter())
                    .UInt("spell", interruptSpellId).UInt("rank", uint32(interruptRank)).UInt("remaining_ms", interruptRemainingMs)
                    .Str("claim", interruptClaimEnabled ? "claimed" : "off").Bool("assigned", kickWasAssigned)
                    .Bool("own_victim", castTarget == bot->GetVictim()).Emit();
                // Roadmap item 355 (miss release): stamp the accepted kick so a cast still running
                // after the grace is released as `kick-missed` and a backup can take over.
                sBotRotationMgr->MarkInterruptClaimKicked(castTarget);
            }

            // The party heal gets its own line, once per decision change (roadmap item 96): who
            // healed whom is what a human in the dungeon looks for in the log, and the rotation's
            // generic cast line is behind `Bot.Rotation.Debug`.
            if (partyHeal && healLineDue)
            {
                HealLogState& log = StateFor(bot).HealLog;
                log.SpellId = spellId;
                log.Target = castTarget->GetGUID();
                log.Reason = std::string_view();

                // Item 766: the projection the pick ranked on, and its terms - the net rate of the
                // member's window (with the window's own damage, healing, hits and span, so a reader
                // can recompute the rate), each enemy cast landing inside the look-ahead, and the
                // melee swings due. The terms are omitted with the key at 0 (projected = now).
                HealProjection const& p = healProjection;
                bool const predicting = sBotHealPredict->IsEnabled();
                std::string incoming;
                std::string predicted;
                if (predicting)
                {
                    for (HealProjection::Cast const& cast : p.Casts)
                    {
                        if (!cast.Source)
                            incoming += Trinity::StringFormat("{}{:.0f}% spell {} from '{}' in {:.1f} s{}{}{}",
                                incoming.empty() ? "" : " + ", cast.Pct, cast.SpellId, cast.Caster, cast.InSeconds,
                                cast.LandsInSeconds > cast.InSeconds + 0.05f
                                    ? Trinity::StringFormat(", hit in {:.1f} s", cast.LandsInSeconds) : std::string(),
                                cast.Learned ? " learned" : "", cast.Halved ? " halved" : "");
                        else
                            predicted += Trinity::StringFormat("{}{:.0f}% spell {} from '{}' ({}) on '{}' in {:.1f} s, hit in {:.1f} s{}{}{}",
                                predicted.empty() ? "" : " + ", cast.Pct, cast.SpellId, cast.Caster, cast.Source,
                                castTarget->GetName(), cast.InSeconds, cast.LandsInSeconds,
                                cast.SplitOver > 1 ? Trinity::StringFormat(" split over {}", cast.SplitOver) : std::string(),
                                cast.Learned ? " learned" : "", cast.Halved ? " halved" : "");
                    }
                    if (p.Swings > 0.0f)
                        incoming += Trinity::StringFormat("{}swing {:.0f}% ({:.4g} swings)", incoming.empty() ? "" : " + ",
                            p.SwingPct, p.Swings);
                }
                {
                    BotEvent ev("Combat", "heal", "cast");
                    FightSpan(ev.Bot(bot), bot).Str("target", castTarget->GetName()).UInt("spell", spellId).UInt("band_pct", uint32(ctx.HealBandPct))
                        .Real("now_pct", p.NowPct).Real("projected_pct", p.ProjectedPct);
                    if (predicting)
                        ev.Real("net_pct_per_sec", p.NetPctPerSec).UInt("window_hits", p.WindowHits).Real("window_damage_pct", p.WindowDamagePct)
                            .Real("window_heal_pct", p.WindowHealPct).Real("window_s", p.WindowSeconds).Str("incoming", incoming);
                    // Item 995 / 997: which side of the loss term won, and the SmartAI predicted casts.
                    if (predicting && p.IncomingPredict)
                        ev.Real("loss_pct", p.LossPct).Real("rate_loss_pct", p.RateLossPct).Real("damage_rate_pct_per_sec", p.DamageRatePctPerSec)
                            .Real("look_ahead_s", float(sBotHealPredict->GetPredictMs()) / 1000.0f).Real("due_pct", p.EventsLossPct)
                            .Real("heal_rate_pct_per_sec", p.HealRatePctPerSec).Str("predicted", predicted);
                    ev.Emit();
                }

                // The projection changed the pick: the health now alone would have healed another member.
                if (debug && healPick.Target == castTarget && healPick.NowPick && healPick.NowPick != castTarget)
                    FightSpan(BotEvent("Combat", "heal", "predict").Bot(bot), bot).Str("target", castTarget->GetName())
                        .Real("now_pct", healPick.TargetNowPct).Real("projected_pct", healPick.TargetProjectedPct)
                        .Str("over", healPick.NowPick->GetName()).Real("over_now_pct", healPick.NowPickNowPct)
                        .Real("over_projected_pct", healPick.NowPickProjectedPct).Emit();
            }

            // The peel chain gets its own line (roadmap item 221): a `Taunt` on the enemy that is
            // on a party member, or an `Intervene`-style peel onto the dying member, is exactly
            // what the strategy A/B counts.
            if ((action.Target == BotRotationDsl::TargetKind::Untaunted
                 || action.Target == BotRotationDsl::TargetKind::LowestAlly) && castTarget)
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "peel").Str("strategy", strategyName)
                    .UInt("spell", spellId).Str("target", castTarget->GetName()).UInt("target_entry", castTarget->GetEntry())
                    .Real("target_hp", castTarget->GetHealthPct())
                    .Str("on", action.Target == BotRotationDsl::TargetKind::Untaunted && castTarget->GetVictim()
                        ? castTarget->GetVictim()->GetName() : std::string()).Emit();

            if (debug)
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "cast").Str("strategy", strategyName)
                    .UInt("spell", spellId).Str("target", castTarget->GetName()).UInt("line", rule.Line).Emit();

            // A summon-pet cast logs the pet state the rotation's `has_pet`/`pet_is_summon_of`
            // gates read on this tick (`summon-of` is the gate's answer for this spell): a
            // re-summon while the pet is out names which gate passed.
            if (debug && spellInfo->HasEffect(SPELL_EFFECT_SUMMON_PET))
            {
                Pet* const pet = bot->GetPet();
                std::string marks;
                for (uint32 mark : { 17735u, 19647u, 30213u, 3110u })
                    marks += Trinity::StringFormat(" {}={}", mark, pet && pet->HasSpell(mark) ? 1 : 0);
                uint32 summonEntry = 0;
                for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                    if (effect.IsEffect(SPELL_EFFECT_SUMMON_PET))
                        summonEntry = uint32(effect.MiscValue);
                marks += Trinity::StringFormat(" summon-of={}", pet && summonEntry && pet->GetEntry() == summonEntry ? 1 : 0);
                FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "pet_probe").Str("strategy", strategyName)
                    .UInt("spell", spellId).UInt("line", rule.Line).Str("pet_guid", bot->GetPetGUID().ToString())
                    .Bool("resolved", pet != nullptr).UInt("pet_entry", pet ? pet->GetEntry() : 0).Bool("alive", pet && pet->IsAlive())
                    .Bool("in_world", pet && pet->IsInWorld()).Bool("loading", pet && pet->IsLoading())
                    .UInt("pet_spells", pet ? uint32(pet->m_spells.size()) : 0).Str("marks", marks).Emit();
            }

            // Roadmap item 323, part 1: queue the ground-truth check for this accepted cast.
            QueueCastVerification(bot, castTarget, castId, castInfo, BOT_ROTATION_SITE, healthBeforeCast, powerBeforeCast, runesBeforeCast, poolBeforeCast);
            return true;
        }

        // Roadmap item 355: the kick never started (range, line of sight, silenced, dead, ...):
        // release the claim so a backup gets its turn rather than the cast being left unkicked
        // behind a stale claim.
        if (interruptCast && interruptClaimEnabled)
            sBotRotationMgr->ReleaseInterruptClaim(castTarget, "cast-failed");
        {
            char const* const refusedName = SpellCastResultName(result);
            noteBlocked(refusedName ? refusedName : std::to_string(uint32(result)), castId, rule.Line);
        }

        // Roadmap item 323, part 3: the core's own refusal, named. The result is the core's
        // `Spell::CheckCast` (`Spell.cpp:5745`, reached through `WorldObject::CastSpell`,
        // `Object.cpp:2222`); the site is this call. One line per (bot, spell), so a rotation that
        // keeps asking for an impossible cast does not flood.
        // Item 515: a NO_POWER refusal repeats as the pool drains and refills, so it is logged once per
        // 5 s bucket instead of once per level (every other result keeps one line per spell).
        bool logRefusal;
        if (result == SPELL_FAILED_NO_POWER)
        {
            uint32 const bucket = getMSTime() / 5000u + 1;
            uint32& stored = StateFor(bot).NoPowerLogBucket[castId];
            logRefusal = stored != bucket;
            stored = bucket;
        }
        else
            logRefusal = StateFor(bot).RefusalLogged.insert((uint64(castId) << 8) | 3u).second;
        if (logRefusal)
        {
            char const* const resultName = SpellCastResultName(result);
            BotEvent refused("Combat", "rotation", "cast_refused");
            FightSpan(refused.Bot(bot), bot).Str("strategy", strategyName).Str("spell", gateSpell)
                .Str("result", resultName ? resultName : "unmapped result").UInt("result_id", uint32(result))
                .Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line);
            if (result == SPELL_FAILED_NO_POWER)
            {
                // Item 515: which power is short, and by how much.
                Powers const pt = bot->GetPowerType();
                refused.Int("power", int(pt)).UInt("power_now", bot->GetPower(pt)).UInt("power_max", bot->GetMaxPower(pt));
                int p2 = -1;
                for (uint32 p = 0; p < MAX_POWERS; ++p)
                    if (Powers(p) != pt && bot->GetPowerIndex(Powers(p)) < MAX_POWERS_PER_CLASS && bot->GetMaxPower(Powers(p)) > 0)
                    {
                        p2 = int(p);
                        break;
                    }
                if (p2 >= 0)
                    refused.Int("power2", p2).UInt("power2_now", bot->GetPower(Powers(p2))).UInt("power2_max", bot->GetMaxPower(Powers(p2)));
                else
                    refused.Int("power2", -1).UInt("power2_now", 0).UInt("power2_max", 0);
                std::string cost;
                for (SpellPowerCost const& c : castInfo->CalcPowerCost(bot, castInfo->GetSchoolMask()))
                    cost += Trinity::StringFormat("{}{}:{}", cost.empty() ? "" : " ", int(c.Power), c.Amount);
                refused.Str("cost", cost);
            }
            refused.Emit();
        }
        else if (castId != spellId)
        {
            // An override cast prints its pre-cast line on every attempt; its refusal is closed the
            // same way when the one-per-spell REFUSED line was written earlier.
            char const* const resultName = SpellCastResultName(result);
            FightSpan(BotEvent("Combat", "rotation", "cast_refused").Bot(bot), bot).Bool("again", true).Str("strategy", strategyName)
                .Str("spell", gateSpell).Str("result", resultName ? resultName : "unmapped result").UInt("result_id", uint32(result))
                .Str("site", BOT_ROTATION_SITE).UInt("line", rule.Line).Emit();
        }
    }

    return false;
}

// ---------------------------------------------------------------------------------------------------------
// Item 1033 phase B: per-cast kick assignment from the party timeline.
// ---------------------------------------------------------------------------------------------------------

namespace
{
    constexpr int64 BOT_KICK_STEP_IN_MIN_LEFT_MS = BOT_INTERRUPT_MIN_REMAINING_MS;   // arrive with this much of the cast left
    constexpr float BOT_KICK_MELEE_KICK_RANGE = 8.0f;                                // a kick up to this far is a melee kick

    // The enemy cast instance of \a caster that is the timeline entry \a spellId, or null.
    Spell* KickableCast(Unit* caster, uint32 spellId, Unit* kicker)
    {
        for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
        {
            Spell* spell = caster->GetCurrentSpell(CurrentSpellTypes(i));
            if (!spell || !spell->m_spellInfo || spell->m_spellInfo->Id != spellId)
                continue;
            if ((spell->getState() == SPELL_STATE_CHANNELING
                || (spell->getState() == SPELL_STATE_PREPARING && spell->GetCastTime() > 0.0f))
                && spell->m_spellInfo->CanBeInterrupted(kicker, caster))
                return spell;
        }
        return nullptr;
    }

    enum KickFit : int { KICK_NONE = 0, KICK_IN_RANGE = 1, KICK_STEP_IN = 2 };

    // Whether \a bot can kick \a caster with \a remainingMs of the cast left: where it stands (in range with line of
    // sight), by stepping in (a melee damage dealer, caster within Bot.Timeline.KickStepInYards, arriving with
    // >= 350 ms left) or not. \a why is the verdict's reason.
    KickFit EvaluateKicker(Player* bot, SpellInfo const* kick, Unit* caster, int64 remainingMs, std::string& why)
    {
        if (!bot->IsAlive())
        {
            why = "dead";
            return KICK_NONE;
        }
        if (!kick)
        {
            why = "not_ready";
            return KICK_NONE;
        }
        if (KickInRange(bot, kick, caster))
        {
            why = "in_range";
            return KICK_IN_RANGE;
        }
        float const range = kick->GetMaxRange(false, bot);
        if (range > BOT_KICK_MELEE_KICK_RANGE)
        {
            why = bot->GetDistance(caster) > range ? "out_of_range" : "no_los";
            return KICK_NONE;
        }
        if (sBotLfgMgr->IsPartyTank(bot))
        {
            why = "tank_no_step_in";
            return KICK_NONE;
        }
        if (sBotRotationMgr->IsPartyHealer(bot))
        {
            why = "healer_no_step_in";
            return KICK_NONE;
        }
        float const distance = bot->GetDistance(caster);
        if (distance > sBotTimeline->KickStepInYards())
        {
            why = Trinity::StringFormat("beyond_step_in_yards({:.1f})", distance);
            return KICK_NONE;
        }
        float const speed = std::max(1.0f, bot->GetSpeed(MOVE_RUN));
        int64 const travelMs = int64(std::max(0.0f, distance - 4.0f) / speed * 1000.0f);
        if (remainingMs - travelMs < BOT_KICK_STEP_IN_MIN_LEFT_MS)
        {
            why = Trinity::StringFormat("too_late_to_arrive(travel {} ms of {})", travelMs, remainingMs);
            return KICK_NONE;
        }
        why = Trinity::StringFormat("step_in(travel {} ms)", travelMs);
        return KICK_STEP_IN;
    }

    bool KickSkipOnce(ObjectGuid bot, uint64 castKey, uint32 higherSpell)
    {
        static std::mutex lock;
        static std::set<std::tuple<ObjectGuid, uint64, uint32>> logged;
        std::lock_guard<std::mutex> guard(lock);
        if (logged.size() > 4000)
            logged.clear();
        return logged.emplace(bot, castKey, higherSpell).second;
    }
}

// ---- Item 1033 phase C: the consumers of the survival projection. ----

namespace
{
    /// What \a info does for \a target when cast by \a healer, read from its effects: damage taken reduced
    /// (SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN), damage redirected (SPELL_AURA_SPLIT_DAMAGE_PCT), an absorb
    /// (SPELL_AURA_SCHOOL_ABSORB, through the heal reader's shield amount) and a death turned into a share of the
    /// maximum health (a healing-modifier aura beside a dummy effect that names the share). True when it protects.
    bool ProtectionOf(Player* healer, Unit* target, SpellInfo const* info, BotTimeline::ExternalClaim& claim)
    {
        bool healingMod = false;
        float dummyPct = 0.0f;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (effect.IsAura() && effect.ApplyAuraName == SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN)
            {
                float const value = float(effect.CalcValue(healer, nullptr, target));
                if (value < 0.0f)
                    claim.ReducePct += -value / 100.0f;
            }
            else if (effect.IsAura() && effect.ApplyAuraName == SPELL_AURA_SPLIT_DAMAGE_PCT)
                claim.SplitPct += float(effect.CalcValue(healer, nullptr, target)) / 100.0f;
            else if (effect.IsAura() && effect.ApplyAuraName == SPELL_AURA_MOD_HEALING_PCT)
                healingMod = true;
            else if (effect.IsEffect(SPELL_EFFECT_DUMMY))
                dummyPct = float(effect.CalcValue(healer, nullptr, target));
        }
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
        claim.ReducePct = std::min(claim.ReducePct, 1.0f);
        claim.SplitPct = std::min(claim.SplitPct, 1.0f);
        return claim.ReducePct > 0.0f || claim.SplitPct > 0.0f || claim.Absorb > 0.0f || claim.RescuePct > 0.0f;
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
            std::lock_guard<std::mutex> interruptLock(_interruptMutex);
            auto const itr = _interruptClaims.find(entry.Caster);
            if (itr == _interruptClaims.end() || !itr->second.Assigned || itr->second.KickIssuedMs != 0 || itr->second.SpellId != entry.SpellId)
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
    BotTimeline::View const result = sBotTimeline->Evaluate(*list, index, now, memoKicked, claims);
    if (afterOut)
        *afterOut = sBotTimeline->Evaluate(*list, index, now, memoKicked, claimsWithExtra);
    return result;
}

uint32 BotRotationMgr::TimelineDeadlyCount(Unit* anchor) const
{
    if (!sBotTimeline->IsEnabled() || !anchor || !anchor->IsPlayer() || !anchor->GetMap())
        return 0;
    Group const* const group = anchor->ToPlayer()->GetGroup();
    uint32 count = 0;
    if (!group)
        return TimelineViewOf(anchor).DeadlyClaimed ? 1 : 0;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const partyMember = reference.GetSource())
            if (partyMember->GetMap() == anchor->GetMap() && partyMember->IsAlive() && TimelineViewOf(partyMember).DeadlyClaimed)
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

bool BotRotationMgr::GroupCooldownBlocked(Player* bot) const
{
    if (!sBotTimeline->GroupCooldown() || !bot->GetMap())
        return true;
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
    if (!list || !before.Present || before.Driver < 0)
        return;
    BotTimeline::Entry const& driver = list->Entries[uint32(before.Driver)];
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
    uint32 impact = 0;
    for (BotTimeline::Target const& t : driver.Targets)
        if (t.Member == target->GetGUID())
            impact = std::max(t.ImpactMs, driver.SpellId ? t.ImpactMs : driver.DueMs);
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
        .UInt("driver_spell", driver.SpellId).UInt("driver_caster_guid", driver.Caster.GetCounter()).Bool("by_ability", base.ByAbility)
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
    BotTimeline::ListPtr const list = AcquireTimeline(bot);
    BotTimeline::View const view = TimelineViewOf(bot);
    if (!list || !view.Present)
        return;
    std::string drivers = view.Driver >= 0 ? DriverTextOf(list->Entries[uint32(view.Driver)]) : std::string("-");
    uint32 const now = GameTime::GetGameTimeMS();
    BotEvent("Combat", "timeline", "defensive").Bot(bot).UInt("spell", info->Id).Str("spell_name", (*info->SpellName)[LOCALE_enUS])
        .Real("projection_pct", view.ClaimedLowestPct).Real("raw_projection_pct", view.LowestPct).Str("drivers", drivers)
        .Bool("by_ability", view.ByAbility).Bool("skipped_for_external", false).Real("hp_pct", bot->GetHealthPct()).Emit();
    sBotTimeline->AddWatch("defensive", { { bot->GetGUID(), bot->GetName() } }, bot->GetName(), info->Id, now, drivers);
    // The defensive stands as a claim on the member too: a second protection on the same predicted hit is not wanted.
    if (view.Driver >= 0)
    {
        BotTimeline::ExternalClaim claim;
        if (ProtectionOf(bot, bot, info, claim))
        {
            BotTimeline::Entry const& driver = list->Entries[uint32(view.Driver)];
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
            uint32 impact = 0;
            for (BotTimeline::Target const& t : driver.Targets)
                if (t.Member == bot->GetGUID())
                    impact = t.ImpactMs;
            claim.ReleaseMs = list->BuiltMs + std::max(impact, now - list->BuiltMs) + 700;
            int32 const duration = info->GetDuration();
            claim.EffectEndMs = now + uint32(duration > 0 ? duration : 10000);
            sBotTimeline->TakeExternal(std::move(claim));
        }
    }
}

void BotRotationMgr::OnTimelineGroupCooldownCast(Player* bot, SpellInfo const* info)
{
    if (!sBotTimeline->GroupCooldown() || !info || !bot->GetMap())
        return;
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
                if (partyMember->GetMap() == bot->GetMap() && partyMember->IsAlive() && TimelineViewOf(partyMember).DeadlyClaimed)
                {
                    deadly.emplace_back(partyMember->GetGUID(), partyMember->GetName());
                    names += (names.empty() ? "" : ",") + partyMember->GetName();
                }
    if (!sBotTimeline->TakeGroup(claim))
        return;
    BotEvent("Combat", "timeline", "group_cooldown").Bot(bot).UInt("spell", info->Id).Str("spell_name", (*info->SpellName)[LOCALE_enUS])
        .UInt("members_deadly", uint32(deadly.size())).Str("members", names).UInt("threshold", sBotTimeline->GroupCooldownMembers())
        .Bool("healer", IsPartyHealer(bot)).UInt("window_ms", sBotTimeline->HorizonMs()).Emit();
    if (!deadly.empty())
        sBotTimeline->AddWatch("group_cooldown", std::move(deadly), bot->GetName(), info->Id, now, names);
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

Unit* BotRotationMgr::AssignedKickCaster(Player* bot) const
{
    if (!sBotTimeline->KickAssign() || !bot)
        return nullptr;
    ObjectGuid victimGuid;
    {
        std::lock_guard<std::mutex> interruptLock(_interruptMutex);
        for (auto const& [guid, claim] : _interruptClaims)
            if (claim.Assigned && claim.Holder == bot->GetGUID() && claim.KickIssuedMs == 0)
            {
                victimGuid = guid;
                break;
            }
    }
    return victimGuid.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*bot, victimGuid);
}

int BotRotationMgr::KickAssignVerdict(Unit* victim, Spell* cast, Unit* asker)
{
    if (!sBotTimeline->KickAssign() || !asker || !asker->IsPlayer() || !victim || !cast || !cast->m_spellInfo)
        return 0;
    BotTimeline::ListPtr const list = AcquireTimeline(asker);
    if (!list)
        return 0;
    bool listed = false;
    for (BotTimeline::Entry const& entry : list->Entries)
        if (IsCastBarSource(entry) && entry.Interruptible && entry.Caster == victim->GetGUID() && entry.SpellId == cast->m_spellInfo->Id)
        {
            listed = true;
            break;
        }
    if (!listed)
        return 0;

    std::lock_guard<std::mutex> interruptLock(_interruptMutex);
    auto const itr = _interruptClaims.find(victim->GetGUID());
    if (itr == _interruptClaims.end() || itr->second.CastId != cast->m_castId)
        return 2;
    if (!itr->second.Assigned)
        return 0;
    return itr->second.Holder == asker->GetGUID() && itr->second.KickIssuedMs == 0 ? 1 : 2;
}

void BotRotationMgr::UpdateKickAssignments(Player* bot, BotTimeline::ListPtr const& list)
{
    if (!sBotTimeline->KickAssign() || !bot)
        return;
    uint32 const nowMs = getMSTime();

    // ---- This bot's own part: the step-in walk, the way back, the kick outcome. ----
    struct Mine { ObjectGuid Victim; InterruptClaim Claim; };
    std::vector<Mine> mine;
    {
        std::lock_guard<std::mutex> interruptLock(_interruptMutex);
        for (auto const& [guid, claim] : _interruptClaims)
            if (claim.Holder == bot->GetGUID())
                mine.push_back({ guid, claim });
    }
    for (Mine const& m : mine)
    {
        Unit* const caster = ObjectAccessor::GetUnit(*bot, m.Victim);
        if (m.Claim.Assigned && m.Claim.StepIn && m.Claim.KickIssuedMs == 0 && caster && caster->IsAlive())
        {
            StepInState state;
            bool begin = false;
            bool move = false;
            {
                std::lock_guard<std::mutex> interruptLock(_interruptMutex);
                auto itr = _stepIn.find(bot->GetGUID());
                if (itr == _stepIn.end())
                {
                    Unit const* const current = bot->GetVictim();
                    StepInState fresh;
                    fresh.Caster = m.Victim;
                    fresh.Previous = current && current != caster ? current->GetGUID() : ObjectGuid::Empty;
                    fresh.StartMs = nowMs;
                    itr = _stepIn.emplace(bot->GetGUID(), fresh).first;
                    begin = true;
                }
                if (bot->GetVictim() != caster && (begin || GetMSTimeDiffToNow(itr->second.LastMoveMs) >= 400))
                {
                    itr->second.LastMoveMs = nowMs;
                    move = true;
                }
                state = itr->second;
            }
            if (move)
            {
                if (begin)
                    BotEvent("Combat", "timeline", "kick_step_in").Bot(bot).Str("caster", caster->GetName()).UInt("caster_guid", caster->GetGUID().GetCounter())
                        .UInt("spell", m.Claim.SpellId).Real("distance", bot->GetDistance(caster)).UInt("previous_target_guid", state.Previous.GetCounter())
                        .Emit();
                BotAI::EngageTarget(bot, caster);
            }
        }

        // An assigned kicker with no victim, or out of combat, engages the caster (a player targets it); the rotation's
        // `victim and in_combat` guard then holds. A bot with a victim keeps it and kicks the caster from where it stands.
        if (m.Claim.Assigned && !m.Claim.StepIn && m.Claim.KickIssuedMs == 0 && caster && caster->IsAlive()
            && (!bot->GetVictim() || !bot->IsInCombat()) && bot->IsValidAttackTarget(caster))
        {
            bool engage = false;
            {
                std::lock_guard<std::mutex> interruptLock(_interruptMutex);
                uint32& last = _kickEngageMs[bot->GetGUID()];
                if (GetMSTimeDiffToNow(last) >= 600)
                {
                    last = nowMs;
                    engage = true;
                }
            }
            if (engage)
            {
                BotEvent("Combat", "timeline", "kick_engage").Bot(bot).Str("caster", caster->GetName()).UInt("caster_guid", caster->GetGUID().GetCounter())
                    .UInt("spell", m.Claim.SpellId).Bool("had_victim", bot->GetVictim() != nullptr).Bool("in_combat", bot->IsInCombat()).Emit();
                BotAI::EngageTarget(bot, caster);
            }
        }

        if (m.Claim.KickIssuedMs != 0 && !m.Claim.OutcomeLogged)
        {
            Spell* const still = caster ? KickableCast(caster, m.Claim.SpellId, bot) : nullptr;
            bool const sameCast = still && still->m_castId == m.Claim.CastId;
            uint32 const elapsed = nowMs - m.Claim.KickIssuedMs;
            char const* result = nullptr;
            if (!sameCast)
                result = GetMSTimeDiffToNow(m.Claim.ExpireMs - BOT_INTERRUPT_CLAIM_EXPIRY_MARGIN_MS) >= 0x7FFFFFFFu ? "landed" : "finished";
            else if (elapsed >= BOT_INTERRUPT_CLAIM_MISS_GRACE_MS)
                result = "missed";
            if (result)
            {
                bool first = false;
                {
                    std::lock_guard<std::mutex> interruptLock(_interruptMutex);
                    auto const itr = _interruptClaims.find(m.Victim);
                    if (itr != _interruptClaims.end() && itr->second.CastId == m.Claim.CastId && !itr->second.OutcomeLogged)
                    {
                        itr->second.OutcomeLogged = true;
                        first = true;
                    }
                }
                if (first)
                    BotEvent("Combat", "rotation", "interrupt").Bot(bot).Str("what", "kick_result").Str("result", result).UInt("victim_entry", m.Claim.VictimEntry)
                        .UInt("victim_guid", m.Claim.VictimGuidCounter).UInt("cast_id", m.Claim.CastId.GetCounter()).UInt("spell", m.Claim.SpellId)
                        .UInt("after_ms", elapsed).Bool("assigned", m.Claim.Assigned).Emit();
            }
        }
    }

    // The way back: the kick is issued, its claim is gone or the caster is, or the step-in outlived its time.
    StepInState back;
    bool returning = false;
    {
        std::lock_guard<std::mutex> interruptLock(_interruptMutex);
        auto const itr = _stepIn.find(bot->GetGUID());
        if (itr != _stepIn.end())
        {
            auto const claim = _interruptClaims.find(itr->second.Caster);
            bool const open = claim != _interruptClaims.end() && claim->second.Holder == bot->GetGUID() && claim->second.KickIssuedMs == 0;
            Unit const* const casterUnit = ObjectAccessor::GetUnit(*bot, itr->second.Caster);
            if (!open || !casterUnit || !casterUnit->IsAlive() || GetMSTimeDiffToNow(itr->second.StartMs) > 4000)
            {
                back = itr->second;
                returning = true;
                _stepIn.erase(itr);
            }
        }
    }
    if (returning)
    {
        Unit* const previous = back.Previous.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*bot, back.Previous);
        bool const returned = previous && previous->IsAlive() && bot->IsValidAttackTarget(previous);
        if (returned)
            BotAI::EngageTarget(bot, previous);
        BotEvent("Combat", "timeline", "kick_step_in_return").Bot(bot).UInt("caster_guid", back.Caster.GetCounter())
            .UInt("previous_target_guid", back.Previous.GetCounter()).Bool("returned", returned).UInt("away_ms", nowMs - back.StartMs).Emit();
    }

    // ---- The party's part: once per list. ----
    if (!list)
        return;
    {
        std::lock_guard<std::mutex> interruptLock(_interruptMutex);
        uint32& built = _kickPassBuilt[{ list->Key, list->MapKey }];
        if (built == list->BuiltMs)
            return;
        built = list->BuiltMs;
        if (_kickPassBuilt.size() > 256)
            _kickPassBuilt.clear();
    }

    std::vector<Player*> kickers;
    if (Group* const group = bot->GetGroup())
    {
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource())
                if (member->IsInWorld() && member->IsAlive() && member->GetMap() == bot->GetMap() && sBotMgr->IsBotLoggedIn(member->GetGUID()))
                    kickers.push_back(member);
    }
    else
        kickers.push_back(bot);
    if (kickers.empty())
        return;
    {
        // One consistent rank snapshot under one lock: RefreshInterruptRanks rewrites ranks from other
        // map threads, and a comparator that re-reads them mid-sort is undefined behaviour.
        struct Ranked { Player* Kicker; uint8 Rank; uint64 Guid; };
        std::vector<Ranked> ranked;
        ranked.reserve(kickers.size());
        {
            std::lock_guard<std::mutex> interruptLock(_interruptMutex);
            for (Player* kicker : kickers)
            {
                auto const itr = _interruptRank.find(kicker->GetGUID());
                ranked.push_back({ kicker, itr == _interruptRank.end() ? uint8(BOT_INTERRUPT_NO_RANK) : itr->second, kicker->GetGUID().GetRawValue(0) });
            }
        }
        std::sort(ranked.begin(), ranked.end(), [](Ranked const& a, Ranked const& b)
        {
            return a.Rank != b.Rank ? a.Rank < b.Rank : a.Guid < b.Guid;
        });
        for (size_t i = 0; i < ranked.size(); ++i)
            kickers[i] = ranked[i].Kicker;
    }

    struct Item
    {
        BotTimeline::Entry const* Entry;
        SpellInfo const* Info;
        int Rank;
        std::string Reason;
        bool CastBar;
    };
    std::vector<Item> items;
    uint32 const age = GameTime::GetGameTimeMS() - list->BuiltMs;
    for (BotTimeline::Entry const& entry : list->Entries)
    {
        if (!entry.Interruptible || !entry.SpellId || std::string_view(entry.Source) == "melee")
            continue;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.SpellId, bot->GetMap()->GetDifficultyID());
        if (!info)
            continue;
        Item item{ &entry, info, 5, "", IsCastBarSource(entry) };
        item.Rank = EntryKickDanger(entry, info, item.Reason);
        items.push_back(std::move(item));
    }
    std::stable_sort(items.begin(), items.end(), [](Item const& a, Item const& b)
    {
        return a.Rank != b.Rank ? a.Rank < b.Rank : a.Entry->DueMs + a.Entry->LandMs < b.Entry->DueMs + b.Entry->LandMs;
    });

    // The bots that already hold an open assignment, by holder.
    std::map<ObjectGuid, ObjectGuid> busy;   // holder -> the caster it is assigned
    struct BusyInfo { uint8 Rank; uint32 SpellId; std::string CasterName; };
    std::map<ObjectGuid, BusyInfo> busyInfo;   // holder -> the rank and spell of the assignment it holds from an earlier pass
    {
        std::lock_guard<std::mutex> interruptLock(_interruptMutex);
        for (auto const& [guid, claim] : _interruptClaims)
            if (claim.Assigned && claim.KickIssuedMs == 0)
            {
                busy[claim.Holder] = guid;
                busyInfo[claim.Holder] = { claim.DangerRank, claim.SpellId, "" };
            }
    }
    for (auto& [holder, info] : busyInfo)
    {
        if (Unit const* const held = ObjectAccessor::GetUnit(*bot, busy[holder]))
            info.CasterName = held->GetName();
        for (Item const& item : items)   // the rank the held cast has now, not the one it was assigned at
            if (item.CastBar && item.Entry->Caster == busy[holder] && item.Entry->SpellId == info.SpellId)
                info.Rank = uint8(item.Rank);
    }
    std::map<ObjectGuid, Item const*> busyItem;   // holder -> the item it was assigned in this pass or earlier

    for (Item const& item : items)
    {
        if (!item.CastBar)
            continue;
        BotTimeline::Entry const& entry = *item.Entry;
        Unit* const caster = ObjectAccessor::GetUnit(*bot, entry.Caster);
        if (!caster || !caster->IsAlive())
            continue;
        Spell* const cast = KickableCast(caster, entry.SpellId, bot);
        if (!cast || cast->m_castId.IsEmpty())
            continue;
        int64 const remaining = int64(cast->GetRemainingCastTime());
        if (remaining < BOT_INTERRUPT_MIN_REMAINING_MS)
            continue;

        // An existing claim on this cast instance stays unless an assigned holder can no longer kick.
        bool keep = false;
        {
            std::lock_guard<std::mutex> interruptLock(_interruptMutex);
            auto const itr = _interruptClaims.find(entry.Caster);
            if (itr != _interruptClaims.end() && itr->second.CastId == cast->m_castId)
            {
                InterruptClaim const& claim = itr->second;
                if (!claim.Assigned || claim.KickIssuedMs != 0)
                    keep = true;
                else
                {
                    Player* const holder = ObjectAccessor::FindConnectedPlayer(claim.Holder);
                    keep = holder && holder->IsAlive() && (claim.StepIn || ReadyKickSpell(holder));
                    if (keep)
                        busyItem[claim.Holder] = &item;
                }
            }
        }
        if (keep)
            continue;
        ReleaseInterruptClaim(caster, "assignee-lost");

        std::string considered;
        std::map<ObjectGuid, bool> preempted;
        Player* chosen = nullptr;
        SpellInfo const* chosenKick = nullptr;
        KickFit chosenFit = KICK_NONE;
        Player* stepCandidate = nullptr;
        SpellInfo const* stepKick = nullptr;
        for (Player* const kicker : kickers)
        {
            std::string why;
            auto note = [&](std::string const& text)
            {
                considered += (considered.empty() ? "" : "; ") + kicker->GetName() + ":" + text;
            };
            // A bot holding an earlier, lower-ranked assignment it has not kicked yet is taken over by this higher-ranked cast.
            bool preempt = false;
            if (busy.count(kicker->GetGUID()) && busy[kicker->GetGUID()] != entry.Caster && !busyItem.count(kicker->GetGUID()))
            {
                auto const held = busyInfo.find(kicker->GetGUID());
                preempt = held != busyInfo.end() && int(held->second.Rank) > item.Rank;
            }
            if (!preempt && busy.count(kicker->GetGUID()) && busy[kicker->GetGUID()] != entry.Caster)
            {
                // Held by an assignment to a higher-ranked cast: the lower cast is left for it.
                note("assigned_to_other_cast");
                auto const higher = busyItem.find(kicker->GetGUID());
                if (higher != busyItem.end() && higher->second->Rank < item.Rank
                    && KickSkipOnce(kicker->GetGUID(), cast->m_castId.GetCounter(), higher->second->Entry->SpellId))
                    BotEvent("Combat", "timeline", "kick_skip").Bot(kicker).Str("caster", entry.CasterName).UInt("caster_guid", entry.Caster.GetCounter())
                        .UInt("spell", entry.SpellId).Str("spell_name", entry.SpellName).UInt("rank", uint32(item.Rank))
                        .Str("saved_for", higher->second->Entry->SpellName).UInt("saved_for_spell", higher->second->Entry->SpellId)
                        .UInt("saved_for_rank", uint32(higher->second->Rank)).Str("saved_for_source", higher->second->Entry->Source).Str("why", "assigned_to_higher").Emit();
                continue;
            }
            SpellInfo const* const kick = ReadyKickSpell(kicker);
            KickFit const fit = EvaluateKicker(kicker, kick, caster, remaining, why);
            if (fit == KICK_NONE)
            {
                note(why);
                continue;
            }

            // Saving the kick: a higher-ranked entry due before this kick is back, that no other ready kicker covers.
            Item const* saved = nullptr;
            int64 const cooldownMs = std::max<int64>(kick->GetRecoveryTime(), 1000);
            for (Item const& higher : items)
            {
                if (&higher == &item || higher.Rank >= item.Rank || higher.CastBar || higher.Entry->Chance < 50)
                    continue;
                int64 const dueMs = int64(higher.Entry->DueMs) - int64(age);
                int64 const endMs = dueMs + int64(higher.Entry->LandMs);
                if (endMs <= BOT_INTERRUPT_MIN_REMAINING_MS || endMs - BOT_INTERRUPT_MIN_REMAINING_MS >= cooldownMs)
                    continue;   // already over, or this kick is back before it can still be interrupted
                Unit* const higherCaster = ObjectAccessor::GetUnit(*bot, higher.Entry->Caster);
                if (!higherCaster || !higherCaster->IsAlive())
                    continue;
                bool covered = false;
                for (Player* const other : kickers)
                {
                    std::string otherWhy;
                    if (other != kicker && (!busy.count(other->GetGUID()))
                        && EvaluateKicker(other, ReadyKickSpell(other), higherCaster, endMs, otherWhy) != KICK_NONE)
                    {
                        covered = true;
                        break;
                    }
                }
                if (!covered)
                {
                    saved = &higher;
                    break;
                }
            }
            if (saved)
            {
                note(Trinity::StringFormat("saving_for({} rank {})", saved->Entry->SpellName, saved->Rank));
                if (KickSkipOnce(kicker->GetGUID(), cast->m_castId.GetCounter(), saved->Entry->SpellId))
                    BotEvent("Combat", "timeline", "kick_skip").Bot(kicker).Str("caster", entry.CasterName).UInt("caster_guid", entry.Caster.GetCounter())
                        .UInt("spell", entry.SpellId).Str("spell_name", entry.SpellName).UInt("rank", uint32(item.Rank))
                        .Str("saved_for", saved->Entry->SpellName).UInt("saved_for_spell", saved->Entry->SpellId)
                        .UInt("saved_for_rank", uint32(saved->Rank)).Str("saved_for_source", saved->Entry->Source)
                        .Int("saved_for_due_ms", int64(saved->Entry->DueMs) - int64(age)).UInt("kick_cooldown_ms", uint32(cooldownMs))
                        .Str("why", "due_before_kick_returns").Emit();
                continue;
            }
            note(preempt ? why + ",preempts_lower_rank_assignment" : why);
            if (preempt)
                preempted[kicker->GetGUID()] = true;
            if (fit == KICK_IN_RANGE && !chosen)
            {
                chosen = kicker;
                chosenKick = kick;
                chosenFit = fit;
            }
            else if (fit == KICK_STEP_IN && !stepCandidate)
            {
                stepCandidate = kicker;
                stepKick = kick;
            }
        }
        if (!chosen && stepCandidate)
        {
            chosen = stepCandidate;
            chosenKick = stepKick;
            chosenFit = KICK_STEP_IN;
        }
        if (!chosen)
            continue;

        (void)chosenKick;
        if (preempted.count(chosen->GetGUID()))
        {
            BusyInfo const lower = busyInfo[chosen->GetGUID()];
            if (Unit* const lowerCaster = ObjectAccessor::GetUnit(*bot, busy[chosen->GetGUID()]))
                ReleaseInterruptClaim(lowerCaster, "reassigned-to-higher-rank");
            SpellInfo const* const lowerInfo = sSpellMgr->GetSpellInfo(lower.SpellId, DIFFICULTY_NONE);
            BotEvent("Combat", "timeline", "kick_skip").Bot(chosen).Str("caster", lower.CasterName).UInt("spell", lower.SpellId)
                .Str("spell_name", lowerInfo ? (*lowerInfo->SpellName)[LOCALE_enUS] : "").UInt("rank", uint32(lower.Rank))
                .Str("saved_for", entry.SpellName).UInt("saved_for_spell", entry.SpellId).UInt("saved_for_rank", uint32(item.Rank))
                .Str("saved_for_source", entry.Source).Str("why", "reassigned_to_higher").Emit();
            busy.erase(chosen->GetGUID());
        }
        {
            std::lock_guard<std::mutex> interruptLock(_interruptMutex);
            InterruptClaim& claim = _interruptClaims[entry.Caster];
            claim = InterruptClaim();
            claim.CastId = cast->m_castId;
            claim.VictimEntry = caster->GetEntry();
            claim.VictimGuidCounter = caster->GetGUID().GetCounter();
            claim.SpellId = entry.SpellId;
            claim.Holder = chosen->GetGUID();
            claim.HolderName = chosen->GetName();
            claim.ExpireMs = nowMs + uint32(remaining) + BOT_INTERRUPT_CLAIM_EXPIRY_MARGIN_MS;
            claim.Assigned = true;
            claim.StepIn = chosenFit == KICK_STEP_IN;
            claim.DangerRank = uint8(item.Rank);
        }
        busy[chosen->GetGUID()] = entry.Caster;
        busyItem[chosen->GetGUID()] = &item;
        BotEvent("Combat", "timeline", "kick_assign").By("framework").Str("caster", entry.CasterName).UInt("caster_entry", entry.CasterEntry)
            .UInt("caster_guid", entry.Caster.GetCounter()).UInt("spell", entry.SpellId).Str("spell_name", entry.SpellName)
            .UInt("cast_id", cast->m_castId.GetCounter()).UInt("rank", uint32(item.Rank)).Str("rank_reason", item.Reason)
            .Str("assigned", chosen->GetName()).Str("why", chosenFit == KICK_IN_RANGE ? "in_range" : "step_in")
            .UInt("remaining_ms", uint32(remaining)).Real("distance", chosen->GetDistance(caster)).Str("considered", considered).Emit();
    }
}

void BotRotationMgr::UpdateBot(Player* bot, uint32 /*diff*/)
{
    // Say *why* the rotation is not running for a bot, once per bot + reason per
    // level. Without this the two hardest cases look identical from the outside -
    // "the bot just stands there" - and both have happened: a step that cannot
    // succeed (a mounted bot, 13 786 failed casts) and a bot with no combat to
    // enter (its route is walking to a mob thousands of yards away).
    auto diag = [&](uint32 code, char const* why)
    {
        if (sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false) &&
            SkipLogOnce(bot, 0xF0000000u | code))
            FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "idle").Str("why", why).Emit();
    };

    if (!_loaded || !bot || !bot->IsInWorld() || !bot->IsAlive())
        return;

    // Item 1033: while any party member is in combat each bot's own update refreshes the party's list once it
    // is older than Bot.Timeline.RefreshMs (the readers keep getting the cached one); out of combat nothing builds.
    if (sBotTimeline->IsEnabled() && bot->GetMap())
    {
        bool engaged = bot->IsInCombat();
        if (!engaged)
            if (Group const* const group = bot->GetGroup())
                for (GroupReference const& reference : group->GetMembers())
                    if (Player const* const partyMember = reference.GetSource())
                        if (partyMember->GetMap() == bot->GetMap() && partyMember->IsInCombat())
                        {
                            engaged = true;
                            break;
                        }
        if (engaged)
            UpdateKickAssignments(bot, AcquireTimeline(bot));
    }

    // Roadmap item 355: before the rotation asks who is interruptible, make sure
    // the party's interrupt ranks reflect the run this bot is (or is no longer)
    // in. Cheap - a group walk and a per-member rotation lookup - and it keeps the
    // schedule deterministic from the first tick to the last.
    RefreshInterruptRanks(bot);
    // Roadmap item 355: a claim whose enemy cast outlived its own remaining time is dropped here,
    // so a claim can never sit around blocking a backup even when nothing asks about the victim.
    ReleaseStaleInterruptClaims();

    // Roadmap item 323, part 1: resolve the post-cast ground-truth checks this bot is owed before
    // anything below can return, so a cast that landed nowhere is reported even on a tick the
    // rotation is skipped (out of combat, no spec, a channel in progress).
    VerifyPendingCasts(bot);
    // Item 668: a conjure cast whose item has landed in the bags since says so.
    CheckConjure(bot);

    uint32 const now = getMSTime();

    // Roadmap item 221's out-of-melee book: it runs for the party's tank on every
    // tick, before anything below can return, because the number it keeps *is*
    // the comparison between the two strategies (a strategy whose rotation closes
    // the gap spends less of the fight out of reach). A tank's rotation is where
    // the strategy acts on it, below.
    if (bot->IsAlive())
        TrackOutOfMelee(bot, bot->GetVictim(), now);

    // Roadmap item 247: the party's dead come before the rotation. Every rotation
    // target kind skips a corpse (the healer and peel kinds are alive-only), so a
    // dead member is invisible to the rotation however its rows are authored; the
    // assistant beside the rotation raises them. It is not a rotation step and has
    // its own switch (`Bot.Resurrect.Enabled`), so it runs before the rotation's
    // own one - a bot with its rotation turned off still brings its party back.
    if (TryResurrectPartyMember(bot, bot->IsInCombat()))
        return;

    if (!sConfigMgr->GetBoolDefault("Bot.Rotation.Enabled", true))
        return;

    // Roadmap item 232 (the heal swap policy) runs here, ahead of the return
    // below, because it is the one decision that has to be made *while the bot is
    // casting*: the `UNIT_STATE_CASTING` early-return is otherwise what freezes
    // the healer on its original target for the whole cast. When it swaps it
    // cancels that cast, so the ordinary rotation below re-aims in the same tick; a
    // swap that does not fire leaves everything exactly as it was.
    TryHealSwap(bot, now);

    // Never interrupt an in-flight cast/channel: the questing controller uses
    // channeled quest items (e.g. Milly's Fire Extinguisher, 5 s) that would
    // otherwise be broken by the next rotation cast.
    // Item 855: the pack retreat interrupts a running channel or cast-time spell and the rotation
    // below then starts instants only.
    bool const retreating = sBotQuestMgr->IsRetreating(bot);
    if (retreating && bot->HasUnitState(UNIT_STATE_CASTING))
    {
        Spell const* const running = bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL)
            ? bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL) : bot->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        if (running && running->m_spellInfo && (running->m_spellInfo->IsChanneled() || running->GetCastTime() > 0))
        {
            FightSpan(BotEvent("Combat", "rotation", "interrupt").Bot(bot), bot).Str("what", "retreat_interrupt")
                .UInt("spell", running->m_spellInfo->Id).Str("site", BOT_ROTATION_SITE).Emit();
            bot->InterruptNonMeleeSpells(false);
        }
    }
    if (bot->HasUnitState(UNIT_STATE_CASTING))
    {
        ProbeInterruptMissedWhileCasting(bot);
        if (CastingKickException(bot))
        {
            BotEvent("Combat", "rotation", "interrupt").Bot(bot).Str("what", "casting_cancel").Emit();
            bot->InterruptNonMeleeSpells(false);
        }
        else
        {
            // The rotation's `cancel_channel` rules are asked while the bot casts or channels, in and
            // out of combat: out of combat a ready bot stands up from Recuperate / food / drink instead
            // of sitting it out, in combat a rule cuts a channel (Mana Tea 115294). Every other rule
            // waits for the cast.
            if (uint32 const castSpec = GetRotationSpec(bot))
                if (BotRotationDsl::Program const* const castProgram = ResolveRotationProgram(bot, castSpec))
                {
                    BotRotationDsl::Context castCtx(bot, bot->GetVictim(), *this);
                    for (BotRotationDsl::Rule const& rule : castProgram->Rules())
                        if (rule.Action.Kind == BotRotationDsl::ActionKind::CancelChannel
                            && BotRotationDsl::Program::Match(rule, castCtx) && CancelChannel(bot))
                            return;
                }
            diag(1, "casting/channeling");
            return;
        }
    }

    uint32 const spec = GetRotationSpec(bot);
    if (!spec)
    {
        diag(2, "no rotation spec");
        return;
    }

    // The bot's strategy (roadmap item 221): its rotation, else the config
    // default's rotation for this spec (logged once per bot, because a bot playing
    // another strategy's rotation is otherwise invisible).
    BotStrategy const* const strategy = ResolveStrategy(bot);
    BotStrategy const* rotationOwner = nullptr;
    BotRotationDsl::Program const* const program = ResolveRotationProgram(bot, spec, &rotationOwner);
    if (!program)
    {
        diag(3, "spec has no rotation");
        return;
    }

    if (strategy && rotationOwner != strategy
        && SkipLogOnce(bot, 0xF0000020u))
        BotEvent("Combat", "spec", "rotation_fallback").Bot(bot).Str("spec", GetSpecName(spec)).Str("strategy", strategy->Name)
            .Str("used", rotationOwner ? rotationOwner->Name : _defaultStrategy).Emit();

    uint32& nextAction = StateFor(bot).NextActionMs;
    if (now < nextAction)
        return;
    nextAction = now + ROTATION_INTERVAL_MS;
    // Item 1073: a global cooldown that ends before the next interval wakes the rotation at its end, not up to an
    // interval later: a bot casting on every global cooldown lost ~100 ms per cast (a Holy Paladin at 93% busy with
    // no gap longer than a global cooldown).
    if (SpellInfo const* const gcdProbe = sSpellMgr->GetSpellInfo(ROTATION_GCD_PROBE_SPELL, DIFFICULTY_NONE))
        if (uint32 const gcdLeftMs = uint32(bot->GetSpellHistory()->GetRemainingGlobalCooldown(gcdProbe).count());
            gcdLeftMs > 0 && gcdLeftMs < ROTATION_INTERVAL_MS)
            nextAction = now + gcdLeftMs;

    bool const inCombat = bot->IsInCombat();

    // Make sure the bot has something to fight if it is already in combat (a
    // grouped/following bot defending itself never gets a victim assigned by
    // the quest controller).
    //
    // A dead victim is not a victim (roadmap item 131's fourth live symptom:
    // *"Levelbot is attacking a dead monster non-stop"*, and the pack's death
    // never ended its combat). Nothing in the core clears it: the bot keeps
    // `attacking` the corpse, so its swings keep landing on a dead unit, its
    // melee keeps the combat reference alive (and the next `FindNearbyAttacker`
    // only replaces the victim if a *living* attacker is there at that instant).
    // Dropping the attack here is what lets the core's own out-of-combat timer
    // run: the pack's death ends the fight, and anything that is still hostile
    // and alive is re-acquired below (or by the assist) on the next tick.
    Unit* victim = bot->GetVictim();
    if (victim && !victim->IsAlive())
    {
        bot->AttackStop();
        victim = nullptr;
    }

    // Item 809: a stealthed rogue engaged with the swing held (BotAI::EngageTarget) starts it once
    // Stealth is gone (the opener landed) or the hold lapsed (the opener could not fire).
    if (victim && bot->GetClass() == CLASS_ROGUE && !bot->HasUnitState(UNIT_STATE_MELEE_ATTACKING)
        && !BotAI::StealthHoldsMelee(bot, victim))
    {
        FightSpan(BotEvent("Combat", "rotation", "cast").Bot(bot), bot).Str("what", "starts_melee").Str("target", victim->GetName())
            .Str("why", bot->HasAuraType(SPELL_AURA_MOD_STEALTH) ? "stealth hold lapsed, opener did not fire" : "stealth gone")
            .Real("distance", bot->GetDistance(victim)).Bool("in_combat", bot->IsInCombat()).Bool("victim_targets_bot", victim->GetVictim() == bot).Emit();
        bot->Attack(victim, true);
    }

    // Item 810: a questing bot's victim is the target layer's (`BotTargetMgr`) - it answers the
    // attackers itself, and a travelling bot it lets keep moving must not be turned round here.
    if (inCombat && !victim && !sBotQuestMgr->TargetLayerOwns(bot))
    {
        // Item 998: the in-instance party tank's victim has one owner - its threat view. The plain
        // nearest attacker would pick a mob already hitting the tank over one loose on the healer.
        if (bot->GetMap() && bot->GetMap()->Instanceable() && sBotLfgMgr->IsPartyTank(bot))
            victim = BotAI::TankThreatPick(bot);
        else
            victim = FindNearbyAttacker(bot);
        if (victim)
        {
            // The same mount gate as the quest controller's attack: `Unit::Attack`
            // refuses a mounted player, so a bot attacked while riding could never
            // retaliate (the travel layer keeps a questing bot mounted).
            // (`BotAI::EngageTarget` dismounts; roadmap item 795: from range for a ranged posture.)
            BotAI::EngageTarget(bot, victim);
        }
    }

    bool const debug = sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false);

    // Roadmap item 221's out-of-melee behaviour, as a policy instead of a
    // call-site test: a tank inside an instance whose strategy does not ask for
    // the out-of-melee rows runs no rotation step while it is out of reach of its
    // victim (today's rule - the finding the item is built on). A strategy that
    // *does* ask for them - Voidspark's, whose rotation carries the ranged engage
    // and the gap closers - keeps running, which is the whole point of the row.
    if (!RunsOutOfMeleeRotation(bot) && victim && bot->GetMap() && bot->GetMap()->Instanceable()
        && sBotLfgMgr->IsPartyTank(bot) && !bot->IsWithinMeleeRange(victim))
    {
        diag(5, "the tank is out of melee reach (its strategy runs no out-of-melee rotation)");
        return;
    }

    // Roadmap item 267: the rotation plays from the parsed DSL rules. One loader, one evaluator -
    // the row-based walker this replaces (`bot_rotation` + `bot_rotation_condition`) is gone with
    // its tables, so a rotation that is not DSL text has no representation left.
    if (!inCombat)
        diag(6, "out of combat (the rotation's own in_combat gates decide)");
    if (!RunDslRotation(bot, *program, debug) && inCombat && debug)
        NoteRotationIdle(bot, now);
}

void BotRotationMgr::NoteRotationIdle(Player* bot, uint32 now)
{
    // Item 1032: an in-combat tick whose rotation walk cast nothing, with the reason - the first rule
    // that wanted to cast and the gate or core result that stopped it, else nothing matched (with or
    // without a victim) - and the bot's movement and victim geometry, so an idle gap in a fight is
    // attributable. One event on a change of reason, else at most one per second.
    BotRotationState& state = StateFor(bot);
    Unit* const victim = bot->GetVictim();
    std::string why = state.IdleWhy;
    if (why.empty())
        why = victim ? "no_rule_matched" : "no_rule_matched_no_victim";
    if (why == state.IdleEmittedWhy && now - state.IdleEmittedMs < 1000)
        return;
    state.IdleEmittedWhy = why;
    state.IdleEmittedMs = now;

    BotEvent ev("Combat", "rotation", "idle");
    FightSpan(ev.Bot(bot), bot).Str("why", why).UInt("spell", state.IdleSpell).UInt("line", state.IdleLine)
        .Bool("moving", bot->isMoving())
        .UInt("motion", uint32(bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE)))
        .Bool("victim", victim != nullptr)
        .Real("bot_hp", bot->GetHealthPct())
        .UInt("mana", bot->GetPower(POWER_MANA));
    if (victim)
        ev.Str("victim_name", victim->GetName()).Real("victim_distance", bot->GetDistance(victim))
            .Bool("victim_los", bot->IsWithinLOSInMap(victim));
    ev.Emit();
}




