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

/* ScriptData
Name: bots_commandscript
%Complete: 100
Comment: Server-side player bot commands (.bots login/logout)
Category: commandscripts
EndScriptData */

#include "GameTables.h"
#include "BotBurstOrders.h"
#include "BotGateOrders.h"
#include "BotRoutePhase.h"
#include "BotStrikeOrder.h"
#include "BotConfig.h"
#include "BotTargetBoard.h"
#include "ItemBonusMgr.h"
#include "StringConvert.h"
#include "Util.h"
#include "ScriptMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerDataStore.h"
#include "BotDungeonMgr.h"
#include "BotInstanceController.h"
#include "BotEncounter.h"
#include "BotGuideMgr.h"
#include "BotNavLinks.h"
#include "BotRouter.h"
#include "BotGuideCondition.h"
#include "BotHazardMgr.h"
#include "BotHealPredict.h"
#include "BotTimeline.h"
#include "GameTime.h"
#include "Group.h"
#include "InstanceLockMgr.h"
#include "InstanceScript.h"
#include "InstancePackets.h"
#include "BotLfgMgr.h"
#include "BotLootMgr.h"
#include "CombatManager.h"
#include "GameObject.h"
#include "BotMgr.h"
#include "BotPerf.h"
#include "BotPoolMgr.h"
#include "BotQuestMgr.h"
#include "BotGearMgr.h"
#include "BotRbac.h"
#include "BotSteer.h"
#include "BotRotationMgr.h"
#include "BotSpecMgr.h"
#include "BotTalentMgr.h"
#include "BotOutputModel.h"
#include "BotTravelMgr.h"
#include "BotWalkValidator.h"
#include "GameObjectModel.h"
#include "BotEventLog.h"
#include "VMapManager.h"
#include "VMapFactory.h"
#include "DatabaseEnv.h"
#include "BotGroupStuckMgr.h"
#include "BotWth.h"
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

using namespace Trinity::ChatCommands;

namespace
{
    /// `.bots hurt`: one `Unit::DealDamage` every 500 ms at a rate of the bot's max
    /// health, on the bot's own map thread (its event processor), until the ticks run out. No
    /// attacker, so no combat starts; it never kills (a tick stops at 1 health).
    class BotHurtEvent : public BasicEvent
    {
    public:
        BotHurtEvent(Player* bot, float pctPerSec, uint32 ticks) : _bot(bot), _pctPerSec(pctPerSec), _ticks(ticks) { }

        bool Execute(uint64 /*time*/, uint32 /*diff*/) override
        {
            if (!_bot->IsInWorld() || !_bot->IsAlive())
                return true;

            Tick(_bot, _pctPerSec);
            if (--_ticks == 0)
            {
                BotEvent("Debug", "test", "hurt").Bot(_bot).By("gm").Str("phase", "done").Real("hp_pct", _bot->GetHealthPct()).Emit();
                return true;
            }
            _bot->m_Events.AddEventAtOffset(this, Milliseconds(BotHealPredict::BUCKET_MS));
            return false;
        }

        static void Tick(Player* bot, float pctPerSec)
        {
            uint64 damage = uint64(double(bot->GetMaxHealth()) * pctPerSec / 100.0 * BotHealPredict::BUCKET_MS / 1000.0);
            uint64 const health = bot->GetHealth();
            if (damage >= health)
                damage = health > 1 ? health - 1 : 0;
            if (damage)
                Unit::DealDamage(nullptr, bot, uint32(damage), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        }

    private:
        Player* _bot;
        float _pctPerSec;
        uint32 _ticks;
    };

    /// One create-properties id as the *running server* has it: the store is
    /// built from `areatrigger_create_properties` plus the DB2 template, so a
    /// miss here is exactly "the trigger can never be created" - the client's
    /// 8389 area-trigger-creating spells name 13023 ids and only 218 of them have
    /// a row. Returns whether the ground half would flee a bot standing in a
    /// trigger of this shape, and prints the reason either way.
    /// \a creatingSpellHarmful is `IsHarmfulGroundSpell` of the spell that
    /// creates it, which the caller has already computed.
    bool DumpAreaTriggerShape(ChatHandler* handler, AreaTriggerCreatePropertiesId const& createPropertiesId, bool creatingSpellHarmful)
    {
        AreaTriggerCreateProperties const* properties = sAreaTriggerDataStore->GetAreaTriggerCreateProperties(createPropertiesId);
        if (!properties)
        {
            handler->PSendSysMessage("    create properties %u: NO ROW in `areatrigger_create_properties` - no such trigger is ever created here.",
                createPropertiesId.Id);
            return false;
        }

        char const* shape = properties->Shape.IsSphere() ? "sphere"
            : properties->Shape.IsBox() ? "box"
            : properties->Shape.IsPolygon() ? "polygon"
            : properties->Shape.IsCylinder() ? "cylinder"
            : properties->Shape.IsDisk() ? "disk"
            : properties->Shape.IsBoundedPlane() ? "bounded plane" : "unknown";

        float const radius = properties->Shape.GetMaxSearchRadius();
        handler->PSendSysMessage("    create properties %u: %s, radius %.1f yd, area trigger %u.",
            createPropertiesId.Id, shape, radius, properties->Template ? properties->Template->Id.Id : 0);

        bool harmful = creatingSpellHarmful;
        AreaTriggerTemplate const* const templ = properties->Template;
        if (templ)
            for (AreaTriggerAction const& action : templ->Actions)
            {
                handler->PSendSysMessage("      action %s %u '%s' on user type %u",
                    action.ActionType == AREATRIGGER_ACTION_CAST ? "cast"
                        : action.ActionType == AREATRIGGER_ACTION_ADDAURA ? "add aura" : "other",
                    action.Param, BotHazard::GetSpellName(action.Param).c_str(), uint32(action.TargetType));
            }

        uint32 const actionSpell = BotHazard::GetHarmfulAreaTriggerSpell(0, templ);
        if (actionSpell)
        {
            harmful = true;
            handler->PSendSysMessage("      harmful action spell: %u '%s'",
                actionSpell, BotHazard::GetSpellName(actionSpell).c_str());
        }

        if (!harmful)
        {
            handler->SendSysMessage("    -> NOT a ground hazard from the data: nothing about this trigger damages (a buff, a marker, a pull/knockback zone).");
            if (properties->ScriptId)
                handler->SendSysMessage("       BUT it is scripted, so its effect is C++ and not in the data: a live trigger of an *enemy* caster is treated as a hazard (verdict 'scripted trigger of a hostile caster').");
            return false;
        }

        if (radius > BotHazard::AT_MAX_RADIUS)
        {
            handler->PSendSysMessage("    -> NOT fled: harmful but room-scale (radius %.1f yd > the %.1f yd step-out limit).",
                radius, BotHazard::AT_MAX_RADIUS);
            return false;
        }

        handler->PSendSysMessage("    -> IS a ground hazard: a bot standing in it is walked out (radius %.1f yd <= the %.1f yd limit).",
            radius, BotHazard::AT_MAX_RADIUS);
        return true;
    }

    /// `.bots sim hazspell <spellId>` - what the shared ground detector makes of
    /// one spell *in this process*, which is the one question a client-data dump
    /// cannot answer: "is this harmful" is `SpellInfo`'s runtime judgement
    /// (attributes, effect-by-effect positivity, the spells an effect triggers),
    /// and "does the trigger exist" is the world DB's. It is the
    /// positive control, so a claim about a spell is an observation.
    bool HandleBotsSimHazSpellCommand(ChatHandler* handler, uint32 spellId)
    {
        SpellInfo const* spell = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!spell)
        {
            handler->PSendSysMessage("No spell %u in the client data.", spellId);
            handler->SetSentErrorMessage(true);
            return false;
        }

        bool const spellHarmful = BotHazard::IsHarmfulGroundSpell(spell);
        handler->PSendSysMessage("Spell %u '%s': %s, the ground detector reads it as %s.",
            spellId, BotHazard::GetSpellName(spellId).c_str(),
            spell->IsPositive() ? "positive" : "not positive", spellHarmful ? "HARMFUL" : "harmless");

        bool creates = false;
        bool hazard = false;
        for (SpellEffectInfo const& effect : spell->GetEffects())
        {
            if (!effect.IsEffect())
                continue;

            // The two ways the client hands a ground effect to the server: the
            // effect whose MiscValue is a create-properties id, and the aura
            // whose MiscValue is one (`SPELL_AURA_AREA_TRIGGER`).
            if (effect.Effect != SPELL_EFFECT_CREATE_AREATRIGGER
                && effect.Effect != SPELL_EFFECT_CREATE_AREATRIGGER_2
                && effect.ApplyAuraName != SPELL_AURA_AREA_TRIGGER)
                continue;

            creates = true;
            if (DumpAreaTriggerShape(handler, AreaTriggerCreatePropertiesId{ uint32(effect.MiscValue), false }, spellHarmful))
                hazard = true;
        }

        if (!creates)
            handler->SendSysMessage("This spell creates no area trigger: the area-trigger scan has nothing to see here.");

        handler->PSendSysMessage("  GROUND HALF: %s", hazard
            ? "this spell can put down a trigger the bot will step out of."
            : "no trigger of this spell is a ground hazard.");
        return true;
    }

    /// `.bots sim hazscan` - the shared hazard scan's counters: scans run vs reused. With a
    /// party in an instance the combat layer asks once per bot per tick and the scan runs about once per party
    /// per tick; the rest are reuses.
    bool HandleBotsSimHazScanCommand(ChatHandler* handler)
    {
        BotHazard::ScanStats const stats = BotHazard::GetScanStats();
        uint64 const asks = stats.Run + stats.Reused;
        handler->PSendSysMessage("Shared hazard scan: %llu run, %llu reused (%llu asks, %.1f%% reused), %llu member scans for itself (too far from the cache centre).",
            (unsigned long long)stats.Run, (unsigned long long)stats.Reused, (unsigned long long)asks,
            asks ? 100.0 * double(stats.Reused) / double(asks) : 0.0, (unsigned long long)stats.OwnFallback);
        return true;
    }

    /// `.bots sim turnin <botname> <questId>` - stage a quest turn-in through the real bot path.
    bool HandleBotsSimTurnInCommand(ChatHandler* handler, std::string_view botName, uint32 questId)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot)
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }

        std::string outcome;
        bool const ok = sBotQuestMgr->SimTurnIn(bot, questId, outcome);
        handler->PSendSysMessage("Bot '%s' turn-in of quest %u: %s", bot->GetName().c_str(), questId, outcome.c_str());
        if (!ok)
            handler->SetSentErrorMessage(true);
        return ok;
    }

    /// `.bots sim hazat <botname>` - every live area trigger near that bot, with
    /// the detector's own verdict on each and whether `Collect` returned it. The
    /// verdict names the *reason* a trigger was or was not fled, which no log
    /// line does, and it reads the trigger's live entity (shape membership,
    /// caster, radius) rather than the data a spell names.
    bool HandleBotsSimHazAtCommand(ChatHandler* handler, std::string_view botName)
    {
        std::string normalized(botName);
        if (!normalizePlayerName(normalized))
        {
            handler->SendSysMessage("That is not a valid character name.");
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

        float const scanRange = BotHazard::SEARCH_RANGE * 3.0f;
        std::vector<WorldObject*> triggers;
        struct AreaTriggerFinder
        {
            bool operator()(WorldObject* object) const { return object->ToAreaTrigger() != nullptr; }
        } finder;
        Trinity::WorldObjectListSearcher searcher(bot, triggers, finder);
        Cell::VisitGridObjects(bot, searcher, scanRange);

        std::vector<BotHazard::Hazard> const hazards = BotHazard::Collect(bot, BotHazard::SEARCH_RANGE);

        handler->PSendSysMessage("Bot '%s' at (%.1f, %.1f, %.1f) map %u: %u live area trigger(s) within %.0f yd; the ground half collects %u hazard(s).",
            bot->GetName().c_str(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), bot->GetMapId(),
            uint32(triggers.size()), scanRange, uint32(hazards.size()));

        std::sort(triggers.begin(), triggers.end(), [bot](WorldObject const* left, WorldObject const* right)
        {
            return bot->GetDistance(left) < bot->GetDistance(right);
        });

        for (WorldObject* object : triggers)
        {
            AreaTrigger* areaTrigger = object->ToAreaTrigger();
            if (!areaTrigger)
                continue;

            float radius = 0.0f;
            uint32 harmfulSpellId = 0;
            BotHazard::AreaTriggerVerdict const verdict = BotHazard::ClassifyAreaTrigger(areaTrigger, bot, radius, harmfulSpellId);

            Unit* const caster = areaTrigger->GetCaster();
            bool const fled = std::any_of(hazards.begin(), hazards.end(), [areaTrigger](BotHazard::Hazard const& hazard)
            {
                return hazard.Source == areaTrigger;
            });

            handler->PSendSysMessage("  trigger %u '%s' by %s: %.1f yd away, radius %.1f yd, %u unit(s) inside, verdict '%s'%s%s - fled: %s",
                areaTrigger->GetEntry(), BotHazard::GetSpellName(areaTrigger->GetSpellId()).c_str(),
                caster ? caster->GetName().c_str() : "(no caster)",
                bot->GetDistance(areaTrigger), areaTrigger->GetMaxSearchRadius(),
                uint32(areaTrigger->GetInsideUnits().size()),
                BotHazard::GetAreaTriggerVerdictName(verdict),
                harmfulSpellId ? ", harmful spell " : "", harmfulSpellId ? BotHazard::GetSpellName(harmfulSpellId).c_str() : "",
                fled ? "yes" : "no");
        }

        return true;
    }

    /// Split the trailing argument text on whitespace. `.bots teleport` mixes
    /// coordinate and named forms (`<x> <y>`, `quest <id>`, a `game_tele` name with
    /// spaces), which one argument list cannot express, so the handler reads the
    /// tail itself.
    std::vector<std::string> TokenizeArguments(std::string_view args)
    {
        std::vector<std::string> tokens;
        std::string current;

        for (char c : args)
        {
            bool const separator = c == ' ' || c == '\t' || c == '\r' || c == '\n';
            if (separator)
            {
                if (!current.empty())
                {
                    tokens.push_back(current);
                    current.clear();
                }
            }
            else
                current += c;
        }

        if (!current.empty())
            tokens.push_back(current);

        return tokens;
    }

    Optional<float> ParseFloatArgument(std::string const& text)
    {
        float value = 0.0f;
        auto const [ptr, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (ec != std::errc() || ptr != text.data() + text.size())
            return {};

        return value;
    }

    Optional<uint32> ParseUIntArgument(std::string const& text)
    {
        uint32 value = 0;
        auto const [ptr, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (ec != std::errc() || ptr != text.data() + text.size())
            return {};

        return value;
    }

    /// Terrain height at (map, x, y) - what `.go xyz` and `.go quest` use when the
    /// caller does not give a z, so a bot teleported by coordinates lands on the
    /// ground instead of at the height of whatever it was standing on before.
    float ResolveGroundHeight(uint32 mapId, float x, float y)
    {
        std::shared_ptr<TerrainInfo> terrain = sTerrainMgr.LoadTerrain(mapId);
        return std::max(terrain->GetStaticHeight(PhasingHandler::GetEmptyPhaseShift(), mapId, x, y, MAX_HEIGHT),
            terrain->GetWaterLevel(PhasingHandler::GetEmptyPhaseShift(), mapId, x, y));
    }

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

class bots_commandscript : public CommandScript
{
public:
    bots_commandscript() : CommandScript("bots_commandscript") { }

    std::span<ChatCommandBuilder const> GetCommands() const override
    {
        static ChatCommandTable botsSimCommandTable =
        {
            { "hazspell", HandleBotsSimHazSpellCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "hazscan", HandleBotsSimHazScanCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "hazat", HandleBotsSimHazAtCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "turnin", HandleBotsSimTurnInCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
        };

        static ChatCommandTable botsEventLogCommandTable =
        {
            { "label", HandleBotsEventLogLabelCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
        };

        static ChatCommandTable botsRouterCommandTable =
        {
            { "parity", HandleBotsRouterParityCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
            { "plan", HandleBotsRouterPlanCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
        };

        static ChatCommandTable botsGuideCommandTable =
        {
            { "cond",     HandleBotsGuideCondCommand,      rbac::RBAC_PERM_COMMAND_BOTS_LIST, Console::Yes },
            { "condstats", HandleBotsGuideCondStatsCommand, rbac::RBAC_PERM_COMMAND_BOTS_LIST, Console::Yes },
            // Staging verb - put an online questing bot on a guide step (in memory + its cursor save).
            { "stage",    HandleBotsGuideStageCommand,     rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "floor",    HandleBotsGuideFloorCommand,     rbac::RBAC_PERM_COMMAND_BOTS_POSITION, Console::Yes },
        };

        static ChatCommandTable botsStuckCommandTable =
        {
            { "", HandleBotsStuckCommand, rbac::RBAC_PERM_COMMAND_BOTS_LIST, Console::Yes },
            { "group", HandleBotsStuckGroupCommand, rbac::RBAC_PERM_COMMAND_BOTS_STUCK_GROUP, Console::Yes },
        };

        static ChatCommandTable botsRaidCommandTable =
        {
            { "seat", HandleBotsRaidSeatCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
        };

        static ChatCommandTable botsControllerCommandTable =
        {
            { "strategy", HandleBotsControllerStrategyCommand, rbac::RBAC_PERM_COMMAND_BOTS_CONTROLLER, Console::Yes },
            { "model", HandleBotsControllerModelCommand, rbac::RBAC_PERM_COMMAND_BOTS_CONTROLLER, Console::Yes },
        };

        // `.bots lfg join <character> <dungeonId> [tank|healer|damage]` / `.bots lfg leave <character>` - the finder
        // queue of an online player's character (a client's, a self-bot's), as the client's Find Group sends it.
        static ChatCommandTable botsLfgCommandTable =
        {
            { "join", HandleBotsLfgJoinCommand, rbac::RBAC_PERM_COMMAND_BOTS_LFG, Console::Yes },
            { "leave", HandleBotsLfgLeaveCommand, rbac::RBAC_PERM_COMMAND_BOTS_LFG, Console::Yes },
        };

        static ChatCommandTable botsCommandTable =
        {
            { "controller", botsControllerCommandTable },
            { "lfg", botsLfgCommandTable },
            { "raid", botsRaidCommandTable },
            { "guide", botsGuideCommandTable },
            // `.bots quest <bot> add|complete|reward|remove <questId>` - staging on a named
            // online bot's quest log through the Player quest API (`.quest`'s sequence), never a DB row.
            { "quest", HandleBotsQuestCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "create", HandleBotsCreateCommand, rbac::RBAC_PERM_COMMAND_BOTS_CREATE, Console::Yes },
            // `.bots stage <file>|status` - run a file of `.bots` lines from `Bot.Stage.Dir` on the world update.
            { "stage", HandleBotsStageCommand, rbac::RBAC_PERM_COMMAND_BOTS_STAGE, Console::Yes },
            // `.bots level <bot> <level>` - `.character level` on a named online bot.
            { "level", HandleBotsLevelCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "login",  HandleBotsLoginCommand,  rbac::RBAC_PERM_COMMAND_BOTS_LOGIN,  Console::Yes },
            { "logout", HandleBotsLogoutCommand, rbac::RBAC_PERM_COMMAND_BOTS_LOGOUT, Console::Yes },
            { "delete", HandleBotsDeleteCommand, rbac::RBAC_PERM_COMMAND_BOTS_DELETE, Console::Yes },
            { "invite", HandleBotsInviteCommand, rbac::RBAC_PERM_COMMAND_BOTS_INVITE, Console::Yes },
            { "list",   HandleBotsListCommand,   rbac::RBAC_PERM_COMMAND_BOTS_LIST,   Console::Yes },
            // `.bots stuck [all]` is the questing stalled-bot list; `.bots stuck group ...` is the group stuck ledger.
            { "stuck", botsStuckCommandTable },
            { "target", HandleBotsTargetCommand, rbac::RBAC_PERM_COMMAND_BOTS_LIST, Console::Yes },
            { "coverage", HandleBotsCoverageCommand, rbac::RBAC_PERM_COMMAND_BOTS_LIST, Console::Yes },
            { "goal",   HandleBotsGoalCommand,   rbac::RBAC_PERM_COMMAND_BOTS_GOAL,   Console::Yes },
            { "rotation", HandleBotsRotationCommand, rbac::RBAC_PERM_COMMAND_BOTS_ROTATION, Console::Yes },
            { "strategy", HandleBotsStrategyCommand, rbac::RBAC_PERM_COMMAND_BOTS_STRATEGY, Console::Yes },
            // Staging verbs for acceptance runs: act on a named online bot, since the
            // console has no selection for `.cast`/`.modify`.
            { "cast", HandleBotsCastCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "knows", HandleBotsKnowsCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "traitcheck", HandleBotsTraitCheckCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "dmgmods", HandleBotsDmgModsCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "stats", HandleBotsStatsCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "set", HandleBotsSetCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            // The projected-health heal's staging - a damage rate, an enemy cast bar, a melee.
            { "hurt", HandleBotsHurtCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            // `.bots kill <bot> [<bot> ...]`: the bots die at once, in one call (forced deaths for a battle res test).
            { "kill", HandleBotsKillCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "enemycast", HandleBotsEnemyCastCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            // `.bots dummies <bot> <count> [entry] [radius] [seconds] [dmgPct] [healthTimes]`: a pack of rooted enemies around a point
            // in front of the bot, engaged with the bot and its group (a staged area-damage check).
            { "dummies", HandleBotsDummiesCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            // The console's `.damage` for a HEALTH_PCT staging - an enemy near a bot set to a health percent.
            { "enemyhp", HandleBotsEnemyHpCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            // `.bots prey <bot> status|table|accept <quest>|use|complete`: one step of a Prey hunt, done by the bot as a client does it.
            { "prey", HandleBotsPreyCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "open", HandleBotsOpenCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "combat", HandleBotsCombatCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            // The party enemy ability timeline.
            { "timeline", HandleBotsTimelineCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "spec", HandleBotsSpecCommand, rbac::RBAC_PERM_COMMAND_BOTS_SPEC, Console::Yes },
            // `.bots talents <bot> [<build>|clear|list]` - a named talent build (client export string) in
            // place of the spec's build, kept per character until cleared.
            { "talents", HandleBotsTalentsCommand, rbac::RBAC_PERM_COMMAND_BOTS_SPEC, Console::Yes },
            { "problems", HandleBotsProblemsCommand, rbac::RBAC_PERM_COMMAND_BOTS_PROBLEMS, Console::Yes },
            { "gear", HandleBotsGearCommand, rbac::RBAC_PERM_COMMAND_BOTS_GEAR, Console::Yes },
            // The destination is read from the trailing text: the argument list
            // mixes coordinate and named forms, which one argument list cannot
            // express (see the handler).
            { "teleport", HandleBotsTeleportCommand, rbac::RBAC_PERM_COMMAND_BOTS_TELEPORT, Console::Yes },
            // `.bots difficulty <bot> <DifficultyID>` - the raid difficulty the bot and its group enter a raid at, as the
            // client's raid difficulty menu sets it (staging for a teleport into a raid instance).
            { "difficulty", HandleBotsDifficultyCommand, rbac::RBAC_PERM_COMMAND_BOTS_TELEPORT, Console::Yes },
            { "unbind", HandleBotsUnbindCommand, rbac::RBAC_PERM_COMMAND_BOTS_TELEPORT, Console::Yes },
            { "summon", HandleBotsSummonCommand, rbac::RBAC_PERM_COMMAND_BOTS_SUMMON, Console::Yes },
            { "position", HandleBotsPositionCommand, rbac::RBAC_PERM_COMMAND_BOTS_POSITION, Console::Yes },
            // The surfaces at a point, top-down, with what the core reads on each (read-only).
            { "floors", HandleBotsFloorsCommand, rbac::RBAC_PERM_COMMAND_BOTS_POSITION, Console::Yes },
            { "wmoscan", HandleBotsWmoScanCommand, rbac::RBAC_PERM_COMMAND_BOTS_POSITION, Console::Yes },
            // The two-way eye-height sight test between two points, per direction and per collision kind (read-only).
            { "eyes", HandleBotsEyesCommand, rbac::RBAC_PERM_COMMAND_BOTS_POSITION, Console::Yes },
            // The under-the-world scan of the roster (read-only) and the exact-point staging teleport.
            { "underworld", HandleBotsUnderworldCommand, rbac::RBAC_PERM_COMMAND_BOTS_UNDERWORLD, Console::Yes },
            // Staging - drive the routed hop's mount + MoveToArriving to a point, with a collision sample.
            { "moveto", HandleBotsMoveToCommand, rbac::RBAC_PERM_COMMAND_BOTS_PLACE, Console::Yes },
            { "place", HandleBotsPlaceCommand, rbac::RBAC_PERM_COMMAND_BOTS_PLACE, Console::Yes },
            // Stage a raid target icon on a creature of the bot's party map.
            { "mark", HandleBotsMarkCommand, rbac::RBAC_PERM_COMMAND_BOTS_MARK, Console::Yes },
            // The invoking GM's camera rides a bot (`Player::SetViewpoint`), across the bot's map changes.
            { "view", HandleBotsViewCommand, rbac::RBAC_PERM_COMMAND_BOTS_VIEW, Console::No },
            { "save", HandleBotsSaveCommand, rbac::RBAC_PERM_COMMAND_BOTS_SAVE, Console::Yes },
            // Clear a guide-step stop (`bot_stopped`) - the bot is auto-loginable again.
            // Per-bot pool mode, auto or staged.
            { "mode", HandleBotsModeCommand, rbac::RBAC_PERM_COMMAND_BOTS_MODE, Console::Yes },
            { "resume", HandleBotsResumeCommand, rbac::RBAC_PERM_COMMAND_BOTS_RESUME, Console::Yes },
            { "self", HandleBotsSelfCommand, rbac::RBAC_PERM_COMMAND_BOTS_SELF, Console::Yes },
            { "chromietime", HandleBotsChromieTimeCommand, rbac::RBAC_PERM_COMMAND_BOTS_CHROMIE_TIME, Console::Yes },
            { "scaling", HandleBotsScalingCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "lootscale", HandleBotsLootScaleCommand, rbac::RBAC_PERM_COMMAND_BOTS_SCALING, Console::Yes },
            { "dungeon", HandleBotsDungeonCommand, rbac::RBAC_PERM_COMMAND_BOTS_DUNGEON, Console::Yes },
            { "atboss", HandleBotsAtBossCommand, rbac::RBAC_PERM_COMMAND_BOTS_DUNGEON, Console::Yes },
            { "afterboss", HandleBotsAfterBossCommand, rbac::RBAC_PERM_COMMAND_BOTS_DUNGEON, Console::Yes },
            { "navlinks", HandleBotsNavLinksCommand, rbac::RBAC_PERM_COMMAND_BOTS_NAVLINKS, Console::Yes },
            { "encounter", HandleBotsEncounterCommand, rbac::RBAC_PERM_COMMAND_BOTS_NAVLINKS, Console::Yes },
            { "give", HandleBotsGiveCommand, rbac::RBAC_PERM_COMMAND_BOTS_GIVE, Console::Yes },
            { "rest", HandleBotsRestCommand, rbac::RBAC_PERM_COMMAND_BOTS_REST, Console::Yes },
            { "aura", HandleBotsAuraCommand, rbac::RBAC_PERM_COMMAND_BOTS_AURA, Console::Yes },
            { "perf", HandleBotsPerfCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
            { "walkcheck", HandleBotsWalkCheckCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
            { "walkstats", HandleBotsWalkStatsCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
            { "walkprobe", HandleBotsWalkProbeCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
            // Dry run of TryFlyTo's flight plan (read-only).
            { "flyplan", HandleBotsFlyPlanCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
            { "navpath", HandleBotsNavPathCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
            { "liquidscan", HandleBotsLiquidScanCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
            { "unitpos", HandleBotsUnitPosCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
            { "widepath", HandleBotsWidePathCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
            { "islandreload", HandleBotsIslandReloadCommand, rbac::RBAC_PERM_COMMAND_BOTS_PERF, Console::Yes },
            // The hazard probe's own namespace: it answers "what would the
            // ground half do with this" without a fight. It reuses `.bots
            // scaling`'s permission on purpose - that is the other read-only
            // diagnostic, and it is already in `auth.rbac_permissions`, so the
            // probe needs no auth migration (the console, which is how it is
            // driven, bypasses RBAC entirely).
            { "sim", botsSimCommandTable },
            { "router", botsRouterCommandTable },
            { "eventlog", botsEventLogCommandTable },
        };

        static ChatCommandTable wthCommandTable =
        {
            { "get",  HandleWthGetCommand,  rbac::RBAC_PERM_COMMAND_WTH, Console::Yes },
            { "eval", HandleWthEvalCommand, rbac::RBAC_PERM_COMMAND_WTH, Console::Yes },
            { "do",    HandleWthDoCommand,    rbac::RBAC_PERM_COMMAND_WTH, Console::Yes },
        };

        static ChatCommandTable commandTable =
        {
            { "bots", botsCommandTable },
            { "wth", wthCommandTable },
        };

        return commandTable;
    }

    static bool WthSend(ChatHandler* handler, std::string_view name, std::string_view verb, std::string_view payload, char const* prefix = BotWth::REQUEST_PREFIX)
    {
        std::string n(name);
        if (!normalizePlayerName(n))
        {
            handler->SendSysMessage("wth: bad player name");
            handler->SetSentErrorMessage(true);
            return false;
        }
        Player* target = ObjectAccessor::FindConnectedPlayerByName(n);
        if (!target)
        {
            handler->SendSysMessage(Trinity::StringFormat("wth: player '{}' is not online", n));
            handler->SetSentErrorMessage(true);
            return false;
        }
        std::string error;
        uint32 id = BotWth::SendRequest(target, verb, payload, error, prefix);
        if (!id)
        {
            handler->SendSysMessage(Trinity::StringFormat("wth: {}", error));
            handler->SetSentErrorMessage(true);
            return false;
        }
        handler->SendSysMessage(Trinity::StringFormat("wth req={} -> {} ({})", id, target->GetName(), verb));
        return true;
    }

    // .wth get <player> <query> [args]
    static bool HandleWthGetCommand(ChatHandler* handler, std::string_view name, std::string_view query, Tail args)
    {
        return WthSend(handler, name, query, std::string_view(args));
    }

    // .wth eval <player> <lua>
    static bool HandleWthEvalCommand(ChatHandler* handler, std::string_view name, Tail lua)
    {
        return WthSend(handler, name, "eval", std::string_view(lua));
    }

    // .wth do <player> <action> [args]  (secure carrier, fixed actions: target <unitOrName>, cleartarget,
    // powerarm, powertrace (mana trace, UnitPower is secret to addon code), spec <index>, placeaction <spell> <slot>,
    // targethealth (the target's health and max health, UnitHealth is secret to addon code), meterreset (clears
    // the damage meter's sessions untainted), uistate (the meter's session count and the recording UI's CVars)
    static bool HandleWthDoCommand(ChatHandler* handler, std::string_view name, std::string_view action, Tail args)
    {
        if (action != "target" && action != "cleartarget" && action != "powerarm" && action != "powertrace"
            && action != "spec" && action != "placeaction" && action != "targethealth" && action != "meterreset"
            && action != "uistate")
        {
            handler->SendSysMessage("wth: unknown action (target <unitOrName> | cleartarget | powerarm | powertrace | spec <index> | placeaction <spell> <slot> | targethealth | meterreset | uistate)");
            handler->SetSentErrorMessage(true);
            return false;
        }
        return WthSend(handler, name, action, std::string_view(args), BotWth::SECURE_PREFIX);
    }

    static bool HandleBotsLoginCommand(ChatHandler* handler, std::string_view botName)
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

    // .bots stage <file> | check <file> | status | save <file> <char>[,...] [as <Name>[,...]]
    static bool HandleBotsStageCommand(ChatHandler* handler, Tail tail)
    {
        std::string_view const arg = tail;
        if (arg == "status")
        {
            for (std::string const& line : sBotStageMgr->Status())
                handler->SendSysMessage(line);
            return true;
        }
        if (arg.starts_with("save ") || arg == "save")
        {
            std::string error, started;
            if (!sBotStageMgr->StartSave(std::string(arg.substr(std::min<size_t>(arg.size(), 5))), error, started))
            {
                handler->SendSysMessage(error);
                handler->SetSentErrorMessage(true);
                return false;
            }
            handler->SendSysMessage(started);
            return true;
        }
        if (arg.starts_with("check ") || arg == "check")
        {
            std::vector<std::string> lines;
            bool const ok = sBotStageMgr->Check(std::string(arg.substr(std::min<size_t>(arg.size(), 6))), lines);
            for (std::string const& line : lines)
                handler->SendSysMessage(line);
            if (!ok)
                handler->SetSentErrorMessage(true);
            return ok;
        }

        std::string error, started;
        if (!sBotStageMgr->Start(std::string(arg), error, started))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }
        handler->SendSysMessage(started);
        return true;
    }

    // `.bots raid seat <Name>[,<Name>...] <subgroup 1-8>` - moves the named members of one raid group into a
    // subgroup, each swapping places with a member of that subgroup who is not named; prints the subgroup table.
    // `.bots controller strategy [auto|boss|split] [instanceId]`: the walking-add strategy the target lane uses on an
    // instance's controller (every controller when no instance is named; with no mode, each one's current setting): auto
    // lets the projection decide, boss forces boss-through, split forces the add split.
    static bool HandleBotsControllerStrategyCommand(ChatHandler* handler, Optional<std::string_view> mode, Optional<uint32> instanceId)
    {
        Optional<BotTargetBoard::Forced> force;
        if (mode)
        {
            if (*mode == "auto")
                force = BotTargetBoard::Forced::Auto;
            else if (*mode == "boss")
                force = BotTargetBoard::Forced::Boss;
            else if (*mode == "split")
                force = BotTargetBoard::Forced::Split;
            else
            {
                handler->SendSysMessage("Usage: .bots controller strategy [auto|boss|split] [instanceId]");
                handler->SetSentErrorMessage(true);
                return false;
            }
        }
        auto name = [](BotTargetBoard::Forced value)
        {
            return value == BotTargetBoard::Forced::Boss ? "boss" : value == BotTargetBoard::Forced::Split ? "split" : "auto";
        };
        uint32 count = 0;
        for (std::shared_ptr<BotInstanceController> const& controller : sBotMgr->GetInstanceRegistry().All())
        {
            if (instanceId && controller->GetInstanceId() != *instanceId)
                continue;
            BotInstanceController::Lock const lock(*controller);
            if (!lock.Owns())
                continue;
            if (force)
                controller->TargetBoard().Force = *force;
            handler->PSendSysMessage("Controller strategy: instance %u map %u: %s", controller->GetInstanceId(), controller->GetMapId(),
                name(controller->TargetBoard().Force));
            ++count;
        }
        handler->PSendSysMessage("Controller strategy: %u instance(s)%s", count, force ? " set" : "");
        return true;
    }

    // `.bots controller model [reload | <bot>]`: the learned output tables' row counts (`reload` re-reads them first); with a
    // bot's name, its damage and healing projection with the row each came from.
    static bool HandleBotsControllerModelCommand(ChatHandler* handler, Optional<std::string_view> what)
    {
        if (what && StringEqualI(*what, "reload"))
            sBotOutputModel->Load();
        else if (what)
        {
            Player* const bot = FindStagedBot(handler, *what);
            if (!bot)
                return false;
            auto line = [&](char const* kind, BotOutputModel::Projection const& p)
            {
                handler->PSendSysMessage("Output model: %s %s spec %u build '%s' x %.1f -> %.0f/s (spread %.0f, %s)", bot->GetName().c_str(), kind,
                    uint32(bot->GetPrimarySpecialization()), BotOutputModel::Store::BuildKeyOf(bot).c_str(), p.X, p.Rate, p.Spread, p.Source);
            };
            line("damage", sBotOutputModel->Damage(bot));
            line("healing", sBotOutputModel->Healing(bot));
        }
        handler->PSendSysMessage("Output model: %u damage rows, %u healing rows, %u rite rows", uint32(sBotOutputModel->DamageRows()),
            uint32(sBotOutputModel->HealingRows()), uint32(sBotOutputModel->RiteRows()));
        return true;
    }

    static bool HandleBotsRaidSeatCommand(ChatHandler* handler, std::string_view names, uint8 subgroup)
    {
        if (subgroup < 1 || subgroup > MAX_RAID_SUBGROUPS)
        {
            handler->SendSysMessage("The subgroup is 1-8.");
            handler->SetSentErrorMessage(true);
            return false;
        }

        std::vector<Player*> seats;
        Group* group = nullptr;
        for (std::string_view name : Trinity::Tokenize(names, ',', false))
        {
            Player* bot = FindStagedBot(handler, name);
            if (!bot)
                return false;
            if (!bot->GetGroup() || !bot->GetGroup()->isRaidGroup() || (group && bot->GetGroup() != group))
            {
                handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is not in the same raid group.", bot->GetName()));
                handler->SetSentErrorMessage(true);
                return false;
            }
            group = bot->GetGroup();
            seats.push_back(bot);
        }
        if (!group)
            return false;

        uint8 const target = uint8(subgroup - 1);
        for (Player* bot : seats)
        {
            uint8 const from = group->GetMemberGroup(bot->GetGUID());
            if (from == target)
                continue;
            ObjectGuid displaced;
            for (Group::MemberSlot const& slot : group->GetMemberSlots())
            {
                if (slot.group != target)
                    continue;
                bool const named = std::any_of(seats.begin(), seats.end(), [&](Player const* seat) { return seat->GetGUID() == slot.guid; });
                if (!named)
                {
                    displaced = slot.guid;
                    break;
                }
            }
            if (displaced.IsEmpty())
            {
                handler->SendSysMessage(Trinity::StringFormat("Subgroup {} holds only named members; '{}' stays in subgroup {}.", subgroup, bot->GetName(), from + 1));
                handler->SetSentErrorMessage(true);
                return false;
            }
            group->SwapMembersGroups(bot->GetGUID(), displaced);
            TC_LOG_INFO("bots", "Raid seat: {} moved subgroup {} -> {}, swapped with {}", bot->GetName(), from + 1, subgroup, displaced.ToString());
        }

        for (uint8 sub = 0; sub < MAX_RAID_SUBGROUPS; ++sub)
        {
            std::string line;
            for (Group::MemberSlot const& slot : group->GetMemberSlots())
                if (slot.group == sub)
                    line += (line.empty() ? "" : ", ") + slot.name;
            if (!line.empty())
                handler->SendSysMessage(Trinity::StringFormat("Subgroup {}: {}", sub + 1, line));
        }
        return true;
    }

    // .bots level <bot> <level>: `Player::GiveLevel` and the follow-ups `.character level` runs on an online target.
    static bool HandleBotsLevelCommand(ChatHandler* handler, std::string_view botName, int16 level)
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

    static bool HandleBotsCreateCommand(ChatHandler* handler, std::string_view botName,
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

    // Questing bots that are not making progress (`.bots stuck [all]`).
    // .bots guide cond <stepId> [botName]
    // Each role's rows of one compiled guide step evaluated against a bot (the named one, else the
    // selected player): kind/args, value (true/false/unknown) and the role result.
    static bool HandleBotsGuideCondCommand(ChatHandler* handler, uint32 stepId, Optional<std::string_view> botName)
    {
        Player* bot = botName ? ObjectAccessor::FindConnectedPlayerByName(std::string(*botName)) : handler->getSelectedPlayer();
        if (!bot)
        {
            handler->SendSysMessage("No such bot online (name one, or select it).");
            handler->SetSentErrorMessage(true);
            return false;
        }

        BotGuideStep const* step = sBotGuideMgr->FindStepById(stepId, bot);
        if (!step)
        {
            handler->PSendSysMessage("No guide step %u.", stepId);
            handler->SetSentErrorMessage(true);
            return false;
        }

        handler->PSendSysMessage("Step %u (quest %u, %zu condition rows%s) for bot '%s':", stepId, step->QuestId,
            step->Conditions.size(), step->Bound ? ", bound" : "", bot->GetName().c_str());
        struct RoleInfo { BotGuideStepCondition::Role Role; char const* Name; bool Unknown; };
        for (RoleInfo const& ri : { RoleInfo{ BotGuideStepCondition::Role::Only, "only", true },
            RoleInfo{ BotGuideStepCondition::Role::Future, "future", true },
            RoleInfo{ BotGuideStepCondition::Role::Complete,
                step->Bound ? "complete (bound row: the controller's done rule)" : "complete (unbound row: OR with the action's done rule)", false } })
        {
            std::string trace, failing;
            bool any = false;
            for (BotGuideStepCondition const& c : step->Conditions)
                any = any || c.StepRole == ri.Role;
            if (!any)
                continue;
            bool const ok = (ri.Role == BotGuideStepCondition::Role::Complete && step->Bound)
                ? EvaluateBotGuideBoundDone(bot, *step, &trace, &failing)
                : EvaluateBotGuideRole(bot, *step, ri.Role, ri.Unknown, false, &trace, &failing);
            handler->PSendSysMessage("%s: %s", ri.Name, ok ? "PASS" : "FAIL");
            handler->SendSysMessage(trace);
        }
        return true;
    }

    // .bots guide condstats : the per-kind true/false/unknown totals of the |only/|future evaluator
    static bool HandleBotsGuideCondStatsCommand(ChatHandler* handler)
    {
        handler->PSendSysMessage("Guide conditions (kind=true/false/unknown): %s", BotGuideCondCounterSummary().c_str());
        return true;
    }

    static bool HandleBotsStuckCommand(ChatHandler* handler, Optional<std::string_view> mode)
    {
        bool const all = mode && *mode == "all";
        uint32 levelLimit = 0, stepLimit = 0;
        std::vector<BotQuestMgr::StuckInfo> infos = sBotQuestMgr->GetStuckInfos(levelLimit, stepLimit);
        std::erase_if(infos, [all](BotQuestMgr::StuckInfo const& i) { return !all && !i.LevelStalled && !i.StepStalled; });
        std::ranges::sort(infos, [](BotQuestMgr::StuckInfo const& a, BotQuestMgr::StuckInfo const& b) { return a.LevelMinutes > b.LevelMinutes; });
        handler->PSendSysMessage("Stuck bots (level>%u min step>%u min): %u %s",
            levelLimit, stepLimit, uint32(infos.size()), all ? "eligible" : "flagged");
        for (BotQuestMgr::StuckInfo const& i : infos)
            handler->PSendSysMessage("%s%s level %u, %u min at level, guide %s step %u, step dwell %u min",
                (i.LevelStalled || i.StepStalled) ? "[stuck] " : "", i.Name.c_str(), uint32(i.Level),
                i.LevelMinutes, i.GuideKey.c_str(), i.Step, i.DwellMinutes);
        return true;
    }

    static bool HandleBotsCoverageCommand(ChatHandler* handler)
    {
        BotPoolCoverage const coverage = sBotPoolMgr->GetCoverage();
        handler->PSendSysMessage("Bot pool covers %u/%u Alliance race/class combination(s).", coverage.Covered, coverage.Total);
        for (std::pair<uint8, uint8> const& pair : coverage.Missing)
            handler->PSendSysMessage("Missing: race %u class %u", uint32(pair.first), uint32(pair.second));
        return true;
    }

    static bool HandleBotsListCommand(ChatHandler* handler)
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

    // The target layer's live state for one bot - situation and score, the block that
    // plays, the last decision, the candidate counts and the retreat projection.
    static bool HandleBotsTargetCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> verb,
        Optional<std::string_view> restWord, Optional<uint32> restSeconds)
    {
        std::string normalized(botName);
        CharacterCacheEntry const* entry = normalizePlayerName(normalized) ? sCharacterCache->GetCharacterCacheByName(normalized) : nullptr;
        WorldSession* session = entry ? sBotMgr->GetBotSession(entry->Guid) : nullptr;
        Player* bot = session ? session->GetPlayer() : nullptr;
        if (!bot)
        {
            handler->SendSysMessage(Trinity::StringFormat("No online bot named '{}'.", botName));
            handler->SetSentErrorMessage(true);
            return false;
        }
        // `.bots target <name> leave` starts the grab_and_go leaving phase by hand (a staged test).
        if (verb && StringEqualI(*verb, "leave"))
        {
            std::string error;
            if (!sBotQuestMgr->ForceLeave(bot, error))
            {
                handler->SendSysMessage(Trinity::StringFormat("Bot '{}' does not leave: {}.", bot->GetName(), error));
                handler->SetSentErrorMessage(true);
                return false;
            }
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is leaving (after_grab, console).", bot->GetName()));
            return true;
        }
        // `.bots target <name> victim [rest <seconds>]` gives an out-of-combat bot a victim it never fought
        // (Attack without melee or a cast: the state a line-of-sight-refused pull leaves) and, with `rest <s>`, opens a
        // forced rest in the same handler, so no rotation tick runs between the two.
        if (verb && StringEqualI(*verb, "victim"))
        {
            bool const withRest = restWord && StringEqualI(*restWord, "rest");
            // `.bots target <bot> victim spawn <spawnId>` names the creature and engages it with the bot (the
            // state a pulled aggro leaves: the swing on), for a staged unreachable-creature check or a training dummy.
            bool const bySpawn = restWord && StringEqualI(*restWord, "spawn");
            if (bySpawn)
            {
                Creature* creature = restSeconds ? bot->GetMap()->GetCreatureBySpawnId(*restSeconds) : nullptr;
                if (!creature || !creature->IsAlive())
                {
                    handler->SendSysMessage("Usage: .bots target <bot> victim spawn <spawnId> (a living creature on the bot's map)");
                    handler->SetSentErrorMessage(true);
                    return false;
                }
                bot->Attack(creature, true);
                creature->EngageWithTarget(bot);
                std::string const said = Trinity::StringFormat("Bot '{}' victim '{}' (entry {}, spawn {}, {:.1f} yd); creature in combat {}, its victim {}",
                    bot->GetName(), creature->GetName(), creature->GetEntry(), *restSeconds, bot->GetDistance(creature),
                    creature->IsInCombat() ? 1 : 0, creature->GetVictim() ? creature->GetVictim()->GetName() : std::string("none"));
                handler->SendSysMessage(said);
                BotEvent("Debug", "test", "target").Bot(bot).By("gm").UInt("victim_entry", creature->GetEntry()).UInt("victim_spawn", *restSeconds)
                    .Str("victim_guid", creature->GetGUID().ToString()).Real("distance", bot->GetDistance(creature)).Emit();
                return true;
            }
            if ((restWord && !withRest) || (withRest && !restSeconds))
            {
                handler->SendSysMessage("Usage: .bots target <bot> victim [rest <seconds>]");
                handler->SetSentErrorMessage(true);
                return false;
            }
            if (bot->IsInCombat() || !bot->IsAlive())
            {
                handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is {}; no victim.", bot->GetName(), bot->IsAlive() ? "in combat" : "dead"));
                handler->SetSentErrorMessage(true);
                return false;
            }
            std::list<Creature*> creatures;
            FindCreatureOptions options;
            options.IsAlive = FindCreatureAliveState::Alive;
            bot->GetCreatureListWithOptionsInGrid(creatures, 40.0f, options);
            Creature* victim = nullptr;
            for (Creature* creature : creatures)
                if (creature && creature->IsAlive() && bot->IsValidAttackTarget(creature)
                    && (!victim || bot->GetDistance(creature) < bot->GetDistance(victim)))
                    victim = creature;
            if (!victim)
            {
                handler->SendSysMessage(Trinity::StringFormat("Bot '{}' has no living attackable creature within 40 yd.", bot->GetName()));
                handler->SetSentErrorMessage(true);
                return false;
            }
            // Unit::Attack refuses a mounted player: a travelling bot is set down first, as a pull would.
            bool const wasMounted = bot->IsMounted();
            if (wasMounted)
                bot->RemoveAurasByType(SPELL_AURA_MOUNTED);
            if (bot->GetVictim() != victim && !bot->Attack(victim, false))
            {
                handler->SendSysMessage(Trinity::StringFormat("Bot '{}' could not take '{}' as its victim (mounted {}, victim now {}, target evading {}).",
                    bot->GetName(), victim->GetName(), bot->IsMounted() ? 1 : 0, bot->GetVictim() ? bot->GetVictim()->GetName() : std::string("none"),
                    victim->IsEvadingAttacks() ? 1 : 0));
                handler->SetSentErrorMessage(true);
                return false;
            }
            std::string const said = Trinity::StringFormat("Bot '{}' victim '{}' (entry {}, guid {}, {:.1f} yd), in combat {}, dismounted {}",
                bot->GetName(), victim->GetName(), victim->GetEntry(), victim->GetGUID().ToString(), bot->GetDistance(victim), bot->IsInCombat() ? 1 : 0,
                wasMounted ? 1 : 0);
            handler->SendSysMessage(said);
            BotEvent("Debug", "test", "target").Bot(bot).By("gm").UInt("victim_entry", victim->GetEntry())
                .Str("victim_guid", victim->GetGUID().ToString()).Real("distance", bot->GetDistance(victim))
                .Bool("in_combat", bot->IsInCombat()).Bool("dismounted", wasMounted).Emit();
            if (withRest)
            {
                uint32 const wanted = std::clamp<uint32>(*restSeconds, 1, 600);
                std::string refused;
                if (!sBotQuestMgr->ForceRest(bot, wanted, &refused))
                {
                    handler->SendSysMessage(Trinity::StringFormat("Bot '{}' refused the rest: {}.", bot->GetName(), refused.empty() ? "no quest state" : refused));
                    handler->SetSentErrorMessage(true);
                    return false;
                }
                handler->SendSysMessage(Trinity::StringFormat("Bot '{}' rests for {} s; victim now {}.", bot->GetName(), wanted,
                    bot->GetVictim() ? bot->GetVictim()->GetName() : std::string("none")));
            }
            return true;
        }
        std::string const text = sBotQuestMgr->DescribeTargetLayer(bot);
        if (text.empty())
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' has no quest state, so no target layer.", bot->GetName()));
            return true;
        }
        std::istringstream lines(text);
        std::string line;
        while (std::getline(lines, line))
        {
            handler->SendSysMessage(Trinity::StringFormat("target '{}': {}", bot->GetName(), line));
        }
        return true;
    }

    static bool HandleBotsLogoutCommand(ChatHandler* handler, std::string_view botName)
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

    static bool HandleBotsDeleteCommand(ChatHandler* handler, std::string_view botName)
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

    // .bots invite <bot> [<leader>]: in game the invoking player invites; from the console an online bot named <leader> invites, through the same invite path.
    static bool HandleBotsInviteCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> leaderName)
    {
        Player* player = handler->GetSession() ? handler->GetPlayer() : nullptr;
        if (leaderName)
        {
            player = ObjectAccessor::FindConnectedPlayerByName(*leaderName);
            if (!player)
            {
                handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is not online.", *leaderName));
                handler->SetSentErrorMessage(true);
                return false;
            }
        }
        if (!player)
        {
            handler->SendSysMessage("Usage from the console: .bots invite <bot> <leader> (the leader is an online character).");
            handler->SetSentErrorMessage(true);
            return false;
        }

        std::string error;
        if (!sBotMgr->InviteBotToGroup(player, std::string(botName), error))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' has been invited and joined your group.", botName));
        return true;
    }

    static bool HandleBotsGoalCommand(ChatHandler* handler, std::string_view botName, std::string_view goalName)
    {
        Optional<BotGoal> goal = ParseBotGoal(std::string(goalName));
        if (!goal)
        {
            handler->SendSysMessage("Unknown goal. Valid goals: none, leveling, questing, raiding, dungeoning, pvping.");
            handler->SetSentErrorMessage(true);
            return false;
        }

        std::string error;
        if (!sBotMgr->SetBotGoalByName(std::string(botName), *goal, error))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' goal set to '{}'.", botName, GetBotGoalName(*goal)));
        return true;
    }

    static bool HandleBotsRotationCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> const& specArg)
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

        if (!specArg)
        {
            uint32 const primary = bot ? uint32(bot->GetPrimarySpecialization()) : sBotSpecMgr->GetKnownSpec(entry->Guid);
            handler->SendSysMessage(sBotRotationMgr->DescribeRotation(normalized, entry->Guid, entry->Class,
                bot ? bot->GetLevel() : entry->Level, primary));
            return true;
        }

        std::string error;
        Optional<uint32> spec = sBotRotationMgr->ParseRotationSpec(*specArg, bot, error);
        if (!spec)
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (sBotMgr->SetBotRotationByName(normalized, *spec, error))
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' rotation set to '{}'.",
                botName, *spec ? BotRotationMgr::GetSpecName(*spec) : "auto"));
            return true;
        }

        handler->SendSysMessage(error);
        handler->SetSentErrorMessage(true);
        return false;
    }

    /// `.bots strategy <botname> [<name>]` - show the strategy a bot plays and
    /// its combat-policy rules, or set the persisted per-bot override.
    /// `auto` returns the bot to the `Bot.Rotation.Strategy` config
    /// default. The override is what lets one bot of a party play a different
    /// strategy from the rest in the same run, so the two can be A/B'd.
    static bool HandleBotsStrategyCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> const& strategyArg)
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

        if (!strategyArg)
        {
            std::string const& stored = sBotRotationMgr->GetStoredBotStrategy(entry->Guid);
            std::string const name = bot ? sBotRotationMgr->GetStrategyName(bot) : stored;
            std::string note = !stored.empty() ? " (per-bot override)"
                : (bot ? std::string(" (the config default)") : std::string());

            handler->PSendSysMessage("Bot '%s' strategy: %s%s", normalized.c_str(),
                name.empty() ? sBotRotationMgr->GetDefaultStrategyName().c_str() : name.c_str(), note.c_str());

            if (BotStrategy const* strategy = sBotRotationMgr->ResolveStrategy(bot))
                handler->SendSysMessage(Trinity::StringFormat("  policy: {}",
                    BotRotationMgr::DescribeStrategyPolicy(strategy->Policy)));

            std::string known;
            for (std::string const& candidate : sBotRotationMgr->GetStrategyNames())
            {
                if (!known.empty())
                    known.append(", ");
                known.append(candidate);
            }
            handler->SendSysMessage(Trinity::StringFormat("  loaded: {} (default '{}'); '.bots strategy {} <name|auto>'",
                known.empty() ? std::string("none") : known, sBotRotationMgr->GetDefaultStrategyName(), normalized));
            return true;
        }

        std::string error;
        Optional<std::string> strategy = sBotRotationMgr->ParseStrategyName(*strategyArg, error);
        if (!strategy)
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (sBotMgr->SetBotStrategyByName(normalized, *strategy, error))
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' strategy set to '{}'.",
                botName, strategy->empty() ? Trinity::StringFormat("auto ({})", sBotRotationMgr->GetDefaultStrategyName()) : *strategy));
            return true;
        }

        handler->SendSysMessage(error);
        handler->SetSentErrorMessage(true);
        return false;
    }

    static std::string DescribeStagedBot(Player* bot)
    {
        return Trinity::StringFormat("{} hp {}/{} mana {}/{} holypower {}", bot->GetName(),
            bot->GetHealth(), bot->GetMaxHealth(), bot->GetPower(POWER_MANA), bot->GetMaxPower(POWER_MANA),
            bot->GetPower(POWER_HOLY_POWER));
    }

    // .bots cast <bot> <spellId> [self|<name>] [<stageHpPct>]  (not triggered: costs are paid, spell scripts run)
    static bool HandleBotsCastCommand(ChatHandler* handler, std::string_view botName, uint32 spellId, Optional<std::string_view> targetName, Optional<uint32> stageHpPct)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(botName);
        if (!bot)
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is not online.", botName));
            handler->SetSentErrorMessage(true);
            return false;
        }
        Unit* target = bot;
        if (targetName && targetName->starts_with("creature:"))
        {
            // creature:<entry>: the nearest alive creature of that entry within 40 yd of the bot.
            target = bot->FindNearestCreature(uint32(std::strtoul(std::string(targetName->substr(9)).c_str(), nullptr, 10)), 40.0f, true);
            if (!target)
            {
                handler->SendSysMessage(Trinity::StringFormat("No creature '{}' near '{}'.", *targetName, botName));
                handler->SetSentErrorMessage(true);
                return false;
            }
        }
        else if (targetName && *targetName != "self")
        {
            target = ObjectAccessor::FindConnectedPlayerByName(*targetName);
            if (!target)
            {
                handler->SendSysMessage(Trinity::StringFormat("Target '{}' is not online.", *targetName));
                handler->SetSentErrorMessage(true);
                return false;
            }
        }
        // Optional trailing hp pct: stage the caster (hp, full mana, 3 Holy Power) in this same
        // handler so a questing bot cannot move them between the console lines.
        if (stageHpPct)
        {
            bot->SetHealth(std::max<uint64>(1, CalculatePct(bot->GetMaxHealth(), *stageHpPct)));
            bot->SetPower(POWER_MANA, bot->GetMaxPower(POWER_MANA));
            bot->SetPower(POWER_HOLY_POWER, 3);
            if (target != bot && target->GetTypeId() == TYPEID_PLAYER && target->GetMapId() == bot->GetMapId())
                target->UpdatePosition(bot->GetPositionX() + 2.0f, bot->GetPositionY(), bot->GetPositionZ() + 0.5f, bot->GetOrientation(), true);
            bot->RemoveAurasDueToSpell(384376); bot->RemoveAurasDueToSpell(31884); // Avenging Wrath adds healing; strip so the base is stable
            bot->InterruptNonMeleeSpells(true);
            bot->GetSpellHistory()->ResetAllCooldowns();
            if (SpellInfo const* gcdInfo = sSpellMgr->GetSpellInfo(spellId, bot->GetMap()->GetDifficultyID())) bot->GetSpellHistory()->CancelGlobalCooldown(gcdInfo);
        }
        std::string const before = DescribeStagedBot(bot);
        SpellCastResult const result = bot->CastSpell(target, spellId, CastSpellExtraArgs(false));
        std::string auras;
        for (auto const& [id, aura] : bot->GetOwnedAuras())
            auras += Trinity::StringFormat("{} ", aura->GetSpellInfo()->Id);
        BotEvent("Debug", "test", "cast").Bot(bot).By("gm").UInt("spell", spellId).Str("target", target->GetName())
            .UInt("result", uint32(result)).Bool("staged", stageHpPct.has_value()).Str("auras", auras).Emit();
        handler->SendSysMessage(Trinity::StringFormat("cast {} on {}: result {} | before: {} | after: {}",
            spellId, target->GetName(), uint32(result), before, DescribeStagedBot(bot)));
        handler->SendSysMessage(Trinity::StringFormat("auras: {}", auras));
        return true;
    }

    static Player* FindOnlineBotForDebug(ChatHandler* handler, std::string_view botName)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(botName);
        if (!bot)
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is not online.", botName));
            handler->SetSentErrorMessage(true);
        }
        return bot;
    }

    // .bots traitcheck <bot>: read-only. Every entry of the active combat trait config: its definition spell, whether
    // the bot knows it and, for a passive spell, whether its aura is applied. Prints the entries that miss either and a total.
    static bool HandleBotsTraitCheckCommand(ChatHandler* handler, std::string_view botName)
    {
        Player* bot = FindOnlineBotForDebug(handler, botName);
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
    static bool HandleBotsStatsCommand(ChatHandler* handler, std::string_view botName)
    {
        Player* bot = FindOnlineBotForDebug(handler, botName);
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

    // .bots dmgmods <bot> <spellId>: read-only. The damage inputs of one spell against the bot's victim (else the
    // nearest Raider's Training Dummy, else the bot): attack and spell power, each damage effect's coefficients and SpellDamageBonusDone result,
    // SpellDamagePctDone, the spell modifier totals and crit chance, then every aura effect whose spell modifier
    // (class mask or label) reaches the spell.
    static bool HandleBotsDmgModsCommand(ChatHandler* handler, std::string_view botName, uint32 spellId)
    {
        Player* bot = FindOnlineBotForDebug(handler, botName);
        if (!bot)
            return false;
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, bot->GetMap()->GetDifficultyID());
        if (!spellInfo)
        {
            handler->SendSysMessage(Trinity::StringFormat("spell {}: no such spell", spellId));
            handler->SetSentErrorMessage(true);
            return false;
        }
        Unit* victim = bot->GetVictim();
        if (!victim)
            victim = bot->FindNearestCreature(31146, 40.0f, true);
        if (!victim)
            victim = bot;
        WeaponAttackType const attType = spellInfo->IsRangedWeaponSpell() && spellInfo->DmgClass != SPELL_DAMAGE_CLASS_MELEE ? RANGED_ATTACK : BASE_ATTACK;
        handler->SendSysMessage(Trinity::StringFormat("{} spell {} '{}' family {} flags {:x}/{:x}/{:x}/{:x} school {} dmgclass {} victim '{}' | ap {:.0f} sp {} crit melee {:.2f} ranged {:.2f} spell {:.2f} vers {:.2f} mastery {:.2f} school_pct_done {:.3f}",
            bot->GetName(), spellId, spellInfo->SpellName->Str[sWorld->GetDefaultDbcLocale()], spellInfo->SpellFamilyName,
            spellInfo->SpellFamilyFlags[0], spellInfo->SpellFamilyFlags[1], spellInfo->SpellFamilyFlags[2], spellInfo->SpellFamilyFlags[3],
            uint32(spellInfo->GetSchoolMask()), uint32(spellInfo->DmgClass), victim->GetName(),
            bot->GetTotalAttackPowerValue(attType), bot->SpellBaseDamageBonusDone(spellInfo->GetSchoolMask()),
            *bot->m_activePlayerData->CritPercentage, *bot->m_activePlayerData->RangedCritPercentage, *bot->m_activePlayerData->SpellCritPercentage,
            bot->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_DONE), *bot->m_activePlayerData->Mastery,
            bot->GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, spellInfo->GetSchoolMask())));
        Item const* mainHand = bot->GetWeaponForAttack(BASE_ATTACK, true);
        float mhMin = 0.0f, mhMax = 0.0f;
        if (mainHand)
            mainHand->GetTemplate()->GetDamage(mainHand->GetItemLevel(bot), mhMin, mhMax);
        handler->SendSysMessage(Trinity::StringFormat("  str {:.0f} agi {:.0f} int {:.0f} | ap base {} pos {} neg {} mult {:.3f} weapon_ap mh {} oh {} ranged {} | mh item {} ilvl {} dmg {:.0f}-{:.0f} delay {}",
            bot->GetStat(STAT_STRENGTH), bot->GetStat(STAT_AGILITY), bot->GetStat(STAT_INTELLECT),
            int32(bot->m_unitData->AttackPower), int32(bot->m_unitData->AttackPowerModPos), int32(bot->m_unitData->AttackPowerModNeg),
            float(bot->m_unitData->AttackPowerMultiplier), int32(bot->m_unitData->MainHandWeaponAttackPower),
            int32(bot->m_unitData->OffHandWeaponAttackPower), int32(bot->m_unitData->RangedWeaponAttackPower),
            mainHand ? mainHand->GetEntry() : 0, mainHand ? mainHand->GetItemLevel(bot) : 0, mhMin, mhMax,
            mainHand ? mainHand->GetTemplate()->GetDelay() : 0));
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            bool const periodic = effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE) || effect.IsAura(SPELL_AURA_PERIODIC_LEECH);
            if (!effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE) && !effect.IsEffect(SPELL_EFFECT_WEAPON_PERCENT_DAMAGE)
                && !effect.IsEffect(SPELL_EFFECT_NORMALIZED_WEAPON_DMG) && !effect.IsEffect(SPELL_EFFECT_WEAPON_DAMAGE) && !periodic)
                continue;
            DamageEffectType const type = periodic ? DOT : SPELL_DIRECT_DAMAGE;
            int32 const base = effect.CalcValue(bot, nullptr, victim);
            int32 const done = bot->SpellDamageBonusDone(victim, spellInfo, base, type, effect);
            handler->SendSysMessage(Trinity::StringFormat("  eff {} effect {} aura {} base {} coef_sp {:.4f} coef_ap {:.4f} -> SpellDamageBonusDone {} pct_done {:.3f}",
                uint32(effect.EffectIndex), uint32(effect.Effect), uint32(effect.ApplyAuraName), base, effect.BonusCoefficient,
                effect.BonusCoefficientFromAP, done, bot->SpellDamagePctDone(victim, spellInfo, type, effect)));
        }
        auto modTotals = [&](SpellModOp op, char const* name)
        {
            float flat = 0.0f, pct = 1.0f;
            bot->GetSpellModValues(spellInfo, op, nullptr, 100.0, &flat, &pct);
            handler->SendSysMessage(Trinity::StringFormat("  spellmod {}: flat {:.2f} pct {:.4f}", name, flat, pct));
        };
        modTotals(SpellModOp::HealingAndDamage, "HealingAndDamage");
        modTotals(SpellModOp::PeriodicHealingAndDamage, "PeriodicHealingAndDamage");
        modTotals(SpellModOp::CritChance, "CritChance");
        modTotals(SpellModOp::CritDamageAndHealing, "CritDamageAndHealing");
        modTotals(SpellModOp::BonusCoefficient, "BonusCoefficient");
        for (auto const& [auraId, app] : bot->GetAppliedAuras())
        {
            Aura const* aura = app->GetBase();
            for (AuraEffect const* aurEff : aura->GetAuraEffects())
            {
                if (!aurEff)
                    continue;
                bool affects = false;
                switch (aurEff->GetAuraType())
                {
                    case SPELL_AURA_ADD_FLAT_MODIFIER:
                    case SPELL_AURA_ADD_PCT_MODIFIER:
                        affects = aurEff->IsAffectingSpell(spellInfo);
                        break;
                    case SPELL_AURA_ADD_FLAT_MODIFIER_BY_SPELL_LABEL:
                    case SPELL_AURA_ADD_PCT_MODIFIER_BY_SPELL_LABEL:
                        affects = spellInfo->HasLabel(aurEff->GetMiscValueB());
                        break;
                    case SPELL_AURA_MOD_DAMAGE_PERCENT_DONE:
                        affects = (aurEff->GetMiscValue() & spellInfo->GetSchoolMask()) != 0;
                        break;
                    default:
                        break;
                }
                if (affects)
                    handler->SendSysMessage(Trinity::StringFormat("  aura {} '{}' eff {} type {} op {} amount {:.2f}", auraId,
                        aura->GetSpellInfo()->SpellName->Str[sWorld->GetDefaultDbcLocale()], uint32(aurEff->GetEffIndex()),
                        uint32(aurEff->GetAuraType()), aurEff->GetMiscValue(), aurEff->GetAmount()));
            }
        }
        // The class set bonus auras the bot carries, whether or not they modify this spell.
        for (auto const& [auraId, app] : bot->GetAppliedAuras())
        {
            std::string_view const name = app->GetBase()->GetSpellInfo()->SpellName->Str[sWorld->GetDefaultDbcLocale()];
            if (name.find("Class Set") != std::string_view::npos)
                handler->SendSysMessage(Trinity::StringFormat("  set aura {} '{}'", auraId, name));
        }
        return true;
    }

    // .bots knows <bot> <spellId>: read-only `Player::HasSpell`. A skill-line spell the core grants
    // on level-up is not a `character_spell` row, so the spellbook is read from the online bot.
    static bool HandleBotsKnowsCommand(ChatHandler* handler, std::string_view botName, uint32 spellId)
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

    // .bots hurt <bot> <hpPctPerSec> <seconds>: `Unit::DealDamage` every 500 ms at that
    // rate of the bot's max health, for that long. The first tick lands now.
    static bool HandleBotsHurtCommand(ChatHandler* handler, std::string_view botName, float pctPerSec, uint32 seconds)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(botName);
        if (!bot)
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is not online.", botName));
            handler->SetSentErrorMessage(true);
            return false;
        }
        if (pctPerSec <= 0.0f || !seconds || !bot->IsAlive())
        {
            handler->SendSysMessage("Usage: .bots hurt <bot> <hpPctPerSec> <seconds> (an alive bot, both above 0)");
            handler->SetSentErrorMessage(true);
            return false;
        }

        uint32 const ticks = seconds * 1000 / BotHealPredict::BUCKET_MS;
        BotEvent("Debug", "test", "hurt").Bot(bot).By("gm").Str("phase", "start").Real("pct_per_s", pctPerSec).UInt("seconds", seconds)
            .UInt("ticks", ticks).UInt("tick_ms", BotHealPredict::BUCKET_MS).Real("hp_pct", bot->GetHealthPct()).Emit();
        BotHurtEvent::Tick(bot, pctPerSec);
        if (ticks > 1)
            bot->m_Events.AddEventAtOffset(new BotHurtEvent(bot, pctPerSec, ticks - 1), Milliseconds(BotHealPredict::BUCKET_MS));
        handler->SendSysMessage(Trinity::StringFormat("hurt {} {:.1f}%/s for {} s: {}", bot->GetName(), pctPerSec, seconds,
            DescribeStagedBot(bot)));
        return true;
    }

    static bool HandleBotsKillCommand(ChatHandler* handler, Tail names)
    {
        std::vector<Player*> bots;
        for (std::string_view const name : Trinity::Tokenize(names, ' ', false))
        {
            Player* bot = ObjectAccessor::FindConnectedPlayerByName(name);
            if (!bot || !sBotMgr->IsBotLoggedIn(bot->GetGUID()) || !bot->IsAlive())
            {
                handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is not online or already dead.", name));
                handler->SetSentErrorMessage(true);
                return false;
            }
            bots.push_back(bot);
        }
        if (bots.empty())
        {
            handler->SendSysMessage("Usage: .bots kill <bot> [<bot> ...]");
            handler->SetSentErrorMessage(true);
            return false;
        }
        for (Player* const bot : bots)
        {
            BotEvent("Debug", "test", "kill").Bot(bot).By("gm").Real("hp_pct", bot->GetHealthPct()).Bool("in_combat", bot->IsInCombat()).Emit();
            Unit::DealDamage(nullptr, bot, uint32(std::min<uint64>(bot->GetHealth(), std::numeric_limits<uint32>::max())), nullptr, DIRECT_DAMAGE,
                SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
            handler->SendSysMessage(Trinity::StringFormat("killed {}: {}", bot->GetName(), bot->IsAlive() ? "still alive" : "dead"));
        }
        return true;
    }

    // .bots enemycast <bot> <creatureEntry> <spellId> [yards]: summon the creature next to the bot
    // (despawned after 30 s), hostile to it, and make it cast <spellId> at the bot - not triggered,
    // so a real cast bar. <spellId> 0: it only melees the bot. Its health is raised twentyfold so the
    // party does not kill it before the cast lands, and a caster stands 30 yd off, so a melee
    // interrupt cannot reach it before a 3 s cast lands.
    static bool HandleBotsEnemyCastCommand(ChatHandler* handler, std::string_view botName, uint32 entry, uint32 spellId, Optional<float> yards)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(botName);
        if (!bot)
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is not online.", botName));
            handler->SetSentErrorMessage(true);
            return false;
        }
        if (!sObjectMgr->GetCreatureTemplate(entry) || (spellId && !sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE)))
        {
            handler->SendSysMessage(Trinity::StringFormat("Unknown creature {} or spell {}.", entry, spellId));
            handler->SetSentErrorMessage(true);
            return false;
        }

        // An optional summon distance (default 30 yd for a cast, 2 yd for a melee), on the bot's facing.
        float const distance = yards ? std::clamp(*yards, 1.0f, 100.0f) : (spellId ? 30.0f : 2.0f);
        Position const pos = bot->GetNearPosition(distance, 0.0f);
        TempSummon* const summon = bot->SummonCreature(entry, pos, TEMPSUMMON_TIMED_DESPAWN, 30s);
        if (!summon)
        {
            handler->SendSysMessage(Trinity::StringFormat("Creature {} could not be summoned.", entry));
            handler->SetSentErrorMessage(true);
            return false;
        }
        summon->SetFaction(FACTION_MONSTER);
        summon->SetMaxHealth(summon->GetMaxHealth() * 20);
        summon->SetFullHealth();
        summon->SetFacingToObject(bot);

        SpellCastResult result = SPELL_CAST_OK;
        if (spellId)
        {
            // Its victim is the bot (so it is one of the bot's attackers), without a melee swing.
            summon->Attack(bot, false);
            result = summon->CastSpell(bot, spellId, false);
        }
        else if (summon->AI())
            summon->AI()->AttackStart(bot);
        else
            summon->Attack(bot, true);

        BotEvent("Debug", "test", "enemycast").Bot(bot).By("gm").UInt("entry", entry).UInt("summon_guid", summon->GetGUID().GetCounter())
            .UInt("level", summon->GetLevel()).UInt("health", summon->GetMaxHealth()).UInt("spell", spellId).Real("yards", distance)
            .Real("hp_pct", bot->GetHealthPct()).UInt("result", uint32(result)).Emit();
        handler->SendSysMessage(Trinity::StringFormat("enemycast {} entry {} spell {} at {:.1f} yd: result {} | {}", bot->GetName(), entry,
            spellId, distance, uint32(result), DescribeStagedBot(bot)));
        return true;
    }

    // .bots timeline <player>: the party's current enemy ability timeline - every entry's fields,
    // each member's survival projection and deliverable healing - as one Server.log line (and the reply).
    static bool HandleBotsTimelineCommand(ChatHandler* handler, std::string_view playerName)
    {
        Player* player = ObjectAccessor::FindConnectedPlayerByName(playerName);
        if (!player)
        {
            handler->SendSysMessage(Trinity::StringFormat("Player '{}' is not online.", playerName));
            handler->SetSentErrorMessage(true);
            return false;
        }
        ObjectGuid const key = player->GetGroup() ? player->GetGroup()->GetGUID() : player->GetGUID();
        std::string const text = sBotTimeline->Describe(sBotTimeline->ListsFor(key), GameTime::GetGameTimeMS());
        TC_LOG_INFO("bots", "{} (party of '{}')", text, player->GetName());
        handler->SendSysMessage(text);
        return true;
    }

    // .bots enemyhp <bot> <creatureEntry> <pct>: the nearest alive creature of <creatureEntry>
    // within 100 yd of the bot is set to <pct> of its health - the console has no selection for
    // `.damage`. The health is set, not dealt, so the creature's drain rate is the party's own damage.
    static bool HandleBotsEnemyHpCommand(ChatHandler* handler, std::string_view botName, uint32 entry, float pct)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(botName);
        if (!bot)
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is not online.", botName));
            handler->SetSentErrorMessage(true);
            return false;
        }
        Creature* const creature = bot->FindNearestCreature(entry, 100.0f, true);
        if (!creature || pct <= 0.0f || pct > 100.0f)
        {
            handler->SendSysMessage(Trinity::StringFormat("No alive creature {} within 100 yd of '{}' (or pct {} not 1..100).", entry, bot->GetName(), pct));
            handler->SetSentErrorMessage(true);
            return false;
        }
        creature->SetHealth(std::max<uint64>(1, uint64(double(creature->GetMaxHealth()) * pct / 100.0)));
        TC_LOG_INFO("bots", "Bot '{}' enemyhp: '{}' (entry {}, guid {}) set to {:.2f}% ({} of {})", bot->GetName(), creature->GetName(),
            entry, creature->GetSpawnId(), creature->GetHealthPct(), creature->GetHealth(), creature->GetMaxHealth());
        handler->SendSysMessage(Trinity::StringFormat("enemyhp '{}' entry {} -> {:.2f}%", creature->GetName(), entry, creature->GetHealthPct()));
        return true;
    }

    // .bots open <bot> <gameobject entry> - the bot clicks the nearest spawned gameobject of that entry
    // within 30 yd as a client does (BotLootMgr::OpenGameObject: its lock spell, else Use) and takes the loot. A creature entry loots the
    // nearest corpse of it instead.
    static bool HandleBotsOpenCommand(ChatHandler* handler, std::string_view botName, uint32 entry)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(botName);
        if (!bot)
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is not online.", botName));
            handler->SetSentErrorMessage(true);
            return false;
        }
        GameObject* go = bot->FindNearestGameObject(entry, 30.0f, true);
        if (Creature* corpse = go ? nullptr : bot->FindNearestCreature(entry, 30.0f, false))
        {
            std::string items;
            if (Loot const* loot = corpse->GetLootForPlayer(bot))
                for (LootItem const& item : loot->items)
                    items += Trinity::StringFormat(" {}{}x{}", item.type == LootItemType::TrackingQuest ? "quest " : "", item.itemid, item.count);
            bool const took = sBotLootMgr->LootCreature(bot, corpse);
            TC_LOG_INFO("bots", "Bot '{}' open: corpse of '{}' (entry {}):{} -> took {}", bot->GetName(), corpse->GetName(), entry, items, took ? 1 : 0);
            handler->SendSysMessage(Trinity::StringFormat("open corpse of '{}' entry {}:{} -> took {}", corpse->GetName(), entry, items, took ? 1 : 0));
            return true;
        }
        if (!go)
        {
            handler->SendSysMessage(Trinity::StringFormat("No spawned gameobject and no corpse {} within 30 yd of '{}'.", entry, bot->GetName()));
            handler->SetSentErrorMessage(true);
            return false;
        }
        std::string outcome;
        bool const took = sBotLootMgr->OpenGameObject(bot, go, outcome);
        TC_LOG_INFO("bots", "Bot '{}' open: '{}' (entry {}, spawn {}) at {:.1f} yd in instance {}: {} -> took {}", bot->GetName(), go->GetName(), entry,
            go->GetSpawnId(), bot->GetDistance(go), bot->GetInstanceId(), outcome, took ? 1 : 0);
        handler->SendSysMessage(Trinity::StringFormat("open '{}' entry {} spawn {}: {} -> took {}", go->GetName(), entry, go->GetSpawnId(), outcome, took ? 1 : 0));
        return true;
    }

    // .bots combat <bot> - the bot's combat state, its and its pet's victim and attackers, and every PvP / PvE combat
    // reference's other unit (what .debug combat prints for a selected unit, from the console).
    static bool HandleBotsCombatCommand(ChatHandler* handler, std::string_view botName)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(botName);
        if (!bot)
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is not online.", botName));
            handler->SetSentErrorMessage(true);
            return false;
        }
        CombatManager const& combat = bot->GetCombatManager();
        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' in combat {} (manager {}), map {} instance {}: {} PvP + {} PvE references", bot->GetName(),
            bot->IsInCombat() ? 1 : 0, combat.HasCombat() ? 1 : 0, bot->GetMapId(), bot->GetInstanceId(), combat.GetPvPCombatRefs().size(), combat.GetPvECombatRefs().size()));
        Unit const* const victim = bot->GetVictim();
        Pet const* const pet = bot->GetPet();
        handler->SendSysMessage(Trinity::StringFormat("victim {}, attackers {}, pet {} victim {} attackers {}", victim ? victim->GetName() : "none",
            bot->getAttackers().size(), pet ? pet->GetName() : "none", pet && pet->GetVictim() ? pet->GetVictim()->GetName() : "none",
            pet ? pet->getAttackers().size() : 0));
        auto describe = [&](char const* kind, CombatReference const* ref)
        {
            Unit const* other = ref->GetOther(bot);
            handler->SendSysMessage(Trinity::StringFormat("[{}] {} entry {} {} alive {} at {:.1f} yd, suppressed {}", kind, other->GetName(), other->GetEntry(),
                other->GetGUID().ToString(), other->IsAlive() ? 1 : 0, bot->GetDistance(other), ref->IsSuppressedFor(bot) ? 1 : 0));
        };
        for (auto const& [guid, ref] : combat.GetPvPCombatRefs())
            describe("PvP", ref);
        for (auto const& [guid, ref] : combat.GetPvECombatRefs())
            describe("PvE", ref);
        return true;
    }

    // .bots set <bot> hp <pct> | power <powerType> <value> | unaura <spellId> | durability <lossPct> | money <copper>
    static Player* FindStagedBot(ChatHandler* handler, std::string_view botName)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(botName);
        if (!bot)
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is not online.", botName));
            handler->SetSentErrorMessage(true);
        }
        return bot;
    }

    // .bots prey <bot> status|table|accept <quest>|use|complete - a Prey hunt's steps through PreyHuntMgr: the bot opens the
    // Hunt Table beside it, accepts a target from it, uses its nearest hunt object in reach (a click, or an attack on a
    // hostile one) and turns the hunt in from the quest log. `status` prints the hunt, the bot's own objects and its open portal.
    static bool HandleBotsPreyCommand(ChatHandler* handler, std::string_view botName, std::string_view action, Optional<uint32> questId)
    {
        static constexpr std::array<char const*, 9> ObjectNames =
        {
            "CoalescingAnguish", "CoalescedAnguish", "Trap", "Remnant", "Ambusher", "AmbushTrail", "WoundedPrey", "Crystal", "Target"
        };
        static constexpr uint32 NPC_HUNT_TABLE = 245824;

        Player* bot = FindStagedBot(handler, botName);
        if (!bot)
            return false;

        auto fail = [&](std::string const& message)
        {
            handler->SendSysMessage(message);
            handler->SetSentErrorMessage(true);
            return false;
        };

        if (action == "status")
        {
            if (GameObject const* portal = sPreyHuntMgr->GetPortal(bot))
                handler->SendSysMessage(Trinity::StringFormat("portal {:.1f} {:.1f} {:.1f} dist {:.1f} {}", portal->GetPositionX(), portal->GetPositionY(), portal->GetPositionZ(),
                    bot->GetExactDist(portal), portal->GetGUID().ToString()));
            Optional<Prey::HuntStatus> const status = sPreyHuntMgr->GetHuntStatus(bot);
            if (!status)
            {
                handler->SendSysMessage(Trinity::StringFormat("prey {}: no hunt, at table {}", bot->GetName(), sPreyHuntMgr->IsAtHuntTable(bot) ? 1 : 0));
                return true;
            }
            handler->SendSysMessage(Trinity::StringFormat("prey {}: quest {} stage {} progress {}/{} in zone {} ambushed {} combat {} alive {} hp {:.0f} crystal {:.1f} {:.1f} {:.1f}",
                bot->GetName(), status->Target->QuestId, uint32(status->Stage), status->Progress, status->MaxProgress, sPreyHuntMgr->IsInHuntZone(bot) ? 1 : 0,
                sPreyHuntMgr->IsAmbushed(bot) ? 1 : 0, bot->IsInCombat() ? 1 : 0, bot->IsAlive() ? 1 : 0, bot->GetHealthPct(),
                status->Target->Crystal.GetPositionX(), status->Target->Crystal.GetPositionY(), status->Target->Crystal.GetPositionZ()));
            for (Prey::HuntObject const& object : sPreyHuntMgr->GetHuntObjects(bot))
                handler->SendSysMessage(Trinity::StringFormat("object {} {:.1f} {:.1f} {:.1f} dist {:.1f} {}", ObjectNames[size_t(object.Type)], object.Pos.GetPositionX(),
                    object.Pos.GetPositionY(), object.Pos.GetPositionZ(), bot->GetExactDist(object.Pos), object.Guid.ToString()));
            return true;
        }

        if (action == "table")
        {
            Creature* table = bot->FindNearestCreature(NPC_HUNT_TABLE, 10.0f);
            if (!table || !table->AI()->OnGossipHello(bot) || !sPreyHuntMgr->IsAtHuntTable(bot))
                return fail(Trinity::StringFormat("prey {}: no Hunt Table in reach", bot->GetName()));
            handler->SendSysMessage(Trinity::StringFormat("prey {}: at the Hunt Table", bot->GetName()));
            return true;
        }

        if (action == "accept" && questId)
        {
            bool const accepted = sPreyHuntMgr->AcceptHunt(bot, *questId);
            TC_LOG_INFO("server.prey", "Prey hunt: {} asks for quest {} at table {}: {}", bot->GetName(), *questId, sPreyHuntMgr->IsAtHuntTable(bot) ? 1 : 0, accepted ? "accepted" : "refused");
            handler->SendSysMessage(Trinity::StringFormat("prey {}: quest {} {}", bot->GetName(), *questId, accepted ? "accepted" : "refused"));
            return true;
        }

        if (action == "complete")
        {
            bool const completed = sPreyHuntMgr->CompleteHunt(bot);
            handler->SendSysMessage(Trinity::StringFormat("prey {}: {}", bot->GetName(), completed ? "turned in" : "nothing to turn in"));
            return true;
        }

        if (action == "use")
        {
            bot->RemoveAurasByType(SPELL_AURA_MOUNTED);
            std::vector<Prey::HuntObject> objects = sPreyHuntMgr->GetHuntObjects(bot);
            std::ranges::sort(objects, {}, [bot](Prey::HuntObject const& object) { return bot->GetExactDist(object.Pos); });
            for (Prey::HuntObject const& object : objects)
            {
                if (object.Type == Prey::ObjectType::AmbushTrail)
                    continue;

                if (object.Type == Prey::ObjectType::Remnant)
                {
                    GameObject* go = ObjectAccessor::GetGameObject(*bot, object.Guid);
                    if (!go || !go->IsWithinDistInMap(bot, INTERACTION_DISTANCE))
                        continue;
                    go->Use(bot);
                }
                else
                {
                    Creature* creature = ObjectAccessor::GetCreature(*bot, object.Guid);
                    if (!creature)
                        continue;
                    if (creature->IsHostileTo(bot))
                        bot->Attack(creature, true);
                    else if (creature->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) && creature->IsWithinDistInMap(bot, creature->GetCombatReach() + 4.0f))
                        creature->HandleSpellClick(bot);
                    else
                        continue;
                }
                handler->SendSysMessage(Trinity::StringFormat("prey {}: used {}", bot->GetName(), ObjectNames[size_t(object.Type)]));
                return true;
            }
            return fail(Trinity::StringFormat("prey {}: no hunt object in reach", bot->GetName()));
        }

        return fail("Usage: .bots prey <bot> status|table|accept <quest>|use|complete");
    }

    static Quest const* FindStagedQuest(ChatHandler* handler, uint32 questId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
        {
            handler->SendSysMessage(Trinity::StringFormat("Quest {} does not exist.", questId));
            handler->SetSentErrorMessage(true);
        }
        return quest;
    }

    static void ReportQuestStatus(ChatHandler* handler, Player* bot, uint32 questId, std::string_view verb)
    {
        QuestStatus const st = bot->GetQuestStatus(questId);
        BotEvent("Guide", "quest", "staged").Bot(bot).By("gm").UInt("quest", questId).Str("verb", verb).UInt("status", uint32(st)).Emit();
        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' quest {} {}: status {} ({})", bot->GetName(), questId, verb,
            uint32(st), st == QUEST_STATUS_NONE ? "none" : st == QUEST_STATUS_COMPLETE ? "complete"
                : st == QUEST_STATUS_INCOMPLETE ? "incomplete" : st == QUEST_STATUS_REWARDED ? "rewarded" : "failed"));
    }

    /// `.bots quest <bot> add <questId>`: `.quest add` on the bot (CanAddQuest + AddQuestAndCheckCompletion).
    /// A non-repeatable quest the bot has already turned in has its rewarded flag cleared first (also when the
    /// quest is already active, which repairs a bot left with both): a real character never holds a quest in
    /// the log and rewarded at once, and the guide engine reads the rewarded flag as "done".
    static bool HandleBotsQuestAddCommand(ChatHandler* handler, std::string_view botName, uint32 questId)
    {
        Player* bot = FindStagedBot(handler, botName);
        Quest const* quest = bot ? FindStagedQuest(handler, questId) : nullptr;
        if (!quest)
            return false;
        bool cleared = false;
        if (!quest->IsRepeatable() && bot->IsQuestRewarded(questId))
        {
            bot->RemoveRewardedQuest(questId);
            cleared = true;
        }
        if (!bot->IsActiveQuest(questId) && bot->CanAddQuest(quest, true))
            bot->AddQuestAndCheckCompletion(quest, nullptr);
        ReportQuestStatus(handler, bot, questId, "add");
        if (cleared)
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' quest {}: rewarded flag cleared.", bot->GetName(), questId));
        if (std::string note; sBotQuestMgr->RestageAfterQuestEdit(bot, questId, note))
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' {}.", bot->GetName(), note));
        return true;
    }

    /// `.quest complete`'s objective sequence: every objective's progress to its amount.
    static void CompleteStagedObjectives(Player* bot, Quest const* quest)
    {
        for (QuestObjective const& obj : quest->Objectives)
        {
            if (obj.Type == QUEST_OBJECTIVE_ITEM)
            {
                uint32 const have = bot->GetItemCount(obj.ObjectID, true);
                if (have < uint32(obj.Amount))
                {
                    ItemPosCountVec dest;
                    if (bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, obj.ObjectID, obj.Amount - have) == EQUIP_ERR_OK)
                        if (Item* item = bot->StoreNewItem(dest, obj.ObjectID, true))
                            bot->SendNewItem(item, obj.Amount - have, true, false);
                }
            }
            else if (obj.Type == QUEST_OBJECTIVE_MONEY)
                bot->ModifyMoney(obj.Amount);
            else if (obj.Type != QUEST_OBJECTIVE_PROGRESS_BAR && obj.Type != QUEST_OBJECTIVE_CURRENCY
                && obj.Type != QUEST_OBJECTIVE_MIN_REPUTATION && obj.Type != QUEST_OBJECTIVE_MAX_REPUTATION)
                bot->UpdateQuestObjectiveProgress(static_cast<QuestObjectiveType>(obj.Type), obj.ObjectID, obj.Amount);
        }
        bot->CompleteQuest(quest->GetQuestId());
    }

    /// `.bots quest <bot> complete <questId>`: `.quest complete` on the bot.
    static bool HandleBotsQuestCompleteCommand(ChatHandler* handler, std::string_view botName, uint32 questId)
    {
        Player* bot = FindStagedBot(handler, botName);
        Quest const* quest = bot ? FindStagedQuest(handler, questId) : nullptr;
        if (!quest)
            return false;
        if (bot->GetQuestStatus(questId) == QUEST_STATUS_NONE)
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' does not have quest {}.", botName, questId));
            handler->SetSentErrorMessage(true);
            return false;
        }
        CompleteStagedObjectives(bot, quest);
        ReportQuestStatus(handler, bot, questId, "complete");
        if (std::string note; sBotQuestMgr->RestageAfterQuestEdit(bot, questId, note))
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' {}.", bot->GetName(), note));
        return true;
    }

    /// `.bots quest <bot> reward <questId>`: the quest is added when the bot does not have it (no
    /// prerequisite check: this marks a chain's earlier links done), completed like `.quest
    /// complete`, then `.quest reward`'s RewardQuest with no reward item.
    static bool HandleBotsQuestRewardCommand(ChatHandler* handler, std::string_view botName, uint32 questId)
    {
        Player* bot = FindStagedBot(handler, botName);
        Quest const* quest = bot ? FindStagedQuest(handler, questId) : nullptr;
        if (!quest)
            return false;
        if (bot->GetQuestStatus(questId) != QUEST_STATUS_REWARDED)
        {
            if (bot->GetQuestStatus(questId) == QUEST_STATUS_NONE)
                bot->AddQuest(quest, nullptr);
            if (bot->GetQuestStatus(questId) != QUEST_STATUS_COMPLETE)
                CompleteStagedObjectives(bot, quest);
            if (bot->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE)
                bot->RewardQuest(quest, LootItemType::Item, 0, bot, false);
        }
        ReportQuestStatus(handler, bot, questId, "reward");
        if (std::string note; sBotQuestMgr->RestageAfterQuestEdit(bot, questId, note))
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' {}.", bot->GetName(), note));
        return true;
    }

    /// `.bots quest <bot> remove <questId>`: `.quest remove` on the bot, the rewarded flag included.
    static bool HandleBotsQuestRemoveCommand(ChatHandler* handler, std::string_view botName, uint32 questId)
    {
        Player* bot = FindStagedBot(handler, botName);
        Quest const* quest = bot ? FindStagedQuest(handler, questId) : nullptr;
        if (!quest)
            return false;
        QuestStatus const oldStatus = bot->GetQuestStatus(questId);
        if (oldStatus != QUEST_STATUS_NONE)
        {
            bot->RemoveActiveQuest(questId, false);
            if (oldStatus != QUEST_STATUS_REWARDED)
            {
                bot->TakeQuestSourceItem(questId, false);
                if (quest->HasFlag(QUEST_FLAGS_FLAGS_PVP))
                {
                    bot->pvpInfo.IsHostile = bot->pvpInfo.IsInHostileArea || bot->HasPvPForcingQuest();
                    bot->UpdatePvPState();
                }
            }
            bot->RemoveRewardedQuest(questId);
            bot->DespawnPersonalSummonsForQuest(questId);
            sScriptMgr->OnQuestStatusChange(bot, questId);
            sScriptMgr->OnQuestStatusChange(bot, quest, oldStatus, QUEST_STATUS_NONE);
        }
        ReportQuestStatus(handler, bot, questId, "remove");
        if (std::string note; sBotQuestMgr->RestageAfterQuestEdit(bot, questId, note))
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' {}.", bot->GetName(), note));
        return true;
    }

    static bool HandleBotsQuestCommand(ChatHandler* handler, std::string_view botName, std::string_view verb, uint32 questId, Optional<uint32> count)
    {
        if (verb == "add")
            return HandleBotsQuestAddCommand(handler, botName, questId);
        if (verb == "complete")
            return HandleBotsQuestCompleteCommand(handler, botName, questId);
        if (verb == "reward")
            return HandleBotsQuestRewardCommand(handler, botName, questId);
        if (verb == "remove")
            return HandleBotsQuestRemoveCommand(handler, botName, questId);
        // `.quest objective complete <id>` on the bot, for an ITEM or counted objective (the id is the
        // quest_objectives ID; the number after the verb is that id, not a quest id). With a count the
        // objective is set to that progress (capped at its amount), else it is filled.
        if (verb == "objective")
        {
            Player* bot = FindStagedBot(handler, botName);
            if (!bot)
                return false;
            QuestObjective const* obj = sObjectMgr->GetQuestObjective(questId);
            if (!obj)
            {
                handler->SendSysMessage("No such quest objective.");
                handler->SetSentErrorMessage(true);
                return false;
            }
            uint32 const wanted = count ? std::min<uint32>(*count, uint32(std::max<int32>(obj->Amount, 0))) : uint32(std::max<int32>(obj->Amount, 0));
            if (obj->Type == QUEST_OBJECTIVE_ITEM)
            {
                uint32 const have = bot->GetItemCount(obj->ObjectID, true);
                ItemPosCountVec dest;
                if (have < wanted
                    && bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, obj->ObjectID, wanted - have) == EQUIP_ERR_OK)
                    if (Item* item = bot->StoreNewItem(dest, obj->ObjectID, true))
                        bot->SendNewItem(item, wanted - have, true, false);
            }
            else if (!count)
                bot->UpdateQuestObjectiveProgress(static_cast<QuestObjectiveType>(obj->Type), obj->ObjectID, obj->Amount);
            else
            {
                // Partial progress: the credit path for the missing part, a direct set to lower it.
                int32 const have = bot->GetQuestObjectiveData(*obj);
                if (int32(wanted) > have)
                    bot->UpdateQuestObjectiveProgress(static_cast<QuestObjectiveType>(obj->Type), obj->ObjectID, int64(int32(wanted) - have));
                else if (int32(wanted) < have)
                    bot->SetQuestObjectiveData(*obj, int32(wanted));
            }
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' objective {} (quest {}): data {}/{}", bot->GetName(), questId,
                obj->QuestID, bot->GetQuestObjectiveData(*obj), obj->Amount));
            return true;
        }
        if (verb == "credit")
        {
            Player* bot = FindStagedBot(handler, botName);
            if (!bot)
                return false;
            std::string const text = BotQuestMgr::DescribeObjectiveCredit(bot, questId);
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' quest {}: {}", bot->GetName(), questId,
                text.empty() ? "no open MONSTER objective" : text));
            return true;
        }
        handler->SendSysMessage("Usage: .bots quest <bot> add|complete|reward|remove|credit <questId> | objective <questObjectiveId> [count]");
        handler->SetSentErrorMessage(true);
        return false;
    }

    /// `.bots guide stage <bot> <step_order> [guideKey]`: put an online bot on a guide step - goal questing,
    /// its in-memory route state, then its cursor through the bot's own save path. The goal is set in the same
    /// call, so the bot selects no guide of its own before the step is staged.
    static bool HandleBotsGuideStageCommand(ChatHandler* handler, std::string_view botName, uint32 stepOrder, Tail key)
    {
        Player* bot = FindStagedBot(handler, botName);
        if (!bot)
            return false;
        std::string error, usedKey;
        if (sBotMgr->GetBotGoal(bot) != BotGoal::Questing && !sBotMgr->SetBotGoalByName(std::string(botName), BotGoal::Questing, error))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }
        uint32 index = 0;
        // A bot in the stopped set runs no step (UpdateBot returns on IsStepStopped): the stage clears the stop first
        // (`.bots resume`'s path), then stages, so ResumeStopped's state reset never undoes the staged step.
        bool const clearedStop = sBotQuestMgr->IsStepStopped(bot->GetGUID()) && sBotQuestMgr->ResumeStopped(bot->GetGUID(), "gm_stage") != 0;
        if (!sBotQuestMgr->StageAtStep(bot, std::string(key), stepOrder, error, index, usedKey, clearedStop))
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' not staged: {}", botName, error));
            handler->SetSentErrorMessage(true);
            return false;
        }
        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' staged at guide '{}' step_order {} (index {}){}", botName, usedKey, stepOrder, index,
            clearedStop ? " (cleared stop)" : ""));
        return true;
    }

    /// `.bots guide floor <bot> <step_order> <guide key>` - the z (and the floor rule) each row of the guide's
    /// step resolves to for the bot where it is now (from the ground, or projected from the air), as the controller does.
    static bool HandleBotsGuideFloorCommand(ChatHandler* handler, std::string_view botName, uint32 stepOrder, Tail key)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(botName);
        if (!bot)
        {
            handler->SendSysMessage(Trinity::StringFormat("Bot '{}' is not online.", botName));
            handler->SetSentErrorMessage(true);
            return false;
        }
        BotGuideRoute const* route = sBotGuideMgr->GetRouteByKey(std::string(key));
        if (!route)
        {
            handler->SendSysMessage(Trinity::StringFormat("No guide '{}'.", std::string(key)));
            handler->SetSentErrorMessage(true);
            return false;
        }
        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' at ({:.1f}, {:.1f}, {:.1f}) map {} flying {} in_air {}:", botName, bot->GetPositionX(),
            bot->GetPositionY(), bot->GetPositionZ(), bot->GetMapId(), uint32(bot->IsFlying()), uint32(BotTravelMgr::InAir(bot))));
        for (size_t i = 0; i < route->Steps.size(); ++i)
        {
            BotGuideStep const& row = route->Steps[i];
            if (row.Order != stepOrder || !row.HasCoordinate())
                continue;
            float x = 0.0f, y = 0.0f, z = 0.0f;
            char const* rule = "none";
            bool const ok = sBotGuideMgr->ResolveCoordinate(bot, row, x, y, z, &rule);
            handler->SendSysMessage(Trinity::StringFormat("  index {} step_id {} action {} force_walk {}: {} ({:.2f}, {:.2f}, {:.2f}) rule {}", i, row.StepId,
                uint32(row.Action), uint32(row.ForceWalk), ok ? "resolved" : "unresolved", x, y, z, rule));
        }
        return true;
    }

    static bool HandleBotsSetCommand(ChatHandler* handler, std::string_view botName, std::string_view what, uint32 a, Optional<uint32> b)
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
    static bool HandleBotsTalentsCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> const& arg)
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

    static bool HandleBotsSpecCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> const& specArg)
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

    static GearIlvl SummarizeEquipped(Player* bot)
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

    static std::string GearClassSpec(Player* bot)
    {
        std::string out = "?";
        if (ChrClassesEntry const* cls = sChrClassesStore.LookupEntry(bot->GetClass()))
            out = cls->Name[sWorld->GetDefaultDbcLocale()];
        if (ChrSpecializationEntry const* spec = sChrSpecializationStore.LookupEntry(sBotGearMgr->GetGearSpec(bot)))
            out += "/" + std::string(spec->Name[sWorld->GetDefaultDbcLocale()]);
        return out;
    }

    static bool HandleBotsGearAll(ChatHandler* handler)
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
    static bool HandleBotsGearProvision(ChatHandler* handler, std::vector<Player*> const& bots,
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
    static bool HandleBotsGearCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> arg1,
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

    /// Read the limit argument of `.bots problems` ("20", "fixed 50", ...).
    static Optional<uint32> ParseProblemLimit(std::string_view text)
    {
        if (text.empty() || text.size() > 6)
            return {};

        uint32 value = 0;
        auto const [ptr, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (ec != std::errc() || ptr != text.data() + text.size())
            return {};

        return value;
    }

    /// `.bots problems [open|fixed] [<limit>]` — list the quest-defect ledger
    /// (the work list of quests the server cannot run for a bot).
    /// `.bots problems fix <questId> <reason>` — mark one defect as fixed (a
    /// shipped fix removed it; the row stays as history).
    /// `.bots problems decide <questId> <reason> <decision>` — record what an
    /// operator concluded about an open defect (BotMgr's vocabulary), which is
    /// independent of `fixed`.
    static bool HandleBotsProblemsCommand(ChatHandler* handler, Optional<std::string_view> what,
        Optional<uint32> number, Optional<std::string_view> reason, Optional<std::string_view> decision)
    {
        // Rows read for one command; the ledger is small (tens of rows).
        constexpr uint32 MAX_PROBLEM_ROWS = 200;

        if (what && StringEqualI(*what, "fix"))
        {
            if (!number || !reason)
            {
                handler->SendSysMessage("Usage: .bots problems fix <questId> <reason>");
                handler->SetSentErrorMessage(true);
                return false;
            }

            std::string error;
            if (!sBotMgr->MarkQuestProblemFixed(*number, std::string(*reason), error))
            {
                handler->SendSysMessage(error);
                handler->SetSentErrorMessage(true);
                return false;
            }

            handler->PSendSysMessage("Quest defect (quest %u, reason '%s') marked fixed; a recurrence is reported as a first sighting again.",
                *number, std::string(*reason).c_str());
            return true;
        }

        if (what && StringEqualI(*what, "decide"))
        {
            if (!number || !reason || !decision)
            {
                handler->SendSysMessage("Usage: .bots problems decide <questId> <reason> <decision>");
                handler->PSendSysMessage("Decisions: %s.", BotMgr::GetProblemDecisionNames().c_str());
                handler->SetSentErrorMessage(true);
                return false;
            }

            std::string error;
            if (!sBotMgr->SetQuestProblemDecision(*number, std::string(*reason), *decision, error))
            {
                handler->SendSysMessage(error);
                handler->SetSentErrorMessage(true);
                return false;
            }

            handler->PSendSysMessage("Quest defect (quest %u, reason '%s') is now '%.*s' (fixed is unchanged).",
                *number, std::string(*reason).c_str(), int(decision->size()), decision->data());
            return true;
        }

        bool showFixed = false;
        Optional<uint32> limit = number;
        if (what)
        {
            if (StringEqualI(*what, "fixed"))
                showFixed = true;
            else if (StringEqualI(*what, "open"))
                showFixed = false;
            else
            {
                limit = ParseProblemLimit(*what);
                if (!limit)
                {
                    handler->SendSysMessage("Usage: .bots problems [open|fixed] [<limit>] | .bots problems fix <questId> <reason> | .bots problems decide <questId> <reason> <decision>");
                    handler->SetSentErrorMessage(true);
                    return false;
                }
            }
        }

        uint32 const rows_limit = std::min<uint32>(limit.value_or(20), MAX_PROBLEM_ROWS);
        std::vector<BotQuestProblem> const problems = sBotMgr->GetQuestProblems(showFixed, MAX_PROBLEM_ROWS);

        if (problems.empty())
        {
            handler->PSendSysMessage("Quest defect ledger: no %s row(s).", showFixed ? "fixed" : "open");
            return true;
        }

        handler->PSendSysMessage("Quest defect ledger (%s, hottest first; %u row(s)%s):",
            showFixed ? "fixed" : "open", uint32(problems.size()),
            problems.size() >= MAX_PROBLEM_ROWS ? ", capped" : "");

        uint32 shown = 0;
        for (BotQuestProblem const& problem : problems)
        {
            if (shown++ >= rows_limit)
                break;

            std::string detail = problem.Detail;
            if (detail.size() > 80)
                detail = detail.substr(0, 77) + "...";

            // The durable closure proof, when the row carries one: short, because the
            // column is a verdict and the full text is a query away (it is the reason
            // this column exists - `detail` cannot hold it).
            if (!problem.Proof.empty())
            {
                std::string const proof = problem.Proof.size() > 60
                    ? problem.Proof.substr(0, 57) + "..." : problem.Proof;
                detail += " | PROOF: " + proof;
            }

            handler->PSendSysMessage("| %-8u | %-20.20s | %-13.13s | %2u | %2u | %5u | %s | %s",
                problem.QuestId, problem.Reason.c_str(), problem.Decision.c_str(), uint32(problem.Race),
                uint32(problem.BotClass), problem.Occurrences, problem.LastSeen.c_str(), detail.c_str());
        }

        // Per-reason summary over the rows that were read, so the biggest gaps
        // are visible without paging.
        std::map<std::string, std::pair<uint32, uint32>> byReason; // reason -> (rows, hits)
        for (BotQuestProblem const& problem : problems)
        {
            auto& entry = byReason[problem.Reason];
            ++entry.first;
            entry.second += problem.Occurrences;
        }

        std::string summary;
        for (auto const& entry : byReason)
            summary += Trinity::StringFormat("{}{} {} row(s)/{} hit(s)", summary.empty() ? "" : "; ",
                entry.first, entry.second.first, entry.second.second);

        handler->PSendSysMessage("By reason: %s", summary.c_str());

        // What an operator has concluded about the rows that were read: an
        // `undecided` count is the honest size of the untriaged backlog.
        std::map<std::string, uint32> byDecision;
        for (BotQuestProblem const& problem : problems)
            ++byDecision[problem.Decision];

        std::string decisions;
        for (auto const& entry : byDecision)
            decisions += Trinity::StringFormat("{}{} {}", decisions.empty() ? "" : "; ", entry.first, entry.second);

        handler->PSendSysMessage("By decision: %s", decisions.c_str());
        return true;
    }

    /// `.bots encounter [dump|reload]` - every encounter policy the bots fight by, field by field; `reload` re-reads the
    /// guide tables (`bot_encounter` and its rule tables) first.
    static bool HandleBotsEncounterCommand(ChatHandler* handler, Optional<std::string_view> what)
    {
        std::string_view const subcommand = what ? *what : "dump";
        if (!StringEqualI(subcommand, "dump") && !StringEqualI(subcommand, "reload"))
        {
            handler->SendSysMessage("Usage: .bots encounter [dump | reload]");
            handler->SetSentErrorMessage(true);
            return false;
        }
        if (StringEqualI(subcommand, "reload"))
            BotEncounter::LoadPolicies(true);
        std::vector<BotEncounter::Policy> const& policies = BotEncounter::Policies();
        handler->PSendSysMessage("%u encounter policies", uint32(policies.size()));
        for (BotEncounter::Policy const& policy : policies)
            for (std::string const& line : BotEncounter::DumpPolicy(policy))
                handler->SendSysMessage(line);
        return true;
    }

    /// `.bots navlinks [list|reload]` — the authored traversal links of
    /// `characters.bot_nav_link`. `list` prints every
    /// `verified = 1` link by map (the acceptance evidence); `reload` re-reads
    /// the table through `BotNavLinks::Load` (the same atomic swap the
    /// startup load uses) and then prints the same list.
    static bool HandleBotsNavLinksCommand(ChatHandler* handler, Optional<std::string_view> what)
    {
        std::string_view const subcommand = what ? *what : "list";
        if (!StringEqualI(subcommand, "list") && !StringEqualI(subcommand, "reload"))
        {
            handler->SendSysMessage("Usage: .bots navlinks [list | reload]");
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (StringEqualI(subcommand, "reload"))
        {
            BotNavLinks::Load(true);
            sBotDungeonMgr->LoadDungeonBoons(true);
            BotInstanceController::LoadKillFirst(true);
            BotInstanceController::LoadReflect(true);
            BotInstanceController::LoadFocus(true);
            BotInstanceController::LoadCarryKill(true);
            BotInstanceController::LoadKeystoneLust(true);
            BotBurstOrders::Load(true);
            BotStrikeOrder::Load(true);
            BotRoutePhase::Load(true);
            BotInstanceController::LoadNamedRoutes(true);
        }

        std::vector<uint32> const maps = BotNavLinks::Maps();
        if (maps.empty())
        {
            handler->SendSysMessage("No verified traversal links are loaded (characters.bot_nav_link, verified = 1).");
            return true;
        }

        for (uint32 const mapId : maps)
        {
            std::vector<BotNavLinks::Link> const links = BotNavLinks::Copy(mapId);
            handler->PSendSysMessage("Map %u: %u verified traversal link(s).", mapId, uint32(links.size()));

            for (BotNavLinks::Link const& link : links)
                handler->PSendSysMessage("  link %u: A (%.1f, %.1f, %.1f) <-> B (%.1f, %.1f, %.1f), radius %.1f, %s, kind '%s'",
                    link.Id, link.Ax, link.Ay, link.Az, link.Bx, link.By, link.Bz,
                    link.Radius, link.Bidirectional ? "bidirectional" : "one-way", link.Kind.c_str());
        }

        for (uint32 const mapId : BotGateOrders::GateMaps())
            for (BotGateOrders::Gate const& gate : BotGateOrders::GatesOf(mapId))
                handler->PSendSysMessage("Map %u: gate of boss %u, world state %u >= %d, %u spawn entr(ies).",
                    mapId, gate.BossEntry, gate.WsId, gate.WsValue, uint32(gate.Uses.size()));

        return true;
    }

    /// `.bots stuck group [open|fixed] [<limit>]` — list the group stuck ledger (the
    /// work list of parties that stopped making progress inside an instance).
    /// `.bots stuck group fix <mapId> <classification> <detail>` — mark one stuck kind
    /// fixed (a row stays as history).
    /// `.bots stuck group decide <mapId> <classification> <detail> <decision>` — record
    /// what an operator concluded about a stuck kind (BotMgr's vocabulary), which
    /// is independent of `fixed`.
    static bool HandleBotsStuckGroupCommand(ChatHandler* handler, Optional<std::string_view> what,
        Optional<uint32> number, Optional<std::string_view> classification, Optional<std::string_view> detail,
        Optional<std::string_view> decision)
    {
        // Rows read for one command; the ledger is small (tens of rows).
        constexpr uint32 MAX_GROUP_STUCK_ROWS = 200;

        if (what && StringEqualI(*what, "fix"))
        {
            if (!number || !classification || !detail)
            {
                handler->SendSysMessage("Usage: .bots stuck group fix <mapId> <classification> <detail>");
                handler->SetSentErrorMessage(true);
                return false;
            }

            std::string error;
            if (!sBotGroupStuckMgr->MarkGroupStuckFixed(*number, std::string(*classification), std::string(*detail), error))
            {
                handler->SendSysMessage(error);
                handler->SetSentErrorMessage(true);
                return false;
            }

            handler->PSendSysMessage("Group stuck (map %u, classification '%.*s', detail '%.*s') marked fixed; the row stays as history.",
                *number, int(classification->size()), classification->data(), int(detail->size()), detail->data());
            return true;
        }

        if (what && StringEqualI(*what, "decide"))
        {
            if (!number || !classification || !detail || !decision)
            {
                handler->SendSysMessage("Usage: .bots stuck group decide <mapId> <classification> <detail> <decision>");
                handler->PSendSysMessage("Decisions: %s.", BotMgr::GetProblemDecisionNames().c_str());
                handler->SetSentErrorMessage(true);
                return false;
            }

            std::string error;
            if (!sBotGroupStuckMgr->SetGroupStuckDecision(*number, std::string(*classification), std::string(*detail), *decision, error))
            {
                handler->SendSysMessage(error);
                handler->SetSentErrorMessage(true);
                return false;
            }

            handler->PSendSysMessage("Group stuck (map %u, classification '%.*s', detail '%.*s') is now '%.*s' (fixed is unchanged).",
                *number, int(classification->size()), classification->data(), int(detail->size()), detail->data(),
                int(decision->size()), decision->data());
            return true;
        }

        bool showFixed = false;
        Optional<uint32> limit = number;
        if (what)
        {
            if (StringEqualI(*what, "fixed"))
                showFixed = true;
            else if (StringEqualI(*what, "open"))
                showFixed = false;
            else
            {
                limit = ParseProblemLimit(*what);
                if (!limit)
                {
                    handler->SendSysMessage("Usage: .bots stuck group [open|fixed] [<limit>] | .bots stuck group fix <mapId> <classification> <detail> | .bots stuck group decide <mapId> <classification> <detail> <decision>");
                    handler->SetSentErrorMessage(true);
                    return false;
                }
            }
        }

        uint32 const rows_limit = std::min<uint32>(limit.value_or(20), MAX_GROUP_STUCK_ROWS);
        std::vector<BotGroupStuckRow> const rows = sBotGroupStuckMgr->GetStuckRows(showFixed, MAX_GROUP_STUCK_ROWS);

        if (rows.empty())
        {
            handler->PSendSysMessage("Group stuck ledger: no %s row(s).", showFixed ? "fixed" : "open");
            return true;
        }

        handler->PSendSysMessage("Group stuck ledger (%s, hottest first; %u row(s)%s):",
            showFixed ? "fixed" : "open", uint32(rows.size()),
            rows.size() >= MAX_GROUP_STUCK_ROWS ? ", capped" : "");

        uint32 shown = 0;
        for (BotGroupStuckRow const& row : rows)
        {
            if (shown++ >= rows_limit)
                break;

            std::string context = row.Context;
            // The durable closure proof, when the row carries one, exactly as
            // `.bots problems` shows it.
            if (!row.Proof.empty())
            {
                std::string const proof = row.Proof.size() > 60
                    ? row.Proof.substr(0, 57) + "..." : row.Proof;
                context += " | PROOF: " + proof;
            }
            if (context.size() > 120)
                context = context.substr(0, 117) + "...";

            handler->PSendSysMessage("| %-6u | %-14.14s | %-16.16s | %2u | %-11.11s | %s | %s",
                row.MapId, row.Classification.c_str(), row.Detail.c_str(), row.Occurrences,
                row.Decision.c_str(), row.LastSeen.c_str(), context.c_str());
        }

        // Per-classification summary over the rows that were read, so the biggest
        // gaps are visible without paging.
        std::map<std::string, std::pair<uint32, uint32>> byClass; // classification -> (rows, hits)
        for (BotGroupStuckRow const& row : rows)
        {
            auto& entry = byClass[row.Classification];
            ++entry.first;
            entry.second += row.Occurrences;
        }

        std::string summary;
        for (auto const& entry : byClass)
            summary += Trinity::StringFormat("{}{} {} row(s)/{} hit(s)", summary.empty() ? "" : "; ",
                entry.first, entry.second.first, entry.second.second);

        handler->PSendSysMessage("By classification: %s", summary.c_str());
        return true;
    }

    /// `.bots teleport <botname> <x> <y> [z] [map]`
    /// `.bots teleport <botname> <game_tele name>`
    /// `.bots teleport <botname> quest <id>`
    /// `.bots teleport <botname> creature <entry>`
    ///
    /// Put a bot where a test needs it in one console line. Before this, every
    /// scenario that needed a bot somewhere specific (a stranded route, a
    /// hearthstone that is `Ready`, a phase-blocked target, a far loot source) cost
    /// a roster park, a `characters` UPDATE, a route-cursor UPDATE, a relog and a
    /// restore - and the whole dance had to keep the auto-login pool out of the
    /// way. Reuses the mechanisms the GM commands use: `game_tele` rows (`.tele`),
    /// the quest's point of interest (`.go quest`), a creature spawn (`.go creature
    /// id`) and the core's own `Player::TeleportTo` - or, for a parked bot, the
    /// position write its next login loads.
    /// Staged-acceptance helper: `.bots summon <botname> <entry> [hpPct] [dmgMult]`.
    /// Summons a creature 5 yd in front of the bot, makes it attack the bot, and
    /// despawns it from a 250 ms event on the bot's own event processor as soon as
    /// the bot is at or below hpPct (default 50), the bot dies, the creature is gone
    /// (killed or despawned) or 60 s pass. One INFO line per summon and per despawn.
    static void SummonWatch(Player* bot, ObjectGuid summonGuid, uint32 hpPct, uint32 elapsedMs)
    {
        bot->m_Events.AddEventAtOffset([bot, summonGuid, hpPct, elapsedMs]()
        {
            Creature* creature = ObjectAccessor::GetCreature(*bot, summonGuid);
            char const* reason = nullptr;
            if (!bot->IsAlive())
                reason = "died";
            else if (!creature || !creature->IsAlive())
                reason = "killed";
            else if (bot->GetHealthPct() <= float(hpPct))
                reason = "hp";
            else if (elapsedMs >= 60000)
                reason = "timeout";

            if (!reason)
            {
                SummonWatch(bot, summonGuid, hpPct, elapsedMs + 250);
                return;
            }

            BotEvent("Debug", "test", "summon").Bot(bot).By("gm").Str("phase", "despawned").Real("hp_pct", bot->GetHealthPct()).Str("reason", reason).Emit();
            if (creature)
            {
                creature->AttackStop();
                creature->CombatStop(true);
                creature->DespawnOrUnsummon();
            }
        }, 250ms);
    }

    // .bots dummies <bot> <count> [entry] [radius] [seconds] [dmgPct] [healthTimes]: <count> creatures of <entry> (default 225982, the
    // Cleave Training Dummy), one at a point 4 yd in front of the bot and the rest on a circle of <radius> yd (default 3)
    // round it, hostile, rooted, with <healthTimes> times the bot's health (default 400, a long fight), swinging at <dmgPct> percent of their damage (default 10).
    // Each engages the bot and every member of its group within 40 yd; they despawn after <seconds> (default 120).
    static bool HandleBotsDummiesCommand(ChatHandler* handler, std::string_view botName, uint32 count, Optional<uint32> entry, Optional<float> radius,
        Optional<uint32> seconds, Optional<float> dmgPct, Optional<float> healthTimes)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(botName);
        uint32 const creatureEntry = entry.value_or(225982);
        if (!bot || !bot->IsAlive() || count == 0 || count > 40 || !sObjectMgr->GetCreatureTemplate(creatureEntry))
        {
            handler->SendSysMessage("Usage: .bots dummies <bot> <count 1-40> [entry] [radius] [seconds] [dmgPct] [healthTimes] (an online living bot, a known creature)");
            handler->SetSentErrorMessage(true);
            return false;
        }
        float const ring = std::clamp(radius.value_or(3.0f), 0.5f, 20.0f);
        Position const center = bot->GetNearPosition(4.0f, 0.0f);
        std::vector<Player*> fighters{ bot };
        if (Group* group = bot->GetGroup())
            for (GroupReference const& ref : group->GetMembers())
                if (Player* member = ref.GetSource(); member && member != bot && member->IsAlive() && member->IsInMap(bot) && member->GetDistance(bot) < 40.0f)
                    fighters.push_back(member);

        std::vector<Creature*> dummies;
        for (uint32 i = 0; i < count; ++i)
        {
            Position pos = center;
            if (i > 0)
            {
                float const angle = 2.0f * float(M_PI) * float(i - 1) / float(count - 1);
                pos.Relocate(center.GetPositionX() + ring * std::cos(angle), center.GetPositionY() + ring * std::sin(angle), center.GetPositionZ());
                bot->UpdateAllowedPositionZ(pos.m_positionX, pos.m_positionY, pos.m_positionZ);
            }
            TempSummon* dummy = bot->SummonCreature(creatureEntry, pos, TEMPSUMMON_TIMED_DESPAWN, Seconds(seconds.value_or(120)));
            if (!dummy)
                continue;
            dummy->SetFaction(FACTION_MONSTER);
            dummy->SetImmuneToAll(false);
            dummy->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
            dummy->SetUninteractible(false);
            dummy->SetLevel(bot->GetLevel());
            dummy->SetMaxHealth(uint64(double(bot->GetMaxHealth()) * std::clamp(healthTimes.value_or(400.0f), 1.0f, 400.0f)));
            dummy->SetFullHealth();
            dummy->SetStatPctModifier(UNIT_MOD_DAMAGE_MAINHAND, TOTAL_PCT, std::max(0.0f, dmgPct.value_or(10.0f)) / 100.0f);
            dummy->SetControlled(true, UNIT_STATE_ROOT);
            dummy->SetFacingToObject(bot);
            dummies.push_back(dummy);
        }
        if (dummies.empty())
        {
            handler->SendSysMessage(Trinity::StringFormat("Creature {} could not be summoned.", creatureEntry));
            handler->SetSentErrorMessage(true);
            return false;
        }
        for (Creature* dummy : dummies)
        {
            for (Player* fighter : fighters)
                dummy->EngageWithTarget(fighter);
            if (dummy->AI())
                dummy->AI()->AttackStart(bot);
        }
        for (Player* fighter : fighters)
            fighter->Attack(dummies.front(), true);
        BotEvent("Debug", "test", "dummies").Bot(bot).By("gm").UInt("entry", creatureEntry).UInt("count", uint32(dummies.size()))
            .Real("radius", ring).UInt("fighters", uint32(fighters.size())).Emit();
        handler->SendSysMessage(Trinity::StringFormat("Bot '{}': {} x {} ({}) in a {:.1f} yd ring at ({:.1f}, {:.1f}, {:.1f}), health {} each, engaged with {} players",
            bot->GetName(), dummies.size(), creatureEntry, dummies.front()->GetName(), ring, center.GetPositionX(), center.GetPositionY(),
            center.GetPositionZ(), dummies.front()->GetMaxHealth(), fighters.size()));
        return true;
    }

    static bool HandleBotsSummonCommand(ChatHandler* handler, std::string_view botName, uint32 creatureEntry, Optional<uint32> hpPct, Optional<float> dmgMult, Optional<std::string_view> mode)
    {
        std::string normalized(botName);
        if (!normalizePlayerName(normalized))
        {
            handler->SendSysMessage("Usage: .bots summon <botname> <entry> [<hpPct> [<dmgMult> [passive]]]");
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
        if (!sObjectMgr->GetCreatureTemplate(creatureEntry))
        {
            handler->PSendSysMessage("No creature_template %u.", creatureEntry);
            handler->SetSentErrorMessage(true);
            return false;
        }

        // `passive`: a pacified target for the rest gate (the bot at < engage health walks up to an
        // objective creature and holds): no attack, no watch, gone after 120 s.
        if (mode && StringEqualI(*mode, "passive"))
        {
            TempSummon* target = bot->SummonCreature(creatureEntry, bot->GetNearPosition(8.0f, 0.0f), TEMPSUMMON_TIMED_DESPAWN, 120s);
            if (!target)
            {
                handler->SendSysMessage("Summon failed.");
                handler->SetSentErrorMessage(true);
                return false;
            }
            target->SetReactState(REACT_PASSIVE);
            BotEvent("Debug", "test", "summon").Bot(bot).By("gm").Str("phase", "summoned").UInt("entry", creatureEntry)
                .Str("summon_guid", target->GetGUID().ToString()).Str("mode", "passive").Emit();
            handler->PSendSysMessage("Summoned passive %u (%s) near '%s'.", creatureEntry, target->GetName().c_str(), bot->GetName().c_str());
            return true;
        }

        Position pos = bot->GetNearPosition(5.0f, 0.0f);
        TempSummon* summon = bot->SummonCreature(creatureEntry, pos, TEMPSUMMON_TIMED_DESPAWN, 70s);
        if (!summon)
        {
            handler->SendSysMessage("Summon failed.");
            handler->SetSentErrorMessage(true);
            return false;
        }
        // A fight must last until the bot is hurt: the bot out-damages a level-matched
        // creature otherwise.
        summon->SetMaxHealth(summon->GetMaxHealth() * 20);
        summon->SetFullHealth();
        if (dmgMult && *dmgMult > 0.0f)
            summon->SetStatPctModifier(UNIT_MOD_DAMAGE_MAINHAND, TOTAL_PCT, *dmgMult);
        if (summon->AI())
            summon->AI()->AttackStart(bot);

        BotEvent("Debug", "test", "summon").Bot(bot).By("gm").Str("phase", "summoned").UInt("entry", creatureEntry)
            .Str("summon_guid", summon->GetGUID().ToString()).Str("mode", "attack").Emit();
        SummonWatch(bot, summon->GetGUID(), hpPct.value_or(50), 0);
        handler->PSendSysMessage("Summoned %u (%s) on '%s', despawns at <= %u%% hp.", creatureEntry, summon->GetName().c_str(), bot->GetName().c_str(), hpPct.value_or(50));
        return true;
    }

    static bool HandleBotsTeleportCommand(ChatHandler* handler, std::string_view name, Tail destination)
    {
        std::vector<std::string> const args = TokenizeArguments(destination);
        if (name.empty() || args.empty())
        {
            handler->SendSysMessage("Usage: .bots teleport <botname> <x> <y> [z] [map] | <game_tele name> | quest <id> | creature <entry>");
            handler->SetSentErrorMessage(true);
            return false;
        }

        std::string const botName(name);

        uint32 mapId = 0;
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        bool haveZ = false;
        std::string source;
        char const* sourceKind = "coords";

        if (StringEqualI(args[0], "quest"))
        {
            if (args.size() < 2)
            {
                handler->SendSysMessage("Usage: .bots teleport <botname> quest <questId>");
                handler->SetSentErrorMessage(true);
                return false;
            }

            Optional<uint32> const questId = ParseUIntArgument(args[1]);
            if (!questId || !sObjectMgr->GetQuestTemplate(*questId))
            {
                handler->PSendSysMessage("No quest with id '%s'.", args[1].c_str());
                handler->SetSentErrorMessage(true);
                return false;
            }

            // The quest's own point of interest - what `.go quest` uses.
            QuestPOIData const* poiData = sObjectMgr->GetQuestPOIData(*questId);
            if (!poiData || poiData->Blobs.empty() || poiData->Blobs.front().Points.empty())
            {
                handler->PSendSysMessage("Quest %u has no point of interest to teleport to.", *questId);
                handler->SetSentErrorMessage(true);
                return false;
            }

            QuestPOIBlobData const& blob = poiData->Blobs.front();
            mapId = blob.MapID;
            x = blob.Points.front().X;
            y = blob.Points.front().Y;
            z = blob.Points.front().Z;
            haveZ = true;
            source = Trinity::StringFormat("the point of interest of quest {}", *questId);
            sourceKind = "quest";
        }
        else if (StringEqualI(args[0], "creature"))
        {
            if (args.size() < 2)
            {
                handler->SendSysMessage("Usage: .bots teleport <botname> creature <entry>");
                handler->SetSentErrorMessage(true);
                return false;
            }

            Optional<uint32> const entry = ParseUIntArgument(args[1]);
            if (!entry)
            {
                handler->PSendSysMessage("'%s' is not a creature entry.", args[1].c_str());
                handler->SetSentErrorMessage(true);
                return false;
            }

            // Nearest spawn of the entry, preferring the map the bot is on: a
            // test wants "the mob", not the first spawn in the world DB (which
            // may be on another continent).
            std::string locationError;
            BotMgr::BotLocation location;
            bool const haveLocation = sBotMgr->GetBotLocation(botName, location, locationError);

            CreatureData const* best = nullptr;
            uint64 bestSpawnId = 0;
            float bestDistance = 0.0f;
            bool bestOnBotMap = false;

            for (auto const& pair : sObjectMgr->GetAllCreatureData())
            {
                CreatureData const& spawn = pair.second;
                if (spawn.id != *entry)
                    continue;

                bool const onBotMap = haveLocation && spawn.mapId == location.MapId;
                float distance = 0.0f;
                if (onBotMap)
                {
                    float const dx = spawn.spawnPoint.GetPositionX() - location.X;
                    float const dy = spawn.spawnPoint.GetPositionY() - location.Y;
                    distance = dx * dx + dy * dy;
                }

                if (!best || (onBotMap && !bestOnBotMap) || (onBotMap == bestOnBotMap && onBotMap && distance < bestDistance))
                {
                    best = &spawn;
                    bestSpawnId = pair.first;
                    bestDistance = distance;
                    bestOnBotMap = onBotMap;
                }
            }

            if (!best)
            {
                handler->PSendSysMessage("No spawn of creature entry %u exists.", *entry);
                handler->SetSentErrorMessage(true);
                return false;
            }

            mapId = best->mapId;
            x = best->spawnPoint.GetPositionX();
            y = best->spawnPoint.GetPositionY();
            z = best->spawnPoint.GetPositionZ();
            haveZ = true;
            source = Trinity::StringFormat("creature entry {} (spawn {})", *entry, bestSpawnId);
            sourceKind = "creature";
        }
        else if (Optional<float> const parsedX = ParseFloatArgument(args[0]))
        {
            if (args.size() < 2 || !ParseFloatArgument(args[1]))
            {
                handler->SendSysMessage("Usage: .bots teleport <botname> <x> <y> [z] [map]");
                handler->SetSentErrorMessage(true);
                return false;
            }

            x = *parsedX;
            y = *ParseFloatArgument(args[1]);

            // The bot's own map unless one is given, exactly like `.go xyz`.
            std::string locationError;
            BotMgr::BotLocation location;
            mapId = sBotMgr->GetBotLocation(botName, location, locationError) ? location.MapId : 0;

            size_t next = 2;
            if (next < args.size())
                if (Optional<float> const parsedZ = ParseFloatArgument(args[next]))
                {
                    z = *parsedZ;
                    haveZ = true;
                    ++next;
                }

            if (next < args.size())
                if (Optional<uint32> const parsedMap = ParseUIntArgument(args[next]))
                {
                    mapId = *parsedMap;
                    ++next;
                }

            if (next < args.size())
            {
                handler->PSendSysMessage("Unexpected argument '%s'. Usage: .bots teleport <botname> <x> <y> [z] [map] - the map id comes last.",
                    args[next].c_str());
                handler->SetSentErrorMessage(true);
                return false;
            }

            source = "the given coordinates";
        }
        else
        {
            // A `game_tele` name, which may contain spaces: the whole tail is the
            // name.
            std::string teleName;
            for (std::string const& token : args)
            {
                if (!teleName.empty())
                    teleName += ' ';
                teleName += token;
            }

            GameTele const* tele = sObjectMgr->GetGameTeleExactName(teleName);
            if (!tele)
            {
                handler->PSendSysMessage("No game_tele named '%s' (see `.lookup tele`).", teleName.c_str());
                handler->SetSentErrorMessage(true);
                return false;
            }

            mapId = tele->mapId;
            x = tele->position_x;
            y = tele->position_y;
            z = tele->position_z;
            haveZ = true;
            source = Trinity::StringFormat("game_tele '{}'", tele->name);
            sourceKind = "tele";
        }

        if (!haveZ)
            z = ResolveGroundHeight(mapId, x, y);

        // Report what the bot is, not only where it goes: a live bot is teleported
        // at once, a parked one gets the position its next login loads.
        std::string locationError;
        BotMgr::BotLocation before;
        bool const known = sBotMgr->GetBotLocation(botName, before, locationError);

        std::string error;
        if (!sBotMgr->TeleportBotTo(botName, mapId, x, y, z, error, sourceKind))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (known && !before.Online)
            handler->PSendSysMessage("Bot '%s' is parked; moved to (%.1f, %.1f, %.1f) map %u from %s, which its next login will load.",
                botName.c_str(), x, y, z, mapId, source.c_str());
        else if (known)
            handler->PSendSysMessage("Bot '%s' teleported from (%.1f, %.1f) map %u to (%.1f, %.1f, %.1f) map %u (%s).",
                botName.c_str(), before.X, before.Y, before.MapId, x, y, z, mapId, source.c_str());
        else
            handler->PSendSysMessage("Bot '%s' teleported to (%.1f, %.1f, %.1f) map %u (%s).",
                botName.c_str(), x, y, z, mapId, source.c_str());

        return true;
    }

    /// `.bots rest <botname> [seconds=30]` - staged-acceptance helper: open a rest window on an
    /// online bot (health line = its current health) and hold it for the given seconds, standing still, so the
    /// rotation's `resting` rules run; combat or death drops it and it closes through the normal `rest ended:` line.
    static bool HandleBotsRestCommand(ChatHandler* handler, std::string_view botName, Optional<uint32> seconds)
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
    static bool HandleBotsGiveCommand(ChatHandler* handler, std::string_view botName, uint32 itemId, Optional<uint32> count, Optional<uint8> context,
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

    /// `.bots aura <botname> <spellId> [add|remove] [<creatureEntry>]` - read one aura on an online bot; `add`
    /// applies it with the bot, or the nearest living creature of that entry within 60 yd, as caster and `remove`
    /// strips it, for staging.
    static bool HandleBotsAuraCommand(ChatHandler* handler, std::string_view botName, uint32 spellId, Optional<std::string_view> action,
        Optional<uint32> casterEntry)
    {
        std::string normalized(botName);
        if (!normalizePlayerName(normalized))
        {
            handler->SendSysMessage("Usage: .bots aura <botname> <spellId>");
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
        if (action)
        {
            if (*action == "add")
            {
                if (!sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE))
                {
                    handler->PSendSysMessage("aura %u: no such spell", spellId);
                    handler->SetSentErrorMessage(true);
                    return false;
                }
                Unit* auraCaster = bot;
                if (casterEntry)
                    auraCaster = bot->FindNearestCreature(*casterEntry, 60.0f, true);
                if (!auraCaster)
                {
                    handler->PSendSysMessage("No creature %u near '%s'.", casterEntry.value_or(0), normalized.c_str());
                    handler->SetSentErrorMessage(true);
                    return false;
                }
                auraCaster->AddAura(spellId, bot);
            }
            else if (*action == "remove")
                bot->RemoveAurasDueToSpell(spellId);
            else
            {
                handler->SendSysMessage("Usage: .bots aura <botname> <spellId> [add|remove] [<creatureEntry>]");
                handler->SetSentErrorMessage(true);
                return false;
            }
        }
        Aura const* aura = bot->GetAura(spellId);
        if (!aura)
        {
            handler->PSendSysMessage("aura %u: absent", spellId);
            return true;
        }
        Unit* caster = aura->GetCaster();
        handler->PSendSysMessage("aura %u %s: present stacks %u remaining %dms caster %s", spellId,
            aura->GetSpellInfo()->SpellName->Str[sWorld->GetDefaultDbcLocale()], uint32(aura->GetStackAmount()),
            aura->GetDuration(), caster ? caster->GetName().c_str() : "none");
        std::string effects;
        for (AuraEffect const* aurEff : aura->GetAuraEffects())
            if (aurEff)
                effects += fmt::format(" {}={}", uint32(aurEff->GetEffIndex()), aurEff->GetAmount());
        if (!effects.empty())
            handler->PSendSysMessage("aura %u effects%s", spellId, effects.c_str());
        return true;
    }

    /// `.bots router parity` - plans every online bot's routed destination with the precomputed links and with the
    /// per-pair reference scan; one line per bot and a summary.
    static bool HandleBotsRouterParityCommand(ChatHandler* handler)
    {
        if (!sBotRouter->EnsureLoaded())
        {
            handler->SendSysMessage("router parity: the router tables are not loaded");
            return true;
        }
        std::vector<BotRouter::ParityTarget> targets;
        sBotQuestMgr->CollectRouterParityTargets(targets);
        for (std::string const& line : sBotRouter->Parity(targets))
            handler->SendSysMessage(line);
        return true;
    }

    /// `.bots router plan <bot> <map> <x> <y> <z> [<fromMap> <fromX> <fromY> <fromZ>]` - the route the router plans for the
    /// bot from where it stands (or from the given point) to the point, one line per hop. Read-only.
    static bool HandleBotsRouterPlanCommand(ChatHandler* handler, std::string_view botName, uint32 map, float x, float y, float z,
        Optional<uint32> fromMap, Optional<float> fromX, Optional<float> fromY, Optional<float> fromZ)
    {
        Player* bot = FindOnlineBotForDebug(handler, botName);
        if (!bot)
            return false;
        BotRouterPos from{ bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), 0 };
        if (fromMap && fromX && fromY && fromZ)
            from = { *fromMap, *fromX, *fromY, *fromZ, 0 };
        BotRouterConfig cfg;
        cfg.CanFly = BotTravelMgr::CanFlyByTravel(bot);
        BotRouterResult const r = sBotRouter->Plan(bot, from, { map, x, y, z, 0 }, cfg);
        handler->SendSysMessage(Trinity::StringFormat("router plan {} ({:.1f},{:.1f},{:.1f}) uimap {} -> {} ({:.1f},{:.1f},{:.1f}) uimap {}: found={} "
            "hops={} cost={:.1f}s", from.Map, from.X, from.Y, from.Z, r.FromUiMap, map, x, y, z, r.ToUiMap, r.Found ? 1 : 0, r.Hops.size(), r.TotalS));
        for (BotRouterHop const& h : r.Hops)
            handler->SendSysMessage(Trinity::StringFormat("  {} edge={}{} {} ({:.1f},{:.1f},{:.1f}) -> {} ({:.1f},{:.1f},{:.1f}) {:.1f}s '{}'", h.Kind, h.EdgeId,
                h.Reverse ? " reverse" : "", h.Src.Map, h.Src.X, h.Src.Y, h.Src.Z, h.Dst.Map, h.Dst.X, h.Dst.Y, h.Dst.Z, h.CostS, h.Title));
        return true;
    }

    /// `.bots eventlog label [text]` - sets or shows the current event-log run's label.
    static bool HandleBotsEventLogLabelCommand(ChatHandler* handler, Tail rest)
    {
        if (!sBotEventLog->Enabled())
        {
            handler->SendSysMessage("event log off");
            return true;
        }
        int64 const runId = sBotEventLog->GetRunId();
        std::string_view t = rest;
        while (!t.empty() && std::isspace(static_cast<unsigned char>(t.front()))) t.remove_prefix(1);
        while (!t.empty() && std::isspace(static_cast<unsigned char>(t.back()))) t.remove_suffix(1);
        if (t.empty())
        {
            std::string cur = sBotEventLog->GetRunLabel();
            handler->SendSysMessage(fmt::format("event log run {} label {}", runId, cur.empty() ? std::string("(none)") : cur));
            return true;
        }
        bool ok = t.size() <= 64;
        for (char c : t)
            if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '.' || c == '_' || c == '-'))
                ok = false;
        if (!ok)
        {
            handler->SendSysMessage("usage: .bots eventlog label [<text>] - 1..64 characters of A-Z a-z 0-9 . _ -");
            return true;
        }
        sBotEventLog->SetRunLabel(std::string(t));
        handler->SendSysMessage(fmt::format("event log run {} label {}", runId, t));
        return true;
    }

    /// `.bots perf` - the last completed BotPerf window, one BOTPERF line per timer.
    static bool HandleBotsPerfCommand(ChatHandler* handler)
    {
        if (!BotPerf::IsEnabled())
        {
            handler->SendSysMessage("Bot.Perf.Enable is 0");
            return true;
        }

        std::vector<std::string> const lines = BotPerf::LastWindowLines();
        if (lines.empty())
        {
            handler->SendSysMessage("BotPerf is enabled; no window has completed yet (Bot.Perf.WindowSeconds).");
            return true;
        }

        for (std::string const& line : lines)
            handler->SendSysMessage(line);
        return true;
    }

    /// `.bots underworld [online]` - read-only: every `character_bot_roster` character (online from
    /// the world object, offline from its saved position against the map's terrain and navmesh) through the
    /// under-the-world detector. One line per hit, then the total.
    static bool HandleBotsUnderworldCommand(ChatHandler* handler, Optional<std::string_view> scope)
    {
        bool const onlineOnly = scope && *scope == "online";
        if (scope && !onlineOnly)
        {
            handler->SendSysMessage("Usage: .bots underworld [online]");
            handler->SetSentErrorMessage(true);
            return false;
        }

        QueryResult result = CharacterDatabase.Query("SELECT c.guid, c.name, c.map, c.position_x, c.position_y, c.position_z, "
            "c.playerFlags, c.health, c.transguid FROM characters c INNER JOIN character_bot_roster r ON r.guid = c.guid ORDER BY c.guid");
        uint32 total = 0, hits = 0, unchecked = 0;
        std::map<std::string, uint32> skips;
        if (result)
        {
            do
            {
                Field* fields = result->Fetch();
                ObjectGuid const guid = ObjectGuid::Create<HighGuid::Player>(fields[0].GetUInt64());
                std::string const name = fields[1].GetString();
                Player* bot = ObjectAccessor::FindConnectedPlayer(guid);
                bool const online = bot && bot->IsInWorld();
                if (onlineOnly && !online)
                    continue;
                ++total;

                uint32 mapId;
                float x, y, z;
                BotSteer::UnderworldProbe probe;
                if (online)
                {
                    mapId = bot->GetMapId();
                    x = bot->GetPositionX();
                    y = bot->GetPositionY();
                    z = bot->GetPositionZ();
                    probe = BotSteer::ProbeUnderworld(bot);
                }
                else
                {
                    mapId = fields[2].GetUInt16();
                    x = fields[3].GetFloat();
                    y = fields[4].GetFloat();
                    z = fields[5].GetFloat();
                    if (fields[6].GetUInt32() & PLAYER_FLAGS_GHOST || !fields[7].GetUInt32())
                        probe.Skip = "dead";
                    else if (fields[8].GetUInt64())
                        probe.Skip = "transport";
                    else
                        probe = BotSteer::ProbeUnderworldAt(mapId, x, y, z);
                }

                if (!probe.Checked)
                {
                    ++unchecked;
                    ++skips[probe.Skip];
                    continue;
                }
                if (!probe.Under && !probe.Above)
                    continue;

                ++hits;
                handler->PSendSysMessage("  %s guid %s %s %s map %u (%.1f %.1f %.2f) ground_z %.2f floor_below %.2f nearest_poly_dist %s",
                    name.c_str(), std::to_string(guid.GetCounter()).c_str(), online ? "online" : "offline", probe.Under ? "under" : "above",
                    mapId, x, y, z, probe.GroundZ, probe.FloorBelow,
                    probe.Nearest.Found ? Trinity::StringFormat("{:.1f} (poly z {:.2f})", probe.Nearest.Dist, probe.Nearest.Z).c_str() : "none_within_50");
            } while (result->NextRow());
        }

        if (unchecked)
        {
            std::string why;
            for (auto const& [skip, n] : skips)
                why += Trinity::StringFormat("{}{} {}", why.empty() ? "" : ", ", n, skip);
            handler->PSendSysMessage("  not checked: %u (%s)", unchecked, why.c_str());
        }
        if (onlineOnly)
            handler->PSendSysMessage("underworld: %u of %u online", hits, total);
        else
            handler->PSendSysMessage("underworld: %u of %u roster characters", hits, total);
        return true;
    }

    /// `.bots place <bot> <map> <x> <y> <z>` - staging: teleport an online bot to exactly that
    /// point, no ground snapping and no under-the-world probe (so a bot can be staged under the world).
    /// `.bots walkcheck <bot> <x1> <y1> <z1> <x2> <y2> <z2> [drop|jump]` - replay one straight leg
    /// through BotWalkValidator on the bot's map and phase (the bot only lends its map, phase and collision height).
    static bool HandleBotsWalkCheckCommand(ChatHandler* handler, std::string_view botName, float x1, float y1, float z1,
        float x2, float y2, float z2, Optional<std::string_view> kind)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || !bot->IsInWorld())
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        BotWalkValidator::Options options;
        options.FromPath = true;
        options.DeliberateDrop = kind && *kind == "drop";
        options.Jump = kind && *kind == "jump";
        std::string trace;
        if (kind && *kind == "trace")
            options.Trace = &trace;
        Movement::PointsArray const path = { G3D::Vector3(x1, y1, z1), G3D::Vector3(x2, y2, z2) };
        bool const loaded = bot->GetMap()->IsGridLoaded(x1, y1) && bot->GetMap()->IsGridLoaded(x2, y2);
        BotWalkValidator::Result const r = BotWalkValidator::Validate(bot, path, options);
        std::string const line = Trinity::StringFormat("walkcheck map {} ({:.1f},{:.1f},{:.1f}) -> ({:.1f},{:.1f},{:.1f}) {}: verdict={} validated={} "
            "segment={} at=({:.1f},{:.1f}) ground_z={:.1f} line_z={:.1f} detail={:.2f} steps={} probes={} rays={} max_below={:.2f} max_above={:.2f} hit=({:.1f},{:.1f},{:.1f}){} slides={} us={:.1f} grids_loaded={}",
            bot->GetMapId(), x1, y1, z1, x2, y2, z2, kind ? std::string(*kind) : std::string("walk"), BotWalkValidator::ReasonName(r.Why),
            r.Validated ? 1 : 0, r.Segment, r.X, r.Y, r.GroundZ, r.LineZ, r.Detail, r.Steps, r.Probes, r.Rays, r.MaxBelow, r.MaxAbove,
            r.HitX, r.HitY, r.HitZ, r.HitGo ? "go" : "", r.Slides, double(r.Ns) / 1000.0, loaded ? 1 : 0);
        if (sBotEventLog->Enabled())
            BotEvent("Travel", "steer", "walk_check").Bot(bot).By("gm").Str("kind", kind ? std::string(*kind) : std::string("walk"))
                .UInt("map", bot->GetMapId()).Bool("grids_loaded", loaded).UInt("probes", r.Probes).UInt("rays", r.Rays)
                .Real("max_below", r.MaxBelow).Real("max_above", r.MaxAbove).Real("hit_x", r.HitX).Real("hit_y", r.HitY).Real("hit_z", r.HitZ)
                .Bool("hit_go", r.HitGo).UInt("slides", r.Slides).Str("trace", trace)
                .Str("reason", BotWalkValidator::ReasonName(r.Why)).Bool("validated", r.Validated)
                .Real("from_x", x1).Real("from_y", y1).Real("from_z", z1).Real("to_x", x2).Real("to_y", y2).Real("to_z", z2)
                .UInt("segment", r.Segment).Real("at_x", r.X).Real("at_y", r.Y).Real("ground_z", r.GroundZ).Real("line_z", r.LineZ)
                .Real("detail", r.Detail).UInt("steps", r.Steps).Real("walk_us", double(r.Ns) / 1000.0).Emit();
        handler->SendSysMessage(line);
        return true;
    }

    // The liquid the core reads at (x, y, z) for a unit of `height` (Map::GetLiquidStatus): its LiquidType row and the
    // spell that row casts on a unit in it, and the vmap ground under the point.
    static std::string LiquidLine(Map* map, PhaseShift const& phaseShift, float x, float y, float z, float height)
    {
        LiquidData liquid;
        ZLiquidStatus const status = map->GetLiquidStatus(phaseShift, x, y, z, {}, &liquid, height);
        LiquidTypeEntry const* type = status != LIQUID_MAP_NO_WATER ? sLiquidTypeStore.LookupEntry(liquid.entry) : nullptr;
        return Trinity::StringFormat("  liquid: status 0x{:X}{}; ground under {:.2f}", uint32(status), status == LIQUID_MAP_NO_WATER ? std::string(" (none)")
            : Trinity::StringFormat(" entry {} type_flags 0x{:X} level {:.2f} depth_level {:.2f}; LiquidType SoundBank {} SpellID {} MaxDarkenDepth {:.1f}",
                liquid.entry, uint32(liquid.type_flags.AsUnderlyingType()), liquid.level, liquid.depth_level,
                type ? uint32(type->SoundBank) : 0u, type ? type->SpellID : 0u, type ? type->MaxDarkenDepth : 0.0f),
            map->GetHeight(phaseShift, x, y, z + 0.5f, true, MAX_FALL_DISTANCE));
    }

    /// `.bots liquidscan <bot> <x> <y> <z> <radius> <step>` - read-only: the liquid the core reads on a square grid of
    /// `step` yards within `radius` of (x, y) on the bot's map, 0.5 yd above the floor under z (Map::GetHeight with vmaps,
    /// 100 yd search): one line per point with liquid (at most 300) and a count line with the points per LiquidType.
    static bool HandleBotsLiquidScanCommand(ChatHandler* handler, std::string_view botName, float x, float y, float z, float radius, float step)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || !bot->IsInWorld() || step < 0.25f || radius < 0.0f || radius / step > 200.0f)
        {
            handler->PSendSysMessage("Bot '%s' is not online, or the grid is out of range (step >= 0.25, radius / step <= 200).", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        Map* map = bot->GetMap();
        PhaseShift const& phaseShift = bot->GetPhaseShift();
        uint32 points = 0, wet = 0, printed = 0;
        std::map<uint32, uint32> byEntry;
        int32 const n = int32(radius / step);
        for (int32 i = -n; i <= n; ++i)
        {
            for (int32 j = -n; j <= n; ++j)
            {
                float const px = x + i * step;
                float const py = y + j * step;
                float const floorZ = map->GetHeight(phaseShift, px, py, z, true, 100.0f);
                if (floorZ <= INVALID_HEIGHT)
                    continue;
                ++points;
                LiquidData liquid;
                ZLiquidStatus const status = map->GetLiquidStatus(phaseShift, px, py, floorZ + 0.5f, {}, &liquid, bot->GetCollisionHeight());
                if (status == LIQUID_MAP_NO_WATER)
                    continue;
                ++wet;
                ++byEntry[liquid.entry];
                if (printed++ < 300)
                    handler->SendSysMessage(Trinity::StringFormat("  ({:.1f}, {:.1f}) floor {:.2f} status 0x{:X} entry {} level {:.2f}", px, py, floorZ,
                        uint32(status), liquid.entry, liquid.level));
            }
        }
        std::string counts;
        for (auto const& [entry, count] : byEntry)
            counts += Trinity::StringFormat(" {}:{}", entry, count);
        handler->SendSysMessage(Trinity::StringFormat("liquidscan map {} ({:.1f}, {:.1f}, {:.1f}) radius {:.1f} step {:.1f}: {} points with a floor, {} with liquid;{}",
            map->GetId(), x, y, z, radius, step, points, wet, counts.empty() ? std::string(" none") : counts));
        return true;
    }

    /// `.bots navpath <bot> <x> <y> <z> [nodes] [polys] [corners]` - whether the navmesh connects the bot's
    /// spot to a point: the corridor on a private query with `nodes` search nodes (default 65535) and up to `polys`
    /// polygons (default 8192), then the same with the production query's 1024 nodes and MAX_PATH_LENGTH polygons, and
    /// the bot's own PathGenerator answer.
    static bool HandleBotsNavPathCommand(ChatHandler* handler, std::string_view botName, float x, float y, float z,
        Optional<uint32> nodes, Optional<uint32> polys, Optional<uint32> corners)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || !bot->IsInWorld())
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        PathGenerator path(bot);
        path.CalculatePath(x, y, z, false);
        G3D::Vector3 const from(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
        G3D::Vector3 const to(x, y, z);
        std::string const wide = path.DescribeLongPath(from, to, nodes.value_or(65535), polys.value_or(8192), corners.value_or(24));
        std::string const prod = path.DescribeLongPath(from, to, 1024, MAX_PATH_LENGTH, corners.value_or(24));
        // The same wider search with every polygon flag allowed (is a NAV_* flag what separates the two ends?).
        path.SetProbeAnyFlags(true);
        std::string const any = path.DescribeLongPath(from, to, nodes.value_or(65535), polys.value_or(8192), corners.value_or(24));
        path.SetProbeAnyFlags(false);
        G3D::Vector3 const& pe = path.GetActualEndPosition();
        Movement::PointsArray const& pts = path.GetPath();
        G3D::Vector3 const last = pts.empty() ? from : pts.back();
        std::string const gen = Trinity::StringFormat("type={} points={} polys={} end=({:.1f},{:.1f},{:.1f}) last=({:.1f},{:.1f},{:.1f}) {}",
            uint32(path.GetPathType()), pts.size(), path.GetPolyLength(), pe.x, pe.y, pe.z, last.x, last.y, last.z, path.DescribePolyDiag());
        handler->SendSysMessage(Trinity::StringFormat("navpath map {} ({:.1f},{:.1f},{:.1f}) -> ({:.1f},{:.1f},{:.1f})", bot->GetMapId(),
            from.x, from.y, from.z, x, y, z));
        handler->SendSysMessage("  wide: " + wide);
        handler->SendSysMessage("  prod: " + prod);
        handler->SendSysMessage("  any : " + any);
        handler->SendSysMessage("  gen : " + gen);
        handler->SendSysMessage(LiquidLine(bot->GetMap(), bot->GetPhaseShift(), x, y, z, bot->GetCollisionHeight()));
        BotEvent("Travel", "steer", "nav_path").Bot(bot).By("gm").UInt("map", bot->GetMapId())
            .Real("x", from.x).Real("y", from.y).Real("z", from.z).Real("dst_x", x).Real("dst_y", y).Real("dst_z", z)
            .Str("wide", wide).Str("prod", prod).Str("any", any).Str("gen", gen).Emit();
        return true;
    }

    /// `.bots unitpos <bot> [<map>:<instanceId>] <spawnId> [<spawnId> ...]` - read-only: each named creature spawn on the bot's map
    /// instance, its position, alive/combat/engaged state, victim, current movement generator and whether its threat list
    /// holds the bot; one console line and one Debug.test.unitpos row per spawn.
    static bool HandleBotsUnitPosCommand(ChatHandler* handler, std::string_view botName, Tail spawnIds)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || !bot->IsInWorld())
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        // A leading `<map>:<instanceId>` word reads that map instance instead of the bot's own (the bot may have left it).
        std::string_view rest = spawnIds;
        while (!rest.empty() && std::isspace(static_cast<unsigned char>(rest.front()))) rest.remove_prefix(1);
        Map* map = bot->GetMap();
        if (size_t const colon = rest.find(':'); colon != std::string_view::npos && colon < rest.find(' '))
        {
            Optional<uint32> const mapId = Trinity::StringTo<uint32>(rest.substr(0, colon));
            size_t const end = rest.find(' ');
            Optional<uint32> const instanceId = Trinity::StringTo<uint32>(rest.substr(colon + 1, end == std::string_view::npos ? std::string_view::npos : end - colon - 1));
            map = mapId && instanceId ? sMapMgr->FindMap(*mapId, *instanceId) : nullptr;
            if (!map)
            {
                handler->SendSysMessage(Trinity::StringFormat("unitpos map {} not loaded", rest.substr(0, end)));
                handler->SetSentErrorMessage(true);
                return false;
            }
            rest = end == std::string_view::npos ? std::string_view() : rest.substr(end);
        }
        std::istringstream words{ std::string(rest) };
        std::string word;
        while (words >> word)
        {
            Optional<uint64> const spawnId = Trinity::StringTo<uint64>(word);
            Creature* creature = spawnId ? map->GetCreatureBySpawnId(*spawnId) : nullptr;
            if (!creature)
            {
                handler->SendSysMessage(Trinity::StringFormat("unitpos {} not found on map {} instance {}", word, map->GetId(), map->GetInstanceId()));
                continue;
            }
            bool const threatBot = creature->GetThreatManager().IsThreatenedBy(bot->GetGUID(), true);
            float const distBot = bot->GetMap() == map ? bot->GetDistance(creature) : -1.0f;
            uint32 const motion = uint32(creature->GetMotionMaster()->GetCurrentMovementGeneratorType());
            handler->SendSysMessage(Trinity::StringFormat("unitpos {} entry {} alive {} pos ({:.2f},{:.2f},{:.2f}) combat {} engaged {} victim {} motion {} threat_bot {} dist_bot {:.1f}",
                word, creature->GetEntry(), creature->IsAlive() ? 1 : 0, creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(),
                creature->IsInCombat() ? 1 : 0, creature->IsEngaged() ? 1 : 0, creature->GetVictim() ? creature->GetVictim()->GetName() : std::string("none"),
                motion, threatBot ? 1 : 0, distBot));
            BotEvent("Debug", "test", "unitpos").Bot(bot).By("gm").UInt("spawn", *spawnId).UInt("entry", creature->GetEntry())
                .Bool("alive", creature->IsAlive()).Real("unit_x", creature->GetPositionX()).Real("unit_y", creature->GetPositionY())
                .Real("unit_z", creature->GetPositionZ()).Bool("combat", creature->IsInCombat()).Bool("engaged", creature->IsEngaged())
                .Str("victim", creature->GetVictim() ? creature->GetVictim()->GetName() : std::string("none")).UInt("motion", motion)
                .Bool("threat_bot", threatBot).Emit();
        }
        return true;
    }

    /// `.bots widepath <bot> <x> <y> <z>` - the wider search's way from the bot to (x, y, z) as WideWay walks it
    /// (PathGenerator::SearchLongPath, 8192 nodes, 2048 polygons: crossing vertices plus getPolyHeight fills), one line per
    /// point with the navmesh height at its (x, y) (`nav`, NavFloorZ) and the first collision surface down from 4 yd over it
    /// (`top`); then the surface line BuildSurfacePath makes of it, sampled every 0.5 yd for the deepest point under `top`.
    static bool HandleBotsWidePathCommand(ChatHandler* handler, std::string_view botName, float x, float y, float z)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || !bot->IsInWorld())
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        Map* const map = bot->GetMap();
        PhaseShift const& ps = bot->GetPhaseShift();
        PathGenerator gen(bot);
        G3D::Vector3 const from(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
        Movement::PointsArray pts;
        PathGenerator::LongPathResult const r = gen.SearchLongPath(from, G3D::Vector3(x, y, z), 8192, 2048, nullptr, 0, &pts);
        handler->SendSysMessage(Trinity::StringFormat("widepath map {} ({:.2f},{:.2f},{:.2f}) -> ({:.2f},{:.2f},{:.2f}): reached={} polys={} points={}",
            bot->GetMapId(), from.x, from.y, from.z, x, y, z, uint32(r.Reached), r.Polys, pts.size()));
        auto top = [&](float px, float py, float pz) { return map->GetHeight(ps, px, py, pz + 4.0f, true, 8.0f); };
        float len = 0.0f;
        for (size_t i = 0; i < pts.size(); ++i)
        {
            G3D::Vector3 const& p = pts[i];
            if (i)
                len += (p - pts[i - 1]).length();
            float const nav = BotSteer::NavFloorZ(map, ps, p.x, p.y, p.z, 0.5f, 6.0f);
            float const t = top(p.x, p.y, p.z);
            handler->SendSysMessage(Trinity::StringFormat("  p{} len={:.1f} ({:.2f},{:.2f},{:.2f}) nav={:.2f} top={:.2f} top-z={:.2f} headroom={}",
                i, len, p.x, p.y, p.z, nav, t, t > INVALID_HEIGHT ? t - p.z : 0.0f,
                uint32(t > INVALID_HEIGHT && BotSteer::HasHeadroom(map, ps, p.x, p.y, t))));
            if (len > 90.0f)
                break;
        }
        if (pts.size() < 2)
            return true;
        pts.front() = from;
        Movement::PointsArray surface;
        uint32 const added = BotSteer::BuildSurfacePath(map, ps, pts, surface);
        float worst = 0.0f;
        G3D::Vector3 worstAt = from;
        float walked = 0.0f;
        for (size_t i = 1; i < surface.size() && walked <= 90.0f; ++i)
        {
            G3D::Vector3 const a = surface[i - 1], b = surface[i];
            float const seg = (b - a).length();
            uint32 const n = std::max<uint32>(1, uint32(std::ceil(std::hypot(b.x - a.x, b.y - a.y) / 0.5f)));
            for (uint32 k = 0; k < n; ++k)
            {
                G3D::Vector3 const p = a + (b - a) * (float(k) / float(n));
                float const t = top(p.x, p.y, p.z);
                if (t > INVALID_HEIGHT && t - p.z > worst)
                {
                    worst = t - p.z;
                    worstAt = p;
                }
            }
            walked += seg;
        }
        BotWalkValidator::Result const v = BotWalkValidator::Validate(bot, surface);
        handler->SendSysMessage(Trinity::StringFormat("  surface: points={} added={} deepest_under_top={:.2f} at ({:.2f},{:.2f},{:.2f}) walk={} max_below={:.2f}",
            surface.size(), added, worst, worstAt.x, worstAt.y, worstAt.z, BotWalkValidator::ReasonName(v.Why), v.MaxBelow));
        for (size_t i = 0; i < surface.size() && i < 160; ++i)
        {
            G3D::Vector3 const& p = surface[i];
            if (std::hypot(p.x - from.x, p.y - from.y) > 30.0f)
                break;
            float const t = top(p.x, p.y, p.z);
            handler->SendSysMessage(Trinity::StringFormat("  s{} ({:.2f},{:.2f},{:.2f}) top={:.2f}", i, p.x, p.y, p.z, t));
        }
        return true;
    }

    /// `.bots islandreload [on|off]` - whether a stalled walk hop's island test may load the grid of a navmesh
    /// tile its search ran into unloaded (on by default; off shows the `unloaded_edge` verdict, which does not recover).
    static bool HandleBotsIslandReloadCommand(ChatHandler* handler, Optional<std::string_view> mode)
    {
        if (mode)
        {
            if (*mode == "on")
                BotTravelMgr::SetIslandReloadEnabled(true);
            else if (*mode == "off")
                BotTravelMgr::SetIslandReloadEnabled(false);
            else
            {
                handler->SendSysMessage("usage: .bots islandreload [on|off]");
                handler->SetSentErrorMessage(true);
                return false;
            }
        }
        handler->SendSysMessage(Trinity::StringFormat("islandreload {}", BotTravelMgr::IslandReloadEnabled() ? "on" : "off"));
        return true;
    }

    /// `.bots walkprobe <bot> <x> <y> <z>` - the height sources the walk validator reads at one point.
    static bool HandleBotsWalkProbeCommand(ChatHandler* handler, std::string_view botName, float x, float y, float z)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || !bot->IsInWorld())
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        Map* const map = bot->GetMap();
        PhaseShift const& phase = bot->GetPhaseShift();
        uint32 const terrainMapId = PhasingHandler::GetTerrainMapId(phase, map->GetId(), map->GetTerrain(), x, y);
        float const vmapH = VMAP::VMapFactory::createOrGetVMapManager()->getHeight(terrainMapId, x, y, z, 60.0f);
        float const goFloor = map->GetGameObjectFloor(phase, x, y, z, 60.0f);
        float goFloorDoorsOpen, heightDoorsOpen;
        {
            // What the walk validator reads: a closed door a player opens by use is passed through.
            GameObjectModel::PlayerOpenedDoorsScope const passOpenableDoors;
            goFloorDoorsOpen = map->GetGameObjectFloor(phase, x, y, z, 60.0f);
            heightDoorsOpen = map->GetHeight(phase, x, y, z, true, 60.0f);
        }
        std::string const line = Trinity::StringFormat("walkprobe map {} ({:.2f},{:.2f},{:.2f}): grid={:.2f} vmap={:.2f} go_floor={:.2f} height={:.2f} height_novmap={:.2f} go_floor_doors_open={:.2f} height_doors_open={:.2f}",
            map->GetId(), x, y, z, map->GetGridHeight(phase, x, y), vmapH, goFloor,
            map->GetHeight(phase, x, y, z, true, 60.0f), map->GetHeight(phase, x, y, z, false, 60.0f), goFloorDoorsOpen, heightDoorsOpen);
        BotEvent("Travel", "steer", "walk_probe").Bot(bot).By("gm").UInt("map", map->GetId()).Real("x", x).Real("y", y).Real("z", z)
            .Real("grid", map->GetGridHeight(phase, x, y)).Real("vmap", vmapH).Real("go_floor", goFloor)
            .Real("height", map->GetHeight(phase, x, y, z, true, 60.0f)).Real("height_novmap", map->GetHeight(phase, x, y, z, false, 60.0f))
            .Real("go_floor_doors_open", goFloorDoorsOpen).Real("height_doors_open", heightDoorsOpen).Emit();
        handler->SendSysMessage(line);
        return true;
    }

    /// `.bots flyplan <bot> <x> <y> <z> [<fromX> <fromY> <fromZ>]` - the flight plan TryFlyTo would fly from the
    /// bot (or from the given point) to (x, y, z): its shape, refusal and path. Read-only: nothing is launched.
    static bool HandleBotsFlyPlanCommand(ChatHandler* handler, std::string_view botName, float x, float y, float z,
        Optional<float> fromX, Optional<float> fromY, Optional<float> fromZ)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || !bot->IsInWorld())
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        G3D::Vector3 from(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
        if (fromX && fromY && fromZ)
            from = G3D::Vector3(*fromX, *fromY, *fromZ);
        BotTravelMgr::FlightPlan const plan = sBotTravelMgr->PlanFlightLine(bot, x, y, z, /*covered*/ true, &from);
        std::string pts;
        for (G3D::Vector3 const& p : plan.Path)
            pts += Trinity::StringFormat("{}({:.1f},{:.1f},{:.1f})", pts.empty() ? "" : " ", p.x, p.y, p.z);
        handler->SendSysMessage(Trinity::StringFormat("flyplan map {} ({:.1f},{:.1f},{:.1f}) -> ({:.1f},{:.1f},{:.1f}): ok={} shape={} smooth={} "
            "cruise={:.1f} length={:.1f} detail={} refusal={} path={}", bot->GetMapId(), from.x, from.y, from.z, x, y, z, plan.Ok ? 1 : 0,
            plan.Shape, plan.Smooth ? 1 : 0, plan.Cruise, plan.Length, plan.ShapeDetail.empty() ? "-" : plan.ShapeDetail,
            plan.Refusal.empty() ? "-" : plan.Refusal, pts.empty() ? "-" : pts));
        // A start under a roof is left on foot, for the open place the flight is clear from.
        if (!plan.Ok && plan.StartCovered && !fromX)
        {
            G3D::Vector3 launch;
            std::string why;
            bool const found = sBotTravelMgr->FindFlightGate(bot, from, G3D::Vector3(x, y, z), /*wayOut*/ true, launch, why);
            handler->SendSysMessage(found ? Trinity::StringFormat("flyplan launch: ({:.1f},{:.1f},{:.1f}): {}", launch.x, launch.y, launch.z, why)
                : Trinity::StringFormat("flyplan launch: none: {}", why));
        }
        // A target indoors, or under a roof no covered shape reaches, is landed at the open-sky point TryFlyTo cuts the
        // leg back to, and walked from there.
        if (!plan.Ok && (plan.TargetIndoors || plan.TargetCovered))
        {
            float ex = x, ey = y, ez = z;
            std::string why;
            if (!sBotTravelMgr->CutBackToOpenSky(bot, from, x, y, z, ex, ey, ez, why))
            {
                handler->SendSysMessage(Trinity::StringFormat("flyplan open_sky: none ({}): {}", plan.TargetIndoors ? "indoors" : "covered", why));
                return true;
            }
            BotTravelMgr::FlightPlan cut = sBotTravelMgr->PlanFlightLine(bot, ex, ey, ez, /*covered*/ true, &from);
            G3D::Vector3 landing;
            if (!cut.Ok && !cut.StartCovered && sBotTravelMgr->FindFlightGate(bot, G3D::Vector3(x, y, z), from, /*wayOut*/ false, landing, why))
            {
                ex = landing.x;
                ey = landing.y;
                ez = landing.z;
                cut = sBotTravelMgr->PlanFlightLine(bot, ex, ey, ez, /*covered*/ true, &from);
            }
            std::string cutPts;
            for (G3D::Vector3 const& p : cut.Path)
                cutPts += Trinity::StringFormat("{}({:.1f},{:.1f},{:.1f})", cutPts.empty() ? "" : " ", p.x, p.y, p.z);
            handler->SendSysMessage(Trinity::StringFormat("flyplan open_sky ({}): end=({:.1f},{:.1f},{:.1f}) {:.1f} yd from the target; cut={}; "
                "ok={} shape={} length={:.1f} detail={} refusal={} path={}", plan.TargetIndoors ? "indoors" : "covered", ex, ey, ez,
                std::sqrt((ex - x) * (ex - x) + (ey - y) * (ey - y) + (ez - z) * (ez - z)), why, cut.Ok ? 1 : 0, cut.Shape, cut.Length,
                cut.ShapeDetail.empty() ? "-" : cut.ShapeDetail, cut.Refusal.empty() ? "-" : cut.Refusal, cutPts.empty() ? "-" : cutPts));
        }
        return true;
    }

    /// `.bots walkstats [reset]` - the walk validator's exact per-leg cost since the last reset.
    static bool HandleBotsWalkStatsCommand(ChatHandler* handler, Optional<std::string_view> reset)
    {
        bool const doReset = reset && *reset == "reset";
        BotWalkValidator::Stats const st = BotWalkValidator::ReadStats(doReset);
        double const secs = std::max(double(st.WindowMs) / 1000.0, 0.001);
        std::string reasons;
        for (uint32 i = 0; i < 9; ++i)
            if (st.ByReason[i])
                reasons += Trinity::StringFormat("{}{}={}", reasons.empty() ? "" : ",", BotWalkValidator::ReasonName(BotWalkValidator::Reason(i)), st.ByReason[i]);
        std::string const line = Trinity::StringFormat("WALKSTATS bots={} window_s={:.1f} legs={} legs_per_s={:.2f} rejected={} p50_us={:.1f} p90_us={:.1f} "
            "p99_us={:.1f} max_us={:.1f} mean_us={:.1f} total_us={:.0f} core_pct={:.4f} steps_per_leg={:.1f} probes_per_leg={:.1f} rays_per_leg={:.1f} reasons={}{}",
            sBotMgr->GetBotCount(), secs, st.Legs, double(st.Legs) / secs, st.Rejected, st.P50Us, st.P90Us, st.P99Us, st.MaxUs, st.MeanUs,
            st.TotalUs, st.TotalUs / (secs * 1e6) * 100.0,
            st.Legs ? double(st.Steps) / double(st.Legs) : 0.0, st.Legs ? double(st.Probes) / double(st.Legs) : 0.0,
            st.Legs ? double(st.Rays) / double(st.Legs) : 0.0, reasons.empty() ? "-" : reasons, doReset ? " (reset)" : "");
        handler->SendSysMessage(line);
        return true;
    }

    /// `.bots moveto <bot> <x> <y> <z> [timeoutSec] [walk|steer|fly]`
    static bool HandleBotsMoveToCommand(ChatHandler* handler, std::string_view botName, float x, float y, float z,
        Optional<uint32> timeoutSec, Optional<std::string_view> mode)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || !bot->IsInWorld())
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        std::string_view const m = mode ? *mode : std::string_view();
        std::string error;
        if (!sBotQuestMgr->StartMoveTo(bot, x, y, z, timeoutSec.value_or(300), m, error))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }
        BotEvent("Travel", "steer", "moveto").Bot(bot).By("gm").Real("x", x).Real("y", y).Real("z", z)
            .UInt("timeout_s", timeoutSec.value_or(300)).Str("mode", m.empty() ? std::string_view("fly") : m).Emit();
        handler->PSendSysMessage("Bot '%s' moveto (%.2f, %.2f, %.2f) started (%s).", std::string(botName).c_str(), x, y, z, m.empty() ? "fly" : std::string(m).c_str());
        return true;
    }

    /// `.bots mark <botname> <icon> <creature spawn guid|clear>`: set or clear a raid target icon
    /// on the named bot's group, as the command issuer (Empty from the console). Icon = 0-7 or its name.
    static bool HandleBotsDifficultyCommand(ChatHandler* handler, std::string_view botName, uint32 difficultyId)
    {
        Player* bot = FindStagedBot(handler, botName);
        if (!bot)
            return false;

        DifficultyEntry const* difficulty = sDifficultyStore.LookupEntry(difficultyId);
        if (!difficulty || difficulty->InstanceType != MAP_RAID)
        {
            handler->SendSysMessage(Trinity::StringFormat("{} is not a raid difficulty.", difficultyId));
            handler->SetSentErrorMessage(true);
            return false;
        }

        bot->SetRaidDifficultyID(Difficulty(difficultyId));
        Group* group = bot->GetGroup();
        if (group)
            group->SetRaidDifficultyID(Difficulty(difficultyId));

        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' raid difficulty {} ({}){}.", bot->GetName(), difficultyId,
            difficulty->Name[DEFAULT_LOCALE], group ? ", its group's too" : ""));
        return true;
    }

    /// `.bots unbind <botname> [<mapId>]`: the console's `.instance unbind` for a bot - its instance locks (all, or the
    /// map's) are reset, so its next entry makes a fresh instance. A bot that leads its group (or has none) first resets
    /// its instances as a player does (CMSG_RESET_INSTANCES): an empty instance still loaded holds its lock in use.
    static bool HandleBotsUnbindCommand(ChatHandler* handler, std::string_view botName, Optional<uint32> mapId)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || !bot->IsInWorld())
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        std::string resetNote = "no instance reset (not the group's leader)";
        if (!bot->GetGroup() || bot->GetGroup()->IsLeader(bot->GetGUID()))
        {
            WorldPackets::Instance::ResetInstances packet{ WorldPacket(CMSG_RESET_INSTANCES) };
            bot->GetSession()->HandleResetInstancesOpcode(packet);
            resetNote = "instances reset through CMSG_RESET_INSTANCES";
        }
        std::vector<InstanceLock const*> reset;
        std::vector<InstanceLock const*> kept;
        sInstanceLockMgr.ResetInstanceLocksForPlayer(bot->GetGUID(), mapId, {}, &reset, &kept);
        std::string list;
        for (InstanceLock const* lock : reset)
            list += Trinity::StringFormat(" map {} difficulty {} instance {};", lock->GetMapId(), uint32(lock->GetDifficultyId()), lock->GetInstanceId());
        // A lock in use belongs to an instance still loaded. An empty one is expired now (its unload follows on the map's
        // next update), so the next `.bots unbind` resets the lock.
        std::string keptList;
        for (InstanceLock const* lock : kept)
        {
            std::string state = "players inside";
            if (InstanceMap* instance = sMapMgr->FindMap(lock->GetMapId(), lock->GetInstanceId()) ? sMapMgr->FindMap(lock->GetMapId(), lock->GetInstanceId())->ToInstanceMap() : nullptr)
            {
                if (!instance->HavePlayers())
                    state = instance->Reset(InstanceResetMethod::Expire) == InstanceResetResult::Success ? "empty, expired: unbind again" : "empty, reset refused";
            }
            else
                state = "not loaded";
            keptList += Trinity::StringFormat(" map {} difficulty {} instance {} ({});", lock->GetMapId(), uint32(lock->GetDifficultyId()), lock->GetInstanceId(), state);
        }
        handler->SendSysMessage(Trinity::StringFormat("Bot '{}' {}; unbound {} lock(s):{} kept {}:{}", bot->GetName(), resetNote, reset.size(), list, kept.size(), keptList));
        return true;
    }

    static bool HandleBotsMarkCommand(ChatHandler* handler, std::string_view botName, std::string_view iconArg, std::string_view targetArg)
    {
        static char const* const iconNames[TARGET_ICONS_COUNT] = { "Star", "Circle", "Diamond", "Triangle", "Moon", "Square", "Cross", "Skull" };

        auto refuse = [&](std::string const& text)
        {
            handler->SendSysMessage(text);
            handler->SetSentErrorMessage(true);
            return false;
        };

        int icon = -1;
        for (int i = 0; i < TARGET_ICONS_COUNT; ++i)
            if (StringEqualI(iconArg, iconNames[i]) || iconArg == std::to_string(i))
                icon = i;
        if (icon < 0)
            return refuse("Unknown icon '" + std::string(iconArg) + "' (0-7: Star Circle Diamond Triangle Moon Square Cross Skull).");

        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || !bot->IsInWorld())
            return refuse("Bot '" + std::string(botName) + "' is not online.");

        Group* group = bot->GetGroup();
        if (!group)
            return refuse("Bot '" + std::string(botName) + "' is in no group.");

        ObjectGuid const issuer = handler->GetSession() && handler->GetSession()->GetPlayer()
            ? handler->GetSession()->GetPlayer()->GetGUID() : ObjectGuid::Empty;

        if (StringEqualI(targetArg, "clear"))
        {
            group->SetTargetIcon(uint8(icon), ObjectGuid::Empty, issuer);
            BotEvent("Combat", "target", "mark").Bot(bot).By("gm").UInt("icon", icon).Bool("cleared", true).Emit();
            handler->PSendSysMessage("Group of '%s': %s mark cleared.", std::string(botName).c_str(), iconNames[icon]);
            return true;
        }

        Optional<uint64> const spawnId = Trinity::StringTo<uint64>(targetArg);
        Creature* creature = spawnId ? bot->GetMap()->GetCreatureBySpawnId(*spawnId) : nullptr;
        if (!creature)
            return refuse("Creature spawn '" + std::string(targetArg) + "' not found on map " + std::to_string(bot->GetMapId()) + ".");

        group->SetTargetIcon(uint8(icon), creature->GetGUID(), issuer);
        BotEvent("Combat", "target", "mark").Bot(bot).By("gm").UInt("icon", icon).Bool("cleared", false)
            .UInt("entry", creature->GetEntry()).Str("spawn", targetArg).Emit();
        handler->PSendSysMessage("Group of '%s': %s mark set on '%s' (entry %u, spawn %s).", std::string(botName).c_str(),
            iconNames[icon], creature->GetName().c_str(), creature->GetEntry(), std::string(targetArg).c_str());
        return true;
    }

    /// `.bots view <botname>|off`: the invoking GM's client camera rides the named bot (BotMgr::StartView),
    /// following it onto every map and instance it enters, until `.bots view off` or a logout.
    static bool HandleBotsViewCommand(ChatHandler* handler, std::string_view botName)
    {
        Player* observer = handler->GetSession() ? handler->GetSession()->GetPlayer() : nullptr;
        if (!observer)
            return false;

        if (StringEqualI(botName, "off"))
        {
            ObjectGuid const viewed = sBotMgr->GetViewedBot(observer->GetGUID());
            if (!sBotMgr->StopView(observer))
            {
                handler->SendSysMessage("You view no bot.");
                handler->SetSentErrorMessage(true);
                return false;
            }
            BotEvent("Debug", "view", "stop").Guid(viewed).By("gm").Str("observer", observer->GetName()).Emit();
            handler->PSendSysMessage("Bot view off.");
            return true;
        }

        // A visible or non-GM observer would be a party's target, a leash's member or an instance script's player.
        if (!observer->IsGameMaster())
        {
            handler->SendSysMessage("Bot view needs GM mode (.gm on, .gm visible off).");
            handler->SetSentErrorMessage(true);
            return false;
        }

        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || bot == observer)
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        if (!bot->GetSession() || !bot->GetSession()->IsBotSession())
        {
            handler->PSendSysMessage("'%s' is not a bot.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }

        sBotMgr->StartView(observer, bot->GetGUID());
        BotEvent("Debug", "view", "start").Bot(bot).By("gm").Str("observer", observer->GetName()).Emit();
        handler->PSendSysMessage("Viewing bot '%s' (map %u instance %u).", bot->GetName().c_str(), bot->GetMapId(), bot->GetInstanceId());
        return true;
    }

    static bool HandleBotsPlaceCommand(ChatHandler* handler, std::string_view botName, uint32 mapId, float x, float y, float z)
    {
        Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName));
        if (!bot || !bot->IsInWorld())
        {
            handler->PSendSysMessage("Bot '%s' is not online.", std::string(botName).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }

        std::string error;
        if (!sBotMgr->TeleportBotTo(std::string(botName), mapId, x, y, z, error, "place"))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        handler->PSendSysMessage("Bot '%s' placed at (%.2f, %.2f, %.2f) map %u (exact point).", std::string(botName).c_str(), x, y, z, mapId);
        return true;
    }

    /// The surfaces at (x, y) on a loaded map (`.bots floors <map> <x> <y> [instanceId|botName]`), top-down. Each probe searches the full depth from SURFACE_EPS_YD under the last
    /// hit, so the underside of a floor slab is listed under its top face. Per surface: what the core reads there
    /// (GetFullTerrainStatusForPosition: area, outdoors, WMO root/group), its standing room (BotSteer::HasHeadroom) and
    /// the gap to the surface above.
    static void ListFloors(Map* map, float x, float y, std::vector<std::pair<float, PositionFullTerrainStatus>>& out)
    {
        PhaseShift const& ps = PhasingHandler::GetEmptyPhaseShift();
        constexpr uint32 MAX_PROBES = 64;
        float from = MAX_HEIGHT;
        for (uint32 i = 0; i < MAX_PROBES; ++i)
        {
            float const h = map->GetHeight(ps, x, y, from, true, 2.0f * MAX_HEIGHT);
            if (!std::isfinite(h) || h <= INVALID_HEIGHT || h >= from)
                break;
            PositionFullTerrainStatus status;
            map->GetFullTerrainStatusForPosition(ps, x, y, h, status);
            out.emplace_back(h, status);
            from = h - BotSteer::SURFACE_EPS_YD;
        }
    }

    /// The map a floors/wmoscan command reads. `where` is an instance id (digits) or an online bot's name (its map must be
    /// `mapId`); without it: the invoking player's map when it is on `mapId`, else instance 0, else the single loaded
    /// instance of the map. Several loaded instances are refused, listing their ids.
    static Map* ResolveCommandMap(ChatHandler* handler, uint32 mapId, Optional<std::string_view> where, std::string& error)
    {
        if (where && !where->empty())
        {
            std::string const arg(*where);
            if (arg.find_first_not_of("0123456789") == std::string::npos)
            {
                uint32 const instanceId = uint32(std::strtoul(arg.c_str(), nullptr, 10));
                Map* map = sMapMgr->FindMap(mapId, instanceId);
                if (!map)
                    error = Trinity::StringFormat("Map {} instance {} is not loaded.", mapId, instanceId);
                return map;
            }
            Player* player = ObjectAccessor::FindConnectedPlayerByName(arg);
            if (!player || !player->IsInWorld())
            {
                error = Trinity::StringFormat("Bot '{}' is not online in world.", arg);
                return nullptr;
            }
            if (player->GetMapId() != mapId)
            {
                error = Trinity::StringFormat("Bot '{}' is on map {}, not map {}.", arg, player->GetMapId(), mapId);
                return nullptr;
            }
            return player->GetMap();
        }
        if (WorldSession* session = handler->GetSession())
            if (Player* me = session->GetPlayer(); me && me->IsInWorld() && me->GetMapId() == mapId)
                return me->GetMap();
        if (Map* map = sMapMgr->FindMap(mapId, 0))
            return map;
        std::vector<Map*> loaded;
        sMapMgr->DoForAllMapsWithMapId(mapId, [&](Map* m) { loaded.push_back(m); });
        if (loaded.size() == 1)
            return loaded.front();
        if (loaded.empty())
            error = Trinity::StringFormat("Map {} has no loaded instance.", mapId);
        else
        {
            error = Trinity::StringFormat("Map {} has {} loaded instances, name one (instance ids:", mapId, loaded.size());
            for (Map* m : loaded)
                error += Trinity::StringFormat(" {}", m->GetInstanceId());
            error += ") or a bot on it.";
        }
        return nullptr;
    }

    static bool HandleBotsFloorsCommand(ChatHandler* handler, uint32 mapId, float x, float y, Optional<std::string_view> where)
    {
        std::string error;
        Map* map = ResolveCommandMap(handler, mapId, where, error);
        if (!map || !MapManager::IsValidMapCoord(mapId, x, y))
        {
            handler->PSendSysMessage("%s", map ? Trinity::StringFormat("({:.1f}, {:.1f}) is off map {}.", x, y, mapId).c_str() : error.c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        std::vector<std::pair<float, PositionFullTerrainStatus>> floors;
        ListFloors(map, x, y, floors);
        handler->PSendSysMessage("Surfaces at (%.2f, %.2f) map %u instance %u, top-down (grid height %.2f):", x, y, mapId, map->GetInstanceId(),
            map->GetGridHeight(PhasingHandler::GetEmptyPhaseShift(), x, y));
        float above = MAX_HEIGHT;
        for (auto const& [h, st] : floors)
        {
            PositionFullTerrainStatus raw;
            map->GetFullTerrainStatusForPosition(PhasingHandler::GetEmptyPhaseShift(), x, y, h - Z_OFFSET_FIND_HEIGHT, raw);
            handler->PSendSysMessage("  z %.2f gap_above %.2f headroom %u | area %u outdoors %u wmo root %d group %d | at z-%.1f: area %u outdoors %u group %d",
                h, above - h, uint32(BotSteer::HasHeadroom(map, PhasingHandler::GetEmptyPhaseShift(), x, y, h)),
                st.areaId, uint32(st.outdoors), st.wmoLocation ? st.wmoLocation->RootId : -1, st.wmoLocation ? st.wmoLocation->GroupId : -1,
                Z_OFFSET_FIND_HEIGHT, raw.areaId, uint32(raw.outdoors), raw.wmoLocation ? raw.wmoLocation->GroupId : -1);
            above = h;
        }
        return true;
    }

    /// `.bots eyes <map> <ax> <ay> <az> <bx> <by> <bz> [instanceId|botName]`: the two-way eye-height sight test
    /// (BotSteer::EyesMeetAt) between two feet points, split per direction into the static (vmap, M2 ignored) and the
    /// dynamic (gameobject) test, with each blocked ray's first hit point, the clear height over each foot and the eye
    /// heights at which the eyes meet (read-only). The eye height is the named bot's collision height, else 2.0.
    static bool HandleBotsEyesCommand(ChatHandler* handler, uint32 mapId, float ax, float ay, float az, float bx, float by, float bz, Optional<std::string_view> where)
    {
        std::string error;
        Map* map = ResolveCommandMap(handler, mapId, where, error);
        if (!map)
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }
        float eye = 2.0f;
        PhaseShift const* phase = &PhasingHandler::GetEmptyPhaseShift();
        if (where && !where->empty() && std::string(*where).find_first_not_of("0123456789") != std::string::npos)
            if (Player* p = ObjectAccessor::FindConnectedPlayerByName(std::string(*where)))
            {
                eye = p->GetCollisionHeight();
                phase = &p->GetPhaseShift();
            }
        auto los = [&](G3D::Vector3 const& s, G3D::Vector3 const& e, LineOfSightChecks checks)
        {
            return map->isInLineOfSight(*phase, s.x, s.y, s.z, e.x, e.y, e.z, checks, VMAP::ModelIgnoreFlags::M2);
        };
        // The first blocked point along s->e: the shortest prefix of the ray that fails (a longer prefix holds every
        // surface a shorter one does).
        auto firstHit = [&](G3D::Vector3 const& s, G3D::Vector3 const& e, LineOfSightChecks checks, G3D::Vector3& hit)
        {
            if (los(s, e, checks))
                return false;
            float lo = 0.0f, hi = 1.0f;
            for (int i = 0; i < 30; ++i)
            {
                float const mid = 0.5f * (lo + hi);
                if (los(s, s + (e - s) * mid, checks))
                    lo = mid;
                else
                    hi = mid;
            }
            hit = s + (e - s) * hi;
            return true;
        };
        G3D::Vector3 const A(ax, ay, az + eye), B(bx, by, bz + eye);
        handler->PSendSysMessage("Eyes map %u instance %u eye %.3f: A (%.2f, %.2f, %.2f) eye z %.2f, B (%.2f, %.2f, %.2f) eye z %.2f, dist %.2f; EyesMeetAt %u",
            mapId, map->GetInstanceId(), eye, ax, ay, az, A.z, bx, by, bz, B.z, (A - B).magnitude(),
            uint32(BotSteer::EyesMeetAt(map, *phase, A.x, A.y, A.z, B.x, B.y, B.z)));
        struct Kind { char const* Name; LineOfSightChecks Checks; };
        Kind const kinds[] = { { "static", LINEOFSIGHT_CHECK_VMAP }, { "dynamic", LINEOFSIGHT_CHECK_GOBJECT } };
        for (int dir = 0; dir < 2; ++dir)
        {
            G3D::Vector3 const& s = dir ? B : A;
            G3D::Vector3 const& e = dir ? A : B;
            for (Kind const& k : kinds)
            {
                G3D::Vector3 hit;
                if (firstHit(s, e, k.Checks, hit))
                    handler->PSendSysMessage("  %s %s: blocked, first hit (%.3f, %.3f, %.3f) %.3f yd from the start",
                        dir ? "B->A" : "A->B", k.Name, hit.x, hit.y, hit.z, (hit - s).magnitude());
                else
                    handler->PSendSysMessage("  %s %s: clear", dir ? "B->A" : "A->B", k.Name);
            }
            float rx, ry, rz;
            bool const vh = VMAP::VMapFactory::createOrGetVMapManager()->getObjectHitPos(PhasingHandler::GetTerrainMapId(*phase, map->GetId(),
                map->GetTerrain(), s.x, s.y), s.x, s.y, s.z, e.x, e.y, e.z, rx, ry, rz, 0.0f);
            float dx, dy, dz;
            bool const dh = map->getObjectHitPos(*phase, s.x, s.y, s.z, e.x, e.y, e.z, dx, dy, dz, 0.0f);
            handler->PSendSysMessage("  %s getObjectHitPos: vmap (M2 included) %u (%.3f, %.3f, %.3f); dynamic %u (%.3f, %.3f, %.3f)",
                dir ? "B->A" : "A->B", uint32(vh), rx, ry, rz, uint32(dh), dx, dy, dz);
        }
        for (int end = 0; end < 2; ++end)
        {
            float const x = end ? bx : ax, y = end ? by : ay, z = end ? bz : az;
            G3D::Vector3 const s(x, y, z + 0.1f), e(x, y, z + 10.1f);
            std::string line = Trinity::StringFormat("  {} clear height over the feet (from z+0.1, up to 10):", end ? "B" : "A");
            for (Kind const& k : kinds)
            {
                G3D::Vector3 hit;
                if (firstHit(s, e, k.Checks, hit))
                    line += Trinity::StringFormat(" {} {:.3f}", k.Name, hit.z - z);
                else
                    line += Trinity::StringFormat(" {} >10", k.Name);
                G3D::Vector3 down;
                if (firstHit({ x, y, z + eye }, { x, y, z + 0.1f }, k.Checks, down))
                    line += Trinity::StringFormat(" (eye->down hit at +{:.3f})", down.z - z);
            }
            handler->SendSysMessage(line);
        }
        // The eye heights unscaled and scaled up by 30% (Avatar's SPELL_AURA_MOD_SCALE): the raw eye (z + height) and the
        // clear eye (BotSteer::EyeZ) at each end.
        for (float scale : { 1.0f, 1.3f })
        {
            float const h = eye * scale;
            float const ea = BotSteer::EyeZ(map, *phase, ax, ay, az, h), eb = BotSteer::EyeZ(map, *phase, bx, by, bz, h);
            handler->PSendSysMessage("  height %.3f (x%.1f): raw eyes z %.3f / %.3f meet %u; EyeZ %.3f / %.3f meet %u",
                h, scale, az + h, bz + h, uint32(BotSteer::EyesMeetAt(map, *phase, ax, ay, az + h, bx, by, bz + h)),
                ea, eb, uint32(BotSteer::EyesMeetAt(map, *phase, ax, ay, ea, bx, by, eb)));
        }
        float const heights[] = { 0.25f, 0.5f, 0.75f, 1.0f, 1.25f, 1.5f, 1.75f, eye, eye * 1.3f };
        handler->SendSysMessage("  EyesMeetAt by raw eye height (rows A, columns B): 0.25 0.5 0.75 1.0 1.25 1.5 1.75 eye eye*1.3");
        for (float ha : heights)
        {
            std::string row = Trinity::StringFormat("   A {:.2f}:", ha);
            for (float hb : heights)
                row += BotSteer::EyesMeetAt(map, *phase, ax, ay, az + ha, bx, by, bz + hb) ? " 1" : " 0";
            handler->SendSysMessage(row);
        }
        return true;
    }

    /// `.bots wmoscan <map> <x0> <y0> <x1> <y1> <step> [instanceId|botName]`: every WMO group the surfaces of a grid of points over a box read (ListFloors at each point), with the
    /// points' 2D bounds and z range per root/group and whether the core reads it outdoors.
    static bool HandleBotsWmoScanCommand(ChatHandler* handler, uint32 mapId, float x0, float y0, float x1, float y1, float step, Optional<std::string_view> where)
    {
        std::string error;
        Map* map = ResolveCommandMap(handler, mapId, where, error);
        if (!error.empty())
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }
        if (!map || step < 0.5f || std::fabs(x1 - x0) / step * std::fabs(y1 - y0) / step > 40000.0f)
        {
            handler->SendSysMessage("Usage: .bots wmoscan <map> <x0> <y0> <x1> <y1> <step >= 0.5> [instanceId|botName], at most 40000 points, on a loaded map.");
            handler->SetSentErrorMessage(true);
            return false;
        }
        struct Box { float MinX, MaxX, MinY, MaxY, MinZ, MaxZ; uint32 Points; bool Out, In; uint32 Area; };
        std::map<std::pair<int32, int32>, Box> boxes;
        for (float x = std::min(x0, x1); x <= std::max(x0, x1); x += step)
            for (float y = std::min(y0, y1); y <= std::max(y0, y1); y += step)
            {
                std::vector<std::pair<float, PositionFullTerrainStatus>> floors;
                ListFloors(map, x, y, floors);
                for (auto const& [h, st] : floors)
                {
                    if (!st.wmoLocation)
                        continue;
                    auto [it, fresh] = boxes.try_emplace({ st.wmoLocation->RootId, st.wmoLocation->GroupId }, Box{ x, x, y, y, h, h, 0, false, false, st.areaId });
                    Box& b = it->second;
                    b.MinX = std::min(b.MinX, x); b.MaxX = std::max(b.MaxX, x);
                    b.MinY = std::min(b.MinY, y); b.MaxY = std::max(b.MaxY, y);
                    b.MinZ = std::min(b.MinZ, h); b.MaxZ = std::max(b.MaxZ, h);
                    ++b.Points;
                    (st.outdoors ? b.Out : b.In) = true;
                }
            }
        handler->PSendSysMessage("WMO groups over (%.1f, %.1f)-(%.1f, %.1f) step %.1f map %u instance %u: %u", x0, y0, x1, y1, step, mapId, map->GetInstanceId(), uint32(boxes.size()));
        for (auto const& [key, b] : boxes)
            handler->PSendSysMessage("  root %d group %d area %u: x %.1f..%.1f y %.1f..%.1f z %.2f..%.2f points %u outdoors %s",
                key.first, key.second, b.Area, b.MinX, b.MaxX, b.MinY, b.MaxY, b.MinZ, b.MaxZ, b.Points,
                b.Out && b.In ? "mixed" : b.Out ? "yes" : "no");
        return true;
    }

    /// `.bots position <botname>` - where the bot is *now*. An online bot answers
    /// from the world object; a parked one from its character row, which is what
    /// its next login will load. Needed because the `characters` row is only a
    /// snapshot (periodic save, logout or `.saveall`), so reading the DB during a
    /// test can show where the bot *was*.
    static bool HandleBotsPositionCommand(ChatHandler* handler, std::string_view botName)
    {
        BotMgr::BotLocation location;
        std::string error;
        if (!sBotMgr->GetBotLocation(std::string(botName), location, error))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        handler->PSendSysMessage("Bot '%s' is %s at (%.1f, %.1f, %.1f) map %u, orientation %.2f.",
            std::string(botName).c_str(), location.Online ? "online" : "parked",
            location.X, location.Y, location.Z, location.MapId, location.Orientation);

        if (!location.Online)
            handler->SendSysMessage("(parked: the saved position, i.e. where the next login starts)");
        else if (Player* bot = ObjectAccessor::FindConnectedPlayerByName(std::string(botName)); bot && bot->IsInWorld())
        {
            // Ground and navmesh at the bot (the steering diagnostics): the floor with and without vmaps,
            // the grid cell, and the nearest navmesh poly within a growing horizontal box (50 yd vertical).
            Map* map = bot->GetMap();
            float const x = bot->GetPositionX(), y = bot->GetPositionY(), z = bot->GetPositionZ();
            GridCoord const grid = Trinity::ComputeGridCoord(x, y);
            // The area the terrain reads here now (GetZoneAndAreaId) and the bot's cached one (its last area update),
            // with the terrain map the phase shift picks (a terrain swap's child map, or the map itself).
            uint32 terrainZone = 0, terrainArea = 0;
            map->GetZoneAndAreaId(bot->GetPhaseShift(), terrainZone, terrainArea, x, y, z);
            handler->PSendSysMessage("  area: terrain area %u zone %u (terrain map %u); bot area %u zone %u",
                terrainArea, terrainZone, PhasingHandler::GetTerrainMapId(bot->GetPhaseShift(), map->GetId(), map->GetTerrain(), x, y),
                bot->GetAreaId(), bot->GetZoneId());
            handler->PSendSysMessage("  ground: vmap %.2f, no-vmap %.2f, from top %.2f; grid [%u, %u]; flying %u can_fly %u swimming %u",
                map->GetHeight(bot->GetPhaseShift(), x, y, z, true, MAX_FALL_DISTANCE),
                map->GetHeight(bot->GetPhaseShift(), x, y, z, false, MAX_FALL_DISTANCE),
                map->GetHeight(bot->GetPhaseShift(), x, y, MAX_HEIGHT, true, MAX_FALL_DISTANCE),
                63 - grid.x_coord, 63 - grid.y_coord, uint32(bot->IsFlying()), uint32(bot->CanFly()), uint32(bot->IsInWater()));
            // The fall state the dungeon finder's teleport reads (`LFGMgr::TeleportPlayer` refuses
            // `IsFalling() || UNIT_STATE_JUMPING`): the movement flags a client would clear on landing, and the
            // spline's own fall.
            handler->PSendSysMessage("  fall: falling %u (flag falling %u, falling_far %u), jumping %u, spline %s falling %u; movement flags 0x%X",
                uint32(bot->IsFalling()), uint32(bot->HasUnitMovementFlag(MOVEMENTFLAG_FALLING)),
                uint32(bot->HasUnitMovementFlag(MOVEMENTFLAG_FALLING_FAR)), uint32(bot->HasUnitState(UNIT_STATE_JUMPING)),
                bot->movespline->Finalized() ? "finalized" : "live", uint32(bot->movespline->isFalling()),
                uint32(bot->GetUnitMovementFlags()));
            // The transport the bot rides (its frame offset and the transport's live position), or none.
            if (TransportBase* const ridden = bot->GetTransport())
            {
                Transport const* const tr = map->GetTransport(ridden->GetTransportGUID());
                Position const& local = bot->m_movementInfo.transport.pos;
                handler->SendSysMessage(Trinity::StringFormat("  transport: {} entry {} counter {} spawn map {}; local ({:.2f}, {:.2f}, {:.2f}, {:.2f}); ship ({:.2f}, {:.2f}, {:.2f}, {:.3f}); server ms {}",
                    tr ? tr->GetName() : std::string("?"), tr ? tr->GetEntry() : 0u, ridden->GetTransportGUID().GetCounter(),
                    tr ? tr->GetMapIdForSpawning() : -1, local.GetPositionX(), local.GetPositionY(), local.GetPositionZ(), local.GetOrientation(),
                    tr ? tr->GetPositionX() : 0.0f, tr ? tr->GetPositionY() : 0.0f, tr ? tr->GetPositionZ() : 0.0f, tr ? tr->GetOrientation() : 0.0f,
                    getMSTime()));
            }
            else
                handler->PSendSysMessage("  transport: none; server ms %u", getMSTime());
            uint32 meshMapId = 0;
            if (dtNavMeshQuery const* query = BotSteer::NavQuery(map, bot->GetPhaseShift(), x, y, &meshMapId))
            {
                BotSteer::PolyHit const hit = BotSteer::NearestPoly(query, x, y, z, { 3.0f, 10.0f, 25.0f, 50.0f }, 50.0f);
                std::string const found = hit.Found
                    ? Trinity::StringFormat("box {:.0f} yd: poly at ({:.1f}, {:.1f}, {:.1f}), {:.1f} yd away", hit.Box, hit.X, hit.Y, hit.Z, hit.Dist)
                    : std::string("none within 50 yd");
                handler->PSendSysMessage("  navmesh (map %u): nearest poly %s", meshMapId, found.c_str());
            }
            else
                handler->PSendSysMessage("  navmesh (map %u): no query (mmaps not loaded)", meshMapId);

            // The surface the position stands in, and what the core reads there.
            BotSteer::SurfaceRead const surface = BotSteer::ReadSurface(map, bot->GetPhaseShift(), x, y, z);
            handler->PSendSysMessage("  surface: %.2f (under by %.2f, headroom %u), floor below %.2f; outdoors %u, wmo group %d",
                surface.Surface, surface.Depth, uint32(surface.Headroom), surface.FloorBelow, uint32(bot->IsOutdoors()),
                bot->GetCurrentWmo() ? bot->GetCurrentWmo()->GroupId : -1);

            // The liquid the core reads at the bot.
            handler->SendSysMessage(LiquidLine(map, bot->GetPhaseShift(), x, y, z, bot->GetCollisionHeight()));

            // The under-the-world detector's verdict on the same spot.
            BotSteer::UnderworldProbe const probe = BotSteer::ProbeUnderworld(bot);
            handler->PSendSysMessage("  underworld: %s (floor below %.2f, top-down ground %.2f, poly within %.0f yd %s)",
                !probe.Checked ? (std::string("not checked: ") + probe.Skip).c_str() : probe.Under ? "yes" : probe.Above ? "above (off the navmesh over its floor)"
                    : probe.Below ? "below (off the navmesh on a floor under it; travel trigger)" : "no",
                probe.FloorBelow, probe.GroundZ, BotSteer::UNDERWORLD_POLY_YD,
                probe.NearPolyDist >= 0.0f ? Trinity::StringFormat("{:.1f} yd", probe.NearPolyDist).c_str() : "none");
        }

        return true;
    }

    // .bots chromietime <botname> [<era|record id>|off]
    // Chromie Time (Timewalking Campaigns) of a bot: online it is applied live, parked it is
    // written for the next login (the same online/parked split as `.bots teleport`).
    static bool HandleBotsChromieTimeCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> timeline)
    {
        if (!timeline)
        {
            int32 expansionId = 0;
            std::string error;
            if (!sBotMgr->GetBotChromieTime(std::string(botName), expansionId, error))
            {
                handler->SendSysMessage(error);
                handler->SetSentErrorMessage(true);
                return false;
            }

            if (UIChromieTimeExpansionInfoEntry const* entry = (expansionId > 0) ? sUIChromieTimeExpansionInfoStore.LookupEntry(uint32(expansionId)) : nullptr)
                handler->PSendSysMessage("Bot '%s' is in Chromie Time %d - %s (expansion mask 0x%X, content tuning %d).",
                    botName.data(), expansionId, Player::GetChromieTimeEraName(uint32(entry->ExpansionMask)), uint32(entry->ExpansionMask), entry->ContentTuningID);
            else
                handler->PSendSysMessage("Bot '%s' is not in Chromie Time.", botName.data());

            return true;
        }

        int32 expansionId = 0;
        if (*timeline != "off")
        {
            Optional<uint32> resolved = Player::ResolveChromieTimeExpansion(*timeline);
            if (!resolved)
            {
                handler->PSendSysMessage("Unknown Chromie Time timeline '%s': use a timeline record id, an era keyword this client's records actually carry (`.chromietime list` prints each record's era and mask), or `off`.",
                    std::string(*timeline).c_str());
                handler->SetSentErrorMessage(true);
                return false;
            }

            expansionId = int32(*resolved);
        }

        std::string error;
        if (!sBotMgr->SetBotChromieTime(std::string(botName), expansionId, error))
        {
            handler->SendSysMessage(error);
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (UIChromieTimeExpansionInfoEntry const* entry = (expansionId > 0) ? sUIChromieTimeExpansionInfoStore.LookupEntry(uint32(expansionId)) : nullptr)
            handler->PSendSysMessage("Bot '%s' is now in Chromie Time %d - %s.", botName.data(), expansionId,
                Player::GetChromieTimeEraName(uint32(entry->ExpansionMask)));
        else
            handler->PSendSysMessage("Bot '%s' left Chromie Time.", botName.data());

        return true;
    }


    /// `.bots scaling <viewerBot> <otherBot> <creature entry>` - the per-viewer scaling of *one*
    /// spawn, for the two named bots (ideally of different levels and/or different Timewalking
    /// campaigns). The creature is the nearest spawn of that entry to the first bot. The diagnostic: the spawn level, the band and the level each viewer is given, the numbers
    /// the core derives from it for that viewer, and the update block each viewer's client gets.
    static bool HandleBotsScalingCommand(ChatHandler* handler, std::string_view viewerName, std::string_view otherName, uint32 entry)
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
    static bool HandleBotsLootScaleCommand(ChatHandler* handler, std::string_view viewerName, std::string_view otherName, uint32 itemId, Optional<uint8> contextArg)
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

    /// `.bots dungeon [status|plan <name>|fill <name>|gathermax <character> <creatures>|carry <character> <on|off>]` - the Dungeon Finder
    /// state of the bot party *and* of the real players waiting in it.
    ///
    /// `status` (the default) prints the effective config, each logged-in bot's
    /// LFG state / roles / dungeon / proposal and which bots `BotLfgMgr` owns,
    /// then, per waiting real player, the manager's own computation: what the
    /// wait resolved to, the dungeon a fill would queue for, what it still needs,
    /// the bots already queued for it, the ones it would queue now and - when the
    /// fill is short - why (`LFGMgr::JoinLfg` refuses silently, so the reason is
    /// the only diagnostic there is).
    ///
    /// `plan <name>` computes the same for one named player and queues nothing;
    /// `fill <name>` computes it and queues the chosen bots. Both accept a bot as
    /// the name on purpose: with no client session in the stack, a bot queued
    /// through the self-queue half is the only way to exercise the composition
    /// math and the candidate selection against a real queue entry.
    /// `.bots atboss <member> [<data id> <count>] [<encounter>]`: a boss test's staging. The member's party is put at its
    /// instance's next boss with the trash on the way killed (`BotStageMgr::StageAtBoss`); with a DungeonEncounter id, at that
    /// boss with the ones before it killed as a stage file's `cleared` line kills them, a running Mythic Keystone's too. With a
    /// data id the instance script's `SetData(id, n)` runs for n = 1..count (an instance's own progress before that boss, such
    /// as Den of Nalorakk's offerings: `SetData(10, spawn)` per offering gathered).
    static bool HandleBotsAtBossCommand(ChatHandler* handler, std::string_view name, Optional<uint32> first, Optional<uint32> second, Optional<uint32> third)
    {
        Player* leader = ObjectAccessor::FindConnectedPlayerByName(std::string(name));
        if (!leader || !leader->IsInWorld())
        {
            handler->PSendSysMessage("atboss: no player named '%s' is in the world.", std::string(name).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        // One number is the target, two the data id and its count, three both.
        uint32 const target = third ? *third : (first && !second ? *first : 0);
        Optional<std::pair<uint32, uint32>> data;
        if (first && second)
            data.emplace(*first, *second);
        std::string reply;
        bool const ok = sBotStageMgr->StageAtBoss(leader, target, data, reply);
        BotEvent("Debug", "stage", "atboss").Bot(leader).By("gm").Bool("ok", ok).UInt("target", target).Str("reply", reply).Emit();
        handler->PSendSysMessage("atboss %s: %s%s", leader->GetName().c_str(), ok ? "" : "FAILED: ", reply.c_str());
        if (!ok)
            handler->SetSentErrorMessage(true);
        return ok;
    }

    /// `.bots afterboss <member> <encounter>`: the member's party stands where that boss (a DungeonEncounter id) died, with it
    /// and the bosses before it killed, a running Mythic Keystone's too, and plays on toward the next one
    /// (`BotStageMgr::StageAfterBoss`).
    static bool HandleBotsAfterBossCommand(ChatHandler* handler, std::string_view name, uint32 encounter)
    {
        Player* const leader = ObjectAccessor::FindConnectedPlayerByName(std::string(name));
        if (!leader || !leader->IsInWorld())
        {
            handler->PSendSysMessage("afterboss: no player named '%s' is in the world.", std::string(name).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        std::string reply;
        bool const ok = sBotStageMgr->StageAfterBoss(leader, encounter, reply);
        BotEvent("Debug", "stage", "afterboss").Bot(leader).By("gm").Bool("ok", ok).UInt("target", encounter).Str("reply", reply).Emit();
        handler->PSendSysMessage("afterboss %s: %s%s", leader->GetName().c_str(), ok ? "" : "FAILED: ", reply.c_str());
        if (!ok)
            handler->SetSentErrorMessage(true);
        return ok;
    }

    static bool HandleBotsDungeonCommand(ChatHandler* handler, Optional<std::string_view> what, Optional<std::string_view> name,
        Optional<std::string_view> value)
    {
        std::string_view subcommand = what ? *what : "status";
        if (StringEqualI(subcommand, "gathermax"))
        {
            Player* const member = name ? ObjectAccessor::FindConnectedPlayerByName(std::string(*name)) : nullptr;
            Group const* const group = member ? member->GetGroup() : nullptr;
            Optional<uint32> const count = value ? Trinity::StringTo<uint32>(*value) : std::nullopt;
            if (!group || !count || !sBotDungeonMgr->SetGatherMax(group->GetGUID(), *count))
            {
                handler->SendSysMessage("Usage: .bots dungeon gathermax <character> <creatures, 0 for no bound>, for a member of a party with an instance run.");
                handler->SetSentErrorMessage(true);
                return false;
            }
            handler->PSendSysMessage("Gather bound of %s's run: %u creatures (0: none).", member->GetName().c_str(), *count);
            return true;
        }
        if (StringEqualI(subcommand, "carry"))
        {
            Player* const member = name ? ObjectAccessor::FindConnectedPlayerByName(std::string(*name)) : nullptr;
            Group const* const group = member ? member->GetGroup() : nullptr;
            bool const on = value && StringEqualI(*value, "on");
            if (!group || !value || (!on && !StringEqualI(*value, "off")) || !sBotDungeonMgr->SetCarry(group->GetGUID(), on))
            {
                handler->SendSysMessage("Usage: .bots dungeon carry <character> <on|off>, for a member of a party with an instance run.");
                handler->SetSentErrorMessage(true);
                return false;
            }
            handler->PSendSysMessage("Carry of %s's run: %s.", member->GetName().c_str(), on ? "on" : "off");
            return true;
        }
        if (StringEqualI(subcommand, "route"))
        {
            Player* const member = name ? ObjectAccessor::FindConnectedPlayerByName(std::string(*name)) : nullptr;
            Group const* const group = member ? member->GetGroup() : nullptr;
            if (!group || !value || !BotInstanceController::GiveRoute(group->GetGUID(), *value))
            {
                handler->SendSysMessage("Usage: .bots dungeon route <character> <route name | default | auto>, for a member of a party; the name is one of a dungeon guide's named_route lines.");
                handler->SetSentErrorMessage(true);
                return false;
            }
            handler->PSendSysMessage("Keystone route of %s's party: %s.", member->GetName().c_str(), std::string(*value).c_str());
            return true;
        }
        if (StringEqualI(subcommand, "count"))
        {
            // Cheap per-map instance counter (world thread, no bot state touched).
            std::map<uint32, std::pair<uint32, uint32>> perMap;
            std::map<uint32, uint32> populated;
            sMapMgr->DoForAllMaps([&](Map* map)
            {
                uint32 id = map->GetId();
                if (id != 2520 && id != 2521 && id != 1477 && id != 1458)
                    return;
                ++perMap[id].first;
                uint32 n = uint32(std::distance(map->GetPlayers().begin(), map->GetPlayers().end()));
                perMap[id].second += n;
                if (n)
                    ++populated[id];
            });
            for (uint32 id : { 2520u, 2521u, 1477u, 1458u })
                handler->PSendSysMessage("map %u: %u instances, %u players (%u populated)", id, perMap[id].first, perMap[id].second, populated[id]);
            return true;
        }
        if (!StringEqualI(subcommand, "status") && !StringEqualI(subcommand, "plan") && !StringEqualI(subcommand, "fill"))
        {
            handler->SendSysMessage("Usage: .bots dungeon [status | plan <name> | fill <name> | gathermax <character> <creatures> | carry <character> <on|off> | route <character> <name|default|auto>]");
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (!StringEqualI(subcommand, "status") && !name)
        {
            handler->SendSysMessage("Usage: .bots dungeon [status | plan <name> | fill <name> | gathermax <character> <creatures> | carry <character> <on|off> | route <character> <name|default|auto>]");
            handler->SetSentErrorMessage(true);
            return false;
        }

        handler->PSendSysMessage("Bot dungeon queue: Bot.Dungeon.Enabled = %s, QueueWithoutPlayer = %s, DungeonId = %s%s, PartySize = %u%s.",
            sBotConfig->Dungeon.Enabled ? "1" : "0",
            sBotConfig->Dungeon.QueueWithoutPlayer ? "1" : "0",
            sBotConfig->Dungeon.DungeonId.c_str(),
            sBotConfig->Dungeon.DungeonId != "0" ? "" : " (0 = follow the waiting player's own queue)",
            uint32(sBotConfig->Dungeon.PartySize),
            sBotConfig->Dungeon.PartySize > 0 ? "" : " (0 = the dungeon's own size: 5, or 25 for a raid finder wing)");

        // A named plan/fill bypasses the fleet view: one player, one computation.
        if (name)
        {
            Player* target = ObjectAccessor::FindConnectedPlayerByName(std::string(*name));
            if (!target)
            {
                handler->PSendSysMessage("No player named '%s' is online.", std::string(*name).c_str());
                handler->SetSentErrorMessage(true);
                return false;
            }

            BotLfgFillPlan const plan = StringEqualI(subcommand, "fill") ? sBotLfgMgr->FillPlayer(target) : sBotLfgMgr->PlanFill(target);
            handler->PSendSysMessage("Dungeon fill for '%s'%s (%s the fill):", plan.HumanName.c_str(),
                plan.HumanIsBot ? " - a bot, so this is a synthetic stand-in for a waiting real player" : "",
                plan.Applied ? "after applying" : "without applying");
            PrintFillPlan(handler, plan);
            return true;
        }

        std::vector<BotLfgStatus> const statuses = sBotLfgMgr->GetStatus();
        if (statuses.empty())
            handler->SendSysMessage("No bots are currently logged in.");
        else
        {
            uint32 queued = 0, roleChecks = 0, proposals = 0, inDungeon = 0, managed = 0;
            for (BotLfgStatus const& status : statuses)
            {
                switch (status.State)
                {
                    case uint8(lfg::LFG_STATE_QUEUED):            ++queued; break;
                    case uint8(lfg::LFG_STATE_ROLECHECK):         ++roleChecks; break;
                    case uint8(lfg::LFG_STATE_PROPOSAL):          ++proposals; break;
                    case uint8(lfg::LFG_STATE_DUNGEON):
                    case uint8(lfg::LFG_STATE_FINISHED_DUNGEON):  ++inDungeon; break;
                    default: break;
                }

                if (status.AssignedRole)
                    ++managed;
            }

            handler->PSendSysMessage("Bots: %u logged in, %u queued by this manager (queued %u, role check %u, proposal %u, in dungeon %u).",
                uint32(statuses.size()), managed, queued, roleChecks, proposals, inDungeon);
            handler->SendSysMessage("The last column is the bot's live Chromie Time record; \"back to N\" is the timeline a wait "
                "fill moved it off, which it returns to when it leaves the finder.");

            for (BotLfgStatus const& status : statuses)
            {
                std::string const roles = status.Roles ? lfg::GetRolesString(status.Roles) : std::string("-");
                std::string const assigned = status.AssignedRole ? lfg::GetRolesString(status.AssignedRole) : std::string("-");
                std::string const dungeon = status.DungeonId ? Trinity::StringFormat("{}", status.DungeonId) : std::string("-");
                std::string const proposal = status.ProposalId ? Trinity::StringFormat("{}", status.ProposalId) : std::string("-");
                std::string const queuedFor = status.AssignedDungeonId
                    ? Trinity::StringFormat("{} ({})", status.AssignedDungeonId, status.AssignedSelfQueue ? "self-queue" : "wait fill")
                    : std::string("-");

                std::string const era = status.EraRestoreRecordId
                    ? Trinity::StringFormat("{} (back to {})", status.EraRecordId, status.EraRestoreRecordId)
                    : Trinity::StringFormat("{}", status.EraRecordId);

                handler->PSendSysMessage("| %-14.14s | %-24.24s | %-16.16s | %-22.22s | %-7.7s | %-8.8s | %-7.7s | %s | %s |",
                    status.Name.c_str(), status.Guid.ToString().c_str(), BotLfgMgr::LfgStateName(status.State),
                    roles.c_str(), dungeon.c_str(), proposal.c_str(), assigned.c_str(), queuedFor.c_str(), era.c_str());
            }

            bool anyProposal = false;
            for (BotLfgStatus const& status : statuses)
                anyProposal = anyProposal || status.ProposalId != 0;

            if (!anyProposal)
                handler->SendSysMessage("No join proposal is waiting to be answered.");
        }

        // The runs themselves - one line per party this process
        // is driving through an instance (the bots above are in LFG_STATE_DUNGEON;
        // these are the ones its own map agrees about, i.e. the runs the
        // controller actually drives).
        std::vector<BotDungeonMgr::RunStatus> const runs = sBotDungeonMgr->GetRuns();
        handler->PSendSysMessage("Instance runs driven by Bot.Dungeon.Goal.Enabled = %s: %u (compiled dungeon guides keyed by instance map: %u).",
            sBotConfig->Dungeon.Goal.Enabled ? "1" : "0", uint32(runs.size()),
            sBotGuideMgr->GetDungeonGuideCount());

        for (BotDungeonMgr::RunStatus const& run : runs)
        {
            handler->PSendSysMessage("| %-24.24s | dungeon %-5u map %-6u | puller %-14.14s | %u member(s) | pack %-30.30s | %u pull(s), %u kill(s), %u death(s) |",
                run.Group.ToString().c_str(), run.DungeonId, run.MapId,
                run.Puller.empty() ? "-" : run.Puller.c_str(), run.Members,
                run.Pack.empty() ? "-" : run.Pack.c_str(), run.Pulls, run.Kills, run.Deaths);

            // The guide the run follows, the step
            // it is on, and what each member holding a role was last told.
            if (run.Guide.empty())
                handler->SendSysMessage("    guide: none compiled for this map - advancing by the proximity pack finder");
            else
                handler->PSendSysMessage("    guide: %s", run.Guide.c_str());

            if (!run.GuideStep.empty())
                handler->PSendSysMessage("    step : %s", run.GuideStep.c_str());

            for (std::string const& tip : run.Tips)
                handler->PSendSysMessage("    tip  : %s", tip.c_str());
        }

        // The human side: the half nothing else server-side reports. Recomputed
        // read-only on every call, so it says what the next sweep would do.
        std::vector<BotLfgFillPlan> const plans = sBotLfgMgr->GetHumanPlans();
        if (plans.empty())
        {
            handler->SendSysMessage("Waiting real players: none (no non-bot session is in LFG_STATE_QUEUED).");
            return true;
        }

        handler->PSendSysMessage("Waiting real players: %u (a sweep fills each with 1 tank + 1 healer + 3 damage minus what it covers).",
            uint32(plans.size()));
        for (BotLfgFillPlan const& plan : plans)
            PrintFillPlan(handler, plan);

        return true;
    }

    /// One waiting player's fill computation, as `.bots dungeon status` prints it.
    static void PrintFillPlan(ChatHandler* handler, BotLfgFillPlan const& plan)
    {
        std::string const selected = plan.SelectedDungeonId
            ? Trinity::StringFormat("{}{}", plan.SelectedDungeonId, plan.SelectedIsRandom ? " (random)" : "")
            : std::string("none");
        handler->PSendSysMessage("| %-14.14s | %-24.24s | %-14.14s | %-10.10s | selected %s |",
            plan.HumanName.c_str(), plan.HumanGuid.ToString().c_str(), BotLfgMgr::LfgStateName(plan.HumanState),
            plan.HumanRoles ? lfg::GetRolesString(plan.HumanRoles) : "-", selected.c_str());

        if (!plan.ResolvedDungeons.empty())
        {
            std::string resolved;
            uint32 shown = 0;
            for (uint32 dungeonId : plan.ResolvedDungeons)
            {
                if (shown == 12)
                {
                    resolved.append(Trinity::StringFormat(", ... ({} total)", uint32(plan.ResolvedDungeons.size())));
                    break;
                }
                if (!resolved.empty())
                    resolved.append(", ");
                resolved.append(Trinity::StringFormat("{}", dungeonId));
                ++shown;
            }

            handler->PSendSysMessage("    the wait resolved to %u dungeon(s): %s", uint32(plan.ResolvedDungeons.size()), resolved.c_str());
        }

        if (plan.TargetDungeonId)
            handler->PSendSysMessage("    fill target: dungeon %u, expansion %u (%s)",
                plan.TargetDungeonId, uint32(plan.TargetExpansion),
                plan.TargetFromConfig ? "Bot.Dungeon.DungeonId" : "the resolved dungeon the most candidates can queue for");

        handler->PSendSysMessage("    still missing: %u tank, %u healer, %u damage (a 5-man needs %u/%u/%u minus the wait and the bots already queued for it)",
            plan.NeededTanks, plan.NeededHealers, plan.NeededDamage,
            uint32(lfg::LFG_TANKS_NEEDED), uint32(lfg::LFG_HEALERS_NEEDED), uint32(lfg::LFG_DPS_NEEDED));

        // The slots no candidate can cover are created instead of reported: the class is the pool's own class gap among the classes that
        // can declare the role *on the waiting player's faction*, the race is already
        // resolved for that faction (the finder queues the two teams separately), and
        // the level is the waiting human's.
        // The slots no candidate can cover that the *offline* pool can: the member is woken and the ordinary fill pass seats it, so no new
        // character is created for it.
        if (!plan.ToWake.empty())
        {
            std::string reuse;
            for (BotLfgFillPlan::Woken const& woken : plan.ToWake)
            {
                if (!reuse.empty())
                    reuse.append(", ");

                std::string const className = sChrClassesStore.LookupEntry(woken.Class)
                    ? sChrClassesStore.LookupEntry(woken.Class)->Name[sWorld->GetDefaultDbcLocale()]
                    : Trinity::StringFormat("class {}", uint32(woken.Class));

                reuse.append(Trinity::StringFormat("'{}' as {} (class {}, level {})", woken.Name,
                    lfg::GetRolesString(woken.Role), className, uint32(woken.Level)));
            }
            handler->PSendSysMessage("    to reuse: %s", reuse.c_str());
        }

        if (!plan.ToGenerate.empty())
        {
            std::string generate;
            for (BotLfgFillPlan::Generated const& generated : plan.ToGenerate)
            {
                if (!generate.empty())
                    generate.append(", ");

                std::string const className = generated.ClassName.empty()
                    ? Trinity::StringFormat("class {}", uint32(generated.Class)) : generated.ClassName;
                ChrRacesEntry const* raceEntry = sChrRacesStore.LookupEntry(generated.Race);
                std::string const raceName = raceEntry
                    ? raceEntry->Name[sWorld->GetDefaultDbcLocale()] : Trinity::StringFormat("race {}", uint32(generated.Race));

                generate.append(Trinity::StringFormat("{} as {} (class {}, {}, level {}, the pool holds {})", className,
                    lfg::GetRolesString(generated.Role), uint32(generated.Class), raceName, uint32(generated.Level), generated.Census));
            }
            handler->PSendSysMessage("    to generate: %s", generate.c_str());
        }

        // The cap is a note, never a block: the bot created above is held online for
        // this wait and the cap takes it back when the wait releases it. Saying so keeps a fleet that briefly reads above `Bot.AutoLogin.Max`
        // from looking like a broken cap.
        if (plan.GeneratingAboveCap)
            handler->PSendSysMessage("    note: the pool is at or above Bot.AutoLogin.Max; the bot(s) above are held online "
                "for this wait and the cap takes them back once it is served.");

        if (!plan.GenerateBlocked.empty())
            handler->PSendSysMessage("    generation blocked: %s", plan.GenerateBlocked.c_str());

        auto memberList = [](std::vector<BotLfgFillPlan::Member> const& members)
        {
            std::string text;
            for (BotLfgFillPlan::Member const& member : members)
            {
                if (!text.empty())
                    text.append(", ");
                text.append(Trinity::StringFormat("{} as {}", member.Name, lfg::GetRolesString(member.Role)));
                // The era match: a bot the target dungeon is out of era for is
                // moved into a timeline that covers it before its join, and put
                // back when it leaves the finder.
                if (member.EraRecordId)
                    text.append(Trinity::StringFormat(" (timeline {} first)", member.EraRecordId));
            }
            return text.empty() ? std::string("none") : text;
        };

        handler->PSendSysMessage("    queued for it by this manager: %s", memberList(plan.Queued).c_str());
        handler->PSendSysMessage("    would queue now: %s", memberList(plan.Chosen).c_str());
        if (!plan.Reason.empty())
            handler->PSendSysMessage("    why: %s", plan.Reason.c_str());
        for (std::string const& passed : plan.Passed)
            handler->PSendSysMessage("    passed: %s", passed.c_str());
    }

    /// `.bots save [<botname>]` - flush the character row now. The row is written
    /// on a ~90 s periodic save, on logout and on `.saveall`, so a DB read taken
    /// right after a live action can be stale; this makes the read trustworthy
    /// without logging the bot out.
    static bool HandleBotsSaveCommand(ChatHandler* handler, Optional<std::string_view> botName)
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
    static bool HandleBotsModeCommand(ChatHandler* handler, std::string_view target, Optional<std::string_view> mode)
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

    /// `.bots resume <name|all>`: delete the bot's `bot_stopped` row (every row
    /// with `all`). The pool logs the bot in again and it retries the same step with a fresh
    /// budget; a stopped bot a GM logged in by hand resumes its route in place.
    // `.bots self on|off [name]` - the bot AI drives the invoking player's own character (or the named
    // online player's, from the console) as a party member, or hands it back.
    /// The online player character a `.bots lfg` line names: a client's character (a self-bot's too), never a bot the
    /// framework drives - those queue through their own finder path.
    static Player* FindLfgPlayer(ChatHandler* handler, std::string_view name)
    {
        std::string normalized(name);
        Player* player = normalizePlayerName(normalized) ? ObjectAccessor::FindConnectedPlayerByName(normalized) : nullptr;
        if (!player || !player->IsInWorld())
        {
            handler->PSendSysMessage("No online character named '%s'.", std::string(name).c_str());
            handler->SetSentErrorMessage(true);
            return nullptr;
        }
        if (sBotMgr->IsDrivenBot(player->GetGUID()))
        {
            handler->PSendSysMessage("'%s' is a bot: the finder queues bots through their own path (.bots dungeon).", player->GetName().c_str());
            handler->SetSentErrorMessage(true);
            return nullptr;
        }
        return player;
    }

    static bool HandleBotsLfgJoinCommand(ChatHandler* handler, std::string_view name, uint32 dungeonId, Optional<std::string_view> roleArg)
    {
        Player* player = FindLfgPlayer(handler, name);
        if (!player)
            return false;

        lfg::LFGDungeonData const* dungeon = sLFGMgr->GetLFGDungeonData(dungeonId);
        if (!dungeon)
        {
            handler->PSendSysMessage("No finder dungeon %u (an LFGDungeons id the finder loaded: a dungeon, a random entry or a raid finder wing).", dungeonId);
            handler->SetSentErrorMessage(true);
            return false;
        }

        if (!sLFGMgr->isOptionEnabled(lfg::LFG_OPTION_ENABLE_DUNGEON_FINDER | lfg::LFG_OPTION_ENABLE_RAID_BROWSER))
        {
            handler->SendSysMessage("The dungeon finder is disabled (DungeonFinder.OptionsMask).");
            handler->SetSentErrorMessage(true);
            return false;
        }

        // The role named, else the role of the character's active specialization.
        uint8 role = lfg::PLAYER_ROLE_NONE;
        if (roleArg)
        {
            if (StringEqualI(*roleArg, "tank"))
                role = lfg::PLAYER_ROLE_TANK;
            else if (StringEqualI(*roleArg, "healer") || StringEqualI(*roleArg, "heal"))
                role = lfg::PLAYER_ROLE_HEALER;
            else if (StringEqualI(*roleArg, "damage") || StringEqualI(*roleArg, "dps"))
                role = lfg::PLAYER_ROLE_DAMAGE;
            else
            {
                handler->SendSysMessage("Usage: .bots lfg join <character> <dungeonId> [tank|healer|damage]");
                handler->SetSentErrorMessage(true);
                return false;
            }
        }
        else if (ChrSpecializationEntry const* spec = player->GetPrimarySpecializationEntry())
            role = uint8(1 << (spec->Role + 1));

        // `LFGMgr::JoinLfg` drops a role no specialization of the class has and then returns without a join result.
        uint8 classRoles = lfg::PLAYER_ROLE_NONE;
        for (uint32 i = 0; i < MAX_SPECIALIZATIONS; ++i)
            if (ChrSpecializationEntry const* spec = sDB2Manager.GetChrSpecializationByIndex(player->GetClass(), i))
                classRoles |= uint8(1 << (spec->Role + 1));
        if (!(role & classRoles))
        {
            handler->PSendSysMessage("'%s' cannot queue as %s: no specialization of its class has that role.",
                player->GetName().c_str(), lfg::GetRolesString(role).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }

        // The client's own Find Group: a member who is not the leader of a premade group cannot queue it.
        Group* group = player->GetGroup();
        if (group && group->GetLeaderGUID() != player->GetGUID()
            && (group->GetMembersCount() >= MAX_GROUP_SIZE || !group->isLFGGroup()))
        {
            handler->PSendSysMessage("'%s' is in a group it does not lead: only the leader queues it.", player->GetName().c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        if (!group || group->GetLeaderGUID() == player->GetGUID())
            role |= lfg::PLAYER_ROLE_LEADER;

        lfg::LfgDungeonSet dungeons = { dungeonId };
        lfg::LfgJoinResultData result(lfg::LFG_JOIN_NO_LFG_OBJECT);
        sLFGMgr->JoinLfg(player, role, dungeons, &result);

        TC_LOG_INFO("lfg.join", "LFG join (.bots lfg join): {} ({}) dungeon {} '{}' roles {} -> {} ({}), state {}",
            player->GetName(), player->GetGUID().ToString(), dungeonId, dungeon->name, uint32(role),
            lfg::GetJoinResultName(result.result), uint32(result.result), uint32(sLFGMgr->GetState(player->GetGUID())));

        if (result.result == lfg::LFG_JOIN_OK)
        {
            handler->PSendSysMessage("LFG join ok: '%s' queued for %u '%s' as %s (%s).", player->GetName().c_str(), dungeonId,
                dungeon->name.c_str(), lfg::GetRolesString(role).c_str(),
                group ? "role check started for its group" : "queued alone");
            return true;
        }

        handler->PSendSysMessage("LFG join refused: '%s' for %u '%s' as %s: %s (%u).", player->GetName().c_str(), dungeonId,
            dungeon->name.c_str(), lfg::GetRolesString(role).c_str(), lfg::GetJoinResultName(result.result), uint32(result.result));
        for (std::string_view missing : result.playersMissingRequirement)
            handler->PSendSysMessage("  %s does not meet the requirements.", std::string(missing).c_str());
        for (auto const& [memberGuid, locks] : result.lockmap)
        {
            std::string memberName;
            if (!sCharacterCache->GetCharacterNameByGuid(memberGuid, memberName))
                memberName = memberGuid.ToString();
            for (auto const& [entry, lock] : locks)
            {
                uint32 const lockedId = entry & 0x00FFFFFF;
                if (lockedId != dungeonId)
                    continue;
                handler->PSendSysMessage("  %s: %u locked by %s (%u), required item level %u, current %.1f.", memberName.c_str(),
                    lockedId, lfg::GetLockStatusName(lock.lockStatus), lock.lockStatus, uint32(lock.requiredItemLevel), lock.currentItemLevel);
            }
        }
        handler->SetSentErrorMessage(true);
        return false;
    }

    static bool HandleBotsLfgLeaveCommand(ChatHandler* handler, std::string_view name)
    {
        Player* player = FindLfgPlayer(handler, name);
        if (!player)
            return false;

        ObjectGuid const guid = player->GetGUID();
        Group* group = player->GetGroup();
        ObjectGuid const queued = group ? group->GetGUID() : guid;
        lfg::LfgState const state = sLFGMgr->GetState(queued);
        if (state != lfg::LFG_STATE_QUEUED && state != lfg::LFG_STATE_ROLECHECK && state != lfg::LFG_STATE_PROPOSAL)
        {
            handler->PSendSysMessage("'%s' is not in the finder queue (state %s).", player->GetName().c_str(), lfg::GetStateString(state).c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }
        if (group && group->GetLeaderGUID() != guid)
        {
            handler->PSendSysMessage("'%s' does not lead its group: only the leader takes it out of the queue.", player->GetName().c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }

        sLFGMgr->LeaveLfg(queued);
        TC_LOG_INFO("lfg.leave", "LFG leave (.bots lfg leave): {} ({}) from state {}, now {}", player->GetName(), guid.ToString(),
            uint32(state), uint32(sLFGMgr->GetState(queued)));
        handler->PSendSysMessage("LFG leave: '%s' left the finder (was %s).", player->GetName().c_str(), lfg::GetStateString(state).c_str());
        return true;
    }

    static bool HandleBotsSelfCommand(ChatHandler* handler, std::string_view mode, Optional<std::string> name)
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

    static bool HandleBotsResumeCommand(ChatHandler* handler, std::string_view target)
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
};

void AddSC_bots_commandscript()
{
    new bots_commandscript();
}
