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
#include "BotLfgMgr.h"
#include "CellImpl.h"
#include "CharacterCache.h"
#include "CharacterDatabase.h"
#include "Config.h"
#include "DB2Stores.h"
#include "Group.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Item.h"
#include "LFG.h"
#include "Log.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "ThreatManager.h"
#include "Timer.h"
#include "Util.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>

namespace
{
    // How often the rotation is allowed to run per bot (Player::Update ticks far
    // more often). Fast enough to cast on every global cooldown, slow enough to
    // keep the grid scans cheap.
    constexpr uint32 ROTATION_INTERVAL_MS = 200;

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

    // Whether the victim is in the middle of a cast an interrupt could stop. This
    // is the same test the interrupt effect itself performs (Spell::
    // EffectInterruptCast): a spell in the CHANNELING state, or one still
    // PREPARING with a cast time, that its own attributes allow interrupting.
    bool IsCastingInterruptible(Unit* victim, Unit* bot)
    {
        for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_AUTOREPEAT_SPELL; ++i)
        {
            Spell* spell = victim->GetCurrentSpell(CurrentSpellTypes(i));
            if (!spell)
                continue;

            if ((spell->getState() == SPELL_STATE_CHANNELING
                || (spell->getState() == SPELL_STATE_PREPARING && spell->GetCastTime() > 0.0f))
                && spell->m_spellInfo->CanBeInterrupted(bot, victim))
                return true;
        }

        return false;
    }

    // Whether a spell puts health back: the direct-heal effect set
    // `BotRotationMgr::IsHealInFlightOn` tests, plus the heal-over-time aura a
    // HoT rung casts. Roadmap item 228's load-time guard reads it.
    bool IsHealingSpell(SpellInfo const* spellInfo)
    {
        return spellInfo->HasEffect(SPELL_EFFECT_HEAL)
            || spellInfo->HasEffect(SPELL_EFFECT_HEAL_PCT)
            || spellInfo->HasEffect(SPELL_EFFECT_HEAL_MAX_HEALTH)
            || spellInfo->HasEffect(SPELL_EFFECT_HEAL_MECHANICAL)
            || spellInfo->HasAura(SPELL_AURA_PERIODIC_HEAL);
    }

    // The target kinds a heal can land on: the two party selectors the engine
    {
    }

    // `GetRoleSpec` can seat as the party's healer without one casts nothing but
    // damage when it is seated, which is the holy-paladin failure the load-time
    // guard names.
    {
        {
            if (!spellInfo || !IsHealingSpell(spellInfo))
                continue;

                return true;
        }

        return false;
    }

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
            if (!IsHealingSpell(spell->m_spellInfo))
                continue;

            return spell;
        }

        return nullptr;
    }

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

    WeaponEnchants GetSpellWeaponEnchants(SpellInfo const* spellInfo)
    {
        WeaponEnchants enchants;

        {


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

    CharacterDatabasePreparedStatement* specStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ROTATION_SPEC);
    if (PreparedQueryResult specResult = CharacterDatabase.Query(specStmt))
    {
        do
        {
            Field* f = specResult->Fetch();
            _classDefaultSpec[f[0].GetUInt8()] = f[1].GetUInt32();
        } while (specResult->NextRow());
    }

    if (PreparedQueryResult strategyResult = CharacterDatabase.Query(strategyStmt))
    {
        do
        {
            Field* f = strategyResult->Fetch();
                continue;


        } while (strategyResult->NextRow());
    }

    // does not carry (the table is empty, a typo, an older data set) falls back to
    // the first strategy rather than leaving every bot without a ladder.
    std::string configured = sConfigMgr->GetStringDefault("Bot.Rotation.Strategy", "native");
    TrimLowerInPlace(configured);
    if (!configured.empty() && _strategies.find(configured) != _strategies.end())
        _defaultStrategy = configured;
    else if (!_strategyOrder.empty())
        _defaultStrategy = _strategyOrder.front();

    // One line per strategy: what the strategy is, and how much of it there is.
    // The policy is printed verbatim because it is what the two strategies are
    // A/B'd on, and the ladder sizes are what says a strategy is not a stub.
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

        TC_LOG_INFO("bots", "Bot rotation manager strategy '{}'{}: {} step(s) over {} spec(s) - {}",
            name, name == _defaultStrategy ? " (config default)" : "", rows, specs,
            DescribeStrategyPolicy(strategy.Policy));
    }

    uint32 ladderCount = 0;
    for (auto const& strategyEntry : _strategies)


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

    TC_LOG_INFO("bots", "Bot role -> spec map (class: role->spec): {}", roleMap);

    // Roadmap item 228: a spec `GetRoleSpec` can seat as the party's healer but
    // whose ladder carries no heal rung is a healer that does nothing. The live
    for (uint32 charClass = 1; charClass < MAX_CLASSES; ++charClass)
    {
        uint32 const specId = GetRoleSpec(uint8(charClass), uint8(lfg::PLAYER_ROLE_HEALER));
        if (!specId)
            continue;

        BotStrategy const* const owner = FindLadderStrategy(specId);
        if (!owner)
            continue;

        auto const ladder = owner->StepsBySpec.find(specId);
            continue;

        TC_LOG_WARN("bots", "Bot rotation: healer spec '{}' (class {}, spec {}) is seatable as the party's healer but its '{}' ladder ({} step(s)) has no heal rung - a run it heals takes damage unhealed",
            GetSpecName(specId), charClass, specId, owner->Name,
            ladder == owner->StepsBySpec.end() ? 0 : uint32(ladder->second.size()));
    }
}

void BotRotationMgr::StopBot(ObjectGuid guid)
{
    _nextActionMs.erase(guid);
    _skipLogLevel.erase(guid);
    _skipLogged.erase(guid);
    _meleePosture.erase(guid);
    _healLog.erase(guid);
    _resurrectSpells.erase(guid);
    _lastSwapCastId.erase(guid);
    _nextSwapMs.erase(guid);
}

void BotRotationMgr::ClearBotRotation(ObjectGuid guid)
{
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

}

BotStrategy const* BotRotationMgr::ResolveStrategy(Player* bot) const
{
    if (bot)
    {
        auto stored = _storedStrategy.find(bot->GetGUID());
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

std::string BotRotationMgr::GetStrategyName(Player* bot) const
{
    BotStrategy const* strategy = ResolveStrategy(bot);
    return strategy ? strategy->Name : "none";
}

std::vector<std::string> BotRotationMgr::GetStrategyNames() const
{
    return _strategyOrder;
}

std::string const& BotRotationMgr::GetStoredBotStrategy(ObjectGuid guid) const
{
    static std::string const none;
    auto itr = _storedStrategy.find(guid);
    return itr == _storedStrategy.end() ? none : itr->second;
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

    // A strategy with no ladder for the spec the bot plays would trade a working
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
                                 : GetRotationSpecForClass(entry->Guid, charClass, level);
        if (!spec || !strategyItr->second.HasSpec(spec))
        {
            error = Trinity::StringFormat(
                "Strategy '{}' compiles no ladder for '{}'s rotation '{}' (class {}, level {}): it would leave the bot auto-attacking only.",
                strategy, entry->Name, GetSpecName(spec), uint32(charClass), uint32(level));
            return false;
        }
    }

    _storedStrategy[entry->Guid] = strategy;
    SaveBotRotation(entry->Guid, GetStoredBotRotation(entry->Guid), strategy);

    TC_LOG_INFO("bots", "Bot '{}' strategy set to '{}'", entry->Name,
        strategy.empty() ? Trinity::StringFormat("{} (the config default)", _defaultStrategy) : strategy);
    return true;
}

bool BotRotationMgr::RunsOutOfMeleeLadder(Player* bot) const
{
    BotStrategy const* strategy = ResolveStrategy(bot);
    return strategy && strategy->Policy.OutOfMeleeLadder;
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

    ObjectGuid const guid = bot->GetGUID();
    auto itr = _meleePosture.find(guid);

    // No victim (or out of combat): the fight is over. Report the book once, then
    // forget it, so the next fight starts from zero and the A/B gets one line per
    // fight rather than a running total it cannot attribute.
    if (!victim || !bot->IsInCombat())
    {
        if (itr == _meleePosture.end())
            return;

        MeleePosture const& posture = itr->second;
        if (posture.LastMs && posture.CombatMs)
            TC_LOG_INFO("bots", "Bot '{}' [{}] was out of melee for {:.1f} s of {:.1f} s in combat ({} close(s) on '{}')",
                bot->GetName(), GetStrategyName(bot), posture.OutMs / 1000.0f, posture.CombatMs / 1000.0f,
                posture.Closes, posture.EnemyName.empty() ? "the enemy" : posture.EnemyName);

        _meleePosture.erase(itr);
        return;
    }

    if (itr == _meleePosture.end() || itr->second.Enemy != victim->GetGUID())
    {
        // A fresh fight: flush the previous book first (a pull that ends by
        // switching target, not by leaving combat).
        if (itr != _meleePosture.end())
        {
            MeleePosture const& previous = itr->second;
            if (previous.LastMs && previous.CombatMs)
                TC_LOG_INFO("bots", "Bot '{}' [{}] was out of melee for {:.1f} s of {:.1f} s in combat ({} close(s) on '{}')",
                    bot->GetName(), GetStrategyName(bot), previous.OutMs / 1000.0f, previous.CombatMs / 1000.0f,
                    previous.Closes, previous.EnemyName.empty() ? "the enemy" : previous.EnemyName);
            itr->second = MeleePosture{};
        }
        else
            itr = _meleePosture.emplace(guid, MeleePosture{}).first;

        itr->second.Enemy = victim->GetGUID();
        itr->second.EnemyName = victim->GetName();
        itr->second.LastMs = now;
        itr->second.WasOut = false;
    }

    MeleePosture& posture = itr->second;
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
        TC_LOG_INFO("bots", "Bot '{}' [{}] closed on '{}' (entry {}): out of melee for {:.1f} s of this fight's {:.1f} s",
            bot->GetName(), GetStrategyName(bot), victim->GetName(), victim->GetEntry(),
            posture.OutMs / 1000.0f, posture.CombatMs / 1000.0f);
        posture.LastLogMs = now;
    }
    else if (out && (!posture.WasOut || getMSTimeDiff(posture.LastLogMs, now) >= MELEE_POSTURE_RELOG_MS))
    {
        posture.LastLogMs = now;
        TC_LOG_INFO("bots", "Bot '{}' [{}] is out of melee with '{}' (entry {}): {:.1f} yd, {:.1f} s of this fight's {:.1f} s",
            bot->GetName(), GetStrategyName(bot), victim->GetName(), victim->GetEntry(),
            bot->GetDistance(victim), posture.OutMs / 1000.0f, posture.CombatMs / 1000.0f);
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
    // The strategy the bot would play comes first: a spec it compiles no ladder
    // for is not covered even when another strategy compiles one (that bot would
    // fall back to the default strategy's ladder, see `ResolveLadder`).
    auto def = _strategies.find(_defaultStrategy);
    if (def != _strategies.end() && def->second.HasSpec(specId))
        return true;

    return AnyStrategyHasSpec(specId);
}

BotStrategy const* BotRotationMgr::FindLadderStrategy(uint32 specId) const
{
    // Which ladder a bot that follows the config default plays: the default
    // strategy's when it compiles the spec, else any strategy that does. Shared
    // by `ResolveLadder` and the load-time heal guard (roadmap item 228), so the
    // guard can never disagree with the engine about *which* ladder a spec the
    // finder can seat as a healer would actually play.
    auto def = _strategies.find(_defaultStrategy);
    if (def != _strategies.end() && def->second.HasSpec(specId))
        return &def->second;

    for (auto const& strategyEntry : _strategies)
        if (strategyEntry.second.HasSpec(specId))
            return &strategyEntry.second;

    return nullptr;
}

std::vector<BotRotationStep> const* BotRotationMgr::ResolveLadder(Player* bot, uint32 specId) const
{
    // The bot's strategy's own ladder first: that is what "play this strategy"
    // means. `VoidSparkStrategy` only compiles the tank specs (the ladder is the
    // tank port), so a bot that is not the tank - or a spec the port does not
    // cover - keeps the config-default strategy's ladder instead of standing
    // still. A strategy that could silently empty a bot's rotation would be worse
    // than one that plays the default for a spec it does not own.
    if (BotStrategy const* strategy = ResolveStrategy(bot))
        if (strategy->HasSpec(specId))
            return &strategy->StepsBySpec.find(specId)->second;

    if (BotStrategy const* fallback = FindLadderStrategy(specId))
        return &fallback->StepsBySpec.find(specId)->second;

    return nullptr;
}

uint32 BotRotationMgr::GetRotationSpec(Player* bot) const
{
    if (!bot)
        return 0;

    // Before specializations unlock (level 10) the bot uses its class baseline
    // rotation: the auto-learned class abilities plus any low-level spells the
    // class's initial specialization ships. This supersedes both the real spec
    // (the initial one usually has no compiled list) and the class default
    // (which is a max-level rotation whose steps are all level-gated).
    if (bot->GetLevel() < BASELINE_MAX_LEVEL)
    {
        uint32 const baseline = GetBaselineSpec(bot->GetClass());
        if (HasRotationForSpec(baseline))
            return baseline;
    }

    auto stored = _storedRotation.find(bot->GetGUID());
    if (stored != _storedRotation.end() && stored->second)
        return stored->second;

    uint32 const primary = uint32(bot->GetPrimarySpecialization());
    if (HasRotationForSpec(primary))
        return primary;

    auto def = _classDefaultSpec.find(bot->GetClass());
    if (def != _classDefaultSpec.end() && HasRotationForSpec(def->second))
        return def->second;

    return 0;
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
    auto itr = _storedRotation.find(guid);
    return itr == _storedRotation.end() ? 0 : itr->second;
}

uint32 BotRotationMgr::GetRotationSpecForClass(ObjectGuid guid, uint8 charClass, uint8 level) const
{
    // Offline bots have no live Player; the character cache still carries the
    // level, so the baseline selection can be reported consistently.
    if (level && level < BASELINE_MAX_LEVEL)
    {
        uint32 const baseline = GetBaselineSpec(charClass);
        if (HasRotationForSpec(baseline))
            return baseline;
    }

    uint32 const stored = GetStoredBotRotation(guid);
    if (stored && HasRotationForSpec(stored))
        return stored;

    auto def = _classDefaultSpec.find(charClass);
    if (def != _classDefaultSpec.end() && HasRotationForSpec(def->second))
        return def->second;

    return 0;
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

void BotRotationMgr::LearnRotationSpells(Player* bot, uint32 specId)
{
    if (!sConfigMgr->GetBoolDefault("Bot.Rotation.LearnSpells", true))
        return;

    std::vector<BotRotationStep> const* steps = ResolveLadder(bot, specId);
    if (steps && !steps->empty())
        EnsureSpellsKnown(bot, *steps);
}

uint32 BotRotationMgr::ApplyRoleSpec(Player* bot, uint8 lfgRole)
{
    if (!bot || !lfgRole)
        return 0;

    // Specializations do not exist before level 10, and the class baseline
    // rotation is the pre-spec path: leave both alone (the core's own
    // `InitTalentForLevel` resets the spec below `MIN_SPECIALIZATION_LEVEL`
    // anyway).
    if (bot->GetLevel() < BASELINE_MAX_LEVEL)
        return 0;

    uint32 const specId = GetRoleSpec(bot->GetClass(), lfgRole);
    if (!specId)
        return 0;

    uint32 const current = uint32(bot->GetPrimarySpecialization());

    switch (TakeSpecialization(bot, specId))
    {
        case BotSpecTake::Took:
            TC_LOG_INFO("bots", "Bot '{}' (level {}, class {}) took specialization '{}' for its LFG role; primary specialization {} -> {}.",
                bot->GetName(), bot->GetLevel(), uint32(bot->GetClass()), GetSpecName(specId), GetSpecName(current), GetSpecName(specId));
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
            if (_skipLogged[guid].insert(0xF0000010u).second)
                TC_LOG_INFO("bots", "Bot '{}' keeps its pinned rotation '{}' (spec stays '{}'); the LFG role '{}' does not respec it.",
                    bot->GetName(), GetSpecName(GetStoredBotRotation(guid)), GetSpecName(current), GetSpecName(specId));
            return current == specId ? specId : 0;
        }

        // A respec is not done mid-fight (the core refuses a talent change in combat
        // for the same reason). The caller re-checks every tick, so a role picked
        // during a fight is applied as soon as it ends.
        case BotSpecTake::InCombat:
        {
            // One line per (bot, level): the assignment is retried every tick.
            ObjectGuid const guid = bot->GetGUID();
            if (_skipLogged[guid].insert(0xF0000011u).second)
                TC_LOG_DEBUG("bots", "Bot '{}' defers its LFG role's specialization '{}' until it leaves combat.",
                    bot->GetName(), GetSpecName(specId));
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
    // asked for, so only the rotation's spells are re-taught (a level-up
    // un-gates steps, a new rotation list may have been loaded).
    if (uint32(bot->GetPrimarySpecialization()) == specId)
    {
        LearnRotationSpells(bot, specId);
        return BotSpecTake::Already;
    }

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

    // ... and its rotation's spells *before* the rotation for that spec is
    // selected, so the list that gets picked is one the bot can cast. Passives
    // among the steps are proc providers and are learned all the same.
    LearnRotationSpells(bot, specId);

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

    _storedRotation[entry->Guid] = specId;
    auto storedStrategy = _storedStrategy.find(entry->Guid);
    SaveBotRotation(entry->Guid, specId, storedStrategy == _storedStrategy.end() ? std::string() : storedStrategy->second);

    TC_LOG_INFO("bots", "Bot '{}' rotation set to '{}'", entry->Name, GetSpecName(specId));
    return true;
}

void BotRotationMgr::LoadBotRotation(ObjectGuid guid)
{
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHARACTER_BOT_ROTATION);
    stmt->setUInt64(0, guid.GetCounter());

    if (PreparedQueryResult result = CharacterDatabase.Query(stmt))
    {
        _storedRotation[guid] = (*result)[0].GetUInt32();
        // The strategy override lives in the same row (roadmap item 221): the
        // operator's "play this bot differently" is one decision, not two.
        std::string strategy = (*result)[1].GetString();
        if (!strategy.empty() && _strategies.find(strategy) == _strategies.end())
        {
                guid.ToString(), strategy);
            strategy.clear();
        }
        _storedStrategy[guid] = strategy;
        if (!strategy.empty())
            TC_LOG_INFO("bots", "Bot {} logs in on strategy '{}' (per-bot override)", guid.ToString(), strategy);
        return;
    }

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

    // The finder's role for *this* run comes first: it is what the fill decided,
    // and the spec follows it (a separated roadmap item). The specialization is
    // the ground truth for a bot nobody queued - an all-bot party, a solo run.
    if (sBotLfgMgr->GetRole(bot->GetGUID()) & lfg::PLAYER_ROLE_HEALER)
        return true;

    uint32 const spec = uint32(bot->GetPrimarySpecialization());
    ChrSpecializationEntry const* const entry = sChrSpecializationStore.LookupEntry(spec);
    return entry && entry->Role == uint8(ChrSpecializationRole::Healer);
}

{
    HealPick pick;

    Group* const group = bot->GetGroup();
    if (!group)
    {
        pick.Reason = "it is not in a party";
        return pick;
    }

    float const range = sConfigMgr->GetFloatDefault("Bot.Heal.Range", BOT_HEAL_RANGE);
    // says so.

    float bestPct = 101.0f;
    bool bestIsTank = false;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member->GetMap() != bot->GetMap() || !member->IsAlive())
            continue;

        if (member->GetHealthPct() >= band)
        {
            healthy = true;
            continue;
        }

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

        ++pick.Candidates;

        // Tank first, then the lowest health. The tank wins whenever it is below
        // the band at all: it is the unit the pull is being held against, and the
        // rest of the ladder reaches the next member on the following global
        // cooldown.
        bool const tank = sBotLfgMgr->IsPartyTank(member);
        if (!pick.Target || (tank && !bestIsTank) || (tank == bestIsTank && member->GetHealthPct() < bestPct))
        {
            pick.Target = member;
            pick.Why = tank ? "it is the party's tank" : "it is the lowest-health member";
            bestIsTank = tank;
            bestPct = member->GetHealthPct();
        }
    }

    if (!pick.Target)
        pick.Reason = healthy ? "nobody in the party is below its band"
            : inFlight ? "a heal is already in flight on every hurt member"
            : outOfRange ? "every hurt member is out of range"
            : "there is nobody else in the party on this map";

    return pick;
}

{

    {
            continue;

            continue;

    }

}

Unit* BotRotationMgr::ResolvePeelTarget(Player* bot) const
{
    // Voidspark's `untaunted_enemy()`: an enemy that is on a party member and
    // that this bot neither holds by threat nor is the victim of. The interval
    // order is its own - a mob on the healer is the one to take first, then the
    // other members', then whatever is on the bot.
    Group* const group = bot->GetGroup();
    if (!group)
        return nullptr;

    struct Candidate
    {
        Unit* Target = nullptr;
        bool OnHealer = false;
        float Distance = 0.0f;
    };
    Candidate best;

    auto consider = [&](Player* member, bool onHealer)
    {
        for (Unit* attacker : member->getAttackers())
        {
            if (!attacker || !attacker->IsAlive() || attacker->GetMap() != bot->GetMap())
                continue;
            if (attacker == bot->GetVictim() || attacker->GetVictim() == bot)
                continue;
            if (!bot->IsValidAttackTarget(attacker))
                continue;
            if (!ThreatManager::CanHaveThreatList(attacker) || attacker->GetThreatManager().GetThreat(bot) > 0.0f)
                continue;

            float const distance = bot->GetDistance(attacker);
            if (!best.Target || (onHealer && !best.OnHealer)
                || (onHealer == best.OnHealer && distance < best.Distance))
                best = Candidate{ attacker, onHealer, distance };
        }
    };

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (member && member != bot && member->IsAlive() && member->GetMap() == bot->GetMap() && IsPartyHealer(member))
            consider(member, true);
    }

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (member && member != bot && member->IsAlive() && member->GetMap() == bot->GetMap() && !IsPartyHealer(member))
            consider(member, false);
    }

    consider(bot, false);

    return best.Target;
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
    // target for the whole cast. Cancelling here lets the ordinary ladder run in
    // the same tick, and it re-aims at the member that now needs it.
    //
    // Off by default (`Bot.Heal.SwapEnabled = 0`): the policy ships behind the
    // A/B its round decided, so an unmodified server heals exactly as before.
    if (!sConfigMgr->GetBoolDefault("Bot.Heal.SwapEnabled", false))
        return false;

    // The in-instance healer's two halves (items 96/231): the bot is the party's
    // healer, the switch that can turn the healer off is on, and the party stands
    // inside an instance - the same gate every `PartyMember` rung has.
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

    ObjectGuid const guid = bot->GetGUID();

    // Never twice for one cast instance: the cast a swap was already spent on.
    // The cast is gone once it is cancelled, but a refused cancel (an immune or
    // uninterruptible cast) leaves it running, and this is what stops the tick
    // that follows from trying again.
    if (_lastSwapCastId[guid] == cast->m_castId)
        return false;

    // Never chain cancels: two swaps by the same bot stay an interval apart.
    if (now < _nextSwapMs[guid])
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
        if (debug && _skipLogged[guid].insert(0xF0000050u).second)
            TC_LOG_DEBUG("bots", "Bot '{}' heal swap: it casts heal {} at '{}' ({:.0f}%), but no member is {} point(s) or more below that ({} not that far down, {} out of range, {} already covered) - the cast is kept",
                bot->GetName(), cast->m_spellInfo->Id, from->GetName(), fromPct, uint32(delta),
                notFarEnough, outOfRange, covered);
        return false;
    }

        return false;

    if (!replacement || replacement->IsChanneled() || replacement->CalcCastTime() > 0)
    {
        if (debug && _skipLogged[guid].insert(0xF0000051u).second)
        return false;
    }

    // Everything the log line and the two state fields need, read *before* the
    // interrupt: `InterruptNonMeleeSpells` ends the cast and the `Spell` object
    // is freed by the time it returns.
    uint32 const cancelledId = cast->m_spellInfo->Id;
    ObjectGuid const castId = cast->m_castId;

    // The cast this swap is spent on, and the throttle that stops the next one.
    // The gap since the *previous* cancel is `next - interval` (the field the
    // last swap stored), which the log line carries so the "never chain cancels"
    // bound is checkable from the log and not only by construction.
    uint32 const intervalMs = uint32(sConfigMgr->GetIntDefault("Bot.Heal.SwapIntervalMs", BOT_HEAL_SWAP_INTERVAL_MS));
    uint32 const sinceLastMs = _nextSwapMs[guid] ? now - (_nextSwapMs[guid] - intervalMs) : 0;
    _lastSwapCastId[guid] = castId;
    _nextSwapMs[guid] = now + intervalMs;

    bot->InterruptNonMeleeSpells(false, cancelledId, false);

        bot->GetName(), castId.ToString(), to->GetName(), to->GetHealthPct(), uint32(delta), from->GetName(), fromPct,

    return true;
}

BotRotationMgr::ResurrectSpells const& BotRotationMgr::GetResurrectSpells(Player* bot)
{
    ObjectGuid const guid = bot->GetGUID();
    ResurrectSpells& known = _resurrectSpells[guid];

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

    // A bot's spellbook carries only what its rotation taught it, and the rotation
    // is therefore taught here, the way `LearnRotationSpells` teaches a ladder's
    // spells: from the core's own class-ability data (`SkillLineAbility`, the table
    // the client's spellbook is built from), gated by the ability's own level and
    // never by a list of ids. Bots only: the scan below answers for any spellbook
    // (roadmap item 251 asks it of every party member, humans included), but only a
    // socket-less bot is *taught* its class ability here - a human learns hers at a
    // trainer, and a corpse's policy must not hand her one.
    if (sConfigMgr->GetBoolDefault("Bot.Resurrect.Enabled", true)
        && bot->GetSession() && bot->GetSession()->IsBotSession())
    {
        int32 const classBit = int32(1) << (bot->GetClass() - 1);

        // A row without a class mask takes its class from its skill line (measured:
        // druid Rebirth 20484 has ClassMask 0), so the class's skill lines come from
        // the rows that do carry the mask - the same derivation `GetRoleSpec` makes
        // from `ChrSpecialization`.
        std::set<uint16> classSkillLines;
        for (SkillLineAbilityEntry const* ability : sSkillLineAbilityStore)
            if (ability->ClassMask & classBit)
                classSkillLines.insert(ability->SkillLine);

        for (SkillLineAbilityEntry const* ability : sSkillLineAbilityStore)
        {
            if (!ability->Spell || bot->HasSpell(ability->Spell))
                continue;
            if (!(ability->ClassMask & classBit)
                && !(!ability->ClassMask && classSkillLines.count(ability->SkillLine)))
                continue;

            SpellInfo const* const info = sSpellMgr->GetSpellInfo(uint32(ability->Spell), DIFFICULTY_NONE);
            if (!info || info->IsPassive() || info->BaseLevel > bot->GetLevel() || !HasResurrectEffect(info))
                continue;

            bot->LearnSpell(uint32(ability->Spell), false, 0, true);
            TC_LOG_INFO("bots", "Bot '{}' learns its class resurrection {} from the class-ability data: no rotation ladder carries one",
                bot->GetName(), ability->Spell);
        }
    }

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

    TC_LOG_DEBUG("bots", "'{}' resurrects with, out of its {} known spell(s): out of combat {} (0 = none), battle res {} (0 = none)",
        bot->GetName(), bot->GetSpellMap().size(), known.OutOfCombat, known.BattleRes);

    return known;
}

uint32 BotRotationMgr::ResurrectSpellOf(Player* player)
{
    if (!player)
        return 0;

    ResurrectSpells const& spells = GetResurrectSpells(player);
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

    ResurrectSpells const& spells = GetResurrectSpells(bot);

    // The dead member is worth a line when the bot has nothing to raise it with:
    // a class that never learned its resurrection (a bot created before its spec
    // kit was taken, or below the ability's level) is otherwise indistinguishable
    // from a party with nobody dead.
    if (!spells.OutOfCombat && !spells.BattleRes)
    {
        if (_skipLogged[bot->GetGUID()].insert(0xF0000040u).second)
            TC_LOG_INFO("bots", "Bot '{}' has dead groupmate '{}' but knows no resurrecting spell: no spell it has learned carries a resurrect effect",
                bot->GetName(), target->GetName());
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

        // The same two cast preconditions the ladder applies: a mounted caster can
        // cast nothing that is not mount-allowed, and the target must be in front.
        if (bot->IsMounted())
            bot->Dismount();
        bot->SetInFront(target);

        SpellCastResult const result = bot->CastSpell(static_cast<WorldObject*>(target), spellId);
        if (result == SPELL_CAST_OK)
        {
            TC_LOG_INFO("bots", "Bot '{}' raises '{}' with spell {} ({}; {:.1f} yd away, map {})",
                bot->GetName(), target->GetName(), spellId,
                inCombat ? "a battle res, in combat" : "out of combat",
                bot->GetDistance(target), bot->GetMapId());
            return true;
        }

        // Throttled like the ladder's own refusals: this is attempted on every tick
        // the party has a corpse, and the structural refusals are the interesting
        // ones to see once (out of the spell's own reach, or an encounter whose
        // battle-res charge is spent - SPELL_FAILED_TARGET_CANNOT_BE_RESURRECTED).
        if (_skipLogged[bot->GetGUID()].insert(spellId).second)
            TC_LOG_INFO("bots", "Bot '{}' could not raise '{}' with spell {}: cast result {}",
                bot->GetName(), target->GetName(), spellId, uint32(result));
    }

    return false;
}

void BotRotationMgr::EnsureSpellsKnown(Player* bot, std::vector<BotRotationStep> const& steps)
{
    ObjectGuid const guid = bot->GetGUID();

    // A level-up changes which steps are still gated, so the throttle resets.
    if (_skipLogLevel[guid] != bot->GetLevel())
    {
        _skipLogLevel[guid] = bot->GetLevel();
        _skipLogged[guid].clear();
    }

    for (BotRotationStep const& step : steps)
    {
        if (!step.SpellId || bot->HasSpell(step.SpellId))
            continue;

        // Do not grant an ability before the character would normally have it.
        // Baseline class abilities carry their real unlock level; spec/talent
        // abilities are floored at the specialization unlock level (10).
        if (bot->GetLevel() < step.MinLevel)
        {
            if (_skipLogged[guid].insert(step.SpellId).second)
                TC_LOG_DEBUG("bots", "Bot '{}' does not know rotation spell {} yet (level {} < {})",
                    bot->GetName(), step.SpellId, bot->GetLevel(), step.MinLevel);
            continue;
        }

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(step.SpellId, DIFFICULTY_NONE);
        if (!spellInfo)
        {
            if (_skipLogged[guid].insert(step.SpellId).second)
                TC_LOG_DEBUG("bots", "Bot '{}' cannot learn rotation spell {}: unknown spell",
                    bot->GetName(), step.SpellId);
            continue;
        }

        // Bots never go through the talent/specialization UI, so without this
        // they would know no abilities at all. Learn the rotation's spells
        // directly (persisted like any other learned spell).
        //
        // A *passive* step is a proc provider - e.g. warrior Victorious State
        // (32215) procs the Victorious aura (32216) that makes Victory Rush
        // (34428) castable. It can never be cast itself (the cast loop skips
        // passives), but without it the ability it enables never becomes
        // usable, so it is learned all the same.
        bot->LearnSpell(step.SpellId, false, 0, true);
        TC_LOG_DEBUG("bots", "Bot '{}' learned rotation spell {}{}", bot->GetName(), step.SpellId,
            spellInfo->IsPassive() ? " (passive, proc provider)" : "");
    }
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
            _skipLogged[bot->GetGUID()].insert(0xF0000000u | code).second)
            TC_LOG_DEBUG("bots", "Bot '{}' rotation idle: {}", bot->GetName(), why);
    };

    if (!_loaded || !bot || !bot->IsInWorld() || !bot->IsAlive())
        return;

    uint32 const now = getMSTime();

    // Roadmap item 221's out-of-melee book: it runs for the party's tank on every
    // tick, before anything below can return, because the number it keeps *is*
    // the comparison between the two strategies (a strategy whose ladder closes
    // the gap spends less of the fight out of reach). A tank's ladder is where
    // the strategy acts on it, below.
    if (bot->IsAlive())
        TrackOutOfMelee(bot, bot->GetVictim(), now);

    // Roadmap item 247: the party's dead come before the ladder. Every ladder
    // target kind skips a corpse (the healer and peel kinds are alive-only), so a
    // dead member is invisible to the rotation however its rows are authored; the
    // assistant beside the rotation raises them. It is not a ladder step and has
    // its own switch (`Bot.Resurrect.Enabled`), so it runs before the rotation's
    // own one - a bot with its ladder turned off still brings its party back.
    if (TryResurrectPartyMember(bot, bot->IsInCombat()))
        return;

    if (!sConfigMgr->GetBoolDefault("Bot.Rotation.Enabled", true))
        return;

    // Roadmap item 232 (the heal swap policy) runs here, ahead of the return
    // below, because it is the one decision that has to be made *while the bot is
    // casting*: the `UNIT_STATE_CASTING` early-return is otherwise what freezes
    // the healer on its original target for the whole cast. When it swaps it
    // cancels that cast, so the ordinary ladder below re-aims in the same tick; a
    // swap that does not fire leaves everything exactly as it was.
    TryHealSwap(bot, now);

    // Never interrupt an in-flight cast/channel: the questing controller uses
    // channeled quest items (e.g. Milly's Fire Extinguisher, 5 s) that would
    // otherwise be broken by the next rotation cast.
    if (bot->HasUnitState(UNIT_STATE_CASTING))
    {
        diag(1, "casting/channeling");
        return;
    }

    uint32 const spec = GetRotationSpec(bot);
    if (!spec)
    {
        diag(2, "no rotation spec");
        return;
    }

    // The bot's strategy (roadmap item 221): its ladder, else the config
    // default's ladder for this spec (logged once per bot, because a bot playing
    BotStrategy const* const strategy = ResolveStrategy(bot);
    {
        return;
    }

        && _skipLogged[bot->GetGUID()].insert(0xF0000020u).second)
        TC_LOG_INFO("bots", "Bot '{}' plays spec '{}' under strategy '{}', which compiles no ladder for it: the '{}' ladder of the config default is used instead",

    uint32& nextAction = _nextActionMs[bot->GetGUID()];
    if (now < nextAction)
        return;
    nextAction = now + ROTATION_INTERVAL_MS;

    LearnRotationSpells(bot, spec);

    bool const inCombat = bot->IsInCombat();
    if (!inCombat)
        diag(4, "out of combat (every step requires it)");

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

    if (inCombat && !victim)
    {
        victim = FindNearbyAttacker(bot);
        if (victim)
        {
            // The same mount gate as the quest controller's attack: `Unit::Attack`
            // refuses a mounted player, so a bot attacked while riding could never
            // retaliate (the travel layer keeps a questing bot mounted).
            if (bot->IsMounted())
                bot->Dismount();

            bot->Attack(victim, true);
            bot->GetMotionMaster()->MoveChase(victim);
        }
    }

    bool const debug = sConfigMgr->GetBoolDefault("Bot.Rotation.Debug", false);

    // Roadmap item 221's out-of-melee behaviour, as a policy instead of a
    // call-site test: a tank inside an instance whose strategy does not ask for
    // the out-of-melee rows runs no ladder step while it is out of reach of its
    // victim (today's rule - the finding the item is built on). A strategy that
    // *does* ask for them - Voidspark's, whose ladder carries the ranged engage
    // and the gap closers - keeps running, which is the whole point of the row.
    if (!RunsOutOfMeleeLadder(bot) && victim && bot->GetMap() && bot->GetMap()->Instanceable()
        && sBotLfgMgr->IsPartyTank(bot) && !bot->IsWithinMeleeRange(victim))
    {
        diag(5, "the tank is out of melee reach (its strategy runs no out-of-melee ladder)");
        return;
}
