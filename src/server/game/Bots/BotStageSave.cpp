// `.bots stage save`: a character's state written as a stage file, the reverse of staging. An online character is
// read from memory on the world thread; an offline one from its saved rows, after every character database write
// queued before the save has finished, with the same output.

#include "BotStageMgr.h"
#include "Bag.h"
#include "BotGuideMgr.h"
#include "BotPoolMgr.h"
#include "BotQuestMgr.h"
#include "BotTalentMgr.h"
#include "CharacterCache.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "GameTime.h"
#include "Group.h"
#include "Item.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QueryCallback.h"
#include "QuestDef.h"
#include "RealmList.h"
#include "ReputationMgr.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringConvert.h"
#include "StringFormat.h"
#include "Timer.h"
#include "Util.h"
#include "World.h"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <ctime>
#include <tuple>
#include <unistd.h>

namespace
{
    /// How long a save waits for the character database's queued writes before it gives up.
    constexpr uint32 SAVE_DRAIN_TIMEOUT_MS = 30000;
    /// SkillLine categories a `skill` line carries: secondary skills and professions.
    constexpr int8 SKILL_CATEGORY_SECONDARY = 9;
    constexpr int8 SKILL_CATEGORY_PROFESSION = 11;

    struct SavedItem
    {
        uint8 Bag = 0;          // `bags`: 0 the backpack, 1-4 the bags, 5 the reagent bag; `gear`: unused
        uint8 Slot = 0;         // `gear`: the equipment slot; `bags`: the slot in the bag
        bool Container = false;
        uint32 ItemId = 0;
        uint32 Count = 1;
        std::vector<int32> Bonus;
        uint32 Enchant = 0;
        std::vector<uint32> Gems;
        std::vector<uint32> CraftedStats;
        uint32 CraftingQuality = 0;
        uint32 Context = 0;
    };

    struct SavedQuest
    {
        uint32 Quest = 0;
        bool InLog = false;             // in the quest log (an objectives row alone is not)
        bool Complete = false;
        std::map<int32, int32> Data;    // StorageIndex -> count
    };

    struct SavedCharacter
    {
        std::string Name;               // the character's own name
        std::string OutName;            // the name the file gives it
        ObjectGuid Guid;
        uint32 Account = 0;
        bool IsBot = false;
        bool Online = false;
        bool Read = false;              // its state is complete
        uint8 Race = 0, Gender = 0, Class = 0;
        uint32 Level = 0;
        uint32 Spec = 0;
        std::vector<BotTalentMgr::PaidRank> Talents;
        std::vector<SavedItem> Gear;
        std::vector<SavedItem> Bags;
        uint64 Money = 0;
        uint32 Map = 0;
        float X = 0.0f, Y = 0.0f, Z = 0.0f, O = 0.0f;
        std::set<uint32> Rewarded;
        std::map<uint32, SavedQuest> Held;
        std::string RouteKey;
        uint32 RouteStep = 0;
        bool HasRoute = false;
        Optional<BotGoal> Goal;
        uint32 Chromie = 0;
        std::map<uint32, int64> Reputations;
        std::map<uint32, int64> Currencies;
        std::map<uint32, std::pair<uint32, uint32>> Skills;
        std::set<uint32> Spells;
        // Header facts.
        std::string StopReason, StopKey;
        uint32 StopStep = 0;
        bool Stopped = false;
        uint64 GroupId = 0;
        bool GroupRaid = false;
        uint64 GroupLeader = 0;
    };

    std::string Key(std::string_view text)
    {
        std::string out;
        for (char c : text)
            if (c != ' ' && c != '-' && c != '_' && c != '\'')
                out += c;
        return out;
    }

    char const* EquipSlotName(uint8 slot)
    {
        static char const* const NAMES[] = { "head", "neck", "shoulder", "shirt", "chest", "waist", "legs", "feet", "wrist", "hands",
            "finger1", "finger2", "trinket1", "trinket2", "back", "main_hand", "off_hand", "ranged", "tabard" };
        return slot < std::size(NAMES) ? NAMES[slot] : nullptr;
    }

    std::string Join(std::vector<uint32> const& values, char sep)
    {
        std::string out;
        for (uint32 v : values)
            out += (out.empty() ? "" : std::string(1, sep)) + std::to_string(v);
        return out;
    }

    std::string JoinBonus(std::vector<int32> bonus)
    {
        std::ranges::sort(bonus);
        bonus.erase(std::unique(bonus.begin(), bonus.end()), bonus.end());
        std::string out;
        for (int32 v : bonus)
            if (v > 0)
                out += (out.empty() ? "" : "/") + std::to_string(v);
        return out;
    }

    /// A slot or bag line's fields after `id=`.
    std::string ItemFields(SavedItem const& item, bool gear)
    {
        std::string out = Trinity::StringFormat(",id={}", item.ItemId);
        if (!gear && item.Count > 1)
            out += Trinity::StringFormat(",count={}", item.Count);
        if (std::string const bonus = JoinBonus(item.Bonus); !bonus.empty())
            out += ",bonus_id=" + bonus;
        if (item.Enchant)
            out += Trinity::StringFormat(",enchant_id={}", item.Enchant);
        if (!item.Gems.empty())
            out += ",gem_id=" + Join(item.Gems, '/');
        if (gear)
        {
            if (!item.CraftedStats.empty())
                out += ",crafted_stats=" + Join(item.CraftedStats, '/');
            if (item.CraftingQuality)
                out += Trinity::StringFormat(",crafting_quality={}", item.CraftingQuality);
            if (item.Context)
                out += Trinity::StringFormat(",context={}", item.Context);
        }
        return out;
    }

    /// Whether a learned spell comes back on its own when the saved character is staged: a skill line's automatic
    /// spell (its race, class, armor, weapon and the recipes a skill rank teaches), a specialization spell or one it
    /// teaches, a talent's spell, or a spell of the race and class's creation. The rest (trainer, recipe, riding and
    /// quest-reward spells) is written to the `spells` line.
    bool IsRegranted(uint32 spellId, uint8 race, uint8 cls)
    {
        static std::set<uint32> talentSpells;
        static std::map<uint8, std::set<uint32>> specSpells;
        if (talentSpells.empty())
            for (TraitDefinitionEntry const* def : sTraitDefinitionStore)
                for (int32 id : { def->SpellID, def->OverridesSpellID, def->VisibleSpellID })
                    if (id > 0)
                        talentSpells.insert(uint32(id));
        if (talentSpells.contains(spellId))
            return true;

        auto [specItr, added] = specSpells.try_emplace(cls);
        if (added)
            for (ChrSpecializationEntry const* spec : sChrSpecializationStore)
                if (spec->ClassID == cls)
                    if (std::vector<SpecializationSpellsEntry const*> const* spells = sDB2Manager.GetSpecializationSpells(spec->ID))
                        for (SpecializationSpellsEntry const* entry : *spells)
                        {
                            specItr->second.insert(entry->SpellID);
                            if (SpellInfo const* info = sSpellMgr->GetSpellInfo(entry->SpellID, DIFFICULTY_NONE))
                                for (SpellEffectInfo const& eff : info->GetEffects())
                                    if (eff.IsEffect(SPELL_EFFECT_LEARN_SPELL) && eff.TriggerSpell)
                                        specItr->second.insert(eff.TriggerSpell);
                        }
        if (specItr->second.contains(spellId))
            return true;

        auto [first, last] = sSpellMgr->GetSkillLineAbilityMapBounds(spellId);
        for (auto itr = first; itr != last; ++itr)
        {
            SkillLineAbilityAcquireMethod const method = itr->second->GetAcquireMethod();
            if (method == SkillLineAbilityAcquireMethod::AutomaticSkillRank || method == SkillLineAbilityAcquireMethod::AutomaticCharLevel
                || method == SkillLineAbilityAcquireMethod::LearnedOrAutomaticCharLevel)
                return true;
        }

        if (PlayerInfo const* info = sObjectMgr->GetPlayerInfo(race, cls))
        {
            if (std::ranges::find(info->customSpells, spellId) != info->customSpells.end())
                return true;
            for (PlayerCreateInfoSpells const& cast : info->castSpells)
                if (std::ranges::find(cast, spellId) != cast.end())
                    return true;
        }
        return false;
    }

    bool IsSavedSkill(uint32 skill)
    {
        SkillLineEntry const* line = sSkillLineStore.LookupEntry(skill);
        return line && (line->CategoryID == SKILL_CATEGORY_SECONDARY || line->CategoryID == SKILL_CATEGORY_PROFESSION);
    }

    void ReadItem(Item const* item, SavedItem& out, bool gear)
    {
        out.ItemId = item->GetEntry();
        out.Count = item->GetCount();
        out.Bonus = item->GetBonusListIDs();
        out.Enchant = item->GetEnchantmentId(PERM_ENCHANTMENT_SLOT);
        for (uint16 i = 0; i < MAX_GEM_SOCKETS; ++i)
            if (UF::SocketedGem const* gem = item->GetGem(i); gem && gem->ItemID)
                out.Gems.push_back(gem->ItemID);
        if (gear)
        {
            for (uint32 i = 0; i < 2; ++i)
                if (uint32 const stat = item->GetModifier(ItemModifier(ITEM_MODIFIER_CHANGE_MODIFIED_CRAFTING_STAT_1 + i)))
                    out.CraftedStats.push_back(stat);
            out.CraftingQuality = item->GetModifier(ITEM_MODIFIER_CRAFTING_QUALITY_ID);
            out.Context = uint32(item->GetContext());
        }
    }

    /// An online character, from memory (world thread, the maps idle).
    void ReadOnline(Player* player, SavedCharacter& c)
    {
        c.Online = true;
        c.Race = player->GetRace();
        c.Gender = uint8(player->GetNativeGender());
        c.Class = player->GetClass();
        c.Level = player->GetLevel();
        c.Spec = uint32(player->GetPrimarySpecialization());
        c.Money = player->GetMoney();
        c.Map = player->GetMapId();
        c.X = player->GetPositionX();
        c.Y = player->GetPositionY();
        c.Z = player->GetPositionZ();
        c.O = player->GetOrientation();
        c.Chromie = uint32(int32(player->m_activePlayerData->UiChromieTimeExpansionID));

        if (UF::TraitConfig const* config = player->GetTraitConfig(player->m_activePlayerData->ActiveCombatTraitConfigID))
            if (config->ChrSpecializationID == int32(c.Spec))
                for (UF::TraitEntry const& entry : config->Entries)
                    if (entry.Rank > 0)
                        c.Talents.push_back({ entry.TraitNodeID, entry.TraitNodeEntryID, entry.Rank });

        for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
            if (Item const* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot); item && EquipSlotName(slot))
            {
                SavedItem& out = c.Gear.emplace_back();
                out.Slot = slot;
                ReadItem(item, out, true);
            }
        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
            if (Item const* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            {
                SavedItem& out = c.Bags.emplace_back();
                out.Bag = 0;
                out.Slot = uint8(slot - INVENTORY_SLOT_ITEM_START);
                ReadItem(item, out, false);
            }
        for (uint8 bag = 1; bag <= 5; ++bag)
        {
            uint8 const bagSlot = bag == 5 ? uint8(REAGENT_BAG_SLOT_START) : uint8(INVENTORY_SLOT_BAG_START + bag - 1);
            Bag const* container = player->GetBagByPos(bagSlot);
            if (!container)
                continue;
            SavedItem& out = c.Bags.emplace_back();
            out.Bag = bag;
            out.Container = true;
            ReadItem(container, out, false);
            for (uint32 slot = 0; slot < container->GetBagSize(); ++slot)
                if (Item const* item = container->GetItemByPos(uint8(slot)))
                {
                    SavedItem& in = c.Bags.emplace_back();
                    in.Bag = bag;
                    in.Slot = uint8(slot);
                    ReadItem(item, in, false);
                }
        }

        c.Rewarded = player->getRewardedQuests();
        for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
        {
            uint32 const questId = player->GetQuestSlotQuestId(slot);
            Quest const* quest = questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
            if (!quest)
                continue;
            SavedQuest& held = c.Held[questId];
            held.Quest = questId;
            held.InLog = true;
            held.Complete = player->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE;
            for (QuestObjective const& obj : quest->Objectives)
                if (obj.StorageIndex >= 0)
                    held.Data[obj.StorageIndex] = player->GetQuestSlotObjectiveData(slot, obj);
        }

        for (auto const& [listId, state] : player->GetReputationMgr().GetStateList())
            if (state.Standing != 0)
                c.Reputations[state.ID] = state.Standing;
        for (CurrencyTypesEntry const* currency : sCurrencyTypesStore)
            if (uint32 const quantity = player->GetCurrencyQuantity(currency->ID))
                c.Currencies[currency->ID] = quantity;
        for (SkillLineEntry const* line : sSkillLineStore)
            if (IsSavedSkill(line->ID) && player->HasSkill(line->ID) && player->GetPureSkillValue(line->ID) > 0)
                c.Skills[line->ID] = { player->GetPureSkillValue(line->ID), player->GetPureMaxSkillValue(line->ID) };
        for (auto const& [spellId, spell] : player->GetSpellMap())
            if (spell.state != PLAYERSPELL_REMOVED && spell.state != PLAYERSPELL_TEMPORARY && spell.active && !spell.dependent && !spell.disabled)
                c.Spells.insert(spellId);

        if (c.IsBot)
        {
            c.HasRoute = sBotQuestMgr->GetRouteStep(c.Guid, c.RouteKey, c.RouteStep);
            c.Goal = sBotMgr->GetBotGoal(player);
        }
        if (Group const* group = player->GetGroup())
        {
            c.GroupId = group->GetGUID().GetCounter();
            c.GroupRaid = group->isRaidGroup();
            c.GroupLeader = group->GetLeaderGUID().GetCounter();
        }
    }
}

struct BotStageMgr::SaveJob
{
    std::string File;
    std::vector<SavedCharacter> Chars;
    uint32 StartMs = 0;
    bool Drained = false;           // the character database's queued writes have finished
    bool Queried = false;           // the offline reads are queued
    uint32 Pending = 0;             // offline reads not answered yet
    QueryCallbackProcessor Queries;
    std::string Error;
};

BotStageMgr::BotStageMgr() = default;
BotStageMgr::~BotStageMgr() = default;

bool BotStageMgr::StartSave(std::string const& args, std::string& error, std::string& started)
{
    // save <file> <char>[,<char>...] [as <Name>[,<Name>...]]
    std::vector<std::string> words;
    {
        std::string word;
        for (char c : args)
        {
            if (std::isspace(static_cast<unsigned char>(c)))
            {
                if (!word.empty())
                    words.push_back(std::move(word));
                word.clear();
            }
            else
                word += c;
        }
        if (!word.empty())
            words.push_back(std::move(word));
    }
    auto list = [](std::vector<std::string> const& parts)
    {
        std::vector<std::string> names;
        std::string all;
        for (std::string const& p : parts)
            all += p;
        std::string name;
        for (char c : all + ",")
        {
            if (c == ',')
            {
                if (!name.empty())
                    names.push_back(name);
                name.clear();
            }
            else
                name += c;
        }
        return names;
    };
    auto asItr = std::ranges::find_if(words, [](std::string const& w) { return StringEqualI(w, "as"); });
    if (words.size() < 2 || asItr == words.begin() + 1 || (asItr != words.end() && asItr + 1 == words.end()))
    {
        error = "Usage: .bots stage save <file> <char>[,<char>...] [as <Name>[,<Name>...]]";
        return false;
    }
    std::string file = words[0];
    if (file.find('/') != std::string::npos || file.find('\\') != std::string::npos || file.find("..") != std::string::npos)
    {
        error = Trinity::StringFormat("Stage save '{}' refused: a bare file name (no '/', '\\' or '..').", file);
        return false;
    }
    if (file.find('.') == std::string::npos)
        file += ".stage";
    std::vector<std::string> names = list({ words.begin() + 1, asItr });
    std::vector<std::string> asNames = asItr == words.end() ? std::vector<std::string>() : list({ asItr + 1, words.end() });
    if (!asNames.empty() && asNames.size() != names.size())
    {
        error = Trinity::StringFormat("Stage save '{}' refused: {} characters and {} names after 'as'.", file, names.size(), asNames.size());
        return false;
    }
    for (std::unique_ptr<SaveJob> const& job : _saves)
        if (job->File == file)
        {
            error = Trinity::StringFormat("Stage save '{}' refused: a save of that file is running.", file);
            return false;
        }

    std::unique_ptr<SaveJob> job = std::make_unique<SaveJob>();
    job->File = file;
    job->StartMs = getMSTime();
    std::set<std::string> outNames;
    for (size_t i = 0; i < names.size(); ++i)
    {
        std::string name = names[i];
        CharacterCacheEntry const* entry = normalizePlayerName(name) ? sCharacterCache->GetCharacterCacheByName(name) : nullptr;
        if (!entry)
        {
            error = Trinity::StringFormat("Stage save '{}' refused: no character '{}'.", file, names[i]);
            return false;
        }
        SavedCharacter& c = job->Chars.emplace_back();
        c.Name = entry->Name;
        c.Guid = entry->Guid;
        c.Account = entry->AccountId;
        c.IsBot = sBotPoolMgr->IsInRoster(entry->Guid);
        c.OutName = c.Name;
        if (!asNames.empty())
        {
            std::string out = asNames[i];
            if (!normalizePlayerName(out) || ObjectMgr::CheckPlayerName(out, sWorld->GetDefaultDbcLocale(), true) != CHAR_NAME_SUCCESS)
            {
                error = Trinity::StringFormat("Stage save '{}' refused: '{}' is not a valid character name.", file, asNames[i]);
                return false;
            }
            if (!c.IsBot && out == c.Name)
            {
                error = Trinity::StringFormat("Stage save '{}' refused: '{}' is a player character; 'as' names a new bot, never its own name.", file, c.Name);
                return false;
            }
            if (CharacterCacheEntry const* other = sCharacterCache->GetCharacterCacheByName(out); other && other->Guid != c.Guid && !sBotPoolMgr->IsInRoster(other->Guid))
            {
                error = Trinity::StringFormat("Stage save '{}' refused: '{}' is an existing player character (guid {}).", file, out, other->Guid.ToString());
                return false;
            }
            c.OutName = out;
        }
        else if (!c.IsBot)
        {
            error = Trinity::StringFormat("Stage save '{}' refused: '{}' is a player character, not a bot; it is saved only as a new bot (`as <Name>`).",
                file, c.Name);
            return false;
        }
        if (!outNames.insert(c.OutName).second)
        {
            error = Trinity::StringFormat("Stage save '{}' refused: the file would name two bots '{}'.", file, c.OutName);
            return false;
        }
    }

    started = Trinity::StringFormat("Stage save '{}' started: {} characters", file, job->Chars.size());
    TC_LOG_INFO("bots", "{}", started);
    _saves.push_back(std::move(job));
    return true;
}

void BotStageMgr::UpdateSaves()
{
    for (auto itr = _saves.begin(); itr != _saves.end();)
    {
        SaveJob& job = **itr;
        if (!job.Queried)
        {
            // The online characters now, from memory; the offline ones once every character database write queued
            // before now (a logout's save transaction among them) has finished: the asynchronous workers start tasks in
            // queue order but run four at once, so a read queued after a commit can overtake it. An empty queue is the
            // point where nothing earlier is still running.
            // A character between maps (a far teleport) is read once it is in the world again.
            bool between = false;
            for (SavedCharacter& c : job.Chars)
                if (!c.Read)
                    if (Player* player = ObjectAccessor::FindConnectedPlayer(c.Guid))
                    {
                        if (!player->IsInWorld())
                        {
                            between = true;
                            continue;
                        }
                        ReadOnline(player, c);
                        c.Read = true;
                    }
            if (between)
            {
                if (getMSTimeDiff(job.StartMs, getMSTime()) > SAVE_DRAIN_TIMEOUT_MS)
                    job.Error = "a character stayed between maps";
                else
                {
                    ++itr;
                    continue;
                }
            }
            bool const offline = std::ranges::any_of(job.Chars, [](SavedCharacter const& c) { return !c.Read; });
            if (offline && !job.Drained)
            {
                if (CharacterDatabase.QueueSize() == 0)
                    job.Drained = true;
                else if (getMSTimeDiff(job.StartMs, getMSTime()) > SAVE_DRAIN_TIMEOUT_MS)
                    job.Error = Trinity::StringFormat("the character database queue did not empty in {} s, so an offline character's last save may not have committed",
                        SAVE_DRAIN_TIMEOUT_MS / IN_MILLISECONDS);
            }
            if (job.Error.empty() && (!offline || job.Drained))
            {
                job.Queried = true;
                for (size_t i = 0; i < job.Chars.size(); ++i)
                    QueueOfflineReads(job, i);
                // The header facts of every character, online or not.
                for (size_t i = 0; i < job.Chars.size(); ++i)
                    QueueHeaderReads(job, i);
            }
        }
        if (job.Queried)
            job.Queries.ProcessReadyCallbacks();
        if (job.Error.empty() && (!job.Queried || job.Pending))
        {
            ++itr;
            continue;
        }
        FinishSave(job);
        itr = _saves.erase(itr);
    }
}

void BotStageMgr::QueueHeaderReads(SaveJob& job, size_t index)
{
    uint64 const guid = job.Chars[index].Guid.GetCounter();
    auto query = [&](std::string const& sql, std::function<void(SavedCharacter&, QueryResult)> fill)
    {
        ++job.Pending;
        job.Queries.AddCallback(CharacterDatabase.AsyncQuery(sql.c_str()).WithCallback([&job, index, fill = std::move(fill)](QueryResult result)
        {
            --job.Pending;
            fill(job.Chars[index], result);
        }));
    };
    query(Trinity::StringFormat("SELECT reason, guide_key, step FROM bot_stopped WHERE guid = {}", guid), [](SavedCharacter& c, QueryResult result)
    {
        if (!result)
            return;
        c.Stopped = true;
        c.StopReason = (*result)[0].GetString();
        c.StopKey = (*result)[1].GetString();
        c.StopStep = (*result)[2].GetUInt32();
    });
    if (!job.Chars[index].Online)
        query(Trinity::StringFormat("SELECT gm.guid, g.leaderGuid, g.groupType FROM group_member gm JOIN `groups` g ON g.guid = gm.guid WHERE gm.memberGuid = {}", guid),
            [](SavedCharacter& c, QueryResult result)
        {
            if (!result)
                return;
            c.GroupId = (*result)[0].GetUInt32();
            c.GroupLeader = (*result)[1].GetUInt64();
            c.GroupRaid = ((*result)[2].GetUInt8() & GROUP_FLAG_RAID) != 0;
        });
}

void BotStageMgr::QueueOfflineReads(SaveJob& job, size_t index)
{
    SavedCharacter const& character = job.Chars[index];
    if (character.Read)
        return;
    uint64 const guid = character.Guid.GetCounter();
    auto query = [&](std::string const& sql, std::function<void(SavedCharacter&, QueryResult)> fill)
    {
        ++job.Pending;
        job.Queries.AddCallback(CharacterDatabase.AsyncQuery(sql.c_str()).WithCallback([&job, index, fill = std::move(fill)](QueryResult result)
        {
            --job.Pending;
            fill(job.Chars[index], result);
        }));
    };

    query(Trinity::StringFormat("SELECT race, gender, class, level, primarySpecialization, money, map, position_x, position_y, position_z, orientation, "
        "chromieTimeExpansionId FROM characters WHERE guid = {}", guid), [&job](SavedCharacter& c, QueryResult result)
    {
        if (!result)
        {
            job.Error = Trinity::StringFormat("character '{}' (guid {}) has no characters row", c.Name, c.Guid.GetCounter());
            return;
        }
        Field* f = result->Fetch();
        c.Race = f[0].GetUInt8();
        c.Gender = f[1].GetUInt8();
        c.Class = f[2].GetUInt8();
        c.Level = f[3].GetUInt8();
        c.Spec = f[4].GetUInt32();
        c.Money = f[5].GetUInt64();
        c.Map = f[6].GetUInt16();
        c.X = f[7].GetFloat();
        c.Y = f[8].GetFloat();
        c.Z = f[9].GetFloat();
        c.O = f[10].GetFloat();
        c.Chromie = f[11].GetUInt16();
        c.Read = true;
    });
    // The active combat config: the primary specialization's config flagged active for it (Player::_LoadTraits).
    query(Trinity::StringFormat("SELECT e.traitNodeId, e.traitNodeEntryId, e.rank FROM character_trait_entry e JOIN character_trait_config t ON t.guid = e.guid "
        "AND t.traitConfigId = e.traitConfigId JOIN characters ch ON ch.guid = t.guid WHERE t.guid = {} AND t.type = {} AND t.chrSpecializationId = ch.primarySpecialization "
        "AND (t.combatConfigFlags & {}) <> 0 AND e.rank > 0", guid, AsUnderlyingType(TraitConfigType::Combat), AsUnderlyingType(TraitCombatConfigFlags::ActiveForSpec)),
        [](SavedCharacter& c, QueryResult result)
    {
        if (result)
            do
                c.Talents.push_back({ (*result)[0].GetInt32(), (*result)[1].GetInt32(), (*result)[2].GetInt32() });
            while (result->NextRow());
    });
    query(Trinity::StringFormat("SELECT ci.bag, ci.slot, ii.guid, ii.itemEntry, ii.count, ii.enchantments, ii.bonusListIDs, ii.context, ig.gemItemId1, ig.gemItemId2, "
        "ig.gemItemId3, im.craftingQualityId FROM character_inventory ci JOIN item_instance ii ON ii.guid = ci.item LEFT JOIN item_instance_gems ig ON ig.itemGuid = ii.guid "
        "LEFT JOIN item_instance_modifiers im ON im.itemGuid = ii.guid WHERE ci.guid = {}", guid), [](SavedCharacter& c, QueryResult result)
    {
        if (!result)
            return;
        struct Row { uint64 Bag; uint8 Slot; uint64 Guid; SavedItem Item; };
        std::vector<Row> rows;
        do
        {
            Field* f = result->Fetch();
            Row& row = rows.emplace_back();
            row.Bag = f[0].GetUInt64();
            row.Slot = f[1].GetUInt8();
            row.Guid = f[2].GetUInt64();
            row.Item.ItemId = f[3].GetUInt32();
            row.Item.Count = f[4].GetUInt32();
            // `enchantments`: (id duration charges) per enchantment slot, the permanent one first.
            std::vector<std::string_view> enchants = Trinity::Tokenize(f[5].GetStringView(), ' ', false);
            row.Item.Enchant = enchants.empty() ? 0 : Trinity::StringTo<uint32>(enchants[0]).value_or(0);
            for (std::string_view bonus : Trinity::Tokenize(f[6].GetStringView(), ' ', false))
                if (Optional<int32> id = Trinity::StringTo<int32>(bonus))
                    row.Item.Bonus.push_back(*id);
            row.Item.Context = f[7].GetUInt8();
            for (uint32 g = 0; g < 3; ++g)
                if (!f[8 + g].IsNull() && f[8 + g].GetUInt32())
                    row.Item.Gems.push_back(f[8 + g].GetUInt32());
            row.Item.CraftingQuality = f[11].IsNull() ? 0 : f[11].GetUInt32();
        } while (result->NextRow());

        std::map<uint64, uint8> containers;     // the bag item's guid -> bag number
        for (Row const& row : rows)
            if (row.Bag == 0 && row.Slot >= INVENTORY_SLOT_BAG_START && row.Slot < REAGENT_BAG_SLOT_END)
                containers[row.Guid] = row.Slot == REAGENT_BAG_SLOT_START ? 5 : uint8(row.Slot - INVENTORY_SLOT_BAG_START + 1);
        for (Row const& row : rows)
        {
            SavedItem item = row.Item;
            if (row.Bag == 0 && row.Slot < EQUIPMENT_SLOT_END && EquipSlotName(row.Slot))
            {
                item.Slot = row.Slot;
                c.Gear.push_back(item);
                continue;
            }
            // Bag items carry no crafted data on a `bags` line.
            item.CraftingQuality = 0;
            item.Context = 0;
            if (row.Bag == 0 && containers.contains(row.Guid))
            {
                item.Bag = containers[row.Guid];
                item.Container = true;
                c.Bags.push_back(item);
            }
            else if (row.Bag == 0 && row.Slot >= INVENTORY_SLOT_ITEM_START && row.Slot < INVENTORY_SLOT_ITEM_END)
            {
                item.Bag = 0;
                item.Slot = uint8(row.Slot - INVENTORY_SLOT_ITEM_START);
                c.Bags.push_back(item);
            }
            else if (row.Bag != 0 && containers.contains(row.Bag))
            {
                item.Bag = containers[row.Bag];
                item.Slot = row.Slot;
                c.Bags.push_back(item);
            }
        }
    });
    query(Trinity::StringFormat("SELECT quest, status FROM character_queststatus WHERE guid = {} AND status <> 0", guid), [](SavedCharacter& c, QueryResult result)
    {
        if (result)
            do
            {
                uint32 const questId = (*result)[0].GetUInt32();
                if (!sObjectMgr->GetQuestTemplate(questId))
                    continue;
                SavedQuest& held = c.Held[questId];
                held.Quest = questId;
                held.InLog = true;
                held.Complete = (*result)[1].GetUInt8() == QUEST_STATUS_COMPLETE;
            } while (result->NextRow());
    });
    query(Trinity::StringFormat("SELECT quest, objective, data FROM character_queststatus_objectives WHERE guid = {}", guid), [](SavedCharacter& c, QueryResult result)
    {
        // Held quests are read first on another connection: the counts are kept by quest and joined at the write.
        if (result)
            do
                c.Held[(*result)[0].GetUInt32()].Data[(*result)[1].GetInt8()] = (*result)[2].GetInt32();
            while (result->NextRow());
    });
    query(Trinity::StringFormat("SELECT quest FROM character_queststatus_rewarded WHERE guid = {} AND active = 1", guid), [](SavedCharacter& c, QueryResult result)
    {
        if (result)
            do
                c.Rewarded.insert((*result)[0].GetUInt32());
            while (result->NextRow());
    });
    query(Trinity::StringFormat("SELECT faction, standing FROM character_reputation WHERE guid = {} AND standing <> 0", guid), [](SavedCharacter& c, QueryResult result)
    {
        if (result)
            do
                c.Reputations[(*result)[0].GetUInt16()] = (*result)[1].GetInt32();
            while (result->NextRow());
    });
    query(Trinity::StringFormat("SELECT Currency, Quantity FROM character_currency WHERE CharacterGuid = {} AND Quantity > 0", guid), [](SavedCharacter& c, QueryResult result)
    {
        if (result)
            do
                if (sCurrencyTypesStore.LookupEntry((*result)[0].GetUInt16()))
                    c.Currencies[(*result)[0].GetUInt16()] = (*result)[1].GetUInt32();
            while (result->NextRow());
    });
    query(Trinity::StringFormat("SELECT skill, value, max FROM character_skills WHERE guid = {} AND value > 0", guid), [](SavedCharacter& c, QueryResult result)
    {
        if (result)
            do
                if (IsSavedSkill((*result)[0].GetUInt16()))
                    c.Skills[(*result)[0].GetUInt16()] = { (*result)[1].GetUInt16(), (*result)[2].GetUInt16() };
            while (result->NextRow());
    });
    query(Trinity::StringFormat("SELECT spell FROM character_spell WHERE guid = {} AND active = 1 AND disabled = 0", guid), [](SavedCharacter& c, QueryResult result)
    {
        if (result)
            do
                c.Spells.insert((*result)[0].GetUInt32());
            while (result->NextRow());
    });
    if (character.IsBot)
    {
        query(Trinity::StringFormat("SELECT guide_key, step_order FROM character_bot_route WHERE guid = {} AND guide_key <> '' AND step_order IS NOT NULL", guid),
            [](SavedCharacter& c, QueryResult result)
        {
            if (!result)
                return;
            c.HasRoute = true;
            c.RouteKey = (*result)[0].GetString();
            c.RouteStep = (*result)[1].GetUInt32();
        });
        // BotMgr::GetBotGoal's default without a row: questing below the maximum level, none at it (leveling at it reads none).
        query(Trinity::StringFormat("SELECT goal FROM character_bot_goal WHERE guid = {}", guid), [](SavedCharacter& c, QueryResult result)
        {
            bool const atMax = c.Level >= sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL);
            BotGoal goal = result ? BotGoal((*result)[0].GetUInt8()) : atMax ? BotGoal::None : BotGoal::Questing;
            if (goal == BotGoal::Leveling && atMax)
                goal = BotGoal::None;
            c.Goal = goal;
        });
    }
}

void BotStageMgr::FinishSave(SaveJob& job)
{
    auto fail = [&](std::string const& reason)
    {
        TC_LOG_INFO("bots", "Stage save '{}' failed: {}", job.File, reason);
    };
    if (!job.Error.empty())
        return fail(job.Error);
    for (SavedCharacter const& c : job.Chars)
        if (!c.Read)
            return fail(Trinity::StringFormat("character '{}' was not read", c.Name));

    std::vector<std::string> out;
    std::string stack;
    if (std::shared_ptr<Realm const> realm = sRealmList->GetCurrentRealm())
        stack = realm->Name;
    char host[256] = { };
    if (gethostname(host, sizeof(host) - 1) == 0 && host[0])
        stack += Trinity::StringFormat("{}{}", stack.empty() ? "" : " / ", host);
    out.push_back(Trinity::StringFormat("# stack: {}", stack));
    {
        time_t const now = GameTime::GetGameTime();
        std::tm utc = { };
        gmtime_r(&now, &utc);
        char stamp[32] = { };
        std::strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", &utc);
        out.push_back(Trinity::StringFormat("# saved: {} UTC", stamp));
    }
    for (SavedCharacter const& c : job.Chars)
    {
        std::string line = Trinity::StringFormat("# {} guid {} account {} {}{}, {}", c.Name, c.Guid.GetCounter(), c.Account, c.IsBot ? "bot" : "player",
            c.OutName != c.Name ? " saved as " + c.OutName : std::string(), c.Online ? "online" : "offline");
        if (c.HasRoute)
            line += Trinity::StringFormat(", route \"{}\" step {}", c.RouteKey, c.RouteStep);
        line += c.Stopped ? Trinity::StringFormat(", stopped: {} (\"{}\" step {})", c.StopReason, c.StopKey, c.StopStep) : std::string(", not stopped");
        out.push_back(line);
    }

    uint32 talentChecks = 0, talentEqual = 0;
    for (SavedCharacter const& c : job.Chars)
    {
        out.emplace_back();
        ChrRacesEntry const* race = sChrRacesStore.LookupEntry(c.Race);
        ChrClassesEntry const* cls = sChrClassesStore.LookupEntry(c.Class);
        ChrSpecializationEntry const* spec = sChrSpecializationStore.LookupEntry(c.Spec);
        if (!race || !cls)
            return fail(Trinity::StringFormat("character '{}' has race {} class {}", c.Name, uint32(c.Race), uint32(c.Class)));
        // The spec by name in the header when its name is the class's only spec of that name, else by id on a line.
        bool specByName = false;
        if (spec && spec->ClassID == c.Class)
        {
            uint32 same = 0;
            for (ChrSpecializationEntry const* other : sChrSpecializationStore)
                if (other->ClassID == c.Class && Key(other->Name[LOCALE_enUS]) == Key(spec->Name[LOCALE_enUS]))
                    ++same;
            specByName = same == 1;
        }
        uint32 forms = 0;
        for (ChrRacesEntry const* other : sChrRacesStore)
            if (Key(other->Name[LOCALE_enUS]) == Key(race->Name[LOCALE_enUS]) && other->ID < 256 && sObjectMgr->GetPlayerInfo(uint8(other->ID), c.Class))
                ++forms;
        out.push_back(Trinity::StringFormat("bot {} {} {} {}{} {}{}", c.OutName, Key(race->Name[LOCALE_enUS]), c.Gender == GENDER_FEMALE ? "Female" : "Male",
            Key(cls->Name[LOCALE_enUS]), specByName ? " " + Key(spec->Name[LOCALE_enUS]) : std::string(), c.Level,
            forms > 1 ? (Player::TeamIdForRace(c.Race) == TEAM_ALLIANCE ? " alliance" : " horde") : ""));
        if (spec && !specByName)
            out.push_back(Trinity::StringFormat("  spec {}", c.Spec));

        if (spec && !c.Talents.empty())
        {
            std::string error;
            std::string const text = sBotTalentMgr->EncodeExportString(c.Spec, c.Talents, error);
            if (text.empty())
                return fail(Trinity::StringFormat("character '{}': the talents do not encode: {}", c.Name, error));
            ++talentChecks;
            if (std::string const diff = sBotTalentMgr->CompareExportString(text, c.Spec, c.Talents); diff.empty())
                ++talentEqual;
            else
                TC_LOG_INFO("bots", "Stage save '{}': {} talents: decode(encode) is not the loadout: {}", job.File, c.Name, diff);
            out.push_back("  talents " + text);
        }

        if (!c.Gear.empty())
        {
            std::vector<SavedItem> gear = c.Gear;
            std::ranges::sort(gear, {}, &SavedItem::Slot);
            out.emplace_back("  gear");
            for (SavedItem const& item : gear)
                out.push_back(Trinity::StringFormat("    {}={}", EquipSlotName(item.Slot), ItemFields(item, true)));
        }
        if (!c.Bags.empty())
        {
            std::vector<SavedItem> bags = c.Bags;
            std::ranges::sort(bags, [](SavedItem const& a, SavedItem const& b)
            {
                return std::tuple(!a.Container, a.Bag, a.Slot) < std::tuple(!b.Container, b.Bag, b.Slot);
            });
            out.emplace_back("  bags");
            for (SavedItem const& item : bags)
                out.push_back(item.Container ? Trinity::StringFormat("    bag{}={}", uint32(item.Bag), ItemFields(item, false))
                    : Trinity::StringFormat("    {}.{}={}", uint32(item.Bag), uint32(item.Slot), ItemFields(item, false)));
        }
        out.push_back(Trinity::StringFormat("  money {}", c.Money));
        // Centimetres: a teleport to the saved point lands on the ground height there, which can differ from the
        // saved z in the third decimal.
        out.push_back(Trinity::StringFormat("  at {} {:.2f} {:.2f} {:.2f} {:.3f}", c.Map, c.X, c.Y, c.Z, c.O));

        // Rewarded quests, twenty per line. A tracking quest (QUEST_FLAGS_TRACKING_EVENT) is a hidden flag the core sets on
        // its own events (a quest-complete spell effect cast on a new character among them), not a quest the character
        // took: it is left out, so a staged copy's own flags never read as a difference.
        std::vector<uint32> rewarded;
        for (uint32 id : c.Rewarded)
            if (Quest const* quest = sObjectMgr->GetQuestTemplate(id); quest && !quest->HasFlag(QUEST_FLAGS_TRACKING_EVENT)
                && !(c.Held.contains(id) && c.Held.at(id).InLog))
                rewarded.push_back(id);
        for (size_t i = 0; i < rewarded.size(); i += 20)
            out.push_back("  quests rewarded " + Join({ rewarded.begin() + i, rewarded.begin() + std::min(rewarded.size(), i + 20) }, ' '));
        for (auto const& [questId, held] : c.Held)
        {
            Quest const* quest = held.InLog ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
            if (!quest)
                continue;
            if (held.Complete)
            {
                out.push_back(Trinity::StringFormat("  quest {} complete", questId));
                continue;
            }
            std::vector<QuestObjective const*> objectives;
            for (QuestObjective const& obj : quest->Objectives)
                objectives.push_back(&obj);
            std::ranges::sort(objectives, {}, &QuestObjective::StorageIndex);
            std::string counts;
            for (QuestObjective const* obj : objectives)
            {
                int32 const max = std::max<int32>(obj->Amount, 0);
                auto data = held.Data.find(obj->StorageIndex);
                int32 const have = obj->StorageIndex < 0 || data == held.Data.end() ? 0 : std::clamp(data->second, 0, max);
                counts += Trinity::StringFormat(" {}/{}", have, max);
            }
            out.push_back(Trinity::StringFormat("  quest {} held{}", questId, counts));
        }
        if (c.Chromie)
            out.push_back(Trinity::StringFormat("  chromietime {}", c.Chromie));
        for (auto const& [id, standing] : c.Reputations)
            if (FactionEntry const* faction = sFactionStore.LookupEntry(id); faction && faction->ReputationIndex >= 0)
                out.push_back(Trinity::StringFormat("  reputation {} {}", id, standing));
        for (auto const& [id, amount] : c.Currencies)
            out.push_back(Trinity::StringFormat("  currency {} {}", id, amount));
        for (auto const& [id, values] : c.Skills)
            out.push_back(Trinity::StringFormat("  skill {} {}/{}", id, values.first, values.second));
        std::vector<uint32> spells;
        for (uint32 id : c.Spells)
            if (sSpellMgr->GetSpellInfo(id, DIFFICULTY_NONE) && !IsRegranted(id, c.Race, c.Class))
                spells.push_back(id);
        for (size_t i = 0; i < spells.size(); i += 20)
            out.push_back("  spells " + Join({ spells.begin() + i, spells.begin() + std::min(spells.size(), i + 20) }, ' '));
        if (c.Goal)
            out.push_back(Trinity::StringFormat("  goal {}", GetBotGoalName(*c.Goal)));
        if (c.HasRoute)
            out.push_back(Trinity::StringFormat("  route \"{}\" step {}", c.RouteKey, c.RouteStep));
    }

    // Characters saved together that share a group: one party or raid block each, its leader first when saved.
    std::map<uint64, std::vector<SavedCharacter const*>> groups;
    for (SavedCharacter const& c : job.Chars)
        if (c.GroupId)
            groups[c.GroupId].push_back(&c);
    for (auto& [groupId, members] : groups)
    {
        if (members.size() < 2)
            continue;
        std::ranges::stable_sort(members, [](SavedCharacter const* a, SavedCharacter const* b)
        {
            return (a->Guid.GetCounter() == a->GroupLeader) > (b->Guid.GetCounter() == b->GroupLeader);
        });
        std::string names;
        for (SavedCharacter const* m : members)
            names += (names.empty() ? "" : ",") + m->OutName;
        out.emplace_back();
        out.push_back(Trinity::StringFormat("{} {}", members.front()->GroupRaid || members.size() > MAX_GROUP_SIZE ? "raid" : "party", names));
    }

    std::string logsDir = sLog->GetLogsDir();
    if (logsDir.empty())
        logsDir = std::filesystem::exists("/logs") ? "/logs" : ".";
    std::filesystem::path const dir = std::filesystem::path(logsDir) / "stage" / "saved";
    std::filesystem::path const path = dir / job.File;
    std::filesystem::path tmp = path;
    tmp += ".tmp";
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    {
        std::ofstream file(tmp, std::ios::out | std::ios::trunc);
        if (!file)
            return fail(Trinity::StringFormat("cannot write {}", tmp.string()));
        for (std::string const& line : out)
            file << line << '\n';
        file.close();
        if (!file)
            return fail(Trinity::StringFormat("cannot write {}", tmp.string()));
    }
    std::filesystem::rename(tmp, path, ec);
    if (ec)
        return fail(Trinity::StringFormat("cannot rename {} to {}: {}", tmp.string(), path.string(), ec.message()));
    if (talentChecks)
        TC_LOG_INFO("bots", "Stage save '{}' talents: {} loadouts encoded, {} decode back to the same ranks", job.File, talentChecks, talentEqual);
    TC_LOG_INFO("bots", "Stage save '{}': {} characters, {} lines -> {}", job.File, job.Chars.size(), out.size(), path.string());
}
