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

#include "ScriptMgr.h"
#include "BotRbac.h"
#include "Chat.h"
#include "ChatCommand.h"
#include "ChallengeModeRun.h"
#include "MythicPlusPackets.h"
#include "PacketOperators.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "Creature.h"
#include "CharacterDatabase.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "Group.h"
#include "StringConvert.h"
#include "Util.h"
#include "InstanceScenario.h"
#include "Map.h"
#include "DB2Stores.h"
#include "Item.h"
#include "ItemDefines.h"
#include "MythicPlusMgr.h"
#include "ItemBonusMgr.h"
#include "ObjectMgr.h"
#include "WeeklyRewards.h"
#include "XalatathBargain.h"
#include "Log.h"
#include "Player.h"
#include "TemporarySummon.h"
#include "StringFormat.h"
#include <fmt/ranges.h>

using namespace Trinity::ChatCommands;

namespace
{
std::string DescribeAffixes(KeystoneAffixes const& affixes)
{
    std::vector<std::string> names;
    for (int32 affixId : affixes)
    {
        if (!affixId)
            continue;
        KeystoneAffixEntry const* affix = sKeystoneAffixStore.LookupEntry(affixId);
        names.push_back(Trinity::StringFormat("{} {}", affixId, affix ? affix->Name[DEFAULT_LOCALE] : "?"));
    }
    return names.empty() ? std::string("none") : fmt::format("{}", fmt::join(names, ", "));
}
}

class mythicplus_commandscript : public CommandScript
{
public:
    mythicplus_commandscript() : CommandScript("mythicplus_commandscript") { }

    std::span<ChatCommandBuilder const> GetCommands() const override
    {
        static ChatCommandTable mythicPlusCommandTable =
        {
            { "key",  HandleMythicPlusKeyCommand,  rbac::RBAC_PERM_COMMAND_MYTHICPLUS, Console::Yes },
            { "info", HandleMythicPlusInfoCommand, rbac::RBAC_PERM_COMMAND_MYTHICPLUS, Console::Yes },
            { "status", HandleMythicPlusStatusCommand, rbac::RBAC_PERM_COMMAND_MYTHICPLUS, Console::Yes },
            { "timer", HandleMythicPlusTimerCommand, rbac::RBAC_PERM_COMMAND_MYTHICPLUS, Console::Yes },
            { "forces", HandleMythicPlusForcesCommand, rbac::RBAC_PERM_COMMAND_MYTHICPLUS, Console::Yes },
            { "probecomplete", HandleMythicPlusProbeCompleteCommand, rbac::RBAC_PERM_COMMAND_MYTHICPLUS, Console::Yes },
            { "seasonbest", HandleMythicPlusSeasonBestCommand, rbac::RBAC_PERM_COMMAND_MYTHICPLUS, Console::Yes },
            { "resilience", HandleMythicPlusResilienceCommand, rbac::RBAC_PERM_COMMAND_MYTHICPLUS, Console::Yes },
            { "pulsar", HandleMythicPlusPulsarCommand, rbac::RBAC_PERM_COMMAND_MYTHICPLUS, Console::Yes },
            { "discard", HandleMythicPlusDiscardCommand, rbac::RBAC_PERM_COMMAND_MYTHICPLUS, Console::Yes },
            { "discardatcompletion", HandleMythicPlusDiscardAtCompletionCommand, rbac::RBAC_PERM_COMMAND_MYTHICPLUS, Console::Yes },
            { "bargain", HandleMythicPlusBargainCommand, rbac::RBAC_PERM_COMMAND_MYTHICPLUS, Console::Yes },
            { "score", HandleMythicPlusScoreCommand, rbac::RBAC_PERM_COMMAND_MYTHICPLUS, Console::Yes },
            { "lootlevels", HandleMythicPlusLootLevelsCommand, rbac::RBAC_PERM_COMMAND_MYTHICPLUS, Console::Yes },
            { "loot", HandleMythicPlusLootCommand, rbac::RBAC_PERM_COMMAND_MYTHICPLUS, Console::Yes },
        };
        static ChatCommandTable commandTable =
        {
            { "mythicplus", mythicPlusCommandTable },
        };
        return commandTable;
    }

    // .mythicplus key <mapChallengeModeId> <level> [player]: gives the player (or the selected player, or self) a Mythic Keystone for that
    // dungeon and level with the current week's affixes of that level; a keystone the player already holds is rewritten.
    static bool HandleMythicPlusKeyCommand(ChatHandler* handler, uint32 mapChallengeModeId, uint32 level, Optional<PlayerIdentifier> target)
    {
        if (!target)
            target = PlayerIdentifier::FromTargetOrSelf(handler);

        Player* player = target ? target->GetConnectedPlayer() : nullptr;
        if (!player)
        {
            handler->SendSysMessage("No online player given or selected.");
            handler->SetSentErrorMessage(true);
            return false;
        }

        MapChallengeModeEntry const* challengeMode = sMapChallengeModeStore.LookupEntry(mapChallengeModeId);
        if (!challengeMode)
        {
            handler->SendSysMessage(Trinity::StringFormat("{} is not a MapChallengeMode.db2 id.", mapChallengeModeId));
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (level < 2 || level > 99)
        {
            handler->SendSysMessage(Trinity::StringFormat("Keystone level {} is out of range (2-99).", level));
            handler->SetSentErrorMessage(true);
            return false;
        }

        Item* keystone = player->GetItemByEntry(MYTHIC_KEYSTONE_ITEM_ID);
        bool created = false;
        if (!keystone)
        {
            ItemPosCountVec dest;
            InventoryResult msg = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, MYTHIC_KEYSTONE_ITEM_ID, 1);
            if (msg != EQUIP_ERR_OK)
            {
                player->SendEquipError(msg, nullptr, nullptr, MYTHIC_KEYSTONE_ITEM_ID);
                handler->SendSysMessage(Trinity::StringFormat("Cannot store item {} (InventoryResult {}).", MYTHIC_KEYSTONE_ITEM_ID, uint32(msg)));
                handler->SetSentErrorMessage(true);
                return false;
            }

            keystone = player->StoreNewItem(dest, MYTHIC_KEYSTONE_ITEM_ID, true);
            if (!keystone)
            {
                handler->SendSysMessage(Trinity::StringFormat("Cannot create item {}.", MYTHIC_KEYSTONE_ITEM_ID));
                handler->SetSentErrorMessage(true);
                return false;
            }
            created = true;
        }

        KeystoneAffixes affixes = sMythicPlusMgr->GetKeystoneAffixes(level);
        MythicPlusMgr::SetKeystone(keystone, player, int32(mapChallengeModeId), level);

        if (created)
            player->SendNewItem(keystone, 1, true, false);

        TC_LOG_INFO("server.mythicplus", "Mythic+: GM keystone {} for {}: {} +{}, affixes {} {} {} {} ({})", keystone->GetGUID().ToString(), player->GetName(),
            mapChallengeModeId, level, affixes[0], affixes[1], affixes[2], affixes[3], DescribeAffixes(affixes));
        handler->SendSysMessage(Trinity::StringFormat("Mythic Keystone {} for {}: {} ({}) +{}, affixes {}{}", keystone->GetGUID().ToString(), player->GetName(),
            challengeMode->Name[handler->GetSessionDbcLocale()], mapChallengeModeId, level, DescribeAffixes(affixes),
            sMythicPlusMgr->IsSeasonMap(int32(mapChallengeModeId)) ? "" : " (not in the season pool)"));
        return true;
    }

    static Player* ResolvePlayer(ChatHandler* handler, Optional<PlayerIdentifier>& target)
    {
        if (!target)
            target = PlayerIdentifier::FromTargetOrSelf(handler);

        Player* player = target ? target->GetConnectedPlayer() : nullptr;
        if (!player)
        {
            handler->SendSysMessage("No online player given or selected.");
            handler->SetSentErrorMessage(true);
        }
        return player;
    }

    static ChallengeModeRun* ResolveRun(ChatHandler* handler, Player* player)
    {
        InstanceMap* map = player->GetMap()->ToInstanceMap();
        ChallengeModeRun* run = map ? map->GetChallengeModeRun() : nullptr;
        if (!run)
        {
            handler->SendSysMessage(Trinity::StringFormat("{} is not in a keystone run.", player->GetName()));
            handler->SetSentErrorMessage(true);
        }
        return run;
    }

    static std::string DescribeForces(InstanceMap* map)
    {
        InstanceScenario* scenario = map->GetInstanceScenario();
        uint64 progress = 0, required = 0;
        if (!scenario || !scenario->GetProgressBar(progress, required))
            return "no enemy forces";
        return Trinity::StringFormat("enemy forces {}/{}", progress, required);
    }

    // .mythicplus status [player]: the keystone run of the player's instance
    static bool HandleMythicPlusStatusCommand(ChatHandler* handler, Optional<PlayerIdentifier> target)
    {
        Player* player = ResolvePlayer(handler, target);
        if (!player)
            return false;

        ChallengeModeRun* run = ResolveRun(handler, player);
        if (!run)
            return false;

        InstanceMap* map = player->GetMap()->ToInstanceMap();
        handler->SendSysMessage(Trinity::StringFormat("Mythic+ instance {} map {} difficulty {}: {}, {}", map->GetInstanceId(), map->GetId(),
            uint32(map->GetDifficultyID()), run->GetDebugInfo(), DescribeForces(map)));
        if (XalatathBargain const* bargain = run->GetBargain())
            handler->SendSysMessage(Trinity::StringFormat("Mythic+ {}", bargain->GetDebugInfo()));
        return true;
    }

    // .mythicplus bargain <ascendant|voidbound|devour> <now|succeed|fail> [player]: GM staging of the run's Xal'atath's Bargain.
    // now: Xal'atath casts the bargain at once. succeed: the running bargain is answered through the mechanic's own path (an orb's
    // cast is interrupted and another orb's Unstable Power dispelled, the emissary is killed, a rift is dispelled and another healed
    // through). fail: Xal'atath casts when nothing runs; the bargain is left to run out.
    static bool HandleMythicPlusBargainCommand(ChatHandler* handler, std::string_view name, std::string_view action, Optional<PlayerIdentifier> target)
    {
        Player* player = ResolvePlayer(handler, target);
        if (!player)
            return false;

        ChallengeModeRun* run = ResolveRun(handler, player);
        if (!run)
            return false;

        XalatathBargain* bargain = run->GetBargain();
        if (!bargain || !StringEqualI(name, bargain->GetName()) || run->GetState() != ChallengeModeRunState::Running)
        {
            handler->SendSysMessage(Trinity::StringFormat("The running keystone carries no Xal'atath's Bargain: {} ({}).", name,
                bargain ? Trinity::StringFormat("its bargain is {}", bargain->GetName()) : std::string("no bargain, or the timer has not started")));
            handler->SetSentErrorMessage(true);
            return false;
        }

        std::string result;
        if (action == "now")
            result = bargain->Trigger(player, "GM staging") ? "Xal'atath casts" : "no player to cast near";
        else if (action == "succeed")
            result = bargain->Stage(player, true);
        else if (action == "fail")
        {
            if (!bargain->HasActive())
                result = bargain->Trigger(player, "GM staging, left to fail") ? "Xal'atath casts, left to run out" : "no player to cast near";
            else
                result = bargain->Stage(player, false);
        }
        else
        {
            handler->SendSysMessage("Usage: .mythicplus bargain <ascendant|voidbound|devour> <now|succeed|fail> [player]");
            handler->SetSentErrorMessage(true);
            return false;
        }

        TC_LOG_INFO("server.mythicplus", "Mythic+: GM bargain {} {} for {}: {}", bargain->GetName(), action, player->GetName(), result);
        handler->SendSysMessage(Trinity::StringFormat("Mythic+ bargain {} {}: {}", bargain->GetName(), action, result));
        return true;
    }

    // .mythicplus timer <seconds> [player]: sets the elapsed time of the running keystone timer
    static bool HandleMythicPlusTimerCommand(ChatHandler* handler, uint32 seconds, Optional<PlayerIdentifier> target)
    {
        Player* player = ResolvePlayer(handler, target);
        if (!player)
            return false;

        ChallengeModeRun* run = ResolveRun(handler, player);
        if (!run)
            return false;

        if (run->GetState() != ChallengeModeRunState::Running)
        {
            handler->SendSysMessage("The keystone timer is not running.");
            handler->SetSentErrorMessage(true);
            return false;
        }

        run->SetElapsedMs(seconds * IN_MILLISECONDS);
        handler->SendSysMessage(Trinity::StringFormat("Mythic+ timer set: {}", run->GetDebugInfo()));
        return true;
    }

    // .mythicplus discard [player]: destroys the keystone run object of the player's instance, as the instance's unload does;
    // database callbacks the run queued (the run's rows, the keystone change) still complete
    static bool HandleMythicPlusDiscardCommand(ChatHandler* handler, Optional<PlayerIdentifier> target)
    {
        Player* player = ResolvePlayer(handler, target);
        if (!player)
            return false;

        ChallengeModeRun* run = ResolveRun(handler, player);
        if (!run)
            return false;

        std::string info = run->GetDebugInfo();
        InstanceMap* map = player->GetMap()->ToInstanceMap();
        map->DiscardChallengeMode();
        TC_LOG_INFO("server.mythicplus", "Mythic+: keystone run of instance {} discarded by GM command: {}", map->GetInstanceId(), info);
        handler->SendSysMessage(Trinity::StringFormat("Mythic+ discard: instance {} run destroyed ({})", map->GetInstanceId(), info));
        return true;
    }

    // .mythicplus discardatcompletion [player]: the instance destroys the running keystone run right after its completion, in the
    // same server tick (an instance unload before the run's database callbacks complete)
    static bool HandleMythicPlusDiscardAtCompletionCommand(ChatHandler* handler, Optional<PlayerIdentifier> target)
    {
        Player* player = ResolvePlayer(handler, target);
        if (!player)
            return false;

        ChallengeModeRun* run = ResolveRun(handler, player);
        if (!run)
            return false;

        run->SetDiscardAtCompletion(true);
        handler->SendSysMessage(Trinity::StringFormat("Mythic+ discard at completion: {}", run->GetDebugInfo()));
        return true;
    }

    // .mythicplus forces <percent> [player]: the player kills creatures the instance's Enemy Forces counts until it reaches percent of its amount
    static bool HandleMythicPlusForcesCommand(ChatHandler* handler, uint32 percent, Optional<PlayerIdentifier> target)
    {
        Player* player = ResolvePlayer(handler, target);
        if (!player)
            return false;

        ChallengeModeRun* run = ResolveRun(handler, player);
        if (!run)
            return false;

        InstanceMap* map = player->GetMap()->ToInstanceMap();
        InstanceScenario* scenario = map->GetInstanceScenario();
        uint64 progress = 0, required = 0;
        std::unordered_map<uint32, uint32> weights;
        if (!scenario || !scenario->GetProgressBar(progress, required, &weights))
        {
            handler->SendSysMessage("The instance scenario has no enemy forces.");
            handler->SetSentErrorMessage(true);
            return false;
        }

        uint64 wanted = required * std::min<uint32>(percent, 100) / 100;
        map->LoadAllGrids();

        std::vector<Creature*> candidates;
        for (auto const& [spawnId, creature] : map->GetCreatureBySpawnIdStore())
            if (creature->IsAlive() && weights.contains(creature->GetEntry()) && !creature->IsDungeonBoss())
                candidates.push_back(creature);

        // creatures without a spawn (.npc add temp) near the player
        for (auto const& [entry, weight] : weights)
        {
            std::list<Creature*> nearby;
            player->GetCreatureListWithEntryInGrid(nearby, entry, 100.0f);
            for (Creature* creature : nearby)
                if (!creature->GetSpawnId() && creature->IsAlive() && !creature->IsDungeonBoss())
                    candidates.push_back(creature);
        }

        uint32 killed = 0;
        for (Creature* creature : candidates)
        {
            if (progress >= wanted)
                break;

            if (!creature->IsAlive())
                continue;

            // the kill is the player's (and the party's) kill credit only when the player has tapped the creature
            creature->SetTappedBy(player);
            Unit::Kill(player, creature);
            ++killed;
            scenario->GetProgressBar(progress, required);
        }

        handler->SendSysMessage(Trinity::StringFormat("Mythic+ forces: {} killed {} creatures, {}", player->GetName(), killed, DescribeForces(map)));
        return true;
    }

    // .mythicplus probecomplete <player> <tail>: sends the player an SMSG_CHALLENGE_MODE_COMPLETE whose MythicPlusRun is
    // map 249 level 7, 123456 ms, completed, followed by the tail tokens: i<n> int32, u<n> uint32, f<n> float,
    // b<n> one bit, F flush bits, M one member per party member (guid, 6-bit name length, eligible bit, flush, name),
    // N one member per party member without the eligible bit. Reads the client's packet layout through GetChallengeCompletionInfo().
    static bool HandleMythicPlusProbeCompleteCommand(ChatHandler* handler, PlayerIdentifier target, Tail tail)
    {
        Player* player = target.GetConnectedPlayer();
        if (!player)
            return false;

        WorldPackets::MythicPlus::MythicPlusRun run;
        run.MapChallengeModeID = 249;
        run.Completed = true;
        run.Level = 7;
        run.DurationMs = 123456;
        run.StartDate = GameTime::GetGameTime() - 124;
        run.CompletionDate = GameTime::GetGameTime();
        run.Season = sMythicPlusMgr->GetSeasonNumber();
        run.KeystoneAffixIDs = { 162, 0, 0, 0 };

        std::vector<Player*> members = { player };
        if (Group* group = player->GetGroup())
        {
            members.clear();
            for (GroupReference const& itr : group->GetMembers())
                members.push_back(itr.GetSource());
        }

        WorldPacket packet(SMSG_CHALLENGE_MODE_COMPLETE, 200);
        packet << run;
        for (std::string_view token : Trinity::Tokenize(tail, ' ', false))
        {
            char kind = token[0];
            std::string_view value = token.substr(1);
            switch (kind)
            {
                case 'i': packet << int32(Trinity::StringTo<int32>(value).value_or(0)); break;
                case 'u': packet << uint32(Trinity::StringTo<uint32>(value).value_or(0)); break;
                case 'f': packet << float(Trinity::StringTo<float>(value).value_or(0.0f)); break;
                case 'b': packet.WriteBit(Trinity::StringTo<uint32>(value).value_or(0) != 0); break;
                case 'F': packet.FlushBits(); break;
                case 'M':
                case 'N':
                    for (Player* member : members)
                    {
                        packet << member->GetGUID();
                        packet.WriteBits(member->GetName().size(), 6);
                        if (kind == 'M')
                            packet.WriteBit(true);
                        packet.FlushBits();
                        packet.WriteString(member->GetName());
                    }
                    break;
                default:
                    handler->SendSysMessage(Trinity::StringFormat("unknown token {}", token));
                    return false;
            }
        }
        packet.FlushBits();
        player->SendDirectMessage(&packet);
        handler->SendSysMessage(Trinity::StringFormat("probecomplete: sent {} bytes, {} members", packet.size(), members.size()));
        return true;
    }

    // .mythicplus seasonbest <level> [player]: records an in-time run of that level in every season pool dungeon for the player
    // (character_mythic_plus_run rows of the current season, written by the worldserver), then refreshes the client's map stats
    static bool HandleMythicPlusSeasonBestCommand(ChatHandler* handler, uint32 level, Optional<PlayerIdentifier> target)
    {
        Player* player = ResolvePlayer(handler, target);
        if (!player)
            return false;

        if (level < 2 || level > 99)
        {
            handler->SendSysMessage(Trinity::StringFormat("Keystone level {} is out of range (2-99).", level));
            handler->SetSentErrorMessage(true);
            return false;
        }

        time_t now = GameTime::GetGameTime();
        KeystoneAffixes affixes = sMythicPlusMgr->GetKeystoneAffixes(level);
        float oldRating = sMythicPlusMgr->GetPlayerRating(player);
        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        for (int32 mapChallengeModeId : sMythicPlusMgr->GetSeasonMaps())
        {
            MapChallengeModeEntry const* challengeMode = sMapChallengeModeStore.LookupEntry(mapChallengeModeId);
            uint32 timeLimitMs = challengeMode ? uint32(challengeMode->CriteriaCount[0]) * IN_MILLISECONDS : 1860 * IN_MILLISECONDS;
            int32 durationMs = int32(timeLimitMs) - 60 * IN_MILLISECONDS;
            float score = sMythicPlusMgr->ComputeRunScore(level, uint32(durationMs), timeLimitMs);

            WorldPackets::MythicPlus::MythicPlusRun run;
            run.MapChallengeModeID = mapChallengeModeId;
            run.Completed = true;
            run.Level = level;
            run.DurationMs = durationMs;
            run.StartDate = now - durationMs / IN_MILLISECONDS;
            run.CompletionDate = now;
            run.Season = sMythicPlusMgr->GetSeasonNumber();
            run.KeystoneAffixIDs = affixes;
            sMythicPlusMgr->AddPlayerRun(player, run, score);

            CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_INS_CHARACTER_MYTHIC_PLUS_RUN);
            uint8 index = 0;
            stmt->setUInt64(index++, player->GetGUID().GetCounter());
            stmt->setInt32(index++, sMythicPlusMgr->GetSeasonNumber());
            stmt->setInt32(index++, mapChallengeModeId);
            stmt->setUInt32(index++, level);
            stmt->setInt32(index++, durationMs);
            stmt->setInt64(index++, int64(now - durationMs / IN_MILLISECONDS));
            stmt->setInt64(index++, int64(now));
            stmt->setUInt8(index++, 1);
            for (std::size_t i = 0; i < MAX_KEYSTONE_AFFIXES; ++i)
                stmt->setInt32(index++, affixes[i]);
            stmt->setFloat(index++, score);
            stmt->setUInt64(index++, player->GetGUID().GetCounter());
            trans->Append(stmt);
        }
        CharacterDatabase.DirectCommitTransaction(trans);

        player->GetSession()->SendMythicPlusAllMapStats();
        handler->SendSysMessage(Trinity::StringFormat("Mythic+ season best: {} in-time +{} runs recorded for {} (season {}), rating {:.1f} -> {:.1f}, resilient keystone level +{}",
            sMythicPlusMgr->GetSeasonMaps().size(), level, player->GetName(), sMythicPlusMgr->GetSeasonNumber(), oldRating, sMythicPlusMgr->GetPlayerRating(player),
            ChallengeModeRun::GetResilientLevel(player->GetGUID().GetCounter())));
        return true;
    }

    // .mythicplus score [player]: the player's dungeon scores and rating from its DungeonScore update field
    static bool HandleMythicPlusScoreCommand(ChatHandler* handler, Optional<PlayerIdentifier> target)
    {
        Player* player = ResolvePlayer(handler, target);
        if (!player)
            return false;

        std::vector<std::string> maps;
        for (MythicPlusScoredRun const& bestRun : sMythicPlusMgr->GetPlayerBestRuns(player))
            maps.push_back(Trinity::StringFormat("{} +{} {} {} ms {:.1f}", bestRun.Run.MapChallengeModeID, bestRun.Run.Level, bestRun.Run.Completed ? "in time" : "over time",
                bestRun.Run.DurationMs, bestRun.Score));

        handler->SendSysMessage(Trinity::StringFormat("Mythic+ score: {} rating {:.1f} (season {}, {} runs): {}", player->GetName(), sMythicPlusMgr->GetPlayerRating(player),
            sMythicPlusMgr->GetSeasonNumber(), player->m_activePlayerData->DungeonScore->TotalRuns, maps.empty() ? std::string("no runs") : fmt::format("{}", fmt::join(maps, "; "))));
        return true;
    }

    // .mythicplus loot <mapChallengeModeId> <level> [player]: one end-of-run item of that dungeon and keystone level for the player
    // (the item the end of a run gives a member)
    static bool HandleMythicPlusLootCommand(ChatHandler* handler, uint32 mapChallengeModeId, uint32 level, Optional<PlayerIdentifier> target)
    {
        Player* player = ResolvePlayer(handler, target);
        if (!player)
            return false;

        MapChallengeModeEntry const* challengeMode = sMapChallengeModeStore.LookupEntry(mapChallengeModeId);
        if (!challengeMode)
        {
            handler->SendSysMessage(Trinity::StringFormat("{} is not a MapChallengeMode.db2 id.", mapChallengeModeId));
            handler->SetSentErrorMessage(true);
            return false;
        }

        MythicPlusLootResult result;
        if (!sMythicPlusMgr->AwardEndOfRunItem(player, challengeMode, level, result))
        {
            handler->SendSysMessage("No end-of-run item.");
            handler->SetSentErrorMessage(true);
            return false;
        }

        std::string line = Trinity::StringFormat("Mythic+ loot: {} gets item {} bonus lists [{}] item level {} at keystone level {}{}", result.PlayerName, result.ItemId,
            fmt::join(result.BonusListIDs, " "), result.ItemLevel, level, result.Mailed ? " (mailed)" : "");
        TC_LOG_INFO("server.mythicplus", "{}", line);
        handler->SendSysMessage(line);
        return true;
    }

    // .mythicplus lootlevels <mapChallengeModeId> [itemId]: the item level of a dungeon loot item (the first of its Encounter Journal loot
    // without an item id) from ItemBonusMgr at each keystone level, for the end-of-run and the timed end-of-run item contexts
    static bool HandleMythicPlusLootLevelsCommand(ChatHandler* handler, uint32 mapChallengeModeId, Optional<uint32> itemId)
    {
        MapChallengeModeEntry const* challengeMode = sMapChallengeModeStore.LookupEntry(mapChallengeModeId);
        if (!challengeMode)
        {
            handler->SendSysMessage(Trinity::StringFormat("{} is not a MapChallengeMode.db2 id.", mapChallengeModeId));
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (!itemId)
        {
            std::vector<uint32> const* loot = sWeeklyRewardMgr->GetDungeonLoot(uint32(challengeMode->MapID));
            if (!loot || loot->empty())
            {
                handler->SendSysMessage(Trinity::StringFormat("Map {} has no Encounter Journal loot.", challengeMode->MapID));
                handler->SetSentErrorMessage(true);
                return false;
            }
            itemId = loot->front();
        }

        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(*itemId);
        if (!proto)
            return false;

        for (ItemContext context : { ItemContext::MythicPlus_End_of_Run, ItemContext::MythicPlus_End_of_Run_Time_Chest })
        {
            std::vector<std::string> levels;
            for (int32 level = 2; level <= 20; ++level)
            {
                std::vector<int32> bonusListIDs = ItemBonusMgr::GetBonusListsForItem(*itemId, ItemBonusMgr::ItemBonusGenerationParams(context, level));
                BonusData bonusData;
                bonusData.Initialize(proto);
                for (int32 bonusListId : bonusListIDs)
                    bonusData.AddBonusList(bonusListId);
                uint32 itemLevel = Item::GetItemLevel(proto, bonusData, 90, 0, 0, 0, 0, false, 0, 0);
                levels.push_back(Trinity::StringFormat("+{} {} [{}]", level, itemLevel, fmt::join(bonusListIDs, " ")));
            }
            std::string line = Trinity::StringFormat("Mythic+ loot levels: item {} map {} context {}: {}", *itemId, challengeMode->MapID, uint32(context), fmt::join(levels, ", "));
            TC_LOG_INFO("server.mythicplus", "{}", line);
            handler->SendSysMessage(line);
        }
        return true;
    }

    // .mythicplus resilience [player]: the player's resilient keystone level (0: a season pool dungeon has no in-time run)
    static bool HandleMythicPlusResilienceCommand(ChatHandler* handler, Optional<PlayerIdentifier> target)
    {
        Player* player = ResolvePlayer(handler, target);
        if (!player)
            return false;

        Item* keystone = player->GetItemByEntry(MYTHIC_KEYSTONE_ITEM_ID);
        handler->SendSysMessage(Trinity::StringFormat("Mythic+ resilience: {} resilient keystone level +{} (applies to a failed keystone of +{} or higher), keystone {}",
            player->GetName(), ChallengeModeRun::GetResilientLevel(player->GetGUID().GetCounter()), KEYSTONE_RESILIENCE_MIN_LEVEL,
            keystone ? Trinity::StringFormat("{} +{}", keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_MAP_CHALLENGE_MODE_ID), keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_LEVEL)) : std::string("none")));
        return true;
    }

    // .mythicplus pulsar own|other [player]: teleports the player onto its own Void Pulsar or onto another player's
    // (GM staging of a contact; the pulsar mechanic itself decides what the contact does)
    static bool HandleMythicPlusPulsarCommand(ChatHandler* handler, std::string_view which, Optional<PlayerIdentifier> target)
    {
        Player* player = ResolvePlayer(handler, target);
        if (!player)
            return false;

        ChallengeModeRun* run = ResolveRun(handler, player);
        if (!run)
            return false;

        bool own = which == "own";
        Creature* pulsar = run->FindVoidPulsar(player, own);
        if (!pulsar)
        {
            handler->SendSysMessage(Trinity::StringFormat("No {} Void Pulsar for {}.", own ? "own" : "other player's", player->GetName()));
            handler->SetSentErrorMessage(true);
            return false;
        }

        Position pos = pulsar->GetPosition();
        pos.SetOrientation(player->GetOrientation());
        player->NearTeleportTo(pos);
        handler->SendSysMessage(Trinity::StringFormat("Mythic+ pulsar: {} teleported onto {} Void Pulsar {} ({} owner {})", player->GetName(), own ? "its own" : "another player's",
            pulsar->GetGUID().ToString(), own ? "" : "summoner", pulsar->GetOwnerGUID().IsEmpty() ? (pulsar->ToTempSummon() ? pulsar->ToTempSummon()->GetSummonerGUID().ToString() : std::string("?")) : pulsar->GetOwnerGUID().ToString()));
        return true;
    }

    static bool HandleMythicPlusInfoCommand(ChatHandler* handler)
    {
        MythicPlusSeasonEntry const* season = sMythicPlusMgr->GetSeason();
        DisplaySeasonEntry const* displaySeason = sMythicPlusMgr->GetDisplaySeason();
        handler->SendSysMessage(Trinity::StringFormat("Mythic+ active {}: MythicPlusSeason {} (milestone {}), DisplaySeason {} (season {}), week {}",
            sMythicPlusMgr->IsActive() ? 1 : 0, season ? season->ID : 0, season ? season->MilestoneSeason : 0,
            displaySeason ? displaySeason->ID : 0, sMythicPlusMgr->GetSeasonNumber(), sMythicPlusMgr->GetWeekNumber()));
        handler->SendSysMessage(Trinity::StringFormat("Pool: {}", fmt::format("{}", fmt::join(sMythicPlusMgr->GetSeasonMaps(), " "))));
        handler->SendSysMessage(Trinity::StringFormat("Season affixes: {}", fmt::format("{}", fmt::join(sMythicPlusMgr->GetSeasonAffixes(), " "))));
        std::array<uint32, MAX_KEYSTONE_AFFIXES> const& levels = sMythicPlusMgr->GetAffixLevels();
        handler->SendSysMessage(Trinity::StringFormat("This week (from keystone levels {} {} {} {}): {}", levels[0], levels[1], levels[2], levels[3],
            DescribeAffixes(sMythicPlusMgr->GetWeeklyAffixes())));
        return true;
    }
};

void AddSC_mythicplus_commandscript()
{
    new mythicplus_commandscript();
}
