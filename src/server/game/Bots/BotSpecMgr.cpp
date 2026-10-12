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

#include "BotSpecMgr.h"
#include "BotRotationMgr.h"
#include "CharacterDatabase.h"
#include "Config.h"
#include "DB2Stores.h"
#include "Log.h"
#include "Player.h"
#include "SharedDefines.h"
#include "StringFormat.h"
#include "Timer.h"
#include "WorldSession.h"
#include <algorithm>
#include <limits>

namespace
{
    // How often a bot on the `Initial` placeholder is reconsidered. A login or a
    // level-up is picked up within this window; the decision itself is one-shot
    // per character (the state it acts on is gone afterwards).
    constexpr uint32 SPEC_CHECK_INTERVAL_MS = 5000;

    // The tally the choice is logged with: "4 arms, 1 fury" - the eligible damage
    // specs of the class and how many of its bots each carries right now.
    std::string DescribeCounts(BotSpecMgr const& mgr, uint8 charClass)
    {
        std::string counts;
        for (uint32 specId : mgr.GetDamageSpecs(charClass))
        {
            if (!counts.empty())
                counts.append(", ");
            counts.append(Trinity::StringFormat("{} {}", mgr.GetSpecCount(charClass, specId), BotRotationMgr::GetSpecName(specId)));
        }

        return counts;
    }
}

BotSpecMgr* BotSpecMgr::instance()
{
    static BotSpecMgr instance;
    return &instance;
}

void BotSpecMgr::Load()
{
    std::lock_guard<std::mutex> guard(_lock);
    _bots.clear();
    _counts.clear();

    // One query, at startup only: which specialization each persisted bot carries.
    // The join against `character_bot_roster` is what keeps a human's own
    // characters (which share the `characters` table) out of the counts.
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ROSTER_SPECS);
    uint32 onDamage = 0;
    if (PreparedQueryResult result = CharacterDatabase.Query(stmt))
    {
        do
        {
            Field* fields = result->Fetch();
            ObjectGuid const guid = ObjectGuid::Create<HighGuid::Player>(fields[0].GetUInt64());
            if (guid.IsEmpty())
                continue;

            uint8 const charClass = fields[1].GetUInt8();
            uint32 const specId = fields[2].GetUInt32();

            _bots[guid] = BotSpec{ charClass, specId };
            ++_counts[charClass][specId];

            ChrSpecializationEntry const* spec = sChrSpecializationStore.LookupEntry(specId);
            if (spec && spec->GetRole() == ChrSpecializationRole::Dps
                && spec->OrderIndex < INITIAL_SPECIALIZATION_INDEX)
                ++onDamage;
        } while (result->NextRow());
    }

    TC_LOG_INFO("bots", "Bot spec manager loaded {} roster bot(s), {} of them on a damage specialization.",
        uint32(_bots.size()), onDamage);
}

bool BotSpecMgr::IsInitialSpec(Player const* bot)
{
    if (!bot)
        return false;

    uint32 const initial = GetInitialSpec(bot->GetClass());
    return initial && uint32(bot->GetPrimarySpecialization()) == initial;
}

uint32 BotSpecMgr::GetInitialSpec(uint8 charClass)
{
    ChrSpecializationEntry const* spec = sDB2Manager.GetDefaultChrSpecializationForClass(charClass);
    return spec ? spec->ID : 0;
}

std::vector<uint32> BotSpecMgr::GetDamageSpecs(uint8 charClass) const
{
    std::vector<uint32> specs;

    // `OrderIndex` 0..3 are the selectable specializations; `INITIAL_SPECIALIZATION_INDEX`
    // is the `Initial` pseudo-spec itself, which has no Single Button Assistant
    // list and therefore no damage rotation to give a bot.
    for (uint32 i = 0; i < INITIAL_SPECIALIZATION_INDEX; ++i)
    {
        ChrSpecializationEntry const* spec = sDB2Manager.GetChrSpecializationByIndex(charClass, i);
        if (!spec)
            continue;

        if (spec->GetRole() != ChrSpecializationRole::Dps)
            continue;

        // A damage spec the compiler produced no rotation for would trade the
        // class baseline for a bot that only auto-attacks.
        if (!sBotRotationMgr->HasRotationForSpec(spec->ID))
            continue;

        specs.push_back(spec->ID);
    }

    return specs;
}

uint32 BotSpecMgr::GetSpecCount(uint8 charClass, uint32 specId) const
{
    std::lock_guard<std::mutex> guard(_lock);
    auto perClass = _counts.find(charClass);
    if (perClass == _counts.end())
        return 0;

    auto spec = perClass->second.find(specId);
    return spec == perClass->second.end() ? 0 : spec->second;
}

uint32 BotSpecMgr::ChooseDamageSpec(uint8 charClass) const
{
    std::vector<uint32> const candidates = GetDamageSpecs(charClass);
    if (candidates.empty())
        return 0;

    uint32 least = std::numeric_limits<uint32>::max();
    for (uint32 specId : candidates)
        least = std::min(least, GetSpecCount(charClass, specId));

    // A tie resolves to the class's own default (`bot_rotation_spec` - the
    // existing "which dps spec does this class use" decision, and the rotation a
    // damage bot of the class already keeps) when it is one of the tied specs.
    uint32 const classDefault = sBotRotationMgr->GetClassDefaultSpec(charClass);
    if (classDefault && std::find(candidates.begin(), candidates.end(), classDefault) != candidates.end()
        && GetSpecCount(charClass, classDefault) == least)
        return classDefault;

    // Else the first tied candidate in `OrderIndex` order - deterministic, so two
    // agents reading the same roster reach the same answer.
    for (uint32 specId : candidates)
        if (GetSpecCount(charClass, specId) == least)
            return specId;

    return 0;
}

uint32 BotSpecMgr::GetKnownSpec(ObjectGuid guid) const
{
    std::lock_guard<std::mutex> guard(_lock);
    auto itr = _bots.find(guid);
    return itr == _bots.end() ? 0 : itr->second.Spec;
}

std::string BotSpecMgr::DescribeSpec(std::string const& name, uint32 charClass, uint32 primarySpec, uint32 rotationSpec) const
{
    std::string text = Trinity::StringFormat("Bot '{}': specialization '{}' ({}), rotation '{}'.",
        name, BotRotationMgr::GetSpecName(primarySpec), primarySpec, BotRotationMgr::GetSpecName(rotationSpec));

    std::vector<uint32> const candidates = GetDamageSpecs(charClass);
    if (candidates.empty())
        return text.append(Trinity::StringFormat(" Class {} has no damage specialization with a compiled rotation.", charClass));

    // One line: the counts are what the diversity rule reads, and the pick is what
    // it would do right now (only meaningful while the bot is still on `Initial`).
    return text.append(Trinity::StringFormat(" Class {} damage specs: {}{}.", charClass, DescribeCounts(*this, uint8(charClass)),
        (primarySpec && primarySpec == GetInitialSpec(uint8(charClass)))
            ? Trinity::StringFormat("; auto pick '{}'", BotRotationMgr::GetSpecName(ChooseDamageSpec(uint8(charClass))))
            : std::string()));
}

bool BotSpecMgr::IsRosterBot(ObjectGuid guid) const
{
    std::lock_guard<std::mutex> guard(_lock);
    return _bots.find(guid) != _bots.end();
}

void BotSpecMgr::SyncBot(Player* bot)
{
    ObjectGuid const guid = bot->GetGUID();
    uint8 const charClass = bot->GetClass();
    uint32 const specId = uint32(bot->GetPrimarySpecialization());

    {
        std::lock_guard<std::mutex> guard(_lock);
        auto itr = _bots.find(guid);
        if (itr != _bots.end() && itr->second.Class == charClass && itr->second.Spec == specId)
            return;
    }

    NoteSpec(guid, charClass, specId);
}

void BotSpecMgr::NoteSpec(ObjectGuid guid, uint8 charClass, uint32 specId)
{
    std::lock_guard<std::mutex> guard(_lock);
    auto itr = _bots.find(guid);
    if (itr != _bots.end())
    {
        BotSpec const previous = itr->second;
        if (previous.Class == charClass && previous.Spec == specId)
            return;

        auto perClass = _counts.find(previous.Class);
        if (perClass != _counts.end())
        {
            auto count = perClass->second.find(previous.Spec);
            if (count != perClass->second.end())
            {
                if (count->second > 1)
                    --count->second;
                else
                    perClass->second.erase(count);
            }

            if (perClass->second.empty())
                _counts.erase(perClass);
        }
    }

    _bots[guid] = BotSpec{ charClass, specId };
    ++_counts[charClass][specId];
}

uint32 BotSpecMgr::AssignDamageSpec(Player* bot)
{
    uint8 const charClass = bot->GetClass();
    uint32 const specId = ChooseDamageSpec(charClass);
    if (!specId)
        return 0;

    ObjectGuid const guid = bot->GetGUID();
    uint32 const current = uint32(bot->GetPrimarySpecialization());

    // The tally is read before the change: it is the evidence of *why* this spec
    // was the pick, and after `ActivateTalentGroup` the bot has already moved the
    // count it was chosen with.
    std::string const counts = DescribeCounts(*this, charClass);

    if (sBotRotationMgr->TakeSpecialization(bot, specId) != BotRotationMgr::BotSpecTake::Took)
        return 0;

    NoteSpec(guid, charClass, specId);

    TC_LOG_INFO("bots", "Bot '{}' took damage specialization '{}' (class {}: {}); primary specialization {} -> {}.",
        bot->GetName(), BotRotationMgr::GetSpecName(specId), charClass, counts,
        BotRotationMgr::GetSpecName(current), BotRotationMgr::GetSpecName(specId));

    return specId;
}

void BotSpecMgr::UpdateBot(Player* bot, uint32 /*diff*/)
{
    if (!bot || !bot->GetSession() || !bot->GetSession()->IsBotSession())
        return;

    // Keep the roster counts current whatever changed the spec - the policy
    // below, the LFG role path, or an operator command. Two map lookups.
    SyncBot(bot);

    if (!sConfigMgr->GetBoolDefault("Bot.Spec.AutoAssign", true))
        return;

    uint32 const now = getMSTime();
    {
        std::lock_guard<std::mutex> guard(_lock);
        uint32& nextCheck = _nextCheckMs[bot->GetGUID()];
        if (now < nextCheck)
            return;
        nextCheck = now + SPEC_CHECK_INTERVAL_MS;
    }

    // The one state this policy owns: a bot that never chose a specialization is
    // still on the class's `Initial` pseudo-spec. A bot with a real one is never
    // re-specced, whatever happens to the class counts.
    if (!IsInitialSpec(bot))
        return;

    // Specializations unlock at level 10 (`BotRotationMgr::BASELINE_MAX_LEVEL`);
    // below it the class baseline rotation is the right answer and the core's own
    // `InitTalentForLevel` would reset anything taken anyway.
    if (bot->GetLevel() < BotRotationMgr::BASELINE_MAX_LEVEL)
        return;

    // An operator-pinned rotation (`character_bot_rotation`) is authoritative: the
    // rotation already follows it, so the specialization is not moved out from
    // under it. Reported by `.bots spec <bot>` rather than re-logged every tick.
    if (sBotRotationMgr->GetStoredBotRotation(bot->GetGUID()))
        return;

    AssignDamageSpec(bot);
}

void BotSpecMgr::StopBot(ObjectGuid guid)
{
    std::lock_guard<std::mutex> guard(_lock);
    _nextCheckMs.erase(guid);
}

Optional<uint32> BotSpecMgr::SetSpec(Player* bot, uint32 specId, std::string& error)
{
    if (!bot)
    {
        error = "That bot is not logged in; `.bots spec` changes a live specialization (its rotation pin can be set offline with `.bots rotation`).";
        return {};
    }

    uint8 const charClass = bot->GetClass();
    SyncBot(bot);

    // "auto": let the diversity policy pick. It only acts on a bot that never had
    // a real specialization, which is the same rule the automatic half follows.
    if (!specId)
    {
        if (!IsInitialSpec(bot))
        {
            error = Trinity::StringFormat("Bot '{}' already has specialization '{}'; only a bot on the initial placeholder is auto-assigned.",
                bot->GetName(), BotRotationMgr::GetSpecName(uint32(bot->GetPrimarySpecialization())));
            return {};
        }

        uint32 const chosen = AssignDamageSpec(bot);
        if (!chosen)
        {
            error = Trinity::StringFormat("Bot '{}' could not be given a damage specialization (no eligible spec, in combat, or pinned?).",
                bot->GetName());
            return {};
        }

        return chosen;
    }

    ChrSpecializationEntry const* spec = sChrSpecializationStore.LookupEntry(specId);
    if (!spec || spec->ClassID != charClass)
    {
        error = Trinity::StringFormat("Spec {} is not valid for '{}' (class {}).", specId, bot->GetName(), charClass);
        return {};
    }

    if (!sBotRotationMgr->HasRotationForSpec(specId))
    {
        error = Trinity::StringFormat("No compiled rotation for '{}' (spec {}); the bot would only auto-attack.",
            BotRotationMgr::GetSpecName(specId), specId);
        return {};
    }

    switch (sBotRotationMgr->TakeSpecialization(bot, specId))
    {
        case BotRotationMgr::BotSpecTake::Took:
            NoteSpec(bot->GetGUID(), charClass, specId);
            TC_LOG_INFO("bots", "Bot '{}' (.bots spec) took specialization '{}' (class {}); {}",
                bot->GetName(), BotRotationMgr::GetSpecName(specId), charClass, DescribeCounts(*this, charClass));
            return specId;

        case BotRotationMgr::BotSpecTake::Already:
            return specId;

        case BotRotationMgr::BotSpecTake::Pinned:
            error = Trinity::StringFormat("Bot '{}' has a pinned rotation ('.bots rotation {} {}'); clear it first ('.bots rotation {} auto').",
                bot->GetName(), bot->GetName(), BotRotationMgr::GetSpecName(sBotRotationMgr->GetStoredBotRotation(bot->GetGUID())), bot->GetName());
            return {};

        case BotRotationMgr::BotSpecTake::InCombat:
            error = Trinity::StringFormat("Bot '{}' is in combat; retry out of combat.", bot->GetName());
            return {};

        case BotRotationMgr::BotSpecTake::Unavailable:
        default:
            error = Trinity::StringFormat("Bot '{}' (level {}) cannot take specialization '{}'.",
                bot->GetName(), bot->GetLevel(), BotRotationMgr::GetSpecName(specId));
            return {};
    }
}
