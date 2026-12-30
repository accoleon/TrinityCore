// The structured stage-file front end: blocks of bot end states, compiled into the per-lane actions
// `BotStageMgr` runs. Every name and id is resolved here; any error refuses the whole file.

#include "BotStageMgr.h"
#include "BotOmniumFolio.h"
#include "BotPoolMgr.h"
#include "BotTalentMgr.h"
#include "BotGuideMgr.h"
#include "BotLfgMgr.h"
#include "CharacterCache.h"
#include "DB2Stores.h"
#include "Group.h"
#include "ItemBonusMgr.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "LFGMgr.h"
#include "Log.h"
#include "MapManager.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "ReputationMgr.h"
#include "SharedDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringConvert.h"
#include "StringFormat.h"
#include "Util.h"
#include "Timer.h"
#include "World.h"
#include "WorldStateMgr.h"
#include <algorithm>
#include <cctype>
#include <map>
#include <set>

namespace
{
    template <typename T>
    struct Val
    {
        T Value{};
        uint32 Line = 0;
    };

    struct QuestReq
    {
        uint32 Line = 0;
        uint32 QuestId = 0;
        enum { Rewarded, Held, Complete } State = Held;
        std::vector<uint32> Counts;
    };

    /// One layer of properties (defaults, a template, a simc block, header words, a bot's own lines).
    struct Props
    {
        Optional<Val<uint8>> Race, Class, Gender;
        Optional<Val<uint32>> Level;
        Optional<Val<uint8>> Faction;           // a TeamId: picks the form of a race that has one per faction
        Optional<Val<std::string>> Spec;        // resolved against the final class
        Optional<Val<std::string>> Talents;
        Optional<Val<std::vector<BotStageGearSlot>>> Gear;
        Optional<Val<std::string>> Provision;
        Optional<Val<std::string>> Goal, ChromieTime;
        Optional<Val<uint8>> FinderRole;        // the `lfg::LfgRoles` bit the bot queues as, apart from its spec
        Optional<Val<std::vector<std::string>>> At;
        std::vector<QuestReq> Quests;
        std::vector<Val<std::string>> Escapes;
        // The saved character state (a `.bots stage save` file).
        Optional<Val<std::vector<BotStageBagItem>>> Bags;
        Optional<Val<uint64>> Money;
        Optional<Val<std::pair<uint32, uint32>>> Keystone;  // MapChallengeMode id, keystone level
        std::map<uint32, Val<int64>> Reputations;           // faction -> standing
        std::map<uint32, Val<int64>> Currencies;            // currency -> amount
        std::map<uint32, Val<std::pair<uint32, uint32>>> Skills;   // skill line -> (value, max)
        std::map<uint32, uint32> Spells;                    // spell -> line
        Optional<Val<std::vector<uint32>>> Runes;           // the Omnium Folio runes, exactly (empty: none)
        Optional<Val<std::pair<std::string, uint32>>> Route;    // guide key, step_order

        void Merge(Props const& over)
        {
            auto take = [](auto& dst, auto const& src) { if (src) dst = src; };
            take(Race, over.Race); take(Class, over.Class); take(Gender, over.Gender); take(Level, over.Level);
            take(Spec, over.Spec); take(Talents, over.Talents); take(Goal, over.Goal); take(ChromieTime, over.ChromieTime);
            take(At, over.At); take(Faction, over.Faction); take(FinderRole, over.FinderRole);
            if (over.Gear) { Gear = over.Gear; Provision.reset(); }
            if (over.Provision) { Provision = over.Provision; Gear.reset(); }
            // Per quest id the higher layer's state replaces the lower one's.
            for (QuestReq const& req : over.Quests)
            {
                std::erase_if(Quests, [&](QuestReq const& have) { return have.QuestId == req.QuestId; });
                Quests.push_back(req);
            }
            Escapes.insert(Escapes.end(), over.Escapes.begin(), over.Escapes.end());
            take(Bags, over.Bags); take(Money, over.Money); take(Route, over.Route); take(Keystone, over.Keystone);
            for (auto const& [id, v] : over.Reputations)
                Reputations[id] = v;
            for (auto const& [id, v] : over.Currencies)
                Currencies[id] = v;
            for (auto const& [id, v] : over.Skills)
                Skills[id] = v;
            for (auto const& [id, line] : over.Spells)
                Spells[id] = line;
            take(Runes, over.Runes);
        }
    };

    struct Line
    {
        uint32 No = 0;
        uint32 Indent = 0;
        std::string Text;       // comment and surrounding blanks stripped
    };

    struct Prop
    {
        uint32 No = 0;
        std::string Key;
        std::string Rest;
        std::vector<Line> Nested;
    };

    struct Block
    {
        uint32 No = 0;
        std::string Kind;
        std::vector<std::string> Words;
        std::vector<Prop> Props;
    };

    std::string Lower(std::string text)
    {
        strToLower(text);
        return text;
    }

    /// A DB2 name with spaces, hyphens, underscores and apostrophes removed, lower case.
    std::string Key(std::string_view text)
    {
        std::string out;
        for (char c : text)
            if (c != ' ' && c != '-' && c != '_' && c != '\'')
                out += char(std::tolower(static_cast<unsigned char>(c)));
        return out;
    }

    std::vector<std::string> Words(std::string_view text, char sep = 0)
    {
        std::vector<std::string> out;
        std::string word;
        for (char c : text)
        {
            bool const split = sep ? c == sep : std::isspace(static_cast<unsigned char>(c)) != 0;
            if (split)
            {
                if (!word.empty() || sep)
                    out.push_back(word);
                word.clear();
            }
            else if (sep || !std::isspace(static_cast<unsigned char>(c)))
                word += c;
        }
        if (!word.empty() || (sep && !out.empty()))
            out.push_back(word);
        return out;
    }

    std::string TrimCopy(std::string_view text)
    {
        size_t b = 0, e = text.size();
        while (b < e && std::isspace(static_cast<unsigned char>(text[b])))
            ++b;
        while (e > b && std::isspace(static_cast<unsigned char>(text[e - 1])))
            --e;
        return std::string(text.substr(b, e - b));
    }

    /// FNV-1a: a hash that is the same on every build and run.
    uint64 Fnv1a(std::string_view text)
    {
        uint64 hash = 14695981039346656037ULL;
        for (char c : text)
        {
            hash ^= uint8(c);
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// A `bot` header's name list, taken off the front of `words`: `Aria,Bren`, `Aria, Bren` and `Aria ,Bren` are one list.
    std::vector<std::string> NameList(std::vector<std::string>& words)
    {
        std::string list = words.front();
        size_t used = 1;
        while (used < words.size() && (list.back() == ',' || words[used].front() == ','))
            list += words[used++];
        words.erase(words.begin(), words.begin() + used);
        std::vector<std::string> names;
        for (std::string const& n : Words(list, ','))
            if (!n.empty())
                names.push_back(n);
        return names;
    }

    bool IsPlayableRace(uint8 race)
    {
        for (uint8 c = 1; c < MAX_CLASSES; ++c)
            if (sObjectMgr->GetPlayerInfo(race, c))
                return true;
        return false;
    }

    std::vector<uint8> FindRaces(std::string const& word)
    {
        std::vector<uint8> races;
        std::string const k = Key(word);
        for (ChrRacesEntry const* race : sChrRacesStore)
            if (race->ID < 256 && IsPlayableRace(uint8(race->ID)) && Key(race->Name[LOCALE_enUS]) == k)
                races.push_back(uint8(race->ID));
        return races;
    }

    /// The playable races of the same name as `race` (Pandaren, Dracthyr, Earthen, ...: one per faction), `race` included.
    std::vector<uint8> RaceForms(uint8 race)
    {
        ChrRacesEntry const* entry = sChrRacesStore.LookupEntry(race);
        return entry ? FindRaces(entry->Name[LOCALE_enUS]) : std::vector<uint8>{ race };
    }

    char const* TeamName(uint8 team)
    {
        return team == TEAM_ALLIANCE ? "Alliance" : team == TEAM_HORDE ? "Horde" : "Neutral";
    }

    Optional<uint8> FindClass(std::string const& word)
    {
        std::string const k = Key(word);
        for (ChrClassesEntry const* cls : sChrClassesStore)
            if (Key(cls->Name[LOCALE_enUS]) == k)
                return uint8(cls->ID);
        return {};
    }

    Optional<uint8> FindGender(std::string const& word)
    {
        std::string const k = Key(word);
        if (k == "male")
            return uint8(GENDER_MALE);
        if (k == "female")
            return uint8(GENDER_FEMALE);
        return {};
    }

    bool IsSpecName(std::string const& word)
    {
        std::string const k = Key(word);
        for (ChrSpecializationEntry const* spec : sChrSpecializationStore)
            if (spec->ClassID && Key(spec->Name[LOCALE_enUS]) == k)
                return true;
        return false;
    }

    Optional<uint32> FindSpec(std::string const& word, uint8 cls)
    {
        if (Optional<uint32> id = Trinity::StringTo<uint32>(word))
        {
            ChrSpecializationEntry const* spec = sChrSpecializationStore.LookupEntry(*id);
            return spec && spec->ClassID == cls ? id : Optional<uint32>();
        }
        std::string const k = Key(word);
        for (ChrSpecializationEntry const* spec : sChrSpecializationStore)
            if (spec->ClassID == cls && Key(spec->Name[LOCALE_enUS]) == k)
                return spec->ID;
        return {};
    }

    Optional<uint8> SlotByName(std::string const& name)
    {
        static std::map<std::string, uint8> const SLOTS =
        {
            { "head", EQUIPMENT_SLOT_HEAD }, { "neck", EQUIPMENT_SLOT_NECK }, { "shoulder", EQUIPMENT_SLOT_SHOULDERS },
            { "shoulders", EQUIPMENT_SLOT_SHOULDERS }, { "shirt", EQUIPMENT_SLOT_BODY }, { "chest", EQUIPMENT_SLOT_CHEST },
            { "waist", EQUIPMENT_SLOT_WAIST }, { "legs", EQUIPMENT_SLOT_LEGS }, { "feet", EQUIPMENT_SLOT_FEET },
            { "wrist", EQUIPMENT_SLOT_WRISTS }, { "wrists", EQUIPMENT_SLOT_WRISTS }, { "hands", EQUIPMENT_SLOT_HANDS },
            { "finger1", EQUIPMENT_SLOT_FINGER1 }, { "finger2", EQUIPMENT_SLOT_FINGER2 }, { "trinket1", EQUIPMENT_SLOT_TRINKET1 },
            { "trinket2", EQUIPMENT_SLOT_TRINKET2 }, { "back", EQUIPMENT_SLOT_BACK }, { "main_hand", EQUIPMENT_SLOT_MAINHAND },
            { "off_hand", EQUIPMENT_SLOT_OFFHAND }, { "tabard", EQUIPMENT_SLOT_TABARD },
        };
        auto itr = SLOTS.find(Lower(name));
        return itr == SLOTS.end() ? Optional<uint8>() : Optional<uint8>(itr->second);
    }

    /// The equipment slots an inventory type goes in (`Player::FindEquipSlot`'s table, without the player).
    bool SlotFits(uint8 slot, InventoryType type)
    {
        switch (type)
        {
            case INVTYPE_HEAD: return slot == EQUIPMENT_SLOT_HEAD;
            case INVTYPE_NECK: return slot == EQUIPMENT_SLOT_NECK;
            case INVTYPE_SHOULDERS: return slot == EQUIPMENT_SLOT_SHOULDERS;
            case INVTYPE_BODY: return slot == EQUIPMENT_SLOT_BODY;
            case INVTYPE_CHEST: case INVTYPE_ROBE: return slot == EQUIPMENT_SLOT_CHEST;
            case INVTYPE_WAIST: return slot == EQUIPMENT_SLOT_WAIST;
            case INVTYPE_LEGS: return slot == EQUIPMENT_SLOT_LEGS;
            case INVTYPE_FEET: return slot == EQUIPMENT_SLOT_FEET;
            case INVTYPE_WRISTS: return slot == EQUIPMENT_SLOT_WRISTS;
            case INVTYPE_HANDS: return slot == EQUIPMENT_SLOT_HANDS;
            case INVTYPE_FINGER: return slot == EQUIPMENT_SLOT_FINGER1 || slot == EQUIPMENT_SLOT_FINGER2;
            case INVTYPE_TRINKET: return slot == EQUIPMENT_SLOT_TRINKET1 || slot == EQUIPMENT_SLOT_TRINKET2;
            case INVTYPE_CLOAK: return slot == EQUIPMENT_SLOT_BACK;
            case INVTYPE_TABARD: return slot == EQUIPMENT_SLOT_TABARD;
            case INVTYPE_WEAPON: case INVTYPE_2HWEAPON: return slot == EQUIPMENT_SLOT_MAINHAND || slot == EQUIPMENT_SLOT_OFFHAND;
            case INVTYPE_WEAPONMAINHAND: case INVTYPE_RANGED: case INVTYPE_RANGEDRIGHT: return slot == EQUIPMENT_SLOT_MAINHAND;
            case INVTYPE_WEAPONOFFHAND: case INVTYPE_SHIELD: case INVTYPE_HOLDABLE: return slot == EQUIPMENT_SLOT_OFFHAND;
            default: return false;
        }
    }

    /// Whether the spell has `effect`, or learns (one step) a spell that has it.
    bool SpellGrants(uint32 spellId, SpellEffects effect, SpellInfo const** granting = nullptr)
    {
        SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!info)
            return false;
        if (info->HasEffect(effect))
        {
            if (granting)
                *granting = info;
            return true;
        }
        for (SpellEffectInfo const& eff : info->GetEffects())
            if (eff.IsEffect(SPELL_EFFECT_LEARN_SPELL) && eff.TriggerSpell && eff.TriggerSpell != spellId)
                if (SpellInfo const* learned = sSpellMgr->GetSpellInfo(eff.TriggerSpell, DIFFICULTY_NONE); learned && learned->HasEffect(effect))
                {
                    if (granting)
                        *granting = learned;
                    return true;
                }
        return false;
    }

    /// The specs a bot of the class may end in: the named one, or every spec of the class when the file names none.
    std::vector<uint32> SpecsOf(uint8 cls, Optional<uint32> spec)
    {
        if (spec)
            return { *spec };
        std::vector<uint32> specs;
        for (ChrSpecializationEntry const* entry : sChrSpecializationStore)
            if (entry->ClassID == cls)
                specs.push_back(entry->ID);
        return specs;
    }

    /// `Player::CanDualWield` without a player: the class's Dual Wield skill (SkillRaceClassInfo, learned at creation),
    /// or a spec spell that grants it (SPELL_EFFECT_DUAL_WIELD, `Spell::EffectDualWield`).
    bool CanDualWield(uint8 race, uint8 cls, Optional<uint32> spec)
    {
        if (SkillRaceClassInfoEntry const* info = sDB2Manager.GetSkillRaceClassInfo(SKILL_DUAL_WIELD, race, cls); info && info->Availability == 1)
            return true;
        for (uint32 s : SpecsOf(cls, spec))
            if (std::vector<SpecializationSpellsEntry const*> const* spells = sDB2Manager.GetSpecializationSpells(s))
                for (SpecializationSpellsEntry const* entry : *spells)
                    if (SpellGrants(entry->SpellID, SPELL_EFFECT_DUAL_WIELD))
                        return true;
        return false;
    }

    /// `Player::CanTitanGrip(item)` without a player: a spec spell with SPELL_EFFECT_TITAN_GRIP (`Spell::EffectTitanGrip`)
    /// whose equipped item class and subclass mask take the two-hander.
    bool CanTitanGrip(uint8 cls, Optional<uint32> spec, ItemTemplate const* proto)
    {
        for (uint32 s : SpecsOf(cls, spec))
            if (std::vector<SpecializationSpellsEntry const*> const* spells = sDB2Manager.GetSpecializationSpells(s))
                for (SpecializationSpellsEntry const* entry : *spells)
                {
                    SpellInfo const* grip = nullptr;
                    if (!SpellGrants(entry->SpellID, SPELL_EFFECT_TITAN_GRIP, &grip))
                        continue;
                    if (grip->EquippedItemClass >= 0 && grip->EquippedItemClass != int32(proto->GetClass()))
                        continue;
                    if (grip->EquippedItemSubClassMask && !(grip->EquippedItemSubClassMask & (1 << proto->GetSubClass())))
                        continue;
                    return true;
                }
        return false;
    }

    /// The spells that write each permanent enchant (SPELL_EFFECT_ENCHANT_ITEM's misc value), built on first use.
    std::multimap<uint32, SpellInfo const*> const& EnchantSources()
    {
        static std::multimap<uint32, SpellInfo const*> sources;
        static bool built = false;
        if (!built)
        {
            built = true;
            uint32 const start = getMSTime();
            sSpellMgr->ForEachSpellInfo([&](SpellInfo const* info)
            {
                if (info->Difficulty != DIFFICULTY_NONE)
                    return;
                for (SpellEffectInfo const& eff : info->GetEffects())
                    if (eff.IsEffect(SPELL_EFFECT_ENCHANT_ITEM) && eff.MiscValue > 0)
                        sources.emplace(uint32(eff.MiscValue), info);
            });
            TC_LOG_INFO("bots", "Stage: {} enchanting spells indexed in {} ms", sources.size(), getMSTimeDiff(start, getMSTime()));
        }
        return sources;
    }

    /// `Item::IsFitToSpellRequirements` for an enchanting spell, on the item's template.
    bool EnchantFits(SpellInfo const* spell, ItemTemplate const* proto)
    {
        if (spell->EquippedItemClass != -1)
        {
            if (proto->HasFlag(ITEM_FLAG3_CAN_STORE_ENCHANTS))
                return true;
            if (spell->EquippedItemClass != int32(proto->GetClass()))
                return false;
            if (spell->EquippedItemSubClassMask && !(spell->EquippedItemSubClassMask & (1 << proto->GetSubClass())))
                return false;
        }
        if (spell->EquippedItemInventoryTypeMask)
        {
            if (proto->GetInventoryType() == INVTYPE_WEAPON && (spell->EquippedItemInventoryTypeMask & ((1 << INVTYPE_WEAPONMAINHAND) | (1 << INVTYPE_WEAPONOFFHAND))))
                return true;
            if (!(spell->EquippedItemInventoryTypeMask & (1 << proto->GetInventoryType())))
                return false;
        }
        return true;
    }

    char const* SlotName(uint8 slot)
    {
        static char const* const NAMES[] = { "head", "neck", "shoulder", "shirt", "chest", "waist", "legs", "feet", "wrist", "hands",
            "finger1", "finger2", "trinket1", "trinket2", "back", "main_hand", "off_hand", "ranged", "tabard" };
        return slot < std::size(NAMES) ? NAMES[slot] : "?";
    }

    class Compiler
    {
    public:
        Compiler(std::vector<std::string>& errors, std::vector<std::string>& warnings) : _errors(errors), _warnings(warnings) { }

        /// The place of an expanded line: `<line>` in the top file, `<file>:<line>` in an included one.
        std::vector<std::string> Locs;
        std::string Where(uint32 line) const { return line >= 1 && line <= Locs.size() ? Locs[line - 1] : std::to_string(line); }

        void Error(uint32 line, std::string const& text) { _errors.push_back(Trinity::StringFormat("L{}: {}", Where(line), text)); }
        void Warn(uint32 line, std::string const& text) { _warnings.push_back(Trinity::StringFormat("L{}: warning: {}", Where(line), text)); }

        /// `include <path>` lines replaced by the included file's lines, recursively; every line gets an index into `Locs`.
        void Expand(std::string const& file, bool top, std::vector<std::pair<uint32, std::string>> const& lines,
            BotStageMgr::IncludeReader const& read, std::vector<std::string>& stack, std::vector<std::pair<uint32, std::string>>& out)
        {
            stack.push_back(file);
            for (auto const& [no, text] : lines)
            {
                std::string const loc = top ? std::to_string(no) : Trinity::StringFormat("{}:{}", file, no);
                std::string t = text;
                if (size_t hash = t.find('#'); hash != std::string::npos)
                    t.erase(hash);
                std::vector<std::string> words = Words(t);
                if (!t.empty() && !std::isspace(static_cast<unsigned char>(t[0])) && !words.empty() && Lower(words[0]) == "include")
                {
                    Locs.push_back(loc);
                    uint32 const here = uint32(Locs.size());
                    if (words.size() != 2)
                    {
                        Error(here, "usage: include <path>");
                        continue;
                    }
                    if (auto cycle = std::ranges::find(stack, words[1]); cycle != stack.end())
                    {
                        std::string chain;
                        for (auto itr = cycle; itr != stack.end(); ++itr)
                            chain += *itr + " -> ";
                        Error(here, Trinity::StringFormat("include cycle: {}{}", chain, words[1]));
                        continue;
                    }
                    std::vector<std::pair<uint32, std::string>> included;
                    std::string error;
                    if (!read(words[1], included, error))
                    {
                        Error(here, error);
                        continue;
                    }
                    Expand(words[1], false, included, read, stack, out);
                    continue;
                }
                Locs.push_back(loc);
                out.emplace_back(uint32(Locs.size()), text);
            }
            stack.pop_back();
        }

        std::vector<Block> Lex(std::vector<std::pair<uint32, std::string>> const& raw)
        {
            std::vector<Line> lines;
            for (auto const& [no, text] : raw)
            {
                std::string t = text;
                if (size_t hash = t.find('#'); hash != std::string::npos)
                    t.erase(hash);
                uint32 indent = 0;
                while (indent < t.size() && (t[indent] == ' ' || t[indent] == '\t'))
                    ++indent;
                std::string const body = TrimCopy(t);
                if (!body.empty())
                    lines.push_back({ no, indent, body });
            }

            std::vector<Block> blocks;
            for (size_t i = 0; i < lines.size(); ++i)
            {
                Line const& line = lines[i];
                if (line.Indent == 0)
                {
                    std::vector<std::string> words = Words(line.Text);
                    Block block;
                    block.No = line.No;
                    block.Kind = Lower(words[0]);
                    block.Words.assign(words.begin() + 1, words.end());
                    if (block.Kind != "defaults" && block.Kind != "template" && block.Kind != "bot" && block.Kind != "bots"
                        && block.Kind != "party" && block.Kind != "raid")
                        Error(line.No, Trinity::StringFormat("'{}' is not a block (defaults, template, bot, bots, party, raid)", words[0]));
                    blocks.push_back(std::move(block));
                    continue;
                }
                if (blocks.empty())
                {
                    Error(line.No, "an indented line outside any block");
                    continue;
                }
                Prop prop;
                prop.No = line.No;
                size_t const sp = line.Text.find_first_of(" \t");
                prop.Key = Lower(line.Text.substr(0, sp));
                prop.Rest = sp == std::string::npos ? std::string() : TrimCopy(line.Text.substr(sp));
                while (i + 1 < lines.size() && lines[i + 1].Indent > line.Indent)
                    prop.Nested.push_back(lines[++i]);
                if (!prop.Nested.empty() && prop.Key != "simc" && prop.Key != "gear" && prop.Key != "bags")
                    Error(prop.No, Trinity::StringFormat("'{}' takes no nested lines", prop.Key));
                blocks.back().Props.push_back(std::move(prop));
            }
            return blocks;
        }

        Optional<BotStageGearSlot> SlotLine(Line const& line)
        {
            std::vector<std::string> fields = Words(line.Text, ',');
            size_t const eq = fields.empty() ? std::string::npos : fields[0].find('=');
            if (eq == std::string::npos)
            {
                Error(line.No, Trinity::StringFormat("'{}' is not a <slot>=...,id=<item> line", line.Text));
                return {};
            }
            Optional<uint8> slot = SlotByName(fields[0].substr(0, eq));
            if (!slot)
            {
                Error(line.No, Trinity::StringFormat("unknown slot '{}'", fields[0].substr(0, eq)));
                return {};
            }
            BotStageGearSlot gear;
            gear.Slot = *slot;
            auto numbers = [&](std::string const& value, std::string const& key, auto& out)
            {
                for (std::string const& part : Words(value, '/'))
                {
                    Optional<int64> n = Trinity::StringTo<int64>(part);
                    if (!n || *n <= 0)
                    {
                        Error(line.No, Trinity::StringFormat("{}: '{}' is not an id", key, part));
                        return;
                    }
                    out.push_back(typename std::remove_reference_t<decltype(out)>::value_type(*n));
                }
            };
            for (size_t f = 1; f < fields.size(); ++f)
            {
                size_t const e = fields[f].find('=');
                std::string const key = Lower(TrimCopy(fields[f].substr(0, e)));
                std::string const value = e == std::string::npos ? std::string() : TrimCopy(fields[f].substr(e + 1));
                if (key == "id")
                    gear.ItemId = Trinity::StringTo<uint32>(value).value_or(0);
                else if (key == "bonus_id")
                    numbers(value, key, gear.BonusListIDs);
                else if (key == "enchant_id")
                    gear.Enchant = Trinity::StringTo<uint32>(value).value_or(0);
                else if (key == "gem_id")
                    numbers(value, key, gear.Gems);
                else if (key == "crafted_stats")
                    numbers(value, key, gear.CraftedStats);
                else if (key == "crafting_quality")
                    gear.CraftingQuality = Trinity::StringTo<uint32>(value).value_or(0);
                else if (key == "context")
                    gear.Context = Trinity::StringTo<uint8>(value).value_or(0);
                else
                    Warn(line.No, Trinity::StringFormat("slot key '{}' ignored", key));
            }
            std::ranges::sort(gear.BonusListIDs);
            gear.BonusListIDs.erase(std::unique(gear.BonusListIDs.begin(), gear.BonusListIDs.end()), gear.BonusListIDs.end());

            ItemTemplate const* proto = gear.ItemId ? sObjectMgr->GetItemTemplate(gear.ItemId) : nullptr;
            if (!proto)
            {
                Error(line.No, Trinity::StringFormat("item {} does not exist", gear.ItemId));
                return gear;
            }
            if (!SlotFits(gear.Slot, InventoryType(proto->GetInventoryType())))
                Error(line.No, Trinity::StringFormat("item {} (inventory type {}) does not fit slot '{}'", gear.ItemId,
                    uint32(proto->GetInventoryType()), fields[0].substr(0, eq)));
            for (int32 bonus : gear.BonusListIDs)
                if (ItemBonusMgr::GetItemBonuses(uint32(bonus)).empty())
                    Error(line.No, Trinity::StringFormat("bonus list {} does not exist", bonus));
            if (gear.Enchant && !sSpellItemEnchantmentStore.LookupEntry(gear.Enchant))
                Error(line.No, Trinity::StringFormat("enchant {} does not exist", gear.Enchant));
            if (gear.Gems.size() > MAX_GEM_SOCKETS)
                Error(line.No, Trinity::StringFormat("{} gems (at most {})", gear.Gems.size(), uint32(MAX_GEM_SOCKETS)));
            for (uint32 gem : gear.Gems)
            {
                ItemTemplate const* gemProto = sObjectMgr->GetItemTemplate(gem);
                if (!gemProto || !gemProto->GetGemProperties())
                    Error(line.No, Trinity::StringFormat("gem {} is not a gem item", gem));
            }
            if (gear.CraftedStats.size() > 2)
                Error(line.No, "crafted_stats takes at most two stats");
            return gear;
        }

        /// A `bags` block: `bag<n>=,id=<item>` containers and `<bag>.<slot>=,id=<item>[,count=n][,bonus_id=a/b][,enchant_id=n][,gem_id=a/b]` items.
        void BagsBlock(Prop const& prop, Props& props)
        {
            std::vector<BotStageBagItem> items;
            std::set<std::pair<uint8, uint8>> places;
            std::map<uint8, uint32> containerSlots;     // bag -> its slots
            for (Line const& line : prop.Nested)
            {
                std::vector<std::string> fields = Words(line.Text, ',');
                size_t const eq = fields.empty() ? std::string::npos : fields[0].find('=');
                if (eq == std::string::npos)
                {
                    Error(line.No, Trinity::StringFormat("'{}' is not a <bag>.<slot>=,id=<item> or bag<n>=,id=<item> line", line.Text));
                    continue;
                }
                std::string const place = Lower(TrimCopy(fields[0].substr(0, eq)));
                BotStageBagItem item;
                if (place.starts_with("bag"))
                {
                    Optional<uint8> n = Trinity::StringTo<uint8>(place.substr(3));
                    if (!n || *n < 1 || *n > 5)
                    {
                        Error(line.No, Trinity::StringFormat("'{}' is not bag1..bag4 or bag5 (the reagent bag)", place));
                        continue;
                    }
                    item.IsContainer = true;
                    item.Bag = *n;
                }
                else
                {
                    std::vector<std::string> parts = Words(place, '.');
                    Optional<uint8> bag = parts.size() == 2 ? Trinity::StringTo<uint8>(parts[0]) : Optional<uint8>();
                    Optional<uint8> slot = parts.size() == 2 ? Trinity::StringTo<uint8>(parts[1]) : Optional<uint8>();
                    if (!bag || !slot || *bag > 5)
                    {
                        Error(line.No, Trinity::StringFormat("'{}' is not <bag>.<slot> (bag 0-5)", place));
                        continue;
                    }
                    item.Bag = *bag;
                    item.Slot = *slot;
                }
                auto numbers = [&](std::string const& value, std::string const& key, auto& out)
                {
                    for (std::string const& part : Words(value, '/'))
                    {
                        Optional<int64> n = Trinity::StringTo<int64>(part);
                        if (!n || *n <= 0)
                        {
                            Error(line.No, Trinity::StringFormat("{}: '{}' is not an id", key, part));
                            return;
                        }
                        out.push_back(typename std::remove_reference_t<decltype(out)>::value_type(*n));
                    }
                };
                for (size_t f = 1; f < fields.size(); ++f)
                {
                    size_t const e = fields[f].find('=');
                    std::string const key = Lower(TrimCopy(fields[f].substr(0, e)));
                    std::string const value = e == std::string::npos ? std::string() : TrimCopy(fields[f].substr(e + 1));
                    if (key == "id")
                        item.ItemId = Trinity::StringTo<uint32>(value).value_or(0);
                    else if (key == "count")
                        item.Count = Trinity::StringTo<uint32>(value).value_or(0);
                    else if (key == "bonus_id")
                        numbers(value, key, item.BonusListIDs);
                    else if (key == "enchant_id")
                        item.Enchant = Trinity::StringTo<uint32>(value).value_or(0);
                    else if (key == "gem_id")
                        numbers(value, key, item.Gems);
                    else
                        Warn(line.No, Trinity::StringFormat("bag item key '{}' ignored", key));
                }
                std::ranges::sort(item.BonusListIDs);
                item.BonusListIDs.erase(std::unique(item.BonusListIDs.begin(), item.BonusListIDs.end()), item.BonusListIDs.end());
                ItemTemplate const* proto = item.ItemId ? sObjectMgr->GetItemTemplate(item.ItemId) : nullptr;
                if (!proto)
                {
                    Error(line.No, Trinity::StringFormat("item {} does not exist", item.ItemId));
                    continue;
                }
                if (item.Count < 1 || item.Count > std::max<uint32>(1, proto->GetMaxStackSize()))
                    Error(line.No, Trinity::StringFormat("count {} of item {} is not 1-{}", item.Count, item.ItemId, std::max<uint32>(1, proto->GetMaxStackSize())));
                for (int32 bonus : item.BonusListIDs)
                    if (ItemBonusMgr::GetItemBonuses(uint32(bonus)).empty())
                        Error(line.No, Trinity::StringFormat("bonus list {} does not exist", bonus));
                if (item.Enchant && !sSpellItemEnchantmentStore.LookupEntry(item.Enchant))
                    Error(line.No, Trinity::StringFormat("enchant {} does not exist", item.Enchant));
                if (item.Gems.size() > MAX_GEM_SOCKETS)
                    Error(line.No, Trinity::StringFormat("{} gems (at most {})", item.Gems.size(), uint32(MAX_GEM_SOCKETS)));
                for (uint32 gem : item.Gems)
                    if (ItemTemplate const* gemProto = sObjectMgr->GetItemTemplate(gem); !gemProto || !gemProto->GetGemProperties())
                        Error(line.No, Trinity::StringFormat("gem {} is not a gem item", gem));
                if (item.IsContainer)
                {
                    if (proto->GetClass() != ITEM_CLASS_CONTAINER || proto->GetContainerSlots() == 0)
                        Error(line.No, Trinity::StringFormat("item {} is not a bag", item.ItemId));
                    else if ((item.Bag == 5) != (proto->GetInventoryType() == INVTYPE_BAG && proto->GetSubClass() == ITEM_SUBCLASS_REAGENT_CONTAINER))
                        Error(line.No, Trinity::StringFormat("item {} {} the reagent bag slot (bag5 takes a reagent bag, bag1-bag4 the others)", item.ItemId,
                            item.Bag == 5 ? "does not fit" : "goes only in"));
                    if (!containerSlots.emplace(item.Bag, proto->GetContainerSlots()).second)
                        Error(line.No, Trinity::StringFormat("bag{} listed twice", uint32(item.Bag)));
                }
                else if (!places.emplace(item.Bag, item.Slot).second)
                    Error(line.No, Trinity::StringFormat("{}.{} listed twice", uint32(item.Bag), uint32(item.Slot)));
                items.push_back(std::move(item));
            }
            for (BotStageBagItem const& item : items)
            {
                if (item.IsContainer)
                    continue;
                uint32 const size = item.Bag == 0 ? uint32(INVENTORY_SLOT_ITEM_END - INVENTORY_SLOT_ITEM_START)
                    : containerSlots.contains(item.Bag) ? containerSlots[item.Bag] : 0;
                if (item.Bag && !containerSlots.contains(item.Bag))
                    Error(prop.No, Trinity::StringFormat("item {} at {}.{}: the block lists no bag{}", item.ItemId, uint32(item.Bag), uint32(item.Slot), uint32(item.Bag)));
                else if (item.Slot >= size)
                    Error(prop.No, Trinity::StringFormat("item {} at {}.{}: the bag has {} slots", item.ItemId, uint32(item.Bag), uint32(item.Slot), size));
            }
            props.Bags = Val<std::vector<BotStageBagItem>>{ std::move(items), prop.No };
        }

        /// A `gear` block's slot lines, or a `simc` block's: its keys go to `props`.
        void Simc(Prop const& prop, Props& props, bool gearOnly)
        {
            std::vector<BotStageGearSlot> gear;
            std::set<uint8> slots;
            for (Line const& line : prop.Nested)
            {
                size_t const eq = line.Text.find('=');
                std::string const key = Lower(TrimCopy(line.Text.substr(0, eq)));
                std::string value = eq == std::string::npos ? std::string() : TrimCopy(line.Text.substr(eq + 1));
                if (value.size() >= 2 && value.front() == '"' && value.back() == '"')
                    value = value.substr(1, value.size() - 2);
                if (SlotByName(key))
                {
                    if (Optional<BotStageGearSlot> slot = SlotLine(line))
                    {
                        if (!slots.insert(slot->Slot).second)
                            Error(line.No, Trinity::StringFormat("slot '{}' listed twice", key));
                        gear.push_back(std::move(*slot));
                    }
                    continue;
                }
                if (gearOnly)
                {
                    Error(line.No, Trinity::StringFormat("'{}' is not a slot line", line.Text));
                    continue;
                }
                if (key == "level")
                {
                    if (Optional<uint32> level = Trinity::StringTo<uint32>(value))
                        props.Level = Val<uint32>{ *level, line.No };
                    else
                        Error(line.No, Trinity::StringFormat("level '{}' is not a number", value));
                }
                else if (key == "race")
                {
                    std::vector<uint8> races = FindRaces(value);
                    if (races.empty())
                        Error(line.No, Trinity::StringFormat("unknown race '{}'", value));
                    else
                        props.Race = Val<uint8>{ races.front(), line.No };
                }
                else if (key == "spec")
                    props.Spec = Val<std::string>{ value, line.No };
                else if (key == "talents")
                    props.Talents = Val<std::string>{ value, line.No };
                else if (Optional<uint8> cls = FindClass(key))
                    props.Class = Val<uint8>{ *cls, line.No };
                // region, server, role, professions, checksum and the rest are not end state.
            }
            // A simc profile without slot lines (a talents-only export) leaves the gear alone; an explicit `gear` block
            // with none would empty every slot, which is never what a file means.
            if (gear.empty() && slots.empty())
            {
                if (gearOnly)
                    Error(prop.No, "a gear block lists no slot lines (use `gear provision ...`, or list the slots)");
                return;
            }
            props.Gear = Val<std::vector<BotStageGearSlot>>{ std::move(gear), prop.No };
            props.Provision.reset();
        }

        void Property(Prop const& prop, Props& props, Props& simc)
        {
            std::vector<std::string> args = Words(prop.Rest);
            if (prop.Key.starts_with(".bots") || prop.Key == "bots")
            {
                std::string text = prop.Key + (prop.Rest.empty() ? "" : " " + prop.Rest);
                if (text[0] == '.')
                    text.erase(0, 1);
                std::vector<std::string> words = Words(text);
                if (words.size() >= 2 && Lower(words[1]) == "stage")
                    Error(prop.No, "a stage file cannot start a stage run");
                props.Escapes.push_back({ text, prop.No });
                return;
            }
            if (prop.Key == "level")
            {
                // A number of any size parses here; the range is checked against the bot's maximum level (Validate).
                Optional<uint32> level = args.size() == 1 ? Trinity::StringTo<uint32>(args[0]) : Optional<uint32>();
                if (!level)
                    Error(prop.No, Trinity::StringFormat("level '{}' is not a number (usage: level <n>)", prop.Rest));
                else
                    props.Level = Val<uint32>{ *level, prop.No };
            }
            else if (prop.Key == "spec")
            {
                if (prop.Rest.empty())
                    Error(prop.No, "usage: spec <name>");
                else
                    props.Spec = Val<std::string>{ prop.Rest, prop.No };
            }
            else if (prop.Key == "talents")
            {
                if (args.size() != 1)
                    Error(prop.No, "usage: talents <export string>");
                else
                    props.Talents = Val<std::string>{ args[0], prop.No };
            }
            else if (prop.Key == "gear")
            {
                if (!args.empty() && Lower(args[0]) == "provision")
                {
                    // `HandleBotsGearProvision`'s arguments: a role, and one context (`mplus` takes a keystone level of 2 or more).
                    bool context = false;
                    for (size_t i = 1; i < args.size(); ++i)
                    {
                        std::string const arg = Lower(args[i]);
                        if (arg == "tank" || arg == "healer" || arg == "dps")
                            continue;
                        if (!context && (arg == "normal" || arg == "heroic" || arg == "mythic" || arg == "raid"))
                            context = true;
                        else if (!context && arg == "mplus" && i + 1 < args.size())
                        {
                            Optional<int32> keystone = Trinity::StringTo<int32>(args[++i]);
                            if (!keystone || *keystone < 2)
                                Error(prop.No, Trinity::StringFormat("gear provision: mplus takes a keystone level of 2 or more, not '{}'", args[i]));
                            context = true;
                        }
                        else
                            Error(prop.No, Trinity::StringFormat("gear provision: '{}' is not tank|healer|dps or one of normal|heroic|mythic|mplus <n>|raid", args[i]));
                    }
                    props.Provision = Val<std::string>{ prop.Rest, prop.No };
                    props.Gear.reset();
                }
                else if (!args.empty())
                    Error(prop.No, "usage: gear provision [...] | gear + nested slot lines");
                else
                    Simc(prop, props, true);
            }
            else if (prop.Key == "simc")
                Simc(prop, simc, false);
            else if (prop.Key == "goal")
            {
                if (args.size() != 1 || !ParseBotGoal(args[0]))
                    Error(prop.No, Trinity::StringFormat("unknown goal '{}'", prop.Rest));
                else
                    props.Goal = Val<std::string>{ args[0], prop.No };
            }
            else if (prop.Key == "finder_role")
            {
                // The role the bot queues as in the finder, apart from its specialization (checked against the
                // class in `Validate`).
                std::string const role = args.size() == 1 ? Lower(args[0]) : std::string();
                if (role == "tank")
                    props.FinderRole = Val<uint8>{ uint8(lfg::PLAYER_ROLE_TANK), prop.No };
                else if (role == "healer")
                    props.FinderRole = Val<uint8>{ uint8(lfg::PLAYER_ROLE_HEALER), prop.No };
                else if (role == "dps")
                    props.FinderRole = Val<uint8>{ uint8(lfg::PLAYER_ROLE_DAMAGE), prop.No };
                else
                    Error(prop.No, Trinity::StringFormat("finder_role '{}' is not tank|healer|dps (usage: finder_role tank|healer|dps)", prop.Rest));
            }
            else if (prop.Key == "chromietime")
            {
                if (args.size() != 1)
                    Error(prop.No, "usage: chromietime <timeline|off>");
                else if (Lower(args[0]) != "off" && !Player::ResolveChromieTimeExpansion(args[0]))
                    Error(prop.No, Trinity::StringFormat("chromietime '{}' is not a timeline record id or era keyword of this client's records (`.chromietime list`), nor off", args[0]));
                else
                    props.ChromieTime = Val<std::string>{ args[0], prop.No };
            }
            else if (prop.Key == "at")
                At(prop, args, props);
            else if (prop.Key == "quests")
            {
                if (args.empty() || Lower(args[0]) != "rewarded" || args.size() < 2)
                {
                    Error(prop.No, "usage: quests rewarded <id>...");
                    return;
                }
                for (size_t i = 1; i < args.size(); ++i)
                {
                    QuestReq req;
                    req.Line = prop.No;
                    req.State = QuestReq::Rewarded;
                    req.QuestId = Trinity::StringTo<uint32>(args[i]).value_or(0);
                    if (!sObjectMgr->GetQuestTemplate(req.QuestId))
                        Error(prop.No, Trinity::StringFormat("quest '{}' does not exist", args[i]));
                    props.Quests.push_back(req);
                }
            }
            else if (prop.Key == "quest")
                Quest(prop, args, props);
            else if (prop.Key == "bags")
            {
                if (!args.empty())
                    Error(prop.No, "usage: bags + nested <bag>.<slot>=,id=<item> lines");
                else
                    BagsBlock(prop, props);
            }
            else if (prop.Key == "money")
            {
                Optional<uint64> money = args.size() == 1 ? Trinity::StringTo<uint64>(args[0]) : Optional<uint64>();
                if (!money || *money > MAX_MONEY_AMOUNT)
                    Error(prop.No, Trinity::StringFormat("money '{}' is not a copper amount 0-{}", prop.Rest, uint64(MAX_MONEY_AMOUNT)));
                else
                    props.Money = Val<uint64>{ *money, prop.No };
            }
            else if (prop.Key == "keystone")
            {
                // keystone <MapChallengeMode id | dungeon map id> <level>
                Optional<uint32> id = args.size() == 2 ? Trinity::StringTo<uint32>(args[0]) : Optional<uint32>();
                Optional<uint32> level = args.size() == 2 ? Trinity::StringTo<uint32>(args[1]) : Optional<uint32>();
                MapChallengeModeEntry const* challengeMode = id ? sMapChallengeModeStore.LookupEntry(*id) : nullptr;
                if (id && !challengeMode)
                    for (MapChallengeModeEntry const* entry : sMapChallengeModeStore)
                        if (uint32(entry->MapID) == *id)
                            challengeMode = entry;
                if (!id || !level)
                    Error(prop.No, "usage: keystone <mapChallengeModeId|mapId> <level>");
                else if (!challengeMode)
                    Error(prop.No, Trinity::StringFormat("keystone: {} is neither a MapChallengeMode id nor the map of one", *id));
                else if (*level < 2 || *level > 99)
                    Error(prop.No, Trinity::StringFormat("keystone level {} is out of range (2-99)", *level));
                else
                    props.Keystone = Val<std::pair<uint32, uint32>>{ { challengeMode->ID, *level }, prop.No };
            }
            else if (prop.Key == "reputation")
            {
                Optional<uint32> id = args.size() == 2 ? Trinity::StringTo<uint32>(args[0]) : Optional<uint32>();
                Optional<int64> standing = args.size() == 2 ? Trinity::StringTo<int64>(args[1]) : Optional<int64>();
                FactionEntry const* faction = id ? sFactionStore.LookupEntry(*id) : nullptr;
                if (!id || !standing)
                    Error(prop.No, "usage: reputation <factionId> <standing>");
                else if (!faction || faction->ReputationIndex < 0)
                    Error(prop.No, Trinity::StringFormat("faction {} is not a Faction with a reputation", args[0]));
                else if (*standing < -42000 - 1000000 || *standing > 1000000)
                    Error(prop.No, Trinity::StringFormat("standing {} is out of range", *standing));
                else if (!props.Reputations.emplace(*id, Val<int64>{ *standing, prop.No }).second)
                    Error(prop.No, Trinity::StringFormat("faction {} is named twice in one block", *id));
            }
            else if (prop.Key == "currency")
            {
                Optional<uint32> id = args.size() == 2 ? Trinity::StringTo<uint32>(args[0]) : Optional<uint32>();
                Optional<int64> amount = args.size() == 2 ? Trinity::StringTo<int64>(args[1]) : Optional<int64>();
                CurrencyTypesEntry const* currency = id ? sCurrencyTypesStore.LookupEntry(*id) : nullptr;
                if (!id || !amount || *amount < 0)
                    Error(prop.No, "usage: currency <currencyId> <amount>");
                else if (!currency)
                    Error(prop.No, Trinity::StringFormat("currency {} is not a CurrencyTypes record", args[0]));
                else if (currency->MaxQty && *amount > int64(currency->MaxQty))
                    Error(prop.No, Trinity::StringFormat("currency {}: {} is over its maximum {}", *id, *amount, currency->MaxQty));
                else if (!props.Currencies.emplace(*id, Val<int64>{ *amount, prop.No }).second)
                    Error(prop.No, Trinity::StringFormat("currency {} is named twice in one block", *id));
            }
            else if (prop.Key == "skill")
            {
                std::vector<std::string> parts = args.size() == 2 ? Words(args[1], '/') : std::vector<std::string>();
                Optional<uint32> id = args.size() == 2 ? Trinity::StringTo<uint32>(args[0]) : Optional<uint32>();
                Optional<uint32> value = parts.size() == 2 ? Trinity::StringTo<uint32>(parts[0]) : Optional<uint32>();
                Optional<uint32> max = parts.size() == 2 ? Trinity::StringTo<uint32>(parts[1]) : Optional<uint32>();
                if (!id || !value || !max)
                    Error(prop.No, "usage: skill <skillLineId> <value>/<max>");
                else if (!sSkillLineStore.LookupEntry(*id))
                    Error(prop.No, Trinity::StringFormat("skill line {} does not exist", *id));
                else if (*value < 1 || *value > *max || *max > 0xFFFF)
                    Error(prop.No, Trinity::StringFormat("skill {}: {}/{} is not 1 <= value <= max", *id, *value, *max));
                else if (!props.Skills.emplace(*id, Val<std::pair<uint32, uint32>>{ { *value, *max }, prop.No }).second)
                    Error(prop.No, Trinity::StringFormat("skill {} is named twice in one block", *id));
            }
            else if (prop.Key == "runes")
            {
                // runes <spellId>... | none: the Omnium Folio runes the bot carries, one per Folio tier.
                std::vector<uint32> runes;
                std::set<uint32> tiers;
                if (args.empty())
                    Error(prop.No, "usage: runes <spellId>... | none");
                else if (!(args.size() == 1 && args[0] == "none"))
                    for (std::string const& arg : args)
                    {
                        uint32 const id = Trinity::StringTo<uint32>(arg).value_or(0);
                        uint32 const tier = BotOmniumFolio::TierOf(id);
                        if (!tier)
                            Error(prop.No, Trinity::StringFormat("'{}' is not an Omnium Folio rune", arg));
                        else if (!tiers.insert(tier).second)
                            Error(prop.No, Trinity::StringFormat("rune {}: Folio tier {} is named twice", id, tier));
                        else
                            runes.push_back(id);
                    }
                props.Runes = Val<std::vector<uint32>>{ runes, prop.No };
            }
            else if (prop.Key == "spells")
            {
                if (args.empty())
                    Error(prop.No, "usage: spells <spellId>...");
                for (std::string const& arg : args)
                {
                    Optional<uint32> id = Trinity::StringTo<uint32>(arg);
                    if (!id || !sSpellMgr->GetSpellInfo(*id, DIFFICULTY_NONE))
                        Error(prop.No, Trinity::StringFormat("spell '{}' does not exist", arg));
                    else
                        props.Spells[*id] = prop.No;
                }
            }
            else if (prop.Key == "route")
            {
                // route "<guide key>" step <n>: the key is quoted (it holds spaces and backslashes).
                size_t const open = prop.Rest.find('"');
                size_t const close = open == std::string::npos ? std::string::npos : prop.Rest.find('"', open + 1);
                std::vector<std::string> tail = close == std::string::npos ? std::vector<std::string>() : Words(prop.Rest.substr(close + 1));
                Optional<uint32> step = tail.size() == 2 && Lower(tail[0]) == "step" ? Trinity::StringTo<uint32>(tail[1]) : Optional<uint32>();
                if (open != 0 || close == std::string::npos || close == open + 1 || !step)
                    Error(prop.No, "usage: route \"<guide key>\" step <n>");
                else
                    props.Route = Val<std::pair<std::string, uint32>>{ { prop.Rest.substr(open + 1, close - open - 1), *step }, prop.No };
            }
            else
                Error(prop.No, Trinity::StringFormat("unknown property '{}'", prop.Key));
        }

        void At(Prop const& prop, std::vector<std::string> const& args, Props& props)
        {
            if (args.empty())
            {
                Error(prop.No, "usage: at <game_tele> | <map> <x> <y> <z> [<o>] | quest <id> | creature <entry>");
                return;
            }
            std::string const first = Lower(args[0]);
            if ((first == "quest" || first == "creature") && args.size() == 2)
            {
                uint32 const id = Trinity::StringTo<uint32>(args[1]).value_or(0);
                if (first == "quest" ? !sObjectMgr->GetQuestTemplate(id) : !sObjectMgr->GetCreatureTemplate(id))
                    Error(prop.No, Trinity::StringFormat("{} {} does not exist", first, args[1]));
                props.At = Val<std::vector<std::string>>{ { first, args[1] }, prop.No };
                return;
            }
            if (args.size() >= 4 && args.size() <= 5)
            {
                Optional<uint32> map = Trinity::StringTo<uint32>(args[0]);
                bool numbers = map.has_value();
                for (size_t i = 1; i < args.size(); ++i)
                    numbers = numbers && Trinity::StringTo<float>(args[i]).has_value();
                if (!numbers || !sMapStore.LookupEntry(*map))
                {
                    Error(prop.No, Trinity::StringFormat("'{}' is not <map> <x> <y> <z> [<o>]", prop.Rest));
                    return;
                }
                if (!MapManager::IsValidMapCoord(*map, *Trinity::StringTo<float>(args[1]), *Trinity::StringTo<float>(args[2]), *Trinity::StringTo<float>(args[3])))
                {
                    Error(prop.No, Trinity::StringFormat("'{}': the coordinates are not valid on map {} (MapManager::IsValidMapCoord)", prop.Rest, *map));
                    return;
                }
                std::vector<std::string> at = { args[1], args[2], args[3], args[0] };
                if (args.size() == 5)
                    at.push_back(args[4]);
                props.At = Val<std::vector<std::string>>{ at, prop.No };
                return;
            }
            if (args.size() != 1 || !sObjectMgr->GetGameTele(args[0]))
            {
                Error(prop.No, Trinity::StringFormat("no game_tele '{}'", prop.Rest));
                return;
            }
            props.At = Val<std::vector<std::string>>{ { args[0] }, prop.No };
        }

        void Quest(Prop const& prop, std::vector<std::string> const& args, Props& props)
        {
            QuestReq req;
            req.Line = prop.No;
            req.QuestId = args.empty() ? 0 : Trinity::StringTo<uint32>(args[0]).value_or(0);
            ::Quest const* quest = sObjectMgr->GetQuestTemplate(req.QuestId);
            if (!quest)
            {
                Error(prop.No, Trinity::StringFormat("quest '{}' does not exist", args.empty() ? "" : args[0]));
                return;
            }
            std::string const state = args.size() > 1 ? Lower(args[1]) : "";
            if (state == "complete" && args.size() == 2)
                req.State = QuestReq::Complete;
            else if (state == "held")
            {
                req.State = QuestReq::Held;
                std::vector<QuestObjective const*> objectives;
                for (QuestObjective const& obj : quest->Objectives)
                    objectives.push_back(&obj);
                std::ranges::sort(objectives, {}, &QuestObjective::StorageIndex);
                for (size_t i = 2; i < args.size(); ++i)
                {
                    std::vector<std::string> parts = Words(args[i], '/');
                    Optional<uint32> n = parts.empty() ? Optional<uint32>() : Trinity::StringTo<uint32>(parts[0]);
                    size_t const index = i - 2;
                    if (!n || parts.size() > 2)
                    {
                        Error(prop.No, Trinity::StringFormat("'{}' is not <n>/<max>", args[i]));
                        continue;
                    }
                    if (index >= objectives.size())
                    {
                        Error(prop.No, Trinity::StringFormat("quest {} has {} objective(s); count {} has none", req.QuestId, objectives.size(), index + 1));
                        continue;
                    }
                    if (*n > uint32(std::max<int32>(objectives[index]->Amount, 0)))
                        Error(prop.No, Trinity::StringFormat("objective {} of quest {} counts to {}, not {}", index + 1, req.QuestId,
                            objectives[index]->Amount, *n));
                    if (parts.size() == 2 && Trinity::StringTo<uint32>(parts[1]) != uint32(objectives[index]->Amount))
                        Warn(prop.No, Trinity::StringFormat("objective {} of quest {} counts to {}, the file says {}", index + 1, req.QuestId,
                            objectives[index]->Amount, parts[1]));
                    req.Counts.push_back(*n);
                }
            }
            else
            {
                Error(prop.No, "usage: quest <id> held [<n>/<max> ...] | quest <id> complete");
                return;
            }
            props.Quests.push_back(req);
        }

        /// A block's property lines; with `simcOut` the simc block's keys stay apart (they rank below the header).
        Props Layer(std::vector<Prop> const& list, Props* simcOut)
        {
            Props props, simc;
            for (Prop const& prop : list)
                Property(prop, props, simc);
            // One block names a quest once: two states of it in one layer have no order to settle them.
            std::map<uint32, uint32> questLines;
            for (QuestReq const& req : props.Quests)
                if (auto [itr, added] = questLines.emplace(req.QuestId, req.Line); !added)
                    Error(req.Line, Trinity::StringFormat("quest {} is named twice in one block (L{} and L{})", req.QuestId, Where(itr->second), Where(req.Line)));
            if (simcOut)
            {
                *simcOut = simc;
                return props;
            }
            simc.Merge(props);
            return simc;
        }

        /// Header words: race, gender, class, a spec of that class, a level; the spec is left by name.
        Props Header(uint32 line, std::vector<std::string> const& words, std::string& fromTemplate)
        {
            Props props;
            for (size_t i = 0; i < words.size(); ++i)
            {
                std::string const& word = words[i];
                if (Lower(word) == "from")
                {
                    if (i + 1 >= words.size())
                        Error(line, "'from' names no template");
                    else
                        fromTemplate = words[++i];
                    continue;
                }
                if (Lower(word) == "alliance" || Lower(word) == "horde")
                    props.Faction = Val<uint8>{ uint8(Lower(word) == "alliance" ? TEAM_ALLIANCE : TEAM_HORDE), line };
                else if (Optional<uint32> level = Trinity::StringTo<uint32>(word))
                    props.Level = Val<uint32>{ *level, line };
                else if (Optional<uint8> gender = FindGender(word))
                    props.Gender = Val<uint8>{ *gender, line };
                else if (Optional<uint8> cls = FindClass(word))
                    props.Class = Val<uint8>{ *cls, line };
                else if (std::vector<uint8> races = FindRaces(word); !races.empty())
                    props.Race = Val<uint8>{ races.front(), line };
                else if (IsSpecName(word))
                    props.Spec = Val<std::string>{ word, line };
                else
                    Error(line, Trinity::StringFormat("'{}' is not a race, gender, class, spec or level", word));
            }
            return props;
        }

        static std::string BotsCommand(std::string const& verb, std::string const& name, std::string const& rest)
        {
            return Trinity::StringFormat("bots {} {}{}{}", verb, name, rest.empty() ? "" : " ", rest);
        }

        void Emit(BotStagePlan& plan, std::string const& name, uint32 blockLine, Props const& final)
        {
            BotStageBot bot;
            bot.Name = name;

            auto action = [&](BotStageAction::Kind kind, uint32 line, std::string const& what) -> BotStageAction&
            {
                BotStageAction& a = plan.Actions.emplace_back();
                a.Type = kind;
                a.LineNo = line;
                a.Lane = name;
                a.Text = Trinity::StringFormat("{} {}", name, what);
                return a;
            };
            auto command = [&](uint32 line, std::string const& verb, std::string const& rest)
            {
                BotStageAction& a = action(BotStageAction::Kind::Command, line, verb + (rest.empty() ? "" : " " + rest));
                a.Command = BotsCommand(verb, name, rest);
                a.Verb = verb;
            };

            uint8 const race = final.Race->Value, cls = final.Class->Value;
            uint8 const gender = final.Gender ? final.Gender->Value : uint8(GENDER_MALE);
            bot.Faction = Trinity::StringFormat("{}{}", TeamName(Player::TeamIdForRace(race)),
                !final.Faction && RaceForms(race).size() > 1 ? Trinity::StringFormat(" (race {}, the default form; alliance or horde picks one)", uint32(race)) : std::string());
            Teams[name] = uint8(Player::TeamIdForRace(race));
            BotStageAction& create = action(BotStageAction::Kind::Create, blockLine, Trinity::StringFormat("create {} {} {}", uint32(race), uint32(cls), uint32(gender)));
            create.Verb = "create";
            create.Race = race;
            create.Class = cls;
            create.Gender = gender;

            BotStageAction& login = action(BotStageAction::Kind::Login, blockLine, "login");
            login.Verb = "login";
            login.Command = BotsCommand("login", name, "");

            // The seat role first: the finder's queued-role respec (`BotLfgMgr::ApplyQueuedRoleSpec`) leaves a bot with a
            // staged role alone, so a bot restaged while the finder still holds its last run's seat keeps the spec line's
            // specialization instead of being respecced to that seat's role before its talents apply.
            if (final.FinderRole)
            {
                BotStageAction& a = action(BotStageAction::Kind::State, final.FinderRole->Line, "finder_role " + lfg::GetRolesString(final.FinderRole->Value));
                a.Verb = "finder_role";
                a.Ids = { uint32(final.FinderRole->Value) };
            }

            if (final.Level)
                command(final.Level->Line, "level", std::to_string(final.Level->Value));

            uint32 specId = 0;
            if (final.Spec)
            {
                specId = *FindSpec(final.Spec->Value, cls);
                command(final.Spec->Line, "spec", std::to_string(specId));
            }
            if (final.Talents)
            {
                BotStageAction& a = action(BotStageAction::Kind::Talents, final.Talents->Line, "talents");
                a.Verb = "talents";
                a.Talents = final.Talents->Value;
                a.Spec = specId;
                bot.Talents = a.Talents;
            }
            if (final.Gear)
            {
                BotStageAction& a = action(BotStageAction::Kind::Gear, final.Gear->Line, Trinity::StringFormat("gear {} slots", final.Gear->Value.size()));
                a.Verb = "gear";
                a.Gear = final.Gear->Value;
                bot.GearSlots = uint32(a.Gear.size());
            }
            else if (final.Provision)
                command(final.Provision->Line, "gear", final.Provision->Value);

            auto state = [&](uint32 line, std::string const& verb, std::string const& what) -> BotStageAction&
            {
                BotStageAction& a = action(BotStageAction::Kind::State, line, what);
                a.Verb = verb;
                return a;
            };

            // The rewarded quests first (the held ones' prerequisites): the rewarded flag, as a saved character holds it.
            {
                std::vector<uint32> rewarded;
                uint32 line = 0;
                for (QuestReq const& req : final.Quests)
                    if (req.State == QuestReq::Rewarded)
                    {
                        rewarded.push_back(req.QuestId);
                        line = line ? line : req.Line;
                    }
                if (!rewarded.empty())
                {
                    BotStageAction& a = state(line, "rewarded", Trinity::StringFormat("quests rewarded ({})", rewarded.size()));
                    a.Ids = std::move(rewarded);
                    bot.QuestsRewarded = uint32(a.Ids.size());
                }
            }
            for (QuestReq const& req : final.Quests)
            {
                ::Quest const* quest = sObjectMgr->GetQuestTemplate(req.QuestId);
                std::string const id = std::to_string(req.QuestId);
                if (req.State == QuestReq::Rewarded)
                    continue;
                BotStageAction& a = action(BotStageAction::Kind::Commands, req.Line,
                    "quest " + id + (req.State == QuestReq::Complete ? " complete" : " held"));
                a.Verb = "quest";
                a.Commands.push_back(BotsCommand("quest", name, "add " + id));
                if (req.State == QuestReq::Complete)
                    a.Commands.push_back(BotsCommand("quest", name, "complete " + id));
                else if (quest)
                {
                    std::vector<QuestObjective const*> objectives;
                    for (QuestObjective const& obj : quest->Objectives)
                        objectives.push_back(&obj);
                    std::ranges::sort(objectives, {}, &QuestObjective::StorageIndex);
                    // The counts are in StorageIndex order; they are set in the quest's objective order, because
                    // the credit path refuses an objective whose preceding sequenced objective is not complete yet.
                    for (QuestObjective const& obj : quest->Objectives)
                    {
                        size_t const i = size_t(std::ranges::find(objectives, &obj) - objectives.begin());
                        if (i < req.Counts.size())
                            a.Commands.push_back(BotsCommand("quest", name, Trinity::StringFormat("objective {} {}", obj.ID, req.Counts[i])));
                    }
                }
                ++bot.QuestsHeld;
            }

            // The saved character state: learned spells before the skills (a profession spell teaches its skill at 1), the
            // bags after the quests (a quest gives its items) and the money last.
            if (!final.Spells.empty())
            {
                BotStageAction& a = state(final.Spells.begin()->second, "spells", Trinity::StringFormat("spells ({})", final.Spells.size()));
                for (auto const& [id, line] : final.Spells)
                    a.Ids.push_back(id);
            }
            if (final.Runes)
            {
                BotStageAction& a = state(final.Runes->Line, "runes", Trinity::StringFormat("runes ({})", final.Runes->Value.size()));
                a.Ids = final.Runes->Value;
            }
            if (!final.Skills.empty())
            {
                BotStageAction& a = state(final.Skills.begin()->second.Line, "skills", Trinity::StringFormat("skills ({})", final.Skills.size()));
                for (auto const& [id, v] : final.Skills)
                    a.Skills.push_back({ id, v.Value.first, v.Value.second });
            }
            if (!final.Reputations.empty())
            {
                BotStageAction& a = state(final.Reputations.begin()->second.Line, "reputation", Trinity::StringFormat("reputation ({})", final.Reputations.size()));
                for (auto const& [id, v] : final.Reputations)
                    a.Pairs.emplace_back(id, v.Value);
            }
            if (!final.Currencies.empty())
            {
                BotStageAction& a = state(final.Currencies.begin()->second.Line, "currency", Trinity::StringFormat("currency ({})", final.Currencies.size()));
                for (auto const& [id, v] : final.Currencies)
                    a.Pairs.emplace_back(id, v.Value);
            }
            if (final.Bags)
            {
                BotStageAction& a = state(final.Bags->Line, "bags", Trinity::StringFormat("bags ({} lines)", final.Bags->Value.size()));
                a.Bags = final.Bags->Value;
            }
            if (final.Keystone)
            {
                BotStageAction& a = state(final.Keystone->Line, "keystone", Trinity::StringFormat("keystone {} +{}",
                    final.Keystone->Value.first, final.Keystone->Value.second));
                a.Ids = { final.Keystone->Value.first, final.Keystone->Value.second };
            }
            if (final.Money)
            {
                BotStageAction& a = state(final.Money->Line, "money", Trinity::StringFormat("money {}", final.Money->Value));
                a.Money = final.Money->Value;
            }

            if (final.ChromieTime)
                command(final.ChromieTime->Line, "chromietime", final.ChromieTime->Value);
            if (final.At)
            {
                std::string rest;
                for (size_t i = 0; i < final.At->Value.size() && i < 4; ++i)
                    rest += (rest.empty() ? "" : " ") + final.At->Value[i];
                command(final.At->Line, "teleport", rest);
                bot.At = rest;
                if (final.At->Value.size() == 5)
                {
                    BotStageAction& a = state(final.At->Line, "facing", "facing " + final.At->Value[4]);
                    a.Orientation = Trinity::StringTo<float>(final.At->Value[4]).value_or(0.0f);
                }
            }
            if (final.Goal && !final.Route)
                command(final.Goal->Line, "goal", final.Goal->Value);
            if (final.Route)
            {
                std::string const route = Trinity::StringFormat("route \"{}\" step {}", final.Route->Value.first, final.Route->Value.second);
                std::string const stage = BotsCommand("guide", "stage " + name, Trinity::StringFormat("{} {}", final.Route->Value.second, final.Route->Value.first));
                if (final.Goal)
                {
                    // One action: a bot update between the goal and the stage would select a guide of its own, which
                    // abandons the held quests that guide does not name.
                    BotStageAction& a = action(BotStageAction::Kind::Commands, final.Route->Line,
                        Trinity::StringFormat("goal {}, {}", final.Goal->Value, route));
                    a.Commands = { BotsCommand("goal", name, final.Goal->Value), stage };
                    a.Verb = "route";
                }
                else
                {
                    BotStageAction& a = action(BotStageAction::Kind::Command, final.Route->Line, route);
                    a.Command = stage;
                    a.Verb = "route";
                }
            }
            for (Val<std::string> const& escape : final.Escapes)
            {
                BotStageAction& a = action(BotStageAction::Kind::Command, escape.Line, "." + escape.Value);
                a.Command = escape.Value;
                std::vector<std::string> words = Words(escape.Value);
                a.Verb = words.size() > 1 ? Lower(words[1]) : "";
            }
            plan.Bots.push_back(std::move(bot));
        }

        void Validate(std::string const& name, uint32 line, Props& final)
        {
            if (!final.Race || !final.Class)
            {
                Error(line, Trinity::StringFormat("bot '{}' has no {}", name, !final.Race ? "race" : "class"));
                return;
            }
            // `alliance`/`horde` picks the race's form of that faction; without it the first form stands (named in the summary).
            if (final.Faction && Player::TeamIdForRace(final.Race->Value) != final.Faction->Value)
            {
                std::vector<uint8> forms = RaceForms(final.Race->Value);
                auto form = std::ranges::find_if(forms, [&](uint8 r) { return Player::TeamIdForRace(r) == final.Faction->Value; });
                if (form == forms.end())
                {
                    Error(final.Faction->Line, Trinity::StringFormat("bot '{}': race {} has no {} form", name, uint32(final.Race->Value), TeamName(final.Faction->Value)));
                    return;
                }
                final.Race->Value = *form;
            }
            if (!final.Faction && RaceForms(final.Race->Value).size() > 1)
                Warn(final.Race->Line, Trinity::StringFormat("bot '{}': race {} has a form per faction; {} (race {}) is taken - write alliance or horde to pick",
                    name, uint32(final.Race->Value), TeamName(Player::TeamIdForRace(final.Race->Value)), uint32(final.Race->Value)));
            if (!sObjectMgr->GetPlayerInfo(final.Race->Value, final.Class->Value))
                Error(final.Class->Line, Trinity::StringFormat("bot '{}': race {} cannot be class {}", name, uint32(final.Race->Value), uint32(final.Class->Value)));
            if (final.Level && (final.Level->Value < 1 || final.Level->Value > sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL)))
                Error(final.Level->Line, Trinity::StringFormat("bot '{}': level {} is out of range 1-{}", name, uint32(final.Level->Value),
                    sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL)));
            Optional<uint32> spec;
            if (final.Spec)
            {
                spec = FindSpec(final.Spec->Value, final.Class->Value);
                if (!spec)
                    Error(final.Spec->Line, Trinity::StringFormat("bot '{}': '{}' is not a spec of class {}", name, final.Spec->Value, uint32(final.Class->Value)));
            }
            if (final.Talents)
            {
                if (!spec)
                    Error(final.Talents->Line, Trinity::StringFormat("bot '{}': talents need a spec", name));
                else if (std::string why = sBotTalentMgr->CheckExportString(final.Talents->Value, *spec); !why.empty())
                    Error(final.Talents->Line, Trinity::StringFormat("bot '{}': the talent string does not decode for spec {}: {}", name, *spec, why));
            }
            if (final.Gear)
                ValidateGear(name, final, spec);
            if (final.FinderRole && !(BotLfgMgr::ClassFinderRoles(final.Class->Value) & final.FinderRole->Value))
                Error(final.FinderRole->Line, Trinity::StringFormat("bot '{}': class {} cannot queue as {} (it has no {} specialization)", name,
                    uint32(final.Class->Value), lfg::GetRolesString(final.FinderRole->Value), lfg::GetRolesString(final.FinderRole->Value)));
            for (auto const& [skill, v] : final.Skills)
                if (!sDB2Manager.GetSkillRaceClassInfo(skill, final.Race->Value, final.Class->Value))
                    Error(v.Line, Trinity::StringFormat("bot '{}': skill {} has no SkillRaceClassInfo for race {} class {}", name, skill,
                        uint32(final.Race->Value), uint32(final.Class->Value)));
            if (final.Route)
            {
                uint8 const faction = Player::TeamIdForRace(final.Race->Value) == TEAM_ALLIANCE ? 1 : 2;
                BotGuideRoute const* route = sBotGuideMgr->GetRouteByKey(final.Route->Value.first, faction);
                if (!route || route->Steps.empty())
                    Error(final.Route->Line, Trinity::StringFormat("bot '{}': no guide route '{}' (bot_guide_step) for the {} faction", name,
                        final.Route->Value.first, TeamName(Player::TeamIdForRace(final.Race->Value))));
                else if (std::ranges::none_of(route->Steps, [&](BotGuideStep const& step) { return step.Order == final.Route->Value.second; }))
                    Error(final.Route->Line, Trinity::StringFormat("bot '{}': route '{}' has no step_order {}", name, final.Route->Value.first,
                        final.Route->Value.second));
            }
        }

        /// The equipped set as `Player::CanEquipItem` and `Player::CanUseItem` would take it, slot by slot and as a set.
        void ValidateGear(std::string const& name, Props const& final, Optional<uint32> spec)
        {
            uint8 const race = final.Race->Value, cls = final.Class->Value;
            uint32 const line = final.Gear->Line;
            auto fail = [&](BotStageGearSlot const& slot, std::string const& why)
            {
                Error(line, Trinity::StringFormat("bot '{}': slot {} item {}: {}", name, SlotName(slot.Slot), slot.ItemId, why));
            };

            std::map<uint8, BotStageGearSlot const*> bySlot;
            std::map<uint8, ItemTemplate const*> protos;
            for (BotStageGearSlot const& slot : final.Gear->Value)
                if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(slot.ItemId))
                {
                    bySlot[slot.Slot] = &slot;
                    protos[slot.Slot] = proto;
                }

            bool const dualWield = CanDualWield(race, cls, spec);
            std::map<uint32, std::pair<uint32, std::string>> limitCounts;   // equip limit category -> (count, items)
            auto countLimit = [&](uint32 category, uint32 itemId)
            {
                if (!category)
                    return;
                ItemLimitCategoryEntry const* limit = sItemLimitCategoryStore.LookupEntry(category);
                if (!limit || limit->Flags != ITEM_LIMIT_CATEGORY_MODE_EQUIP)
                    return;
                auto& [count, items] = limitCounts[category];
                ++count;
                items += (items.empty() ? "" : ",") + std::to_string(itemId);
            };

            for (auto const& [slotId, proto] : protos)
            {
                BotStageGearSlot const& slot = *bySlot[slotId];
                InventoryType const type = InventoryType(proto->GetInventoryType());

                int32 const allowed = proto->GetAllowableClass();
                if (allowed != 0 && allowed != -1 && !(allowed & (1 << (cls - 1))))
                    fail(slot, Trinity::StringFormat("class {} is not among the item's allowable classes", uint32(cls)));
                // `Player::CanUseItem`'s other refusals: an internal item, an item of the other faction, a level or a reputation the
                // bot will not have (its file's level and reputation lines, over the race and class's base reputation).
                TeamId const team = Player::TeamIdForRace(race);
                bool const otherFaction = (proto->HasFlag(ITEM_FLAG2_FACTION_HORDE) && team != TEAM_HORDE) || (proto->HasFlag(ITEM_FLAG2_FACTION_ALLIANCE) && team != TEAM_ALLIANCE);
                if (proto->HasFlag(ITEM_FLAG2_INTERNAL_ITEM))
                    fail(slot, "an internal item (EQUIP_ERR_CANT_EQUIP_EVER)");
                else if (otherFaction)
                    fail(slot, Trinity::StringFormat("a {} item and race {} is {} (EQUIP_ERR_CANT_EQUIP_EVER)",
                        proto->HasFlag(ITEM_FLAG2_FACTION_HORDE) ? "Horde" : "Alliance", uint32(race), TeamName(team)));
                if (proto->GetBaseRequiredLevel() > int32(final.Level ? final.Level->Value : 1))
                    fail(slot, Trinity::StringFormat("required level {} and the bot is level {} (EQUIP_ERR_CANT_EQUIP_LEVEL_I)", proto->GetBaseRequiredLevel(),
                        final.Level ? final.Level->Value : 1));
                if (uint32 const factionId = proto->GetRequiredReputationFaction())
                    if (FactionEntry const* faction = sFactionStore.LookupEntry(factionId))
                    {
                        auto listed = final.Reputations.find(factionId);
                        int32 const standing = ReputationMgr::GetBaseReputation(faction, race, cls) + (listed != final.Reputations.end() ? int32(listed->second.Value) : 0);
                        if (uint32(ReputationMgr::ReputationToRank(faction, standing)) < proto->GetRequiredReputationRank())
                            fail(slot, Trinity::StringFormat("needs reputation rank {} with faction {} and the bot's is {} (EQUIP_ERR_CANT_EQUIP_REPUTATION; a `reputation {} <standing>` line gives it)",
                                proto->GetRequiredReputationRank(), factionId, uint32(ReputationMgr::ReputationToRank(faction, standing)), factionId));
                    }

                // `Player::CanUseItem`'s EQUIP_ERR_CANT_EQUIP_EVER: a race the item's race mask leaves out (a faction tabard).
                if (!otherFaction && !proto->GetAllowableRace().HasRace(race))
                {
                    std::string races;
                    for (ChrRacesEntry const* entry : sChrRacesStore)
                        if (entry->ID < 256 && sObjectMgr->GetPlayerInfo(uint8(entry->ID), cls) && proto->GetAllowableRace().HasRace(uint8(entry->ID)))
                            races += Trinity::StringFormat("{}{} ({})", races.empty() ? "" : ", ", entry->ID, Key(entry->Name[LOCALE_enUS]));
                    fail(slot, Trinity::StringFormat("race {} is not among the item's allowable races (EQUIP_ERR_CANT_EQUIP_EVER); class {} races it allows: {}",
                        uint32(race), uint32(cls), races.empty() ? std::string("none") : races));
                }

                // `Player::CanUseItem`: an armor or weapon skill (`ItemTemplate::GetSkill`: cloth, leather, mail, plate, a weapon
                // type) the race and class never have is EQUIP_ERR_PROFICIENCY_NEEDED. A lighter armor type than the class's own is
                // one of its skills (a monk wears cloth).
                if (proto->GetClass() == ITEM_CLASS_WEAPON || proto->GetClass() == ITEM_CLASS_ARMOR)
                    if (uint32 const skill = proto->GetSkill(); skill && !sDB2Manager.GetSkillRaceClassInfo(skill, race, cls))
                        fail(slot, Trinity::StringFormat("{} subclass {} needs skill {}, which race {} class {} never has",
                            proto->GetClass() == ITEM_CLASS_WEAPON ? "weapon" : "armor", proto->GetSubClass(), skill, uint32(race), uint32(cls)));

                if (slotId == EQUIPMENT_SLOT_OFFHAND)
                {
                    if (type == INVTYPE_2HWEAPON && (!dualWield || !CanTitanGrip(cls, spec, proto)))
                        fail(slot, "a two-handed weapon (INVTYPE_2HWEAPON) in the off hand needs Titan's Grip (a Fury warrior)");
                    else if ((type == INVTYPE_WEAPON || (type == INVTYPE_WEAPONOFFHAND && !proto->HasFlag(ITEM_FLAG3_ALWAYS_ALLOW_DUAL_WIELD))) && !dualWield)
                        fail(slot, Trinity::StringFormat("an off-hand weapon, and class {}{} cannot dual wield", uint32(cls),
                            spec ? Trinity::StringFormat(" spec {}", *spec) : std::string()));
                }

                // Sockets: the template's and the ones its bonus lists add (`BonusData`, ITEM_BONUS_SOCKET).
                BonusData bonus;
                bonus.Initialize(proto);
                for (int32 id : slot.BonusListIDs)
                    bonus.AddBonusList(uint32(id));
                uint32 sockets = 0;
                for (uint32 i = 0; i < MAX_ITEM_PROTO_SOCKETS; ++i)
                    if (bonus.SocketColor[i])
                        ++sockets;
                if (slot.Gems.size() > sockets)
                    fail(slot, Trinity::StringFormat("gem_id lists {} gem(s) and the item has {} socket(s) with its bonus lists", slot.Gems.size(), sockets));

                // The enchant's own restriction: the item class, subclass and inventory type of the spells that write it.
                if (slot.Enchant)
                {
                    auto [first, last] = EnchantSources().equal_range(slot.Enchant);
                    if (first == last)
                        Warn(line, Trinity::StringFormat("bot '{}': slot {} enchant {}: no enchanting spell writes it, so its item restriction is not checked",
                            name, SlotName(slotId), slot.Enchant));
                    else if (std::none_of(first, last, [&](auto const& source) { return EnchantFits(source.second, proto); }))
                        fail(slot, Trinity::StringFormat("enchant {} does not fit the item (item class {} subclass {} inventory type {}; spell {} wants class {} subclass mask 0x{:X} inventory type mask 0x{:X})",
                            slot.Enchant, proto->GetClass(), proto->GetSubClass(), uint32(type), first->second->Id, first->second->EquippedItemClass,
                            uint32(first->second->EquippedItemSubClassMask), uint32(first->second->EquippedItemInventoryTypeMask)));
                }

                countLimit(bonus.LimitCategory, slot.ItemId);
                for (uint32 gem : slot.Gems)
                    if (ItemTemplate const* gemProto = sObjectMgr->GetItemTemplate(gem))
                        countLimit(gemProto->GetItemLimitCategory(), gem);
            }

            // A two-hander in the main hand leaves the off hand empty unless Titan's Grip takes it.
            if (protos.contains(EQUIPMENT_SLOT_MAINHAND) && protos.contains(EQUIPMENT_SLOT_OFFHAND)
                && protos[EQUIPMENT_SLOT_MAINHAND]->GetInventoryType() == INVTYPE_2HWEAPON
                && (!dualWield || !CanTitanGrip(cls, spec, protos[EQUIPMENT_SLOT_MAINHAND])))
                fail(*bySlot[EQUIPMENT_SLOT_OFFHAND], Trinity::StringFormat("the main hand {} is two-handed and only Titan's Grip (a Fury warrior) wears an off hand beside it",
                    protos[EQUIPMENT_SLOT_MAINHAND]->GetId()));

            // The paired slots: one unique item (unique-equipped, or a max count of 1) cannot be worn twice.
            for (auto [a, b] : { std::pair<uint8, uint8>(EQUIPMENT_SLOT_FINGER1, EQUIPMENT_SLOT_FINGER2),
                std::pair<uint8, uint8>(EQUIPMENT_SLOT_TRINKET1, EQUIPMENT_SLOT_TRINKET2), std::pair<uint8, uint8>(EQUIPMENT_SLOT_MAINHAND, EQUIPMENT_SLOT_OFFHAND) })
                if (protos.contains(a) && protos.contains(b) && protos[a]->GetId() == protos[b]->GetId()
                    && (protos[a]->HasFlag(ITEM_FLAG_UNIQUE_EQUIPPABLE) || protos[a]->GetMaxCount() == 1))
                    fail(*bySlot[b], Trinity::StringFormat("item {} is unique (unique-equipped or max count 1) and is in {} too", protos[a]->GetId(), SlotName(a)));

            for (auto const& [category, counted] : limitCounts)
                if (ItemLimitCategoryEntry const* limit = sItemLimitCategoryStore.LookupEntry(category); limit && counted.first > limit->Quantity)
                    Error(line, Trinity::StringFormat("bot '{}': items {} share the equip limit category {} ({}), at most {} equipped, {} listed", name,
                        counted.second, category, limit->Name[LOCALE_enUS], uint32(limit->Quantity), counted.first));
        }

        /// Each emitted bot's TeamId, for the group blocks' faction check.
        std::map<std::string, uint8> Teams;

    private:
        std::vector<std::string>& _errors;
        std::vector<std::string>& _warnings;
    };
}

bool BotStageMgr::IsStructured(std::vector<std::pair<uint32, std::string>> const& lines)
{
    for (auto const& [no, text] : lines)
    {
        std::string t = text;
        if (size_t hash = t.find('#'); hash != std::string::npos)
            t.erase(hash);
        std::vector<std::string> words = Words(t);
        if (words.empty())
            continue;
        std::string const first = Lower(words[0]);
        if (first == "defaults" || first == "template" || first == "bot" || first == "party" || first == "raid" || first == "include")
            return true;
        return first == "bots" && words.size() > 1 && Trinity::StringTo<uint32>(words[1]).has_value();
    }
    return false;
}

BotStagePlan BotStageMgr::ParseStructured(std::string const& file, std::vector<std::pair<uint32, std::string>> const& topLines,
    std::vector<std::string>& errors, std::vector<std::string>& warnings, IncludeReader const& readInclude)
{
    BotStagePlan plan;
    plan.File = file;
    Compiler c(errors, warnings);
    std::vector<std::pair<uint32, std::string>> lines;
    std::vector<std::string> stack;
    c.Expand(file, true, topLines, readInclude, stack, lines);
    std::vector<Block> blocks = c.Lex(lines);

    Props defaults;
    std::map<std::string, Props> templates;
    std::map<std::string, uint32> templateLines;
    for (Block const& block : blocks)
    {
        if (block.Kind == "defaults")
            defaults.Merge(c.Layer(block.Props, nullptr));
        else if (block.Kind == "template")
        {
            if (block.Words.size() != 1)
                c.Error(block.No, "usage: template <TemplateName>");
            else if (auto [itr, added] = templateLines.emplace(Lower(block.Words[0]), block.No); !added)
                c.Error(block.No, Trinity::StringFormat("template '{}' defined twice (L{} and L{})", block.Words[0], c.Where(itr->second), c.Where(block.No)));
            else
                templates.emplace(Lower(block.Words[0]), c.Layer(block.Props, nullptr));
        }
    }

    std::set<std::string> names;
    std::map<std::string, uint32> nameLines;
    std::vector<Block const*> groups;

    // The names `bot` blocks write, and the names generated so far: a generated name is never one of them.
    std::set<std::string> explicitNames, generated;
    for (Block const& block : blocks)
        if (block.Kind == "bot" && !block.Words.empty())
        {
            std::vector<std::string> words = block.Words;
            for (std::string n : NameList(words))
                if (normalizePlayerName(n))
                    explicitNames.insert(n);
        }
    for (Block const& block : blocks)
    {
        if (block.Kind == "party" || block.Kind == "raid")
        {
            groups.push_back(&block);
            continue;
        }
        if (block.Kind != "bot" && block.Kind != "bots")
            continue;

        std::vector<std::string> headerWords = block.Words;
        std::vector<std::string> botNames;
        uint32 count = 0;
        if (headerWords.empty())
        {
            c.Error(block.No, Trinity::StringFormat("'{}' names no bot", block.Kind));
            continue;
        }
        if (block.Kind == "bot")
            botNames = NameList(headerWords);
        else if (Optional<uint32> n = Trinity::StringTo<uint32>(headerWords[0]); n && *n > 0 && *n <= 1000)
            count = *n;
        else
            c.Error(block.No, "usage: bots <count> [<word>...] [from <TemplateName>]");
        if (block.Kind == "bots")
            headerWords.erase(headerWords.begin());

        std::string fromTemplate;
        Props header = c.Header(block.No, headerWords, fromTemplate);
        Props simc;
        Props own = c.Layer(block.Props, &simc);

        Props final = defaults;
        if (!fromTemplate.empty())
        {
            auto itr = templates.find(Lower(fromTemplate));
            if (itr == templates.end())
                c.Error(block.No, Trinity::StringFormat("unknown template '{}'", fromTemplate));
            else
                final.Merge(itr->second);
        }
        final.Merge(simc);
        final.Merge(header);
        final.Merge(own);

        // Generated names are a pure function of the file, the block's place and the bot's index, so `check` and every run
        // of the same file name the same bots: a probe through the race's NameGen names from a hashed start, taking the
        // first name no other bot of the file holds and no existing character holds other than a roster bot of the
        // block's race and class (which is reused).
        if (count)
        {
            uint8 const race = final.Race ? final.Race->Value : 0;
            uint8 const cls = final.Class ? final.Class->Value : 0;
            uint8 const gender = final.Gender ? final.Gender->Value : uint8(GENDER_MALE);
            std::vector<NameGenEntry const*> const* pool = race ? sDB2Manager.GetNameGenEntries(race, gender, NameType::Name) : nullptr;
            for (uint32 i = 0; i < count; ++i)
            {
                std::string name;
                if (pool)
                {
                    uint64 const seed = Fnv1a(Trinity::StringFormat("{}|{}|{}", file, c.Where(block.No), i));
                    for (size_t probe = 0; probe < pool->size() && name.empty(); ++probe)
                    {
                        std::string candidate = (*pool)[(seed + probe) % pool->size()]->Name;
                        if (!normalizePlayerName(candidate) || ObjectMgr::CheckPlayerName(candidate, sWorld->GetDefaultDbcLocale(), true) != CHAR_NAME_SUCCESS)
                            continue;
                        if (names.contains(candidate) || explicitNames.contains(candidate) || generated.contains(candidate))
                            continue;
                        if (CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(candidate))
                            if (!sBotPoolMgr->IsInRoster(entry->Guid) || entry->Race != race || entry->Class != cls)
                                continue;
                        name = candidate;
                    }
                }
                if (name.empty())
                {
                    c.Error(block.No, race ? "no free generated name left for the block's race and gender" : "no free generated name (the block needs a race)");
                    break;
                }
                generated.insert(name);
                botNames.push_back(name);
            }
        }

        for (std::string name : botNames)
        {
            std::string const asWritten = name;
            if (!normalizePlayerName(name) || ObjectMgr::CheckPlayerName(name, sWorld->GetDefaultDbcLocale(), true) != CHAR_NAME_SUCCESS)
            {
                c.Error(block.No, Trinity::StringFormat("'{}' is not a valid character name", asWritten));
                continue;
            }
            if (!names.insert(name).second)
            {
                c.Error(block.No, Trinity::StringFormat("bot '{}' is defined twice (L{} and L{})", name, c.Where(nameLines[name]), c.Where(block.No)));
                continue;
            }
            nameLines[name] = block.No;
            if (CharacterCacheEntry const* entry = sCharacterCache->GetCharacterCacheByName(name); entry && !sBotPoolMgr->IsInRoster(entry->Guid))
                c.Warn(block.No, Trinity::StringFormat("bot '{}' is an existing player character (guid {}, account {}), not a bot: its create "
                    "fails and its other lines are skipped", name, entry->Guid.ToString(), entry->AccountId));
            size_t const errorsBefore = errors.size();
            Props resolved = final;
            c.Validate(name, block.No, resolved);
            if (errors.size() == errorsBefore)
                c.Emit(plan, name, block.No, resolved);
        }
    }

    std::map<std::string, uint32> groupLines;   // member -> the group block holding it
    std::vector<std::pair<std::string, uint32>> finderMembers;   // member of a `finder` group -> the block's line
    std::string fileCamera;                     // the file's one `camera` member, and its line
    uint32 fileCameraLine = 0;
    for (Block const* block : groups)
    {
        std::vector<std::string> members;
        for (std::string const& word : block->Words)
            for (std::string n : Words(word, ','))
            {
                n = TrimCopy(n);
                if (n.empty())
                    continue;
                if (!normalizePlayerName(n) || !names.contains(n))
                    c.Error(block->No, Trinity::StringFormat("'{}' is not a bot of this file", n));
                else if (std::ranges::find(members, n) != members.end())
                    c.Error(block->No, Trinity::StringFormat("'{}' is listed twice in this {}", n, block->Kind));
                else if (auto [itr, added] = groupLines.emplace(n, block->No); !added)
                    c.Error(block->No, Trinity::StringFormat("bot '{}' is in two groups (L{} and L{})", n, c.Where(itr->second), c.Where(block->No)));
                else
                    members.push_back(n);
            }
        // A group is one faction unless `AllowTwoSide.Interaction.Group` is set: the core refuses an invite across factions without it.
        std::map<uint8, std::string> byTeam;
        for (std::string const& m : members)
            if (auto team = c.Teams.find(m); team != c.Teams.end())
                byTeam.emplace(team->second, m);
        if (byTeam.size() > 1 && !sWorld->getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_GROUP))
        {
            std::string list;
            for (auto const& [team, m] : byTeam)
                list += (list.empty() ? "" : ", ") + Trinity::StringFormat("{} ({})", m, TeamName(team));
            c.Error(block->No, Trinity::StringFormat("the {} mixes factions: {}", block->Kind, list));
        }
        bool const raid = block->Kind == "raid";
        size_t const max = raid ? MAX_RAID_SIZE : MAX_GROUP_SIZE;
        // `finder [<dungeonId>]`: the group enters a raid finder wing (a raid) or an LFG dungeon at once when formed.
        // `instance <mapId> <difficulty>`: the alternative for content the finder does not offer; the group's
        // difficulty is set and its members are teleported to the map's entrance.
        // `cleared <DungeonEncounter id>[,<id>...]`: those bosses are killed once the group stands in the instance.
        bool finder = false;
        uint32 finderDungeon = 0;
        uint32 finderMap = 0;
        bool instance = false;
        bool travel = false;
        uint32 instanceMap = 0;
        uint8 instanceDifficulty = 0;
        bool clearedGiven = false;
        std::vector<uint32> cleared;
        uint32 clearedLine = 0;
        bool worldStateGiven = false;
        std::string keystoneRoute;
        uint32 pullsDone = 0;
        uint32 pullsDoneLine = 0;
        std::vector<uint64> used;
        uint32 usedLine = 0;
        std::vector<uint64> dead;
        uint32 deadLine = 0;
        std::vector<BotStageAction::CooldownLeft> cooldowns;
        uint32 cooldownLine = 0;
        int32 worldStateId = 0;
        int32 worldStateValue = 0;
        uint32 worldStateLine = 0;
        std::string camera;
        bool cameraSelf = true;
        for (Prop const& prop : block->Props)
        {
            // `camera <Name> [self|manual]`: the member the slice's client plays; `self` (the default) has the bot AI
            // play it once the client has logged in on it, `manual` leaves it to the client.
            if (prop.Key == "camera" && prop.Nested.empty())
            {
                std::vector<std::string> const parts = Words(prop.Rest);
                std::string name = parts.empty() ? std::string() : parts[0];
                std::string mode = parts.size() > 1 ? parts[1] : std::string("self");
                std::transform(mode.begin(), mode.end(), mode.begin(), [](unsigned char ch) { return char(std::tolower(ch)); });
                if (parts.empty() || parts.size() > 2 || (mode != "self" && mode != "manual"))
                    c.Error(prop.No, "usage: camera <Name> [self|manual]");
                else if (!fileCamera.empty())
                    c.Error(prop.No, Trinity::StringFormat("a stage file has one camera: '{}' is already the camera (L{})", fileCamera, c.Where(fileCameraLine)));
                else if (!normalizePlayerName(name) || std::ranges::find(members, name) == members.end())
                    c.Error(prop.No, Trinity::StringFormat("camera '{}' is not a member of this {}", parts[0], block->Kind));
                else
                {
                    camera = name;
                    cameraSelf = mode == "self";
                    fileCamera = name;
                    fileCameraLine = prop.No;
                }
                continue;
            }
            if (prop.Key == "keystone_route" && prop.Nested.empty())
            {
                // keystone_route <a guide's named_route | default>
                std::vector<std::string> const parts = Words(prop.Rest);
                if (parts.size() != 1 || !keystoneRoute.empty())
                    c.Error(prop.No, keystoneRoute.empty() ? "usage: keystone_route <route name | default>" : "`keystone_route` is given twice");
                else
                    keystoneRoute = parts[0];
                continue;
            }
            // `pulls_done <n>`: the route's pulls up to number n are dead once the keystone run's clock runs.
            if (prop.Key == "pulls_done" && prop.Nested.empty())
            {
                std::vector<std::string> const parts = Words(prop.Rest);
                Optional<uint32> const number = parts.size() == 1 ? Trinity::StringTo<uint32>(parts[0]) : Optional<uint32>();
                if (!number || !*number || pullsDone)
                    c.Error(prop.No, pullsDone ? "`pulls_done` is given twice" : "usage: pulls_done <number of a pull of the keystone route>");
                else
                {
                    pullsDone = *number;
                    pullsDoneLine = prop.No;
                }
                continue;
            }
            // `dead <spawn id> ...`: creature spawns of no pull that are dead by the time `pulls_done` is reached (a pack the route walks past).
            if (prop.Key == "dead" && prop.Nested.empty())
            {
                if (deadLine)
                    c.Error(prop.No, "`dead` is given twice");
                deadLine = prop.No;
                for (std::string const& part : Words(prop.Rest))
                    if (Optional<uint64> const spawnId = Trinity::StringTo<uint64>(part))
                        dead.push_back(*spawnId);
                    else
                        c.Error(prop.No, Trinity::StringFormat("`dead`: '{}' is no spawn id", part));
                if (dead.empty())
                    c.Error(prop.No, "usage: dead <creature spawn id> ...");
                continue;
            }
            // `used <spawn id> ...`: creature spawns the group has clicked by the time `pulls_done` is reached.
            if (prop.Key == "used" && prop.Nested.empty())
            {
                if (usedLine)
                    c.Error(prop.No, "`used` is given twice");
                usedLine = prop.No;
                for (std::string const& part : Words(prop.Rest))
                    if (Optional<uint64> const spawnId = Trinity::StringTo<uint64>(part))
                        used.push_back(*spawnId);
                    else
                        c.Error(prop.No, Trinity::StringFormat("`used`: '{}' is no spawn id", part));
                if (used.empty())
                    c.Error(prop.No, "usage: used <creature spawn id> ...");
                continue;
            }
            // `cooldown <Name> <spell id> <seconds>`: a member's spell comes ready this long after `pulls_done` is reached.
            if (prop.Key == "cooldown" && prop.Nested.empty())
            {
                std::vector<std::string> const parts = Words(prop.Rest);
                Optional<uint32> const spellId = parts.size() == 3 ? Trinity::StringTo<uint32>(parts[1]) : Optional<uint32>();
                Optional<uint32> const seconds = parts.size() == 3 ? Trinity::StringTo<uint32>(parts[2]) : Optional<uint32>();
                if (!spellId || !seconds || !*seconds)
                    c.Error(prop.No, "usage: cooldown <Name> <spell id> <seconds>");
                else if (!sSpellMgr->GetSpellInfo(*spellId, DIFFICULTY_NONE))
                    c.Error(prop.No, Trinity::StringFormat("`cooldown`: {} is no spell", *spellId));
                else
                    cooldowns.push_back({ parts[0], *spellId, *seconds });
                cooldownLine = prop.No;
                continue;
            }
            if (prop.Key == "worldstate" && prop.Nested.empty())
            {
                if (worldStateGiven)
                {
                    c.Error(prop.No, "`worldstate` is given twice");
                    continue;
                }
                std::vector<std::string> const parts = Words(prop.Rest);
                Optional<int32> const id = parts.size() == 2 ? Trinity::StringTo<int32>(parts[0]) : Optional<int32>();
                Optional<int32> const value = parts.size() == 2 ? Trinity::StringTo<int32>(parts[1]) : Optional<int32>();
                if (!id || !value)
                {
                    c.Error(prop.No, "usage: worldstate <world_state id> <value>");
                    continue;
                }
                worldStateGiven = true;
                worldStateLine = prop.No;
                worldStateId = *id;
                worldStateValue = *value;
                continue;
            }
            // `travel <mapId> <difficulty>`: the group is not placed; the leader sets the difficulty through the
            // client's handler and the members travel to the map's entrance and walk in (BotWalkInOrders::StartWalkIn).
            if ((prop.Key == "instance" || prop.Key == "travel") && prop.Nested.empty())
            {
                if (instance)
                {
                    c.Error(prop.No, "`instance` or `travel` is given twice");
                    continue;
                }
                std::vector<std::string> const parts = Words(prop.Rest);
                Optional<uint32> const map = parts.size() == 2 ? Trinity::StringTo<uint32>(parts[0]) : Optional<uint32>();
                MapEntry const* mapEntry = map ? sMapStore.LookupEntry(*map) : nullptr;
                if (!map || !mapEntry)
                {
                    c.Error(prop.No, Trinity::StringFormat("usage: {} <mapId> <normal|heroic|mythic|DifficultyID>", prop.Key));
                    continue;
                }
                if (!mapEntry->IsRaid() && !mapEntry->IsNonRaidDungeon())
                {
                    c.Error(prop.No, Trinity::StringFormat("map {} is not a raid or a dungeon", *map));
                    continue;
                }
                bool const raidMap = mapEntry->IsRaid();
                std::string word = parts[1];
                std::transform(word.begin(), word.end(), word.begin(), [](unsigned char ch) { return char(std::tolower(ch)); });
                uint32 difficulty = 0;
                if (word == "normal")
                    difficulty = raidMap ? DIFFICULTY_NORMAL_RAID : DIFFICULTY_NORMAL;
                else if (word == "heroic")
                    difficulty = raidMap ? DIFFICULTY_HEROIC_RAID : DIFFICULTY_HEROIC;
                else if (word == "mythic")
                    difficulty = raidMap ? DIFFICULTY_MYTHIC_RAID : DIFFICULTY_MYTHIC;
                else
                    difficulty = Trinity::StringTo<uint32>(word).value_or(0);
                bool const valid = raidMap ? (difficulty == DIFFICULTY_NORMAL_RAID || difficulty == DIFFICULTY_HEROIC_RAID || difficulty == DIFFICULTY_MYTHIC_RAID)
                    : (difficulty == DIFFICULTY_NORMAL || difficulty == DIFFICULTY_HEROIC || difficulty == DIFFICULTY_MYTHIC);
                if (!valid)
                {
                    c.Error(prop.No, Trinity::StringFormat("'{}' is not a difficulty of {} map {} ({})", parts[1], raidMap ? "raid" : "dungeon", *map,
                        raidMap ? "normal 14, heroic 15, mythic 16" : "normal 1, heroic 2, mythic 23"));
                    continue;
                }
                if (!raidMap && members.size() > MAX_GROUP_SIZE)
                {
                    c.Error(prop.No, Trinity::StringFormat("dungeon map {} takes {} members, the {} lists {}", *map, uint32(MAX_GROUP_SIZE), block->Kind, members.size()));
                    continue;
                }
                instance = true;
                travel = prop.Key == "travel";
                instanceMap = *map;
                instanceDifficulty = uint8(difficulty);
                continue;
            }
            if (prop.Key == "cleared" && prop.Nested.empty())
            {
                if (clearedGiven)
                {
                    c.Error(prop.No, "`cleared` is given twice");
                    continue;
                }
                clearedGiven = true;
                clearedLine = prop.No;
                for (std::string const& word : Words(prop.Rest, ','))
                {
                    Optional<uint32> const id = Trinity::StringTo<uint32>(TrimCopy(word));
                    if (!id || !sDungeonEncounterStore.LookupEntry(*id))
                        c.Error(prop.No, Trinity::StringFormat("'{}' is not a DungeonEncounter id", TrimCopy(word)));
                    else if (std::ranges::find(cleared, *id) != cleared.end())
                        c.Error(prop.No, Trinity::StringFormat("encounter {} is listed twice", *id));
                    else
                        cleared.push_back(*id);
                }
                if (cleared.empty())
                    c.Error(prop.No, "usage: cleared <DungeonEncounter id>[,<id>...]");
                continue;
            }
            if (prop.Key != "finder" || !prop.Nested.empty())
            {
                c.Error(prop.No, Trinity::StringFormat("a {} block takes only `finder [<dungeonId>]`, `instance <mapId> <difficulty>`, `travel <mapId> <difficulty>`, `cleared <ids>`, `worldstate <id> <value>`, `keystone_route <name>`, `pulls_done <n>`, `used <ids>`, `dead <ids>`, `cooldown <Name> <spell> <seconds>` and `camera <Name> [self|manual]`", block->Kind));
                continue;
            }
            if (finder)
            {
                c.Error(prop.No, "`finder` is given twice");
                continue;
            }
            finder = true;
            if (prop.Rest.empty())
                continue;
            Optional<uint32> id = Trinity::StringTo<uint32>(prop.Rest);
            lfg::LFGDungeonData const* dungeon = id ? sLFGMgr->GetLFGDungeon(*id) : nullptr;
            if (!id || !*id)
                c.Error(prop.No, "usage: finder [<LFGDungeons id>]");
            else if (!dungeon)
                c.Error(prop.No, Trinity::StringFormat("{} is not an LFG dungeon", *id));
            else if (raid && !dungeon->IsRaidFinder())
                c.Error(prop.No, Trinity::StringFormat("a raid enters a raid finder wing; dungeon {} ({}) is not one", *id, dungeon->name));
            else if (!dungeon->IsRaidFinder() && (dungeon->raid || (dungeon->type != lfg::LFG_TYPE_DUNGEON && dungeon->type != lfg::LFG_TYPE_HEROIC)))
                c.Error(prop.No, Trinity::StringFormat("dungeon {} ({}) is not a raid finder wing or an LFG dungeon", *id, dungeon->name));
            else if (size_t const size = dungeon->IsRaidFinder() ? dungeon->GroupSize() : size_t(MAX_GROUP_SIZE); members.size() > size)
                c.Error(prop.No, Trinity::StringFormat("dungeon {} ({}) takes {} members, the {} lists {}", *id, dungeon->name, size, block->Kind, members.size()));
            else
            {
                finderDungeon = *id;
                finderMap = dungeon->map;
            }
        }

        // A party of one is the camera alone: the client queues it (`.bots lfg join`), so it takes no placement.
        bool const cameraAlone = !raid && members.size() == 1 && camera == members.front() && !finder && !instance && !clearedGiven && !worldStateGiven;
        if ((members.size() < 2 && !cameraAlone) || members.size() > max)
            c.Error(block->No, Trinity::StringFormat("a {} takes 2-{} bots, not {} (a party of one names its bot as `camera` and has no placement)", block->Kind, max, members.size()));
        if (finder && instance)
            c.Error(block->No, "`finder` and `instance`/`travel` are mutually exclusive");
        if (travel && (clearedGiven || worldStateGiven))
            c.Error(block->No, "`travel` walks the group in from outside: it takes no `cleared` or `worldstate`");
        if (usedLine && !pullsDone)
            c.Error(usedLine, "`used` needs `pulls_done` in the same block");
        if (deadLine && !pullsDone)
            c.Error(deadLine, "`dead` needs `pulls_done` in the same block");
        if (cooldownLine && !pullsDone)
            c.Error(cooldownLine, "`cooldown` needs `pulls_done` in the same block");
        for (BotStageAction::CooldownLeft const& left : cooldowns)
            if (std::ranges::find(members, left.Name) == members.end())
                c.Error(cooldownLine, Trinity::StringFormat("`cooldown`: {} is no member of the block", left.Name));
        if (pullsDone && (!instance || travel))
            c.Error(pullsDoneLine, "`pulls_done` needs `instance` in the same block");
        if (clearedGiven && !finder && !instance)
            c.Error(clearedLine, "`cleared` needs `finder` or `instance` in the same block");
        if (worldStateGiven && !finder && !instance)
            c.Error(worldStateLine, "`worldstate` needs `finder` or `instance` in the same block");
        else if (worldStateGiven && !instance && cleared.empty())
            c.Error(worldStateLine, "`worldstate` is applied with the group's placement: it needs `instance` or `cleared` in the same block");
        else if (worldStateGiven)
        {
            WorldStateTemplate const* tmpl = WorldStateMgr::GetWorldStateTemplate(worldStateId);
            uint32 const map = finder ? finderMap : instanceMap;
            if (!tmpl)
                c.Error(worldStateLine, Trinity::StringFormat("{} is not a world_state id", worldStateId));
            else if (tmpl->MapIds.empty())
                c.Error(worldStateLine, Trinity::StringFormat("world state {} is realm-wide (no MapIDs): staging would change every instance and the realm; give it MapIDs first", worldStateId));
            else if (map && !tmpl->MapIds.contains(map))
                c.Error(worldStateLine, Trinity::StringFormat("world state {} does not apply to map {}", worldStateId, map));
        }
        if (uint32 const map = finder ? finderMap : instanceMap)
            for (uint32 id : cleared)
                if (DungeonEncounterEntry const* encounter = sDungeonEncounterStore.LookupEntry(id); encounter && encounter->MapID != map)
                    c.Error(clearedLine, Trinity::StringFormat("encounter {} ({}) is not on map {}", id, encounter->Name[LOCALE_enUS], map));

        if (finder || travel)
            for (std::string const& m : members)
                finderMembers.emplace_back(m, block->No);

        BotStageAction& a = plan.Actions.emplace_back();
        a.Type = BotStageAction::Kind::Group;
        a.LineNo = block->No;
        a.Verb = block->Kind;
        a.Raid = raid;
        a.Members = members;
        a.Finder = finder;
        a.FinderDungeon = finderDungeon;
        a.Instance = instance && !travel;
        a.Travel = travel;
        a.InstanceMap = instanceMap;
        a.InstanceDifficulty = instanceDifficulty;
        a.Cleared = cleared;
        a.HasWorldState = worldStateGiven;
        a.WorldStateId = worldStateId;
        a.WorldStateValue = worldStateValue;
        a.KeystoneRoute = keystoneRoute;
        a.PullsDone = pullsDone;
        a.Used = used;
        a.Dead = dead;
        a.Cooldowns = cooldowns;
        a.CameraName = camera;
        a.CameraSelf = cameraSelf;
        std::string list;
        for (std::string const& m : members)
            list += (list.empty() ? "" : ",") + m;
        a.Text = Trinity::StringFormat("{} {}", block->Kind, list);
        if (finder)
            a.Text += finderDungeon ? Trinity::StringFormat(" finder {}", finderDungeon) : std::string(" finder");
        if (instance)
            a.Text += Trinity::StringFormat(" {} {} {}", travel ? "travel" : "instance", instanceMap, uint32(instanceDifficulty));
        if (worldStateGiven)
            a.Text += Trinity::StringFormat(" worldstate {} {}", worldStateId, worldStateValue);
        if (!keystoneRoute.empty())
            a.Text += " keystone_route " + keystoneRoute;
        if (pullsDone)
            a.Text += Trinity::StringFormat(" pulls_done {}", pullsDone);
        if (!used.empty())
        {
            a.Text += " used";
            for (uint64 const spawnId : used)
                a.Text += " " + std::to_string(spawnId);
        }
        if (!dead.empty())
        {
            a.Text += " dead";
            for (uint64 const spawnId : dead)
                a.Text += " " + std::to_string(spawnId);
        }
        if (!cleared.empty())
        {
            a.Text += " cleared ";
            for (size_t i = 0; i < cleared.size(); ++i)
                a.Text += (i ? "," : "") + std::to_string(cleared[i]);
        }
        if (!camera.empty())
            a.Text += Trinity::StringFormat(" camera {}{}", camera, cameraSelf ? "" : " manual");
    }

    // The camera's create is the one on the client's game account.
    if (!fileCamera.empty())
        for (BotStageAction& x : plan.Actions)
            if (x.Lane == fileCamera && x.Type == BotStageAction::Kind::Create)
            {
                x.Camera = true;
                x.Text += " camera";
            }

    // A member of a `finder` or `travel` group whose bot block has no `goal` line gets `goal none` at the end of its lane:
    // the lane's goal line holds the bot at goal None from its create, so the default questing route never runs before
    // the finder entry or the walk-in, and the saved goal keeps it off the route after the run ends or a restart tears
    // the run down.
    for (auto const& [member, line] : finderMembers)
    {
        auto const isLane = [&](BotStageAction const& x) { return x.Lane == member; };
        if (std::ranges::any_of(plan.Actions, [&](BotStageAction const& x) { return isLane(x) && x.SetsGoal(); }))
            continue;
        auto const last = std::ranges::find_if(plan.Actions.rbegin(), plan.Actions.rend(), isLane);
        if (last == plan.Actions.rend())
            continue;
        BotStageAction goal;
        goal.Type = BotStageAction::Kind::Command;
        goal.LineNo = line;
        goal.Lane = member;
        goal.Verb = "goal";
        goal.Text = Trinity::StringFormat("{} goal none (a finder or travel group member)", member);
        goal.Command = c.BotsCommand("goal", member, "none");
        plan.Actions.insert(last.base(), std::move(goal));
    }

    if (plan.Bots.empty() && errors.empty())
        c.Error(1, "the file defines no bot");

    // Back from expanded indexes to the file's own places.
    for (BotStageAction& action : plan.Actions)
    {
        std::string const where = c.Where(action.LineNo);
        if (where.find(':') != std::string::npos)
            action.Loc = where;
        else
            action.LineNo = Trinity::StringTo<uint32>(where).value_or(action.LineNo);
    }
    return plan;
}
