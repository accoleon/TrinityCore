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

#include "BotDb.h"
#include "BotPoolMgr.h"
#include "BotConfig.h"
#include "BotPerf.h"
#include "BotEventLog.h"
#include <chrono>
#include <limits>
#include <memory>
#include "Timer.h"
#include "BotQuestMgr.h"
#include "BotMgr.h"
#include "BattlenetAccountMgr.h"
#include "CharacterCache.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "StringFormat.h"
#include "WorldSession.h"
#include <algorithm>
#include <ranges>
#include <tuple>
#include <vector>

namespace
{
    /// How often the roster is compared with the live bot sessions.
    constexpr uint32 RECONCILE_INTERVAL_MS = 5000;
    /// How often the persisted roster is re-read, so a row enabled/disabled in
    /// the DB (or by `.bots login`/`logout`) is honoured without a restart.
    constexpr uint32 ROSTER_RELOAD_MS = 30000;
    /// A reload dropped because the roster changed meanwhile is asked for again after this.
    constexpr uint32 ROSTER_REREAD_MS = 1000;
    /// How long a login issued by the pool may take before it is judged. A bot
    /// login resolves its query holder in the next world tick, so this only ever
    /// expires for a login that cannot produce a player (e.g. a character whose
    /// row disappeared).
    constexpr uint32 LOGIN_GRACE_MS = 30000;
    /// Base retry delay; scaled by the failure count up to MAX_LOGIN_BACKOFF.
    constexpr uint32 LOGIN_RETRY_MS = 15000;
    constexpr uint32 MAX_LOGIN_BACKOFF = 8;
    /// Failed logins before a bot is parked (disabled) instead of retried.
    constexpr uint32 MAX_LOGIN_FAILURES = 6;
    /// Pool logins requested and not in the world yet, at most: the login queue enters a few per world tick
    /// (`BotMgr::DrainBotLogins`), so a bulk raise is requested a batch at a time and no queued login waits
    /// near LOGIN_GRACE_MS.
    constexpr uint32 MAX_LOGINS_IN_FLIGHT = 32;
    /// Runtime roster growth: one batch of at most GROW_BATCH creations every GROW_INTERVAL_MS.
    constexpr uint32 GROW_INTERVAL_MS = 200;
    /// Growth creations in flight at once (each waits on the account allocation and the database commits).
    constexpr uint32 GROW_IN_FLIGHT = 8;
}

BotPoolMgr* BotPoolMgr::instance()
{
    static BotPoolMgr instance;
    return &instance;
}

void BotPoolMgr::Initialize()
{
    _stopped = false;

    // The roster is loaded even when the framework is off: `.bots login` can put
    // a bot in the world either way, and `.bots list` reports the pool state.
    LoadRoster(true);
    LoadGameAccounts();

    if (!sBotConfig->Enabled)
        return;

    _configSeen = sBotConfig;
    ReadPoolConfig(_min, _max);
    _active = _min > 0 || _max > 0;

    // Bots created before the roster existed (or outside the framework) are
    // picked up from the shared Battle.net account, so no manual SQL is needed.
    AdoptExistingBots();

    if (!_active)
    {
        BotEvent("Debug", "startup", "pool").By("framework").Bool("active", false).UInt("roster", _roster.size()).Emit();
        return;
    }

    BotEvent("Debug", "startup", "pool").By("framework").Bool("active", true).UInt("min", _min).UInt("max", _max).UInt("roster", _roster.size()).Emit();

    EnsureMinimumRoster();
    StartPool();
}

void BotPoolMgr::Update(uint32 diff)
{
    BotPerf::Scope const perfScope(BotPerf::Id::PoolUpdate);
    if (_stopped)
        return;

    if (_active)
    {
        if (_reconcileTimer <= diff)
        {
            _reconcileTimer = RECONCILE_INTERVAL_MS;
            Reconcile();
        }
        else
            _reconcileTimer -= diff;
    }

    if (_reloadTimer <= diff)
    {
        _reloadTimer = ROSTER_RELOAD_MS;
        LoadRoster(false);
        ReloadPoolConfig();
    }
    else
        _reloadTimer -= diff;

    if (_rosterRead && _rosterRead->InvokeIfReady())
        _rosterRead.reset();

    // A config reload publishes a new snapshot: pick Min/Max up at once.
    if (static_cast<void const*>(sBotConfig) != _configSeen)
    {
        _configSeen = sBotConfig;
        ReloadPoolConfig();
    }

    if (!_growing.empty())
        AdvanceGrowth();

    if (_active && _min)
    {
        if (_growTimer <= diff)
        {
            _growTimer = GROW_INTERVAL_MS;
            GrowRoster();
        }
        else
            _growTimer -= diff;
    }

    // Pace the retries and collect the logins whose grace expired. The GUIDs are
    // collected first because judging one may insert into _logins.
    if (!_loginsPaced)
        return;
    _loginsPaced = false;
    std::vector<ObjectGuid> expired;
    for (auto& [guid, state] : _logins)
    {
        if (state.RetryIn)
        {
            state.RetryIn = state.RetryIn > diff ? state.RetryIn - diff : 0;
            _loginsPaced = true;
        }

        if (!state.Pending)
            continue;

        // The bot made it into the world: there is nothing left to judge, and the
        // "loading" count in `.bots list` drops as soon as the player is there
        // instead of lingering for the whole grace window.
        if (sBotMgr->IsBotLoggedIn(guid))
        {
            state.Pending = false;
            state.Failures = 0;
            continue;
        }

        _loginsPaced = true;
        state.PendingIn = state.PendingIn > diff ? state.PendingIn - diff : 0;
        if (!state.PendingIn)
        {
            state.Pending = false;
            expired.push_back(guid);
        }
    }

    for (ObjectGuid const& guid : expired)
    {
        auto itr = _logins.find(guid);
        if (itr == _logins.end())
            continue;

        if (sBotMgr->IsBotLoggedIn(guid))
            itr->second.Failures = 0;
        else
            RecordLoginFailure(guid, itr->second, "the login did not produce a player");
    }
}

void BotPoolMgr::Shutdown()
{
    _stopped = true;
}

void BotPoolMgr::ReadPoolConfig(uint32& min, uint32& max) const
{
    if (!sBotConfig->Enabled)
    {
        min = 0;
        max = 0;
        return;
    }

    min = uint32(sBotConfig->AutoLogin.Min);
    max = uint32(sBotConfig->AutoLogin.Max);
}

void BotPoolMgr::ReloadPoolConfig()
{
    uint32 min = 0;
    uint32 max = 0;
    ReadPoolConfig(min, max);
    if (min == _min && max == _max)
        return;

    BotEvent("Pool", "roster", "resized").By("framework").UInt("min_from", _min).UInt("min_to", min)
        .UInt("max_from", _max).UInt("max_to", max).Emit();
    _min = min;
    _max = max;
    _active = _min > 0 || _max > 0;

    // A larger Min is filled by `GrowRoster`; the event reports the gap it starts from.
    if (_active && _min > CountEnabled())
        BotEvent("Pool", "roster", "short").By("framework").UInt("short", _min - CountEnabled()).UInt("min", _min).Emit();
}

void BotPoolMgr::LoadRoster(bool wait)
{
    if (wait)
    {
        BotPerf::Scope const perfScope(BotPerf::Id::SyncRoster);
        TakeRoster(CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ROSTER)));
        return;
    }

    if (_rosterRead)
        return;
    _rosterReadAt = _rosterChanges;
    _rosterRead = BotDb::Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_ROSTER))
        .WithPreparedCallback([this](PreparedQueryResult result)
    {
        // The roster in memory is the authority: rows read before its last change are dropped and read again.
        if (_rosterReadAt == _rosterChanges)
            TakeRoster(std::move(result));
        else
            _reloadTimer = std::min(_reloadTimer, ROSTER_REREAD_MS);
    });
}

void BotPoolMgr::LoadGameAccounts()
{
    std::string ids;
    for (auto const& [guid, entry] : _roster)
        ids += (ids.empty() ? "" : ",") + std::to_string(entry.GameAccountId);
    if (ids.empty())
        return;

    if (QueryResult result = LoginDatabase.Query(Trinity::StringFormat("SELECT a.id AS account_id, a.username, b.id AS bnet_id, b.email FROM account a "
        "JOIN battlenet_accounts b ON b.id = a.battlenet_account WHERE a.id IN ({})", ids).c_str()))
        do
        {
            Field* fields = result->Fetch();
            NoteGameAccount(fields[0].GetUInt32(), fields[2].GetUInt32(), fields[3].GetString(), fields[1].GetString());
        } while (result->NextRow());
}

void BotPoolMgr::TakeRoster(PreparedQueryResult result)
{
    _roster.clear();

    if (result)
    {
        do
        {
            Field* fields = result->Fetch();

            BotRosterEntry entry;
            entry.Guid = ObjectGuid::Create<HighGuid::Player>(fields[0].GetUInt64());

            // A roster row whose character was erased (`.character erase`, a roster
            // reset) is not a bot any more: no slot, no login, no draft. Its game account is
            // reused by the next bot created, so logging the dead row in collides with it.
            if (!sCharacterCache->HasCharacterCacheEntry(entry.Guid))
                continue;
            entry.GameAccountId = fields[1].GetUInt32();
            entry.Enabled = fields[2].GetUInt8() != 0;
            entry.Staged = fields[3].GetUInt8() != 0;
            entry.PrimarySpecialization = fields[4].GetUInt32();
            entry.ChromieTimeExpansionId = fields[5].GetUInt32();
            entry.AverageItemLevel = fields[6].GetFloat();

            _roster[entry.Guid] = entry;
        } while (result->NextRow());
    }

    // Drop the retry bookkeeping of bots that left the roster.
    for (auto itr = _logins.begin(); itr != _logins.end();)
    {
        if (_roster.find(itr->first) == _roster.end())
            itr = _logins.erase(itr);
        else
            ++itr;
    }
}

void BotPoolMgr::AdoptExistingBots()
{
    // Bots live on dedicated game accounts under the shared Battle.net account
    // (Bot.Test.Email). Every character of those accounts that the roster does
    // not know yet becomes a pool member.
    std::string const email = sBotConfig->Test.Email;
    uint32 const bnetAccountId = Battlenet::AccountMgr::GetId(email);
    if (!bnetAccountId)
        return;

    LoginDatabasePreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_SEL_BNET_GAME_ACCOUNT_LIST_SMALL);
    stmt->setString(0, email);

    PreparedQueryResult accounts = LoginDatabase.Query(stmt);
    if (!accounts)
        return;

    uint32 adopted = 0;
    do
    {
        AdoptAccount((*accounts)[0].GetUInt32(), adopted);
    } while (accounts->NextRow());

    if (adopted)
        BotEvent("Debug", "startup", "pool_adopted").By("framework").UInt("adopted", adopted).Str("email", email).Emit();
}

void BotPoolMgr::AdoptAccount(uint32 gameAccountId, uint32& adopted)
{
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHAR_GUID_NAME_BY_ACC);
    stmt->setUInt32(0, gameAccountId);

    PreparedQueryResult rows = CharacterDatabase.Query(stmt);
    if (!rows)
        return;

    do
    {
        ObjectGuid guid = ObjectGuid::Create<HighGuid::Player>((*rows)[0].GetUInt64());
        if (_roster.find(guid) != _roster.end())
            continue;

        // A deleted character keeps its row until it is purged: skip it.
        CharacterCacheEntry const* cached = sCharacterCache->GetCharacterCacheByGuid(guid);
        if (!cached || cached->IsDeleted)
            continue;

        RegisterBot(guid, gameAccountId);
        ++adopted;
    } while (rows->NextRow());
}

std::vector<std::pair<uint8, uint8>> BotPoolMgr::AlliancePairs() const
{
    // The client's race list (ChrRaces, Alliance == 0) x the classes the server has
    // create info for; class 14 (Adventurer) is not a playable class.
    std::vector<std::pair<uint8, uint8>> pairs;
    for (ChrRacesEntry const* raceEntry : sChrRacesStore)
    {
        uint8 const race = uint8(raceEntry->ID);
        if (!race || Player::TeamIdForRace(race) != TEAM_ALLIANCE)
            continue;

        for (uint8 charClass = CLASS_WARRIOR; charClass < MAX_CLASSES; ++charClass)
            if (charClass != 14 && sObjectMgr->GetPlayerInfo(race, charClass))
                pairs.emplace_back(race, charClass);
    }

    std::sort(pairs.begin(), pairs.end());
    return pairs;
}

BotPoolCoverage BotPoolMgr::GetCoverage() const
{
    std::set<std::pair<uint8, uint8>> held;
    for (BotRosterEntry const& entry : std::ranges::views::values(_roster))
        if (CharacterCacheEntry const* cached = sCharacterCache->GetCharacterCacheByGuid(entry.Guid))
            held.emplace(cached->Race, cached->Class);

    BotPoolCoverage coverage;
    for (std::pair<uint8, uint8> const& pair : AlliancePairs())
    {
        ++coverage.Total;
        if (held.count(pair))
            ++coverage.Covered;
        else
            coverage.Missing.push_back(pair);
    }

    return coverage;
}

struct BotPoolMgr::GrowingBot
{
    std::shared_ptr<BotAccountTicket> Account;
    BotCharacterCreation Creation;
    std::string Name;
    uint8 NameRace = 0;   // the race whose NameGen pool gave the name
    uint8 Race = 0;
    uint8 Class = 0;
    uint8 Gender = 0;
    uint32 StartMs = 0;
    bool Begun = false;
};

void BotPoolMgr::AdvanceGrowth()
{
    sBotMgr->ProcessBotAccounts();

    // At most one character row per pass: Player::Create and SaveToDB run on the world thread.
    bool begunOne = false;
    for (auto itr = _growing.begin(); itr != _growing.end();)
    {
        GrowingBot& bot = **itr;
        bool done = false;
        if (!bot.Begun)
        {
            if (bot.Account->Done && !begunOne)
            {
                if (!bot.Account->Error.empty())
                    done = true;   // FinishBotAccount emitted the create_failed event
                else
                {
                    begunOne = true;
                    bot.Creation = sBotMgr->BeginBotCreationOnAccount(*bot.Account, bot.Name, bot.Race, bot.Class, bot.Gender,
                        sBotConfig->Test.UseNPE);
                    bot.Begun = true;
                    if (!bot.Creation.Error.empty())
                        done = true;
                    else if (bot.Creation.Ready)
                    {
                        RegisterBot(bot.Creation.Guid, bot.Creation.GameAccountId);
                        done = true;
                    }
                }
            }
        }
        else if (BotMgr::CharacterCreationCommitted(bot.Creation))
        {
            sBotMgr->FinishCharacterCreation(bot.Creation);
            done = true;
            if (bot.Creation.Ready)
            {
                RegisterBot(bot.Creation.Guid, bot.Creation.GameAccountId);
                BotEvent("Pool", "roster", "created").Guid(bot.Creation.Guid).By("framework").Str("name", bot.Name)
                    .Str("account", bot.Creation.GameAccountName).UInt("race", bot.Race).UInt("class", bot.Class)
                    .UInt("gender", bot.Gender).UInt("name_race", bot.NameRace).UInt("ms", getMSTimeDiff(bot.StartMs, getMSTime())).Str("source", "grow").Emit();
            }
        }

        if (done)
            itr = _growing.erase(itr);
        else
            ++itr;
    }
}

void BotPoolMgr::GrowRoster()
{
    if (_min <= CountEnabled() + _growing.size() || _growing.size() >= GROW_IN_FLIGHT)
        return;

    uint32 const before = uint32(_growing.size());
    EnsureMinimumRoster(GROW_IN_FLIGHT - before);

    // A pass that started nothing (no free name, a creation error) waits for the next roster reload
    // instead of retrying on every pass.
    if (_growing.size() == before)
        _growTimer = ROSTER_RELOAD_MS;
}

void BotPoolMgr::EnsureMinimumRoster(uint32 budget)
{
    if (!_min)
        return;

    auto const started = std::chrono::steady_clock::now();
    uint32 created = 0;

    if (!budget && sBotConfig->AutoLogin.CoverCombinations)
    {
        bool const useNPE = sBotConfig->Test.UseNPE;
        uint8 const testGender = uint8(sBotConfig->Test.Gender);
        uint32 index = 0;
        for (std::pair<uint8, uint8> const& pair : GetCoverage().Missing)
        {
            // Alternate the gender per created bot, starting from Bot.Test.Gender.
            uint8 const gender = uint8((testGender + index++) % 2);
            std::string name = sBotMgr->GenerateBotName(pair.first, gender);
            if (name.empty())
            {
                // Some races (Alliance Pandaren) have no NameGen rows: borrow the
                // names of the race's neutral twin.
                ChrRacesEntry const* raceEntry = sChrRacesStore.LookupEntry(pair.first);
                if (raceEntry && raceEntry->NeutralRaceID > 0)
                    name = sBotMgr->GenerateBotName(uint8(raceEntry->NeutralRaceID), gender);
            }
            if (name.empty())
            {
                BotEvent("Pool", "roster", "create_failed").By("framework").Str("reason", "no_free_name").UInt("race", pair.first)
                    .UInt("class", pair.second).UInt("gender", gender).Str("source", "cover").Emit();
                continue;
            }

            std::string error;
            BotCreationResult result = sBotMgr->CreateBot(name, pair.first, pair.second, gender, useNPE, error);
            if (!result.Ok())
            {
                BotEvent("Pool", "roster", "create_failed").By("framework").Str("reason", "create_bot").Str("name", name)
                    .UInt("race", pair.first).UInt("class", pair.second).UInt("gender", gender).Str("result", error).Str("source", "cover").Emit();
                continue;
            }

            ++created;
            BotEvent("Pool", "roster", "created").Guid(result.Guid).By("framework").Str("name", name).Str("account", result.GameAccountName)
                .UInt("race", pair.first).UInt("class", pair.second).UInt("gender", gender).Str("source", "cover").Emit();
        }

        BotPoolCoverage const coverage = GetCoverage();
        BotEvent("Pool", "roster", "coverage").By("framework").UInt("covered", coverage.Covered).UInt("total", coverage.Total).Emit();
    }

    // Overflow: spread over every Alliance (race, gender). Each new bot takes the class
    // the roster holds fewest of, restricted to classes with a (race, gender) that still has free
    // names; within the class the races rotate and the gender alternates.
    bool const useNPE = sBotConfig->Test.UseNPE;
    std::map<uint8, std::vector<uint8>> classRaces;
    {
        std::vector<std::pair<uint8, uint8>> const pairs = AlliancePairs();
        std::vector<uint8> const& wanted = sBotConfig->AutoLogin.RaceIds;
        std::vector<uint8> const& classes = sBotConfig->AutoLogin.ClassIds;
        // An empty class list keeps every class the races can play.
        auto classListed = [&](uint8 charClass)
        {
            return classes.empty() || std::find(classes.begin(), classes.end(), charClass) != classes.end();
        };
        if (wanted.empty())
        {
            for (std::pair<uint8, uint8> const& pair : pairs)
                if (classListed(pair.second))
                    classRaces[pair.second].push_back(pair.first);
        }
        else
        {
            // The listed races only, in list order; a race listed twice appears twice in the rotation.
            for (uint8 race : wanted)
                for (std::pair<uint8, uint8> const& pair : pairs)
                    if (pair.first == race && classListed(pair.second))
                        classRaces[pair.second].push_back(race);
        }
    }

    std::map<uint8, uint32> census = ClassCensus();   // read once; incremented locally
    for (std::shared_ptr<GrowingBot> const& bot : _growing)
        if (!bot->Creation.Ready)
            ++census[bot->Class];   // in flight: not in the roster yet
    for (auto const& entry : classRaces)
        census.emplace(entry.first, 0u);

    std::set<std::pair<uint8, uint8>> exhausted;       // (race, gender)
    std::map<std::pair<uint8, uint8>, uint32> emptyStreak;
    std::map<uint8, uint32>& raceCursor = _raceCursor;
    std::map<uint8, uint32>& genderCursor = _genderCursor;

    auto classHasFree = [&](uint8 charClass)
    {
        for (uint8 race : classRaces[charClass])
            for (uint8 gender = 0; gender < 2; ++gender)
                if (!exhausted.count({ race, gender }))
                    return true;
        return false;
    };

    bool stopped = false;
    for (uint32 count = CountEnabled() + (budget ? uint32(_growing.size()) : 0u); count < _min && (!budget || created < budget);)
    {
        // The class the roster holds fewest of that can still be created.
        uint8 charClass = 0;
        uint32 fewest = std::numeric_limits<uint32>::max();
        for (auto const& [cls, held] : census)
            if (classRaces.count(cls) && held < fewest && classHasFree(cls))
            {
                fewest = held;
                charClass = cls;
            }

        if (!charClass)
        {
            BotEvent("Pool", "roster", "create_failed").By("framework").Str("reason", "no_free_name_any").UInt("min", _min)
                .Str("source", "min").Emit();
            stopped = true;
            break;
        }

        // Next valid (race, gender) of the class in rotation.
        std::vector<uint8> const& races = classRaces[charClass];
        uint8 race = 0, gender = 0;
        bool found = false;
        for (uint32 tries = 0; tries < races.size() * 2 && !found; ++tries)
        {
            uint32 const r = raceCursor[charClass];
            uint8 const wantGender = uint8(genderCursor[charClass] % 2);
            for (uint8 g : { wantGender, uint8(1 - wantGender) })
            {
                if (!exhausted.count({ races[r % races.size()], g }))
                {
                    race = races[r % races.size()];
                    gender = g;
                    found = true;
                    break;
                }
            }
            if (!found)
                ++raceCursor[charClass];
        }
        if (!found)
            break;   // classHasFree said otherwise; cannot happen
        ++raceCursor[charClass];
        ++genderCursor[charClass];

        std::string name;
        uint8 nameRace = race;
        for (int attempt = 0; attempt < 2 && name.empty(); ++attempt)
        {
            name = sBotMgr->GenerateBotName(race, gender);
            if (name.empty())
            {
                ChrRacesEntry const* raceEntry = sChrRacesStore.LookupEntry(race);
                if (raceEntry && raceEntry->NeutralRaceID > 0)
                {
                    name = sBotMgr->GenerateBotName(uint8(raceEntry->NeutralRaceID), gender);
                    if (!name.empty())
                        nameRace = uint8(raceEntry->NeutralRaceID);
                }
            }
        }
        if (name.empty())
        {
            // The race's own names ran out: borrow from another Alliance race, same gender first.
            std::set<uint8> allianceRaces;
            for (std::pair<uint8, uint8> const& pair : AlliancePairs())
                allianceRaces.insert(pair.first);
            for (uint8 g : { gender, uint8(1 - gender) })
            {
                for (uint8 other : allianceRaces)
                {
                    if (other == race)
                        continue;
                    name = sBotMgr->GenerateBotName(other, g);
                    if (!name.empty())
                    {
                        nameRace = other;
                        break;
                    }
                }
                if (!name.empty())
                    break;
            }
        }
        if (name.empty())
        {
            // Two consecutive empty draws: GenerateBotName is random, one empty can be false.
            exhausted.insert({ race, gender });
            BotEvent("Pool", "roster", "exhausted").By("framework").UInt("race", race).UInt("gender", gender).Emit();
            continue;
        }

        if (budget)
        {
            // Runtime growth: the creation proceeds over the next ticks (`AdvanceGrowth`).
            auto bot = std::make_shared<GrowingBot>();
            bot->Account = sBotMgr->RequestBotAccount();
            bot->Name = name;
            bot->NameRace = nameRace;
            bot->Race = race;
            bot->Class = charClass;
            bot->Gender = gender;
            bot->StartMs = getMSTime();
            _growing.push_back(std::move(bot));
            ++census[charClass];
            ++count;
            ++created;
            continue;
        }

        std::string error;
        BotCreationResult result = sBotMgr->CreateBot(name, race, charClass, gender, useNPE, error);
        if (!result.Ok())
        {
            BotEvent("Pool", "roster", "create_failed").By("framework").Str("reason", "create_bot").Str("name", name)
                .UInt("race", race).UInt("class", charClass).UInt("gender", gender).Str("result", error).UInt("min", _min)
                .Str("source", "min").Emit();
            break;
        }

        ++census[charClass];
        ++count;
        ++created;
        BotEvent("Pool", "roster", "created").Guid(result.Guid).By("framework").Str("name", name).Str("account", result.GameAccountName)
            .UInt("race", race).UInt("class", charClass).UInt("gender", gender).UInt("name_race", nameRace).Str("source", "min").Emit();
    }

    uint64 const ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started).count();
    uint32 const enabled = CountEnabled();
    if (budget)
        return;   // growth reports each bot as it lands
    BotEvent("Pool", "roster", "filled").By("framework").UInt("ms", ms).UInt("created", created)
        .UInt("enabled", enabled).UInt("min", _min).Bool("stopped", stopped).Emit();
}

void BotPoolMgr::StartPool()
{
    uint32 const target = TargetOnline();
    uint32 index = 0;
    uint32 started = 0;

    for (auto const& [guid, entry] : _roster)
    {
        if (!entry.Enabled)
            continue;

        if (index++ >= target)
            break;

        // A bot stopped on a guide step keeps its slot and stays offline until
        // `.bots resume` - a restart does not log it back in.
        if (sBotQuestMgr->IsStepStopped(guid))
            continue;

        if (sBotMgr->IsBotLoggedIn(guid))
            ++started;
        // The rest come up through the reconcile, a batch at a time.
        else if (sBotMgr->CountBotLoginsInFlight() >= MAX_LOGINS_IN_FLIGHT)
            break;
        else if (AttemptLogin(entry))
            ++started;
    }

    BotEvent("Debug", "startup", "pool_online").By("framework").UInt("started", started).UInt("target", target).Emit();
}

void BotPoolMgr::Reconcile()
{
    // A pass logs bots in and out only while the world tick's login budget lasts (at least one each pass),
    // and keeps the logins in flight under MAX_LOGINS_IN_FLIGHT; what it leaves runs on the next tick's pass.
    bool acted = false;
    bool deferred = false;
    uint32 inFlight = sBotMgr->CountBotLoginsInFlight();
    auto const mayLogout = [&]()
    {
        if (acted && !sBotMgr->LoginBudgetLeft())
        {
            deferred = true;
            return false;
        }
        acted = true;
        return true;
    };
    auto const mayLogin = [&]()
    {
        if (inFlight >= MAX_LOGINS_IN_FLIGHT)
        {
            deferred = true;
            return false;
        }
        return mayLogout();
    };
    auto const login = [&](BotRosterEntry const& entry)
    {
        if (AttemptLogin(entry))
            ++inFlight;
    };

    // The roster disabled a bot that is still online: log it out. `.bots logout`
    // persists exactly this state, so the pool never fights an administrative
    // logout (or a bot parked after repeated login failures).
    for (auto const& entry : std::ranges::views::values(_roster))
    {
        // A held bot is exempt: the Dungeon Finder fill drafts a parked character
        // for a real player's wait (`WakeMember`) and holds it until the wait
        // releases it, and dropping the hold is what parks it again here.
        if (!entry.Enabled && !entry.Staged && !IsBotHeld(entry.Guid) && sBotMgr->IsBotLoggedIn(entry.Guid) && mayLogout())
        {
            sBotMgr->LogoutBot(entry.Guid, "roster_disabled", "framework");
        }
    }

    if (deferred)
        _reconcileTimer = 0;

    if (!_active)
        return;

    // The pool's desired online set is the first TargetOnline() enabled bots in
    // roster (guid) order. Working from that set instead of "is the count right"
    // keeps the reconcile deterministic: it cannot oscillate between logging a
    // bot in and out, and a session that exists but has no player yet (the login
    // is still loading) is already accounted for because the bot is in the set.
    uint32 const target = TargetOnline();
    uint32 index = 0;

    for (auto const& [guid, entry] : _roster)
    {
        // A staged bot sits outside the cap and the desired set. It is logged
        // in (again) only while its row is enabled and no guide stop keeps it out.
        if (entry.Staged)
        {
            if (entry.Enabled && !sBotMgr->IsBotLoggedIn(guid) && !sBotQuestMgr->IsStepStopped(guid))
            {
                auto staged = _logins.find(guid);
                if ((staged == _logins.end() || (!staged->second.Pending && !staged->second.RetryIn)) && mayLogin())
                    login(entry);
            }
            continue;
        }

        bool const held = IsBotHeld(guid);

        // A held bot (`SetBotHeld`) is wanted even when the roster has it disabled:
        // `Max` bounds idle pool growth, and a bot the Dungeon Finder fill has
        // seated in a real player's wait -- or is still creating for one, or woke
        // from the parked pool for one (`WakeMember`) -- is not
        // idle. Its hold is what the fill drops when the wait releases the seat, so
        // the surplus (and the park) return by themselves.
        //
        // `index` keeps counting the *enabled* rows only, exactly as before. A held
        // parked row is an addition to the desired set, not a member of it: it must
        // neither push an enabled member past `TargetOnline()` (the `else` branch
        // would log that member out) nor let a fresh *idle* enabled bot come up -
        // bounding idle growth is what `Max` is for.
        if (!entry.Enabled && !held)
            continue;

        bool const enabledInSet = entry.Enabled && index++ < target;
        bool const withinCap = enabledInSet || held;

        if (withinCap)
        {
            // Relogin on disconnect: an enabled bot of the desired set with no
            // live session is logged in again (also how a bot enabled in the DB
            // while the server runs is brought up).
            if (sBotMgr->IsBotLoggedIn(guid))
                continue;

            // A bot stopped on a guide step (`bot_stopped`) stays offline until
            // `.bots resume`; it keeps its slot in the desired set, so the stop does not bring
            // another bot up in its place. A GM can still `.bots login` it by hand.
            if (sBotQuestMgr->IsStepStopped(guid))
                continue;

            auto itr = _logins.find(guid);
            if (itr != _logins.end() && (itr->second.Pending || itr->second.RetryIn))
                continue;

            if (mayLogin())
                login(entry);
        }
        else if (sBotMgr->IsBotLoggedIn(guid))
        {
            // Max is a hard cap: a bot beyond it is logged out (Max was lowered). A bot a GM
            // logged in by name this session (`.bots login`) beyond the cap stays online until
            // its logout. Its enabled row still counts in the desired set, so one inside the
            // first TargetOnline() rows keeps a slot a higher-guid pool bot would have had.
            if (sBotMgr->IsGmLoginHeld(guid))
                continue;
            if (mayLogout())
                sBotMgr->LogoutBot(guid, "over_max", "framework");
        }
    }

    // A backlog is worked on every world tick until it is gone.
    if (deferred)
        _reconcileTimer = 0;
}

bool BotPoolMgr::AttemptLogin(BotRosterEntry const& entry)
{
    uint32 bnetAccountId = 0;
    std::string bnetEmail;
    if (!ResolveAccountIds(entry.GameAccountId, bnetAccountId, bnetEmail))
    {
        ParkBot(entry.Guid, "no_bnet_account", "game account not linked to a Battle.net account", 0, entry.GameAccountId);
        return false;
    }

    LoginState& state = _logins[entry.Guid];
    _loginsPaced = true;

    // A game account holds one session in World: a character whose account-mate is online waits, it
    // has not failed.
    ObjectGuid holder;
    if (sBotMgr->IsAccountInUse(entry.GameAccountId, entry.Guid, holder))
    {
        state.Pending = false;
        state.RetryIn = LOGIN_RETRY_MS;
        if (!state.Deferred || state.DeferredHolder != holder)
            BotEvent("Pool", "login", "deferred").Guid(entry.Guid).By("framework").Str("reason", "account_in_use")
                .UInt("account", entry.GameAccountId).Str("holder", holder.ToString()).Emit();
        state.Deferred = true;
        state.DeferredHolder = holder;
        return false;
    }
    state.Deferred = false;
    state.DeferredHolder = ObjectGuid::Empty;

    state.Pending = true;
    state.PendingIn = LOGIN_GRACE_MS;

    if (!sBotMgr->LoginBot(entry.GameAccountId, bnetAccountId, bnetEmail, entry.Guid, "pool", "framework"))
    {
        state.Pending = false;
        RecordLoginFailure(entry.Guid, state, "the login was refused");
        return false;
    }

    return true;
}

void BotPoolMgr::RecordLoginFailure(ObjectGuid guid, LoginState& state, std::string const& reason)
{
    ++state.Failures;
    state.RetryIn = LOGIN_RETRY_MS * std::min(state.Failures, MAX_LOGIN_BACKOFF);
    _loginsPaced = true;

    // A login that never produced a player still has a session in the world
    // session map: tear it down so the next attempt starts clean.
    if (sBotMgr->GetBotSession(guid) && !sBotMgr->IsBotLoggedIn(guid))
        sBotMgr->LogoutBot(guid, "login_failed", "framework");

    if (state.Failures >= MAX_LOGIN_FAILURES)
    {
        auto roster = _roster.find(guid);
        ParkBot(guid, "login_failed", reason, state.Failures, roster != _roster.end() ? roster->second.GameAccountId : 0);
        return;
    }

    BotEvent("Pool", "login", "failed").Guid(guid).By("framework").Str("reason", reason).UInt("attempt", state.Failures)
        .UInt("retry_s", state.RetryIn / 1000).Emit();
}

void BotPoolMgr::ParkBot(ObjectGuid guid, std::string const& reason, std::string const& detail, uint32 attempts, uint32 account)
{
    auto itr = _roster.find(guid);
    if (itr == _roster.end())
        return;

    BotEvent("Pool", "park", "parked").Guid(guid).By("framework").Str("kind", "roster").Str("reason", reason)
        .Str("detail", detail).UInt("attempts", attempts).UInt("account", account).Emit();
    SetBotEnabled(guid, itr->second.GameAccountId, false, "framework", {});   // the park.parked event is the record
}

void BotPoolMgr::RegisterBot(ObjectGuid guid, uint32 gameAccountId, bool staged)
{
    auto itr = _roster.find(guid);
    if (itr == _roster.end())
    {
        BotRosterEntry entry;
        entry.Guid = guid;
        entry.GameAccountId = gameAccountId;
        // A bot the framework created is a pool member.
        entry.Enabled = true;
        entry.Staged = staged;
        itr = _roster.emplace(guid, entry).first;
    }
    else if (gameAccountId)
        itr->second.GameAccountId = gameAccountId;

    if (staged)
    {
        itr->second.Staged = true;
        EraseHeld(guid);
    }

    WriteRosterRow(itr->second);
}

void BotPoolMgr::SetBotEnabled(ObjectGuid guid, uint32 gameAccountId, bool enabled, char const* by, std::string_view why)
{
    bool changed = false;
    auto itr = _roster.find(guid);
    if (itr == _roster.end())
    {
        changed = true;
        BotRosterEntry entry;
        entry.Guid = guid;
        entry.GameAccountId = gameAccountId;
        entry.Enabled = enabled;
        itr = _roster.emplace(guid, entry).first;
    }
    else
    {
        if (gameAccountId)
            itr->second.GameAccountId = gameAccountId;

        changed = itr->second.Enabled != enabled;
        itr->second.Enabled = enabled;
    }

    if (changed && !why.empty())
        BotEvent("Pool", "roster", enabled ? "enabled" : "disabled").Guid(guid).By(by).Str("why", why)
            .UInt("account", itr->second.GameAccountId).Emit();

    if (enabled)
        _logins[guid] = LoginState{};   // a fresh, immediate attempt
    else
        // A disabled bot has no seat to hold: `.bots logout` and a park are
        // administrative decisions, and the wait fill re-holds its bot if it is
        // still the one serving a wait.
        EraseHeld(guid);

    WriteRosterRow(itr->second);
}

bool BotPoolMgr::SetBotStaged(ObjectGuid guid, bool staged)
{
    auto itr = _roster.find(guid);
    if (itr == _roster.end())
        return false;

    itr->second.Staged = staged;
    if (staged)
        EraseHeld(guid);

    WriteRosterRow(itr->second);
    return true;
}

bool BotPoolMgr::IsBotStaged(ObjectGuid guid) const
{
    auto itr = _roster.find(guid);
    return itr != _roster.end() && itr->second.Staged;
}

bool BotPoolMgr::IsBotEnabled(ObjectGuid guid) const
{
    auto itr = _roster.find(guid);
    return itr != _roster.end() && itr->second.Enabled;
}

bool BotPoolMgr::IsInRoster(ObjectGuid guid) const
{
    return _roster.find(guid) != _roster.end();
}

void BotPoolMgr::ForgetBot(ObjectGuid guid)
{
    ++_rosterChanges;
    _roster.erase(guid);
    _logins.erase(guid);
    EraseHeld(guid);
}

void BotPoolMgr::SetBotHeld(ObjectGuid guid, bool held)
{
    std::lock_guard<std::mutex> lock(_heldMutex);
    if (held)
        _held.insert(guid);
    else
        _held.erase(guid);
}

void BotPoolMgr::EraseHeld(ObjectGuid guid)
{
    std::lock_guard<std::mutex> lock(_heldMutex);
    _held.erase(guid);
}

bool BotPoolMgr::IsBotHeld(ObjectGuid guid) const
{
    std::lock_guard<std::mutex> lock(_heldMutex);
    return _held.find(guid) != _held.end();
}

void BotPoolMgr::MarkBotLoginIssued(ObjectGuid guid)
{
    // The same grace a login the pool issued gets: the login holder resolves on a
    // following world tick, and this is the window the reconcile must not touch.
    LoginState& state = _logins[guid];
    _loginsPaced = true;
    state.Pending = true;
    state.PendingIn = LOGIN_GRACE_MS;
}

void BotPoolMgr::MarkBotLogin(ObjectGuid guid)
{
    if (_roster.find(guid) == _roster.end())
        return;

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_BOT_ROSTER_LOGIN);
    stmt->setUInt64(0, guid.GetCounter());
    BotDb::Execute(stmt);
}

void BotPoolMgr::SetRosterChromieTime(ObjectGuid guid, uint32 chromieTimeExpansionId)
{
    auto itr = _roster.find(guid);
    if (itr == _roster.end())
        return;
    ++_rosterChanges;
    itr->second.ChromieTimeExpansionId = chromieTimeExpansionId;
}

void BotPoolMgr::MarkBotLogout(ObjectGuid guid, uint32 primarySpecialization, uint32 chromieTimeExpansionId, float averageItemLevel)
{
    auto itr = _roster.find(guid);
    if (itr == _roster.end())
        return;

    ++_rosterChanges;
    itr->second.PrimarySpecialization = primarySpecialization;
    itr->second.ChromieTimeExpansionId = chromieTimeExpansionId;
    itr->second.AverageItemLevel = averageItemLevel;

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_BOT_ROSTER_LOGOUT);
    stmt->setFloat(0, averageItemLevel);
    stmt->setUInt64(1, guid.GetCounter());
    BotDb::Execute(stmt);
}

std::size_t BotPoolMgr::CountBotState(ObjectGuid guid, std::size_t& kept) const
{
    std::size_t heldCount;
    {
        std::lock_guard<std::mutex> lock(_heldMutex);
        heldCount = _held.count(guid);
    }
    std::size_t growingCount = std::ranges::count_if(_growing, [&](std::shared_ptr<GrowingBot> const& bot) { return bot->Creation.Guid == guid; });
    kept = _roster.count(guid) + _logins.count(guid) + heldCount + growingCount;
    return 0;
}

void BotPoolMgr::WriteRosterRow(BotRosterEntry const& entry)
{
    ++_rosterChanges;
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPS_BOT_ROSTER);
    stmt->setUInt64(0, entry.Guid.GetCounter());
    stmt->setUInt32(1, entry.GameAccountId);
    stmt->setUInt8(2, entry.Enabled ? 1 : 0);
    stmt->setUInt8(3, entry.Staged ? 1 : 0);
    BotDb::Execute(stmt);
}

bool BotPoolMgr::ResolveAccountIds(uint32 gameAccountId, uint32& bnetAccountId, std::string& bnetEmail)
{
    if (auto const known = _gameAccounts.find(gameAccountId); known != _gameAccounts.end())
    {
        bnetAccountId = known->second.BnetAccountId;
        bnetEmail = known->second.BnetEmail;
        return true;
    }

    BotPerf::Scope const perfScope(BotPerf::Id::SyncBotAccount);
    std::string name;
    bnetAccountId = Battlenet::AccountMgr::GetIdByGameAccount(gameAccountId);
    if (!bnetAccountId || !Battlenet::AccountMgr::GetName(bnetAccountId, bnetEmail) || !AccountMgr::GetName(gameAccountId, name))
        return false;

    NoteGameAccount(gameAccountId, bnetAccountId, bnetEmail, name);
    return true;
}

void BotPoolMgr::NoteGameAccount(uint32 gameAccountId, uint32 bnetAccountId, std::string const& bnetEmail, std::string const& name)
{
    _gameAccounts.insert_or_assign(gameAccountId, GameAccount{ bnetAccountId, bnetEmail, name });
}

bool BotPoolMgr::GameAccountName(uint32 gameAccountId, std::string& name)
{
    if (auto const known = _gameAccounts.find(gameAccountId); known != _gameAccounts.end())
    {
        name = known->second.Name;
        return true;
    }

    BotPerf::Scope const perfScope(BotPerf::Id::SyncBotAccount);
    return AccountMgr::GetName(gameAccountId, name);
}

uint32 BotPoolMgr::CountEnabled() const
{
    return uint32(std::ranges::count_if(_roster, [](auto const& entry) { return entry.second.Enabled && !entry.second.Staged; }));
}

uint32 BotPoolMgr::CountOnlineEnabled() const
{
    return uint32(std::ranges::count_if(_roster, [](auto const& entry)
    {
        return entry.second.Enabled && !entry.second.Staged && sBotMgr->IsBotLoggedIn(entry.first);
    }));
}

uint32 BotPoolMgr::CountPendingLogins() const
{
    return uint32(std::ranges::count_if(_logins, [this](auto const& entry)
    {
        return entry.second.Pending && IsBotEnabled(entry.first);
    }));
}

uint32 BotPoolMgr::TargetOnline() const
{
    uint32 const enabled = CountEnabled();
    if (!_max)
        return enabled;

    return std::min(_max, enabled);
}

BotPoolStatus BotPoolMgr::GetStatus() const
{
    BotPoolStatus status;
    status.Active = IsActive();
    status.Min = _min;
    status.Max = _max;
    status.RosterSize = uint32(_roster.size());
    status.Enabled = CountEnabled();
    status.Online = CountOnlineEnabled();
    status.Pending = CountPendingLogins();
    return status;
}

std::map<uint8, uint32> BotPoolMgr::ClassCensus() const
{
    std::map<uint8, uint32> census;
    for (auto const& [guid, entry] : _roster)
        if (CharacterCacheEntry const* cached = sCharacterCache->GetCharacterCacheByGuid(guid))
            ++census[cached->Class];

    return census;
}

std::vector<BotPoolIdleMember> BotPoolMgr::IdleMembers() const
{
    std::vector<BotPoolIdleMember> members;
    for (auto const& [guid, entry] : _roster)
    {
        if (sBotMgr->IsBotLoggedIn(guid) || sBotQuestMgr->IsStepStopped(guid))
            continue;   // a stopped bot is not drafted either

        auto state = _logins.find(guid);
        if (state != _logins.end() && (state->second.Pending || state->second.RetryIn))
            continue;

        CharacterCacheEntry const* cached = sCharacterCache->GetCharacterCacheByGuid(guid);
        if (!cached || cached->IsDeleted)
            continue;

        members.push_back(BotPoolIdleMember{ guid, cached->Name, cached->Class, cached->Race, cached->Level, entry.PrimarySpecialization, entry.ChromieTimeExpansionId, entry.AverageItemLevel });
    }

    return members;
}

bool BotPoolMgr::WakeMember(ObjectGuid guid, std::string& why)
{
    auto itr = _roster.find(guid);
    if (itr == _roster.end())
    {
        why = "the roster does not hold it";
        return false;
    }

    if (sBotMgr->IsBotLoggedIn(guid))
    {
        why = "it is already online";
        return false;
    }

    LoginState& state = _logins[guid];
    if (state.Pending)
    {
        why = "a login for it is already in flight";
        return false;
    }

    if (state.RetryIn)
    {
        why = Trinity::StringFormat("its login is backing off for {} ms after a failure", state.RetryIn);
        return false;
    }

    // Held *before* the login: the reconcile runs on its own clock and would
    // otherwise log a bot outside the desired online set (a parked row, a pool at
    // Bot.AutoLogin.Max) straight back out with the seat it was woken for.
    SetBotHeld(guid, true);

    if (!AttemptLogin(itr->second))
    {
        why = "the login was refused";
        return false;
    }

    return true;
}
