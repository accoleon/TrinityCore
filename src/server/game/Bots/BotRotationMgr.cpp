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

// BotRotationMgr: the spell helpers, the rotation DSL (gate table, parser, evaluator), Load, bot state, interrupt
// claims and ranks, strategy/rotation/spec/role selection. The combat tick is in BotRotationMgrTick.cpp; the helpers
// both parts use are in BotRotationMgrInternal.h.

#include "BotDb.h"
#include "BotBurstOrders.h"
#include "BotKickBoard.h"
#include "BotPrepOrders.h"
#include "BotTurnMemo.h"
#include "BotRotationMgr.h"
#include "BotConfig.h"
#include "BotMgr.h"
#include "BotEncounter.h"
#include "BotEncounterBoss.h"
#include "BotManaBudget.h"
#include "BotSpecMgr.h"
#include "BotAI.h"
#include "BotHazardMgr.h"
#include "BotHealPredict.h"
#include "BotConsumables.h"
#include "BotDotAura.h"
#include "BotDungeonMgr.h"
#include "BotPullApproachOrders.h"
#include "BotInstanceController.h"
#include "BotPrePull.h"
#include "BotLfgMgr.h"
#include "BotLustOrders.h"
#include "BotQuestMgr.h"
#include "BotGatherCapacity.h"
#include "BotGatherKit.h"
#include "BotPickUpRules.h"
#include "BotThreatPictures.h"
#include "BotStandOpener.h"
#include "BotTankFacing.h"
#include "BotWayOrders.h"
#include "CellImpl.h"
#include "CharacterCache.h"
#include "CharacterDatabase.h"
#include "DB2Stores.h"
#include "GameTime.h"
#include "Group.h"
#include "Creature.h"
#include "InstanceScript.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Item.h"
#include "Pet.h"
#include "SpellAuraEffects.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Player.h"
#include "ChallengeModeRun.h"
#include "Map.h"
#include "MoveSpline.h"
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
#include <limits>
#include <mutex>
#include <set>
#include "BotPerf.h"
#include "BotPerfCount.h"
#include "BotRotationMgrInternal.h"
#include "BotDispelPlanner.h"

using namespace BotRotationDetail;


namespace
{

    // Health below which a rotation step with no condition row that is a heal is
    // considered worth casting (spells without a row have no HP gate of their own).
    constexpr float DEFAULT_HEAL_HP_PCT = 90.0f;

    // `WoundedFriendCount`'s solo survival floor (as Voidspark's bots
    // do). Ungrouped, a "wounded friend" is the bot itself, but only below this
    // percent - without the clamp a scratched solo healer's `count(party_members, hp_pct <= 92)`
    // stays 1 and freezes all its damage.
    constexpr uint8 BOT_DSL_SOLO_WOUNDED_CLAMP_PCT = 45;

    // The interrupt **rank schedule**. The family's
    // `pve_order.interrupt_rank` picks the window a bot's kick may land in;
    // `RefreshInterruptRanks` assigns the rank (0..N-1 for the party's
    // interrupt-capable members, 0xFF for everyone else), and the window below
    // is read here. Rank 0 kicks at once - it is the plan-less
    // default, exactly like every bot outside a driven run.
    constexpr int64 BOT_INTERRUPT_RANK1_WINDOW_MS = 800;
    constexpr int64 BOT_INTERRUPT_RANK2_WINDOW_MS = 550;
    constexpr int64 BOT_INTERRUPT_OFF_RANK_WINDOW_MS = 450;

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

    // The spell whose periodic damage aura \a castSpellId leaves on its target (BotDotAura::Resolve), 0 for none.
    uint32 ResolveDotAuraSpell(uint32 castSpellId)
    {
        auto const shapeOf = [](uint32 id)
        {
            BotDotAura::SpellShape shape;
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(id, DIFFICULTY_NONE);
            if (!info)
                return shape;
            shape.Exists = true;
            shape.Periodic = IsPeriodicDamageSpell(info);
            for (SpellEffectInfo const& effect : info->GetEffects())
            {
                switch (effect.Effect)
                {
                    case SPELL_EFFECT_TRIGGER_SPELL:
                    case SPELL_EFFECT_TRIGGER_MISSILE:
                    case SPELL_EFFECT_TRIGGER_SPELL_WITH_VALUE:
                    case SPELL_EFFECT_TRIGGER_MISSILE_SPELL_WITH_VALUE:
                        if (effect.TriggerSpell)
                            shape.Triggers.push_back(effect.TriggerSpell);
                        break;
                    default:
                        break;
                }
            }
            return shape;
        };
        return BotDotAura::Resolve(castSpellId, shapeOf, sBotRotationMgr->LearnedDotAura(castSpellId));
    }

    // A running damage-over-time aura is what the spell is for, so it is left
    // alone until it is about to fall off; re-applying it mid-duration burns the
    // cast (live: Vampiric Touch 34914 and Shadow Word: Pain 589 were re-applied
    // on every 200 ms rotation tick).
    // Whether two casters' copies of the spell's aura coexist on one target, as Aura::CanStackWith decides for
    // different casters: a channel, SPELL_ATTR3_DOT_STACKING_RULE, or a periodic effect that does not target an area.
    // Otherwise the target holds one copy and a second caster's cast replaces it (Sunfire's area damage over time).
    bool StacksAcrossCasters(SpellInfo const* info)
    {
        if (info->IsChanneled() || info->HasAttribute(SPELL_ATTR3_DOT_STACKING_RULE))
            return true;

        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            switch (effect.ApplyAuraName)
            {
                case SPELL_AURA_PERIODIC_DAMAGE:
                case SPELL_AURA_PERIODIC_WEAPON_PERCENT_DAMAGE:
                case SPELL_AURA_PERIODIC_DUMMY:
                case SPELL_AURA_PERIODIC_HEAL:
                case SPELL_AURA_PERIODIC_TRIGGER_SPELL:
                case SPELL_AURA_PERIODIC_ENERGIZE:
                case SPELL_AURA_PERIODIC_MANA_LEECH:
                case SPELL_AURA_PERIODIC_LEECH:
                case SPELL_AURA_POWER_BURN:
                case SPELL_AURA_OBS_MOD_POWER:
                case SPELL_AURA_OBS_MOD_HEALTH:
                case SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE:
                case SPELL_AURA_PERIODIC_DAMAGE_PERCENT:
                    return !effect.IsTargetingArea();
                default:
                    break;
            }
        }
        return false;
    }

    // The target's copy of the aura that stands for the bot's own: the bot's aura; a creature's copy; or, for an aura two
    // casters cannot hold side by side on one target, whichever caster's copy the target holds (the bot's cast would only
    // replace it).
    Aura* OwnTargetAura(Unit* target, uint32 spellId, ObjectGuid caster)
    {
        if (Aura* own = target->GetAura(spellId, caster))
            return own;

        Aura* other = target->GetAura(spellId);
        if (!other)
            return nullptr;
        // A creature's copy (a boss's damage over time on a member) is not another player's cast of the bot's spell.
        ObjectGuid const otherCaster = other->GetCasterGUID();
        if (!otherCaster.IsPlayer() && !otherCaster.IsPet())
            return other;
        return !StacksAcrossCasters(other->GetSpellInfo()) ? other : nullptr;
    }

    // The bot's own damage over time effect: another player's copy of the same spell is a separate aura.
    bool ShouldRefreshDot(Unit* victim, uint32 spellId, ObjectGuid caster)
    {
        if (!victim)
            return true;

        Aura* aura = OwnTargetAura(victim, spellId, caster);
        if (!aura)
            return true;

        int32 const window = std::min<int32>(DOT_REFRESH_WINDOW_MS, std::max<int32>(1000, aura->GetMaxDuration() / 4));
        return aura->GetDuration() <= window;
    }
}

namespace BotRotationDetail
{
    // The most of a cast that may be left as \a bot kicks it: any,
    // or the rank window when the bot is inside a driven run and not
    // in a battleground. \a rank and \a scheduled receive the rank it was read from and
    // whether a rank schedule was in force, for the probe line. Rank 1 waits for the last
    // 800 ms of the cast, rank >= 2 for the last 550 ms, an off-rotation member of the run
    // for the last 450 ms; rank 0 kicks at once, as does every bot outside a run.
    int64 InterruptWindowMs(Unit* bot, uint8& rank, bool& scheduled)
    {
        int64 maxRemainingMs = std::numeric_limits<int32>::max();

        rank = BOT_INTERRUPT_NO_RANK;
        scheduled = false;
        if (Player* const botPlayer = bot->ToPlayer())
        {
            if (!botPlayer->InBattleground() && sBotDungeonMgr->IsDrivingRun(botPlayer))
            {
                rank = sBotRotationMgr->GetInterruptRank(botPlayer);
                scheduled = true;
                if (rank == BOT_INTERRUPT_NO_RANK)
                    maxRemainingMs = BOT_INTERRUPT_OFF_RANK_WINDOW_MS;
                else if (rank == 1)
                    maxRemainingMs = BOT_INTERRUPT_RANK1_WINDOW_MS;
                else if (rank >= 2)
                    maxRemainingMs = BOT_INTERRUPT_RANK2_WINDOW_MS;
                // Rank 0 kicks at once.
            }
        }
        return maxRemainingMs;
    }

    // The victim's current cast an interrupt could stop, already inside the band's
    // `[InterruptLeastMs(), maxRemainingMs]` remaining-time test. This is the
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
                if (remaining < InterruptLeastMs() || remaining > maxRemainingMs)
                    continue;
                remainingMs = remaining;
                return spell;
            }
        }
        return nullptr;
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

        // A claimed cast belongs to the bot that already
        // committed a kick to it. The check releases a stale claim (a new cast on the victim,
        // a gone holder, a cast that outlived its remaining time) before answering, so a
        // backup can still take over when the holder never lands its kick.
        // A cast bar in the party's timeline is the assigned kicker's alone.
        int const verdict = sBotRotationMgr->KickAssignVerdict(victim, cast, bot);
        if (verdict == 2)
            return false;
        // An instance with a controller has no claims: its order board answered the verdict.
        if (verdict == 0 && sBotConfig->Rotation.InterruptClaim
            && !sBotRotationMgr->KickOrdersControlled(victim)
            && sBotRotationMgr->InterruptCastIsClaimed(victim, cast, bot))
            return false;

        // The jitter probe, extended with the rank the bot was assigned
        // and the window that rank allowed. It is the acceptance measurement: every kick's
        // remaining time has to sit inside its rank's window, and the windows differ by rank.
        if (scheduled && sBotConfig->Rotation.Debug)
            BotEvent("Combat", "rotation", "interrupt").Bot(bot->ToPlayer()).Str("what", "band_probe").UInt("victim_entry", victim->GetEntry())
                .UInt("remaining_ms", remainingMs).UInt("rank", uint32(rank)).UInt("window_ms", maxRemainingMs).Emit();
        return true;
    }
} // namespace BotRotationDetail

namespace
{

    // Heals that work through a spell script, an areatrigger or a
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
}

namespace
{
    /// The countdown (boss, landing moment) each member has cast its opener for.
    std::mutex PrePullOpenerLock;
    std::unordered_map<ObjectGuid, std::pair<ObjectGuid, uint32>> PrePullOpenerCast;
}

namespace BotRotationDetail
{
    void NotePrePullOpenerCast(Player* bot)
    {
        ObjectGuid boss;
        uint32 landMs = 0;
        if (!BotPrepOrders::PrePullOf(bot, boss, landMs))
            return;
        std::lock_guard<std::mutex> guard(PrePullOpenerLock);
        PrePullOpenerCast[bot->GetGUID()] = { boss, landMs };
    }

    bool IsDirectHealingSpell(SpellInfo const* spellInfo)
    {
        return spellInfo->HasEffect(SPELL_EFFECT_HEAL)
            || spellInfo->HasEffect(SPELL_EFFECT_HEAL_PCT)
            || spellInfo->HasEffect(SPELL_EFFECT_HEAL_MAX_HEALTH)
            || spellInfo->HasEffect(SPELL_EFFECT_HEAL_MECHANICAL)
            || spellInfo->HasAura(SPELL_AURA_PERIODIC_HEAL);
    }

    SpellInfo const* ScriptHealOf(Player const* healer, SpellInfo const* spellInfo)
    {
        // `spell_pri_prayer_of_mending_dummy`: Prompt Prognosis outside Discipline.
        constexpr uint32 PRAYER_OF_MENDING = 33076, PROMPT_PROGNOSIS = 1246799, PROMPT_PROGNOSIS_HEAL = 1246798, DISCIPLINE_PRIEST = 137032;
        return spellInfo->Id == PRAYER_OF_MENDING && healer->HasAura(PROMPT_PROGNOSIS) && !healer->HasAura(DISCIPLINE_PRIEST)
            ? sSpellMgr->GetSpellInfo(PROMPT_PROGNOSIS_HEAL, DIFFICULTY_NONE) : nullptr;
    }
} // namespace BotRotationDetail

namespace
{

    // Whether a spell puts health back: the direct-heal effect set
    // `BotRotationMgr::IsHealInFlightOn` tests, plus the heal-over-time aura a
    // HoT rule casts. The load-time guard reads it. It widens
    // by one level: a TRIGGER_SPELL / TRIGGER_MISSILE effect whose triggered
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

    // Defined after the gate enum (it reads `lowest_friend`).
    bool RotationHasHeal(BotRotationDsl::Program const& program);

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
    // The two scripted shaman imbues have no such bridge: **33757 Windfury Weapon and 318038
    // Flametongue Weapon each carry one SPELL_EFFECT_DUMMY and nothing else** (no
    // EffectTriggerSpell), and the enchant is applied by a core `SpellScript` -
    // `spell_sha_windfury_weapon` / `spell_sha_flametongue_weapon` in
    // spell_shaman.cpp - casting **334302 / 334294**, which each carry
    // SPELL_EFFECT_ENCHANT_ITEM_TEMPORARY (EffectMiscValue1 5401 / 5400 in this
    // client build). There is **no DB2 relation from the cast spell to the enchant
    // spell**: the script is registered by name, the imbue's SpellEffect row is
    // that single DUMMY, and the enchant entry links back only to the aura it
    // grants (319773/319778), which carries no id of the cast spell. Nothing is
    // therefore discoverable from data, so a rotation asks `weapon_imbued(334302)` /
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
    // The raid haste spells, in the order a group picks its caster (Time Warp, Bloodlust, Heroism, Fury of
    // the Aspects, the hunter pet's Primal Rage), and the exhaustion auras that refuse them.
    constexpr uint32 LUST_SPELLS[] = { 80353, 2825, 32182, 390386 };
    constexpr uint32 LUST_PET_SPELL = 264667;
    constexpr uint32 EXHAUSTION_AURAS[] = { 57724, 57723, 80354, 390435, 264689, 95809 };

    bool HasExhaustion(Player const* player)
    {
        for (uint32 aura : EXHAUSTION_AURAS)
            if (player->HasAura(aura))
                return true;
        return false;
    }

    /// The rank of \a player as its group's raid haste caster (lower first), or -1 when it cannot cast one now.
    int32 LustCasterRank(Player const* player)
    {
        if (!player->IsAlive())
            return -1;
        for (uint8 i = 0; i < std::size(LUST_SPELLS); ++i)
        {
            if (!player->HasSpell(LUST_SPELLS[i]))
                continue;
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(LUST_SPELLS[i], DIFFICULTY_NONE);
            if (info && player->GetSpellHistory()->IsReady(info))
                return i;
        }
        if (Pet const* const pet = player->GetPet())
            if (pet->IsAlive() && pet->HasSpell(LUST_PET_SPELL))
                return std::size(LUST_SPELLS);
        return -1;
    }

    /// The bot fights a boss (`boss_fight`): its instance's encounter is in progress, or \a victim is a boss creature or
    /// (outside a raid) has ten times the bot's maximum health.
    bool InBossFight(Player* bot, Unit* victim)
    {
        if (!bot->IsInCombat())
            return false;
        if (InstanceScript const* const instance = bot->GetInstanceScript())
            if (instance->IsEncounterInProgress())
                return true;
        if (!victim)
            return false;
        if (Creature const* const creature = victim->ToCreature())
            if (creature->isWorldBoss() || BotDungeonDetail::IsEncounterBoss(creature))
                return true;
        // Raid trash has ten times a player's health too: in a raid only the encounter or a boss counts.
        if (bot->GetMap()->IsRaid())
            return false;
        return victim->GetMaxHealth() >= uint64(bot->GetMaxHealth()) * 10;
    }

    /// The mana budget of a bot with a mana pool in combat: its mana now plus what it gains over the fight's projected time
    /// left (its measured gain a second this fight: regeneration, Water Shield, Mana Spring and every other return; Mana
    /// Tide Totem when known and ready within that time) as a percent of what it spends over that time at its measured spend
    /// a second this fight. The time left is the encounter's projected kill in a boss fight (the boss's health over the rate
    /// it lost health at since the bot first saw it), else the gather capacity lane's projected kill of the party's open
    /// pull. 999 without a mana pool, out of combat or before MANA_BUDGET_SETTLE_MS of the fight are measured.
    struct ManaTrack
    {
        uint32 StartMs = 0;
        uint32 LastMs = 0;
        uint32 LogMs = 0;
        int64 LastMana = 0;
        double Spent = 0.0;
        double Gained = 0.0;
        ObjectGuid Boss;
        uint64 BossHp0 = 0;
        uint32 BossMs0 = 0;
    };
    std::mutex ManaTrackMutex;
    std::unordered_map<ObjectGuid, ManaTrack> ManaTracks;
    constexpr uint32 MANA_BUDGET_SAMPLE_MS = 250;
    constexpr uint32 MANA_BUDGET_SETTLE_MS = 6000;
    constexpr uint32 MANA_BUDGET_LOG_MS = 5000;
    constexpr double MANA_BUDGET_TRASH_PRIOR_SEC = 30.0;     // a fight's time left with no open pull decision
    constexpr uint32 SPELL_MANA_TIDE_TOTEM = 16191;
    constexpr double MANA_TIDE_GAIN_SEC = 8.0 * 0.4;         // Mana Tide Totem: 8 s of 40 percent more of the measured gain

    /// The boss \a bot fights, a raid's or a dungeon's: its own health tells how long the mana has to last. The gather lane's
    /// projection knows no boss and reads every one as a short fight, on which a healer never runs dry.
    Creature* FightBoss(Player* bot)
    {
        Creature* best = nullptr;
        for (auto const& [guid, ref] : bot->GetCombatManager().GetPvECombatRefs())
            if (Creature* const c = ref->GetOther(bot)->ToCreature())
                if (c->IsAlive() && (!best || c->GetMaxHealth() > best->GetMaxHealth())
                    && (c->isWorldBoss() || BotDungeonDetail::IsEncounterBoss(c)))
                    best = c;
        return best;
    }

    /// `BotRotationMgr::PartyHitMs` of the abilities with a single hit of \a strikePct percent or more of a member's maximum health.
    int32 PartyStrikeMs(Player* bot, float pct, float strikePct)
    {
        std::vector<BotTimeline::PartyHit> const hits = sBotRotationMgr->PartyHits(bot, pct);
        BotTimeline::ListPtr const list = hits.empty() ? nullptr : AcquireTimeline(bot);
        if (!list)
            return -1;
        auto const strikes = [&](BotTimeline::PartyHit const& hit)
        {
            return std::ranges::any_of(list->Entries, [&](BotTimeline::Entry const& entry)
            {
                return entry.Caster == hit.Caster && entry.SpellId == hit.SpellId && std::ranges::any_of(entry.Targets, [&](BotTimeline::Target const& target)
                {
                    auto const member = std::ranges::find(list->Members, target.Member, &BotTimeline::Member::Guid);
                    if (member == list->Members.end() || target.SplitOver > 1)
                        return false;
                    float const single = std::max(target.StrikeUnreduced, target.TotalUnreduced / float(target.HitCount()));
                    return single * 100.0f >= strikePct * float(std::max<uint64>(1, member->MaxHealth));
                });
            });
        };
        int32 next = -1;
        for (BotTimeline::PartyHit const& hit : hits)
            if ((next < 0 || int32(hit.InMs) < next) && strikes(hit))
                next = int32(hit.InMs);
        return next;
    }

    int64 ManaBudgetPct(Player* bot, Unit* victim)
    {
        int64 const maxMana = bot->GetMaxPower(POWER_MANA);
        if (maxMana <= 0)
            return 999;
        uint32 const now = getMSTime();
        int64 const mana = bot->GetPower(POWER_MANA);
        std::lock_guard<std::mutex> lock(ManaTrackMutex);
        if (!bot->IsInCombat())
        {
            ManaTracks.erase(bot->GetGUID());
            return 999;
        }
        auto [it, fresh] = ManaTracks.try_emplace(bot->GetGUID());
        ManaTrack& t = it->second;
        if (fresh)
        {
            t.StartMs = t.LastMs = t.LogMs = now;
            t.LastMana = mana;
        }
        else if (getMSTimeDiff(t.LastMs, now) >= MANA_BUDGET_SAMPLE_MS)
        {
            int64 const delta = mana - t.LastMana;
            (delta < 0 ? t.Spent : t.Gained) += double(delta < 0 ? -delta : delta);
            t.LastMana = mana;
            t.LastMs = now;
        }
        uint32 const elapsedMs = getMSTimeDiff(t.StartMs, now);

        double leftSec = -1.0;
        char const* source = "prior";
        if (InBossFight(bot, victim))
        {
            if (Creature* const boss = FightBoss(bot))
            {
                if (t.Boss != boss->GetGUID())
                {
                    t.Boss = boss->GetGUID();
                    t.BossHp0 = boss->GetHealth();
                    t.BossMs0 = now;
                }
                uint32 const bossMs = getMSTimeDiff(t.BossMs0, now);
                double const lost = t.BossHp0 > boss->GetHealth() ? double(t.BossHp0 - boss->GetHealth()) : 0.0;
                leftSec = BotManaBudget::BossLeftSec(double(boss->GetHealth()), boss->GetHealthPct(), lost, bossMs);
                source = bossMs >= BotManaBudget::BossSettleMs && lost > 0.0 ? "boss" : "boss_prior";
            }
        }
        if (leftSec < 0.0)
            if (Group const* const group = bot->GetGroup())
                if (BotControllerRef const controller = BotControllerRef::OfObject(bot))
                {
                    leftSec = BotGatherCapacity::KillLeftSec(*controller, group->GetGUID(), now);
                    if (leftSec >= 0.0)
                        source = "gather";
                }
        if (leftSec < 0.0)
            leftSec = MANA_BUDGET_TRASH_PRIOR_SEC;
        leftSec = std::clamp(leftSec, 1.0, 600.0);

        if (elapsedMs < MANA_BUDGET_SETTLE_MS)
            return 999;
        double const sec = elapsedMs / 1000.0;
        double const spendRate = t.Spent / sec;
        double const gainRate = t.Gained / sec;
        double tideGain = 0.0;
        if (bot->HasSpell(SPELL_MANA_TIDE_TOTEM)
            && bot->GetSpellHistory()->GetRemainingCooldown(sSpellMgr->AssertSpellInfo(SPELL_MANA_TIDE_TOTEM, DIFFICULTY_NONE)) < Milliseconds(int64(leftSec * 1000.0)))
            tideGain = gainRate * MANA_TIDE_GAIN_SEC;
        int64 const pct = BotManaBudget::Pct(double(mana), gainRate, tideGain, spendRate, leftSec);
        if (getMSTimeDiff(t.LogMs, now) >= MANA_BUDGET_LOG_MS)
        {
            t.LogMs = now;
            TC_LOG_INFO("bots.rotation", "Bot '{}' Combat.mana.budget mana_pct {} left_sec {:.1f} source {} spend_ps {:.0f} gain_ps {:.0f} budget_pct {}",
                bot->GetName(), int64(bot->GetPowerPct(POWER_MANA)), leftSec, source, spendRate, gainRate, pct);
        }
        return pct;
    }

    /// The pace the cooldown reserve reads the walk to the next boss at: a straight line is shorter than the route and
    /// the trash on it, so the estimate errs towards holding.
    constexpr float BOT_RESERVE_YD_PER_S = 6.0f;
    /// How often one bot's held spell writes its `Combat.cooldown.reserve` row.
    constexpr uint32 BOT_RESERVE_LOG_MS = 30000;
    /// A major cooldown is a minute or more; a spell gated by the reserve whose record reads less is taken as this long.
    constexpr uint32 BOT_RESERVE_MAJOR_MS = 60000;
    constexpr uint32 BOT_RESERVE_UNKNOWN_MS = 120000;

    bool IsLustSpell(uint32 spellId)
    {
        return spellId == LUST_PET_SPELL || std::find(std::begin(LUST_SPELLS), std::end(LUST_SPELLS), spellId) != std::end(LUST_SPELLS);
    }

    /// The spell's cooldown as the spell book gives it: its own or its category's recovery, or one charge's.
    uint32 BaseCooldownMs(Player* bot, SpellInfo const* info)
    {
        uint32 ms = std::max(info->RecoveryTime, info->CategoryRecoveryTime);
        if (info->ChargeCategoryId)
            ms = std::max<uint32>(ms, uint32(bot->GetSpellHistory()->GetChargeRecoveryTime(info->ChargeCategoryId)));
        return ms;
    }

    bool BossReserveHolds(Player* bot, Unit* victim, uint32 spellId)
    {
        Map* const map = bot->GetMap();
        if (!map || !map->Instanceable() || InBossFight(bot, victim))
            return false;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!info)
            return false;

        // A row gates only a major cooldown with `boss_reserve`; one whose spell record carries less than a minute has its
        // cooldown elsewhere (Celestial Alignment 194223 reads 1 s) and is read as two minutes.
        uint32 cooldownMs = BaseCooldownMs(bot, info);
        if (cooldownMs < BOT_RESERVE_MAJOR_MS)
            cooldownMs = BOT_RESERVE_UNKNOWN_MS;
        float distanceYd = 0.0f;
        uint32 bossEntry = 0;
        bool const bossLeft = sBotDungeonMgr->NextBossOf(bot, distanceYd, bossEntry);
        bool guidedRun = bossLeft;
        if (!bossLeft)
        {
            BotRunRef const run = BotRunRef::OfBot(bot->GetGUID());
            guidedRun = run && run->Guided;
        }
        uint32 etaMs = bossLeft ? BotPrePull::BossEtaMs(distanceYd, BOT_RESERVE_YD_PER_S) : 0;
        BotPrePull::ReserveWhy const why = BotPrePull::Reserve(true, false, IsLustSpell(spellId), guidedRun, bossLeft, etaMs, cooldownMs);
        bool hold = BotPrePull::ReserveHolds(why);
        char const* whyName = BotPrePull::ReserveWhyName(why);
        // A pull the gather gate takes `forced` spends the reserve; while its forecast names a forced pack ahead that the
        // party reaches within the spell's cooldown, the spell is held for it as for a boss.
        if (Group const* const group = bot->GetGroup(); group && !IsLustSpell(spellId))
            if (BotControllerRef const controller = BotControllerRef::OfObject(bot))
            {
                if (BotGatherCapacity::ForcedFight(*controller, group->GetGUID()))
                {
                    hold = false;
                    whyName = "forced_fight";
                }
                else if (BotGatherCapacity::Ahead const* const ahead = BotGatherCapacity::ForcedAhead(*controller, group->GetGUID());
                    ahead && !ahead->Pulls.empty() && !hold)
                {
                    float const aheadYd = bot->GetExactDist2d(ahead->X, ahead->Y);
                    uint32 const aheadEtaMs = BotPrePull::BossEtaMs(aheadYd, BOT_RESERVE_YD_PER_S);
                    if (aheadEtaMs < cooldownMs)
                    {
                        hold = true;
                        whyName = "forced_within_cooldown";
                        distanceYd = aheadYd;
                        etaMs = aheadEtaMs;
                        bossEntry = 0;
                    }
                }
            }

        if (hold && bot->IsInCombat())
        {
            static std::mutex loggedMutex;
            static std::map<std::pair<ObjectGuid, uint32>, uint32> loggedMs;
            uint32 const now = getMSTime();
            bool emit = false;
            {
                std::lock_guard<std::mutex> lock(loggedMutex);
                uint32& logged = loggedMs[{ bot->GetGUID(), spellId }];
                if (!logged || getMSTimeDiff(logged, now) >= BOT_RESERVE_LOG_MS)
                {
                    logged = now ? now : 1;
                    emit = true;
                }
            }
            if (emit)
                BotEvent("Combat", "cooldown", "reserve").Bot(bot).UInt("spell", spellId).Str("why", whyName)
                    .UInt("cooldown_ms", cooldownMs).UInt("boss_entry", bossEntry).Real("boss_yd", distanceYd)
                    .UInt("eta_ms", etaMs).UInt("victim_entry", victim && victim->ToCreature() ? victim->GetEntry() : 0).Emit();
        }
        return hold;
    }

    /// Whether \a spellId, started now, lands at the pre-pull phase's opener moment (`BotPrePull::OpenerDue`).
    bool PrePullOpenerDue(Player* bot, uint32 spellId)
    {
        ObjectGuid bossGuid;
        uint32 landMs = 0;
        if (!BotPrepOrders::PrePullOf(bot, bossGuid, landMs))
            return false;
        {
            // One opener per member per countdown: a spell with no cooldown would be due again until the window closes.
            std::lock_guard<std::mutex> guard(PrePullOpenerLock);
            auto const cast = PrePullOpenerCast.find(bot->GetGUID());
            if (cast != PrePullOpenerCast.end() && cast->second.first == bossGuid && cast->second.second == landMs)
                return false;
        }
        Creature* const boss = ObjectAccessor::GetCreature(*bot, bossGuid);
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!boss || !boss->IsAlive() || !info)
            return false;
        int32 castMs = info->CalcCastTime();
        bot->ModSpellCastTime(info, castMs);
        return BotPrePull::OpenerDue(getMSTime(), landMs, castMs);
    }

    /// The rotation's own lust rows (`lust_caster`): the group's best-ranked caster, while no lust order of the controller
    /// holds them (`BotRotationMgr::LustOrderHolds`).
    bool IsGroupLustCaster(Player* bot)
    {
        if (LustCasterRank(bot) < 0 || sBotRotationMgr->LustOrderHolds(bot))
            return false;
        Group const* const group = bot->GetGroup();
        if (!group)
            return true;
        Player const* best = nullptr;
        int32 bestRank = 0;
        for (GroupReference const& reference : group->GetMembers())
        {
            Player const* const member = reference.GetSource();
            if (!member || !member->IsInWorld() || member->GetMap() != bot->GetMap())
                continue;
            if (member->IsAlive() && HasExhaustion(member))
                return false;
            int32 const rank = LustCasterRank(member);
            if (rank < 0)
                continue;
            if (!best || rank < bestRank || (rank == bestRank && member->GetGUID() < best->GetGUID()))
            {
                best = member;
                bestRank = rank;
            }
        }
        return best == bot;
    }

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

    // The pointer-selection scans whose bodies live further down (they need the
    // grid searcher's `EnemyCountCheck`), reached from the DSL evaluator's gate bodies above them.
    Unit* FindCastingEnemyHealer(Player* bot, float range);
    Unit* FindEnemyWithoutAura(Player* bot, uint32 aura, float range, float minHealthPct);
    Unit* FindBossMissingMyAura(Player* bot, uint32 aura, int32 refreshMs);
    Player* FindDeadMember(Player* bot, uint32 mapId, bool priority);

}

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
        { "mana_budget_pct",         G_ManaBudgetPct,        false },
        { "eating",                  G_Eating,               false },
        { "drinking",                G_Drinking,             false },
        { "is_moving",               G_IsMoving,             false },
        { "hazard_escaping",         G_HazardEscaping,       false },
        // Yards from the bot to the end of the move it is walking (0 when it stands still): a long walk is worth a speed spell.
        { "walk_remaining",          G_WalkRemaining,        false },
        // The bot answers an encounter soak (`BotAI::UpdateEncounterSoak`): the soak's hit lands on it.
        { "soaking",                 G_Soaking,              false },
        // The bot stands in a pending impact (`BotHazard::ImpactDueInMs`): a boss hit is about to land on its spot.
        { "in_pending_impact",       G_InPendingImpact,      false },
        // The damage the bot took over the last 5 s, percent of its maximum health (`BotHealPredict::Read`).
        { "damage_taken_pct",        G_DamageTakenPct,       false },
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
        { "has_my_aura",             G_HasMyAura,            false, 1 },
        { "aura_stacks",             G_AuraStacks,           false, 1 },
        { "aura_charges",            G_AuraCharges,          false, 1 },
        { "effect_value",            G_EffectValue,          false, 2 },
        { "find_aura",               G_FindAura,             false, 1 },
        { "has_mechanic",            G_HasMechanic,          false, 1 },
        { "buffs_on_self",           G_BuffsOnSelf,          false },
        { "enemies_within",          G_EnemiesWithin,        false },
        { "attackers",               G_Attackers,            false },
        { "fightable_attackers",     G_FightableAttackers,   false },
        { "alive_nearby_enemies",    G_AliveNearbyEnemies,   false },
        { "enemy_without_my_aura",   G_EnemyWithoutMyAura,   false, 1 },
        { "boss_missing_my_aura",    G_BossMissingMyAura,    false, 2 },
        { "victim",                  G_Victim,               false },
        { "victim_info",             G_VictimInfo,           false },
        { "victim_hp",               G_VictimHp,             false },
        { "victim_max_hp",           G_VictimMaxHp,          false },
        { "victim_walking_add",      G_VictimWalkingAdd,     false },
        // Yards from the bot to its victim, edge to edge (0 with no victim): a `self` step's own target is the bot.
        { "victim_distance",         G_VictimDistance,       false },
        // The victim lives within Args[0] yards and no creature nobody has pulled notices summons called here (`BotWayOrders::SummonsFit`).
        { "summons_fit",             G_SummonsFit,           false, 1 },
        // Yards from the bot's own live summon of the given creature entry to its victim; -1 with no such summon or no victim.
        { "own_summon_distance",     G_OwnSummonDistance,    false, 1 },
        // Hostile in-combat units within the second argument's yards of the bot's own live summon of the given creature entry; -1 with no such summon.
        { "own_summon_enemies",      G_OwnSummonEnemies,     false, 2 },
        // Alive group members within the second argument's yards of the bot's own live summon of the given creature entry (the
        // most over its summons); -1 with no such summon.
        { "own_summon_allies",       G_OwnSummonAllies,      false, 2 },
        // The bot's own live summons of the given creature entry within 100 yd.
        { "own_summon_count",        G_OwnSummonCount,       false, 1 },
        // The victim carries a movement slow from anyone: a second slow on it changes nothing (the strongest one holds).
        { "victim_slowed",           G_VictimSlowed,         false },
        // The victim's stun diminishing level (0 none): a stun on a diminished victim lasts half as long or less.
        { "victim_stun_dr",          G_VictimStunDr,         false },
        // The unit the encounter tactic step casts at (`BotRotationMgr::RunEncounterTactics`); none outside that step.
        { "tactic_target",           G_TacticTarget,         false },
        { "target_dispellable",      G_TargetDispellable,    false, 1 },
        { "interruptible_caster",    G_InterruptibleCaster,  false },
        { "kick_target",             G_KickTarget,           false, 1 },
        { "assigned_external",       G_AssignedExternal,     false },
        { "assigned_external_spell", G_AssignedExternalSpell, false },
        { "assigned_external_target", G_AssignedExternalTarget, false },
        // The instance controller's dispel order this bot holds, accepted and not fired: 1 / its spell / the bearer.
        { "assigned_dispel",         G_AssignedDispel,       false },
        { "assigned_dispel_spell",   G_AssignedDispelSpell,  false },
        { "assigned_dispel_target",  G_AssignedDispelTarget, false },
        // What that aura's ticks still take from its bearer until it ends, % of the bearer's maximum health (0 without an order)
        { "assigned_dispel_loss_pct", G_AssignedDispelLossPct, false },
        // The enemy the spell `Args[0]` takes the enrage off now (`BotRotationMgr::EnrageTarget`)
        { "enrage_target",           G_EnrageTarget,         false, 1 },
        // Milliseconds until the enrages of the enemies on the bot add N percent of one creature's damage together, 0 while they do, -1 when
        // no death to come brings it (`BotRotationMgr::EnrageSurgeMs`)
        { "enrage_surge_ms",         G_EnrageSurgeMs,        false, 1 },
        // Another living member of the party on the bot's map, within 40 yd, knows the spell.
        { "party_knows",             G_PartyKnows,           false, 1 },
        // The instance controller's group cooldown order this bot holds, accepted and not fired: its spell.
        { "assigned_group_cooldown_spell", G_AssignedGroupCooldownSpell, false },
        { "untaunted_enemy",         G_UntauntedEnemy,       false },
        // The tank's threat view - the victim is hitting another party member (and carries no taunt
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
        { "self_aura_amount_hp_pct", G_SelfAuraAmountHpPct,  false, 2 },
        { "weapon_imbued",           G_WeaponImbued,         false, 1 },
        { "poison_class_up",         G_PoisonClassUp,        false, 1 },
        { "heal_not_needed",         G_HealNotNeeded,        false, 1 },
        { "dot_still_running",       G_DotStillRunning,      false, 1 },
        { "target_aura",             G_TargetAura,           false, 1 },
        { "target_aura_remaining",   G_TargetAuraRemaining,  false, 1 },
        { "target_aura_stacks",      G_TargetAuraStacks,     false, 1 },  // emitter column `target_aura_stacks`
        { "target_hp_pct",           G_TargetHpPct,          false },
        // The step target's health `Bot.Heal.PredictMs` ahead (`ProjectedHealthPct`).
        { "target_projected_hp_pct", G_TargetProjectedHpPct, false },
        // The enemy damage landing on the step target within N ms (cast bars and SmartAI
        // predicted casts), % of its max health; `lead_absorb|lead_external|lead_heal` read the
        // `Bot.Heal.LeadMs.*` key of that heal action type.
        { "target_incoming_pct",     G_TargetIncomingPct,    false, 1 },
        { "target_distance",         G_TargetDistance,       false },  // emitter column `min_range`
        { "target_enemies_within",   G_TargetEnemiesWithin,  false },
        // Voidspark's demanded gate surface (mapper emits; engine answers) ---------
        { "cd_remaining",            G_CdRemaining,          false, 1 },
        { "ready_ms",                G_ReadyMs,              false, 1 },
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
        // The bot's own row's `ready` condition holds (`BotRotationMgr::IsReadyForCombat`).
        { "ready_for_combat",        G_ReadyForCombat,       false },
        { "first_gather",            G_FirstGather,          false },
        // The bot pulls a chained gather of its run: 1 while it draws and brings the pack, 2 while it stands for the pack
        // to close on it (`BotDungeonMgr::PullGatherPhase`), 0 otherwise.
        { "pull_gather",             G_PullGather,           false },
        // Milliseconds since the stand of the run's chained gather with a guide stand began, while that chain gathers or
        // fights (at least 1), 0 otherwise (`BotDungeonMgr::PullStandMs`).
        { "stand_ms",                G_StandMs,              false },
        // Milliseconds until the tank that brings a drawn gather back is at its `Party` stand, -1 while it still draws, at the
        // stand and outside a gather (`BotPullApproachOrders::StandInMs`).
        { "stand_in_ms",             G_StandInMs,            false },
        // Milliseconds until the pack the run's puller draws stands, its waits on the way included, -1 once it closes at the stand and outside a
        // gather (`BotPullApproachOrders::GatherInMs`).
        { "gather_in_ms",            G_GatherInMs,           false },
        // The pack of the run's chained gather stands stacked on its puller: at least the second argument's percent of the
        // creatures fighting the party within the first argument's yards of it or of the bot's own target at the stand and in
        // the first seconds of a boss pulled with a carried pack, false while the gather is drawn, true outside a chained
        // gather and once the stand ended (`BotPullApproachOrders::PackStacked`).
        { "pack_stacked",            G_PackStacked,          false, 2 },
        // `off_pack(yd)`: the pack the tank fights stands away from the bot and its target (`BotPullApproachOrders::OffPack`).
        { "off_pack",                G_OffPack,              false, 1 },
        // The party's enemies cast about as fast as its interrupts come back (`BotRotationMgr::InterruptsShort`).
        { "interrupts_short",        G_InterruptsShort,      false },
        { "carries",                 G_Carries,              false, 1 },
        { "movement_is_flying",      G_MovementIsFlying,     false },
        { "pet_can_bloodlust",       G_PetCanBloodlust,      false },
        // This bot is its group's raid haste caster: of the members on its map that can cast a raid haste spell,
        // the first by class (mage, shaman, evoker, hunter pet) then lowest guid; false for every member while one
        // of them carries an exhaustion aura, so one cast serves the whole group.
        { "lust_caster",             G_LustCaster,           false },
        // The bot's party has planned its raid haste for a fight the damage potion would not be back for (`BotLustOrders`).
        { "potion_waits_for_lust",   G_PotionWaitsForLust,   false },
        // The bot's party keeps a ready major cooldown (90 s; `burst_waits`: the cooldown of the spell in the argument) for a stand:
        // the pack does not stand yet, or a later fight is worth the wait (`BotLustOrders::BurstWaits`).
        { "burst_waits_for_stand",   G_BurstWaitsForStand,   false },
        { "burst_waits",             G_BurstWaits,           false, 1 },
        // `burst_in_ms(spell)`: the ms until the bot's next press of the spell in its party's burst plan, 0 while its window is there, -1 when
        // none is known (`BotBurstOrders::PressInMs`).
        { "burst_in_ms",             G_BurstInMs,            false, 1 },
        // `boss_near(spell)`: an encounter boss's first blow comes before the spell would be back, and the use is worth keeping for it
        // (`BotBurstOrders::BossNear`).
        { "boss_near",               G_BossNear,             false, 1 },
        // `target_lives(spell)`: the target is worth the long cooldown that works on it alone (`TakesLongCooldown`).
        { "target_lives",            G_TargetLives,          false, 1 },
        // The bot fights a boss: its instance's encounter is in progress, or its victim is a boss creature or
        // (outside a raid) has ten times the bot's maximum health.
        { "boss_fight",              G_BossFight,            false },
        { "keystone_running",        G_KeystoneRunning,      false },
        { "keystone_start_ms",       G_KeystoneStartMs,      false },
        // The bot's instance has an encounter boss's fight in progress (`InstanceScript::IsEncounterInProgress`).
        { "encounter_in_progress",   G_EncounterInProgress,  false },
        // The spell (a raid haste spell or a major cooldown) is held for the next boss of the bot's instance: out of a
        // boss fight, a raid haste spell while a boss is left, any other spell while the next boss's pull is nearer
        // (`BOT_RESERVE_YD_PER_S`) than the spell's cooldown; an instance with no guided run holds it out of every boss
        // fight. False outside an instance.
        { "boss_reserve",            G_BossReserve,          false, 1 },
        // The bot's run is in a boss pull's pre-pull phase and the spell, started now, lands at the moment the
        // countdown times the openers to (its cast ends then; its missile's flight comes on top).
        { "prepull_opener",          G_PrePullOpener,        false, 1 },
        // The boss of the bot's run's pre-pull phase (none outside it).
        { "prepull_target",          G_PrePullTarget,        false },
        { "pet_guid",                G_PetGuid,              false },
        { "pet_hp_pct",              G_PetHpPct,             false },
        { "pet_has_spell",           G_PetHasSpell,          false, 1 },
        { "pet_is_summon_of",        G_PetIsSummonOf,        false, 1 },
        { "pet_aura_remaining",      G_PetAuraRemaining,     false, 1 },
        // The bot owns an area trigger its cast of that spell created (Efflorescence 145205): a ground
        // effect with no aura on the caster and no cooldown is recast only once its area is gone.
        { "areatrigger_active",      G_AreaTriggerActive,    false, 1 },
        { "charges",                 G_Charges,              false, 1 },
        // The bot's own casts of the named spell ids that are launched and have not hit yet (a missile
        // with travel time: its Spell sits in SPELL_STATE_LAUNCHED on the caster's event queue until
        // the last target is processed).
        { "in_flight",               G_InFlight,             false, 1 },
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
        { "top_damage_ally",         G_TopDamageAlly,        false, 1 },
        // The group member within the second argument's yards of the bot whose first-argument-yard circle holds the most alive
        // group members (`FindAllyCluster`), and that member count.
        { "ally_cluster",            G_AllyCluster,          false, 2 },
        { "ally_cluster_count",      G_AllyClusterCount,     false, 2 },
        // The spot within the second argument's yards of the bot whose first argument's yard circle holds the party's lowest
        // member and the most others (`FindAllyLink`): as a `cast_at` target the spell lands on the spot itself, and that count.
        { "ally_link",               G_AllyLink,             false, 2 },
        { "ally_link_count",         G_AllyLinkCount,        false, 2 },
        // The fighting enemy within the second argument's yards and line of sight of the bot whose first-argument-yard circle
        // holds the most fighting enemies (`FindEnemyCluster`: a targeted area spell's aim at a drawn pack), and that count
        // (the centre included); a third argument of 1 counts only the enemies the bot has no threat on yet (a tag's aim).
        { "enemy_cluster",           G_EnemyCluster,         false, 2 },
        { "enemy_cluster_count",     G_EnemyClusterCount,    false, 2 },
        // The fighting enemy with the most health left within the argument's yards, in sight and in front of the bot (`FindHealthiestEnemy`: a
        // spell that pays out after some seconds).
        { "healthiest_enemy",        G_HealthiestEnemy,      false, 1 },
        // The creature a tank strikes at range because its own strikes have not won it: it fights the party between the first and the
        // second argument's yards from the bot (`FindUnstruckEnemy`).
        { "unstruck_enemy",          G_UnstruckEnemy,        false, 2 },
        // The creature within the argument's yards that strikes the whole party for as long as it lives (`FindBurningEnemy`).
        { "burning_enemy",           G_BurningEnemy,         false, 1 },
        // Whether the bot strikes such a creature on instead of healing itself for the argument's percent (`BotAI::StrikesBurnerOn`), and
        // whether area damage reaches the bot's victim (`BotAI::AreaReaches`).
        { "burner_first",            G_BurnerFirst,          false, 1 },
        { "victim_takes_area",       G_VictimTakesArea,      false },
        // The most fighting enemies one of the bot's shapes strikes at its facing now (`BotPackFacing::Struck`): a cone of the
        // first argument's yards and the second argument's degrees (90 when absent), and its recent cone and line abilities
        // (`BotAI::PackShapes`).
        { "enemies_in_front",        G_EnemiesInFront,       false, 1 },
        // element fields ---------------------------------------------------------
        { "mana",                    G_ElemMana,             true  },
        { "is_self",                 G_ElemIsSelf,           true  },
        // The member's specialization fights from range.
        { "is_ranged",               G_ElemIsRanged,         true  },
        { "is_harmful",              G_ElemIsHarmful,        true  },
        { "dispel_type",             G_ElemDispelType,       true  },
        { "dispellable",             G_ElemDispellable,      true, 1 },
        // A `party_members` element carries a harmful aura of dispel type N, dispellable now, that deals periodic damage.
        { "dispellable_dot",         G_ElemDispellableDot,   true, 1 },
        // `physical_aura_lowest_pct`: the lowest health % the enemies' physical periodic damage on a `party_members` element (bleeds) leaves
        // it, the healing it receives counted (`AuraLossOf`); 100 without any.
        { "physical_aura_lowest_pct", G_ElemPhysicalAuraLowestPct, true },
        { "hp",                      G_ElemHp,               true  },
        { "max_hp",                  G_ElemMaxHp,            true  },
        { "hp_pct",                  G_ElemHpPct,            true  },
        { "guid",                    G_ElemGuid,             true  },
        { "alive",                   G_ElemAlive,            true  },
        { "spell_id",                G_ElemSpellId,          true  },
        { "stacks",                  G_ElemStacks,           true  },
        { "remaining_ms",            G_ElemRemainingMs,      true  },
        // The target blocks' facts - `caught` is the bot's, the rest an element's.
        { "caught",                  G_Caught,               false },
        { "reach",                   G_Reach,                false },
        // Grab_and_go's leaving phase holds (`BotTargetMgr::UpdateGrab`); both evaluators answer it.
        { "leaving",                 G_Leaving,              false },
        // The questing pack retreat is under way (`BotQuestMgr::IsRetreating`): the `_shared/leaving_<class>.dsl`
        // kits run on it as on `leaving`.
        { "retreating",              G_Retreating,           false },
        // The approach lane planner holds the bot outside an avoid creature's reach (target blocks only).
        { "approach_hold",           G_ApproachHold,         false },
        { "distance",                G_ElemDistance,         true  },
        // A party member stands still in a pending impact it has to have walked out of by now (`BotHazard::ImpactDueInMs`).
        { "impact_stuck",            G_ElemImpactStuck,      true  },
        // An enemy root holds the bot (`BotHazard::EnemyRootLeftMs`); an enemy root holds the bot, or a `party_members` element, in
        // an area strike it has to be freed from now to leave in time (`BotHazard::HeldInStrike`).
        { "self_rooted",             G_SelfRooted,           false },
        { "held_in_strike",          G_HeldInStrike,         true  },
        { "pack",                    G_ElemPack,             true  },
        { "is_objective",            G_ElemIsObjective,      true  },
        // A `party_members` element's predicted incoming damage within N ms, % of its max
        // health (the `target_incoming_pct` value of that member); `lead_*` symbols as there.
        { "incoming_pct",            G_ElemIncomingPct,      true, 1 },
        // A `party_members` element's projected health (`target_projected_hp_pct` of that member) and its projected health
        // loss within N ms (the loss term of the same projection, every source on the health scale).
        { "projected_hp_pct",        G_ElemProjectedHpPct,   true  },
        { "projected_loss_pct",      G_ElemProjectedLossPct, true, 1 },
        // The survival projection's consumers. `self_deadly`: the bot's own projection is deadly (after
        // the claimed externals); `deadly`: a party member's; `deadly_by_ability`: the driver is a boss
        // ability or a hit that alone takes the member below the floor, never melee attrition; `external_claimed`: a party
        // external or defensive already claims the member's predicted hit; `group_cooldown_claimed`: a group cooldown stands
        // for this window (or a party healer still has the first call); `deadly_count`: the members projected deadly;
        // `group_cooldown_members`: `Bot.Timeline.GroupCooldownMembers`. Each reads false/0 with its key at 0.
        { "self_deadly",             G_SelfDeadly,           false },
        { "target_external_claimed", G_TargetExternalClaimed, false },
        { "group_cooldown_claimed",  G_GroupCooldownClaimed, false },
        // `defensive_held`: the rule's own defensive is kept for the party's next raid damage window, which comes before
        // the defensive's cooldown would end, while the bot is not projected to die before it (`DefensiveHeldForWindow`).
        { "defensive_held",          G_DefensiveHeld,        false },
        // `aura_loss_pct(N)`: what the enemy periodic damage on the bot of dispel type N (0: any) takes, % of its maximum health,
        // until each aura ends or the dispel plan expects it gone; `aura_lowest_pct`: the lowest health % all of it leaves the
        // bot, the healing it receives counted (`AuraLossOf`).
        { "aura_loss_pct",           G_AuraLossPct,          false, 1 },
        { "aura_lowest_pct",         G_AuraLowestPct,        false },
        // `physical_loss_pct(ms)`: the physical damage due on the bot within N ms (swings, attackers walking in, bleeds), % of its maximum
        // health before absorbs; `marked_physical_pct(ms)`: `marked_hit_pct` over the physical hits only.
        { "physical_loss_pct",       G_PhysicalLossPct,      false, 1 },
        // `magic_loss_pct(ms)`: the damage that is not physical due on the bot within N ms (casts, ticks), % of its maximum health before absorbs.
        { "magic_loss_pct",          G_MagicLossPct,         false, 1 },
        { "marked_physical_pct",     G_MarkedPhysicalPct,    false, 1 },
        // `hostile_channel_ms`: how long the longest harmful aura an enemy channels on the bot still runs, 0 with none.
        { "hostile_channel_ms",      G_HostileChannelMs,     false },
        { "deadly_count",            G_DeadlyCount,          false },
        // The sum over the party's members of each one's projected health loss within N ms (% of that member's maximum
        // health; `ProjectedHealthPct`'s loss: casts, swings in reach and of the attackers walking in, the periodic damage
        // on the member, on the health scale); `pack_arrivals(ms)`: the attackers on a member, out of their reach, that
        // arrive within N ms. `lead_*` symbols as in `target_incoming_pct`.
        { "party_incoming_pct",      G_PartyIncomingPct,     false, 1 },
        { "party_taken_pct",         G_PartyTakenPct,        false, 1 },
        { "party_lost_pct",          G_PartyLostPct,         false },
        { "pack_arrivals",           G_PackArrivals,         false, 1 },
        // Milliseconds until a hit of N percent of their maximum health or more on two members other than the tank, -1 with none; (N, M): of an
        // ability one of whose hits takes M percent or more at once, not one that comes to N in small ticks.
        { "party_hit_ms",            G_PartyHitMs,           false, 1 },
        { "group_cooldown_members",  G_GroupCooldownMembers, false },
        { "raid_cooldown_window",    G_RaidCooldownWindow,   false },
        // Milliseconds until the engaged boss's next raid damage window lands, -1 with none pending or in the pull's opening
        // (`BotRotationMgr::RaidDamageMs`).
        { "raid_damage_ms",          G_RaidDamageMs,         false },
        // The bot's trinket that shields every member is planned for a later raid damage window (`BotRotationMgr::TrinketHeld`).
        { "trinket_held",            G_TrinketHeld,          false },
        // Milliseconds until the next boss cast at the bot as its victim lands with N percent of its maximum health or more, before its
        // own absorbs, Stagger and reductions; -1 with none known (`BotRotationMgr::TankHitMs`).
        { "tank_hit_ms",             G_TankHitMs,            false, 1 },
        // The same of the hits that are not physical.
        { "magic_tank_hit_ms",       G_MagicTankHitMs,       false, 1 },
        // `touch_shell_ms(spell)`: milliseconds until the bot steps on a circle whose aura its immunity `spell` keeps off it, or until its
        // boss makes the next ones; -1 with none known (`BotRotationMgr::TouchShellMs`).
        { "touch_shell_ms",          G_TouchShellMs,         false, 1 },
        // `reflectable(ms)`: a spell of the dungeon guide's `reflect` lines ends within N ms and is, or more likely than not will be, aimed
        // at the bot (`BotRotationMgr::Reflectable`).
        { "reflectable",             G_Reflectable,          false, 1 },
        // `marked_hit_pct(ms)`: the hardest hit already aimed at the bot (a mark it carries) that lands within that many
        // milliseconds, in percent of its maximum health, after the reductions that stand and before absorbs. `random_hit_ms`: the
        // milliseconds to the next hit that is or can be aimed at the bot among several picked at random, -1 with none declared.
        { "marked_hit_pct",          G_MarkedHitPct,         false, 1 },
        { "random_hit_ms",           G_RandomHitMs,          false },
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
        // `target_incoming_pct(<lead>)` - the lead time of a heal action type, read from
        // `Bot.Heal.LeadMs.Absorb|External|Heal` when the gate is evaluated.
        { "lead_absorb", -1 }, { "lead_external", -2 }, { "lead_heal", -3 }
    };

    // The aggregate sets (`any(<set>, <expr>)`): the family's loop shapes.
    struct SetInfo { char const* Name; Set Id; };
    constexpr SetInfo SETS[] =
    {
        { "attackers",              Set::Attackers },
        { "fightable_attackers",    Set::FightableAttackers },
        { "alive_nearby_enemies",   Set::AliveNearbyEnemies },
        { "nearby_enemies",         Set::AliveNearbyEnemies },
        { "own_auras",              Set::OwnAuras },
        { "party_members",          Set::PartyMembers },
        // The target blocks' candidate sets.
        { "in_the_way",             Set::InTheWay },
        { "objectives",             Set::Objectives },
        { "party_fights",           Set::PartyFights },
        // The ranged stand-and-pull set.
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
        // The pointer gates are resolvable `at <pointer-gate>` action targets too. They
        // carry no `TargetKind` of their own - `ParseTarget` stores the gate expression on the
        // action and the play path resolves it through `ResolveUnitGate`.
        { "victim_info",             TargetKind::PointerGate },
        { "untaunted_enemy",         TargetKind::PointerGate },
        { "interruptible_caster",    TargetKind::PointerGate },
        { "kick_target",             TargetKind::PointerGate },
        { "assigned_external_target", TargetKind::PointerGate },
        { "assigned_dispel_target",  TargetKind::PointerGate },
        { "enrage_target",           TargetKind::PointerGate },
        { "lowest_hp_on_map",        TargetKind::PointerGate },
        { "dead_member",             TargetKind::PointerGate },
        { "dead_member_priority",    TargetKind::PointerGate },
        { "dispel_candidate",        TargetKind::PointerGate },
        { "dispel_disease_poison_magic", TargetKind::PointerGate },
        { "lowest_mana_caster",      TargetKind::PointerGate },
        { "enemy_without_my_aura",   TargetKind::PointerGate },
        { "boss_missing_my_aura",    TargetKind::PointerGate },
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
        { "tactic_target",           TargetKind::PointerGate },
        { "prepull_target",          TargetKind::PointerGate },
        { "lowest_friend",           TargetKind::PointerGate },
        { "prescience_target",       TargetKind::PointerGate },
        { "top_damage_ally",         TargetKind::PointerGate },
        { "ally_cluster",            TargetKind::PointerGate },
        { "ally_link",               TargetKind::PointerGate },
        { "enemy_cluster",           TargetKind::PointerGate },
        { "healthiest_enemy",        TargetKind::PointerGate },
        { "unstruck_enemy",          TargetKind::PointerGate },
        { "burning_enemy",           TargetKind::PointerGate }
    };

    Unit* Context::UnitFor(TargetKind kind) const
    {
        // The `party_member` selection depends on the rule's own band and spell, so it is asked fresh per
        // rule (it is the same group scan the row-based walker makes per tick).
        if (kind == TargetKind::PartyMember)
            return Source.UnitFor(Bot, Victim, kind, HealBandPct, StepSpell);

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

                // any(<set>, <expr>) / count(<set>, <expr>) / first(<set>, <expr>), and the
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

                // `carries(<category>)` takes a use_item category **name**
                // (drink|food|heal_potion|mana_potion|healthstone|flask), resolved here to its number;
                // an unknown name refuses the rotation like an unknown set.
                if (called && gateInfo->Id == G_Carries)
                {
                    ++_index;   // '('
                    BotConsumables::Category category;
                    if (AtEnd() || Current().Type != Token::Kind::Name
                        || !BotConsumables::ParseCategory(Current().Text, category))
                        throw ParseError{ Trinity::StringFormat("'carries'() needs a category (drink|food|heal_potion|mana_potion|healthstone|flask), got '{}'",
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
                }

                // Every gate body answers `node.Args.empty() ? 0` (or reads `Args[0]` behind
                // that test), so a gate with fewer arguments than the body reads, a bare name included, is a rule
                // that is silently always false - the typo'd-gate failure class again. The
                // table's fourth column is the body's own minimum: the body sets it, never the
                // call sites (a declared arity that is too high would refuse a rotation the
                // engine plays today). `Load` stamps the line onto this and refuses the
                // rotation all-or-nothing, exactly like the unknown gate above.
                if (expr.Args.size() < gateInfo->Arity)
                    throw ParseError{ Trinity::StringFormat("gate '{}' needs {} argument(s), got {}",
                        name, uint32(gateInfo->Arity), uint32(expr.Args.size())) };

                return _out.Alloc(std::move(expr));
            }

            Action ParseAction()
            {
                if (AtEnd() || Current().Type != Token::Kind::Name)
                    throw ParseError{ Trinity::StringFormat("expected an action, got '{}'", AtEnd() ? "<end of rule>" : Current().Text) };

                std::string const verb = Current().Text;
                ++_index;

                Action action;
                // The two id-less, target-less verbs (the mapper's `DoNothing` and
                // `DoCancelHealForSwap`), handled before the spell-id block below.
                if (verb == "noop")         { action.Kind = ActionKind::Noop; return action; }

                // A target block engages, rests or holds (`noop`) and does nothing else; a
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
                    // `rest ready` holds until the bot's `ready_for_combat` condition is true.
                    if (!AtEnd() && Current().Type == Token::Kind::Name && Current().Text == "ready")
                    {
                        action.RestReady = true;
                        ++_index;
                        return action;
                    }
                    // `rest mana <pct>` holds on the bot's mana (the name token before the number).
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
                // `cancel_channel` - id-less and target-less, like `cancel_cast`.
                if (verb == "cancel_channel") { action.Kind = ActionKind::CancelChannel; return action; }

                // `use_trinket` - id-less and target-less: the first ready on-use trinket effect, at the victim when it
                // takes an enemy target.
                if (verb == "use_trinket") { action.Kind = ActionKind::UseTrinket; return action; }

                // `use_item <category> [spell]` - the strongest usable bag item of the category, on the bot; with a
                // number, the item whose on-use spell it is when one is carried.
                if (verb == "use_item")
                {
                    if (AtEnd() || Current().Type != Token::Kind::Name)
                        throw ParseError{ "use_item needs a category (drink, food, heal_potion, mana_potion, healthstone, flask or damage_potion)" };
                    BotConsumables::Category category;
                    if (!BotConsumables::ParseCategory(Current().Text, category))
                        throw ParseError{ Trinity::StringFormat("unknown use_item category '{}' (expected drink, food, heal_potion, mana_potion, healthstone, flask or damage_potion)", Current().Text) };
                    ++_index;
                    action.Kind = ActionKind::UseItem;
                    action.ItemCategory = uint8(category);
                    if (!AtEnd() && Current().Type == Token::Kind::Num)
                    {
                        action.ItemSpell = uint32(Current().Number);
                        ++_index;
                    }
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
                    throw ParseError{ Trinity::StringFormat("unknown action '{}' (expected cast, pet_cast, cast_at, start_attack, use_item, use_trinket, noop, cancel_cast or cancel_channel)", verb) };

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
                else if (!AtEnd() && !(Current().Type == Token::Kind::Name && (Current().Text == "empower" || Current().Text == "pool")))
                    action.Target = ParseTarget(&action.TargetExpr);

                ParseEmpower(action);
                ParsePool(action);
                return action;
            }

            /// The optional last tail `pool` (on `cast` only, after any `empower N`).
            void ParsePool(Action& action)
            {
                if (AtEnd() || Current().Type != Token::Kind::Name || Current().Text != "pool")
                    return;
                if (action.Kind != ActionKind::Cast)
                    throw ParseError{ "'pool' is only valid on cast" };
                ++_index;
                action.Pool = true;
            }

            /// The optional trailing `empower N` (release rank of an empower spell).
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
        for (uint32 index = 0; index < program._rules.size(); ++index)
        {
            Rule const& rule = program._rules[index];
            if (BotRotationDetail::RuleIsInterruptAction(rule))
                program._interruptRules.push_back(index);
            if (rule.Guard)
                Program::NoteGates(program._guardRules, *rule.Guard, index);
            if (rule.Action.TargetExpr)
                Program::NoteGates(program._targetRules, *rule.Action.TargetExpr, index);
        }
        program.NumberSharedGuards();
        out = std::move(program);
        return true;
    }

    void Program::NumberSharedGuards()
    {
        struct Seen { uint32 Number = 0; Expr* First = nullptr; };
        std::map<std::string, Seen> trees;
        uint32 numbers = 0;
        auto const visit = [&](auto const& self, Expr const* node) -> std::string
        {
            std::string key = Trinity::StringFormat("({} {} {} {} {}", uint32(node->Type), node->Number, node->Op, node->Gate, uint32(node->Derived));
            for (Expr const* const arg : node->Args)
                key += arg ? self(self, arg) : std::string("-");
            key += ')';
            if (node->Type == Expr::Kind::Number || node->Type == Expr::Kind::Symbol)
                return key;
            // The pool holds the nodes of this program, which nothing else reads yet.
            Expr* const own = const_cast<Expr*>(node);
            auto const [itr, fresh] = trees.try_emplace(key);
            if (fresh)
                itr->second.First = own;
            else if (itr->second.First != own)
            {
                if (!itr->second.Number)
                    itr->second.First->Shared = itr->second.Number = ++numbers;
                own->Shared = itr->second.Number;
            }
            return key;
        };
        for (Rule const& rule : _rules)
            if (rule.Guard)
                visit(visit, rule.Guard);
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
        Value EvaluateNode(Expr const& node, Context& ctx, Element const* element);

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

        /// `bot_dispel_skip` - harmful auras whose dispel backfires on the dispeller or the
        /// group. Filled once in `BotRotationMgr::Load`, read-only afterwards (no write on the tick path).
        std::unordered_set<uint32> DoNotDispelAuras;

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

        // value-helper selectors ------------------------------------------------
        //
        // Each mirrors one Voidspark picker (mapper spec §1.2). They reuse the same group walk
        // `UnitFor`/`CollectSet` use, so a pointer gate and the row engine cannot pick differently.

        /// Whether \a aura is harmful as its bearer carries it. A friendly dispeller is offered the auras whose application is
        /// not positive (`Unit::GetDispellableAuraList`), not the ones whose spell is flagged harmful: a harmful-flagged spell
        /// applied as a buff (Fury of Elune on its druid) cannot be removed.
        bool AuraHarmfulOnBearer(Aura const* aura)
        {
            if (!aura || !aura->GetOwner())
                return false;
            AuraApplication const* const app = aura->GetApplicationOfTarget(aura->GetOwner()->GetGUID());
            return app && !app->IsPositive();
        }

        /// Whether \a unit carries an aura of \a type that \a dispeller's dispel takes off (`BotDispelPlan::DispelOffers`): a
        /// harmful one on a friend, a beneficial one, such as an enrage, on an enemy. Without a dispeller \a unit is a friend.
        bool HasDispellableOfType(Unit* unit, DispelType type, Player const* dispeller = nullptr)
        {
            if (!unit || DoNotDispelAuraOn(unit, type))
                return false;

            bool const friendly = !dispeller || unit->IsFriendlyTo(dispeller);
            for (auto const& entry : unit->GetAppliedAuras())
            {
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.first, DIFFICULTY_NONE);
                if (info && info->Dispel == type && BotDispelPlan::DispelOffers(entry.second->IsPositive(), info->IsPassive(), friendly))
                    return true;
            }
            return false;
        }

        /// Whether \a unit carries a harmful aura of \a type that a dispel may take off now and whose ticks remove health:
        /// a periodic damage, percent damage or leech effect, or one whose tick casts a spell with a damage effect.
        bool HasPeriodicDamageOfType(Unit* unit, DispelType type)
        {
            if (!HasDispellableOfType(unit, type))
                return false;

            for (auto const& entry : unit->GetAppliedAuras())
            {
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.first, DIFFICULTY_NONE);
                if (!info || entry.second->IsPositive() || info->Dispel != type)
                    continue;
                for (AuraEffect const* const effect : entry.second->GetBase()->GetAuraEffects())
                {
                    if (!effect || !entry.second->HasEffect(effect->GetEffIndex()))
                        continue;
                    switch (effect->GetAuraType())
                    {
                        case SPELL_AURA_PERIODIC_DAMAGE:
                        case SPELL_AURA_PERIODIC_DAMAGE_PERCENT:
                        case SPELL_AURA_PERIODIC_LEECH:
                            return true;
                        case SPELL_AURA_PERIODIC_TRIGGER_SPELL:
                            if (SpellInfo const* const tick = sSpellMgr->GetSpellInfo(effect->GetSpellEffectInfo().TriggerSpell, DIFFICULTY_NONE))
                                if (tick->HasEffect(SPELL_EFFECT_SCHOOL_DAMAGE) || tick->HasEffect(SPELL_EFFECT_HEALTH_LEECH))
                                    return true;
                            break;
                        case SPELL_AURA_PERIODIC_DUMMY:
                            if (PeriodicTickHit(effect))
                                return true;
                            break;
                        default:
                            break;
                    }
                }
            }
            return false;
        }

        /// Whether \a spellId, cast by \a bot, takes an aura of \a type off: one of its dispel effects covers the type with a
        /// value above zero after the bot's spell mods, the count `Spell::EffectDispel` removes (Cleanse 4987 covers Poison
        /// and Disease only with Improved Cleanse, Nature's Cure 88423 Curse and Poison only with Improved Nature's Cure).
        /// A spell with no dispel effect, or none named, does not narrow the walk.
        bool SpellRemovesType(Player* bot, uint32 spellId, DispelType type)
        {
            SpellInfo const* const info = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
            if (!info || !info->HasEffect(SPELL_EFFECT_DISPEL))
                return true;
            for (SpellEffectInfo const& effect : info->GetEffects())
                if (effect.IsEffect(SPELL_EFFECT_DISPEL) && (SpellInfo::GetDispelMask(DispelType(effect.MiscValue)) & (1u << type))
                    && BotRotationDsl::DispelEffectValue(bot, info, effect, nullptr) > 0.0)
                    return true;
            return false;
        }

        /// The first party member in \a order's dispel walk that carries a debuff of that type
        /// (`DispelTarget`/`DispelTargetWithPriority`): the ordered `dispel_candidate` scan. With \a spellId (the row's
        /// dispel) the walk skips a type that spell does not remove for the bot.
        Unit* FindDispelTarget(Player* bot, std::initializer_list<DispelType> order, uint32 spellId = 0)
        {
            Group* const group = bot->GetGroup();
            if (!group)
                return nullptr;

            for (DispelType const type : order)
            {
                if (!SpellRemovesType(bot, spellId, type))
                    continue;
                for (GroupReference const& reference : group->GetMembers())
                {
                    Player* const member = reference.GetSource();
                    if (!member || !member->IsAlive() || member->GetMap() != bot->GetMap())
                        continue;
                    if (!bot->IsWithinDistInMap(member, BOT_HEAL_RANGE) || InterferenceRefuses(bot, member))
                        continue;
                    // An application the controller's dispel order board holds is its order's, not this walk's.
                    if (sBotRotationMgr->DispelClaimed(bot, member))
                        continue;
                    if (HasDispellableOfType(member, type))
                        return member;
                }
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
                    if (!bot->IsWithinDistInMap(member, BOT_DSL_ALLY_RANGE) || !bot->IsWithinLOSInMap(member)
                        || InterferenceRefuses(bot, member))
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
                if (sBotLfgMgr->IsPartyTank(member) || sBotRotationMgr->IsPartyHealer(member) || InterferenceRefuses(bot, member))
                    continue;
                return member;
            }
            return nullptr;
        }

        /// `top_damage_ally(aura)`: the group member other than the bot, neither tank nor healer, alive, on the bot's map
        /// and within 40 yd, with the most recent damage (`BotRotationMgr::RecentDamage`, pets included) and no \a aura
        /// from any caster; null when no member has dealt damage.
        Unit* FindTopDamageAlly(Player* bot, uint32 aura)
        {
            Group* const group = bot->GetGroup();
            if (!group)
                return nullptr;
            Player* best = nullptr;
            double bestDamage = 0.0;
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (!member || member == bot || !member->IsAlive() || member->GetMap() != bot->GetMap() || !member->IsInWorld())
                    continue;
                if (sBotLfgMgr->IsPartyTank(member) || sBotRotationMgr->IsPartyHealer(member))
                    continue;
                if (aura && member->HasAura(aura))
                    continue;
                if (!bot->IsWithinDistInMap(member, 40.0f) || InterferenceRefuses(bot, member))
                    continue;
                double const damage = sBotRotationMgr->RecentDamage(member->GetGUID());
                if (damage > bestDamage)
                {
                    best = member;
                    bestDamage = damage;
                }
            }
            return best;
        }

        /// The alive players of the bot's group on its map within \a radius yd of \a center; \a injured counts those below full
        /// health.
        int64 AlliesAround(Player* bot, Position const& center, float radius, int64* injured = nullptr)
        {
            Group* const group = bot->GetGroup();
            int64 n = 0;
            if (injured)
                *injured = 0;
            if (!group)
                return bot->GetExactDist(center) <= radius ? 1 : 0;
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (!member || !member->IsAlive() || member->GetMap() != bot->GetMap() || !member->IsInWorld())
                    continue;
                if (member->GetExactDist(center) > radius)
                    continue;
                ++n;
                if (injured && !member->IsFullHealth())
                    ++*injured;
            }
            return n;
        }

        /// `ally_cluster(radius, range)`: the group member within \a range yd and line of sight of the bot whose \a radius
        /// circle holds the most alive group members (ties: more of them injured), the centre for a ground area heal;
        /// \a count is that circle's member count (0 with no member).
        Unit* FindAllyCluster(Player* bot, float radius, float range, int64& count)
        {
            count = 0;
            Group* const group = bot->GetGroup();
            if (!group)
                return nullptr;
            Player* best = nullptr;
            int64 bestInjured = -1;
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (!member || !member->IsAlive() || member->GetMap() != bot->GetMap() || !member->IsInWorld())
                    continue;
                if (!bot->IsWithinDistInMap(member, range) || !bot->IsWithinLOSInMap(member) || InterferenceRefuses(bot, member))
                    continue;
                int64 injured = 0;
                int64 const n = AlliesAround(bot, member->GetPosition(), radius, &injured);
                if (n > count || (n == count && injured > bestInjured))
                {
                    best = member;
                    count = n;
                    bestInjured = injured;
                }
            }
            return best;
        }

        /// `ally_link(radius, range)`: the \a spot whose circle holds the party's member with the least health and the most others
        /// (`BotGatherKit::BestLink`); returns how many it holds (0: none).
        int64 FindAllyLink(Player* bot, float radius, float range, Position& spot)
        {
            Group* const group = bot->GetGroup();
            if (!group)
                return 0;
            std::vector<BotGatherKit::Point> points;
            std::size_t lowest = 0;
            float lowestPct = std::numeric_limits<float>::max();
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (!member || !member->IsAlive() || !member->IsInMap(bot) || !bot->IsWithinDistInMap(member, range + radius))
                    continue;
                points.push_back({ member->GetPositionX(), member->GetPositionY(), bot->GetExactDist2d(member), true });
                if (member->GetHealthPct() < lowestPct)
                {
                    lowestPct = member->GetHealthPct();
                    lowest = points.size() - 1;
                }
            }
            BotGatherKit::LinkSpot best = BotGatherKit::BestLink(points, lowest, { bot->GetPositionX(), bot->GetPositionY() }, radius, range);
            if (!best.Count)
                return 0;
            // A caster that needs the health itself and stands outside: the circle comes as near to it as it still holds all it holds, a step short of its edge.
            constexpr float CASTER_LOW_PCT = 50.0f;
            constexpr float STEP_YD = 0.5f;
            if (bot->GetHealthPct() <= CASTER_LOW_PCT)
            {
                float const reach = radius - 1.0f;
                auto const held = [&](float x, float y)
                {
                    return std::size_t(std::count_if(points.begin(), points.end(), [&](BotGatherKit::Point const& point) { return std::hypot(point.X - x, point.Y - y) <= reach; }));
                };
                for (float yd = bot->GetExactDist2d(best.X, best.Y); yd > reach; yd -= STEP_YD)
                {
                    float const x = best.X + (bot->GetPositionX() - best.X) * STEP_YD / yd;
                    float const y = best.Y + (bot->GetPositionY() - best.Y) * STEP_YD / yd;
                    std::size_t const count = held(x, y);
                    if (count < best.Count || std::hypot(points[lowest].X - x, points[lowest].Y - y) > reach)
                        break;
                    best = { x, y, count };
                }
            }
            float z = bot->GetMap()->GetHeight(bot->GetPhaseShift(), best.X, best.Y, bot->GetPositionZ() + 5.0f, true, 30.0f);
            if (!std::isfinite(z) || z <= INVALID_HEIGHT)
                z = bot->GetPositionZ();
            if (!bot->IsWithinLOS(best.X, best.Y, z + 2.0f))
            {
                // No sight of the middle: the bot's own place.
                spot = bot->GetPosition();
                return AlliesAround(bot, spot, radius);
            }
            spot.Relocate(best.X, best.Y, z);
            return int64(best.Count);
        }

        /// The enemies within \a range of \a bot that fight (alive, in combat, attackable by the bot; no idle critter).
        std::vector<Unit*> FightingEnemiesWithin(Player* bot, float range)
        {
            std::vector<Unit*> units;
            // Who fights is asked first; `MayAttack` refuses a friend of the bot itself.
            auto check = [bot, range](Unit* unit) { return unit->IsAlive() && unit->IsInCombat() && bot->IsWithinDist(unit, range) && BotTurnMemo::MayAttack(bot, unit); };
            Trinity::UnitListSearcher searcher(bot, units, check);
            Cell::VisitAllObjects(bot, searcher, range);
            return units;
        }

        /// `enemy_cluster(radius, range[, untagged])`: the fighting enemy within \a range yd and line of sight of the bot whose
        /// \a radius circle holds the most fighting enemies (ties: the nearer), the bot's victim before one whose circle holds
        /// little more (`BotGatherKit::AimCluster`): the aim of a targeted area spell at a drawn pack; with \a untagged only the enemies the bot has not hit yet
        /// (`BotThreatPictures::TankStruck`: a taunt and the bot's heals leave threat without a hit) are counted, the aim of a tag. \a count is that circle's count, the centre included when it counts (0 with none).
        Unit* FindEnemyCluster(Player* bot, float radius, float range, bool untagged, int64& count)
        {
            count = 0;
            std::vector<Unit*> const units = FightingEnemiesWithin(bot, range + radius);
            std::vector<BotGatherKit::Point> points;
            std::vector<Unit*> candidates;
            points.reserve(units.size());
            for (Unit* unit : units)
            {
                float const dist = bot->GetExactDist2d(unit);
                // A centre out of range or sight is no candidate: it is put past the range so it only counts round others.
                bool const aimable = dist <= range && bot->IsWithinLOSInMap(unit);
                points.push_back({ unit->GetPositionX(), unit->GetPositionY(), aimable ? dist : range + radius + 1.0f,
                    !untagged || !BotThreatPictures::TankStruck(bot, unit) });
                candidates.push_back(unit);
            }
            std::size_t n = 0;
            std::size_t const aim = untagged ? candidates.size()
                : std::size_t(std::find(candidates.begin(), candidates.end(), bot->GetVictim()) - candidates.begin());
            // A damage dealer that strikes the creature its order sends it to does not turn its area spells back to the pack.
            BotAI const* const ai = untagged ? nullptr : dynamic_cast<BotAI const*>(bot->GetAI());
            Unit const* const ordered = ai ? ai->OrderedKillFirst() : nullptr;
            std::size_t const best = BotGatherKit::AimCluster(points, radius, range, aim, n, ordered && ordered == bot->GetVictim());
            if (best >= candidates.size())
                return nullptr;
            count = int64(n);
            return candidates[best];
        }

        /// `healthiest_enemy(range)`: the fighting enemy with the most health left within \a range yd, in sight and in front of the bot (ties: its
        /// victim). Creatures under a control that damage breaks are left out.
        Unit* FindHealthiestEnemy(Player* bot, float range)
        {
            Unit* best = nullptr;
            for (Unit* unit : FightingEnemiesWithin(bot, range))
            {
                if (bot->GetExactDist2d(unit) > range || !bot->HasInArc(float(M_PI), unit) || unit->HasBreakableByDamageCrowdControlAura()
                    || !bot->IsWithinLOSInMap(unit))
                    continue;
                if (!best || unit->GetHealth() > best->GetHealth() || (unit->GetHealth() == best->GetHealth() && unit == bot->GetVictim()))
                    best = unit;
            }
            return best;
        }

        /// `burning_enemy(range)`: the creature that strikes the whole party for as long as it lives, within \a range yd and sight of the bot: the
        /// bot's victim when it is one, else the one with the least health left.
        Unit* FindBurningEnemy(Player* bot, float range)
        {
            Creature* best = nullptr;
            for (Creature* const burner : BotAI::BurnersOf(bot, range))
            {
                if (!BotTurnMemo::MayAttack(bot, burner) || !bot->IsWithinLOSInMap(burner))
                    continue;
                if (burner == bot->GetVictim())
                    return burner;
                if (!best || burner->GetHealth() < best->GetHealth())
                    best = burner;
            }
            return best;
        }

        /// `unstruck_enemy(beyond, range[, which])`: of the creatures that fight a member of the party, \a beyond yd (reach to reach) or more from the
        /// bot and within \a range yd (as a spell's range counts, both reaches on top) and sight of it, the one it strikes first (`BotPickUpRules::StrikesFirst`) among those it has no threat
        /// on worth a strike (`BotStandOpener::HoldsByStrike`) or on which members keep damage back (`BotThreatPictures::ClaimOf`). Creatures under a control that damage breaks and
        /// those the party kills first wherever they stand are left out. \a which 1: only those no strike of the bot has landed on and those that go for
        /// a member; 2: of these the ones a taunt or a pull turns (they walk, and are under no taunt of the bot).
        Unit* FindUnstruckEnemy(Player* bot, float beyond, float range, int64 which)
        {
            Unit* best = nullptr;
            BotPickUpRules::Unstruck bestFacts;
            BotThreatPicture::Claim bestClaim;
            for (Unit* unit : FightingEnemiesWithin(bot, range))
            {
                Creature* const creature = unit->ToCreature();
                if (!creature || !creature->GetVictim() || !bot->IsInRaidWith(creature->GetVictim()) || !creature->CanHaveThreatList() || creature->HasBreakableByDamageCrowdControlAura()
                    || bot->GetDistance(creature) < beyond || bot->GetDistance(creature) > range
                    || BotInstanceController::IsKillFirst(creature->GetMapId(), creature->GetEntry()))
                    continue;
                if (which == 2 && (creature->IsSessile() || creature->HasAuraTypeWithCaster(SPELL_AURA_MOD_TAUNT, bot->GetGUID())))
                    continue;
                BotThreatPicture::Claim const claim = BotThreatPictures::ClaimOf(bot, creature);
                // One it never struck, or one that threat, not a fixate, sent to a member.
                bool const fresh = !BotThreatPictures::TankStruck(bot, creature);
                bool const onMember = !creature->GetThreatManager().GetFixateTarget() && BotAI::LooseVictim(bot, creature);
                if (which ? !fresh && !onMember : claim.Wanted <= 0.0f && BotStandOpener::HoldsByStrike(creature->GetThreatManager().GetThreat(bot, true), creature->GetMaxHealth(),
                    creature->IsDungeonBoss() || creature->isWorldBoss()))
                    continue;
                // One that shoots from where it stands never comes into the area strikes; of the others the one more damage waits for goes first.
                BotPickUpRules::Unstruck const facts{ .OnMember = onMember, .Fresh = fresh, .Shoots = !creature->CanMelee(), .TankYd = claim.TankYd };
                bool const alike = facts.OnMember == bestFacts.OnMember && facts.Fresh == bestFacts.Fresh && facts.Shoots == bestFacts.Shoots;
                bool const first = claim.Priority != bestClaim.Priority || alike
                    ? BotThreatPicture::StrikesFirst(claim, bestClaim) : BotPickUpRules::StrikesFirst(facts, bestFacts);
                if ((best && !first) || !bot->IsWithinLOSInMap(creature))
                    continue;
                best = creature;
                bestFacts = facts;
                bestClaim = claim;
            }
            return best;
        }

        /// `enemies_in_front(range, cone)`: the most fighting enemies one of the bot's shapes strikes at its facing now
        /// (`BotPackFacing::Struck`): a cone of \a coneDeg degrees and \a range yd, and the cone and line abilities it cast
        /// lately (`BotAI::PackShapes`, the shapes `FaceConePack` and the held pack facing score).
        int64 EnemiesInFront(Player* bot, float range, float coneDeg)
        {
            std::vector<BotPackFacing::Shape> shapes;
            if (BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI()))
                shapes = ai->PackShapes();
            shapes.push_back({ float(M_PI) / 180.0f * coneDeg * 0.5f, 0.0f, range, 1.0f });
            float reachYd = 0.0f;
            for (BotPackFacing::Shape const& shape : shapes)
                reachYd = std::max(reachYd, shape.Radius);
            std::vector<BotPackFacing::Enemy> enemies;
            for (Unit* unit : FightingEnemiesWithin(bot, reachYd + 5.0f))
                enemies.push_back({ bot->GetAbsoluteAngle(unit), bot->GetExactDist2d(unit), unit->GetCombatReach(),
                    unit->GetVictim() == bot && unit->IsWithinMeleeRange(bot) });
            unsigned best = 0;
            for (BotPackFacing::Shape const& shape : shapes)
                best = std::max(best, BotPackFacing::Struck(bot->GetOrientation(), enemies, shape));
            return int64(best);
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

        /// The survival projection's gates for \a unit (a party member), 0 when its key is off.
        int64 TimelineGate(GateId gate, Unit* unit)
        {
            if (!sBotTimeline->ExternalReserve())
                return 0;
            BotTimeline::View const view = sBotRotationMgr->TimelineViewOf(unit);
            if ((view.Deadly || view.DeadlyIfNoKick) && sBotConfig->Rotation.Debug
                && sBotTimeline->Throttle(Trinity::StringFormat("tg:{}:{}", unit->GetGUID().GetCounter(), int(gate)), GameTime::GetGameTimeMS(), 500))
                BotEvent("Debug", "timeline", "gate").By("framework").Str("unit", unit->GetName()).Int("gate", int(gate)).Bool("deadly", view.Deadly)
                    .Bool("deadly_if_no_kick", view.DeadlyIfNoKick).UInt("kicked_entries", view.KickedEntries).Bool("deadly_claimed", view.DeadlyClaimed).Bool("by_ability", view.ByAbility).Bool("claimed", view.Claimed)
                    .Int("driver", view.Driver).Real("driver_alone_pct", view.DriverAlonePct).Real("lowest_pct", view.LowestPct).Emit();
            if (!view.Present)
                return 0;
            switch (gate)
            {
                case G_ElemDeadly:              return view.DeadlyStaying ? 1 : 0;
                case G_ElemDeadlyByAbility:     return view.DeadlyStaying && view.StayingByAbility ? 1 : 0;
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
                // The `party_members` / `own_auras` element fields.
                case G_ElemMana:         return Value::Num(unit ? int64(unit->GetPower(POWER_MANA)) : 0);
                case G_ElemIsSelf:       return Value::Num(unit && unit == static_cast<Unit*>(ctx.Bot) ? 1 : 0);
                case G_ElemIsRanged:
                {
                    Player const* const member = unit ? unit->ToPlayer() : nullptr;
                    ChrSpecializationEntry const* const spec = member ? member->GetPrimarySpecializationEntry() : nullptr;
                    return Value::Num(spec && spec->GetFlags().HasFlag(ChrSpecializationFlag::Ranged) ? 1 : 0);
                }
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
                case G_ElemDeadly:
                case G_ElemDeadlyByAbility:
                    return Value::Num(unit ? TimelineGate(gate, unit) : 0);
                case G_ElemExternalClaimed:
                    if (unit && ctx.Bot)
                        if (std::optional<bool> const blocked = sBotRotationMgr->ExternalOrderGate(ctx.Bot, unit, ctx.StepSpell))
                            return Value::Num(*blocked ? 1 : 0);
                    return Value::Num(unit ? TimelineGate(gate, unit) : 0);
                case G_ElemDistance:
                    // A party member is not a target-block candidate: its distance is read off the bot.
                    if (unit && ctx.Bot && unit->GetTypeId() == TYPEID_PLAYER)
                        return Value::Num(int64(ctx.Bot->GetDistance(unit)));
                    return Value::Num(unit ? ctx.Source.ElementFactOf(ctx.Bot, unit, ElementFact::Distance) : 0);
                case G_ElemImpactStuck:
                {
                    Player* const member = unit ? unit->ToPlayer() : nullptr;
                    return Value::Num(member && member->IsAlive() && !member->isMoving() && BotHazard::ImpactDueInMs(member) == 0 ? 1 : 0);
                }
                case G_HeldInStrike:
                {
                    Player* const member = unit ? unit->ToPlayer() : nullptr;
                    return Value::Num(member && member->IsAlive() && BotHazard::HeldInStrike(member) ? 1 : 0);
                }
                case G_ElemPack:         return Value::Num(unit ? ctx.Source.ElementFactOf(ctx.Bot, unit, ElementFact::Pack) : 0);
                case G_ElemIsObjective:  return Value::Num(unit ? ctx.Source.ElementFactOf(ctx.Bot, unit, ElementFact::IsObjective) : 0);
                default:                 return Value::Num(0);
            }
        }

        /// `target_incoming_pct(ms)` / the element field `incoming_pct(ms)` - the predicted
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

        /// A look-ahead argument: N ms, or a `lead_*` symbol's `Bot.Heal.LeadMs.*` key; 0 when absent or not positive.
        uint32 LookAheadArg(Expr const& node, Context& ctx, Element const* element)
        {
            if (node.Args.empty())
                return 0;
            int64 ms = EvalNumber(*node.Args[0], ctx, element);
            if (ms == -1)
                ms = sBotHealPredict->GetLeadMs(BotHealPredict::Lead::Absorb);
            else if (ms == -2)
                ms = sBotHealPredict->GetLeadMs(BotHealPredict::Lead::External);
            else if (ms == -3)
                ms = sBotHealPredict->GetLeadMs(BotHealPredict::Lead::Heal);
            return ms > 0 ? uint32(std::min<int64>(ms, 60000)) : 0;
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
                // A bot attacking a live enemy is fighting even before the core
                // flags it in combat - `Unit::Attack` from range sets the victim but no combat until a
                // swing or a hit lands, so without this a ranged opener gated on `in_combat` never fires.
                case G_InCombat:            return Value::Num(bot->IsInCombat()
                    || (victim && victim->IsAlive() && BotTurnMemo::MayAttack(bot, victim)) ? 1 : 0);
                case G_IsAlive:             return Value::Num(bot->IsAlive() ? 1 : 0);
                case G_Caught:              return Value::Num(ctx.Source.BotFactOf(bot, BotFact::Caught));
                case G_Reach:               return Value::Num(ctx.Source.BotFactOf(bot, BotFact::Reach));
                case G_Leaving:             return Value::Num(ctx.Source.BotFactOf(bot, BotFact::Leaving));
                case G_ApproachHold:        return Value::Num(ctx.Source.BotFactOf(bot, BotFact::ApproachHold));
                case G_SelfHpPct:           return Value::Num(int64(bot->GetHealthPct()));
                // 100 for a bot without a mana pool, so a `self_mana_pct < N` rule never fires for it.
                case G_SelfManaPct:         return Value::Num(bot->GetMaxPower(POWER_MANA) > 0 ? int64(bot->GetPowerPct(POWER_MANA)) : 100);
                case G_ManaBudgetPct:       return Value::Num(ManaBudgetPct(bot, victim));
                // The aura of the bot's last `use_item food` / `use_item drink` is on it.
                case G_Eating:              return Value::Num(sBotQuestMgr->IsEating(bot) ? 1 : 0);
                case G_Retreating:          return Value::Num(sBotQuestMgr->IsRetreating(bot) ? 1 : 0);
                case G_Drinking:            return Value::Num(sBotQuestMgr->IsDrinking(bot) ? 1 : 0);
                case G_IsMoving:            return Value::Num(bot->isMoving() ? 1 : 0);
                case G_HazardEscaping:
                {
                    BotAI* const hazardAi = dynamic_cast<BotAI*>(bot->GetAI());
                    return Value::Num(hazardAi && hazardAi->IsHazardEscaping() ? 1 : 0);
                }
                case G_WalkRemaining:
                {
                    // A knockback's flight is no walk: a speed spell in it takes the global cooldown and shortens nothing.
                    if (!bot->isMoving() || bot->movespline->Finalized() || BotAI::IsThrown(bot))
                        return Value::Num(0);
                    G3D::Vector3 const& end = bot->movespline->FinalDestination();
                    return Value::Num(int64(bot->GetExactDist2d(end.x, end.y)));
                }
                case G_Soaking:
                {
                    BotAI* const soakAi = dynamic_cast<BotAI*>(bot->GetAI());
                    return Value::Num(soakAi && soakAi->IsSoaking() ? 1 : 0);
                }
                case G_SelfRooted:          return Value::Num(BotHazard::EnemyRootLeftMs(bot) ? 1 : 0);
                case G_HeldInStrike:        return Value::Num(BotHazard::HeldInStrike(bot) ? 1 : 0);
                case G_InPendingImpact:     return Value::Num(BotHazard::ImpactDueInMs(bot) >= 0 ? 1 : 0);
                case G_DamageTakenPct:
                {
                    uint64 const maxHealth = bot->GetMaxHealth();
                    return Value::Num(maxHealth ? int64(sBotHealPredict->Read(bot->GetGUID()).Damage * 100 / maxHealth) : 0);
                }
                case G_HasPet:              return Value::Num(bot->GetPet() && bot->GetPet()->IsAlive() ? 1 : 0);
                case G_SelfDispellable:
                {
                    if (node.Args.empty())
                        return Value::Num(0);
                    DispelType const type = DispelType(uint32(EvalNumber(*node.Args[0], ctx, element)));
                    return Value::Num(SpellRemovesType(bot, ctx.StepSpell, type) && HasDispellableOfType(bot, type) ? 1 : 0);
                }
                case G_MapId:               return Value::Num(int64(bot->GetMapId()));
                case G_AoePreference:       return Value::Num(sBotConfig->Rotation.AoePreference ? 1 : 0);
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
                    // Ready() asks about what the button casts now (the engine override)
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
                    // have out of the way, and only for the one spell
                    // it named: with the clause set the cooldown is no obstacle, so the
                    // walk sees what *else* the rule's guard says; empty clause = the
                    // loop's rule, where a running cooldown is "not next".
                    if (BotAI::GlobalCooldownBars(bot, info)
                        && !(ctx.Clock.IgnoreGcd && ctx.Clock.SpellId == spellId))
                        return Value::Num(0);

                    return Value::Num(1);
                }
                // `affordable(id)` - the bot can pay every cost of what the button casts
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
                // `has_aura(id)` is element-aware: inside a quantifier it asks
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
                // `has_my_aura(id)`: the element's (or the bot's) copy of the aura that the bot itself cast - a member
                // carrying only another healer's Rejuvenation does not count. `has_my_aura(id, ms)`: that copy has more
                // than ms milliseconds left (a permanent aura always has), so `not has_my_aura(id, ms)` is "missing or
                // inside its refresh window".
                case G_HasMyAura:
                {
                    if (node.Args.empty())
                        return Value::Num(0);
                    Unit* const holder = (element && element->Unit) ? element->Unit : bot;
                    Aura const* const aura = holder->GetAura(uint32(EvalNumber(*node.Args[0], ctx, element)), bot->GetGUID());
                    if (!aura)
                        return Value::Num(0);
                    if (node.Args.size() >= 2 && aura->GetDuration() >= 0
                        && int64(aura->GetDuration()) <= EvalNumber(*node.Args[1], ctx, element))
                        return Value::Num(0);
                    return Value::Num(1);
                }
                case G_FindAura:            return Value::Num(node.Args.empty() ? 0 : (AnyAuraWith(bot, uint32(EvalNumber(*node.Args[0], ctx, element))) ? 1 : 0));
                case G_AuraStacks:
                {
                    if (node.Args.empty())
                        return Value::Num(0);

                    Aura* const aura = FindAura(bot, uint32(EvalNumber(*node.Args[0], ctx, element)));
                    return Value::Num(aura ? int64(aura->GetStackAmount()) : 0);
                }
                // `aura_charges(id)` - the charges left on the bot's own aura (Opportunity 195627 counts its Pistol Shots
                // in charges, at one stack); 0 when the aura is absent or uses none.
                case G_AuraCharges:
                {
                    if (node.Args.empty())
                        return Value::Num(0);

                    Aura* const aura = FindAura(bot, uint32(EvalNumber(*node.Args[0], ctx, element)));
                    return Value::Num(aura ? int64(aura->GetCharges()) : 0);
                }
                // `effect_value(spell, effect_index)` - the effect's amount as the bot would cast it now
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
                case G_FightableAttackers:
                {
                    uint32 count = 0;
                    for (Unit* attacker : bot->getAttackers())
                    {
                        if (!attacker)
                            continue;
                        if (gate != G_Attackers && !attacker->IsAlive())
                            continue;
                        if (gate == G_FightableAttackers && !BotTurnMemo::MayAttack(bot, attacker))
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
                case G_EnemyWithoutMyAura:
                {
                    if (node.Args.empty())
                        return Value::Num(0);

                    uint32 const aura = uint32(EvalNumber(*node.Args[0], ctx, element));
                    // Read the search radius the rule carries. A fixed
                    // `AOE_COUNT_RANGE` set through `Set::AliveNearbyEnemies` would keep an
                    // off-target DoT rule from picking a hostile past 10 yards; the family's own
                    // `enemy_without_my_aura(id, range)` searches at its radius; `(id, range, pct)` leaves out the enemies below
                    // `pct` percent of their health.
                    float const range = node.Args.size() > 1
                        ? float(EvalNumber(*node.Args[1], ctx, element)) : AOE_COUNT_RANGE;
                    float const minHealthPct = node.Args.size() > 2 ? float(EvalNumber(*node.Args[2], ctx, element)) : 0.0f;
                    return Value::Unit_(FindEnemyWithoutAura(bot, aura, range, minHealthPct));
                }
                // `boss_missing_my_aura(id, ms)`: the boss-sized enemy the bot fights (40 yd, at least 20 times the bot's
                // maximum health, below full health) whose copy of the bot's aura `id` is missing or has at most `ms` left;
                // the one with the least left. A damage over time kept on the boss while the bot's own target is an add.
                case G_BossMissingMyAura:
                {
                    if (node.Args.size() < 2)
                        return Value::Num(0);
                    uint32 const aura = uint32(EvalNumber(*node.Args[0], ctx, element));
                    int32 const refreshMs = int32(EvalNumber(*node.Args[1], ctx, element));
                    return Value::Unit_(FindBossMissingMyAura(bot, aura, refreshMs));
                }
                case G_Victim:
                case G_VictimInfo:          return Value::Unit_(ctx.UnitFor(TargetKind::Victim));
                case G_VictimHp:            return Value::Num(victim ? int64(victim->GetHealth()) : 0);
                case G_VictimMaxHp:         return Value::Num(victim ? int64(victim->GetMaxHealth()) : 0);
                case G_VictimWalkingAdd:    return Value::Num(BotEncounter::IsWalkingSpreadAdd(victim) ? 1 : 0);
                case G_VictimDistance:      return Value::Num(victim ? int64(bot->GetDistance(victim)) : 0);
                case G_SummonsFit:
                    return Value::Num(victim && BotWayOrders::SummonsFit(bot, victim, float(EvalNumber(*node.Args[0], ctx, element))) ? 1 : 0);
                case G_OwnSummonDistance:
                {
                    if (node.Args.empty() || !victim)
                        return Value::Num(-1);

                    std::list<Creature*> summons;
                    bot->GetCreatureListWithEntryInGrid(summons, uint32(EvalNumber(*node.Args[0], ctx, element)), 100.0f);
                    float best = -1.0f;
                    for (Creature* const summon : summons)
                    {
                        if (!summon->IsAlive() || summon->GetOwnerGUID() != bot->GetGUID())
                            continue;
                        float const d = summon->GetDistance(victim);
                        if (best < 0.0f || d < best)
                            best = d;
                    }
                    return Value::Num(int64(best));
                }
                case G_OwnSummonEnemies:
                {
                    if (node.Args.size() < 2)
                        return Value::Num(-1);

                    std::list<Creature*> summons;
                    bot->GetCreatureListWithEntryInGrid(summons, uint32(EvalNumber(*node.Args[0], ctx, element)), 100.0f);
                    float const range = float(EvalNumber(*node.Args[1], ctx, element));
                    int64 count = -1;
                    for (Creature* const summon : summons)
                    {
                        if (!summon->IsAlive() || summon->GetOwnerGUID() != bot->GetGUID())
                            continue;
                        std::vector<Unit*> units;
                        BotRotationDetail::EnemyCountCheck check{ summon, bot, range };
                        Trinity::UnitListSearcher searcher(summon, units, check);
                        Cell::VisitGridObjects(summon, searcher, range + 20.0f);
                        int64 n = 0;
                        for (Unit* const unit : units)
                            if (unit->IsInCombat())
                                ++n;
                        count = std::max(count, n);
                    }
                    return Value::Num(count);
                }
                case G_OwnSummonAllies:
                {
                    if (node.Args.size() < 2)
                        return Value::Num(-1);

                    std::list<Creature*> summons;
                    bot->GetCreatureListWithEntryInGrid(summons, uint32(EvalNumber(*node.Args[0], ctx, element)), 100.0f);
                    float const range = float(EvalNumber(*node.Args[1], ctx, element));
                    int64 count = -1;
                    for (Creature* const summon : summons)
                        if (summon->IsAlive() && summon->GetOwnerGUID() == bot->GetGUID())
                            count = std::max(count, AlliesAround(bot, summon->GetPosition(), range));
                    return Value::Num(count);
                }
                case G_OwnSummonCount:
                {
                    if (node.Args.empty())
                        return Value::Num(0);

                    std::list<Creature*> summons;
                    bot->GetCreatureListWithEntryInGrid(summons, uint32(EvalNumber(*node.Args[0], ctx, element)), 100.0f);
                    int64 count = 0;
                    for (Creature const* summon : summons)
                        if (summon->IsAlive() && summon->GetOwnerGUID() == bot->GetGUID())
                            ++count;
                    return Value::Num(count);
                }
                case G_VictimSlowed:        return Value::Num(victim && victim->HasAuraType(SPELL_AURA_MOD_DECREASE_SPEED) ? 1 : 0);
                case G_VictimStunDr:        return Value::Num(victim ? int64(victim->GetDiminishing(DIMINISHING_STUN)) : 0);
                case G_TargetDispellable:   return Value::Num(node.Args.empty() ? 0 : (victim && HasDispellableOfType(victim, DispelType(uint32(EvalNumber(*node.Args[0], ctx, element))), bot) ? 1 : 0));
                case G_InterruptibleCaster: return Value::Unit_(ctx.UnitFor(TargetKind::Interruptible));
                case G_KickTarget:
                {
                    // Voidspark's `kick_target(pvp, range)`: with the pvp flag, the nearest enemy
                    // player who can fill the healer role and is casting something interruptible;
                    // outside pvp - and when that scan finds no one -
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
                    // (the family's own default is 30 yards).
                    float const range = node.Args.empty()
                        ? BOT_DSL_ENEMY_RANGE : float(EvalNumber(*node.Args[0], ctx, element));
                    return Value::Unit_(ctx.Source.PeelTargetFiltered(bot, range));
                }
                case G_TargetLoose:
                {
                    // The bot's victim is alive, has a threat list, its current victim is a
                    // party member other than the bot (and not another party tank), and it carries no
                    // taunt aura of the bot's - the own-target taunt's gate.
                    if (!victim || !victim->IsAlive() || !ThreatManager::CanHaveThreatList(victim))
                        return Value::Num(0);
                    if (victim->HasAuraTypeWithCaster(SPELL_AURA_MOD_TAUNT, bot->GetGUID()))
                        return Value::Num(0);
                    // The controller's tank lane gives each boss of its encounter its tank and taunts it (the opening
                    // taunt included): the own-target taunt leaves those bosses to it.
                    if (BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(bot); policy && policy->TankEachBoss
                        && std::find(policy->BossEntries.begin(), policy->BossEntries.end(), victim->GetEntry()) != policy->BossEntries.end())
                        return Value::Num(0);
                    Player* const on = BotAI::LooseVictim(bot, victim);
                    return Value::Num(on && !sBotRotationMgr->TauntsAnotherFirst(bot, victim, on) ? 1 : 0);
                }
                case G_LooseEnemies:
                {
                    // How many threat-capable enemies of the party's fight within `range` yd
                    // of the bot have a party member other than the bot as their current victim.
                    float const range = node.Args.empty() ? 10.0f : float(EvalNumber(*node.Args[0], ctx, element));
                    int64 count = 0;
                    for (Unit* const mob : BotAI::PartyFightEnemies(bot))
                        if (ThreatManager::CanHaveThreatList(mob) && BotTurnMemo::MayAttack(bot, mob)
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
                    // Voidspark's `dead_member(map_id)` / `dead_member_priority(map_id)`:
                    // the map id filters the corpses (0 = any) and the priority
                    // form orders the pick tank -> healer -> the rest.
                    uint32 const mapId = node.Args.empty()
                        ? 0 : uint32(EvalNumber(*node.Args[0], ctx, element));
                    return Value::Unit_(FindDeadMember(bot, mapId, gate == G_DeadMemberPriority));
                }
                case G_DispelCandidate:
                {
                    // Voidspark's `dispel_candidate(type)`: the
                    // argument is the core `DispelType` the rule wants; the bare call keeps the
                    // any-dispellable-debuff scan Detox's 3-type picker target needs.
                    if (node.Args.empty())
                        return Value::Unit_(ctx.UnitFor(TargetKind::DispelCandidate));
                    DispelType const type = DispelType(uint32(EvalNumber(*node.Args[0], ctx, element)));
                    return Value::Unit_(FindDispelTarget(bot, { type }, ctx.StepSpell));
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
                // The amount of effect N of the bot's own aura as a percent of its maximum health (a pool or an absorb
                // the aura holds, such as Aspect of Harmony 450508 EFFECT_4's vitality); 0 when the aura is absent.
                case G_SelfAuraAmountHpPct:
                {
                    if (node.Args.size() < 2 || !bot->GetMaxHealth())
                        return Value::Num(0);

                    int64 const index = EvalNumber(*node.Args[1], ctx, element);
                    if (index < 0 || index >= MAX_SPELL_EFFECTS)
                        return Value::Num(0);
                    AuraEffect const* const effect = bot->GetAuraEffect(uint32(EvalNumber(*node.Args[0], ctx, element)), uint8(index));
                    return Value::Num(effect ? int64(effect->GetAmount() * 100.0 / double(bot->GetMaxHealth())) : 0);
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

                    // The gate names the cast; its damage over time can be a spell the cast triggers (Flame Shock
                    // 470411 -> 188389, Rake 1822 -> 155722) or a script casts (Thrash 106830 -> 405233).
                    uint32 const spellId = uint32(EvalNumber(*node.Args[0], ctx, element));
                    Unit* const dotTarget = ctx.StepTarget ? ctx.StepTarget : victim;
                    if (!dotTarget)
                        return Value::Num(0);

                    uint32 const auraId = ResolveDotAuraSpell(spellId);
                    return Value::Num(auraId && !ShouldRefreshDot(dotTarget, auraId, bot->GetGUID()) ? 1 : 0);
                }
                // --- target-side gates: the rule's own target (`gateTarget` in the row walker) ---
                case G_TargetAura:
                    return Value::Num(node.Args.empty() || !stepTarget
                        ? 0 : (stepTarget->HasAura(uint32(EvalNumber(*node.Args[0], ctx, element))) ? 1 : 0));
                case G_TargetAuraRemaining:
                {
                    if (node.Args.empty() || !stepTarget)
                        return Value::Num(0);

                    // A permanent aura (duration -1: Absolute Corruption's Corruption / Wither) never runs out;
                    // read as 0 it made the refresh rule recast the DoT every global cooldown. The aura is the bot's
                    // own (OwnTargetAura): every rule reads its own damage or healing over time, and another player's copy
                    // (a second warlock's Corruption) is a separate aura that does not stand in for it.
                    Aura* const aura = OwnTargetAura(stepTarget, uint32(EvalNumber(*node.Args[0], ctx, element)), bot->GetGUID());
                    if (aura && aura->GetDuration() < 0)
                        return Value::Num(int64(std::numeric_limits<int32>::max()));
                    return Value::Num(aura ? int64(std::max<int32>(0, aura->GetDuration())) : 0);
                }
                // The same aura read as `G_TargetAuraRemaining`, answering stacks instead of ms
                // (`target_aura_stacks`).
                case G_TargetAuraStacks:
                {
                    if (node.Args.empty() || !stepTarget)
                        return Value::Num(0);

                    Aura* const aura = OwnTargetAura(stepTarget, uint32(EvalNumber(*node.Args[0], ctx, element)), bot->GetGUID());
                    return Value::Num(aura ? int64(aura->GetStackAmount()) : 0);
                }
                // A `party_member` rule's band reads the projected health, the number its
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
                    // The creatures that swing within the next moment take all its health together: no heal comes between, and no order is waited for.
                    if (sBotRotationMgr->FallsAtOnce(bot))
                        return Value::Num(1);
                    // The controller timed a defensive to the predicted hit: the rows wait for the order (they answer again
                    // once it is refused, expires or is cancelled).
                    if (sBotRotationMgr->DefensiveOrderHolds(bot))
                        return Value::Num(0);
                    BotTimeline::View const view = sBotRotationMgr->TimelineViewOf(bot);
                    if (view.DeadlyClaimed && ctx.StepSpell && !sBotRotationMgr->DefensiveAnswers(bot, ctx.StepSpell))
                        return Value::Num(0);
                    if ((view.Deadly || view.DeadlyIfNoKick) && sBotConfig->Rotation.Debug
                        && sBotTimeline->Throttle(Trinity::StringFormat("sg:{}", bot->GetGUID().GetCounter()), GameTime::GetGameTimeMS(), 500))
                        BotEvent("Debug", "timeline", "gate").Bot(bot).Str("unit", bot->GetName()).Str("gate", "self_deadly").Bool("deadly", view.Deadly)
                            .Bool("deadly_if_no_kick", view.DeadlyIfNoKick).UInt("kicked_entries", view.KickedEntries)
                            .Bool("deadly_claimed", view.DeadlyClaimed).Bool("by_ability", view.ByAbility).Bool("claimed", view.Claimed)
                            .Int("driver", view.Driver).Real("driver_alone_pct", view.DriverAlonePct).Real("lowest_pct", view.LowestPct).Emit();
                    if (view.Present && view.Deadly && !view.DeadlyClaimed)
                        sBotRotationMgr->NoteDefensiveSkippedForExternal(bot, view);
                    // A party healer has the first 500 ms of a deadly-by-ability window for an external, which lifts the
                    // projection for the bot's own defensive too; with no other healer the defensive does not wait, nor
                    // where the external planner covers the party (it waits for an own defensive that answers the hit).
                    if (view.Present && view.DeadlyStaying && view.StayingByAbility && sBotTimeline->ExternalReserve())
                    {
                        uint32 const now = GameTime::GetGameTimeMS();
                        uint32 const since = sBotTimeline->NoteSince(Trinity::StringFormat("sd:{}", bot->GetGUID().GetCounter()), true, now);
                        if (now - since < 500 && sBotRotationMgr->HasOtherPartyHealer(bot) && !sBotRotationMgr->ExternalAfterOwn(bot))
                            return Value::Num(0);
                    }
                    else
                        sBotTimeline->NoteSince(Trinity::StringFormat("sd:{}", bot->GetGUID().GetCounter()), false, GameTime::GetGameTimeMS());
                    return Value::Num(view.Present && view.DeadlyStaying ? 1 : 0);
                }
                case G_TargetExternalClaimed:
                    if (stepTarget)
                        if (std::optional<bool> const blocked = sBotRotationMgr->ExternalOrderGate(bot, stepTarget, ctx.StepSpell))
                            return Value::Num(*blocked ? 1 : 0);
                    return Value::Num(stepTarget ? TimelineGate(G_ElemExternalClaimed, stepTarget) : 0);
                case G_ElemDeadly:
                case G_ElemDeadlyByAbility:
                case G_ElemExternalClaimed:
                {
                    Unit* const unit = element && element->Unit ? element->Unit : static_cast<Unit*>(bot);
                    if (gate == G_ElemExternalClaimed)
                        if (std::optional<bool> const blocked = sBotRotationMgr->ExternalOrderGate(bot, unit, ctx.StepSpell))
                            return Value::Num(*blocked ? 1 : 0);
                    return Value::Num(TimelineGate(gate, unit));
                }
                case G_GroupCooldownClaimed:
                    return Value::Num(sBotRotationMgr->GroupCooldownBlocked(bot, ctx.StepSpell) ? 1 : 0);
                case G_DefensiveHeld:
                    return Value::Num(sBotRotationMgr->DefensiveHeldForWindow(bot, ctx.StepSpell) ? 1 : 0);
                case G_AuraLossPct:
                    return Value::Num(node.Args.empty() ? 0
                        : int64(sBotRotationMgr->AuraLossOf(bot, uint32(EvalNumber(*node.Args[0], ctx, element))).LossPct));
                case G_AuraLowestPct:
                    return Value::Num(int64(sBotRotationMgr->AuraLossOf(bot).LowestPct));
                case G_DeadlyCount:
                {
                    if (!sBotTimeline->GroupCooldown())
                        return Value::Num(0);
                    uint32 const count = sBotRotationMgr->TimelineDeadlyCount(bot);
                    if (count && sBotConfig->Rotation.Debug
                        && sBotTimeline->Throttle(Trinity::StringFormat("dc:{}", bot->GetGUID().GetCounter()), GameTime::GetGameTimeMS(), 500))
                        BotEvent("Debug", "timeline", "gate").Bot(bot).Str("gate", "deadly_count").UInt("count", count)
                            .UInt("threshold", sBotTimeline->GroupCooldownMembers()).Bool("blocked", sBotRotationMgr->GroupCooldownBlocked(bot)).Emit();
                    return Value::Num(int64(count));
                }
                case G_PartyIncomingPct:
                {
                    uint32 const ms = LookAheadArg(node, ctx, element);
                    return Value::Num(ms ? int64(sBotRotationMgr->PartyIncomingPct(bot, ms)) : 0);
                }
                case G_PartyTakenPct:
                    return Value::Num(node.Args.empty() ? 0
                        : int64(sBotRotationMgr->PartyTakenPct(bot, uint32(std::max<int64>(EvalNumber(*node.Args[0], ctx, element), 0)))));
                case G_PartyLostPct:        return Value::Num(int64(sBotRotationMgr->PartyLostPct(bot)));
                case G_PartyHitMs:
                    return Value::Num(node.Args.empty() ? -1
                        : node.Args.size() == 1 ? int64(sBotRotationMgr->PartyHitMs(bot, float(EvalNumber(*node.Args[0], ctx, element))))
                        : int64(PartyStrikeMs(bot, float(EvalNumber(*node.Args[0], ctx, element)), float(EvalNumber(*node.Args[1], ctx, element)))));
                case G_PackArrivals:
                {
                    uint32 const ms = LookAheadArg(node, ctx, element);
                    return Value::Num(ms ? int64(sBotRotationMgr->PackArrivals(bot, ms)) : 0);
                }
                case G_ElemProjectedHpPct:
                {
                    Unit* const unit = element && element->Unit ? element->Unit : static_cast<Unit*>(bot);
                    return Value::Num(int64(sBotRotationMgr->ProjectedHealthPct(bot, unit)));
                }
                case G_ElemProjectedLossPct:
                {
                    Unit* const unit = element && element->Unit ? element->Unit : static_cast<Unit*>(bot);
                    uint32 const ms = LookAheadArg(node, ctx, element);
                    if (!ms || !sBotHealPredict->IsIncomingEnabled())
                        return Value::Num(0);
                    BotRotationMgr::HealProjection p;
                    sBotRotationMgr->ProjectedHealthPct(bot, unit, &p, ms, false);
                    return Value::Num(int64(p.LossPct));
                }
                case G_GroupCooldownMembers:
                    return Value::Num(sBotTimeline->GroupCooldown() ? int64(sBotTimeline->GroupCooldownMembers()) : 99);
                case G_RaidCooldownWindow:
                    return Value::Num(BotEncounter::RaidCooldownWindow(bot, BotRotationDetail::BOT_RAID_WINDOW_LEAD_MS) ? 1 : 0);
                case G_TankHitMs:
                case G_MagicTankHitMs:
                    return Value::Num(node.Args.empty() ? -1
                        : int64(sBotRotationMgr->TankHitMs(bot, float(EvalNumber(*node.Args[0], ctx, element)), node.Gate == G_MagicTankHitMs)));
                case G_TouchShellMs:
                    return Value::Num(node.Args.empty() ? -1
                        : int64(sBotRotationMgr->TouchShellMs(bot, uint32(EvalNumber(*node.Args[0], ctx, element)))));
                case G_EnrageSurgeMs:
                    return Value::Num(node.Args.empty() ? -1
                        : int64(sBotRotationMgr->EnrageSurgeMs(bot, float(EvalNumber(*node.Args[0], ctx, element)))));
                case G_MarkedHitPct:
                    return Value::Num(node.Args.empty() ? 0 : int64(BotDefensivePlan::MarkedHitPct(sBotRotationMgr->DeclaredRandomHits(bot),
                        uint32(std::max<int64>(EvalNumber(*node.Args[0], ctx, element), 0)))));
                case G_MarkedPhysicalPct:
                    return Value::Num(node.Args.empty() ? 0 : int64(BotDefensivePlan::MarkedHitPct(sBotRotationMgr->DeclaredRandomHits(bot),
                        uint32(std::max<int64>(EvalNumber(*node.Args[0], ctx, element), 0)), true)));
                case G_PhysicalLossPct:
                {
                    uint32 const ms = LookAheadArg(node, ctx, element);
                    if (!ms || !sBotHealPredict->IsIncomingEnabled())
                        return Value::Num(0);
                    BotRotationMgr::HealProjection p;
                    sBotRotationMgr->ProjectedHealthPct(bot, bot, &p, ms, false);
                    return Value::Num(int64(p.SwingPct + p.ArrivingPct + p.PeriodicPhysicalPct));
                }
                case G_MagicLossPct:
                {
                    uint32 const ms = LookAheadArg(node, ctx, element);
                    if (!ms || !sBotHealPredict->IsIncomingEnabled())
                        return Value::Num(0);
                    BotRotationMgr::HealProjection p;
                    sBotRotationMgr->ProjectedHealthPct(bot, bot, &p, ms, false);
                    float pct = p.PeriodicPct - p.PeriodicPhysicalPct;
                    for (BotRotationMgr::HealProjection::Cast const& cast : p.Casts)
                        if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(cast.SpellId, bot->GetMap()->GetDifficultyID());
                            info && info->GetSchoolMask() != SPELL_SCHOOL_MASK_NORMAL)
                            pct += cast.Pct;
                    return Value::Num(int64(pct));
                }
                case G_HostileChannelMs:
                {
                    int32 longest = 0;
                    for (auto const& [auraId, application] : bot->GetAppliedAuras())
                    {
                        Aura const* const aura = application->GetBase();
                        if (application->IsPositive() || !aura->GetSpellInfo()->IsChanneled() || aura->GetCasterGUID() == bot->GetGUID())
                            continue;
                        if (Unit const* const caster = aura->GetCaster(); caster && caster->IsHostileTo(bot))
                            longest = std::max(longest, aura->GetDuration());
                    }
                    return Value::Num(longest);
                }
                case G_RandomHitMs:
                    return Value::Num(int64(BotDefensivePlan::NextRandomHitMs(sBotRotationMgr->DeclaredRandomHits(bot))));
                case G_Reflectable:
                {
                    uint32 const ms = LookAheadArg(node, ctx, element);
                    return Value::Num(ms && sBotRotationMgr->Reflectable(bot, ms));
                }
                case G_RaidDamageMs:
                    return Value::Num(sBotRotationMgr->RaidDamageMs(bot));
                case G_TrinketHeld:
                    return Value::Num(sBotRotationMgr->TrinketHeld(bot) ? 1 : 0);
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
                // Voidspark's demanded value gates ---------------------------------
                case G_CdRemaining:
                {
                    if (node.Args.empty())
                        return Value::Num(0);
                    SpellInfo const* const info = sSpellMgr->GetSpellInfo(uint32(EvalNumber(*node.Args[0], ctx, element)), DIFFICULTY_NONE);
                    SpellHistory* const history = bot->GetSpellHistory();
                    if (!info || !history)
                        return Value::Num(0);
                    // a spell with charges and none banked is on cooldown until the next one
                    int64 const charge = info->ChargeCategoryId ? history->GetNextChargeRemaining(info->ChargeCategoryId).count() : 0;
                    return Value::Num(std::max<int64>({ 0, history->GetRemainingCooldown(info).count(), charge }));
                }
                case G_ReadyMs:
                {
                    // ms the spell has been ready in this combat, as the rotation saw it (0 on cooldown or out of combat)
                    if (node.Args.empty())
                        return Value::Num(0);
                    SpellInfo const* const info = sSpellMgr->GetSpellInfo(uint32(EvalNumber(*node.Args[0], ctx, element)), DIFFICULTY_NONE);
                    SpellHistory* const history = bot->GetSpellHistory();
                    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
                    if (!info || !history || !ai)
                        return Value::Num(0);
                    std::unordered_map<uint32, uint32>& since = ai->RotationState().ReadySinceMs;
                    if (!bot->IsInCombat() || !history->IsReady(info))
                    {
                        since.erase(info->Id);
                        return Value::Num(0);
                    }
                    uint32 const now = getMSTime();
                    return Value::Num(int64(getMSTimeDiff(since.try_emplace(info->Id, now).first->second, now)));
                }
                case G_Charges:
                {
                    if (node.Args.empty())
                        return Value::Num(0);
                    SpellInfo const* const info = sSpellMgr->GetSpellInfo(uint32(EvalNumber(*node.Args[0], ctx, element)), DIFFICULTY_NONE);
                    return Value::Num(info ? bot->GetSpellHistory()->GetCharges(info->ChargeCategoryId) : 0);
                }
                case G_InFlight:
                {
                    if (node.Args.empty())
                        return Value::Num(0);
                    std::array<uint32, 8> ids{};
                    size_t const idCount = std::min(node.Args.size(), ids.size());
                    for (size_t i = 0; i < idCount; ++i)
                        ids[i] = uint32(EvalNumber(*node.Args[i], ctx, element));
                    int64 inFlight = 0;
                    for (std::pair<uint64 const, BasicEvent*> const& event : bot->m_Events.GetEvents())
                    {
                        Spell const* const spell = Spell::ExtractSpellFromEvent(event.second);
                        if (!spell || spell->getState() != SPELL_STATE_LAUNCHED || !spell->GetDelayMoment())
                            continue;
                        if (std::find(ids.begin(), ids.begin() + idCount, spell->GetSpellInfo()->Id) != ids.begin() + idCount)
                            ++inFlight;
                    }
                    return Value::Num(inFlight);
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
                case G_AreaTriggerActive:
                {
                    if (node.Args.empty())
                        return Value::Num(0);
                    return Value::Num(bot->GetAreaTrigger(uint32(EvalNumber(*node.Args[0], ctx, element))) ? 1 : 0);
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
                case G_LustCaster:          return Value::Num(IsGroupLustCaster(bot) ? 1 : 0);
                case G_PotionWaitsForLust:  return Value::Num(BotLustOrders::PotionWaits(bot) ? 1 : 0);
                case G_BurstWaitsForStand:  return Value::Num(BotLustOrders::BurstWaits(bot, 0) ? 1 : 0);
                case G_BurstWaits:
                    return Value::Num(!node.Args.empty() && BotLustOrders::BurstWaits(bot, uint32(EvalNumber(*node.Args[0], ctx, element))) ? 1 : 0);
                case G_BurstInMs:
                {
                    std::optional<uint32> const inMs = node.Args.empty() ? std::nullopt
                        : BotBurstOrders::PressInMs(bot, uint32(EvalNumber(*node.Args[0], ctx, element)));
                    return Value::Num(inMs ? int32(*inMs) : -1);
                }
                case G_BossNear:
                    return Value::Num(!node.Args.empty() && BotBurstOrders::BossNear(bot, uint32(EvalNumber(*node.Args[0], ctx, element))) ? 1 : 0);
                case G_TargetLives:
                {
                    Unit* const struck = ctx.StepTarget ? ctx.StepTarget : ctx.UnitFor(TargetKind::Victim);
                    return Value::Num(struck && !node.Args.empty() && TakesLongCooldown(bot, struck, uint32(EvalNumber(*node.Args[0], ctx, element))) ? 1 : 0);
                }
                case G_BossFight:           return Value::Num(InBossFight(bot, ctx.UnitFor(TargetKind::Victim)) ? 1 : 0);
                case G_EncounterInProgress:
                {
                    InstanceScript const* const instance = bot->GetInstanceScript();
                    return Value::Num(instance && instance->IsEncounterInProgress() ? 1 : 0);
                }
                case G_KeystoneRunning:
                {
                    InstanceMap const* const instance = bot->GetMap() ? bot->GetMap()->ToInstanceMap() : nullptr;
                    ChallengeModeRun const* const challenge = instance ? instance->GetChallengeModeRun() : nullptr;
                    return Value::Num(challenge && challenge->GetState() == ChallengeModeRunState::Running ? 1 : 0);
                }
                case G_KeystoneStartMs:
                {
                    InstanceMap const* const instance = bot->GetMap() ? bot->GetMap()->ToInstanceMap() : nullptr;
                    ChallengeModeRun const* const challenge = instance ? instance->GetChallengeModeRun() : nullptr;
                    return Value::Num(challenge ? challenge->GetCountdownLeftMs() : 0);
                }
                case G_BossReserve:
                {
                    if (node.Args.empty())
                        return Value::Num(0);
                    uint32 const spellId = uint32(EvalNumber(*node.Args[0], ctx, element));
                    return Value::Num(BossReserveHolds(bot, ctx.UnitFor(TargetKind::Victim), spellId) ? 1 : 0);
                }
                case G_PrePullOpener:
                {
                    if (node.Args.empty())
                        return Value::Num(0);
                    return Value::Num(PrePullOpenerDue(bot, uint32(EvalNumber(*node.Args[0], ctx, element))) ? 1 : 0);
                }
                case G_PrePullTarget:
                {
                    ObjectGuid boss;
                    uint32 landMs = 0;
                    if (!BotPrepOrders::PrePullOf(bot, boss, landMs))
                        return Value::Unit_(nullptr);
                    Creature* const creature = ObjectAccessor::GetCreature(*bot, boss);
                    return Value::Unit_(creature && creature->IsAlive() ? creature : nullptr);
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
                        if (!BotTurnMemo::MayAttack(bot, attacker))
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
                case G_FirstGather:         return Value::Num(BotPrepOrders::IsFirstGather(bot) ? 1 : 0);
                case G_PullGather:          return Value::Num(sBotDungeonMgr->PullGatherPhase(bot));
                case G_InterruptsShort:     return Value::Num(sBotRotationMgr->InterruptsShort(bot) ? 1 : 0);
                case G_StandMs:             return Value::Num(sBotDungeonMgr->PullStandMs(bot));
                case G_StandInMs:           return Value::Num(BotPullApproachOrders::StandInMs(bot));
                case G_GatherInMs:          return Value::Num(BotPullApproachOrders::GatherInMs(bot));
                case G_PackStacked:
                    if (node.Args.size() < 2)
                        return Value::Num(1);
                    return Value::Num(BotPullApproachOrders::PackStacked(bot, float(EvalNumber(*node.Args[0], ctx, element)),
                        float(EvalNumber(*node.Args[1], ctx, element))) ? 1 : 0);
                case G_OffPack:
                    return Value::Num(BotPullApproachOrders::OffPack(bot, node.Args.empty() ? 8.0f : float(EvalNumber(*node.Args[0], ctx, element))) ? 1 : 0);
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
                case G_TacticTarget:         return Value::Unit_(BotEncounter::TacticTargetOf(bot));
                case G_AssignedGroupCooldownSpell: return Value::Num(int64(sBotRotationMgr->AssignedGroupCooldown(bot)));
                case G_AssignedExternal:     return Value::Num(sBotRotationMgr->AssignedExternal(bot).first ? 1 : 0);
                case G_AssignedExternalSpell: return Value::Num(int64(sBotRotationMgr->AssignedExternal(bot).first));
                case G_AssignedExternalTarget: return Value::Unit_(sBotRotationMgr->AssignedExternal(bot).second);
                case G_AssignedDispel:       return Value::Num(sBotRotationMgr->AssignedDispel(bot).first ? 1 : 0);
                case G_AssignedDispelSpell:  return Value::Num(int64(sBotRotationMgr->AssignedDispel(bot).first));
                case G_AssignedDispelLossPct: return Value::Num(sBotRotationMgr->AssignedDispelLossPct(bot));
                case G_PartyKnows:
                {
                    uint32 const spellId = node.Args.empty() ? 0 : uint32(EvalNumber(*node.Args[0], ctx, element));
                    if (Group const* const group = spellId ? bot->GetGroup() : nullptr)
                        for (GroupReference const& reference : group->GetMembers())
                            if (Player const* const member = reference.GetSource(); member && member != bot && member->IsAlive()
                                && member->IsInMap(bot) && member->HasSpell(spellId) && bot->IsWithinDist(member, 40.0f))
                                return Value::Num(1);
                    return Value::Num(0);
                }
                case G_EnrageTarget:        return Value::Unit_(node.Args.empty() ? nullptr : sBotRotationMgr->EnrageTarget(bot, uint32(EvalNumber(*node.Args[0], ctx, element))));
                case G_AssignedDispelTarget: return Value::Unit_(sBotRotationMgr->AssignedDispel(bot).second);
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
                case G_TopDamageAlly:
                    return Value::Unit_(FindTopDamageAlly(bot, node.Args.empty() ? 0 : uint32(EvalNumber(*node.Args[0], ctx, element))));
                case G_AllyCluster:
                case G_AllyClusterCount:
                {
                    if (node.Args.size() < 2)
                        return gate == G_AllyCluster ? Value::Unit_(nullptr) : Value::Num(0);
                    int64 count = 0;
                    Unit* const centre = FindAllyCluster(bot, float(EvalNumber(*node.Args[0], ctx, element)),
                        float(EvalNumber(*node.Args[1], ctx, element)), count);
                    return gate == G_AllyCluster ? Value::Unit_(centre) : Value::Num(count);
                }
                case G_AllyLink:
                case G_AllyLinkCount:
                {
                    if (node.Args.size() < 2)
                        return gate == G_AllyLink ? Value::Unit_(nullptr) : Value::Num(0);
                    Position spot;
                    int64 const count = FindAllyLink(bot, float(EvalNumber(*node.Args[0], ctx, element)),
                        float(EvalNumber(*node.Args[1], ctx, element)), spot);
                    return gate == G_AllyLink ? Value::Unit_(count ? bot : nullptr) : Value::Num(count);
                }
                case G_EnemyCluster:
                case G_EnemyClusterCount:
                {
                    if (node.Args.size() < 2)
                        return gate == G_EnemyCluster ? Value::Unit_(nullptr) : Value::Num(0);
                    int64 count = 0;
                    bool const untagged = node.Args.size() > 2 && EvalNumber(*node.Args[2], ctx, element) != 0;
                    Unit* const centre = FindEnemyCluster(bot, float(EvalNumber(*node.Args[0], ctx, element)),
                        float(EvalNumber(*node.Args[1], ctx, element)), untagged, count);
                    return gate == G_EnemyCluster ? Value::Unit_(centre) : Value::Num(count);
                }
                case G_HealthiestEnemy:
                    return Value::Unit_(node.Args.empty() ? nullptr : FindHealthiestEnemy(bot, float(EvalNumber(*node.Args[0], ctx, element))));
                case G_BurningEnemy:
                    return Value::Unit_(node.Args.empty() ? nullptr : FindBurningEnemy(bot, float(EvalNumber(*node.Args[0], ctx, element))));
                case G_BurnerFirst:
                {
                    BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI());
                    return Value::Num(ai && !node.Args.empty() && ai->StrikesBurnerOn(float(EvalNumber(*node.Args[0], ctx, element))) ? 1 : 0);
                }
                case G_VictimTakesArea:
                {
                    Creature const* const victim = Object::ToCreature(bot->GetVictim());
                    return Value::Num(!victim || BotAI::AreaReaches(victim) ? 1 : 0);
                }
                case G_UnstruckEnemy:
                    return Value::Unit_(node.Args.size() < 2 ? nullptr : FindUnstruckEnemy(bot, float(EvalNumber(*node.Args[0], ctx, element)),
                        float(EvalNumber(*node.Args[1], ctx, element)), node.Args.size() > 2 ? EvalNumber(*node.Args[2], ctx, element) : 0));
                case G_EnemiesInFront:
                {
                    float const range = node.Args.empty() ? 8.0f : float(EvalNumber(*node.Args[0], ctx, element));
                    float const cone = node.Args.size() > 1 ? float(EvalNumber(*node.Args[1], ctx, element)) : 90.0f;
                    return Value::Num(EnemiesInFront(bot, range, cone));
                }
                case G_HammerOfJusticeTarget:
                {
                    Unit* const caster = ctx.UnitFor(TargetKind::Interruptible);
                    return Value::Unit_(caster ? caster : ctx.UnitFor(TargetKind::Attacker));
                }
                case G_DispelTarget:        return Value::Unit_(FindDispelTarget(bot, { DISPEL_MAGIC, DISPEL_CURSE, DISPEL_POISON }, ctx.StepSpell));
                case G_DispelCurse:         return Value::Unit_(FindDispelTarget(bot, { DISPEL_CURSE }, ctx.StepSpell));
                case G_DispelCursePoison:   return Value::Unit_(FindDispelTarget(bot, { DISPEL_CURSE, DISPEL_POISON }, ctx.StepSpell));
                case G_DispelDiseasePoison: return Value::Unit_(FindDispelTarget(bot, { DISPEL_DISEASE, DISPEL_POISON }, ctx.StepSpell));
                case G_DispelDiseasePoisonMagic: return Value::Unit_(FindDispelTarget(bot, { DISPEL_DISEASE, DISPEL_POISON, DISPEL_MAGIC }, ctx.StepSpell));
                case G_DispelMagicCurse:    return Value::Unit_(FindDispelTarget(bot, { DISPEL_MAGIC, DISPEL_CURSE }, ctx.StepSpell));
                case G_DispelMagicDiseasePoison: return Value::Unit_(FindDispelTarget(bot, { DISPEL_MAGIC, DISPEL_DISEASE, DISPEL_POISON }, ctx.StepSpell));
                case G_DispelMagicPoison:   return Value::Unit_(FindDispelTarget(bot, { DISPEL_MAGIC, DISPEL_POISON }, ctx.StepSpell));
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
                        return Value::Num(info && AuraHarmfulOnBearer(element->Aura) && uint32(info->Dispel) == type && !DoNotDispelAuras.count(info->Id)
                            && !BotEncounter::DispelHeld(element->Aura->GetOwner()->ToUnit(), info->Id) ? 1 : 0);
                    }
                    Unit* const holder = (element && element->Unit) ? element->Unit : bot;
                    return Value::Num(HasDispellableOfType(holder, DispelType(type), bot) ? 1 : 0);
                }
                case G_ElemPhysicalAuraLowestPct:
                {
                    Player* const member = Object::ToPlayer(element && element->Unit ? element->Unit : static_cast<Unit*>(bot));
                    if (!member)
                        return Value::Num(100);
                    BotRotationMgr::AuraLoss const loss = sBotRotationMgr->AuraLossOf(member, 0, SPELL_SCHOOL_MASK_NORMAL);
                    return Value::Num(loss.LossPct > 0.0f ? int64(loss.LowestPct) : 100);
                }
                case G_ElemDispellableDot:
                {
                    if (node.Args.empty() || !element || !element->Unit)
                        return Value::Num(0);
                    return Value::Num(HasPeriodicDamageOfType(element->Unit, DispelType(EvalNumber(*node.Args[0], ctx, element))) ? 1 : 0);
                }
                default:
                    return Value::Num(0);
            }
        }

        /// The answers of the `Shared` trees of this thread's rotation walk, by number; one of another round is none.
        struct GuardAnswer { uint64 Round = 0; Value Answer; };
        thread_local std::vector<GuardAnswer> GuardAnswers;
        thread_local uint64 GuardRounds = 0;

        Value Evaluate(Expr const& node, Context& ctx, Element const* element)
        {
            if (!node.Shared || element || !ctx.KeepsGuards)
                return EvaluateNode(node, ctx, element);
            std::vector<GuardAnswer>& answers = GuardAnswers;
            if (node.Shared >= answers.size())
                answers.resize(node.Shared + 1);
            bool const kept = answers[node.Shared].Round == ctx.GuardRound;
            BotPerf::CountShort<BotPerf::Id::GuardShared>(kept);
            if (kept)
                return answers[node.Shared].Answer;
            Value const answer = EvaluateNode(node, ctx, element);
            answers[node.Shared] = { ctx.GuardRound, answer };
            return answer;
        }

        Value EvaluateNode(Expr const& node, Context& ctx, Element const* element)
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
                    if (element && gate >= G_ElemHp && gate <= G_ElemIsObjective && node.Args.empty())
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
                    // Solo clamp: `WoundedFriendCount`'s ungrouped branch caps a
                    // `hp_pct <= N` threshold at the 45% survival floor; the strict
                    // `hp_pct < N` shape is capped the same way, else a solo healer below N
                    // counts itself wounded and casts no damage. Restricted to those exact shapes (`<=`
                    // or `<` against the element's `hp_pct`), so an unrelated comparison in the same
                    // element expression is untouched.
                    if (ctx.SoloWoundedClamp && (node.Op == OpLe || node.Op == OpLt) && element && node.Args.size() == 2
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

                    // The `party_members` quantifier arms the solo clamp when the bot is
                    // ungrouped (the set then collects the bot alone) and restores it afterwards.
                    bool const saved = ctx.SoloWoundedClamp;
                    ctx.SoloWoundedClamp = Set(node.Args[0]->Number) == Set::PartyMembers && !ctx.Bot->GetGroup();

                    // The row's spell goes to a member that can take it.
                    SpellInfo const* const stepInfo = ctx.StepSpell && Set(node.Args[0]->Number) == Set::PartyMembers
                        ? sSpellMgr->GetSpellInfo(ctx.StepSpell, DIFFICULTY_NONE) : nullptr;

                    int64 count = 0;
                    for (Element const& candidate : elements)
                        if ((!stepInfo || node.Type != Expr::Kind::First || !candidate.Unit || !TargetBars(stepInfo, candidate.Unit))
                            && EvalTruth(*node.Args[1], ctx, &candidate))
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

        // A target block's ranking over the matching elements of a set. `nearest` and `lowest_hp`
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

            float const window = nearest->Distance + std::max(0.0f, sBotConfig->Target.EdgeWindow);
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

        /// The one gate filter every dispel gate shares: the first listed aura \a unit carries whose dispel
        /// type is \a type (`DISPEL_NONE` = any type), or 0. A cure removes every aura of its type, so a
        /// unit carrying a listed aura of type T is not a type-T dispel target at all. An encounter's carried
        /// aura counts as listed while its dispel waits (`BotEncounter::DispelHeld`).
        double DispelEffectValue(Player* bot, SpellInfo const* info, SpellEffectInfo const& effect, Unit* target)
        {
            double const value = bot->ApplyEffectModifiers(info, effect.EffectIndex, effect.CalcValue(bot, nullptr, target));
            return BotDispelPlan::CureEffectValue(info->Id, value, [bot](uint32 talent) { return bot->HasAura(talent); });
        }

        uint32 DoNotDispelAuraOn(Unit const* unit, DispelType type)
        {
            if (!unit)
                return 0;

            for (auto const& entry : unit->GetAppliedAuras())
            {
                if (!DoNotDispelAuras.count(entry.first) && !BotEncounter::DispelHeld(unit, entry.first))
                    continue;
                SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.first, DIFFICULTY_NONE);
                if (info && info->Dispel != DISPEL_NONE && (type == DISPEL_NONE || info->Dispel == type))
                    return entry.first;
            }
            return 0;
        }

    // The generic `at <pointer-gate>` / `at first(...)` target resolver: the
    // expression's `Value::Unit_`. Reuses the evaluator's pointer-gate cases verbatim.
    Unit* ResolveUnitGate(Expr const& node, Context& ctx)
    {
        return Evaluate(node, ctx, nullptr).UnitPtr;
    }

    /// Whether a target expression picks its member on the element field `incoming_pct`
    /// (`first(party_members, incoming_pct(...) >= N)`): such a rule heals like a `party_member` one.
    std::optional<Position> AllyLinkSpot(Expr const& node, Context& ctx)
    {
        if (node.Type != Expr::Kind::Gate || node.Gate != G_AllyLink || node.Args.size() < 2)
            return std::nullopt;
        Position spot;
        if (!FindAllyLink(ctx.Bot, float(EvalNumber(*node.Args[0], ctx, nullptr)), float(EvalNumber(*node.Args[1], ctx, nullptr)), spot))
            return std::nullopt;
        return spot;
    }

    bool TargetPicksOnIncoming(Expr const& node)
    {
        if (node.Type == Expr::Kind::Gate && (node.Gate == G_ElemIncomingPct || node.Gate == G_ElemProjectedLossPct || node.Gate == G_ElemProjectedHpPct || node.Gate == G_ElemDeadly
            || node.Gate == G_ElemDeadlyByAbility || node.Gate == G_ElemExternalClaimed))
            return true;
        for (Expr const* const arg : node.Args)
            if (TargetPicksOnIncoming(*arg))
                return true;
        return false;
    }

    bool Program::Match(Rule const& rule, Context& ctx)
    {
        return rule.Guard && EvalTruth(*rule.Guard, ctx, nullptr);
    }

    bool Program::EarlyMatch(Rule const& rule, Context& ctx)
    {
        ctx.StepTarget = nullptr;
        ctx.PartyMemberStep = false;
        if (!ctx.GuardRound)
            ctx.GuardRound = ++GuardRounds;
        ctx.KeepsGuards = true;
        bool const matched = Match(rule, ctx);
        ctx.KeepsGuards = false;
        return matched;
    }
}

namespace
{
    // The one line of `contrib/bots/rotations/_shared/ready.dsl`, the compiler's default
    // `ready` column - the engine's fallback for a row whose own condition is empty or refused.
    constexpr char const READY_DEFAULT[] = "self_hp_pct >= 80 and self_mana_pct >= 95";
}

BotRotationMgr::BotRotationMgr() : _kickBoard(std::make_unique<BotKickBoard>()) { }
BotRotationMgr::~BotRotationMgr() = default;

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

    // The compiled default `ready` condition (`contrib/bots/rotations/_shared/ready.dsl`),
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

    // `bot_dispel_skip`, the harmful auras the dispel gates and the cast guard never dispel.
    {
        BotRotationDsl::DoNotDispelAuras.clear();
        if (PreparedQueryResult skipResult = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DISPEL_SKIP)))
            do
                BotRotationDsl::DoNotDispelAuras.insert(skipResult->Fetch()[0].GetUInt32());
            while (skipResult->NextRow());
        TC_LOG_INFO("server.loading", ">> Loaded {} bot_dispel_skip rows", BotRotationDsl::DoNotDispelAuras.size());
        BotEvent("Debug", "startup", "dispel_skip").By("framework").UInt("rows", uint32(BotRotationDsl::DoNotDispelAuras.size())).Emit();
    }

    // The strategies and their rotations: `bot_rotation_strategies` carries one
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
            else
                strategy.OutOfMeleeRotationBySpec[specId] = f[7].GetUInt8() != 0;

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

            // The row's `posture_from` - the spell its `posture` waits for (NULL: the posture holds always).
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

            // The row's `melee_while_aura` - the aura that puts the bot in the melee posture while it carries it, whatever
            // the row's `posture` (NULL: the posture holds always).
            if (!f[12].IsNull())
            {
                uint32 const meleeAura = f[12].GetUInt32();
                if (meleeAura && sSpellMgr->GetSpellInfo(meleeAura, DIFFICULTY_NONE))
                    strategy.MeleeWhileAuraBySpec[specId] = meleeAura;
                else
                {
                    BotEvent("Debug", "startup", "rotation_rows").By("framework").Str("problem", "bad_melee_while_aura").Str("strategy", name).UInt("spec", specId)
                        .UInt("melee_while_aura", meleeAura).Emit();
                }
            }

            // The row's `boss_melee_from` - the spell that keeps a melee-posture healer in melee during a boss encounter
            // (NULL: a boss encounter puts it in the healer band).
            if (!f[13].IsNull())
            {
                uint32 const bossMeleeFrom = f[13].GetUInt32();
                if (bossMeleeFrom && sSpellMgr->GetSpellInfo(bossMeleeFrom, DIFFICULTY_NONE))
                    strategy.BossMeleeFromBySpec[specId] = bossMeleeFrom;
                else
                {
                    BotEvent("Debug", "startup", "rotation_rows").By("framework").Str("problem", "bad_boss_melee_from").Str("strategy", name).UInt("spec", specId)
                        .UInt("boss_melee_from", bossMeleeFrom).Emit();
                }
            }

            // The row's `ready` condition, parsed once as one rule (`when <ready> ->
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
            // 100012 carries a header and zero rules (`contrib/bots/rotations/native/100012_*.dsl`),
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
            program.SetHasInterruptRule(ProgramHasInterruptRule(program));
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
    std::string configured = sBotConfig->Rotation.Strategy;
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
    // defaults + the compiled rotations, so print it once: a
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

    // A spec `GetRoleSpec` can seat as the party's healer but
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
    // The per-bot state lives on the bot's `BotAI` and dies with it on logout; a bot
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
    {
        std::lock_guard<std::mutex> lock(_predictLogMutex);
        _predictLogged.erase(guid);
    }
    // The rank, a step-in walk and the kick engage clock end with the session: in the process-wide kick board and in
    // every instance controller's (the bot may have left its instance already).
    {
        std::lock_guard<std::mutex> lock(_interruptMutex);
        _kickBoard->EraseBot(guid);
    }
    for (std::shared_ptr<BotInstanceController> const& controller : sBotMgr->GetInstanceRegistry().All())
    {
        BotInstanceController::Lock lock(*controller);
        if (lock.Owns())
            controller->KickBoard().EraseBot(guid);
    }
}

std::size_t BotRotationMgr::CountBotState(ObjectGuid guid, std::size_t& kept) const
{
    std::size_t left = 0;
    {
        std::lock_guard<std::mutex> lock(_resurrectMutex);
        left += _resurrectSpells.count(guid);
    }
    {
        std::lock_guard<std::mutex> lock(_predictLogMutex);
        left += _predictLogged.count(guid);
    }
    {
        std::lock_guard<std::mutex> lock(_interruptMutex);
        left += _kickBoard->CountBot(guid);
    }
    for (std::shared_ptr<BotInstanceController> const& controller : sBotMgr->GetInstanceRegistry().All())
    {
        BotInstanceController::Lock lock(*controller);
        if (lock.Owns())
            left += controller->KickBoard().CountBot(guid);
    }
    {
        std::shared_lock<std::shared_mutex> lock(_storedMutex);
        kept = _storedRotation.count(guid) + _storedStrategy.count(guid);
    }
    return left;
}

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
    // action casts a heal at a friendly selector. A spec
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

            // `lowest_friend` is a pointer gate (ParseTarget stores it on TargetExpr and leaves Target None; a member, never an enemy), so a heal at
            // it counts like `lowest_ally`.
            if (action.TargetExpr
                && ExprReferencesGate(*action.TargetExpr, BotRotationDsl::G_LowestFriend))
                return true;
        }

        return false;
    }
}
namespace BotRotationDetail
{

bool InterferenceRefuses(Player* bot, Unit const* target)
{
    BotAI const* const ai = bot ? dynamic_cast<BotAI const*>(bot->GetAI()) : nullptr;
    return ai && target && target != bot && ai->InterferenceRefuses(target);
}

// Whether a DSL expression mentions \a gate anywhere in its tree. The
// interrupt rank list is built from the rotation's *action targets*, and `kick_target`/
// `interruptible_caster` are pointer gates carried on the action's `TargetExpr`.
bool ExprReferencesGate(BotRotationDsl::Expr const& expr, uint32 gate)
{
    if (!expr.MayReferenceGate(gate))
        return false;
    if (expr.Type == BotRotationDsl::Expr::Kind::Gate && expr.Gate == gate)
        return true;

    for (BotRotationDsl::Expr const* const arg : expr.Args)
        if (arg && ExprReferencesGate(*arg, gate))
            return true;

    return false;
}

bool ExprAsksGate(BotRotationDsl::Expr const& expr, uint32 gate, bool negated)
{
    if (!expr.MayReferenceGate(gate))
        return false;
    if (expr.Type == BotRotationDsl::Expr::Kind::Gate && expr.Gate == gate)
        return !negated;

    bool const inner = negated != (expr.Type == BotRotationDsl::Expr::Kind::Not);
    return std::any_of(expr.Args.begin(), expr.Args.end(), [&](BotRotationDsl::Expr const* arg) { return arg && ExprAsksGate(*arg, gate, inner); });
}
} // namespace BotRotationDetail

bool BotRotationMgr::RotationHasInterrupt(Player* bot) const
{
    uint32 const spec = GetRotationSpec(bot);
    if (!spec)
        return false;

    BotRotationDsl::Program const* const program = ResolveRotationProgram(bot, spec);
    return program && program->HasInterruptRule();
}

bool BotRotationMgr::ProgramHasInterruptRule(BotRotationDsl::Program const& program)
{
    for (BotRotationDsl::Rule const& rule : program.Rules())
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

        // The native strategy writes its kick as `-> cast 6552 victim`
        // with `interruptible_caster` in the *condition*, not the action's target. The rank
        // source has to count it too, or a native-strategy party is never ranked and every
        // native bot kicks at once.
        if (rule.Guard && ExprReferencesGate(*rule.Guard, BotRotationDsl::G_InterruptibleCaster))
            return true;
    }

    return false;
}
namespace BotRotationDetail
{

// Whether \a rule is an interrupt rule - an action whose target is
// `interruptible`/`kick`, or whose action target or condition carries the
// `interruptible_caster` pointer gate (the native strategy's shape). Only such a rule takes a
// claim, and only when its cast is really issued.
bool RuleIsInterruptAction(BotRotationDsl::Rule const& rule)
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
} // namespace BotRotationDetail

SpellInfo const* BotRotationMgr::ReadyKickSpell(Player* bot) const
{
    uint32 const spec = GetRotationSpec(bot);
    if (!spec)
        return nullptr;
    BotRotationDsl::Program const* const program = ResolveRotationProgram(bot, spec);
    if (!program)
        return nullptr;
    BotPerf::Scope const perfKick(BotPerf::Id::RotationKickSpell);
    for (uint32 const index : program->InterruptRules())
    {
        BotRotationDsl::Rule const& rule = program->Rules()[index];
        if (!rule.Action.SpellId)
            continue;
        SpellInfo const* info = sSpellMgr->GetSpellInfo(rule.Action.SpellId, DIFFICULTY_NONE);
        if (info && bot->HasSpell(info->Id) && bot->GetSpellHistory()->IsReady(info))
            return info;
    }
    SpellInfo const* const petKick = BotRotationDetail::PetKickOf(bot);
    return petKick && bot->GetPet()->GetSpellHistory()->IsReady(petKick) ? petKick : nullptr;
}

SpellInfo const* BotRotationMgr::KickSpellOf(Player* bot, uint32& cooldownLeftMs, uint32& cooldownMs) const
{
    cooldownLeftMs = 0;
    cooldownMs = 0;
    uint32 const spec = GetRotationSpec(bot);
    if (!spec)
        return nullptr;
    BotRotationDsl::Program const* const program = ResolveRotationProgram(bot, spec);
    if (!program)
        return nullptr;
    BotPerf::Scope const perfKick(BotPerf::Id::RotationKickSpell);
    SpellInfo const* best = nullptr;
    for (uint32 const index : program->InterruptRules())
    {
        BotRotationDsl::Rule const& rule = program->Rules()[index];
        if (!rule.Action.SpellId)
            continue;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(rule.Action.SpellId, DIFFICULTY_NONE);
        if (!info || !bot->HasSpell(info->Id))
            continue;
        uint32 left = uint32(std::max<int64>(0, bot->GetSpellHistory()->GetRemainingCooldown(info).count()));
        // An aura that refuses the interrupt (a roll, a channel that disables casting) holds it until it ends.
        if (bot->IsCastingDisabledFor(info))
            for (AuraEffect const* const lock : bot->GetAuraEffectsByType(SPELL_AURA_DISABLE_CASTING_EXCEPT_ABILITIES))
                left = std::max(left, uint32(std::max(0, lock->GetBase()->GetDuration())));
        if (!best || left < cooldownLeftMs)
        {
            best = info;
            cooldownLeftMs = left;
            cooldownMs = std::max<uint32>({ info->RecoveryTime, info->CategoryRecoveryTime, 1000u });
        }
    }
    if (SpellInfo const* const petKick = BotRotationDetail::PetKickOf(bot))
    {
        uint32 const left = uint32(std::max<int64>(0, bot->GetPet()->GetSpellHistory()->GetRemainingCooldown(petKick).count()));
        if (BotKickPlan::PetKicks(best != nullptr, cooldownLeftMs, left))
        {
            best = petKick;
            cooldownLeftMs = left;
            cooldownMs = std::max<uint32>({ petKick->RecoveryTime, petKick->CategoryRecoveryTime, 1000u });
        }
    }
    return best;
}

bool BotRotationMgr::InterruptKickReady(Player* bot) const
{
    return ReadyKickSpell(bot) != nullptr;
}

BotBoardRef<BotKickBoard> BotRotationMgr::KickBoardOf(WorldObject const* object) const
{
    return BotBoardRef<BotKickBoard>(BotControllerRef::OfObject(object), &BotInstanceController::KickBoard, _interruptMutex, *_kickBoard);
}

void BotRotationMgr::ClaimInterruptCast(Player* bot, Unit* victim, Spell* cast, int64 remainingMs)
{
    if (!bot || !victim || !cast || cast->m_castId.IsEmpty())
        return;
    BotBoardRef<BotKickBoard> const board = KickBoardOf(victim);
    std::map<ObjectGuid, BotKickBoard::InterruptClaim>& claims = board->InterruptClaims;

    // The assignment already holds this cast for this bot; keep its record.
    if (auto const existing = claims.find(victim->GetGUID());
        existing != claims.end() && existing->second.CastId == cast->m_castId && existing->second.Holder == bot->GetGUID())
        return;

    BotKickBoard::InterruptClaim& claim = claims[victim->GetGUID()];
    claim = BotKickBoard::InterruptClaim();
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
    if (!victim)
        return;
    BotBoardRef<BotKickBoard> const board = KickBoardOf(victim);

    auto itr = board->InterruptClaims.find(victim->GetGUID());
    if (itr == board->InterruptClaims.end())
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
    if (!victim || !cast || !asker || !asker->ToPlayer())
        return false;
    BotBoardRef<BotKickBoard> const board = KickBoardOf(victim);
    std::map<ObjectGuid, BotKickBoard::InterruptClaim>& claims = board->InterruptClaims;

    auto itr = claims.find(victim->GetGUID());
    if (itr == claims.end())
        return false;

    BotKickBoard::InterruptClaim& claim = itr->second;

    auto release = [&](char const* reason)
    {
        BotEvent("Combat", "rotation", "interrupt").Str("what", "claim_release").UInt("victim_entry", claim.VictimEntry)
            .UInt("victim_guid", claim.VictimGuidCounter).UInt("cast_id", claim.CastId.GetCounter()).Str("holder", claim.HolderName)
            .Str("reason", reason).Emit();
        claims.erase(itr);
    };

    // The enemy is not casting that instance any more (it finished, was interrupted, or a new
    // cast began): the claim is spent, and a backup may kick whatever is being cast now.
    if (claim.CastId != cast->m_castId)
    {
        release("cast-ended");
        return false;
    }

    // The holder's accepted kick has not stopped the cast after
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
    if (!victim)
        return;
    BotBoardRef<BotKickBoard> const board = KickBoardOf(victim);

    auto itr = board->InterruptClaims.find(victim->GetGUID());
    if (itr == board->InterruptClaims.end())
        return;

    BotEvent("Combat", "rotation", "interrupt").Str("what", "claim_release").UInt("victim_entry", itr->second.VictimEntry)
        .UInt("victim_guid", itr->second.VictimGuidCounter).UInt("cast_id", itr->second.CastId.GetCounter())
        .Str("holder", itr->second.HolderName).Str("reason", reason).Emit();
    board->InterruptClaims.erase(itr);
}

namespace
{
    void ReleaseExpiredClaims(std::map<ObjectGuid, BotKickBoard::InterruptClaim>& claims)
    {
        for (auto itr = claims.begin(); itr != claims.end();)
        {
            if (GetMSTimeDiffToNow(itr->second.ExpireMs) >= 0x7FFFFFFFu)   // still in the future
            {
                ++itr;
                continue;
            }

            BotEvent("Combat", "rotation", "interrupt").Str("what", "claim_release").UInt("victim_entry", itr->second.VictimEntry)
                .UInt("victim_guid", itr->second.VictimGuidCounter).UInt("cast_id", itr->second.CastId.GetCounter())
                .Str("holder", itr->second.HolderName).Str("reason", "expired").Emit();
            itr = claims.erase(itr);
        }
    }
}

void BotRotationMgr::ReleaseStaleInterruptClaims(Player* bot)
{
    // Once per world tick per board: the sweep reads no bot, so every later bot of the same tick finds the same board.
    // The board of the bot's instance, then the process-wide one (its own lock, taken after the controller's is let go).
    uint32 const tickMs = GameTime::GetGameTimeMS();
    if (BotControllerRef controller = BotControllerRef::OfObject(bot))
    {
        BotKickBoard& board = controller->KickBoard();
        if (board.ClaimsSweptMs != tickMs)
        {
            board.ClaimsSweptMs = tickMs;
            ReleaseExpiredClaims(board.InterruptClaims);
        }
    }

    if (_globalClaimsSweptMs.load(std::memory_order_relaxed) == tickMs)
        return;
    std::lock_guard<std::mutex> interruptLock(_interruptMutex);
    if (_kickBoard->ClaimsSweptMs == tickMs)
        return;
    _kickBoard->ClaimsSweptMs = tickMs;
    _globalClaimsSweptMs.store(tickMs, std::memory_order_relaxed);
    ReleaseExpiredClaims(_kickBoard->InterruptClaims);

    // The fault injector's one-shot book is bounded the same way.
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

uint8 BotRotationMgr::GetInterruptRank(Player const* bot) const
{
    BotBoardRef<BotKickBoard> const board = KickBoardOf(bot);
    auto const itr = board->InterruptRank.find(bot->GetGUID());
    return itr == board->InterruptRank.end() ? BOT_INTERRUPT_NO_RANK : itr->second;
}

void BotRotationMgr::RefreshInterruptRanks(Player* bot)
{
    BotRotationState& state = StateFor(bot);
    Group* const group = bot->GetGroup();
    if (!group)
    {
        // Only a member's refresh writes a rank: a bot that has been erased since it left its group holds none.
        if (state.InterruptRankMayHold)
        {
            BotBoardRef<BotKickBoard> const board = KickBoardOf(bot);
            board->InterruptRank.erase(bot->GetGUID());
            if (board.Controlled())
            {
                std::lock_guard<std::mutex> interruptLock(_interruptMutex);
                _kickBoard->InterruptRank.erase(bot->GetGUID());
            }
            state.InterruptRankMayHold = false;
        }
        return;
    }
    state.InterruptRankMayHold = true;

    // The schedule is a property of a driven run, and only ever a PvE one: a
    // battleground is never the family's `pve_order`, so its members keep the
    // window.
    bool const inRun = !bot->InBattleground() && sBotDungeonMgr->IsDrivingRun(bot);

    // Every member of a party ticks in the same map update: the first member's refresh of a world tick writes the
    // party's ranks, and a member with the same run state in the same tick would write the same ones.
    uint32 const tickMs = GameTime::GetGameTimeMS();
    {
        BotBoardRef<BotKickBoard> const board = KickBoardOf(bot);
        std::pair<uint32, bool>& stamp = board->RankRefreshed[group->GetGUID()];
        if (stamp.first == tickMs && stamp.second == inRun)
            return;
        if (board->RankRefreshed.size() > 4096)
            board->RankRefreshed.clear();
        else
            stamp = { tickMs, inRun };
    }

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

    // The ranks are cross-bot (this bot's tick writes its party members' entries), so
    // the writes below hold the kick board's lock - only after the rotation lookups above, which do not.
    BotBoardRef<BotKickBoard> const board = KickBoardOf(bot);
    std::map<ObjectGuid, uint8>& interruptRank = board->InterruptRank;
    if (!inRun)
    {
        for (Player* const member : members)
            interruptRank.erase(member->GetGUID());
        interruptRank.erase(bot->GetGUID());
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
        interruptRank[capable[i]] = uint8(i);
        ranked.insert(capable[i]);
    }

    for (Player* const member : members)
        if (!ranked.count(member->GetGUID()))
            interruptRank[member->GetGUID()] = BOT_INTERRUPT_NO_RANK;
}

void BotRotationMgr::ClearBotRotation(ObjectGuid guid)
{
    std::unique_lock<std::shared_mutex> storedLock(_storedMutex);
    _storedRotation.erase(guid);
    _resolveGeneration.fetch_add(1, std::memory_order_release);
}

// --- strategies -----------------------------------------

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
        _resolveGeneration.fetch_add(1, std::memory_order_release);
    }
    SaveBotRotation(entry->Guid, GetStoredBotRotation(entry->Guid), strategy);

    BotEvent("Combat", "rotation", "strategy_set").Guid(entry->Guid).By("gm").Str("what", "strategy").Str("strategy", strategy)
        .Str("effective", strategy.empty() ? _defaultStrategy : strategy).Emit();
    return true;
}

bool BotRotationMgr::RunsOutOfMeleeRotation(Player* bot) const
{
    // The spec row's own directive first (a tank spec file's `out_of_melee_rotation 1`: a tank out of melee reach of a
    // Shadowy Attendant shooting its healer runs a rotation step even where the policy row says 0), from the strategy whose rotation the bot plays; else the policy row.
    BotRotationState::ResolvedRotation const& resolved = ResolveRotationCached(bot, StateFor(bot));
    uint32 const spec = resolved.Spec;
    BotStrategy const* const owner = resolved.Program ? resolved.Owner : nullptr;
    if (spec && owner)
    {
        auto const bySpec = owner->OutOfMeleeRotationBySpec.find(spec);
        if (bySpec != owner->OutOfMeleeRotationBySpec.end())
            return bySpec->second;
    }
    BotStrategy const* strategy = ResolveStrategy(bot);
    return strategy && strategy->Policy.OutOfMeleeRotation;
}

Optional<bool> BotRotationMgr::StrategyRangedPosture(Player* bot) const
{
    BotRotationState::ResolvedRotation const& resolved = ResolveRotationCached(bot, StateFor(bot));
    if (!resolved.Ranged)
        return {};
    // `posture_from <spell>` - the posture applies once the bot knows the spell (a Mistweaver's
    // `posture melee` from Ancient Teachings 388023); before that the row has no posture.
    if (resolved.PostureFrom && !bot->HasSpell(resolved.PostureFrom))
        return {};
    // `melee_while_aura <spell>` - the bot fights in melee while it carries the aura (a Devourer in Void Metamorphosis,
    // whose slashes strike around it) and its victim is within MELEE_WHILE_AURA_REACH_YD. A victim farther out (an add
    // across the room) is approached in the row's ranged posture: the encounter's ranged stand walks the bot to it, where
    // the melee chase beyond that reach left the bot standing.
    constexpr float MELEE_WHILE_AURA_REACH_YD = 40.0f;
    if (*resolved.Ranged && resolved.MeleeWhileAura && bot->HasAura(resolved.MeleeWhileAura))
    {
        Unit const* const victim = bot->GetVictim();
        if (!victim || victim->GetMap() != bot->GetMap() || bot->GetExactDist2d(victim) <= MELEE_WHILE_AURA_REACH_YD)
            return false;
    }
    return *resolved.Ranged;
}

bool BotRotationMgr::KeepsMeleeInBossEncounter(Player* bot) const
{
    BotRotationState::ResolvedRotation const& resolved = ResolveRotationCached(bot, StateFor(bot));
    uint32 const spec = resolved.Spec;
    BotStrategy const* const owner = resolved.Program ? resolved.Owner : nullptr;
    if (!owner)
        return false;
    auto const itr = owner->BossMeleeFromBySpec.find(spec);
    return itr != owner->BossMeleeFromBySpec.end() && bot->HasSpell(itr->second);
}

void BotRotationMgr::TrackOutOfMelee(Player* bot, Unit* victim, uint32 now)
{
    // Out of a fight with no book open there is nothing to report or forget, whatever the bot's role: the role
    // lookup is skipped.
    if ((!victim || !bot->IsInCombat()) && !StateFor(bot).Melee)
        return;

    // Only the party's tank: it is the member whose role is to be in reach, so
    // "how much of the fight did it spend out of melee" is a property of its
    // tanking, not of every bot's movement.
    if (!sBotLfgMgr->IsPartyTank(bot))
        return;

    // The out-of-melee re-statement, and the interval the account is written on.
    constexpr uint32 MELEE_POSTURE_RELOG_MS = 10000;

    // The book is this bot's own state, on its `BotAI`.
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
    // by `ResolveRotation` and the load-time heal guard, so the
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
    // means. A strategy that compiles only some specs leaves a bot on a spec it does
    // not cover with the config-default strategy's rotation instead of standing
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
    if (BotRotationState const* const state = bot && specId ? FindState(bot) : nullptr; state && state->Resolved.Spec == specId
        && state->Resolved.IsOf(bot, _resolveGeneration.load(std::memory_order_acquire)))
    {
        if (owner)
            *owner = state->Resolved.Owner;
        return state->Resolved.Program;
    }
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
            if (eff->GetId() != heal && BotQuestMgr::IsSitAura(eff))
                sitAuras.push_back(eff->GetId());
        for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_OBS_MOD_POWER))
            if (eff->GetMiscValue() == POWER_MANA && BotQuestMgr::IsSitAura(eff))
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

        // The band is tested on the spell's own range (a utility spell's long reach stays out); the answer is the
        // reach the bot's modifiers give it (a +30% range passive makes a 40 yd shot reach 52 yd).
        float const baseRange = info->GetMaxRange(false, nullptr);
        float const range = info->GetMaxRange(false, bot);
        if (baseRange <= minRange || baseRange > maxRange || range <= best)
            continue;

        best = range;
        spellId = id;
    }

    return best;
}

float BotRotationMgr::HealRange(Player* bot, uint32* spellId) const
{
    float const fallback = sBotConfig->Heal.Range;
    if (spellId)
        *spellId = 0;
    if (!bot)
        return fallback;

    BotRotationState& state = StateFor(bot);
    uint32 const spec = GetRotationSpec(bot);
    uint64 const key = (uint64(bot->GetLevel()) << 32) | uint64(spec) | (uint64(1) << 63);
    uint32 const now = getMSTime();
    if (state.Heal.Key == key && now < state.Heal.NextMs)
    {
        if (spellId)
            *spellId = state.Heal.SpellId;
        return state.Heal.Range > 0.0f ? state.Heal.Range : fallback;
    }

    struct Reach { float Range; uint32 Spell; };
    std::vector<Reach> reaches;
    if (BotRotationDsl::Program const* const program = ResolveRotationProgram(bot, spec))
        for (BotRotationDsl::Rule const& rule : program->Rules())
        {
            BotRotationDsl::Action const& action = rule.Action;
            if (action.Kind != BotRotationDsl::ActionKind::Cast && action.Kind != BotRotationDsl::ActionKind::CastAt)
                continue;
            switch (action.Target)
            {
                case BotRotationDsl::TargetKind::PartyMember:
                case BotRotationDsl::TargetKind::LowestAlly:
                case BotRotationDsl::TargetKind::GroupTank:
                case BotRotationDsl::TargetKind::PointerGate:
                    break;
                default:
                    continue;
            }
            uint32 const id = action.SpellId;
            if (!id || !bot->HasSpell(id))
                continue;
            SpellInfo const* const info = sSpellMgr->GetSpellInfo(id, DIFFICULTY_NONE);
            if (!info || !IsHealSpell(info))
                continue;
            float const range = info->GetMaxRange(true, bot);
            if (range <= 0.0f)
                continue;
            reaches.push_back({ range, id });
        }

    float range = 0.0f;
    uint32 spell = 0;
    if (!reaches.empty())
    {
        // Longest first: the entry at n/2 is a range more than half of the heal rules reach.
        std::stable_sort(reaches.begin(), reaches.end(), [](Reach const& a, Reach const& b) { return a.Range > b.Range; });
        Reach const& majority = reaches[reaches.size() / 2];
        range = majority.Range;
        spell = majority.Spell;
    }

    bool const changed = state.Heal.Key != key || std::fabs(state.Heal.Range - range) > 0.01f || state.Heal.SpellId != spell;
    state.Heal.Key = key;
    state.Heal.NextMs = now + BOT_HEAL_REACH_REFRESH_MS;
    state.Heal.Range = range;
    state.Heal.SpellId = spell;
    if (changed && FindState(bot) && IsPartyHealer(bot))
        BotEvent("Combat", "heal", "reach").Bot(bot).UInt("spec", spec).Real("range", range > 0.0f ? range : fallback)
            .UInt("spell", spell).UInt("heal_rules", uint32(reaches.size()))
            .Real("longest", reaches.empty() ? 0.0f : reaches.front().Range)
            .Real("shortest", reaches.empty() ? 0.0f : reaches.back().Range).Bool("fallback", range <= 0.0f).Emit();

    if (spellId)
        *spellId = spell;
    return range > 0.0f ? range : fallback;
}

uint32 BotRotationMgr::GetRotationSpec(Player* bot) const
{
    if (!bot)
        return 0;

    if (BotRotationState* const state = FindState(bot))
        return ResolveRotationCached(bot, *state).Spec;
    return SelectRotationSpec(bot->GetGUID(), bot->GetClass(), bot->GetLevel(), uint32(bot->GetPrimarySpecialization()));
}

bool BotRotationState::ResolvedRotation::IsOf(Player const* bot, uint32 generation) const
{
    return Generation == generation && Class == bot->GetClass() && Level == bot->GetLevel() && PrimarySpec == uint32(bot->GetPrimarySpecialization());
}

BotRotationState::ResolvedRotation const& BotRotationMgr::ResolveRotationCached(Player* bot, BotRotationState& state) const
{
    BotRotationState::ResolvedRotation& resolved = state.Resolved;
    uint32 const generation = _resolveGeneration.load(std::memory_order_acquire);
    if (resolved.IsOf(bot, generation))
        return resolved;

    uint32 const primarySpec = uint32(bot->GetPrimarySpecialization());
    resolved.Generation = 0;        // it answers nobody until it is whole
    resolved.Class = bot->GetClass();
    resolved.Level = bot->GetLevel();
    resolved.PrimarySpec = primarySpec;
    resolved.Spec = SelectRotationSpec(bot->GetGUID(), resolved.Class, resolved.Level, primarySpec);
    resolved.Strategy = ResolveStrategy(bot);
    resolved.Owner = nullptr;
    resolved.Program = resolved.Spec ? ResolveRotationProgram(bot, resolved.Spec, &resolved.Owner) : nullptr;
    resolved.Ranged.reset();
    resolved.PostureFrom = 0;
    resolved.MeleeWhileAura = 0;
    if (BotStrategy const* const owner = resolved.Program ? resolved.Owner : nullptr)
    {
        auto const spellOf = [&resolved](std::map<uint32, uint32> const& bySpec)
        {
            auto const itr = bySpec.find(resolved.Spec);
            return itr == bySpec.end() ? 0 : itr->second;
        };
        if (auto const itr = owner->RangedPostureBySpec.find(resolved.Spec); itr != owner->RangedPostureBySpec.end())
            resolved.Ranged = itr->second;
        resolved.PostureFrom = spellOf(owner->PostureFromBySpec);
        resolved.MeleeWhileAura = spellOf(owner->MeleeWhileAuraBySpec);
    }
    resolved.Generation = generation;
    return resolved;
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
        _resolveGeneration.fetch_add(1, std::memory_order_release);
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

    ApplyStoredRotation(guid, CharacterDatabase.Query(stmt));
}

QueryCallback BotRotationMgr::ReadBotRotation(ObjectGuid guid)
{
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_BOT_ROTATION);
    stmt->setUInt64(0, guid.GetCounter());

    // An override set while the read is on its way is newer than the row.
    auto const inMemory = [this, guid]
    {
        std::shared_lock<std::shared_mutex> storedLock(_storedMutex);
        auto const rotation = _storedRotation.find(guid);
        auto const strategy = _storedStrategy.find(guid);
        return std::pair(rotation == _storedRotation.end() ? 0u : rotation->second, strategy == _storedStrategy.end() ? std::string() : strategy->second);
    };
    return BotDb::Query(stmt).WithPreparedCallback([this, guid, inMemory, asked = inMemory()](PreparedQueryResult result)
    {
        if (inMemory() == asked)
            ApplyStoredRotation(guid, std::move(result));
    });
}

void BotRotationMgr::ApplyStoredRotation(ObjectGuid guid, PreparedQueryResult result)
{
    if (result)
    {
        std::unique_lock<std::shared_mutex> storedLock(_storedMutex);
        _storedRotation[guid] = (*result)[0].GetUInt32();
        // The strategy override lives in the same row: the
        // operator's "play this bot differently" is one decision, not two.
        std::string strategy = (*result)[1].GetString();
        if (!strategy.empty() && _strategies.find(strategy) == _strategies.end())
        {
            BotEvent("Combat", "spec", "strategy_override").Guid(guid).Str("what", "unknown").Str("strategy", strategy).Emit();
            strategy.clear();
        }
        _storedStrategy[guid] = strategy;
        _resolveGeneration.fetch_add(1, std::memory_order_release);
        if (!strategy.empty())
            BotEvent("Combat", "spec", "strategy_override").Guid(guid).Str("what", "login").Str("strategy", strategy).Emit();
        return;
    }

    std::unique_lock<std::shared_mutex> storedLock(_storedMutex);
    _storedRotation[guid] = 0;
    _storedStrategy[guid].clear();
    _resolveGeneration.fetch_add(1, std::memory_order_release);
}

void BotRotationMgr::SaveBotRotation(ObjectGuid guid, uint32 specId, std::string const& strategy)
{
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_REP_CHARACTER_BOT_ROTATION);
    stmt->setUInt64(0, guid.GetCounter());
    stmt->setUInt32(1, specId);
    stmt->setString(2, strategy);
    BotDb::Execute(stmt);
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
    // A bot a stage file seated apart from its specialization (`finder_role`) keeps its spec and rotation
    // (`BotLfgMgr::ApplyQueuedRoleSpec`) and plays that spec as a player who queues off-role does: a
    // healer specialization seated as damage still heals the party, so the specialization decides.
    uint8 const role = sBotLfgMgr->GetStagedFinderRole(bot->GetGUID()) ? uint8(0) : sBotLfgMgr->GetRole(bot);
    if (role)
        return (role & lfg::PLAYER_ROLE_HEALER) != 0;

    uint32 const spec = uint32(bot->GetPrimarySpecialization());
    ChrSpecializationEntry const* const entry = sChrSpecializationStore.LookupEntry(spec);
    return entry && entry->Role == uint8(ChrSpecializationRole::Healer);
}

namespace
{

    // A real hostile search at the rule's own radius: the nearest attackable unit in combat and in sight that does not
    // carry the bot's own \a aura, so a melee spell's pick is the one in reach (a unit at the radius' edge fails the
    // cast's own range and the rule falls through). The id filter is the family's `enemy_without_my_aura(id, range)`; a unit below
    // \a minHealthPct is passed over: a damage over time on it would not run its time.
    Unit* FindEnemyWithoutAura(Player* bot, uint32 aura, float range, float minHealthPct)
    {
        std::vector<Unit*> units;
        EnemyCountCheck check{ bot, bot, range };
        Trinity::UnitListSearcher searcher(bot, units, check);
        Cell::VisitGridObjects(bot, searcher, range);

        Unit* nearest = nullptr;
        float nearestDistance = 0.0f;
        for (Unit* unit : units)
            if (unit->IsInCombat() && BotTurnMemo::MayAttack(bot, unit) && !unit->HasAura(aura, bot->GetGUID()) && unit->GetHealthPct() >= minHealthPct)
                if (float const distance = bot->GetDistance(unit); (!nearest || distance < nearestDistance) && bot->IsWithinLOSInMap(unit))
                {
                    nearest = unit;
                    nearestDistance = distance;
                }
        return nearest;
    }

    Unit* FindBossMissingMyAura(Player* bot, uint32 aura, int32 refreshMs)
    {
        float const range = 40.0f;
        std::vector<Unit*> units;
        EnemyCountCheck check{ bot, bot, range };
        Trinity::UnitListSearcher searcher(bot, units, check);
        Cell::VisitGridObjects(bot, searcher, range);

        Unit* best = nullptr;
        int32 bestLeft = 0;
        for (Unit* unit : units)
        {
            if (!BotTurnMemo::MayAttack(bot, unit) || !bot->IsInCombatWith(unit))
                continue;
            if (uint64(unit->GetMaxHealth()) < uint64(bot->GetMaxHealth()) * 20)
                continue;
            // A boss-sized enemy still at full health is not yet in the fight; the bot's own target rule opens on it.
            if (unit->GetHealth() >= unit->GetMaxHealth())
                continue;
            Aura const* own = OwnTargetAura(unit, aura, bot->GetGUID());
            int32 const left = own ? (own->GetDuration() < 0 ? std::numeric_limits<int32>::max() : own->GetDuration()) : 0;
            if (left > refreshMs)
                continue;
            if (!best || left < bestLeft)
            {
                best = unit;
                bestLeft = left;
            }
        }
        return best;
    }

    // The nearest ENEMY player who can fill the healer role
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
            if (!player || !player->IsAlive() || !BotTurnMemo::MayAttack(bot, player))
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

    // The party's dead in the bot's resurrect reach, filtered by
    // \a mapId (0 = any); \a priority orders the pick tank -> healer -> the rest (the family's own
    // `dead_member_priority`).
    Player* FindDeadMember(Player* bot, uint32 mapId, bool priority)
    {
        Group* const group = bot->GetGroup();
        if (!group)
            return nullptr;

        float const reach = sBotRotationMgr->ResurrectRange(bot, bot->IsInCombat());
        Player* first = nullptr;
        Player* firstTank = nullptr;
        Player* firstHealer = nullptr;
        std::string deadList;
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || member == bot || member->IsAlive() || member->GetMap() != bot->GetMap())
                continue;
            if (!bot->IsWithinDistInMap(member, reach))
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
        if (picked && sBotConfig->Rotation.Debug)
            BotEvent("Combat", "rotation", "resurrect").Bot(bot).Str("what", "dead_member_priority").Str("picked", picked->GetName())
                .Str("tank", firstTank ? firstTank->GetName() : "-").Str("healer", firstHealer ? firstHealer->GetName() : "-")
                .Str("first", first ? first->GetName() : "-").Str("dead_in_reach", deadList).Emit();
        return picked;
    }
}

Unit* BotRotationMgr::ThickOfPack(Player* bot, float radius, float range, int64& here, int64& there) const
{
    int64 centres = 0;
    Unit* const centre = BotRotationDsl::FindEnemyCluster(bot, radius, range, false, centres);
    here = there = 0;
    // An area strikes a creature whose body reaches into it (`WorldObjectSpellAreaTargetCheck`).
    for (Unit const* const unit : BotRotationDsl::FightingEnemiesWithin(bot, range + radius))
    {
        here += unit->IsInRange2d(bot, 0.0f, radius);
        there += centre && unit->IsInRange2d(centre, 0.0f, radius);
    }
    return centre;
}
