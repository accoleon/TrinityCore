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

// BotRotationMgr: which strategy, rotation, specialization and role a bot has.

#include "BotRotationMgr.h"
#include "BotConfig.h"
#include "BotConsumables.h"
#include "BotDb.h"
#include "BotLfgMgr.h"
#include "BotQuestMgr.h"
#include "BotRotationMgrInternal.h"
#include "BotSpecMgr.h"
#include "CharacterCache.h"
#include "CharacterDatabase.h"
#include "DB2Stores.h"
#include "Group.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Player.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "ThreatManager.h"
#include "Timer.h"
#include "Util.h"
#include <algorithm>
#include <mutex>

using namespace BotRotationDetail;

namespace BotRotationDetail
{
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
} // namespace BotRotationDetail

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
    // The rotation resolved for the bot holds its strategy until a stored one changes.
    if (BotRotationState const* const state = FindState(bot); state && state->Resolved.IsOf(bot, _resolveGeneration.load(std::memory_order_acquire)))
        return state->Resolved.Strategy;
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
