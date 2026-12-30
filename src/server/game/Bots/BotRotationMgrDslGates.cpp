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

// BotRotationMgr: the evaluator of the rotation DSL, its gates and what they read of the bot, its group and its enemies.

#include "BotGuideWalkOrders.h"
#include "BotRotationMgr.h"
#include "BotAI.h"
#include "BotBurstOrders.h"
#include "BotConfig.h"
#include "BotConsumables.h"
#include "BotDefensiveOrders.h"
#include "BotDispelPlanner.h"
#include "BotDotAura.h"
#include "BotEncounter.h"
#include "BotEncounterBoss.h"
#include "BotGatherCapacity.h"
#include "BotGatherKit.h"
#include "BotHazardMgr.h"
#include "BotHealPredict.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotLustOrders.h"
#include "BotManaBudget.h"
#include "BotPerf.h"
#include "BotPerfCount.h"
#include "BotPickUpRules.h"
#include "BotPrepOrders.h"
#include "BotPrePull.h"
#include "BotPullApproachOrders.h"
#include "BotPullChainOrders.h"
#include "BotQuestMgr.h"
#include "BotRotationMgrInternal.h"
#include "BotStandOpener.h"
#include "BotTankFacing.h"
#include "BotThreatPictures.h"
#include "BotTurnMemo.h"
#include "BotWayOrders.h"
#include "CellImpl.h"
#include "ChallengeModeRun.h"
#include "Creature.h"
#include "GameTime.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "InstanceScript.h"
#include "Item.h"
#include "Log.h"
#include "Map.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Pet.h"
#include "Player.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "ThreatManager.h"
#include "Timer.h"
#include "Util.h"
#include <algorithm>
#include <array>
#include <limits>
#include <mutex>
#include <unordered_set>

using namespace BotRotationDetail;

namespace BotRotationDsl
{
    std::unordered_set<uint32> DoNotDispelAuras;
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
} // namespace BotRotationDetail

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
        bool const bossLeft = BotGuideWalkOrders::NextBossOf(bot, distanceYd, bossEntry);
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

    // The pointer-selection scans whose bodies live further down (they need the
    // grid searcher's `EnemyCountCheck`), reached from the DSL evaluator's gate bodies above them.
    Unit* FindCastingEnemyHealer(Player* bot, float range);
    Unit* FindEnemyWithoutAura(Player* bot, uint32 aura, float range, float minHealthPct);
    Unit* FindBossMissingMyAura(Player* bot, uint32 aura, int32 refreshMs);
    Player* FindDeadMember(Player* bot, uint32 mapId, bool priority);
}

namespace BotRotationDsl
{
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
                case G_StanceDue:
                    return Value::Num(!node.Args.empty() && BotDefensiveOrders::WearsStance(bot, uint32(EvalNumber(*node.Args[0], ctx, element))) ? 1 : 0);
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
                case G_PullGather:          return Value::Num(BotPullChainOrders::PullGatherPhase(bot));
                case G_InterruptsShort:     return Value::Num(sBotRotationMgr->InterruptsShort(bot) ? 1 : 0);
                case G_StandMs:             return Value::Num(BotPullChainOrders::PullStandMs(bot));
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
