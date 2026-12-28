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
// Bot commands: a bot's session, level, specialization, talents, gear and items.

#include "GameTables.h"
#include "BotRoutePhase.h"
#include "BotConfig.h"
#include "BotTargetBoard.h"
#include "ItemBonusMgr.h"
#include "StringConvert.h"
#include "Util.h"
#include "ScriptMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerDataStore.h"
#include "BotInstanceController.h"
#include "BotEncounter.h"
#include "BotGuideMgr.h"
#include "BotRouter.h"
#include "BotHealPredict.h"
#include "BotTimeline.h"
#include "GameTime.h"
#include "Group.h"
#include "InstanceLockMgr.h"
#include "InstanceScript.h"
#include "InstancePackets.h"
#include "BotLfgMgr.h"
#include "CombatManager.h"
#include "GameObject.h"
#include "BotMgr.h"
#include "BotPerf.h"
#include "BotPoolMgr.h"
#include "BotQuestMgr.h"
#include "BotGearMgr.h"
#include "BotRotationMgr.h"
#include "BotSpecMgr.h"
#include "BotTalentMgr.h"
#include "BotTravelMgr.h"
#include "BotWalkValidator.h"
#include "GameObjectModel.h"
#include "BotEventLog.h"
#include "VMapManager.h"
#include "VMapFactory.h"
#include "DatabaseEnv.h"
#include "BotStageMgr.h"
#include "CellImpl.h"
#include "CharacterCache.h"
#include "Chat.h"
#include "ChatCommand.h"
#include "DB2Stores.h"
#include "Formulas.h"
#include "GridNotifiers.h"
#include "Item.h"
#include "LFGMgr.h"
#include "Loot.h"
#include "MapManager.h"
#include "MoveSpline.h"
#include "Map.h"
#include "CreatureAI.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "TemporarySummon.h"
#include "PathGenerator.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "PreyHuntMgr.h"
#include "MMapManager.h"
#include "DetourNavMeshQuery.h"
#include "DetourCommon.h"
#include "GridDefines.h"
#include "RaceMask.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringConvert.h"
#include "StringFormat.h"
#include "TerrainMgr.h"
#include "Transport.h"
#include "Util.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <charconv>
#include <cstring>
#include <map>
#include <sstream>
#include "BotCommandHandlers.h"

using namespace Trinity::ChatCommands;

namespace
{
    /// One line per (bot, creature) pair of `.bots scaling`: the level this bot's client is told
    /// for that spawn and every player-facing number the core derives from it *for this bot*.
    /// `Trinity::XP::Gain` is the same helper `KillRewarder` pays the killing blow with.
    void PrintViewerScalingContext(ChatHandler* handler, Player* bot, Creature* creature)
    {
        std::span<uint32 const> conditionalFlags = bot->m_playerData->CtrOptions->ConditionalFlags;
        uint32 const timelineId = bot->m_activePlayerData->UiChromieTimeExpansionID;

        std::string timeline("off");
        if (UIChromieTimeExpansionInfoEntry const* entry = timelineId ? sUIChromieTimeExpansionInfoStore.LookupEntry(timelineId) : nullptr)
        {
            timeline = Trinity::StringFormat("{} (record {}, mask 0x{:X})",
                Player::GetChromieTimeEraName(uint32(entry->ExpansionMask)), timelineId, uint32(entry->ExpansionMask));
        }

        handler->PSendSysMessage("  '%s' level %u, Chromie Time %s, flags[0] %u, sees the spawn: %s, attacking it: %s",
            bot->GetName().c_str(), uint32(bot->GetLevel()), timeline.c_str(),
            conditionalFlags.empty() ? 0u : conditionalFlags[0],
            bot->HaveAtClient(creature) ? "yes" : "no", bot->GetVictim() == creature ? "yes" : "no");

        // Every player-facing number below comes out of the core's own per-target path:
        // GetLevelForTarget clamps the viewer's level into the *viewer's* band, the multipliers
        // scale the creature's health/damage/armor against it, and XP::BaseGain is the level part
        // of Trinity::XP::Gain (which KillRewarder pays with on the killing blow; its kill-damage
        // modifier is 0 here because this creature has not been damaged yet).
        handler->PSendSysMessage("    spawn tuning %d -> viewer tuning %u, band [%d..%d] -> level %u, hp x%.3f, dmg x%.3f, armor x%.3f, base kill XP %u",
            creature->GetContentTuning(),
            sDB2Manager.GetRedirectedContentTuningId(uint32(creature->GetContentTuning()), conditionalFlags),
            creature->GetScalingLevelMinFor(bot), creature->GetScalingLevelMaxFor(bot), uint32(creature->GetLevelForTarget(bot)),
            creature->GetHealthMultiplierForTarget(bot), creature->GetDamageMultiplierForTarget(bot), creature->GetArmorMultiplierForTarget(bot),
            Trinity::XP::BaseGain(uint8(bot->GetLevel()), uint8(creature->GetLevelForTarget(bot))));
    }

    /// The payload this viewer's client receives for the fields it draws a scalable creature's
    /// level from, through the production serializer
    /// (`Creature::WriteUnitDataUpdateForViewer` -> `UF::UnitData::WriteUpdate`). The change mask
    /// is forced to those five fields so the dump is identical on every call; two viewers of one
    /// spawn must produce different bytes. The payload starts with the update field mask
    /// (1 byte blocks mask + 4 bytes per set block) followed by the fields in bit order.
    void DumpViewerScalingBlock(ChatHandler* handler, Player* bot, Creature* creature)
    {
        UF::UnitData::Mask mask;
        mask.Set(32); // "block 1 is present" - the mask the generated serializer gates the
                      // fields of one block on (bits 0, 32, 64, ... are block markers, not fields)
        mask.Set(40); // UF::UnitData::Level
        mask.Set(41); // UF::UnitData::EffectiveLevel
        mask.Set(43); // UF::UnitData::ScalingLevelMin
        mask.Set(44); // UF::UnitData::ScalingLevelMax
        mask.Set(45); // UF::UnitData::ScalingLevelDelta

        ByteBuffer payload;
        creature->WriteUnitDataUpdateForViewer(mask, payload, bot);

        payload.rpos(0);
        std::vector<uint8> bytes(payload.wpos());
        payload.read(bytes.data(), bytes.size());

        std::size_t offset = 0;
        int32 fields[5] = {};
        if (!bytes.empty())
        {
            uint8 const blocksMask = bytes[offset++];
            for (uint32 block = 0; block < 8; ++block)
                if (blocksMask & (1u << block))
                    offset += 4;

            for (std::size_t i = 0; i < 5 && offset + sizeof(int32) <= bytes.size(); ++i, offset += sizeof(int32))
                std::memcpy(&fields[i], bytes.data() + offset, sizeof(int32));

            // WriteBits emits the 32-bit block mask most significant byte first; the fields
            // themselves are appended little endian, as every other integer in the buffer.
        }

        std::string hex;
        for (uint8 byte : bytes)
            hex += Trinity::StringFormat("{:02x} ", byte);

        handler->PSendSysMessage("  block for '%s' (%u bytes): %s", bot->GetName().c_str(), uint32(bytes.size()), hex.c_str());
        handler->PSendSysMessage("    decoded: Level %d, EffectiveLevel %d, ScalingLevelMin %d, ScalingLevelMax %d, ScalingLevelDelta %d",
            fields[0], fields[1], fields[2], fields[3], fields[4]);
    }

    /// One receiver of `.bots lootscale` ( - the item-side mirror of `.bots
    /// scaling`): the level a *drop* of one item id locks to for this receiver, and the item level
    /// the core then reports, through the production award path. `Player::StoreNewItem` is the only
    /// place a loot award has a receiving player - it runs `Item::CreateItem` with the loot row's
    /// context (which pulls the bonus lists `Loot::AddItem` resolves for that context), then
    /// `SetFixedLevel` and, on every later read, `GetItemLevel` - so this calls exactly those three
    /// and prints what they produced. The level lands in `ITEM_MODIFIER_TIMEWALKER_LEVEL` and is
    /// stored on the item, which is why a receiver's level is what a trade or a relog keeps.
    void PrintLootScaleContext(ChatHandler* handler, Player* receiver, uint32 itemId, ItemContext context)
    {
        if (!receiver)
        {
            handler->PSendSysMessage("  (that player is not online)");
            return;
        }

        std::span<uint32 const> conditionalFlags = receiver->m_playerData->CtrOptions->ConditionalFlags;
        uint32 const timelineId = receiver->m_activePlayerData->UiChromieTimeExpansionID;

        std::string timeline("off");
        if (UIChromieTimeExpansionInfoEntry const* entry = timelineId ? sUIChromieTimeExpansionInfoStore.LookupEntry(timelineId) : nullptr)
            timeline = Trinity::StringFormat("{} (record {}, mask 0x{:X})",
                Player::GetChromieTimeEraName(uint32(entry->ExpansionMask)), timelineId, uint32(entry->ExpansionMask));

        handler->PSendSysMessage("  '%s' level %u, Chromie Time %s, flags[0] %u",
            receiver->GetName().c_str(), uint32(receiver->GetLevel()), timeline.c_str(),
            conditionalFlags.empty() ? 0u : conditionalFlags[0]);

        Item* item = Item::CreateItem(itemId, 1, context, receiver, true);
        if (!item)
        {
            handler->PSendSysMessage("    Item::CreateItem refused item %u for '%s'.", itemId, receiver->GetName().c_str());
            return;
        }

        ItemTemplate const* proto = item->GetTemplate();
        handler->PSendSysMessage("    item '%s': base item level %d, required level %d, bonus lists %zu, own tuning %u -> viewer tuning %u",
            proto->GetName(handler->GetSessionDbcLocale()), proto->GetBaseItemLevel(), proto->GetBaseRequiredLevel(),
            item->GetBonusListIDs().size(), item->GetScalingContentTuningId(),
            sDB2Manager.GetRedirectedContentTuningId(item->GetScalingContentTuningId(), conditionalFlags));

        // The same call `Player::StoreNewItem` makes: the receiver's own level, handed to the core's
        // fixed-level lock, which clamps it through the band *this* receiver's content tuning
        // resolves to.
        item->SetFixedLevel(receiver);
        uint32 const lockedLevel = item->GetModifier(ITEM_MODIFIER_TIMEWALKER_LEVEL);
        handler->PSendSysMessage("    a drop of it locks to level %u%s, so its item level for '%s' is %u",
            lockedLevel, lockedLevel ? " (ITEM_MODIFIER_TIMEWALKER_LEVEL, stored on the item)" : " (this item carries no fixed-level bonus: its level is recomputed per holder)",
            receiver->GetName().c_str(), item->GetItemLevel(receiver));

        delete item;

        // And what this receiver already carries: a real drop's own numbers, read back off the item
        // it created rather than resolved again here. Two receivers that looted the same drop must
        // show the two levels above.
        bool any = false;
        receiver->ForEachItem(ItemSearchLocation::Equipment | ItemSearchLocation::Inventory | ItemSearchLocation::Bank, [&](Item* owned) -> ItemSearchCallbackResult
        {
            if (owned->GetEntry() != itemId)
                return ItemSearchCallbackResult::Continue;

            any = true;
            handler->PSendSysMessage("    owns %s: locked level %u, item level %u, quality %u",
                owned->GetGUID().ToString().c_str(), owned->GetModifier(ITEM_MODIFIER_TIMEWALKER_LEVEL),
                owned->GetItemLevel(receiver), owned->GetQuality());
            return ItemSearchCallbackResult::Continue;
        });

        if (!any)
            handler->PSendSysMessage("    owns no copy of item %u (nothing looted yet)", itemId);
    }
}

namespace BotCommands
{
    bool HandleBotsLoginCommand(ChatHandler* handler, std::string_view botName)
    {
        std::string error;
        if (!sBotMgr->LoginBotByName(std::string(botName), error))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is logging in (roster: enabled).", botName));
        return true;
    }

    // .bots level <bot> <level>: `Player::GiveLevel` and the follow-ups `.character level` runs on an online target.
    bool HandleBotsLevelCommand(ChatHandler* handler, std::string_view botName, int16 level)
    {
        Player* bot = FindStagedBot(handler, botName);
        if (!bot)
            return false;

        uint8 const oldLevel = bot->GetLevel();
        uint8 const newLevel = uint8(std::clamp<int16>(level, 1, int16(STRONG_MAX_LEVEL)));
        bot->GiveLevel(newLevel);
        bot->InitTalentForLevel();
        bot->SetXP(0);
        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' level {} -> {}.", bot->GetName(), uint32(oldLevel), uint32(bot->GetLevel())));
        return true;
    }

    bool HandleBotsCreateCommand(ChatHandler* handler, std::string_view botName,
        Optional<uint8> raceArg, Optional<uint8> classArg, Optional<uint8> genderArg)
    {
        uint8 const race = raceArg.value_or(uint8(sBotConfig->Test.Race));
        uint8 const charClass = classArg.value_or(uint8(sBotConfig->Test.Class));
        uint8 const gender = genderArg.value_or(uint8(sBotConfig->Test.Gender));
        bool const useNPE = sBotConfig->Test.UseNPE;

        // `.bots create random` draws an unused name from the client's
        // NameGen.db2 data (the character-creation randomize button), so a
        // handful of bots can be created without hand-picking names.
        std::string name(botName);
        if (StringEqualI(name, "random") || name == "-" || name == "?")
        {
            name = sBotMgr->GenerateBotName(race, gender);
            if (name.empty())
            {
                handler->SendSysMessage("Could not generate a free random name for that race/gender.");
                handler->SetSentErrorMessage(true);
                return false;
            }
        }

        std::string error;
        BotCreationResult result = sBotMgr->CreateBot(name, race, charClass, gender, useNPE, error, "gm");
        if (!result.Ok())
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (result.Created)
            handler->SendSysMessage(Trinity::StringFormat("Created bot '{}' (guid {}) on game account {}.",
                name, result.Guid.ToString(), result.GameAccountName));
        else
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' already exists (guid {}) on game account {}.",
                name, result.Guid.ToString(), result.GameAccountName));
        return true;
    }

    bool HandleBotsListCommand(ChatHandler* handler)
    {
        BotPoolStatus const pool = sBotPoolMgr->GetStatus();
        handler->PSendSysMessage("Bot pool: %s, %u enabled of %u rostered, %u online, %u loading (Bot.AutoLogin.Min = %u, Max = %u).",
            pool.Active ? "active" : "inactive", pool.Enabled, pool.RosterSize, pool.Online, pool.Pending, pool.Min, pool.Max);

        std::vector<BotInfo> bots = sBotMgr->GetBotInfos();
        if (bots.empty())
        {
            handler->SendSysMessage("No bots are currently logged in.");
            return true;
        }

        handler->PSendSysMessage("Logged-in bots (%u):", uint32(bots.size()));
        for (BotInfo const& bot : bots)
            handler->PSendSysMessage("| %-14.14s | %-24.24s | %-12.12s | %-10.10s | %-12.12s | %-28.28s | %s |",
                bot.Name.c_str(), bot.Guid.ToString().c_str(), bot.GameAccountName.c_str(),
                GetBotGoalName(bot.Goal), BotRotationMgr::GetSpecName(bot.RotationSpec).c_str(),
                bot.Frontier.c_str(), bot.InWorld ? "in world" : "loading");
        return true;
    }

    bool HandleBotsLogoutCommand(ChatHandler* handler, std::string_view botName)
    {
        std::string error;
        bool wasOffline = false;
        if (!sBotMgr->LogoutBotByName(std::string(botName), error, &wasOffline))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (wasOffline)
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' was already offline; it is parked (the auto-login pool will leave it offline; `.bots login` brings it back).", botName));
            return true;
        }

        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' has been logged out and parked (the auto-login pool will leave it offline; `.bots login` brings it back).", botName));
        return true;
    }

    bool HandleBotsDeleteCommand(ChatHandler* handler, std::string_view botName)
    {
        bool deferred = false;
        std::string error;
        if (!sBotMgr->DeleteBotByName(std::string(botName), deferred, error))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (deferred)
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' left the roster and is logging out; its character is erased once the session is gone (a \"Bot '<name>' ... deleted\" line in Bots.log confirms it).", botName));
        else
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' deleted: character, bot state and history erased.", botName));
        return true;
    }

    // .bots traitcheck <bot>: read-only. Every entry of the active combat trait config: its definition spell, whether
    // the bot knows it and, for a passive spell, whether its aura is applied. Prints the entries that miss either and a total.
    bool HandleBotsTraitCheckCommand(ChatHandler* handler, std::string_view botName)
    {
        Player* bot = FindStagedBot(handler, botName);
        if (!bot)
            return false;
        int32 const configId = bot->m_activePlayerData->ActiveCombatTraitConfigID;
        UF::TraitConfig const* config = bot->GetTraitConfig(configId);
        if (!config)
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' has no active combat trait config ({}).", bot->GetName(), configId));
            return true;
        }
        uint32 entries = 0, withSpell = 0, unknown = 0, passive = 0, noAura = 0, inactive = 0;
        int32 const activeSubTree = bot->m_playerData->CurrentCombatTraitConfigSubTreeID;
        for (UF::TraitEntry const& entry : config->Entries)
        {
            ++entries;
            // The core grants every hero subtree's keystone entry; only the active subtree's entries apply their spells.
            if (TraitNodeEntry const* node = sTraitNodeStore.LookupEntry(entry.TraitNodeID); node && node->TraitSubTreeID && node->TraitSubTreeID != activeSubTree)
            {
                ++inactive;
                continue;
            }
            TraitNodeEntryEntry const* nodeEntry = sTraitNodeEntryStore.LookupEntry(entry.TraitNodeEntryID);
            TraitDefinitionEntry const* definition = nodeEntry ? sTraitDefinitionStore.LookupEntry(nodeEntry->TraitDefinitionID) : nullptr;
            if (!definition || !definition->SpellID)
                continue;
            ++withSpell;
            SpellInfo const* info = sSpellMgr->GetSpellInfo(definition->SpellID, DIFFICULTY_NONE);
            bool const known = bot->HasSpell(definition->SpellID);
            bool const isPassive = info && info->IsPassive();
            bool const aura = bot->HasAura(definition->SpellID);
            if (isPassive)
                ++passive;
            if (!known)
                ++unknown;
            if (isPassive && !aura)
                ++noAura;
            if (!known || (isPassive && !aura))
                handler->SendSysMessage(Trinity::StringFormat("node {} entry {} rank {}+{} spell {} '{}' known {} passive {} aura {}",
                    entry.TraitNodeID, entry.TraitNodeEntryID, entry.Rank, entry.GrantedRanks, definition->SpellID,
                    info ? info->SpellName->Str[sWorld->GetDefaultDbcLocale()] : "?", known ? 1 : 0, isPassive ? 1 : 0, aura ? 1 : 0));
        }
        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' spec {} config {} subtree {}: {} entries, {} in an inactive hero subtree, {} with a spell, {} not known, {} passive, {} passive without its aura",
            bot->GetName(), uint32(bot->GetPrimarySpecialization()), configId, activeSubTree,
            entries, inactive, withSpell, unknown, passive, noAura));
        return true;
    }

    // .bots stats <bot>: read-only. The character sheet the bot fights with: level, average equipped item level,
    // primary stats, attack and spell power, each secondary rating with its percent, the school damage percent
    // multipliers, every aura on the bot that raises a primary stat or damage done, and every non-passive aura.
    bool HandleBotsStatsCommand(ChatHandler* handler, std::string_view botName)
    {
        Player* bot = FindStagedBot(handler, botName);
        if (!bot)
            return false;
        auto const& apd = bot->m_activePlayerData;
        handler->SendSysMessage(Trinity::StringFormat("{} level {} spec {} ilvl {:.1f} | str {:.0f} agi {:.0f} sta {:.0f} int {:.0f} | ap {:.0f} sp {} | health {}",
            bot->GetName(), bot->GetLevel(), uint32(bot->GetPrimarySpecialization()), bot->GetAverageItemLevel(),
            bot->GetStat(STAT_STRENGTH), bot->GetStat(STAT_AGILITY), bot->GetStat(STAT_STAMINA), bot->GetStat(STAT_INTELLECT),
            bot->GetTotalAttackPowerValue(BASE_ATTACK), bot->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_ALL), bot->GetMaxHealth()));
        handler->SendSysMessage(Trinity::StringFormat("  rating crit {} ({:.2f}% spell, {:.2f}% melee) haste {} ({:.2f}%, spell haste mult {:.4f}) mastery {} ({:.2f} points) vers {} ({:.2f}%) leech {} ({:.2f}%) avoidance {}",
            int32(apd->CombatRatings[CR_CRIT_SPELL]), *apd->SpellCritPercentage, *apd->CritPercentage,
            int32(apd->CombatRatings[CR_HASTE_SPELL]), bot->GetRatingBonusValue(CR_HASTE_SPELL), float(bot->m_unitData->ModSpellHaste),
            int32(apd->CombatRatings[CR_MASTERY]), *apd->Mastery,
            int32(apd->CombatRatings[CR_VERSATILITY_DAMAGE_DONE]), bot->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_DONE),
            int32(apd->CombatRatings[CR_LIFESTEAL]), bot->GetRatingBonusValue(CR_LIFESTEAL), int32(apd->CombatRatings[CR_AVOIDANCE])));
        handler->SendSysMessage(Trinity::StringFormat("  rating per percent at level {}: crit {:.2f} haste {:.2f} mastery {:.2f} vers {:.2f} | school pct done phys {:.3f} holy {:.3f} fire {:.3f} nature {:.3f} frost {:.3f} shadow {:.3f} arcane {:.3f} | aura vers {}",
            bot->GetLevel(), 1.0f / bot->GetRatingMultiplier(CR_CRIT_SPELL), 1.0f / bot->GetRatingMultiplier(CR_HASTE_SPELL),
            1.0f / bot->GetRatingMultiplier(CR_MASTERY), 1.0f / bot->GetRatingMultiplier(CR_VERSATILITY_DAMAGE_DONE),
            float(apd->ModDamageDonePercent[0]), float(apd->ModDamageDonePercent[1]), float(apd->ModDamageDonePercent[2]), float(apd->ModDamageDonePercent[3]),
            float(apd->ModDamageDonePercent[4]), float(apd->ModDamageDonePercent[5]), float(apd->ModDamageDonePercent[6]),
            bot->GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY)));
        for (AuraType type : { SPELL_AURA_MOD_TOTAL_STAT_PERCENTAGE, SPELL_AURA_MOD_STAT, SPELL_AURA_MOD_PERCENT_STAT, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE,
                 SPELL_AURA_MOD_VERSATILITY, SPELL_AURA_MOD_RATING, SPELL_AURA_MOD_SPELL_POWER_PCT, SPELL_AURA_MOD_ATTACK_POWER_PCT,
                 SPELL_AURA_MOD_MELEE_RANGED_CASTING_HASTE, SPELL_AURA_MOD_MELEE_HASTE_NO_REGEN, SPELL_AURA_MOD_MELEE_HASTE })
            for (AuraEffect const* aurEff : bot->GetAuraEffectsByType(type))
                handler->SendSysMessage(Trinity::StringFormat("  aura {} '{}' eff {} type {} misc {} amount {}",
                    aurEff->GetId(), aurEff->GetSpellInfo()->SpellName->Str[sWorld->GetDefaultDbcLocale()], uint32(aurEff->GetEffIndex()),
                    uint32(type), aurEff->GetMiscValue(), aurEff->GetAmount()));
        // Every aura on the bot that is not a passive (raid buffs such as Skyfury's mastery, consumables, Well Fed).
        {
            std::string auras;
            for (auto const& [auraId, application] : bot->GetAppliedAuras())
            {
                SpellInfo const* const info = application->GetBase()->GetSpellInfo();
                if (info->IsPassive())
                    continue;
                auras += Trinity::StringFormat("{}{} '{}'", auras.empty() ? "" : ", ", auraId, info->SpellName->Str[sWorld->GetDefaultDbcLocale()]);
            }
            handler->SendSysMessage(Trinity::StringFormat("  auras: {}", auras));
        }
        // One line per equipped item: its item level, quality, bonus lists and each template stat slot as
        // `type=value` after the item level stamina and combat rating multipliers Player::_ApplyItemBonuses applies.
        for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
        {
            Item* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            if (!item)
                continue;
            ItemTemplate const* proto = item->GetTemplate();
            uint32 const itemLevel = item->GetItemLevel(bot);
            std::string bonuses;
            for (int32 bonusListId : item->GetBonusListIDs())
                bonuses += Trinity::StringFormat("{}{}", bonuses.empty() ? "" : "/", bonusListId);
            std::string stats;
            for (uint8 i = 0; i < MAX_ITEM_PROTO_STATS; ++i)
            {
                int32 const statType = item->GetItemStatType(i);
                if (statType == -1)
                    continue;
                float val = item->GetItemStatValue(i, bot);
                if (val == 0.0f)
                    continue;
                if (statType == ITEM_MOD_STAMINA)
                {
                    if (GtStaminaMultByILvl const* staminaMult = sStaminaMultByILvlGameTable.GetRow(itemLevel))
                        val *= GetIlvlStatMultiplier(staminaMult, proto->GetInventoryType());
                }
                else if (statType >= ITEM_MOD_DEFENSE_SKILL_RATING && statType != ITEM_MOD_STRENGTH && statType != ITEM_MOD_AGILITY
                    && statType != ITEM_MOD_INTELLECT && statType != ITEM_MOD_SPIRIT && statType < ITEM_MOD_AGI_STR_INT)
                {
                    if (GtCombatRatingsMultByILvl const* ratingMult = sCombatRatingsMultByILvlGameTable.GetRow(itemLevel))
                        val *= GetIlvlStatMultiplier(ratingMult, proto->GetInventoryType());
                }
                stats += Trinity::StringFormat(" {}={:.0f}(pct {})", statType, std::round(val), item->GetBonus()->StatPercentEditor[i]);
            }
            handler->SendSysMessage(Trinity::StringFormat("  item slot {} {} ilvl {} quality {} inv {} squish {} offsetcurve {} bonus {} |{}",
                uint32(slot), item->GetEntry(), itemLevel, item->GetQuality(), uint32(proto->GetInventoryType()),
                item->GetBonus()->ItemSquishEraID, item->GetBonus()->ItemLevelOffsetCurveId, bonuses, stats));
        }
        return true;
    }

    // .bots knows <bot> <spellId>: read-only `Player::HasSpell`. A skill-line spell the core grants
    // on level-up is not a `character_spell` row, so the spellbook is read from the online bot.
    bool HandleBotsKnowsCommand(ChatHandler* handler, std::string_view botName, uint32 spellId)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(botName);
        if (!bot)
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is not online.", botName));
            handler->SetSentErrorMessage(true);
            return false;
        }
        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' (class {}, level {}) HasSpell({}) = {}",
            bot->GetName(), uint32(bot->GetClass()), uint32(bot->GetLevel()), spellId, bot->HasSpell(spellId) ? 1 : 0));
        // The aura of that spell on the bot, each effect's aura type and amount.
        if (Aura const* aura = bot->GetAura(spellId))
            for (AuraEffect const* aurEff : aura->GetAuraEffects())
                if (aurEff)
                    handler->SendSysMessage(Trinity::StringFormat("Bot '{}' aura {} effect {}: aura type {}, misc {}, amount {}",
                        bot->GetName(), spellId, uint32(aurEff->GetEffIndex()), uint32(aurEff->GetAuraType()),
                        aurEff->GetMiscValue(), aurEff->GetAmount()));
        return true;
    }

    bool HandleBotsSetCommand(ChatHandler* handler, std::string_view botName, std::string_view what, uint32 a, Optional<uint32> b)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(botName);
        if (!bot)
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is not online.", botName));
            handler->SetSentErrorMessage(true);
            return false;
        }
        if (what == "hp")
            bot->SetHealth(std::max<uint64>(1, CalculatePct(bot->GetMaxHealth(), a)));
        else if (what == "power" && b)
            bot->SetPower(Powers(a), int32(*b));
        else if (what == "unaura")
            bot->RemoveAurasDueToSpell(a);
        else if (what == "durability") // the death path: every equipped item loses `a` percent
            bot->DurabilityLossAll(std::min<uint32>(a, 100) / 100.0, false);
        else if (what == "money") // ModifyMoney(+a copper)
            bot->ModifyMoney(int64(a));
        else
        {
            handler->SendSysMessage("Usage: .bots set <bot> hp <pct> | power <type> <value> | unaura <spellId> | durability <lossPct> | money <copper>");
            handler->SetSentErrorMessage(true);
            return false;
        }
        BotEvent("Debug", "test", "set").Bot(bot).By("gm").Str("what", what).UInt("a", a).Int("b", b ? int64(*b) : -1).Emit();
        handler->SendSysMessage(Trinity::StringFormat("set {} {}: {}", what, a, DescribeStagedBot(bot)));
        return true;
    }

    /// `.bots spec <botname> [<spec>]` - show a bot's specialization (and the
    /// roster role counts plus the class's tank/heal/damage specs the automatic
    /// policy reads), or set it through the same `Player::ActivateTalentGroup`
    /// path the policy and the LFG roles use. `auto` lets the policy pick (role
    /// toward 20% tank / 80% damage, then the least-carried spec); setting a spec
    /// while the bot's rotation is pinned is refused. A heal spec set on a bot
    /// outside any group or finder seat is left for a damage spec on its next
    /// spec check (pin the rotation to keep it).
    /// `.bots spec rebalance [apply]` - plan (no argument) or apply the one-time
    /// move of idle, unpinned, online damage bots into the tank role until the
    /// online roles reach round(0.2 N) tanks.
    // .bots talents <bot> [<build>|clear|list]: `list` (or no argument) prints the named builds of the
    // bot's specialization and its current override; `<build>` makes an online bot of that specialization use the
    // named build in place of its spec's `bot_talent_build`; `clear` returns it to the spec's build. The choice is
    // kept in `bot_talent_override` across relogs and restarts; BotTalentMgr applies it on the bot's next
    // out-of-combat update (the `Combat spec talent` event names the build).
    bool HandleBotsTalentsCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> const& arg)
    {
        std::string normalized(botName);
        if (!normalizePlayerName(normalized))
        {
            handler->SendSysMessage("Invalid character name.");
            handler->SetSentErrorMessage(true);
            return false;
        }

        CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(normalized);
        if (!entry)
        {
            handler->SendSysMessage(Trinity::StringFormat("No character named '{}' exists.", botName));
            handler->SetSentErrorMessage(true);
            return false;
        }

        Player* bot = nullptr;
        if (WorldSession* session = sBotMgr->GetBotSession(entry->Guid))
            bot = session->GetPlayer();
        if (!bot && !sBotSpecMgr->IsRosterBot(entry->Guid))
        {
            handler->SendSysMessage(Trinity::StringFormat("Character '{}' is not a bot.", botName));
            handler->SetSentErrorMessage(true);
            return false;
        }

        uint32 const specId = bot ? uint32(bot->GetPrimarySpecialization()) : sBotSpecMgr->GetKnownSpec(entry->Guid);
        std::string const current = sBotTalentMgr->GetOverride(entry->Guid);

        if (!arg || StringEqualI(*arg, "list"))
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' spec {} ({}): override '{}'.", normalized, specId,
                BotRotationMgr::GetSpecName(specId), current.empty() ? "none - the spec's build" : current));
            std::vector<BotTalentMgr::NamedBuildInfo> const builds = sBotTalentMgr->GetNamedBuilds(specId);
            if (builds.empty())
                handler->SendSysMessage("  no named build for this specialization.");
            for (BotTalentMgr::NamedBuildInfo const& build : builds)
                handler->SendSysMessage(Trinity::StringFormat("  {}{}: spec {}, hero subtree {}, {} ranks - {}", build.Name,
                    StringEqualI(build.Name, current) ? " (current)" : "", build.Spec, build.HeroSubTree, build.Ranks, build.Source));
            return true;
        }

        if (StringEqualI(*arg, "clear"))
        {
            sBotTalentMgr->SetOverride(entry->Guid, "");
            BotEvent("Combat", "spec", "talent_override").Guid(entry->Guid).By("gm").Str("build", "").Str("previous", current).Emit();
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}': override '{}' cleared; the spec's build applies on its next out-of-combat update.",
                normalized, current.empty() ? "none" : current));
            return true;
        }

        BotTalentMgr::NamedBuildInfo info;
        if (!sBotTalentMgr->FindNamedBuild(*arg, &info))
        {
            handler->SendSysMessage(Trinity::StringFormat("No named talent build '{}' (`.bots talents {} list`).", *arg, normalized));
            handler->SetSentErrorMessage(true);
            return false;
        }
        if (!bot)
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is not logged in; a named build is set on an online bot.", normalized));
            handler->SetSentErrorMessage(true);
            return false;
        }
        if (info.Spec != specId)
        {
            handler->SendSysMessage(Trinity::StringFormat("Build '{}' is for spec {}; bot '{}' is spec {}.", info.Name, info.Spec, normalized, specId));
            handler->SetSentErrorMessage(true);
            return false;
        }

        sBotTalentMgr->SetOverride(entry->Guid, info.Name);
        BotEvent("Combat", "spec", "talent_override").Bot(bot).By("gm").Str("build", info.Name).Str("previous", current).Emit();
        handler->SendSysMessage(Trinity::StringFormat("Bot '{}': named build '{}' set (was '{}'); it applies on the bot's next out-of-combat update{}.",
            normalized, info.Name, current.empty() ? "none" : current, bot->IsInCombat() ? " (the bot is in combat now)" : ""));
        return true;
    }

    bool HandleBotsSpecCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> const& specArg)
    {
        if (StringEqualI(botName, "rebalance"))
        {
            bool const apply = specArg && StringEqualI(*specArg, "apply");
            if (specArg && !apply)
            {
                handler->SendSysMessage("Usage: .bots spec rebalance [apply] (no argument = dry run)");
                handler->SetSentErrorMessage(true);
                return false;
            }

            std::vector<std::string> lines;
            sBotSpecMgr->Rebalance(apply, lines);
            for (std::string const& line : lines)
                handler->SendSysMessage(line);
            return true;
        }

        std::string normalized(botName);
        if (!normalizePlayerName(normalized))
        {
            handler->SendSysMessage("Invalid character name.");
            handler->SetSentErrorMessage(true);
            return false;
        }

        CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(normalized);
        if (!entry)
        {
            handler->SendSysMessage(Trinity::StringFormat("No character named '{}' exists.", botName));
            handler->SetSentErrorMessage(true);
            return false;
        }

        Player* bot = nullptr;
        if (WorldSession* session = sBotMgr->GetBotSession(entry->Guid))
            bot = session->GetPlayer();

        if (!bot && !sBotSpecMgr->IsRosterBot(entry->Guid))
        {
            handler->SendSysMessage(Trinity::StringFormat("Character '{}' is not a bot.", botName));
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (!specArg)
        {
            uint32 const primary = bot ? uint32(bot->GetPrimarySpecialization()) : sBotSpecMgr->GetKnownSpec(entry->Guid);
            uint32 const rotation = bot ? sBotRotationMgr->GetRotationSpec(bot)
                                        : sBotRotationMgr->GetRotationSpecForClass(entry->Guid, entry->Class, entry->Level, primary);
            handler->SendSysMessage(sBotSpecMgr->DescribeSpec(normalized, entry->Class, primary, rotation));

            if (uint32 const pinned = sBotRotationMgr->GetStoredBotRotation(entry->Guid))
                handler->SendSysMessage(Trinity::StringFormat(
                    "Rotation pinned by the operator ('{}'): the specialization is left alone; '.bots rotation {} auto' clears it.",
                    BotRotationMgr::GetSpecName(pinned), normalized));
            return true;
        }

        if (!bot)
        {
            handler->SendSysMessage(Trinity::StringFormat(
                "Bot '{}' is not logged in; `.bots spec` changes a live specialization (only the rotation can be pinned offline, with `.bots rotation`).",
                normalized));
            handler->SetSentErrorMessage(true);
            return false;
        }

        std::string error;
        Optional<uint32> spec = sBotRotationMgr->ParseRotationSpec(*specArg, bot, error);
        if (!spec)
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        Optional<uint32> result = sBotSpecMgr->SetSpec(bot, *spec, error);
        if (!result)
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' specialization: {}.", normalized, BotRotationMgr::GetSpecName(*result)));
        return true;
    }

    /// The equipped item-level summary shared by `.bots gear <name>` and `.bots gear all`.
    /// The average is the core's own `Player::GetAverageItemLevel`; the lowest slot skips shirt,
    /// tabard, ranged and an empty off-hand (a two-hander leaves it empty).
    struct GearIlvl
    {
        float Avg = 0.0f;
        uint32 Slots = 0;
        uint32 LowestIlvl = 0;
        char const* LowestSlot = "-";
        std::string LowestItem = "-";
    };

    GearIlvl SummarizeEquipped(Player* bot)
    {
        static char const* const slotNames[] = { "head", "neck", "shoulders", "shirt", "chest", "waist", "legs", "feet",
            "wrists", "hands", "finger1", "finger2", "trinket1", "trinket2", "back", "mainhand", "offhand", "ranged", "tabard" };

        GearIlvl out;
        out.Avg = bot->GetAverageItemLevel();
        bool any = false;
        for (uint8 i = EQUIPMENT_SLOT_START; i < EQUIPMENT_SLOT_END; ++i)
        {
            if (i == EQUIPMENT_SLOT_BODY || i == EQUIPMENT_SLOT_TABARD || i == EQUIPMENT_SLOT_RANGED)
                continue;
            Item* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, i);
            if (!item)
                continue;
            uint32 const ilvl = item->GetItemLevel(bot);
            ++out.Slots;
            if (!any || ilvl < out.LowestIlvl)
            {
                any = true;
                out.LowestIlvl = ilvl;
                out.LowestSlot = slotNames[i];
                out.LowestItem = item->GetTemplate()->GetName(sWorld->GetDefaultDbcLocale());
            }
        }
        return out;
    }

    std::string GearClassSpec(Player* bot)
    {
        std::string out = "?";
        if (ChrClassesEntry const* cls = sChrClassesStore.LookupEntry(bot->GetClass()))
            out = cls->Name[sWorld->GetDefaultDbcLocale()];
        if (ChrSpecializationEntry const* spec = sChrSpecializationStore.LookupEntry(sBotGearMgr->GetGearSpec(bot)))
            out += "/" + std::string(spec->Name[sWorld->GetDefaultDbcLocale()]);
        return out;
    }

    bool HandleBotsGearAll(ChatHandler* handler)
    {
        std::vector<Player*> players;
        for (BotInfo const& info : sBotMgr->GetBotInfos())
            if (WorldSession* session = sBotMgr->GetBotSession(info.Guid))
                if (Player* p = session->GetPlayer())
                    players.push_back(p);

        std::sort(players.begin(), players.end(), [](Player* a, Player* b)
        {
            return a->GetLevel() != b->GetLevel() ? a->GetLevel() < b->GetLevel() : a->GetName() < b->GetName();
        });

        std::map<uint32, std::pair<float, uint32>> bands;
        for (Player* p : players)
        {
            GearIlvl const g = SummarizeEquipped(p);
            handler->PSendSysMessage("%s L%u %s: avg ilvl %.1f, lowest %s %u", p->GetName().c_str(), uint32(p->GetLevel()),
                GearClassSpec(p).c_str(), g.Avg, g.LowestSlot, g.LowestIlvl);
            auto& band = bands[uint32(p->GetLevel()) / 10];
            band.first += g.Avg;
            ++band.second;
        }

        handler->PSendSysMessage("gear all: %u bot(s)", uint32(players.size()));
        for (auto const& [band, sum] : bands)
            handler->PSendSysMessage("band L%u-%u: mean avg ilvl %.1f (%u bot(s))", band * 10, band * 10 + 9,
                sum.first / sum.second, sum.second);
        return true;
    }

    /// `.bots gear <bot|all> provision [tank|healer|dps] [normal|heroic|mythic|mplus <N>|raid]` - provisions the
    /// spec set now (the bot's own spec, or the spec the role resolves to) and prints the equipped summary. A context
    /// word generates each piece as a drop of that ItemContext (Dungeon_Normal, Dungeon_Heroic, Dungeon_Mythic,
    /// MythicPlus_End_of_Run at keystone level N, Raid_Normal); without one, the configured level-band set.
    bool HandleBotsGearProvision(ChatHandler* handler, std::vector<Player*> const& bots,
        std::vector<std::string_view> const& args)
    {
        static char const* const usage =
            "Usage: .bots gear <bot|all> provision [tank|healer|dps] [normal|heroic|mythic|mplus <N>|raid]";
        uint8 role = 0;
        Optional<ItemBonusMgr::ItemBonusGenerationParams> drop;
        for (size_t i = 0; i < args.size(); ++i)
        {
            std::string_view const arg = args[i];
            if (StringEqualI(arg, "tank"))
                role = lfg::PLAYER_ROLE_TANK;
            else if (StringEqualI(arg, "healer"))
                role = lfg::PLAYER_ROLE_HEALER;
            else if (StringEqualI(arg, "dps"))
                role = lfg::PLAYER_ROLE_DAMAGE;
            else if (!drop && StringEqualI(arg, "normal"))
                drop.emplace(ItemContext::Dungeon_Normal);
            else if (!drop && StringEqualI(arg, "heroic"))
                drop.emplace(ItemContext::Dungeon_Heroic);
            else if (!drop && StringEqualI(arg, "mythic"))
                drop.emplace(ItemContext::Dungeon_Mythic);
            else if (!drop && StringEqualI(arg, "raid"))
                drop.emplace(ItemContext::Raid_Normal);
            else if (!drop && StringEqualI(arg, "mplus") && i + 1 < args.size())
            {
                int32 keystone = 0;
                std::string_view const n = args[++i];
                auto const [ptr, ec] = std::from_chars(n.data(), n.data() + n.size(), keystone);
                if (ec != std::errc() || ptr != n.data() + n.size() || keystone < 2)
                {
                    handler->SendSysMessage("mplus takes a keystone level of 2 or more.");
                    handler->SetSentErrorMessage(true);
                    return false;
                }
                drop.emplace(ItemContext::MythicPlus_End_of_Run, keystone);
            }
            else
            {
                handler->SendSysMessage(usage);
                handler->SetSentErrorMessage(true);
                return false;
            }
        }

        uint32 refused = 0;
        for (Player* bot : bots)
        {
            // The operator replaces the gear: a stage file's pin on its exact set no longer holds (a stage line's own
            // provision keeps it).
            if (!sBotStageMgr->IsRunningStageCommand())
                sBotStageMgr->SetGearPinned(bot->GetGUID(), false);
            std::string error;
            uint32 const equipped = sBotGearMgr->ProvisionOnCommand(bot, role, drop ? &*drop : nullptr, error);
            if (!error.empty())
            {
                handler->SendSysMessage(error);
                ++refused;
                continue;
            }

            GearIlvl const g = SummarizeEquipped(bot);
            handler->PSendSysMessage("%s provisioned %u item(s); equipped: %u slot(s), avg ilvl %.1f, lowest %s %u (%s), bot level %u",
                bot->GetName().c_str(), equipped, g.Slots, g.Avg, g.LowestSlot, g.LowestIlvl, g.LowestItem.c_str(),
                uint32(bot->GetLevel()));
        }
        // A bot the provision refused is an error of the command: a stage line reports it as failed, not as done.
        if (refused)
        {
            handler->SetSentErrorMessage(true);
            return false;
        }
        return true;
    }

    /// `.bots gear <botname> [<limit>]` - what the autogear advisor thinks of the
    /// items the bot is carrying (usability, score, the slot it would take and
    /// whether it beats what is equipped there).
    bool HandleBotsGearCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> arg1,
        Optional<std::string_view> arg2, Optional<std::string_view> arg3, Optional<std::string_view> arg4)
    {
        if (arg1 && StringEqualI(*arg1, "provision"))
        {
            std::vector<Player*> bots;
            if (StringEqualI(botName, "all"))
            {
                for (BotInfo const& info : sBotMgr->GetBotInfos())
                    if (WorldSession* session = sBotMgr->GetBotSession(info.Guid))
                        if (Player* p = session->GetPlayer())
                            bots.push_back(p);
            }
            else if (Player* p = ObjectAccessor::FindConnectedPlayerByName(std::string(botName)))
                bots.push_back(p);
            else
            {
                handler->SendSysMessage("No such bot is logged in.");
                handler->SetSentErrorMessage(true);
                return false;
            }
            std::vector<std::string_view> args;
            for (Optional<std::string_view> const* arg : { &arg2, &arg3, &arg4 })
                if (*arg)
                    args.push_back(**arg);
            return HandleBotsGearProvision(handler, bots, args);
        }

        Optional<uint32> limitArg;
        if (arg1)
        {
            uint32 value = 0;
            auto const [ptr, ec] = std::from_chars(arg1->data(), arg1->data() + arg1->size(), value);
            if (ec != std::errc() || ptr != arg1->data() + arg1->size())
            {
                handler->SendSysMessage("Usage: .bots gear <bot|all> [<limit>] | .bots gear <bot|all> provision [tank|healer|dps] [normal|heroic|mythic|mplus <N>|raid]");
                handler->SetSentErrorMessage(true);
                return false;
            }
            limitArg = value;
        }

        if (StringEqualI(botName, "all"))
            return HandleBotsGearAll(handler);

        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot)
        {
            handler->SendSysMessage("No such bot is logged in.");
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (!sBotGearMgr->IsLoaded())
        {
            handler->SendSysMessage("The gear advisor data is not loaded (bot_gear* tables empty?).");
            handler->SetSentErrorMessage(true);
            return false;
        }

        uint32 const limit = limitArg.value_or(12);
        std::vector<std::string> lines;
        uint32 usable = 0;
        uint32 upgrades = 0;

        bot->ForEachItem(ItemSearchLocation::Inventory, [&](Item* item) -> ItemSearchCallbackResult
        {
            if (!item)
                return ItemSearchCallbackResult::Continue;

            std::string const line = sBotGearMgr->DescribeItem(item, bot);
            if (line.find("not usable") == std::string::npos)
                ++usable;
            if (line.find("UPGRADE") != std::string::npos)
                ++upgrades;

            if (lines.size() < limit)
                lines.push_back(line);

            return ItemSearchCallbackResult::Continue;
        });

        handler->PSendSysMessage("Bot '%s' gear (spec %u): %u item(s) in the bags, %u usable, %u upgrade(s)",
            bot->GetName().c_str(), sBotGearMgr->GetGearSpec(bot), uint32(lines.size()), usable, upgrades);

        handler->PSendSysMessage("hands: dual wield %s (advisor %s), titan grip %s",
            bot->CanDualWield() ? "yes" : "no",
            sBotGearMgr->CanDualWield(bot, sBotGearMgr->GetGearSpec(bot)) ? "yes" : "no",
            bot->CanTitanGrip() ? "yes" : "no");

        handler->PSendSysMessage("attack: item level %.1f, melee AP %.0f, ranged AP %.0f; main hand %.0f-%.0f %ums (sheet %.0f-%.0f), off hand %.0f-%.0f %ums (sheet %.0f-%.0f), ranged %.0f-%.0f %ums (sheet %.0f-%.0f)",
            bot->GetAverageItemLevel(), bot->GetTotalAttackPowerValue(BASE_ATTACK), bot->GetTotalAttackPowerValue(RANGED_ATTACK),
            bot->GetWeaponDamageRange(BASE_ATTACK, MINDAMAGE), bot->GetWeaponDamageRange(BASE_ATTACK, MAXDAMAGE), bot->GetBaseAttackTime(BASE_ATTACK),
            float(bot->m_unitData->MinDamage), float(bot->m_unitData->MaxDamage),
            bot->GetWeaponDamageRange(OFF_ATTACK, MINDAMAGE), bot->GetWeaponDamageRange(OFF_ATTACK, MAXDAMAGE), bot->GetBaseAttackTime(OFF_ATTACK),
            float(bot->m_unitData->MinOffHandDamage), float(bot->m_unitData->MaxOffHandDamage),
            bot->GetWeaponDamageRange(RANGED_ATTACK, MINDAMAGE), bot->GetWeaponDamageRange(RANGED_ATTACK, MAXDAMAGE), bot->GetBaseAttackTime(RANGED_ATTACK),
            float(bot->m_unitData->MinRangedDamage), float(bot->m_unitData->MaxRangedDamage));

        if (Unit* victim = bot->GetVictim())
            handler->PSendSysMessage("attack target: %s (entry %u, level %u, armor %u): a physical hit keeps %.1f%% after armor",
                victim->GetName().c_str(), victim->GetEntry(), uint32(victim->GetLevel()), victim->GetArmor(),
                Unit::CalcArmorReducedDamage(bot, victim, 100000, nullptr, BASE_ATTACK) / 1000.0f);

        std::string const handsPlan = sBotGearMgr->DescribeHands(bot);
        if (!handsPlan.empty())
            handler->SendSysMessage(handsPlan);

        GearIlvl const g = SummarizeEquipped(bot);
        handler->PSendSysMessage("equipped: %u slot(s), avg ilvl %.1f, lowest %s %u (%s), bot level %u",
            g.Slots, g.Avg, g.LowestSlot, g.LowestIlvl, g.LowestItem.c_str(), uint32(bot->GetLevel()));

        for (std::string const& line : lines)
            handler->SendSysMessage(line);

        return true;
    }

    /// `.bots rest <botname> [seconds=30]` - staged-acceptance helper: open a rest window on an
    /// online bot (health line = its current health) and hold it for the given seconds, standing still, so the
    /// rotation's `resting` rules run; combat or death drops it and it closes through the normal `rest ended:` line.
    bool HandleBotsRestCommand(ChatHandler* handler, std::string_view botName, Optional<uint32> seconds)
    {
        std::string normalized(botName);
        if (!normalizePlayerName(normalized))
        {
            handler->SendSysMessage("Usage: .bots rest <botname> [seconds]");
            handler->SetSentErrorMessage(true);
            return false;
        }
        CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(normalized);
        WorldSession* session = entry ? sBotMgr->GetBotSession(entry->Guid) : nullptr;
        Player* bot = session ? session->GetPlayer() : nullptr;
        if (!bot)
        {
            handler->PSendSysMessage("Bot '%s' is not online.", normalized.c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        uint32 const wanted = std::clamp<uint32>(seconds.value_or(30), 1, 600);
        if (bot->IsInCombat() || !bot->IsAlive())
        {
            handler->PSendSysMessage("Bot '%s' is %s; no rest.", normalized.c_str(), bot->IsAlive() ? "in combat" : "dead");
            handler->SetSentErrorMessage(true);
            return false;
        }
        std::string refused;
        if (!sBotQuestMgr->ForceRest(bot, wanted, &refused))
        {
            // A spot where the core deals environmental damage, with no safe point in reach.
            if (!refused.empty())
                handler->PSendSysMessage("Bot '%s' refused the rest: %s, no safe point in reach.", normalized.c_str(), refused.c_str());
            else
                handler->PSendSysMessage("Bot '%s' has no quest state; no rest.", normalized.c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        handler->PSendSysMessage("Bot '%s' rests for %u s.", normalized.c_str(), wanted);
        return true;
    }

    /// `.bots give <botname> <itemId> [count] [context] [bonusLists] [equipSlot]` - staged-acceptance helper: hand an
    /// online bot an item through the normal bag path (Player::StoreNewItem), the way a GM `.additem` does. A context
    /// creates the item with that ItemContext and the bonus lists the item's bonus trees give for it; `bonusLists`
    /// (';'-separated ids, `-` for none) adds explicit ones, as `.additem` takes them. `equipSlot` (an
    /// EQUIPMENT_SLOT_* value) swaps the item into that slot the way the client's item swap does and destroys the
    /// piece it replaces.
    bool HandleBotsGiveCommand(ChatHandler* handler, std::string_view botName, uint32 itemId, Optional<uint32> count, Optional<uint8> context,
        Optional<std::string_view> bonusLists, Optional<uint8> equipSlot)
    {
        std::string normalized(botName);
        if (!normalizePlayerName(normalized))
        {
            handler->SendSysMessage("Usage: .bots give <botname> <itemId> [count] [context] [bonusLists] [equipSlot]");
            handler->SetSentErrorMessage(true);
            return false;
        }
        CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(normalized);
        WorldSession* session = entry ? sBotMgr->GetBotSession(entry->Guid) : nullptr;
        Player* bot = session ? session->GetPlayer() : nullptr;
        if (!bot)
        {
            handler->PSendSysMessage("Bot '%s' is not online.", normalized.c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        if (!sObjectMgr->GetItemTemplate(itemId))
        {
            handler->PSendSysMessage("Item %u does not exist.", itemId);
            handler->SetSentErrorMessage(true);
            return false;
        }
        ItemContext itemContext = ItemContext::NONE;
        std::vector<int32> bonusListIDs;
        if (context)
        {
            itemContext = ItemContext(*context);
            if (itemContext >= ItemContext::Max)
            {
                handler->PSendSysMessage("Context %u is out of range (max %u).", uint32(*context), uint32(ItemContext::Max) - 1);
                handler->SetSentErrorMessage(true);
                return false;
            }
            bonusListIDs = ItemBonusMgr::GetBonusListsForItem(itemId, itemContext);
        }
        if (bonusLists && *bonusLists != "-")
            for (std::string_view token : Trinity::Tokenize(*bonusLists, ';', false))
                if (Optional<int32> bonusListId = Trinity::StringTo<int32>(token); bonusListId && *bonusListId)
                    bonusListIDs.push_back(*bonusListId);
        std::ranges::sort(bonusListIDs);
        bonusListIDs.erase(std::unique(bonusListIDs.begin(), bonusListIDs.end()), bonusListIDs.end());
        if (equipSlot && *equipSlot >= EQUIPMENT_SLOT_END)
        {
            handler->PSendSysMessage("Equip slot %u is out of range (max %u).", uint32(*equipSlot), uint32(EQUIPMENT_SLOT_END) - 1);
            handler->SetSentErrorMessage(true);
            return false;
        }
        uint32 const wanted = std::max<uint32>(count.value_or(1), 1);
        auto destroyWorn = [bot](uint8 slot)
        {
            if (bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                bot->DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
        };

        // With an equip slot, a copy of the item already in the bags (an earlier give whose equip was refused) is
        // equipped instead of a new one.
        Item* item = equipSlot ? bot->GetItemByEntry(itemId, ItemSearchLocation::Inventory) : nullptr;
        if (item)
            handler->PSendSysMessage("Bot '%s' carries item %u (item level %u) in its bags already.", normalized.c_str(), itemId, item->GetItemLevel(bot));
        else
        {
            ItemPosCountVec dest;
            uint32 noSpace = 0;
            InventoryResult const result = bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, wanted, &noSpace);
            if (result != EQUIP_ERR_OK)
                noSpace = wanted;
            uint32 const stored = wanted - noSpace;
            if (stored == 0 || dest.empty())
            {
                if (!equipSlot)
                {
                    handler->PSendSysMessage("Bot '%s' has no room for item %u.", normalized.c_str(), itemId);
                    handler->SetSentErrorMessage(true);
                    return false;
                }

                // Full bags: the worn piece goes and the new one is created straight into the slot.
                destroyWorn(*equipSlot);
                uint16 equipDest = 0;
                if (InventoryResult const canEquip = bot->CanEquipNewItem(*equipSlot, equipDest, itemId, false); canEquip != EQUIP_ERR_OK)
                {
                    handler->PSendSysMessage("Bot '%s' has no room for item %u and cannot equip it in slot %u: inventory result %u.",
                        normalized.c_str(), itemId, uint32(*equipSlot), uint32(canEquip));
                    handler->SetSentErrorMessage(true);
                    return false;
                }
                item = bot->EquipNewItem(equipDest, itemId, itemContext, true);
                if (!item)
                {
                    handler->SendSysMessage("EquipNewItem failed.");
                    handler->SetSentErrorMessage(true);
                    return false;
                }
                if (!bonusListIDs.empty())
                {
                    bot->_ApplyItemMods(item, *equipSlot, false);
                    item->SetBonuses(bonusListIDs);
                    bot->_ApplyItemMods(item, *equipSlot, true);
                }
                BotEvent("Items", "gear", "equipped").Bot(bot).By("gm").UInt("item", itemId).UInt("slot", *equipSlot)
                    .UInt("ilvl", item->GetItemLevel(bot)).Str("via", "equip_new").Emit();
                handler->PSendSysMessage("Equipped item %u (item level %u) in slot %u of '%s'.", itemId, item->GetItemLevel(bot),
                    uint32(*equipSlot), normalized.c_str());
                return true;
            }
            item = bot->StoreNewItem(dest, itemId, true, {}, GuidSet(), itemContext, bonusListIDs.empty() ? nullptr : &bonusListIDs);
            if (!item)
            {
                handler->SendSysMessage("StoreNewItem failed.");
                handler->SetSentErrorMessage(true);
                return false;
            }
            bot->SendNewItem(item, stored, true, false);
            BotEvent("Items", "bags", "given").Bot(bot).By("gm").UInt("item", itemId).UInt("n", stored).Emit();
            handler->PSendSysMessage("Gave %u x item %u (item level %u) to '%s'.", stored, itemId, item->GetItemLevel(bot), normalized.c_str());
        }
        if (!equipSlot)
            return true;

        uint16 equipDest = 0;
        InventoryResult canEquip = bot->CanEquipItem(*equipSlot, equipDest, item, true);
        // A unique-equipped ring or trinket worn in the paired slot (the same item) gives way to the staged pair.
        if (canEquip == EQUIP_ERR_ITEM_UNIQUE_EQUIPPABLE && *equipSlot >= EQUIPMENT_SLOT_FINGER1 && *equipSlot <= EQUIPMENT_SLOT_TRINKET2)
        {
            destroyWorn(uint8(*equipSlot ^ 1));
            canEquip = bot->CanEquipItem(*equipSlot, equipDest, item, true);
        }
        if (canEquip != EQUIP_ERR_OK)
        {
            handler->PSendSysMessage("Bot '%s' cannot equip item %u in slot %u: inventory result %u.", normalized.c_str(), itemId,
                uint32(*equipSlot), uint32(canEquip));
            handler->SetSentErrorMessage(true);
            return false;
        }

        uint16 const equipPos = uint16((INVENTORY_SLOT_BAG_0 << 8) | *equipSlot);
        Item* const before = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, *equipSlot);
        ObjectGuid const oldGuid = before ? before->GetGUID() : ObjectGuid::Empty;
        bot->SwapItem(item->GetPos(), equipPos);
        Item* const worn = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, *equipSlot);
        if (!worn || worn->GetGUID() != item->GetGUID())
        {
            handler->PSendSysMessage("Bot '%s' could not equip item %u in slot %u (it stays in the bags).", normalized.c_str(), itemId, uint32(*equipSlot));
            handler->SetSentErrorMessage(true);
            return false;
        }
        if (!oldGuid.IsEmpty())
            if (Item* const old = bot->GetItemByGuid(oldGuid))
                bot->DestroyItem(old->GetBagSlot(), old->GetSlot(), true);
        BotEvent("Items", "gear", "equipped").Bot(bot).By("gm").UInt("item", itemId).UInt("slot", *equipSlot)
            .UInt("ilvl", item->GetItemLevel(bot)).Emit();
        handler->PSendSysMessage("Equipped item %u in slot %u of '%s'.", itemId, uint32(*equipSlot), normalized.c_str());
        return true;
    }


    /// `.bots scaling <viewerBot> <otherBot> <creature entry>` - the per-viewer scaling of *one*
    /// spawn, for the two named bots (ideally of different levels and/or different Timewalking
    /// campaigns). The creature is the nearest spawn of that entry to the first bot. The diagnostic: the spawn level, the band and the level each viewer is given, the numbers
    /// the core derives from it for that viewer, and the update block each viewer's client gets.
    bool HandleBotsScalingCommand(ChatHandler* handler, std::string_view viewerName, std::string_view otherName, uint32 entry)
    {
        Player* viewer = ObjectAccessor::FindConnectedPlayerByName(std::string(viewerName));
        if (!viewer)
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(viewerName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }

        Player* other = ObjectAccessor::FindConnectedPlayerByName(std::string(otherName));
        if (!other)
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(otherName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }

        Creature* creature = viewer->FindNearestCreatureWithOptions(100.0f, { .CreatureId = entry });
        if (!creature)
        {
            handler->PSendSysMessage("No creature %u within 100 yd of '%s'.", entry, viewer->GetName().c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (other->GetMap() != creature->GetMap())
        {
            handler->PSendSysMessage("Bot '%s' is on map %u, the creature on map %u: both viewers must be able to see the same spawn.",
                other->GetName().c_str(), other->GetMapId(), creature->GetMapId());
            handler->SetSentErrorMessage(true);
            return false;
        }

        handler->PSendSysMessage("Creature '%s' (entry %u, guid %s): spawn level %u, content tuning %d of the spawn, and per viewer:",
            creature->GetName().c_str(), creature->GetEntry(), creature->GetGUID().ToString().c_str(),
            uint32(creature->GetLevel()), creature->GetContentTuning());

        PrintViewerScalingContext(handler, viewer, creature);
        DumpViewerScalingBlock(handler, viewer, creature);
        PrintViewerScalingContext(handler, other, creature);
        DumpViewerScalingBlock(handler, other, creature);

        return true;
    }

    /// `.bots lootscale <viewerBot> <otherBot> <itemId> [context]` - the item-side mirror of `.bots scaling`. One block per named receiver for one item id: the
    /// scaling tuning the *receiver* resolves the item to, the level a drop of it locks to for them
    /// (what `Player::StoreNewItem` writes into `ITEM_MODIFIER_TIMEWALKER_LEVEL`) and the item level
    /// the core reports for them afterwards. Two receivers of different levels in a Timewalking
    /// campaign must print two different item levels, and two of the same level the same one; the
    /// `context` defaults to NONE, which is what `Loot::FillLoot` is called with for loot that
    /// carries no dungeon context.
    bool HandleBotsLootScaleCommand(ChatHandler* handler, std::string_view viewerName, std::string_view otherName, uint32 itemId, Optional<uint8> contextArg)
    {
        if (!sObjectMgr->GetItemTemplate(itemId))
        {
            handler->PSendSysMessage("There is no item %u in this world DB's item store.", itemId);
            handler->SetSentErrorMessage(true);
            return false;
        }

        ItemContext context = ItemContext::NONE;
        if (contextArg)
            context = ItemContext(*contextArg);

        handler->PSendSysMessage("Item %u, bonus lists of context %u, per receiver:", itemId, uint32(context));

        PrintLootScaleContext(handler, ObjectAccessor::FindConnectedPlayerByName(std::string(viewerName)), itemId, context);
        PrintLootScaleContext(handler, ObjectAccessor::FindConnectedPlayerByName(std::string(otherName)), itemId, context);

        return true;
    }

    /// `.bots save [<botname>]` - flush the character row now. The row is written
    /// on a ~90 s periodic save, on logout and on `.saveall`, so a DB read taken
    /// right after a live action can be stale; this makes the read trustworthy
    /// without logging the bot out.
    bool HandleBotsSaveCommand(ChatHandler* handler, Optional<std::string_view> botName)
    {
        std::string error;
        uint32 const saved = sBotMgr->SaveBots(botName ? std::string(*botName) : std::string(), error);
        if (!error.empty())
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        handler->PSendSysMessage("%u bot character row(s) saved; a DB read now shows the live state.", saved);
        return true;
    }

    /// `.bots mode <name> [auto|staged]`: the pool mode of a roster bot. A staged bot
    /// is outside `Bot.AutoLogin.Max`, never swept, and logged in only while its row is enabled.
    /// The replies are parsed by startcheck: `Bot '<name>' mode: staged.` / `mode: auto.`
    bool HandleBotsModeCommand(ChatHandler* handler, std::string_view target, Optional<std::string_view> mode)
    {
        std::string name(target);
        ObjectGuid guid;
        if (normalizePlayerName(name))
            guid = sCharacterCache->GetCharacterGuidByName(name);
        if (guid.IsEmpty() || !sBotPoolMgr->IsInRoster(guid))
        {
            handler->PSendSysMessage("No roster bot named '%s'.", std::string(target).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (mode)
        {
            if (*mode != "auto" && *mode != "staged")
            {
                handler->PSendSysMessage("Mode must be 'auto' or 'staged'.");
                handler->SetSentErrorMessage(true);
                return false;
            }
            sBotPoolMgr->SetBotStaged(guid, *mode == "staged");
            BotEvent("Pool", "roster", "mode").Guid(guid).By("gm").Str("mode", *mode).Emit();
        }

        handler->PSendSysMessage("Bot '%s' mode: %s.", name.c_str(), sBotPoolMgr->IsBotStaged(guid) ? "staged" : "auto");
        return true;
    }

    bool HandleBotsSelfCommand(ChatHandler* handler, std::string_view mode, Optional<std::string> name)
    {
        bool const on = mode == "on";
        if (!on && mode != "off")
        {
            handler->SendSysMessage("Usage: .bots self on|off [name]");
            handler->SetSentErrorMessage(true);
            return false;
        }

        Player* player = nullptr;
        if (name)
        {
            std::string normalized = *name;
            if (normalizePlayerName(normalized))
                player = ObjectAccessor::FindConnectedPlayerByName(normalized);
        }
        else if (handler->GetSession())
            player = handler->GetSession()->GetPlayer();
        if (!player)
        {
            handler->SendSysMessage("No online player to act on (the console names one: .bots self on|off <name>).");
            handler->SetSentErrorMessage(true);
            return false;
        }

        std::string error;
        bool const ok = on ? sBotMgr->EnableSelfBot(player, error) : sBotMgr->DisableSelfBot(player, "gm", error);
        if (!ok)
        {
            handler->PSendSysMessage("%s", error.c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        handler->PSendSysMessage(on ? "Self-bot on: the bot AI drives '%s'." : "Self-bot off: '%s' is the client's again.",
            player->GetName().c_str());
        return true;
    }

    bool HandleBotsResumeCommand(ChatHandler* handler, std::string_view target)
    {
        if (target == "all")
        {
            uint32 const count = sBotQuestMgr->ResumeAllStopped(nullptr, "gm_resume");
            handler->PSendSysMessage("%u stopped bot(s) resumed.", count);
            return true;
        }

        std::string name(target);
        if (!normalizePlayerName(name))
        {
            handler->PSendSysMessage("No character named '%s'.", std::string(target).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        ObjectGuid const guid = sCharacterCache->GetCharacterGuidByName(name);
        if (guid.IsEmpty())
        {
            handler->PSendSysMessage("No character named '%s'.", name.c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        if (!sBotQuestMgr->ResumeStopped(guid, "gm_resume"))
        {
            handler->PSendSysMessage("Bot '%s' is not stopped.", name.c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        handler->PSendSysMessage("Bot '%s' resumed: its stop is cleared and it retries the same step.", name.c_str());
        return true;
    }
}
