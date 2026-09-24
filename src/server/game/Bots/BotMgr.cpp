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

#include "BotMgr.h"
#include "AccountMgr.h"
#include "BattlenetAccountMgr.h"
#include "CharacterCache.h"
#include "CharacterPackets.h"
#include "Config.h"
#include "DatabaseEnv.h"
#include "Log.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "PartyPackets.h"
#include "Player.h"
#include "StringFormat.h"
#include "World.h"
#include "WorldSession.h"

namespace
{
    {
    }
}

BotMgr* BotMgr::instance()
{
    static BotMgr instance;
    return &instance;
}

BotMgr::~BotMgr()
{
    // Sessions registered with the world are owned by World (~World deletes
    // everything left in m_sessions). Static destruction order guarantees
    // BotMgr is destroyed before World, so just drop the references here to
    // avoid a double free.
    _botSessions.clear();
}

void BotMgr::Initialize()
{
    if (!sConfigMgr->GetBoolDefault("Bot.Enabled", false))
    {
        TC_LOG_INFO("bots", "Bot framework disabled (Bot.Enabled = 0)");
        return;
    }

    TC_LOG_INFO("bots", "Bot framework enabled, spawning test bot...");
    SpawnTestBot();
}

{
}

void BotMgr::Shutdown()
{
    std::vector<ObjectGuid> guids;
    guids.reserve(_botSessions.size());
    for (auto const& entry : _botSessions)
        guids.push_back(entry.first);

    for (ObjectGuid const& guid : guids)
        LogoutBot(guid);
}

{
    uint32 bnetAccountId = Battlenet::AccountMgr::GetId(email);

    if (!bnetAccountId)
    {
        {
        }
    }

    if (!gameAccountId)
    {
    }

}

ObjectGuid BotMgr::EnsureCharacter(uint32 gameAccountId, uint32 bnetAccountId, std::string const& bnetEmail,
    std::string const& name, uint8 race, uint8 charClass, uint8 gender, bool useNPE)
{
    if (CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(name))
    {
        if (entry->AccountId != gameAccountId)
        {
            TC_LOG_ERROR("bots", "Character '{}' already exists but belongs to account {}, not {}",
                name, entry->AccountId, gameAccountId);
        }

        TC_LOG_INFO("bots", "Character '{}' already exists ({})", name, entry->Guid.ToString());
    }

    if (!sObjectMgr->GetPlayerInfo(race, charClass))
    {
        TC_LOG_ERROR("bots", "No player create info for race {} class {}, cannot create '{}'", race, charClass, name);
    }

    // Reject names the client-facing create flow would reject (e.g. digits);
    // otherwise the character is created but LoadFromDB refuses it at login.
    if (ResponseCodes nameResult = ObjectMgr::CheckPlayerName(name, sWorld->GetDefaultDbcLocale(), true); nameResult != CHAR_NAME_SUCCESS)
    {
        TC_LOG_ERROR("bots", "Invalid bot character name '{}' (result {}). Names must be alphabetic, 2-12 characters.", name, uint32(nameResult));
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

    {

    }

}

bool BotMgr::LoginBot(uint32 gameAccountId, uint32 bnetAccountId, std::string const& bnetEmail, ObjectGuid guid)
{
    if (guid.IsEmpty())
        return false;

    if (IsBotLoggedIn(guid))
    {
        TC_LOG_INFO("bots", "Bot '{}' is already logged in", guid.ToString());
        return true;
    }


    WorldSession* session = new WorldSession(gameAccountId, std::string(gameAccountName), bnetAccountId, std::string(bnetEmail),
        nullptr, SEC_PLAYER, uint8(sWorld->getIntConfig(CONFIG_EXPANSION)), time_t(0), "", Minutes(0),
        0, ClientBuild::VariantId{}, sWorld->GetDefaultDbcLocale(), 0, false);
    session->SetBotSession(true);

    _botSessions[guid] = session;

    // Registering the session with the world lets World::UpdateSessions() drive
    // its query callbacks (including the login holder below).
    sWorld->AddSession(session);
    session->HandleBotPlayerLogin(guid);

    return true;
}

void BotMgr::LogoutBot(ObjectGuid guid)
{
    auto itr = _botSessions.find(guid);
    if (itr == _botSessions.end())
        return;

    WorldSession* session = itr->second;
    _botSessions.erase(itr);

    if (session->GetPlayer())
        session->LogoutPlayer(true);

    // The session is owned by World (it is registered via World::AddSession),
    // so do not delete it here: deleting would leave a dangling pointer in
    // World::m_sessions. Instead mark it for removal; World::UpdateSessions()
    // erases and deletes it on its next pass.
    session->RequestBotLogout();
}

bool BotMgr::LoginBotByName(std::string const& name, std::string& error)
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

    if (GetBotSession(entry->Guid))
    {
        error = Trinity::StringFormat("Bot '{}' is already logged in.", entry->Name);
        return false;
    }

    uint32 const gameAccountId = entry->AccountId;
    uint32 const bnetAccountId = Battlenet::AccountMgr::GetIdByGameAccount(gameAccountId);
    if (!bnetAccountId)
    {
        error = Trinity::StringFormat("Character '{}' is not linked to a Battle.net account.", entry->Name);
        return false;
    }

    std::string bnetEmail;
    if (!Battlenet::AccountMgr::GetName(bnetAccountId, bnetEmail))
    {
        error = Trinity::StringFormat("Could not resolve the Battle.net email for character '{}'.", entry->Name);
        return false;
    }

    if (!LoginBot(gameAccountId, bnetAccountId, bnetEmail, entry->Guid))
    {
        error = Trinity::StringFormat("Failed to log in bot '{}'. See the server log for details.", entry->Name);
        return false;
    }

    return true;
}

bool BotMgr::LogoutBotByName(std::string const& name, std::string& error)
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

    if (!GetBotSession(entry->Guid))
    {
        error = Trinity::StringFormat("Bot '{}' is not currently logged in.", entry->Name);
        return false;
    }

    LogoutBot(entry->Guid);
    return true;
}

void BotMgr::HandleBotGroupInvite(Player* invitedPlayer, Optional<uint8> partyIndex)
{
    if (!invitedPlayer)
        return;

    WorldSession* session = invitedPlayer->GetSession();
    if (!session || !session->IsBotSession())
        return;

    if (!sConfigMgr->GetBoolDefault("Bot.AcceptInvites", true))
    {
        // Ignore the invite: drop it silently so it does not linger in the
        // group's invitee list (and so the inviter can re-invite later).
        TC_LOG_INFO("bots", "Bot '{}' ignoring group invite (Bot.AcceptInvites = 0)", invitedPlayer->GetName());
        invitedPlayer->UninviteFromGroup();
        return;
    }

    TC_LOG_INFO("bots", "Bot '{}' accepting group invite", invitedPlayer->GetName());

    WorldPackets::Party::PartyInviteResponse response((WorldPacket(CMSG_PARTY_INVITE_RESPONSE)));
    response.Accept = true;
    response.PartyIndex = partyIndex;
    session->HandlePartyInviteResponseOpcode(response);
}

bool BotMgr::InviteBotToGroup(Player* inviter, std::string const& name, std::string& error)
{
    if (!inviter)
    {
        error = "This command must be used by a player in the world.";
        return false;
    }

    if (!sConfigMgr->GetBoolDefault("Bot.AcceptInvites", true))
    {
        error = "Bot invites are disabled (Bot.AcceptInvites = 0).";
        return false;
    }

    std::string normalizedName = name;
    if (!normalizePlayerName(normalizedName))
    {
        error = Trinity::StringFormat("'{}' is not a valid character name.", name);
        return false;
    }

    Player* bot = ObjectAccessor::FindPlayerByName(normalizedName);
    if (!bot || !bot->GetSession() || !bot->GetSession()->IsBotSession())
    {
        error = Trinity::StringFormat("Bot '{}' is not logged in.", normalizedName);
        return false;
    }

    if (bot == inviter)
    {
        error = "You cannot invite yourself.";
        return false;
    }

    if (Group* botGroup = bot->GetGroup())
    {
        if (botGroup == inviter->GetGroup())
            error = Trinity::StringFormat("Bot '{}' is already in your group.", bot->GetName());
        else
            error = Trinity::StringFormat("Bot '{}' is already in a group.", bot->GetName());
        return false;
    }

    // Run the normal invite path so all the usual checks (group leader,
    // group full, level requirement, ...) apply, then let HandleBotGroupInvite
    // accept on the bot's behalf.
    WorldPackets::Party::PartyInviteClient packet((WorldPacket(CMSG_PARTY_INVITE)));
    packet.TargetName = bot->GetName();
    inviter->GetSession()->HandlePartyInviteOpcode(packet);

    if (bot->GetGroup() == inviter->GetGroup())
        return true;

    error = Trinity::StringFormat("Could not invite bot '{}' (party full, you are not the leader, or the invite was refused).", bot->GetName());
    return false;
}

WorldSession* BotMgr::GetBotSession(ObjectGuid guid) const
{
    auto itr = _botSessions.find(guid);
    return itr != _botSessions.end() ? itr->second : nullptr;
}

bool BotMgr::IsBotLoggedIn(ObjectGuid guid) const
{
    auto itr = _botSessions.find(guid);
    return itr != _botSessions.end() && itr->second->GetPlayer() != nullptr;
}

void BotMgr::SpawnTestBot()
{
    std::string const name = sConfigMgr->GetStringDefault("Bot.Test.CharacterName", "Botwarrior");
    uint8 const race = uint8(sConfigMgr->GetIntDefault("Bot.Test.Race", RACE_HUMAN));
    uint8 const charClass = uint8(sConfigMgr->GetIntDefault("Bot.Test.Class", CLASS_WARRIOR));
    uint8 const gender = uint8(sConfigMgr->GetIntDefault("Bot.Test.Gender", GENDER_MALE));
    bool const useNPE = sConfigMgr->GetBoolDefault("Bot.Test.UseNPE", false);

    {
        return;
    }

}
