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
#include "BotPoolMgr.h"
#include "BotAI.h"
#include "BotMgr.h"
#include "BotEventLog.h"
#include "BotGearMgr.h"
#include "BotLfgMgr.h"
#include "BotRotationMgr.h"
#include "BotTalentMgr.h"
#include "CharacterDatabase.h"
#include "Config.h"
#include "DB2Stores.h"
#include "Group.h"
#include "LFGMgr.h"
#include "Log.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SharedDefines.h"
#include "StringFormat.h"
#include "Timer.h"
#include "WorldSession.h"
#include <algorithm>
#include <limits>
#include <tuple>

namespace
{
    // How often a bot on the `Initial` placeholder is reconsidered. A login or a
    // level-up is picked up within this window; the decision itself is one-shot
    // per character (the state it acts on is gone afterwards).
    constexpr uint32 SPEC_CHECK_INTERVAL_MS = 5000;

    // The roles listed per class by `.bots spec`, in tie-break order.
    constexpr ChrSpecializationRole ROLE_ORDER[] = { ChrSpecializationRole::Tank, ChrSpecializationRole::Healer, ChrSpecializationRole::Dps };

    // The roles a bot is specced into and the roster share each is balanced toward,
    // in fifths: 1 tank, 4 damage. A solo bot does not quest in a heal spec, so no
    // bot is given one here; a finder healer seat respecs a healer-capable bot for
    // the run (`BotRotationMgr::ApplyRoleSpec`) and puts its damage spec back after.
    constexpr ChrSpecializationRole ASSIGNED_ROLES[] = { ChrSpecializationRole::Tank, ChrSpecializationRole::Dps };

    int64 RoleShareFifths(ChrSpecializationRole role)
    {
        return role == ChrSpecializationRole::Dps ? 4 : 1;
    }

    char const* RoleName(ChrSpecializationRole role)
    {
        switch (role)
        {
            case ChrSpecializationRole::Tank:   return "tank";
            case ChrSpecializationRole::Healer: return "healer";
            default:                            return "damage";
        }
    }

    // The role of a real, selectable specialization; empty for spec 0, the
    // `Initial` pseudo-spec and anything the client data does not carry.
    Optional<ChrSpecializationRole> GetSpecRole(uint32 specId)
    {
        ChrSpecializationEntry const* spec = specId ? sChrSpecializationStore.LookupEntry(specId) : nullptr;
        if (!spec || spec->OrderIndex >= INITIAL_SPECIALIZATION_INDEX)
            return {};

        ChrSpecializationRole const role = spec->GetRole();
        if (role != ChrSpecializationRole::Tank && role != ChrSpecializationRole::Healer && role != ChrSpecializationRole::Dps)
            return {};
        return role;
    }

    // The tally the choice is logged with: "4 arms, 1 fury" - the eligible specs
    // of the role for the class and how many of its bots each carries right now.
    std::string DescribeCounts(BotSpecMgr const& mgr, uint8 charClass, ChrSpecializationRole role)
    {
        std::string counts;
        for (uint32 specId : mgr.GetRoleSpecs(charClass, role))
        {
            if (!counts.empty())
                counts.append(", ");
            counts.append(Trinity::StringFormat("{} {}", mgr.GetSpecCount(charClass, specId), BotRotationMgr::GetSpecName(specId)));
        }

        return counts;
    }

    std::string DescribeRoles(BotSpecMgr::RoleCounts const& counts)
    {
        return Trinity::StringFormat("T {} / H {} / D {} of {}", counts.Tank, counts.Heal, counts.Dps, counts.Total());
    }

    std::string DescribeShortRoles(BotSpecMgr::RoleCounts const& counts)
    {
        return Trinity::StringFormat("T {}/H {}/D {}", counts.Tank, counts.Heal, counts.Dps);
    }

    std::string ClassName(uint8 charClass)
    {
        if (ChrClassesEntry const* entry = sChrClassesStore.LookupEntry(charClass))
            if (char const* name = entry->Name[LOCALE_enUS]; name && *name)
                return name;
        return Trinity::StringFormat("class {}", charClass);
    }

    char const* TakeReason(BotRotationMgr::BotSpecTake take)
    {
        switch (take)
        {
            case BotRotationMgr::BotSpecTake::Pinned:   return "pinned";
            case BotRotationMgr::BotSpecTake::Already:  return "already on it";
            case BotRotationMgr::BotSpecTake::InCombat: return "in combat";
            case BotRotationMgr::BotSpecTake::Took:     return "took";
            default:                                    return "unavailable";
        }
    }

    // One line per assignment, by the tick, `.bots spec <bot> auto` and
    // `rebalance apply`; \a roles and \a classCounts are read before the take.
    void LogTake(Player const* bot, ChrSpecializationRole role, uint32 specId, uint32 previous,
        BotSpecMgr::RoleCounts const& roles, std::string const& classCounts, char const* suffix)
    {
        // The assignment is a `Combat.spec.spec_set` row.
        BotEvent("Combat", "spec", "spec_set").Bot(bot).By("framework").UInt("from", previous).UInt("to", specId)
            .Str("from_name", BotRotationMgr::GetSpecName(previous)).Str("to_name", BotRotationMgr::GetSpecName(specId))
            .Str("why", "roster").Str("role", RoleName(role)).Str("roster_roles", DescribeRoles(roles))
            .Str("class_counts", classCounts).Str("detail", suffix).Emit();
    }
}

uint32& BotSpecMgr::RoleCounts::operator[](ChrSpecializationRole role)
{
    switch (role)
    {
        case ChrSpecializationRole::Tank:   return Tank;
        case ChrSpecializationRole::Healer: return Heal;
        default:                            return Dps;
    }
}

uint32 BotSpecMgr::RoleCounts::operator[](ChrSpecializationRole role) const
{
    return const_cast<RoleCounts&>(*this)[role];
}

namespace
{
    constexpr uint32 SPEC_EVOKER_AUGMENTATION = 1473;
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
    RoleCounts roles;
    {
        std::lock_guard<std::mutex> warnGuard(_warnLock);
        _warnedSpecs.clear();
    }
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

            if (Optional<ChrSpecializationRole> role = GetSpecRole(specId))
                ++roles[*role];
        } while (result->NextRow());
    }

    BotEvent("Debug", "startup", "spec_manager").By("framework").UInt("roster_bots", _bots.size()).UInt("tanks", roles.Tank)
        .UInt("healers", roles.Heal).UInt("dps", roles.Dps).Emit();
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

std::vector<uint32> BotSpecMgr::GetRoleSpecs(uint8 charClass, ChrSpecializationRole role) const
{
    std::vector<uint32> specs;

    // `OrderIndex` 0..3 are the selectable specializations; `INITIAL_SPECIALIZATION_INDEX`
    // is the `Initial` pseudo-spec itself, which has no Single Button Assistant
    // list and therefore no rotation to give a bot.
    for (uint32 i = 0; i < INITIAL_SPECIALIZATION_INDEX; ++i)
    {
        ChrSpecializationEntry const* spec = sDB2Manager.GetChrSpecializationByIndex(charClass, i);
        if (!spec)
            continue;

        if (spec->GetRole() != role)
            continue;

        // Augmentation is a support spec that deals little damage
        // alone; a questing bot is never given it as its damage spec.
        if (role == ChrSpecializationRole::Dps && spec->ID == SPEC_EVOKER_AUGMENTATION)
            continue;

        // A spec the compiler produced no rotation for would trade the class
        // baseline for a bot that only auto-attacks. Damage specs keep this as
        // their only gate (a damage spec with no talent build is still taken).
        bool const hasRotation = sBotRotationMgr->HasRotationForSpec(spec->ID);
        bool const hasBuild = role == ChrSpecializationRole::Dps || sBotTalentMgr->HasBuild(spec->ID);
        if (!hasRotation || !hasBuild)
        {
            if (role != ChrSpecializationRole::Dps)
            {
                std::lock_guard<std::mutex> guard(_warnLock);
                if (_warnedSpecs.insert(spec->ID).second)
                    BotEvent("Combat", "spec", "role_unassigned").Str("role", RoleName(role)).Str("spec", BotRotationMgr::GetSpecName(spec->ID))
                        .UInt("spec_id", spec->ID).UInt("class", uint32(charClass))
                        .Str("why", !hasRotation ? "no compiled rotation" : "no bot_talent_build").Emit();
            }
            continue;
        }

        specs.push_back(spec->ID);
    }

    return specs;
}

BotSpecMgr::RoleCounts BotSpecMgr::GetRoleCounts() const
{
    RoleCounts roles;
    std::lock_guard<std::mutex> guard(_lock);
    for (auto const& [charClass, perSpec] : _counts)
        for (auto const& [specId, count] : perSpec)
            if (Optional<ChrSpecializationRole> role = GetSpecRole(specId))
                roles[*role] += count;
    return roles;
}

Optional<ChrSpecializationRole> BotSpecMgr::ChooseRole(uint8 charClass, RoleCounts const& counts) const
{
    // Deficit in fifths: 5 * (share * (n + 1) - count). The bot being specced is
    // the "+ 1"; integers keep the tank/heal ties exact.
    int64 const next = int64(counts.Total()) + 1;
    Optional<ChrSpecializationRole> best;
    int64 bestDeficit = 0;
    for (ChrSpecializationRole role : ASSIGNED_ROLES)
    {
        if (GetRoleSpecs(charClass, role).empty())
            continue;

        int64 const deficit = RoleShareFifths(role) * next - 5 * int64(counts[role]);
        if (!best || deficit > bestDeficit)
        {
            best = role;
            bestDeficit = deficit;
        }
    }

    return best;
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

uint32 BotSpecMgr::MainStatOf(uint32 specId)
{
    ChrSpecializationEntry const* spec = sChrSpecializationStore.LookupEntry(specId);
    if (!spec)
        return 3;

    // `PrimaryStatPriority` in the client data: 4/5 strength, 2/3 agility, 0/1
    // intellect (Holy paladin 1, Retribution 5, Brewmaster 2, Guardian 3 ...).
    switch (spec->PrimaryStatPriority)
    {
        case 4: case 5: return 0;
        case 2: case 3: return 1;
        case 0: case 1: return 2;
        default:        return 3;
    }
}

uint32 BotSpecMgr::ChooseSpec(uint8 charClass, ChrSpecializationRole role) const
{
    std::vector<uint32> const candidates = GetRoleSpecs(charClass, role);
    if (candidates.empty())
        return 0;

    uint32 least = std::numeric_limits<uint32>::max();
    for (uint32 specId : candidates)
        least = std::min(least, GetSpecCount(charClass, specId));

    // A tie resolves to the class's own default (`bot_rotation_spec` - the
    // existing "which spec does this class use" decision) when it is one of the
    // tied specs of the role.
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

namespace
{
    /// The specialization choices the game offers through a PlayerChoice: which response stands for a spec.
    struct SpecChoiceResponse
    {
        uint32 ChoiceId;
        uint32 SpecId;
        uint32 ResponseId;
    };
    constexpr SpecChoiceResponse SPEC_CHOICE_RESPONSES[] =
    {
        // 231 Fel Secrets (quest 40051): 479 Vengeance; 478 Havoc, which Devourer starts from as well
        { 231, uint32(ChrSpecialization::DemonHunterVengeance), 479 },
        { 231, uint32(ChrSpecialization::DemonHunterHavoc),     478 },
        { 231, uint32(ChrSpecialization::DemonHunterDevourer),  478 },
    };
}

uint32 BotSpecMgr::ChooseSpecChoiceResponse(Player* bot, uint32 choiceId, uint32& specId)
{
    specId = 0;
    if (!bot || std::none_of(std::begin(SPEC_CHOICE_RESPONSES), std::end(SPEC_CHOICE_RESPONSES),
        [choiceId](SpecChoiceResponse const& r) { return r.ChoiceId == choiceId; }))
        return 0;

    uint8 const charClass = bot->GetClass();
    Optional<ChrSpecializationRole> const role = ChooseRole(charClass, GetRoleCounts());
    if (!role)
        return 0;
    uint32 const pick = ChooseSpec(charClass, *role);
    for (SpecChoiceResponse const& r : SPEC_CHOICE_RESPONSES)
    {
        if (r.ChoiceId != choiceId || r.SpecId != pick)
            continue;

        specId = pick;
        std::lock_guard<std::mutex> guard(_lock);
        _choicePicks[bot->GetGUID()] = pick;
        return r.ResponseId;
    }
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

    RoleCounts const roles = GetRoleCounts();
    text.append(Trinity::StringFormat(" Roster roles: {}.", DescribeRoles(roles)));

    std::string perRole;
    for (ChrSpecializationRole role : ROLE_ORDER)
    {
        std::string const counts = DescribeCounts(*this, uint8(charClass), role);
        if (counts.empty())
            continue;
        if (!perRole.empty())
            perRole.append("; ");
        perRole.append(Trinity::StringFormat("{}: {}", RoleName(role), counts));
    }

    if (perRole.empty())
        return text.append(Trinity::StringFormat(" Class {} has no specialization with a compiled rotation.", charClass));

    // One line: the counts are what the role/diversity rule reads, and the pick is
    // what it would do right now (only meaningful while the bot is still on `Initial`).
    std::string pick;
    if (primarySpec && primarySpec == GetInitialSpec(uint8(charClass)))
    {
        if (Optional<ChrSpecializationRole> role = ChooseRole(uint8(charClass), roles))
            pick = Trinity::StringFormat("; auto pick {} '{}'", RoleName(*role),
                BotRotationMgr::GetSpecName(ChooseSpec(uint8(charClass), *role)));
    }

    return text.append(Trinity::StringFormat(" Class {} specs: {}{}.", charClass, perRole, pick));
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

uint32 BotSpecMgr::AssignSpec(Player* bot)
{
    uint8 const charClass = bot->GetClass();

    // The tally is read before the change: it is the evidence of *why* this
    // role and spec were the pick, and after `ActivateTalentGroup` the bot has
    // already moved the counts it was chosen with.
    RoleCounts const roles = GetRoleCounts();
    Optional<ChrSpecializationRole> const role = ChooseRole(charClass, roles);
    if (!role)
        return 0;

    uint32 const specId = ChooseSpec(charClass, *role);
    if (!specId)
        return 0;

    ObjectGuid const guid = bot->GetGUID();
    uint32 const current = uint32(bot->GetPrimarySpecialization());
    std::string const counts = DescribeCounts(*this, charClass, *role);

    if (sBotRotationMgr->TakeSpecialization(bot, specId) != BotRotationMgr::BotSpecTake::Took)
        return 0;

    NoteSpec(guid, charClass, specId);
    LogTake(bot, *role, specId, current, roles, counts, "");
    return specId;
}

void BotSpecMgr::Rebalance(bool apply, std::vector<std::string>& out)
{
    struct OnlineBot
    {
        Player* Bot = nullptr;
        uint8 Class = 0;
        uint32 Spec = 0;
        ChrSpecializationRole Role = ChrSpecializationRole::Dps;
    };

    // Population: roster bots in the world on a real specialization. A bot still
    // on `Initial` is left to the automatic half (it is specced at level 10).
    std::vector<OnlineBot> population;
    uint32 initial = 0;
    RoleCounts before;
    for (BotInfo const& info : sBotMgr->GetBotInfos())
    {
        if (!info.InWorld)
            continue;

        WorldSession* session = sBotMgr->GetBotSession(info.Guid);
        Player* bot = session ? session->GetPlayer() : nullptr;
        if (!bot || !bot->IsInWorld() || !IsRosterBot(bot->GetGUID()))
            continue;

        SyncBot(bot);
        if (IsInitialSpec(bot))
        {
            ++initial;
            continue;
        }

        uint32 const specId = uint32(bot->GetPrimarySpecialization());
        Optional<ChrSpecializationRole> const role = GetSpecRole(specId);
        if (!role)
            continue;

        ++before[*role];
        population.push_back({ bot, bot->GetClass(), specId, *role });
    }

    uint32 const n = before.Total();
    // round(0.2 * N), half up.
    uint32 const target = (n * 2 + 5) / 10;

    std::map<std::pair<uint8, uint32>, uint32> crowd;
    for (OnlineBot const& entry : population)
        if (entry.Role == ChrSpecializationRole::Dps)
            ++crowd[{ entry.Class, entry.Spec }];

    struct Plan
    {
        OnlineBot const* Who = nullptr;
        ChrSpecializationRole Role = ChrSpecializationRole::Tank;
        uint32 NewSpec = 0;
    };

    std::vector<Plan> plans;
    std::set<ObjectGuid> planned;
    RoleCounts planAfter = before;
    std::vector<std::pair<ChrSpecializationRole, uint32>> unfilled;

    auto isCandidate = [&](OnlineBot const& entry, ChrSpecializationRole role)
    {
        Player* bot = entry.Bot;
        if (entry.Role != ChrSpecializationRole::Dps || planned.count(bot->GetGUID()))
            return false;
        if (bot->GetLevel() < BotRotationMgr::BASELINE_MAX_LEVEL || bot->IsInCombat() || bot->GetGroup())
            return false;
        if (sLFGMgr->GetState(bot->GetGUID()) != lfg::LFG_STATE_NONE)
            return false;
        if (bot->GetMap() && bot->GetMap()->Instanceable())
            return false;
        if (sBotRotationMgr->GetStoredBotRotation(bot->GetGUID()))
            return false;
        return !GetRoleSpecs(entry.Class, role).empty();
    };

    // Tanks only: a heal spec is never planned (a solo bot does not quest in one).
    for (ChrSpecializationRole role : { ChrSpecializationRole::Tank })
    {
        while (planAfter[role] < target)
        {
            std::vector<OnlineBot const*> candidates;
            for (OnlineBot const& entry : population)
                if (isCandidate(entry, role))
                    candidates.push_back(&entry);

            if (candidates.empty())
            {
                unfilled.emplace_back(role, target - planAfter[role]);
                break;
            }

            // The most crowded (class, damage spec) first, then guid ascending.
            auto key = [&](OnlineBot const* entry)
            {
                return std::make_tuple(-int64(crowd[{ entry->Class, entry->Spec }]), entry->Bot->GetGUID().GetCounter());
            };
            OnlineBot const* pick = *std::min_element(candidates.begin(), candidates.end(),
                [&](OnlineBot const* a, OnlineBot const* b) { return key(a) < key(b); });

            uint32 const newSpec = ChooseSpec(pick->Class, role);
            if (!newSpec)
            {
                unfilled.emplace_back(role, target - planAfter[role]);
                break;
            }

            plans.push_back({ pick, role, newSpec });
            planned.insert(pick->Bot->GetGUID());
            --crowd[{ pick->Class, pick->Spec }];
            ++planAfter[role];
            --planAfter.Dps;
        }
    }

    auto describeUnfilled = [](std::vector<std::pair<ChrSpecializationRole, uint32>> const& list)
    {
        std::string text;
        for (auto const& [role, missing] : list)
        {
            if (!missing)
                continue;
            text.append(text.empty() ? "; unfilled: " : ", ");
            text.append(Trinity::StringFormat("{} {} (no idle candidates)", RoleName(role), missing));
        }
        return text;
    };

    if (!apply)
    {
        for (Plan const& plan : plans)
            out.push_back(Trinity::StringFormat("{} L{} {}: {} -> {} ({})", plan.Who->Bot->GetName(), uint32(plan.Who->Bot->GetLevel()),
                ClassName(plan.Who->Class), BotRotationMgr::GetSpecName(plan.Who->Spec), BotRotationMgr::GetSpecName(plan.NewSpec), RoleName(plan.Role)));

        out.push_back(Trinity::StringFormat("Rebalance dry run: {} planned change(s); '.bots spec rebalance apply' applies them.", uint32(plans.size())));
        out.push_back(Trinity::StringFormat("online roles before: {} of {} (initial {}); after: {}{}",
            DescribeShortRoles(before), n, initial, DescribeShortRoles(planAfter), describeUnfilled(unfilled)));
        return;
    }

    uint32 applied = 0;
    uint32 skipped = 0;
    for (Plan const& plan : plans)
    {
        Player* bot = plan.Who->Bot;
        RoleCounts const roles = GetRoleCounts();
        std::string const counts = DescribeCounts(*this, plan.Who->Class, plan.Role);
        BotRotationMgr::BotSpecTake const take = sBotRotationMgr->TakeSpecialization(bot, plan.NewSpec);
        std::string line = Trinity::StringFormat("{} L{} {}: {} -> {} ({})", bot->GetName(), uint32(bot->GetLevel()),
            ClassName(plan.Who->Class), BotRotationMgr::GetSpecName(plan.Who->Spec), BotRotationMgr::GetSpecName(plan.NewSpec), RoleName(plan.Role));
        if (take == BotRotationMgr::BotSpecTake::Took)
        {
            NoteSpec(bot->GetGUID(), plan.Who->Class, plan.NewSpec);
            LogTake(bot, plan.Role, plan.NewSpec, plan.Who->Spec, roles, counts, " (rebalance)");
            ++applied;
            line.append(" applied");
        }
        else
        {
            ++skipped;
            line.append(Trinity::StringFormat(" skipped ({})", TakeReason(take)));
        }
        out.push_back(std::move(line));
    }

    // The real result: read every population bot's specialization back.
    RoleCounts after;
    for (OnlineBot const& entry : population)
        if (Optional<ChrSpecializationRole> role = GetSpecRole(uint32(entry.Bot->GetPrimarySpecialization())))
            ++after[*role];

    std::vector<std::pair<ChrSpecializationRole, uint32>> short_;
    for (ChrSpecializationRole role : { ChrSpecializationRole::Tank })
        if (after[role] < target)
            short_.emplace_back(role, target - after[role]);

    out.push_back(Trinity::StringFormat("Rebalance applied {} of {} planned change(s), {} skipped.", applied, uint32(plans.size()), skipped));
    out.push_back(Trinity::StringFormat("online roles before: {} of {} (initial {}); after: {}{}",
        DescribeShortRoles(before), n, initial, DescribeShortRoles(after), describeUnfilled(short_)));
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
        uint32& nextCheck = StateFor(bot).NextCheckMs;
        if (now < nextCheck)
            return;
        nextCheck = now + SPEC_CHECK_INTERVAL_MS;
    }

    // A specialization the bot picked in a PlayerChoice (ChooseSpecChoiceResponse) is the one it takes, as soon
    // as it may hold one - whatever the choice's own script activated.
    uint32 picked = 0;
    {
        std::lock_guard<std::mutex> guard(_lock);
        if (auto itr = _choicePicks.find(bot->GetGUID()); itr != _choicePicks.end())
            picked = itr->second;
    }
    if (picked)
    {
        bool done = uint32(bot->GetPrimarySpecialization()) == picked;
        if (!done && bot->GetLevel() >= BotRotationMgr::BASELINE_MAX_LEVEL && !sBotRotationMgr->GetStoredBotRotation(bot->GetGUID()))
        {
            uint32 const previousSpec = uint32(bot->GetPrimarySpecialization());
            switch (sBotRotationMgr->TakeSpecialization(bot, picked))
            {
                case BotRotationMgr::BotSpecTake::Took:
                    NoteSpec(bot->GetGUID(), bot->GetClass(), picked);
                    BotEvent("Combat", "spec", "spec_set").Bot(bot).By("player").UInt("from", previousSpec).UInt("to", picked)
                        .Str("to_name", BotRotationMgr::GetSpecName(picked)).Str("why", "player_choice").Emit();
                    done = true;
                    break;
                case BotRotationMgr::BotSpecTake::Already:
                    done = true;
                    break;
                default:
                    break;
            }
        }
        if (done)
        {
            std::lock_guard<std::mutex> guard(_lock);
            _choicePicks.erase(bot->GetGUID());
        }
        return;
    }

    // A bot with a real specialization is re-specced only out of a heal spec
    // while it quests alone; otherwise it keeps it, whatever happens to the class
    // counts.
    if (!IsInitialSpec(bot))
    {
        LeaveSoloHealerSpec(bot);
        return;
    }

    // The other state this policy owns: a bot that never chose a specialization is
    // still on the class's `Initial` pseudo-spec.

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

    AssignSpec(bot);
}

uint32 BotSpecMgr::ChooseSoloDamageSpec(uint8 charClass, uint32 healerSpec) const
{
    // The damage spec that wears the heal spec's main stat (Shadow, Balance,
    // Elemental, Devastation), so the intellect gear the bot carries stays
    // useful; else the class's diversity pick (Retribution, Windwalker).
    // `GetRoleSpecs` never offers Augmentation.
    std::vector<uint32> const candidates = GetRoleSpecs(charClass, ChrSpecializationRole::Dps);
    uint32 const mainStat = MainStatOf(healerSpec);
    uint32 best = 0;
    uint32 bestCount = std::numeric_limits<uint32>::max();
    for (uint32 specId : candidates)
    {
        if (MainStatOf(specId) != mainStat)
            continue;
        uint32 const count = GetSpecCount(charClass, specId);
        if (count < bestCount)
        {
            best = specId;
            bestCount = count;
        }
    }

    return best ? best : ChooseSpec(charClass, ChrSpecializationRole::Dps);
}

void BotSpecMgr::LeaveSoloHealerSpec(Player* bot)
{
    uint32 const current = uint32(bot->GetPrimarySpecialization());
    if (GetSpecRole(current) != ChrSpecializationRole::Healer)
        return;

    if (bot->GetLevel() < BotRotationMgr::BASELINE_MAX_LEVEL || bot->IsInCombat())
        return;

    // A pinned rotation is the operator's choice; a group (a premade party, a
    // finder run) and anything the finder holds (a queue entry, a seat, a parked
    // restore) keep the heal spec the seat or the party gave it.
    // A staged bot (`.bots mode staged`, a stage file's bots) keeps the spec its staging set.
    if (sBotRotationMgr->GetStoredBotRotation(bot->GetGUID()) || bot->GetGroup()
        || sBotLfgMgr->IsFinderOwned(bot->GetGUID()) || sBotPoolMgr->IsBotStaged(bot->GetGUID()))
        return;

    uint8 const charClass = bot->GetClass();
    uint32 const specId = ChooseSoloDamageSpec(charClass, current);
    if (!specId)
        return;

    if (sBotRotationMgr->TakeSpecialization(bot, specId) != BotRotationMgr::BotSpecTake::Took)
        return;

    NoteSpec(bot->GetGUID(), charClass, specId);
    bool const sameStat = MainStatOf(specId) == MainStatOf(current);
    BotEvent("Combat", "spec", "spec_set").Bot(bot).By("framework").UInt("from", current).UInt("to", specId)
        .Str("from_name", BotRotationMgr::GetSpecName(current)).Str("to_name", BotRotationMgr::GetSpecName(specId))
        .Str("why", "solo_questing").Str("role", RoleName(ChrSpecializationRole::Dps)).Bool("same_main_stat", sameStat)
        .Str("class_counts", DescribeCounts(*this, charClass, ChrSpecializationRole::Dps)).Emit();

    // The unseated gear pass only conjures missing weapon slots; the armour
    // still carries the heal spec's stats, so the new spec's set is provisioned once.
    sBotGearMgr->RequestSpecSet(bot, specId);
}

void BotSpecMgr::StopBot(ObjectGuid guid)
{
    // The decision cadence lives on the bot's `BotAI` and dies with it on logout; a bot stopped while it is
    // still in the world is reset here, which is what erasing its entry from the per-bot map did. Called on the world
    // thread (`BotMgr` logout), outside the map update, so touching this bot's state is not a race with its tick.
    if (Player* const player = ObjectAccessor::FindConnectedPlayer(guid))
        if (BotSpecState* const state = FindState(player))
            state->Reset();

    std::lock_guard<std::mutex> guard(_lock);
    // A PlayerChoice pick not yet held ends with the session.
    _choicePicks.erase(guid);
}

std::size_t BotSpecMgr::CountBotState(ObjectGuid guid, std::size_t& kept) const
{
    std::lock_guard<std::mutex> guard(_lock);
    kept = _bots.count(guid);
    return _choicePicks.count(guid);
}

BotSpecState* BotSpecMgr::FindState(Player const* bot)
{
    if (!bot)
        return nullptr;

    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    return ai ? &ai->SpecState() : nullptr;
}

BotSpecState& BotSpecMgr::StateFor(Player const* bot)
{
    if (BotSpecState* const state = FindState(bot))
        return *state;

    // The one caller is the bot's own tick (`BotAI::UpdateAI` -> `UpdateBot`); a caller without a `BotAI` gets a
    // state that remembers nothing, i.e. the answers of a bot that has just logged in.
    thread_local BotSpecState scratch;
    scratch.Reset();
    return scratch;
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

        uint32 const chosen = AssignSpec(bot);
        if (!chosen)
        {
            error = Trinity::StringFormat("Bot '{}' could not be given a specialization (no eligible spec, in combat, or pinned?).",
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

    uint32 const previousSpec = uint32(bot->GetPrimarySpecialization());
    switch (sBotRotationMgr->TakeSpecialization(bot, specId))
    {
        case BotRotationMgr::BotSpecTake::Took:
            NoteSpec(bot->GetGUID(), charClass, specId);
            BotEvent("Combat", "spec", "spec_set").Bot(bot).By("gm").UInt("from", previousSpec).UInt("to", specId)
                .Str("to_name", BotRotationMgr::GetSpecName(specId)).Str("why", "gm")
                .Str("class_counts", DescribeCounts(*this, charClass, spec->GetRole())).Emit();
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
