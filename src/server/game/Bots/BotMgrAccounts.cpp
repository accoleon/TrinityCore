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

#include "BotMgrInternal.h"
#include "BotConfig.h"
#include "BotPerf.h"
#include "BotPoolMgr.h"
#include "BotQuestMgr.h"
#include "BotRotationMgr.h"

namespace
{
    // The highest game account index on one Battle.net account (`account.battlenet_index` is a smallint unsigned).
    constexpr uint16 BOT_MAX_GAME_ACCOUNT_INDEX = 65535;

    // Game accounts are named "<bnetAccountId>#<index>" (see
    // Battlenet::AccountMgr::CreateBattlenetAccount / AccountMgr::CreateAccount).
    std::string MakeGameAccountName(uint32 bnetAccountId, uint16 index)
    {
        return std::to_string(bnetAccountId) + "#" + std::to_string(index);
    }
}


uint32 BotMgr::EnsureBattlenetAccount(std::string const& email, std::string const& password, char const* by)
{
    uint32 bnetAccountId = Battlenet::AccountMgr::GetId(email);
    if (bnetAccountId)
        return bnetAccountId;

    std::string firstGameAccountName;
    AccountOpResult result = Battlenet::AccountMgr::CreateBattlenetAccount(email, password, true, &firstGameAccountName);
    if (result != AccountOpResult::AOR_OK)
    {
        BotEvent("Pool", "roster", "create_failed").By(by).Str("reason", "bnet_account").Str("email", email).UInt("result", uint32(result)).Emit();
        return 0;
    }

    bnetAccountId = Battlenet::AccountMgr::GetId(email);
    if (!bnetAccountId)
        BotEvent("Pool", "roster", "create_failed").By(by).Str("reason", "bnet_lookup").Str("email", email).Emit();
    else
        BotEvent("Pool", "roster", "account_created").By(by).Str("kind", "bnet").Str("email", email)
            .UInt("account", bnetAccountId).Str("first_game_account", firstGameAccountName).Emit();

    return bnetAccountId;
}

uint32 BotMgr::EnsureBotGameAccount(uint32 bnetAccountId, std::string const& email, std::string const& password,
    std::string const& botName, std::string& gameAccountName, char const* by)
{
    BotPerf::Scope const perfScope(BotPerf::Id::SyncBotAccount);
    // 1) The character already exists: its game account is authoritative.
    if (CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(botName))
    {
        if (AccountMgr::GetName(entry->AccountId, gameAccountName))
            return entry->AccountId;
    }

    // 2) Reuse an empty game account of this Battle.net account (e.g. one left
    //    behind by an earlier failed character creation) so they do not pile up.
    LoginDatabasePreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_SEL_BNET_GAME_ACCOUNT_LIST_SMALL);
    stmt->setString(0, email);
    if (PreparedQueryResult result = LoginDatabase.Query(stmt))
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 accountId = fields[0].GetUInt32();
            // An account an asynchronous allocation holds is not free (`RequestBotAccount`).
            if (_reservedAccounts.contains(accountId))
                continue;
            if (AccountMgr::GetCharactersCount(accountId) == 0)
            {
                auto pendingIt = _pendingCreationAccounts.find(accountId);
                if (pendingIt != _pendingCreationAccounts.end())
                {
                    if (!pendingIt->second.Pending.expired() || _accountInFlight)
                        continue;
                    _pendingCreationAccounts.erase(pendingIt);
                }
                ObjectGuid holder;
                if (IsAccountInUse(accountId, ObjectGuid::Empty, holder))
                    continue;
                gameAccountName = fields[1].GetString();
                return accountId;
            }
        } while (result->NextRow());
    }

    // 3) Otherwise create a fresh game account for this bot.
    uint32 index = uint32(Battlenet::AccountMgr::GetMaxIndex(bnetAccountId)) + 1;
    // The index an asynchronous allocation is committing is taken, though the row is not readable yet.
    if (_allocatingIndex.first == bnetAccountId && index <= _allocatingIndex.second)
        index = _allocatingIndex.second + 1;
    if (index > BOT_MAX_GAME_ACCOUNT_INDEX)
    {
        BotEvent("Pool", "roster", "create_failed").By(by).Str("reason", "game_account").Str("name", botName)
            .Str("error", "the shared bot Battle.net account has no free game account index").Emit();
        gameAccountName.clear();
        return 0;
    }
    gameAccountName = MakeGameAccountName(bnetAccountId, uint16(index));
    std::string gameAccountPassword = password.substr(0, MAX_PASS_STR);
    AccountOpResult createResult = sAccountMgr->CreateAccount(gameAccountName, gameAccountPassword, email, bnetAccountId, index);
    if (createResult != AccountOpResult::AOR_OK)
    {
        BotEvent("Pool", "roster", "create_failed").By(by).Str("reason", "game_account").Str("name", botName)
            .Str("account_name", gameAccountName).UInt("result", uint32(createResult)).Emit();
        gameAccountName.clear();
        return 0;
    }

    uint32 const newAccountId = AccountMgr::GetId(gameAccountName);
    BotEvent("Pool", "roster", "account_created").By(by).Str("kind", "game").Str("name", botName)
        .UInt("account", newAccountId).UInt("bnet_account", bnetAccountId).Emit();
    return newAccountId;
}

std::string BotMgr::GenerateBotName(uint8 race, uint8 gender)
{
    if (gender >= GENDER_NONE)
        return {};

    // The client's "randomize" button picks from NameGen.db2; use the same data
    // so the generated names match what a human creating the character would
    // see. Retry because a single draw can be reserved or already taken.
    for (uint32 attempt = 0; attempt < 50; ++attempt)
    {
        std::string name(sDB2Manager.GetNameGenEntry(race, gender, NameType::Name));
        if (name.empty())
            continue;

        std::string normalized = name;
        if (!normalizePlayerName(normalized))
            continue;

        if (ObjectMgr::CheckPlayerName(normalized, sWorld->GetDefaultDbcLocale(), true) != CHAR_NAME_SUCCESS)
            continue;

        if (sCharacterCache->GetCharacterCacheByName(normalized))
            continue;

        return normalized;
    }

    return {};
}

BotCreationResult BotMgr::CreateBot(std::string const& name, uint8 race, uint8 charClass, uint8 gender, bool useNPE,
    std::string& error, char const* by)
{
    BotCreationResult result;

    std::string const email = sBotConfig->Test.Email;
    std::string const password = sBotConfig->Test.Password;

    std::string normalizedName = name;
    if (!normalizePlayerName(normalizedName))
    {
        error = "Invalid character name.";
        return result;
    }

    uint32 bnetAccountId = EnsureBattlenetAccount(email, password, by);
    if (!bnetAccountId)
    {
        error = "Could not create or find the shared bot Battle.net account.";
        return result;
    }

    // Already created? Return the existing character and its account.
    if (CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(normalizedName))
    {
        if (AccountMgr::GetName(entry->AccountId, result.GameAccountName))
        {
            result.Guid = entry->Guid;
            result.GameAccountId = entry->AccountId;
            result.BnetAccountId = Battlenet::AccountMgr::GetIdByGameAccount(entry->AccountId);
            sBotPoolMgr->RegisterBot(result.Guid, result.GameAccountId);
            return result;
        }
    }

    std::string gameAccountName;
    uint32 gameAccountId = EnsureBotGameAccount(bnetAccountId, email, password, normalizedName, gameAccountName, by);
    if (!gameAccountId)
    {
        error = "Could not allocate a game account for the bot.";
        return result;
    }

    ObjectGuid guid = EnsureCharacter(gameAccountId, bnetAccountId, email, normalizedName, race, charClass, gender, useNPE, by);
    if (guid.IsEmpty())
    {
        error = "Character creation failed (see the server log).";
        return result;
    }

    result.Guid = guid;
    result.GameAccountId = gameAccountId;
    result.BnetAccountId = bnetAccountId;
    result.GameAccountName = gameAccountName;
    result.Created = true;

    // Every bot the framework creates joins the persisted roster, so the pool
    // can find it again without re-deriving the bot set from its account.
    sBotPoolMgr->RegisterBot(result.Guid, result.GameAccountId);
    return result;
}

std::vector<BotInfo> BotMgr::GetBotInfos() const
{
    std::vector<BotInfo> infos;
    infos.reserve(_botSessions.size());

    for (auto const& entry : _botSessions)
    {
        WorldSession* session = entry.second;
        // A self-bot is a client's character: never a pool bot, a fill candidate or a roster entry.
        if (IsSelfBot(entry.first))
            continue;
        BotInfo info;
        info.Guid = entry.first;
        info.GameAccountId = session->GetAccountId();
        info.GameAccountName = session->GetAccountName();

        if (Player* player = session->GetPlayer())
        {
            info.Name = player->GetName();
            info.InWorld = true;
            info.Goal = GetBotGoal(player);
            info.RotationSpec = sBotRotationMgr->GetRotationSpec(player);
            info.Frontier = sBotQuestMgr->GetFrontier(player);
        }
        else if (CharacterCacheEntry const* cached = sCharacterCache->GetCharacterCacheByGuid(entry.first))
            info.Name = cached->Name;

        infos.push_back(info);
    }

    return infos;
}

/// The in-flight half of a character creation (see `BotMgr::BeginBotCreation`):
/// the queued player and its throwaway session, plus the two commits nobody has
/// waited on yet. Held by `BotCharacterCreation::Pending` - a `shared_ptr` because
/// the caller keeps the creation in its own container while the commits land.
struct BotPendingCharacter
{
    BotPendingCharacter(std::shared_ptr<Player> newChar, WorldSession* session, TransactionCallback characterCommit,
        TransactionCallback loginCommit, bool npe)
        : NewChar(std::move(newChar)), Session(session), CharacterCommit(std::move(characterCommit)),
          LoginCommit(std::move(loginCommit)), Npe(npe) { }

    std::shared_ptr<Player> NewChar;
    WorldSession* Session = nullptr;
    TransactionCallback CharacterCommit;
    TransactionCallback LoginCommit;
    /// The create mode of the queued row, for the log line `FinishCharacterCreation`
    /// writes.
    bool Npe = false;
};

ObjectGuid BotMgr::EnsureCharacter(uint32 gameAccountId, uint32 bnetAccountId, std::string const& bnetEmail,
    std::string const& name, uint8 race, uint8 charClass, uint8 gender, bool useNPE, char const* by)
{
    // The create path that waits, deliberately: this runs from `.bots create` and
    // from the pool's startup creation, where the login that follows immediately
    // must see the committed row - it waits on the same two futures the core's own
    // character-create handler relies on. A caller inside the world tick uses
    // `BeginBotCreation` and polls `CharacterCreationCommitted`.
    BotCharacterCreation creation;
    creation.GameAccountId = gameAccountId;
    creation.BnetAccountId = bnetAccountId;
    creation.Name = name;
    creation.By = by;
    BeginCharacterCreation(creation, gameAccountId, bnetAccountId, bnetEmail, name, race, charClass, gender, useNPE);

    if (!creation.Error.empty())
        return ObjectGuid::Empty;

    if (creation.Ready)
        return creation.Guid;

    if (creation.Pending)
    {
        creation.Pending->CharacterCommit.m_future.wait();
        creation.Pending->LoginCommit.m_future.wait();
    }

    FinishCharacterCreation(creation);
    return creation.Guid;
}

BotCharacterCreation BotMgr::BeginBotCreation(std::string const& name, uint8 race, uint8 charClass, uint8 gender, bool useNPE, char const* by)
{
    BotCharacterCreation creation;
    creation.By = by;

    std::string const email = sBotConfig->Test.Email;
    std::string const password = sBotConfig->Test.Password;

    std::string normalizedName = name;
    if (!normalizePlayerName(normalizedName))
    {
        creation.Error = "Invalid character name.";
        return creation;
    }

    creation.Name = normalizedName;

    creation.BnetAccountId = EnsureBattlenetAccount(email, password, by);
    if (!creation.BnetAccountId)
    {
        creation.Error = "Could not create or find the shared bot Battle.net account.";
        return creation;
    }

    creation.GameAccountId = EnsureBotGameAccount(creation.BnetAccountId, email, password, normalizedName, creation.GameAccountName, by);
    if (!creation.GameAccountId)
    {
        creation.Error = "Could not allocate a game account for the bot.";
        return creation;
    }

    BeginCharacterCreation(creation, creation.GameAccountId, creation.BnetAccountId, email, normalizedName,
        race, charClass, gender, useNPE);
    return creation;
}

std::shared_ptr<BotAccountTicket> BotMgr::RequestBotAccount(char const* by)
{
    std::shared_ptr<BotAccountTicket> ticket = std::make_shared<BotAccountTicket>();
    ticket->By = by;
    ticket->Email = sBotConfig->Test.Email;
    _accountQueue.push_back(ticket);
    return ticket;
}

void BotMgr::ProcessBotAccounts()
{
    _accountQueries.ProcessReadyCallbacks();
    _accountCommits.ProcessReadyCallbacks();
    if (_accountInFlight || _accountQueue.empty())
        return;
    _accountInFlight = std::move(_accountQueue.front());
    _accountQueue.pop_front();
    AllocateBotAccount();
}

void BotMgr::FinishBotAccount(std::string error, uint32 gameAccountId, std::string const& gameAccountName)
{
    std::shared_ptr<BotAccountTicket> ticket = std::move(_accountInFlight);
    _allocatingIndex = { 0, 0 };
    if (!ticket)
        return;
    ticket->Error = std::move(error);
    if (ticket->Error.empty())
    {
        ticket->GameAccountId = gameAccountId;
        ticket->GameAccountName = gameAccountName;
        // Reserved before the ticket says done: no other creation path hands the account out from here.
        _reservedAccounts.insert(gameAccountId);
    }
    else
        BotEvent("Pool", "roster", "create_failed").By(ticket->By).Str("reason", "async_account").Str("error", ticket->Error).Emit();
    ticket->Done = true;
}

void BotMgr::AllocateBotAccount()
{
    std::string email = _accountInFlight->Email;
    std::string const password = sBotConfig->Test.Password;
    Utf8ToUpperOnlyLatin(email);
    std::string escaped = email;
    LoginDatabase.EscapeString(escaped);

    // The shared Battle.net account with its game accounts (id, name, index).
    _accountQueries.AddCallback(LoginDatabase.AsyncQuery(Trinity::StringFormat(
        "SELECT b.id AS bnet_id, a.id AS account_id, a.username, a.battlenet_index FROM battlenet_accounts b LEFT JOIN account a ON a.battlenet_account = b.id WHERE b.email = '{}'",
        escaped).c_str()).WithCallback([this, email, password](QueryResult result)
    {
        if (!_accountInFlight)
            return;
        if (!result)
        {
            // The shared Battle.net account is made once per login database: that first creation stays the synchronous
            // `EnsureBattlenetAccount` (its SRP registration and id read); every later allocation finds it above.
            if (!EnsureBattlenetAccount(_accountInFlight->Email, password, _accountInFlight->By))
            {
                FinishBotAccount("Could not create or find the shared bot Battle.net account.");
                return;
            }
            AllocateBotAccount();
            return;
        }

        struct Candidate { uint32 Id; std::string Name; };
        uint32 bnetId = 0;
        uint16 maxIndex = 0;
        std::vector<Candidate> accounts;
        do
        {
            Field* fields = result->Fetch();
            bnetId = fields[0].GetUInt32();
            if (fields[1].IsNull())
                continue;
            accounts.push_back({ fields[1].GetUInt32(), fields[2].GetString() });
            maxIndex = std::max<uint16>(maxIndex, fields[3].GetUInt16());
        } while (result->NextRow());
        _accountInFlight->BnetAccountId = bnetId;

        auto create = [this, bnetId, maxIndex, email, password]()
        {
            // A new game account at the Battle.net account's next index, committed asynchronously, its id read back. The
            // index is held in `_allocatingIndex` until then, so `EnsureBotGameAccount` never takes it.
            if (maxIndex >= BOT_MAX_GAME_ACCOUNT_INDEX)
            {
                FinishBotAccount("the shared bot Battle.net account has no free game account index");
                return;
            }
            uint16 const index = maxIndex + 1;
            _allocatingIndex = { bnetId, index };
            std::string name = MakeGameAccountName(bnetId, index);
            std::string pass = password.substr(0, MAX_PASS_STR);
            Utf8ToUpperOnlyLatin(name);
            Utf8ToUpperOnlyLatin(pass);
            auto [salt, verifier] = Trinity::Crypto::SRP6::MakeRegistrationData<Trinity::Crypto::SRP::GruntSRP6>(name, pass);
            std::string escapedName = name, escapedEmail = email;
            LoginDatabase.EscapeString(escapedName);
            LoginDatabase.EscapeString(escapedEmail);
            LoginDatabaseTransaction trans = LoginDatabase.BeginTransaction();
            trans->Append(Trinity::StringFormat("INSERT INTO account (username, salt, verifier, reg_mail, email, joindate, battlenet_account, battlenet_index) "
                "VALUES ('{}', X'{}', X'{}', '{}', '{}', NOW(), {}, {})", escapedName, ByteArrayToHexStr(salt), ByteArrayToHexStr(verifier),
                escapedEmail, escapedEmail, bnetId, uint32(index)).c_str());
            trans->Append(LoginDatabase.GetPreparedStatement(LOGIN_INS_REALM_CHARACTERS_INIT));
            _accountCommits.AddCallback(LoginDatabase.AsyncCommitTransaction(trans)).AfterComplete([this, name, escapedName, bnetId](bool success)
            {
                if (!success)
                {
                    FinishBotAccount(Trinity::StringFormat("the game account '{}' could not be created", name));
                    return;
                }
                _accountQueries.AddCallback(LoginDatabase.AsyncQuery(Trinity::StringFormat("SELECT id FROM account WHERE username = '{}'", escapedName).c_str())
                    .WithCallback([this, name, bnetId](QueryResult idResult)
                {
                    if (!idResult)
                    {
                        FinishBotAccount(Trinity::StringFormat("the game account '{}' was committed but is not found", name));
                        return;
                    }
                    uint32 const id = (*idResult)[0].GetUInt32();
                    BotEvent("Pool", "roster", "account_created").By(_accountInFlight ? _accountInFlight->By : "framework").Str("kind", "game")
                        .Str("mode", "async").Str("name", name).UInt("account", id).UInt("bnet_account", bnetId).Emit();
                    FinishBotAccount({}, id, name);
                }));
            });
        };

        if (accounts.empty())
        {
            create();
            return;
        }

        // The game accounts that hold no character are reused, as `EnsureBotGameAccount` reuses them.
        std::string ids;
        for (Candidate const& candidate : accounts)
            ids += (ids.empty() ? "" : ",") + std::to_string(candidate.Id);
        uint64 const querySeq = ++_accountSeq;
        _accountQueries.AddCallback(CharacterDatabase.AsyncQuery(Trinity::StringFormat("SELECT DISTINCT account FROM characters WHERE account IN ({})", ids).c_str())
            .WithCallback([this, accounts, create, querySeq](QueryResult used)
        {
            if (!_accountInFlight)
                return;
            std::set<uint32> holding;
            if (used)
                do
                    holding.insert((*used)[0].GetUInt32());
                while (used->NextRow());
            for (Candidate const& candidate : accounts)
            {
                if (holding.contains(candidate.Id) || _reservedAccounts.contains(candidate.Id))
                    continue;
                if (auto pending = _pendingCreationAccounts.find(candidate.Id); pending != _pendingCreationAccounts.end())
                {
                    PendingAccount& entry = pending->second;
                    if (!entry.Pending.expired())
                        continue;
                    if (!entry.ReleasedSeq)
                        entry.ReleasedSeq = ++_accountSeq;
                    if (entry.ReleasedSeq >= querySeq)
                    {
                        BotEvent("Pool", "roster", "account_held").By(_accountInFlight->By).UInt("account", candidate.Id)
                            .Str("reason", "stale_snapshot").Emit();
                        continue;
                    }
                    _pendingCreationAccounts.erase(pending);
                }
                ObjectGuid holder;
                if (IsAccountInUse(candidate.Id, ObjectGuid::Empty, holder))
                    continue;
                FinishBotAccount({}, candidate.Id, candidate.Name);
                return;
            }
            create();
        }));
    }));
}

BotCharacterCreation BotMgr::BeginBotCreationOnAccount(BotAccountTicket const& ticket, std::string const& name, uint8 race, uint8 charClass,
    uint8 gender, bool useNPE)
{
    BotCharacterCreation creation;
    creation.By = ticket.By;
    creation.BnetAccountId = ticket.BnetAccountId;
    creation.GameAccountId = ticket.GameAccountId;
    creation.GameAccountName = ticket.GameAccountName;
    std::string normalizedName = name;
    if (!normalizePlayerName(normalizedName))
    {
        ReleaseBotAccount(ticket);
        creation.Error = "Invalid character name.";
        return creation;
    }
    creation.Name = normalizedName;
    BeginCharacterCreation(creation, ticket.GameAccountId, ticket.BnetAccountId, ticket.Email, normalizedName, race, charClass, gender, useNPE,
        &ticket.GameAccountName);
    // From here the pending row holds the account (`_pendingCreationAccounts`), or the creation failed and it is free again.
    ReleaseBotAccount(ticket);
    return creation;
}

void BotMgr::ReleaseBotAccount(BotAccountTicket const& ticket)
{
    _reservedAccounts.erase(ticket.GameAccountId);
}

bool BotMgr::CharacterCreationCommitted(BotCharacterCreation const& creation)
{
    if (!creation.Pending)
        return true;        // nothing pending: it already existed, or it failed

    // `wait_for(0)` is the non-blocking form of the question: the commit is
    // completed by the database worker's own thread, so asking here never touches
    // the database again - it only reads a future that may already be set. This is
    // what lets the world tick hold a creation open over several ticks instead of
    // waiting on the round trip.
    return creation.Pending->CharacterCommit.m_future.wait_for(std::chrono::seconds(0)) == std::future_status::ready
        && creation.Pending->LoginCommit.m_future.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
}

void BotMgr::FinishCharacterCreation(BotCharacterCreation& creation)
{
    if (creation.Ready || !creation.Pending || !CharacterCreationCommitted(creation))
        return;

    std::shared_ptr<BotPendingCharacter> pending = std::move(creation.Pending);

    // Both results are consumed here. The waited path had nothing to compare them
    // against; the polling path does, and a failed commit is exactly the case where
    // the caller's login would fail with no explanation otherwise.
    if (!pending->CharacterCommit.m_future.get())
        BotEvent("Pool", "roster", "create_failed").By(creation.By).Str("reason", "character_commit").Str("name", creation.Name).Emit();
    if (!pending->LoginCommit.m_future.get())
        BotEvent("Pool", "roster", "create_failed").By(creation.By).Str("reason", "login_commit").Str("name", creation.Name).Emit();

    creation.Guid = pending->NewChar->GetGUID();
    sCharacterCache->AddCharacterCacheEntry(creation.Guid, creation.GameAccountId, pending->NewChar->GetName(),
        pending->NewChar->GetNativeGender(), pending->NewChar->GetRace(), pending->NewChar->GetClass(),
        pending->NewChar->GetLevel(), false);
    creation.Ready = true;
    if (auto held = _pendingCreationAccounts.find(creation.GameAccountId); held != _pendingCreationAccounts.end())
        held->second.ReleasedSeq = ++_accountSeq;

    BotEvent("Pool", "roster", "character_created").Guid(creation.Guid).By(creation.By).Str("name", pending->NewChar->GetName())
        .UInt("race", pending->NewChar->GetRace()).UInt("class", pending->NewChar->GetClass())
        .UInt("account", creation.GameAccountId).Str("mode", pending->Npe ? "npe" : "normal").Emit();

    // The player and its throwaway session were only ever the vehicle for the row
    // (the bot's own session is created by `LoginBot`), so release them in the order
    // the single-call path did: the player first, then the session it points at.
    pending->NewChar.reset();
    delete pending->Session;
    pending->Session = nullptr;
}

void BotMgr::BeginCharacterCreation(BotCharacterCreation& creation, uint32 gameAccountId, uint32 bnetAccountId,
    std::string const& bnetEmail, std::string const& name, uint8 race, uint8 charClass, uint8 gender, bool useNPE,
    std::string const* knownAccountName)
{
    if (CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(name))
    {
        if (entry->AccountId != gameAccountId)
        {
            BotEvent("Pool", "roster", "create_failed").Guid(entry->Guid).By(creation.By).Str("reason", "owned_by_other_account")
                .Str("name", name).UInt("account", entry->AccountId).UInt("wanted_account", gameAccountId).Emit();
            creation.Error = "a character of that name already exists on another account";
            return;
        }

        BotEvent("Pool", "roster", "character_exists").Guid(entry->Guid).By(creation.By).Str("name", name)
            .UInt("account", gameAccountId).Emit();
        creation.Guid = entry->Guid;
        creation.Ready = true;
        creation.Existing = true;
        return;
    }

    if (!sObjectMgr->GetPlayerInfo(race, charClass))
    {
        BotEvent("Pool", "roster", "create_failed").By(creation.By).Str("reason", "no_create_info").Str("name", name)
            .UInt("race", race).UInt("class", charClass).Emit();
        creation.Error = Trinity::StringFormat("no player create info for race {} class {}", race, charClass);
        return;
    }

    // Reject names the client-facing create flow would reject (e.g. digits);
    // otherwise the character is created but LoadFromDB refuses it at login.
    if (ResponseCodes nameResult = ObjectMgr::CheckPlayerName(name, sWorld->GetDefaultDbcLocale(), true); nameResult != CHAR_NAME_SUCCESS)
    {
        BotEvent("Pool", "roster", "create_failed").By(creation.By).Str("reason", "invalid_name").Str("name", name)
            .UInt("race", race).UInt("class", charClass).UInt("result", uint32(nameResult)).Emit();
        creation.Error = "the character name is not a valid player name";
        return;
    }

    std::string gameAccountName = knownAccountName ? *knownAccountName : std::string();
    if (!knownAccountName && !AccountMgr::GetName(gameAccountId, gameAccountName))
    {
        BotEvent("Pool", "roster", "create_failed").By(creation.By).Str("reason", "no_account_name").Str("name", name)
            .UInt("account", gameAccountId).Emit();
        creation.Error = "the game account has no name";
        return;
    }

    WorldSession* session = new WorldSession(gameAccountId, std::string(gameAccountName), bnetAccountId, std::string(bnetEmail),
        nullptr, SEC_PLAYER, uint8(sWorld->getIntConfig(CONFIG_EXPANSION)), time_t(0), "", Minutes(0),
        0, ClientBuild::VariantId{}, sWorld->GetDefaultDbcLocale(), 0, false);
    session->SetBotSession(true);

    WorldPackets::Character::CharacterCreateInfo createInfo;
    createInfo.Race = race;
    createInfo.Class = charClass;
    createInfo.Sex = gender;
    createInfo.Name = name;
    createInfo.UseNPE = useNPE;

    std::shared_ptr<Player> newChar(new Player(session), [](Player* ptr)
    {
        ptr->CleanupsBeforeDelete();
        delete ptr;
    });

    uint32 const t0 = getMSTime();
    newChar->GetMotionMaster()->Initialize();
    if (!newChar->Create(sObjectMgr->GetGenerator<HighGuid::Player>().Generate(), &createInfo))
    {
        BotEvent("Pool", "roster", "create_failed").By(creation.By).Str("reason", "player_create").Str("name", name)
            .UInt("race", race).UInt("class", charClass).Emit();
        creation.Error = "Player::Create failed (see the server log)";
        delete session;
        return;
    }

    newChar->SetAtLoginFlag(AT_LOGIN_FIRST);

    // Award the bot's large bags before the save below,
    // so they are part of the character's first persisted inventory. This
    // is the one creation path both entry points share: `.bots create`
    // (cs_bots -> BotMgr::CreateBot) and the pool's auto-created bots
    // (BotPoolMgr::EnsureMinimumRoster -> CreateBot) both reach
    // EnsureCharacter, so neither needs its own copy of this.
    uint32 const t1 = getMSTime();
    EnsureBotBags(newChar.get());
    uint32 const t2 = getMSTime();

    // Queue the row and leave both commits pending. Commit and wait is what the
    // one-call path does (`EnsureCharacter`); a caller that must not block the world
    // tick keeps the futures here and polls them (see `CharacterCreationCommitted`).
    LoginDatabaseTransaction loginTransaction = LoginDatabase.BeginTransaction();
    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    newChar->SaveToDB(loginTransaction, trans, true);
    if (uint32 const total = getMSTimeDiff(t0, getMSTime()); total >= 50)
        TC_LOG_INFO("bots", "Bot creation of '{}' took {} ms on the world thread: Player::Create {} ms, bags {} ms, SaveToDB {} ms", name, total,
            getMSTimeDiff(t0, t1), getMSTimeDiff(t1, t2), getMSTimeDiff(t2, getMSTime()));

    sBotPoolMgr->NoteGameAccount(gameAccountId, bnetAccountId, bnetEmail, gameAccountName);
    creation.Pending = std::make_shared<BotPendingCharacter>(std::move(newChar), session,
        CharacterDatabase.AsyncCommitTransaction(trans), LoginDatabase.AsyncCommitTransaction(loginTransaction), useNPE);
    _pendingCreationAccounts[gameAccountId] = PendingAccount{ creation.Pending, 0 };
}

uint32 BotMgr::EnsureBotBags(Player* bot)
{
    if (!bot)
        return 0;

    // Default: Sunfire Silk Backpack (240161), the largest general-purpose
    // (subclass CONTAINER) inventory bag this client ships - 38 slots, read from
    // ItemSparse.db2 (ContainerSlots) of the mounted client data (the next sizes
    // down are 36 and 34). It has no gate a bot could fail: RequiredLevel 0, AllowableClass
    // 0xFFFF (all), AllowableRace -1, no skill, no spell, no spec restriction,
    // and no flags. An operator can point the key at another container.
    uint32 const bagItemId = uint32(sBotConfig->Bags.ItemId);
    uint8 const maxBags = uint8(std::clamp<int32>(sBotConfig->Bags.Count, 0,
        INVENTORY_SLOT_BAG_END - INVENTORY_SLOT_BAG_START));

    if (!maxBags)
        return 0;

    ItemTemplate const* bagTemplate = sObjectMgr->GetItemTemplate(bagItemId);
    if (!bagTemplate)
    {
        BotEvent("Items", "bags", "problem").Guid(bot->GetGUID()).By("framework").Str("problem", "not_an_item").UInt("item", bagItemId).Emit();
        return 0;
    }

    // The bag slots only take a real inventory bag; refuse anything else once,
    // loudly, instead of failing silently once per bot.
    if (bagTemplate->GetClass() != ITEM_CLASS_CONTAINER || bagTemplate->GetSubClass() != ITEM_SUBCLASS_CONTAINER)
    {
        BotEvent("Items", "bags", "problem").Guid(bot->GetGUID()).By("framework").Str("problem", "not_a_bag").UInt("item", bagItemId)
            .UInt("class", bagTemplate->GetClass()).UInt("subclass", bagTemplate->GetSubClass()).Emit();
        return 0;
    }

    uint8 const bagSize = uint8(bagTemplate->GetContainerSlots());
    if (!bagSize)
    {
        BotEvent("Items", "bags", "problem").Guid(bot->GetGUID()).By("framework").Str("problem", "no_slots").UInt("item", bagItemId).Emit();
        return 0;
    }

    uint32 const freeBefore = bot->GetFreeInventorySlotCount(ItemSearchLocation::Inventory);
    uint32 added = 0;

    // Fill an empty bag slot, or upgrade a *smaller, empty* bag there. An occupied
    // slot is never given a second bag, and a bag with contents is never moved -
    // the core refuses bag-in-bag and a move would lose the contents - which is
    // what makes the pass idempotent: a second run (a relog) finds the configured
    // bag in every slot it filled and adds nothing.
    for (uint8 slot = INVENTORY_SLOT_BAG_START; slot < INVENTORY_SLOT_BAG_START + maxBags; ++slot)
    {
        uint16 const slotPos = uint16((INVENTORY_SLOT_BAG_0 << 8) | slot);
        Item* current = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
        if (current)
        {
            if (current->GetEntry() == bagItemId)
                continue;                                   // already the configured bag
            if (!current->IsBag() || !current->ToBag()->IsEmpty()
                || current->GetTemplate()->GetContainerSlots() >= bagSize)
                continue;                                   // keep it: not empty, or not smaller
        }

        if (!current)
        {
            // Empty slot: create the bag directly in it - the core's own "equip a
            // new item" path, which Player::Create also uses for the starting bag.
            // It needs no backpack room, so a bot with a full backpack still gets
            // its bags.
            uint16 dest = 0;
            if (bot->CanEquipNewItem(NULL_SLOT, dest, bagItemId, false) != EQUIP_ERR_OK || dest != slotPos)
                continue;                                   // this slot will not take it (or not this one)
            if (!bot->EquipNewItem(dest, bagItemId, ItemContext::NONE, true))
                continue;
            ++added;
            continue;
        }

        // Occupied by a smaller empty bag: create the new bag in the backpack, then
        // swap the two with the core's own item move (CMSG_SWAP_INV_ITEM's path).
        // The swap is what puts the displaced bag back into the backpack, so it is
        // kept, not destroyed; if the backpack cannot take it the swap fails and
        // the slot is left exactly as it was.
        ItemPosCountVec dest;
        if (bot->CanStoreItem(INVENTORY_SLOT_BAG_0, NULL_SLOT, dest, bagItemId, 1) != EQUIP_ERR_OK)
            continue;
        Item* bag = bot->StoreNewItem(dest, bagItemId, true);
        if (!bag)
            continue;

        bot->SwapItem(bag->GetPos(), slotPos);
        if (bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot) != bag)
        {
            // The swap was refused (e.g. the displaced bag could not be stored):
            // drop the bag we just created rather than leave it in the backpack.
            bot->DestroyItem(bag->GetBagSlot(), bag->GetSlot(), true);
            continue;
        }
        ++added;
    }

    if (added)
        BotEvent("Items", "bags", "given").Bot(bot).By("framework").UInt("item", bagItemId).UInt("n", added)
            .UInt("slots_each", bagSize).UInt("free_from", freeBefore)
            .UInt("free_to", bot->GetFreeInventorySlotCount(ItemSearchLocation::Inventory)).Emit();

    return added;
}

bool BotMgr::LoginBot(uint32 gameAccountId, uint32 bnetAccountId, std::string const& bnetEmail, ObjectGuid guid,
    char const* reason, char const* by)
{
    if (guid.IsEmpty())
        return false;

    if (IsBotLoggedIn(guid))
    {
        BotEvent("Pool", "login", "refused").Guid(guid).By(by).Str("reason", "already_logged_in").UInt("account", gameAccountId).Emit();
        return true;
    }

    {
        ObjectGuid holder;
        if (IsAccountInUse(gameAccountId, guid, holder))
        {
            BotEvent("Pool", "login", "refused").Guid(guid).By(by).Str("reason", "account_in_use").UInt("account", gameAccountId)
                .Str("holder", holder.ToString()).Emit();
            return false;
        }
    }

    auto const requestStart = std::chrono::steady_clock::now();
    std::string gameAccountName;
    if (!sBotPoolMgr->GameAccountName(gameAccountId, gameAccountName))
    {
        BotEvent("Pool", "login", "refused").Guid(guid).By(by).Str("reason", "no_account_name").UInt("account", gameAccountId).Emit();
        return false;
    }

    // Restore (or initialize and persist) the bot's goal before it enters the
    // world, so its BotAI and `state goal` replies use the stored value.
    std::vector<QueryCallback> reads;
    LoadBotGoal(guid, reads);

    // Restore the guide frontier too, so a restart resumes at the step the bot
    // stopped at instead of re-walking its route from the start.
    LoadBotRoute(guid, reads);

    // Restore its rotation override too.
    reads.push_back(sBotRotationMgr->ReadBotRotation(guid));
    _loginReads[guid] = std::move(reads);

    WorldSession* session = new WorldSession(gameAccountId, std::string(gameAccountName), bnetAccountId, std::string(bnetEmail),
        nullptr, SEC_PLAYER, uint8(sWorld->getIntConfig(CONFIG_EXPANSION)), time_t(0), "", Minutes(0),
        0, ClientBuild::VariantId{}, sWorld->GetDefaultDbcLocale(), 0, false);
    session->SetBotSession(true);

    _botSessions[guid] = session;

    // Registering the session with the world lets World::UpdateSessions() drive
    // its query callbacks (including the login holder below).
    sWorld->AddSession(session);
    session->HandleBotPlayerLogin(guid);

    sBotPoolMgr->MarkBotLogin(guid);

    uint32 const us = uint32(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - requestStart).count());
    _loginTickSpentUs += us;
    BotEvent("Pool", "login", "requested").Guid(guid).By(by).Str("reason", reason).UInt("account", gameAccountId).UInt("us", us).Emit();
    return true;
}

void BotMgr::QueueBotPlayerLogin(WorldSession* session, ObjectGuid guid, std::shared_ptr<SQLQueryHolderBase> holder)
{
    _queuedLogins.push_back({ guid, session, std::move(holder), getMSTime() });
}

uint32 BotMgr::CountBotLoginsInFlight() const
{
    return uint32(std::ranges::count_if(_botSessions, [](auto const& entry) { return !entry.second->GetPlayer(); }));
}

void BotMgr::DrainBotLogins()
{
    std::erase_if(_loginReads, [](auto& bot)
    {
        std::erase_if(bot.second, [](QueryCallback& read) { return read.InvokeIfReady(); });
        return bot.second.empty();
    });

    // At least one entry per tick, so a tick slower than the budget still makes progress.
    bool entered = false;
    while (!entered || LoginBudgetLeft())
    {
        auto const next = std::ranges::find_if(_queuedLogins, [this](QueuedBotLogin const& queued) { return !_loginReads.contains(queued.Guid); });
        if (next == _queuedLogins.end())
            break;
        QueuedBotLogin login = std::move(*next);
        _queuedLogins.erase(next);

        // The session must still be the bot's live one: a logout in between drops it (and its queue entry).
        auto itr = _botSessions.find(login.Guid);
        if (itr == _botSessions.end() || itr->second != login.Session || login.Session->GetPlayer())
            continue;

        BotPerf::Scope perfEnter(BotPerf::Id::BotLoginEnter);
        auto const start = std::chrono::steady_clock::now();
        login.Session->FinishBotPlayerLogin(*login.Holder);
        perfEnter.Stop();
        uint32 const us = uint32(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count());
        _loginTickSpentUs += us;
        entered = true;
        BotEvent("Pool", "login", "entered").Guid(login.Guid).By("framework").UInt("us", us)
            .UInt("wait_ms", GetMSTimeDiffToNow(login.QueuedMs)).UInt("queued", _queuedLogins.size()).Emit();
    }
}
