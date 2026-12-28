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
// Bot commands: a bot's rotation and target, creatures staged for a fight, damage and hazards.

#include "GameTables.h"
#include "BotRoutePhase.h"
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
#include "BotQuestMgr.h"
#include "BotRotationMgr.h"
#include "BotSpecMgr.h"
#include "BotTravelMgr.h"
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
}

namespace BotCommands
{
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

    // The target layer's live state for one bot - situation and score, the block that
    // plays, the last decision, the candidate counts and the retreat projection.
    bool HandleBotsTargetCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> verb,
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
                if (!restSeconds || !creature || !creature->IsAlive())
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

    bool HandleBotsRotationCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> const& specArg)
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
    bool HandleBotsStrategyCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> const& strategyArg)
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

    std::string DescribeStagedBot(Player* bot)
    {
        return Trinity::StringFormat("{} hp {}/{} mana {}/{} holypower {}", bot->GetName(),
            bot->GetHealth(), bot->GetMaxHealth(), bot->GetPower(POWER_MANA), bot->GetMaxPower(POWER_MANA),
            bot->GetPower(POWER_HOLY_POWER));
    }

    // .bots cast <bot> <spellId> [self|<name>] [<stageHpPct>]  (not triggered: costs are paid, spell scripts run)
    bool HandleBotsCastCommand(ChatHandler* handler, std::string_view botName, uint32 spellId, Optional<std::string_view> targetName, Optional<uint32> stageHpPct)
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

    // .bots dmgmods <bot> <spellId>: read-only. The damage inputs of one spell against the bot's victim (else the
    // nearest Raider's Training Dummy, else the bot): attack and spell power, each damage effect's coefficients and SpellDamageBonusDone result,
    // SpellDamagePctDone, the spell modifier totals and crit chance, then every aura effect whose spell modifier
    // (class mask or label) reaches the spell.
    bool HandleBotsDmgModsCommand(ChatHandler* handler, std::string_view botName, uint32 spellId)
    {
        Player* bot = FindStagedBot(handler, botName);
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

    // .bots hurt <bot> <hpPctPerSec> <seconds>: `Unit::DealDamage` every 500 ms at that
    // rate of the bot's max health, for that long. The first tick lands now.
    bool HandleBotsHurtCommand(ChatHandler* handler, std::string_view botName, float pctPerSec, uint32 seconds)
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

    bool HandleBotsKillCommand(ChatHandler* handler, Tail names)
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
    bool HandleBotsEnemyCastCommand(ChatHandler* handler, std::string_view botName, uint32 entry, uint32 spellId, Optional<float> yards)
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

    // .bots enemyhp <bot> <creatureEntry> <pct>: the nearest alive creature of <creatureEntry>
    // within 100 yd of the bot is set to <pct> of its health - the console has no selection for
    // `.damage`. The health is set, not dealt, so the creature's drain rate is the party's own damage.
    bool HandleBotsEnemyHpCommand(ChatHandler* handler, std::string_view botName, uint32 entry, float pct)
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
    bool HandleBotsOpenCommand(ChatHandler* handler, std::string_view botName, uint32 entry)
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
    bool HandleBotsCombatCommand(ChatHandler* handler, std::string_view botName)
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
    void SummonWatch(Player* bot, ObjectGuid summonGuid, uint32 hpPct, uint32 elapsedMs)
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
    bool HandleBotsDummiesCommand(ChatHandler* handler, std::string_view botName, uint32 count, Optional<uint32> entry, Optional<float> radius,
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

    bool HandleBotsSummonCommand(ChatHandler* handler, std::string_view botName, uint32 creatureEntry, Optional<uint32> hpPct, Optional<float> dmgMult, Optional<std::string_view> mode)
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

    /// `.bots aura <botname> <spellId> [add|remove] [<creatureEntry>]` - read one aura on an online bot; `add`
    /// applies it with the bot, or the nearest living creature of that entry within 60 yd, as caster and `remove`
    /// strips it, for staging.
    bool HandleBotsAuraCommand(ChatHandler* handler, std::string_view botName, uint32 spellId, Optional<std::string_view> action,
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
}
