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

#include "BotHazardMgr.h"
#include "BotAngles.h"
#include "BotHazardCastAreas.h"
#include "AreaTrigger.h"
#include "AreaTriggerDataStore.h"
#include "AreaTriggerTemplate.h"
#include "BotAI.h"
#include "BotEventLog.h"
#include "BotGroundCross.h"
#include "BotHealerReach.h"
#include "BotLfgMgr.h"
#include "BotPerf.h"
#include "BotRotationMgr.h"
#include "BotRotationMgrInternal.h"
#include "BotShelterOrders.h"
#include "BotSlowGround.h"
#include "BotSteer.h"
#include "BotTurn.h"
#include "DatabaseEnv.h"
#include "Log.h"
#include "BotRootBreak.h"
#include "CellImpl.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "DynamicObject.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Player.h"
#include "Spell.h"
#include "StringFormat.h"
#include "ThreatManager.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "GameTime.h"
#include "Group.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "MoveSpline.h"
#include "Spline.h"
#include "PathGenerator.h"
#include "Util.h"
#include "Vehicle.h"
#include "World.h"
#include "WorldSession.h"
#include "ModelIgnoreFlags.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <limits>
#include <mutex>
#include <optional>
#include <unordered_map>

namespace
{
    /// Searcher predicate that accepts only dynamic objects.
    struct DynamicObjectCheck
    {
        bool operator()(WorldObject* object) const { return object->IsDynObject(); }
    };

    /// Searcher predicate that accepts only area triggers.
    struct AreaTriggerCheck
    {
        bool operator()(WorldObject* object) const { return object->ToAreaTrigger() != nullptr; }
    };

    struct AnyCreatureCheck
    {
        bool operator()(Creature* creature) const { return creature != nullptr; }
    };

    /// A cone-selection target that picks *enemies*: a front-arc effect aimed at
    /// the bot. An ally cone (a healer's cone heal) is not a hazard, and
    /// `TARGET_CHECK_DEFAULT` (a rectangular caster cone) counts as one.
    bool IsHostileConeTarget(SpellImplicitTargetInfo const& target)
    {
        if (target.GetSelectionCategory() != TARGET_SELECT_CATEGORY_CONE)
            return false;

        SpellTargetCheckTypes const check = target.GetCheckType();
        return check == TARGET_CHECK_ENEMY || check == TARGET_CHECK_DEFAULT;
    }

    /// The signed bearing from `source` to `object`, wrapped to [-pi, pi].
    float BearingFrom(WorldObject const* source, WorldObject const* object)
    {
        return BotAngles::WrapPi(std::atan2(object->GetPositionY() - source->GetPositionY(), object->GetPositionX() - source->GetPositionX()));
    }

    // A target this much outside the caster's body still counts as inside it: melee members and the caster shift during the cast.
    constexpr float ARC_BODY_MARGIN = 0.5f;

    /// Whether `object` sits inside the hazard's front arc, or inside the caster's body, where an arc hits whatever the
    /// bearing. A ground hazard
    /// (`Frontal` false) is directionless and counts everywhere.
    bool IsInsideHazard(WorldObject const* object, BotHazard::Hazard const& hazard)
    {
        if (!hazard.Frontal)
            return true;

        if (hazard.HalfWidth > 0.0f)
        {
            float const dx = object->GetPositionX() - hazard.Source->GetPositionX();
            float const dy = object->GetPositionY() - hazard.Source->GetPositionY();
            float const along = dx * std::cos(hazard.Facing) + dy * std::sin(hazard.Facing);
            float const across = -dx * std::sin(hazard.Facing) + dy * std::cos(hazard.Facing);
            return along >= -object->GetCombatReach() && along <= hazard.Radius + object->GetCombatReach()
                && std::fabs(across) <= hazard.HalfWidth + object->GetCombatReach();
        }

        float const delta = BotAngles::WrapPi(BearingFrom(hazard.Source, object) - hazard.Facing);
        Unit const* const unit = object->ToUnit();
        float const bodyRadius = std::max(unit ? unit->GetBoundingRadius() : 0.0f, float(MIN_MELEE_REACH)) + ARC_BODY_MARGIN;
        return BotHazard::FrontArcHits(delta, hazard.HalfAngle, object->GetExactDist2d(hazard.Source), bodyRadius);
    }
}

bool BotHazard::IsHarmfulGroundSpell(SpellInfo const* spell)
{
    if (!spell)
        return false;

    if (!spell->IsPositive())
        return true;

    for (SpellEffectInfo const& effect : spell->GetEffects())
    {
        if (!effect.IsEffect())
            continue;

        switch (effect.Effect)
        {
            case SPELL_EFFECT_SCHOOL_DAMAGE:
            case SPELL_EFFECT_ENVIRONMENTAL_DAMAGE:
            case SPELL_EFFECT_HEALTH_LEECH:
                return true;
            default:
                break;
        }

        switch (effect.ApplyAuraName)
        {
            case SPELL_AURA_PERIODIC_DAMAGE:
            case SPELL_AURA_PERIODIC_DAMAGE_PERCENT:
            case SPELL_AURA_PERIODIC_LEECH:
            case SPELL_AURA_PERIODIC_HEALTH_FUNNEL:
                return true;
            default:
                break;
        }
    }

    return false;
}

namespace
{
    bool TriggersPeriodically(SpellInfo const* spell)
    {
        return std::ranges::any_of(spell->GetEffects(), [](SpellEffectInfo const& effect)
        {
            return effect.IsEffect() && (effect.ApplyAuraName == SPELL_AURA_PERIODIC_TRIGGER_SPELL
                || effect.ApplyAuraName == SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE);
        });
    }

    /// Whether the spell \a id may have a periodic-trigger effect: false for a spell that has none in any difficulty. The scans ask of
    /// every aura on every creature near a party. Read once from the spell data, which stays as loaded.
    bool MayTriggerPeriodically(uint32 id)
    {
        constexpr uint32 LISTED_IDS = 1 << 21;
        static std::vector<bool> const listed = []
        {
            std::vector<bool> ids(LISTED_IDS);
            sSpellMgr->ForEachSpellInfo([&ids](SpellInfo const* spell)
            {
                if (spell->Id < ids.size() && TriggersPeriodically(spell))
                    ids[spell->Id] = true;
            });
            return ids;
        }();
        return id >= listed.size() || listed[id];
    }
}

bool BotHazard::GetCreatureHazardRadius(Creature* creature, float& radius, uint32* auraSpellId, uint32* triggerSpellId)
{
    for (auto const& pair : creature->GetAppliedAuras())
    {
        // Only a periodic-trigger aura can be a ground effect: the caster's side is asked only of one.
        if (!MayTriggerPeriodically(pair.first))
            continue;

        Aura* aura = pair.second->GetBase();
        SpellInfo const* spell = aura->GetSpellInfo();
        if (!spell || !TriggersPeriodically(spell))
            continue;

        // An aura an enemy of the creature put on it (a player's damage-over-time on a boss) fires at the creature's
        // own side, never at the players: only the creature's own auras and those of its allies are its ground effect.
        // A player and its summons are no allies of a creature, a neutral one included.
        if (Unit* const caster = aura->GetCaster())
        {
            if (caster != creature && (caster->IsHostileTo(creature) || caster->IsControlledByPlayer()))
                continue;
        }
        // A caster that is gone is known by its spell: one of a player class is a player's or its summon's.
        else if (aura->GetCasterGUID().IsPlayer() || aura->GetCasterGUID().IsPet() || spell->SpellFamilyName != SPELLFAMILY_GENERIC)
            continue;

        for (SpellEffectInfo const& effect : spell->GetEffects())
        {
            if (!effect.IsEffect())
                continue;
            if (effect.ApplyAuraName != SPELL_AURA_PERIODIC_TRIGGER_SPELL
                && effect.ApplyAuraName != SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE)
                continue;

            SpellInfo const* triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE);
            if (!triggered || !IsHarmfulGroundSpell(triggered))
                continue;

            // The area is the triggered spell's: the periodic-trigger aura effect carries no radius of its own.
            // A triggered area at least ROOM_WIDE_RADIUS wide covers the whole fight and has no outside to step
            // to, so it is raid-wide damage, not a ground hazard.
            float area = effect.CalcRadius(creature).Max;
            for (SpellEffectInfo const& hit : triggered->GetEffects())
                if (hit.IsEffect())
                    area = std::max({ area, hit.CalcRadius(creature, SpellTargetIndex::TargetA).Max,
                        hit.CalcRadius(creature, SpellTargetIndex::TargetB).Max });
            if (area >= ROOM_WIDE_RADIUS)
                continue;

            radius = std::max(radius, std::max(area, MIN_RADIUS));
            if (auraSpellId)
                *auraSpellId = spell->Id;
            if (triggerSpellId)
                *triggerSpellId = triggered->Id;
            return true;
        }
    }

    return false;
}

uint32 BotHazard::GetHarmfulAreaTriggerSpell(uint32 creatingSpellId, AreaTriggerTemplate const* templ)
{
    // The spell that created the trigger. `AreaTrigger::Create` stores it in
    // `AreaTriggerData::SpellID` for every non-static spawn, and it is the damage
    // either directly (a spell with a damage effect that also creates the
    // trigger) or through the trigger's aura.
    if (IsHarmfulGroundSpell(sSpellMgr->GetSpellInfo(creatingSpellId, DIFFICULTY_NONE)))
        return creatingSpellId;

    if (!templ)
        return 0;

    for (AreaTriggerAction const& action : templ->Actions)
    {
        if (action.ActionType != AREATRIGGER_ACTION_CAST && action.ActionType != AREATRIGGER_ACTION_ADDAURA)
            continue;

        // `USER_ENEMY` is the core's own statement that the action fires at
        // whoever the caster may attack (`UnitFitToActionRequirement`); ANY is
        // the same for our purpose. A teleport, a tavern and a buff on the
        // caster's own party are not ground hazards - and Leymor's sprouts are
        // exactly the other case: a CAST of 'Stinging Sap' (374523, a periodic
        // damage aura) on `USER_ENEMY`, while the trigger's own creating spell
        // ('Ley-Line Sprout', 374161) is a creature's self-cast and reads
        // positive.
        if (action.TargetType != AREATRIGGER_ACTION_USER_ENEMY
            && action.TargetType != AREATRIGGER_ACTION_USER_ANY)
            continue;

        if (IsHarmfulGroundSpell(sSpellMgr->GetSpellInfo(action.Param, DIFFICULTY_NONE)))
            return action.Param;
    }

    return 0;
}

char const* BotHazard::GetAreaTriggerVerdictName(AreaTriggerVerdict verdict)
{
    switch (verdict)
    {
        case AreaTriggerVerdict::Hazard:
            return "hazard";
        case AreaTriggerVerdict::ScriptedHazard:
            return "hazard (scripted trigger of a hostile caster)";
        case AreaTriggerVerdict::NotInside:
            return "bot is outside it";
        case AreaTriggerVerdict::FriendlyCaster:
            return "the caster cannot attack this bot with it";
        case AreaTriggerVerdict::NotHarmful:
            return "nothing about it damages";
        case AreaTriggerVerdict::RoomScale:
            return "bigger than a step out of it";
        default:
            break;
    }

    return "unknown";
}

bool BotHazard::PlayerSideCannotHurt(WorldObject const* source, Unit const* reference, SpellInfo const* spell)
{
    // In a dungeon the party's own side is told by the callers' tests.
    if (!source || reference->GetMap()->IsDungeon())
        return false;
    Player const* const side = source->GetAffectingPlayer();
    if (!side || !reference->GetAffectingPlayer())
        return false;
    // `IsValidAttackTarget` asks for a sanctuary only without a spell.
    return side->IsInSanctuary() || reference->IsInSanctuary() || !side->IsValidAttackTarget(reference, spell);
}

BotHazard::AreaTriggerVerdict BotHazard::ClassifyAreaTrigger(AreaTrigger* areaTrigger, Player* bot, float& radius, uint32& harmfulSpellId)
{
    radius = 0.0f;
    harmfulSpellId = 0;

    if (!areaTrigger || !bot)
        return AreaTriggerVerdict::NotInside;

    // "Is the bot inside it" is the core's own answer. `AreaTrigger::Update` runs
    // `UpdateTargetList` every tick, which searches the trigger's own shape
    // (sphere, box, polygon, cylinder, disk or bounded plane, at the current
    // scale and morph) and then filters by the template's conditions, the
    // action-set flags and the unit's state - so this one membership test
    // replaces every shape and every filter, and re-deriving any of it here
    // would only be a second, worse approximation. It is the one per-bot half;
    // the rest is `ClassifyAreaTriggerHarm`, the same for every party bot.
    if (!areaTrigger->GetInsideUnits().contains(bot->GetGUID()))
        return AreaTriggerVerdict::NotInside;

    return ClassifyAreaTriggerHarm(areaTrigger, bot, radius, harmfulSpellId);
}

BotHazard::AreaTriggerVerdict BotHazard::ClassifyAreaTriggerHarm(AreaTrigger* areaTrigger, Unit* reference, float& radius, uint32& harmfulSpellId)
{
    radius = 0.0f;
    harmfulSpellId = 0;

    if (!areaTrigger || !reference)
        return AreaTriggerVerdict::NotHarmful;

    // A script's areatrigger reads as a mechanic aimed at the party (below): the rows name the ones that hurt nobody.
    if (IsHoldingGround(areaTrigger->GetSpellId()))
        return AreaTriggerVerdict::NotHarmful;

    // A trigger its caster may not attack the bot with is not a hazard however
    // harmful its spell reads: a party paladin's Consecration damages enemies and
    // must not be fled. The test is the *core's own*: `UnitFitToActionRequirement`
    // tests `caster->IsValidAttackTarget(unit, spellOf(action))`, so the spell is
    // passed here too - it decides the `UNIT_FLAG_IMMUNE_TO_PC` /
    // `SPELL_ATTR8_CAN_ATTACK_IMMUNE_PC` pair, and a trigger whose own action
    // would not fire on the reference unit (Leymor's Ley-Line Sprout is `IMMUNE_TO_PC`, and
    // its 'Stinging Sap' carries no such attribute, so the action is refused for
    // every player) must not be fled either: there is nothing there to hurt the
    // bot. A static spawn has no caster to ask, so only its spell/actions can
    // make it a hazard.
    Unit* const caster = areaTrigger->GetCaster();

    harmfulSpellId = GetHarmfulAreaTriggerSpell(areaTrigger->GetSpellId(), areaTrigger->GetTemplate());

    // A player of the other faction is hostile by faction and still hurts nobody without a fight between players.
    if (caster && PlayerSideCannotHurt(caster, reference, sSpellMgr->GetSpellInfo(harmfulSpellId ? harmfulSpellId : areaTrigger->GetSpellId(), DIFFICULTY_NONE)))
        return AreaTriggerVerdict::FriendlyCaster;

    // Only a template action is gated on the caster's attack test (`UnitFitToActionRequirement`). A trigger whose harm is
    // its creating spell or its script hurts through the script's own casts, which a caster that turned immune to
    // players (a trial creature beaten, a boss gone out of reach) still lands: its patches stay hazards while the
    // caster's faction is hostile to the reference unit.
    bool const harmFromAction = harmfulSpellId && harmfulSpellId != areaTrigger->GetSpellId();
    if (caster && !caster->IsValidAttackTarget(reference, harmfulSpellId
        ? sSpellMgr->GetSpellInfo(harmfulSpellId, DIFFICULTY_NONE)
        : sSpellMgr->GetSpellInfo(areaTrigger->GetSpellId(), DIFFICULTY_NONE))
        && (harmFromAction || !caster->IsHostileTo(reference)))
        return AreaTriggerVerdict::FriendlyCaster;

    if (!harmfulSpellId)
    {
        // Nothing in the data says this trigger damages - but a *scripted*
        // trigger (147 of the 379 create-properties rows carry a ScriptName)
        // decides its own effect in C++, where no scan can read it. Consecration
        // is the canonical one: the spell and its trigger both read positive and
        // its damage is applied by `areatrigger_pal_consecration`. With the
        // caster hostile (checked above) and the bot standing inside, a scripted
        // trigger is a mechanic aimed at the party, so it is treated as one -
        // deliberately conservative, and bounded by the radius gate below, which
        // still refuses the room-scale ones. A static spawn has no caster and no
        // creating spell, so there is no evidence left to read and it is left
        // alone.
        AreaTriggerCreateProperties const* const properties = areaTrigger->GetCreateProperties();
        if (!caster || !properties || !properties->ScriptId)
            return AreaTriggerVerdict::NotHarmful;

        radius = areaTrigger->GetMaxSearchRadius();
        if (radius <= 0.0f || radius > AT_MAX_RADIUS)
            return AreaTriggerVerdict::RoomScale;

        harmfulSpellId = areaTrigger->GetSpellId();
        return AreaTriggerVerdict::ScriptedHazard;
    }

    radius = areaTrigger->GetMaxSearchRadius();
    if (radius <= 0.0f || radius > AT_MAX_RADIUS)
        return AreaTriggerVerdict::RoomScale;

    return AreaTriggerVerdict::Hazard;
}

namespace
{
    /// The area no cast enters or leaves that most of the party of the healer \a bot stands in: its patients are there, wherever its own victim is.
    AreaTrigger const* PatientsArea(Player const* bot)
    {
        Group const* const group = bot->GetGroup();
        if (!group || group->isRaidGroup() || !bot->GetMap()->IsDungeon() || !bot->IsInCombat() || !sBotRotationMgr->IsPartyHealer(bot))
            return nullptr;
        uint32 others = 0;
        std::vector<std::pair<AreaTrigger const*, uint32>> areas;
        for (GroupReference const& reference : group->GetMembers())
        {
            Player const* const member = reference.GetSource();
            if (!member || member == bot || !member->IsAlive() || !member->IsInMap(bot) || !member->IsInCombat())
                continue;
            ++others;
            for (AuraEffect const* const effect : member->GetAuraEffectsByType(SPELL_AURA_INTERFERE_ALL_TARGETING))
                for (AreaTrigger const* const area : member->GetInsideAreaTriggers())
                    if (area->GetCasterGuid() == effect->GetCasterGUID())
                    {
                        auto known = std::find_if(areas.begin(), areas.end(), [area](auto const& one) { return one.first == area; });
                        if (known == areas.end())
                            known = areas.insert(areas.end(), { area, 0 });
                        ++known->second;
                    }
        }
        auto const most = std::max_element(areas.begin(), areas.end(), [](auto const& left, auto const& right) { return left.second < right.second; });
        return most != areas.end() && BotHealerReach::HealsInside(most->second, others) ? most->first : nullptr;
    }
}

AreaTrigger const* BotHazard::GetFightArea(Player const* bot)
{
    if (AreaTrigger const* const area = PatientsArea(bot))
        return area;
    Unit const* fought = bot->GetVictim();
    if (!fought)
        if (Group const* const group = bot->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource(); member && member->IsInMap(bot) && sBotLfgMgr->IsPartyTank(member))
                {
                    fought = member->GetVictim();
                    break;
                }
    if (!fought || !fought->IsAlive() || !fought->IsInMap(bot))
        return BotShelterOrders::EnderArea(bot);

    for (AreaTrigger const* const area : fought->GetInsideAreaTriggers())
        for (AuraType const type : { SPELL_AURA_INTERFERE_ENEMY_TARGETING, SPELL_AURA_INTERFERE_ALL_TARGETING })
            for (AuraEffect const* const effect : fought->GetAuraEffectsByType(type))
            {
                // An aura that interferes with enemies' targeting only does not refuse its caster's friends.
                Unit const* const caster = effect->GetCaster();
                if (effect->GetCasterGUID() == area->GetCasterGuid()
                    && (type == SPELL_AURA_INTERFERE_ALL_TARGETING || !caster || !bot->IsFriendlyTo(caster)))
                    return area;
            }
    return BotShelterOrders::EnderArea(bot);
}

bool BotHazard::GetUnitConeGeometry(Unit* caster, float& radius, float& halfAngle)
{
    if (!caster)
        return false;

    for (CurrentSpellTypes type : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
    {
        Spell* spell = caster->GetCurrentSpell(type);
        if (!spell)
            continue;

        SpellInfo const* info = spell->GetSpellInfo();
        if (!info || info->IsPositive())
            continue;

        bool cone = false;
        float effectRadius = 0.0f;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsEffect())
                continue;
            if (!IsHostileConeTarget(effect.TargetA) && !IsHostileConeTarget(effect.TargetB))
                continue;

            cone = true;
            effectRadius = std::max(effectRadius, effect.CalcRadius(caster, SpellTargetIndex::TargetA).Max);
            effectRadius = std::max(effectRadius, effect.CalcRadius(caster, SpellTargetIndex::TargetB).Max);
        }

        if (!cone)
            continue;

        // The core's own default for a cone-targeted spell whose data carries
        // no angle (`SpellMgr::LoadSpellInfoCustomAttributes`).
        float const degrees = info->ConeAngle > 1.0f ? info->ConeAngle : 90.0f;

        radius = std::max(effectRadius, MIN_RADIUS);
        halfAngle = float(DegToRad(degrees)) * 0.5f;
        return true;
    }

    return false;
}

namespace
{
    /// `bot_hazard_spell_area`, by trigger spell: written once at boot (`LoadSpellAreas`), read by every map thread.
    std::unordered_map<uint32, BotHazard::SpellAreaRow> g_auraAreas;
    std::vector<uint32> g_auraAreaIds;      // the keys of `g_auraAreas`, sorted
    std::unordered_map<uint32, BotHazard::SpellAreaRow> g_castAreas;
    std::unordered_map<uint32, BotHazard::SpellAreaRow> g_memberAreas;
    std::unordered_map<uint32, BotHazard::SpellAreaRow> g_lineAreas;
    std::unordered_map<uint32, BotHazard::SpellAreaRow> g_holdAreas;
    std::unordered_map<uint32, BotHazard::SpellAreaRow> g_spotAreas;
    float g_largestAreaRadius = 0.0f;
    /// `bot_hazard_creature_reach` / `bot_hazard_creature_charge`, by creature entry: written once at boot.
    std::unordered_map<uint32, BotHazard::CreatureReachRow> g_creatureReach;
    std::unordered_map<uint32, BotHazard::CreatureChargeRow> g_creatureCharge;
    std::unordered_map<uint32, BotHazard::BossArenaRow> g_bossArena;
}

BotHazard::BossArenaRow const* BotHazard::GetBossArena(uint32 entry)
{
    auto const row = g_bossArena.find(entry);
    return row == g_bossArena.end() ? nullptr : &row->second;
}

void BotHazard::LoadCreatureRows()
{
    g_creatureReach.clear();
    g_creatureCharge.clear();
    if (QueryResult result = CharacterDatabase.Query("SELECT entry, reach, still_only, from_centre FROM bot_hazard_creature_reach"))
    {
        do
        {
            Field* const fields = result->Fetch();
            CreatureReachRow row;
            row.Entry = fields[0].GetUInt32();
            row.Reach = fields[1].GetFloat();
            row.StillOnly = fields[2].GetUInt8() != 0;
            row.FromCentre = fields[3].GetUInt8() != 0;
            if (row.Reach <= 0.0f)
            {
                TC_LOG_ERROR("bots", "bot_hazard_creature_reach: entry {} has reach {}, row skipped", row.Entry, row.Reach);
                continue;
            }
            g_creatureReach[row.Entry] = row;
        } while (result->NextRow());
    }
    if (QueryResult result = CharacterDatabase.Query("SELECT entry, target_entry, summoner_aura_id, intercept_range, target_reach, prepare_power_pct, hit_spell_id FROM bot_hazard_creature_charge"))
    {
        do
        {
            Field* const fields = result->Fetch();
            CreatureChargeRow row;
            row.Entry = fields[0].GetUInt32();
            row.TargetEntry = fields[1].GetUInt32();
            row.SummonerAuraId = fields[2].GetUInt32();
            row.InterceptRange = fields[3].GetFloat();
            row.TargetReach = fields[4].GetFloat();
            row.PreparePowerPct = fields[5].GetUInt8();
            row.HitSpellId = fields[6].GetUInt32();
            if (row.SummonerAuraId && !sSpellMgr->GetSpellInfo(row.SummonerAuraId, DIFFICULTY_NONE))
            {
                TC_LOG_ERROR("bots", "bot_hazard_creature_charge: entry {} names aura {} which does not exist, row skipped", row.Entry, row.SummonerAuraId);
                continue;
            }
            if (row.HitSpellId && !sSpellMgr->GetSpellInfo(row.HitSpellId, DIFFICULTY_NONE))
            {
                TC_LOG_ERROR("bots", "bot_hazard_creature_charge: entry {} names hit spell {} which does not exist, no hit is expected", row.Entry, row.HitSpellId);
                row.HitSpellId = 0;
            }
            g_creatureCharge[row.Entry] = row;
        } while (result->NextRow());
    }
    g_bossArena.clear();
    if (QueryResult result = CharacterDatabase.Query("SELECT entry, radius, CAST(centre_x IS NOT NULL AND centre_y IS NOT NULL AND centre_z IS NOT NULL AS SIGNED), "
        "CAST(COALESCE(centre_x, 0) AS DOUBLE), CAST(COALESCE(centre_y, 0) AS DOUBLE), CAST(COALESCE(centre_z, 0) AS DOUBLE) FROM bot_boss_arena"))
    {
        do
        {
            Field* const fields = result->Fetch();
            BossArenaRow row;
            row.Entry = fields[0].GetUInt32();
            row.Radius = fields[1].GetFloat();
            row.HasCentre = fields[2].GetInt64() != 0;
            row.X = float(fields[3].GetDouble());
            row.Y = float(fields[4].GetDouble());
            row.Z = float(fields[5].GetDouble());
            if (row.Radius <= 0.0f)
            {
                TC_LOG_ERROR("bots", "bot_boss_arena: entry {} has radius {}, row skipped", row.Entry, row.Radius);
                continue;
            }
            g_bossArena[row.Entry] = row;
        } while (result->NextRow());
    }
    TC_LOG_INFO("bots", "Bot hazards: loaded {} creature reach rows, {} creature charge rows, {} boss arena rows", uint32(g_creatureReach.size()),
        uint32(g_creatureCharge.size()), uint32(g_bossArena.size()));
    BotEvent("Debug", "startup", "hazard_creature_load").By("framework").UInt("reach_rows", uint32(g_creatureReach.size()))
        .UInt("charge_rows", uint32(g_creatureCharge.size())).Emit();
}

float BotHazard::CreatureReachRow::CentreYd(Unit const* creature, Unit const* bot) const
{
    return Reach + bot->GetCombatReach() + (FromCentre ? 0.0f : creature->GetCombatReach());
}

BotHazard::CreatureReachRow const* BotHazard::GetCreatureReach(uint32 entry)
{
    auto const row = g_creatureReach.find(entry);
    return row == g_creatureReach.end() ? nullptr : &row->second;
}

BotHazard::CreatureChargeRow const* BotHazard::GetCreatureCharge(uint32 entry)
{
    auto const row = g_creatureCharge.find(entry);
    return row == g_creatureCharge.end() ? nullptr : &row->second;
}

bool BotHazard::HasCreatureChargeRows()
{
    return !g_creatureCharge.empty();
}

std::vector<uint32> BotHazard::GetCreatureChargeEntries()
{
    std::vector<uint32> entries;
    for (auto const& [entry, row] : g_creatureCharge)
        entries.push_back(entry);
    return entries;
}

namespace
{
    std::mutex g_chargeHitLock;
    std::unordered_map<ObjectGuid, std::vector<BotHazard::ChargeHit>> g_chargeHits;     // by group

    template <typename Pick>
    std::vector<BotHazard::ChargeHit> ChargeHitsWhere(Pick&& pick)
    {
        std::vector<BotHazard::ChargeHit> hits;
        int64 const now = GameTime::GetGameTimeMS();
        std::lock_guard<std::mutex> lock(g_chargeHitLock);
        for (auto const& [group, expected] : g_chargeHits)
            for (BotHazard::ChargeHit const& hit : expected)
                if (hit.LandsAtMs >= now && pick(hit))
                    hits.push_back(hit);
        return hits;
    }
}

void BotHazard::SetChargeHits(ObjectGuid const& group, std::vector<ChargeHit> hits)
{
    std::lock_guard<std::mutex> lock(g_chargeHitLock);
    if (hits.empty())
        g_chargeHits.erase(group);
    else
        g_chargeHits[group] = std::move(hits);
}

std::vector<BotHazard::ChargeHit> BotHazard::ChargeHitsOn(ObjectGuid const& member)
{
    return ChargeHitsWhere([&member](ChargeHit const& hit) { return hit.Member == member; });
}

std::vector<BotHazard::ChargeHit> BotHazard::ChargeHitsFrom(ObjectGuid const& summoner)
{
    return ChargeHitsWhere([&summoner](ChargeHit const& hit) { return hit.Summoner == summoner; });
}

void BotHazard::LoadSpellAreas()
{
    g_auraAreas.clear();
    g_auraAreaIds.clear();
    g_castAreas.clear();
    g_memberAreas.clear();
    g_spotAreas.clear();
    g_lineAreas.clear();
    g_holdAreas.clear();
    uint32 count = 0;
    if (QueryResult result = CharacterDatabase.Query("SELECT trigger_spell_id, CAST(trigger_kind AS CHAR), area_spell_id, gather_entry, area_yd, drop_edge, by_centre, launch_ms FROM bot_hazard_spell_area"))
    {
        do
        {
            Field* const fields = result->Fetch();
            SpellAreaRow row;
            row.TriggerSpellId = fields[0].GetUInt32();
            std::string const kind = fields[1].GetString();
            row.AreaSpellId = fields[2].GetUInt32();
            row.GatherEntry = fields[3].GetUInt32();
            row.AreaYd = fields[4].GetFloat();
            row.DropEdge = fields[5].GetUInt8() != 0;
            row.ByCentre = fields[6].GetUInt8() != 0;
            row.LaunchMs = fields[7].GetUInt32();
            if (!sSpellMgr->GetSpellInfo(row.TriggerSpellId, DIFFICULTY_NONE) || !sSpellMgr->GetSpellInfo(row.AreaSpellId, DIFFICULTY_NONE))
            {
                TC_LOG_ERROR("bots", "bot_hazard_spell_area: trigger spell {} or area spell {} does not exist, row skipped", row.TriggerSpellId, row.AreaSpellId);
                continue;
            }
            if (kind == "aura")
            {
                row.Centre = SpellAreaCentre::Bearer;
                g_auraAreas[row.TriggerSpellId] = row;
                g_auraAreaIds.insert(std::lower_bound(g_auraAreaIds.begin(), g_auraAreaIds.end(), row.TriggerSpellId), row.TriggerSpellId);
            }
            else if (kind == "cast_spots")
            {
                row.Centre = SpellAreaCentre::PlayerSpots;
                g_spotAreas[row.TriggerSpellId] = row;
            }
            else if (kind == "cast_members")
            {
                row.Centre = SpellAreaCentre::PlayersAtEnd;
                g_memberAreas[row.TriggerSpellId] = row;
            }
            else if (kind == "ground_hold")
            {
                row.Centre = SpellAreaCentre::Holds;
                g_holdAreas[row.TriggerSpellId] = row;
            }
            else if (kind == "cast_line")
            {
                // The line's size is the polygon of the areatrigger the trigger spell creates (an areatrigger effect, or
                // an areatrigger aura on the caster). A polygon with a vertex at its origin is a wedge widening from the
                // caster (Vile Flood): a front arc of the polygon's length and angle, not a line of its widest width.
                row.Centre = SpellAreaCentre::Line;
                SpellInfo const* const trigger = sSpellMgr->GetSpellInfo(row.TriggerSpellId, DIFFICULTY_NONE);
                for (SpellEffectInfo const& effect : trigger->GetEffects())
                {
                    if (!effect.IsEffect(SPELL_EFFECT_CREATE_AREATRIGGER) && !effect.IsAura(SPELL_AURA_AREA_TRIGGER))
                        continue;
                    AreaTriggerCreateProperties const* const props = sAreaTriggerDataStore->GetAreaTriggerCreateProperties(
                        { .Id = uint32(effect.MiscValue), .IsCustom = false });
                    if (!props || !props->Shape.IsPolygon())
                        continue;
                    bool apex = false;
                    float farthest = 0.0f;
                    for (auto const& vertex : std::get<AreaTriggerShapeInfo::Polygon>(props->Shape.Data).PolygonVertices)
                    {
                        row.LineLength = std::max(row.LineLength, vertex.Pos.GetPositionX());
                        row.LineHalfWidth = std::max(row.LineHalfWidth, std::fabs(vertex.Pos.GetPositionY()));
                        farthest = std::max(farthest, std::hypot(vertex.Pos.GetPositionX(), vertex.Pos.GetPositionY()));
                        if (std::fabs(vertex.Pos.GetPositionX()) < 0.5f && std::fabs(vertex.Pos.GetPositionY()) < 0.5f)
                            apex = true;
                    }
                    // A wedge from the caster is a cone as long as its farthest corner: its far side is straight, so the
                    // polygon reaches past its length on either side of its centre line.
                    if (apex && row.LineLength > 0.0f)
                    {
                        row.LineHalfAngle = std::atan2(row.LineHalfWidth, row.LineLength);
                        row.LineLength = farthest;
                    }
                    row.LineAreaTriggerId = uint32(effect.MiscValue);
                }
                if (row.LineLength <= 0.0f || row.LineHalfWidth <= 0.0f)
                {
                    TC_LOG_ERROR("bots", "bot_hazard_spell_area: cast_line trigger spell {} creates no polygon areatrigger, row skipped", row.TriggerSpellId);
                    continue;
                }
                g_lineAreas[row.TriggerSpellId] = row;
            }
            else
            {
                row.Centre = SpellAreaCentre::Caster;
                g_castAreas[row.TriggerSpellId] = row;
            }
            ++count;
        } while (result->NextRow());
    }
    // A cast_spots area lands through a missile that triggers it: the missile's delay after the launch is the time between the two.
    if (!g_spotAreas.empty())
        sSpellMgr->ForEachSpellInfoWithEffect({ SPELL_EFFECT_TRIGGER_MISSILE }, [](SpellInfo const* missile)
        {
            for (SpellEffectInfo const& effect : missile->GetEffects())
                if (effect.IsEffect(SPELL_EFFECT_TRIGGER_MISSILE))
                    for (auto& [spellId, row] : g_spotAreas)
                        if (effect.TriggerSpell == row.AreaSpellId)
                            row.FlightMs = std::max(row.FlightMs, uint32((missile->LaunchDelay
                                + (missile->HasAttribute(SPELL_ATTR9_MISSILE_SPEED_IS_DELAY_IN_SEC) ? missile->Speed : 0.0f)) * 1000.0f));
        });
    for (auto& [spellId, row] : g_spotAreas)
        row.FlightMs += row.LaunchMs;
    g_largestAreaRadius = 0.0f;
    for (auto const* rows : { &g_auraAreas, &g_castAreas, &g_spotAreas })
        for (auto const& [spellId, row] : *rows)
            g_largestAreaRadius = std::max(g_largestAreaRadius, GetAreaSpellRadius(row.AreaSpellId, nullptr));
    TC_LOG_INFO("bots", "Bot hazards: loaded {} spell area rows (bot_hazard_spell_area: {} cast_spots), largest area radius {:.1f}", count,
        uint32(g_spotAreas.size()), g_largestAreaRadius);
    BotEvent("Debug", "startup", "hazard_spell_area_load").By("framework").UInt("rows", count).Emit();
}

bool BotHazard::IsHoldingGround(uint32 creatingSpellId)
{
    return g_holdAreas.contains(creatingSpellId);
}

namespace
{
    /// Calls \a visit with each areatrigger of a `ground_hold` row that reaches within \a radius of \a centre and the yards it holds \a bot in.
    template <typename Visit>
    void ForEachHoldingGround(Player const* bot, WorldObject const* centre, float radius, Visit const& visit)
    {
        if (g_holdAreas.empty())
            return;
        std::vector<WorldObject*> triggers;
        AreaTriggerCheck check;
        Trinity::WorldObjectListSearcher searcher(centre, triggers, check);
        Cell::VisitGridObjects(centre, searcher, radius + BotHazard::AT_MAX_RADIUS);
        for (WorldObject const* const object : triggers)
        {
            AreaTrigger const* const trigger = object->ToAreaTrigger();
            if (!trigger || trigger->IsRemoved() || !BotHazard::IsHoldingGround(trigger->GetSpellId()))
                continue;
            // A sphere holds the unit's body too, every other shape its centre.
            AreaTriggerCreateProperties const* const properties = trigger->GetCreateProperties();
            float const holdYd = trigger->GetMaxSearchRadius()
                + (properties && std::holds_alternative<AreaTriggerShapeInfo::Sphere>(properties->Shape.Data) ? bot->GetCombatReach() : 0.0f);
            if (centre->GetExactDist2d(trigger) < radius + holdYd)
                visit(*trigger, holdYd);
        }
    }
}

std::vector<BotHazard::HoldArea> BotHazard::HoldingGround(Player const* bot, WorldObject const* centre, float radius)
{
    std::vector<HoldArea> areas;
    ForEachHoldingGround(bot, centre, radius, [&areas](AreaTrigger const& trigger, float holdYd)
        { areas.push_back({ trigger.GetPositionX(), trigger.GetPositionY(), holdYd }); });
    return areas;
}

std::vector<BotHazard::SlowArea> BotHazard::SlowingGround(Player const* bot, float radius)
{
    std::vector<SlowArea> areas;
    ForEachHoldingGround(bot, bot, radius, [&areas, bot](AreaTrigger const& trigger, float holdYd)
    {
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(g_holdAreas.at(trigger.GetSpellId()).AreaSpellId, bot->GetMap()->GetDifficultyID());
        if (!info)
            return;
        float slowPct = 0.0f;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsAura(SPELL_AURA_MOD_DECREASE_SPEED))
                slowPct = std::max(slowPct, std::fabs(float(effect.CalcValue())));
        if (slowPct > 0.0f && slowPct < 100.0f)
            areas.push_back({ trigger.GetPositionX(), trigger.GetPositionY(), holdYd, info->Id, 1.0f - slowPct / 100.0f });
    });
    return areas;
}

float BotHazard::GetAreaSpellRadius(uint32 areaSpellId, WorldObject const* caster)
{
    SpellInfo const* const info = sSpellMgr->GetSpellInfo(areaSpellId, caster ? caster->GetMap()->GetDifficultyID() : DIFFICULTY_NONE);
    if (!info)
        return MIN_RADIUS;
    float radius = 0.0f;
    for (SpellEffectInfo const& effect : info->GetEffects())
        for (SpellTargetIndex index : { SpellTargetIndex::TargetA, SpellTargetIndex::TargetB })
            if (effect.IsTargetingArea())
                radius = std::max(radius, effect.CalcRadius(caster, index).Max);
    return std::max(radius, MIN_RADIUS);
}

bool BotHazard::IsAuraAreaSpell(uint32 areaSpellId)
{
    for (auto const& [spellId, row] : g_auraAreas)
        if (row.AreaSpellId == areaSpellId)
            return true;
    return false;
}

bool BotHazard::LandsAtPlayerSpots(uint32 castSpellId)
{
    return g_spotAreas.contains(castSpellId);
}

BotHazard::SpellAreaRow const* BotHazard::CarriedAreaRowOf(uint32 auraSpellId)
{
    auto const found = g_auraAreas.find(auraSpellId);
    return found != g_auraAreas.end() ? &found->second : nullptr;
}

namespace
{
    /// Whether one of \a applied has a row in `g_auraAreas`: the two lists, both sorted by spell, are walked together.
    bool CarriesAreaAura(Unit::AuraApplicationMap const& applied)
    {
        if (g_auraAreaIds.empty())
            return false;
        auto id = g_auraAreaIds.begin();
        for (auto aura = applied.lower_bound(*id); aura != applied.end(); ++aura)
        {
            while (*id < aura->first)
                if (++id == g_auraAreaIds.end())
                    return false;
            if (*id == aura->first)
                return true;
        }
        return false;
    }
}

namespace
{
    /// The part of `GetCarriedArea` an aura on \a bot answers: the only one whose row has its centre at the bearer.
    bool CarriedByAura(Player* bot, BotHazard::CarriedArea& carried)
    {
        Unit::AuraApplicationMap const& applied = bot->GetAppliedAuras();
        if (!CarriesAreaAura(applied))
            return false;
        for (auto const& [spellId, row] : g_auraAreas)
        {
            Aura const* const aura = applied.contains(spellId) ? bot->GetAura(spellId) : nullptr;
            if (!aura)
                continue;
            Unit const* const caster = aura->GetCaster();
            carried.Row = &row;
            carried.AuraCastId = aura->GetCastId();
            carried.Radius = row.CountedRadius(std::max(row.AreaYd, BotHazard::GetAreaSpellRadius(row.AreaSpellId, caster ? static_cast<WorldObject const*>(caster) : bot)));
            carried.RemainingMs = aura->GetDuration();
            return true;
        }
        return false;
    }
}

bool BotHazard::GetCarriedArea(Player* bot, CarriedArea& carried)
{
    if (CarriedByAura(bot, carried))
        return true;
    if (g_memberAreas.empty() || !bot->IsInCombat() || !bot->GetMap()->IsDungeon())
        return false;
    for (auto const& [guid, reference] : bot->GetThreatManager().GetThreatenedByMeList())
    {
        Unit* const caster = reference->GetOwner();
        Spell const* const cast = caster ? caster->GetCurrentSpell(CURRENT_GENERIC_SPELL) : nullptr;
        if (!cast)
            continue;
        auto const row = g_memberAreas.find(cast->GetSpellInfo()->Id);
        CastMark const mark = row != g_memberAreas.end() ? CastMarkOf(caster, row->first, bot->GetGUID()) : CastMark::None;
        if (row == g_memberAreas.end() || !MembersWalkApart(cast->GetTimer(), caster->GetVictim() == bot, mark))
            continue;
        carried.Marked = mark == CastMark::Marked;
        carried.Row = &row->second;
        carried.AuraCastId = cast->m_castId;
        carried.Caster = caster->GetGUID();
        carried.Radius = std::max(row->second.AreaYd, GetAreaSpellRadius(row->second.AreaSpellId, caster));
        carried.RemainingMs = cast->GetTimer();
        return true;
    }
    return false;
}

std::vector<BotHazard::CarriedArea> BotHazard::CarriedAurasOf(Player const* bot)
{
    std::vector<CarriedArea> out;
    for (auto const& [spellId, row] : g_auraAreas)
        if (Aura const* const aura = row.Centre == SpellAreaCentre::Bearer && row.AreaSpellId ? bot->GetAura(spellId) : nullptr; aura && aura->GetDuration() >= 0)
        {
            CarriedArea carried;
            Unit const* const caster = aura->GetCaster();
            carried.Row = &row;
            carried.AuraCastId = aura->GetCastId();
            carried.Caster = aura->GetCasterGUID();
            carried.Radius = row.CountedRadius(std::max(row.AreaYd, GetAreaSpellRadius(row.AreaSpellId, caster ? static_cast<WorldObject const*>(caster) : bot)));
            carried.RemainingMs = aura->GetDuration();
            for (AuraEffect const* const effect : aura->GetAuraEffects())
                if (effect && effect->GetPeriod() > 0 && (effect->GetAuraType() == SPELL_AURA_PERIODIC_DUMMY || effect->GetAuraType() == SPELL_AURA_PERIODIC_TRIGGER_SPELL))
                {
                    carried.PeriodMs = uint32(effect->GetPeriod());
                    carried.NextMs = uint32(std::max(effect->GetPeriod() - effect->GetPeriodicTimer(), 0));
                }
            out.push_back(carried);
        }
    return out;
}

bool BotHazard::IsCarriedSpotSafe(CarriedQuery const& query, float x, float y)
{
    if (!IsEscapeSpotSafe(query.Base, x, y))
        return false;
    if (query.HasAnchor && std::hypot(x - query.AnchorX, y - query.AnchorY) > query.AnchorRange)
        return false;
    if (query.MaxTravel > 0.0f && std::hypot(x - query.Base.BotX, y - query.Base.BotY) > query.MaxTravel)
        return false;
    if (query.HasMinFrom && std::hypot(x - query.MinFromX, y - query.MinFromY) < query.MinFromYd)
        return false;
    if (query.HasBeyond && (x - query.BeyondX) * query.BeyondDirX + (y - query.BeyondY) * query.BeyondDirY < query.BeyondYd)
        return false;
    return true;
}

BotHazard::EscapeChoice BotHazard::ChooseCarriedSpot(CarriedQuery const& query)
{
    EscapeChoice choice;
    std::vector<std::pair<float, EscapeSpot>> ranked;

    auto consider = [&](float x, float y, EscapeKind kind)
    {
        ++choice.Candidates;
        if (!IsCarriedSpotSafe(query, x, y))
            return;

        EscapeSpot spot;
        spot.X = x;
        spot.Y = y;
        spot.Kind = kind;
        spot.Travel = std::hypot(x - query.Base.BotX, y - query.Base.BotY);
        spot.VictimYd = query.Base.HasVictim ? std::hypot(x - query.Base.VictimX, y - query.Base.VictimY) : 0.0f;
        float key = spot.Travel;
        if (query.HasAway)
        {
            float const away = std::hypot(x - query.AwayX, y - query.AwayY);
            key -= query.AwayCapYd > 0.0f ? std::min(away, query.AwayCapYd) : away;
        }
        if (query.HasSide)
            key += std::hypot(x - query.SideX, y - query.SideY) * 0.8f;
        else if (!query.Gather.empty())
        {
            float nearest = std::numeric_limits<float>::max();
            for (auto const& [gx, gy] : query.Gather)
                nearest = std::min(nearest, std::hypot(x - gx, y - gy));
            key += nearest * 0.5f;
        }
        else if (query.HasCentroid)
            key -= std::hypot(x - query.CentroidX, y - query.CentroidY) * 0.3f;
        ranked.push_back({ key, spot });
    };

    for (auto const& [gx, gy] : query.Gather)
        for (float const radius : { 2.5f, 5.0f })
            for (uint32 i = 0; i < 12; ++i)
            {
                float const angle = float(2.0 * M_PI) * float(i) / 12.0f;
                consider(gx + std::cos(angle) * radius, gy + std::sin(angle) * radius, EscapeKind::Straight);
            }

    for (float const radius : { 4.0f, 7.0f, 10.0f, 13.0f, 16.0f, 20.0f, 24.0f })
        for (uint32 i = 0; i < RING_ANGLES; ++i)
        {
            float const angle = float(2.0 * M_PI) * float(i) / float(RING_ANGLES);
            consider(query.Base.BotX + std::cos(angle) * radius, query.Base.BotY + std::sin(angle) * radius, EscapeKind::Ring);
        }
    // A minimum distance from a point can lie past the bot's rings: rings round that point as well.
    if (query.HasMinFrom)
        for (float const extra : { 1.0f, 4.0f, 8.0f, 12.0f, 16.0f, 20.0f, 25.0f, 30.0f })
            for (uint32 i = 0; i < RING_ANGLES; ++i)
            {
                float const angle = float(2.0 * M_PI) * float(i) / float(RING_ANGLES);
                float const radius = query.MinFromYd + extra;
                consider(query.MinFromX + std::cos(angle) * radius, query.MinFromY + std::sin(angle) * radius, EscapeKind::Ring);
            }

    // The rings' points lie up to 6 yd apart: on a floor the earlier drops have filled, the pockets between them are smaller, so
    // the whole reach of the walk is looked over in a fine grid.
    constexpr size_t FEW_SAFE = 12;
    constexpr float GRID_YD = 1.5f;
    constexpr float GRID_REACH_YD = 30.0f;
    if (ranked.size() < FEW_SAFE)
    {
        float const reachYd = query.MaxTravel > 0.0f ? std::min(query.MaxTravel, GRID_REACH_YD) : GRID_REACH_YD;
        int32 const steps = int32(reachYd / GRID_YD);
        for (int32 i = -steps; i <= steps; ++i)
            for (int32 j = -steps; j <= steps; ++j)
                if (i * i + j * j <= steps * steps)
                    consider(query.Base.BotX + float(i) * GRID_YD, query.Base.BotY + float(j) * GRID_YD, EscapeKind::Ring);
    }

    std::stable_sort(ranked.begin(), ranked.end(), [](auto const& left, auto const& right) { return left.first < right.first; });
    for (auto const& entry : ranked)
        choice.Safe.push_back(entry.second);
    return choice;
}

namespace
{
    /// The area-trigger half of the scan that is the same for every party bot: the trigger itself, its
    /// bounding radius and the spell that makes it harmful. Whether a bot is inside is asked per bot.
    struct SharedTrigger
    {
        AreaTrigger* Trigger = nullptr;
        float Radius = 0.0f;
        uint32 SpellId = 0;
    };

    struct SharedCreatureHazard
    {
        Creature* Source = nullptr;
        float Radius = 0.0f;
        uint32 SpellId = 0;             // a spell-area cast row: the area spell
        uint32 TriggerSpellId = 0;      // ... and the cast in progress
        uint32 ReachEntry = 0;          // a creature reach row
        bool Wanders = false;           // a reach row that counts while the creature moves, and it is after nobody
        uint32 AuraSpellId = 0;         // a periodic-trigger aura on the creature: the aura
        uint32 AuraTriggerSpellId = 0;  // ... and the harmful spell it fires
        bool HasPoint = false;          // a cast_spots row: the area lands at (X, Y), not around Source
        float X = 0.0f;
        float Y = 0.0f;
        uint32 Spot = 0;
        bool FromCentre = false;        // Hazard::FromCentre
        ObjectGuid Exempt;              // a pending impact's own target: no hazard for it
        bool Carried = false;           // the circle a member brings to its spot: none for the tank and for members that carry one themselves
        int64 LandsAtMs = 0;            // a pending impact: when it lands
        int64 StrikesAtMs = 0;          // Hazard::StrikesAtMs
        int64 StrikesByMs = 0;          // Hazard::StrikesByMs
        int64 CastEndsAtMs = 0;         // Hazard::CastEndsAtMs
        bool HasToward = false;         // ... and the point its escape goes toward
        float TowardX = 0.0f;
        float TowardY = 0.0f;
    };

    /// One cast_spots cast in progress (or just ended): where each player on the caster's threat list stood the first
    /// time a scan saw the cast. Kept across ticks, so it lives in one store for every map thread, under a lock; an
    /// entry is only ever read by a scan of its own map instance.
    struct SpotCast
    {
        uint32 MapId = 0;
        uint32 InstanceId = 0;
        ObjectGuid CastId;
        ObjectGuid Caster;
        uint32 TriggerSpellId = 0;
        uint32 AreaSpellId = 0;
        float Radius = 0.0f;
        BotHazard::SpotTiming Timing;
        struct Point { float X = 0.0f; float Y = 0.0f; uint32 Spot = 0; };
        std::vector<Point> Points;
    };

    std::mutex g_spotLock;
    std::vector<SpotCast> g_spotCasts;
    uint32 g_nextSpot = 0;

    /// One scripted impact announced before it lands (`BotHazard::NotePendingImpact`), under g_spotLock.
    struct PendingImpact
    {
        uint32 MapId = 0;
        uint32 InstanceId = 0;
        ObjectGuid Caster;
        ObjectGuid Exempt;
        uint32 SpellId = 0;
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;
        int64 LandsAtMs = 0;
        uint32 Spot = 0;
        float HalfAngle = 0.0f;         // > 0: a front arc from the caster along Facing (NotePendingCone), not a point
        float HalfWidth = 0.0f;         // > 0: a line from the caster along Facing, Radius long (NotePendingLine)
        float Facing = 0.0f;
        // NotePendingSweep: the turn (+1/-1, 0 for no sweep), start bearing, rate, whole turn, beam half angle and half
        // width, and when the turning starts (GameTime ms).
        float Turn = 0.0f;
        float SweepStart = 0.0f;
        float SweepRate = 0.0f;
        float SweepTotal = 0.0f;
        float SweepBeamHalf = 0.0f;
        float SweepBeamHalfWidth = 0.0f;
        int64 SweepStartMs = 0;
        BotHazard::StrikeDelay Delay;
        bool HasToward = false;         // NotePendingImpactToward: the point its escape goes toward

        /// Until when it is waited for: an impact at a point until it was seen to land, a front or a sweep for its time.
        int64 EndsMs() const { return HalfAngle > 0.0f || HalfWidth > 0.0f || Turn != 0.0f ? LandsAtMs : Delay.LatestMs(LandsAtMs); }
        float TowardX = 0.0f;
        float TowardY = 0.0f;
    };
    std::vector<PendingImpact> g_pendingImpacts;

    /// A ground area that has said when it begins to hurt (`BotHazard::NoteGroundTicks`), under g_spotLock.
    struct TickingGround
    {
        ObjectGuid Ground;
        ObjectGuid Caster;
        uint32 MapId = 0;
        uint32 InstanceId = 0;
        uint32 TickSpell = 0;
        int64 ArmsAtMs = 0;
        int64 EndsAtMs = 0;
    };
    std::vector<TickingGround> g_tickingGrounds;

    /// The marked players of the casts in progress (`BotHazard::NoteCastMembers`), under g_spotLock.
    BotHazard::CastMarks g_castMarks;

    /// Stores the snapshot of a cast_spots cast: its areas land at \a spots, \a castMs from now on its cast ends. Under g_spotLock.
    void PushSpotCast(Creature const* caster, Spell const* cast, BotHazard::SpellAreaRow const& row, std::vector<std::pair<Position, std::string>> const& spots,
        int32 castMs, bool scripted, int64 now)
    {
        SpotCast entry;
        entry.MapId = caster->GetMapId();
        entry.InstanceId = caster->GetInstanceId();
        entry.CastId = cast->m_castId;
        entry.Caster = caster->GetGUID();
        entry.TriggerSpellId = row.TriggerSpellId;
        entry.AreaSpellId = row.AreaSpellId;
        // A strike by the centre has the radius its row names, whatever the caster's movement adds to the spell's.
        entry.Radius = row.CountedRadius(row.ByCentre && row.AreaYd > 0.0f ? row.AreaYd : BotHazard::GetAreaSpellRadius(row.AreaSpellId, caster));
        entry.Timing.FlightMs = row.FlightMs;
        entry.Timing.See(true, castMs, now);
        std::string players;
        for (auto const& [at, name] : spots)
        {
            uint32 spot = ++g_nextSpot;
            if (!spot)
                spot = ++g_nextSpot;
            entry.Points.push_back({ at.GetPositionX(), at.GetPositionY(), spot });
            players += Trinity::StringFormat(" {}({:.1f},{:.1f})", name, at.GetPositionX(), at.GetPositionY());
        }
        int32 const elapsedMs = cast->GetCastTime() - castMs;
        TC_LOG_INFO("bots", "Bot hazards: cast_spots snapshot: {} (entry {}) casts {} ({} ms into a {} ms cast, {}): {} spot(s) of {} ({:.1f} yd):{}",
            caster->GetGUID().ToString(), caster->GetEntry(), row.TriggerSpellId, elapsedMs, cast->GetCastTime(), scripted ? "from its script" : "seen",
            uint32(entry.Points.size()), row.AreaSpellId, entry.Radius, players);
        BotEvent("Combat", "avoid", "hazard").By("framework").Str("what", "spot_snapshot").UInt("trigger_spell_id", row.TriggerSpellId)
            .UInt("area_spell_id", row.AreaSpellId).Str("caster_guid", caster->GetGUID().ToString()).UInt("caster_entry", caster->GetEntry())
            .UInt("map", caster->GetMapId()).UInt("instance", caster->GetInstanceId()).Int("cast_elapsed_ms", elapsedMs).Bool("scripted", scripted)
            .UInt("spots", uint32(entry.Points.size())).Real("radius", entry.Radius).Str("players", players).Emit();
        g_spotCasts.push_back(std::move(entry));
    }

    /// Record (first sight) or refresh (later sights) the snapshot of a cast_spots cast.
    void NoteSpotCast(Creature* caster, Spell const* cast, BotHazard::SpellAreaRow const& row, int64 now)
    {
        std::lock_guard<std::mutex> guard(g_spotLock);
        for (SpotCast& entry : g_spotCasts)
            if (BotHazard::SameCast(entry.InstanceId, entry.CastId, caster->GetInstanceId(), cast->m_castId))
            {
                entry.Timing.See(true, cast->GetTimer(), now);
                return;
            }

        std::vector<std::pair<Position, std::string>> spots;
        for (ThreatReference const* reference : caster->GetThreatManager().GetUnsortedThreatList())
            if (Unit* const victim = reference->GetVictim())
                if (victim->IsPlayer() && caster->IsWithinDist(victim, BotHazard::SPOT_SNAPSHOT_RANGE))
                    spots.emplace_back(victim->GetPosition(), victim->GetName());
        PushSpotCast(caster, cast, row, spots, cast->GetTimer(), false, now);
    }

    /// A creature casting a front-arc spell right now; whether it is hostile to a bot and in reach of it is
    /// asked per bot.
    struct SharedCone
    {
        Creature* Caster = nullptr;
        float Radius = 0.0f;
        float HalfAngle = 0.0f;
        uint32 SpellId = 0;
        float HalfWidth = 0.0f;         // a cast_line row's line (Hazard::HalfWidth)
        float Facing = 0.0f;            // the line's bearing: caster -> the cast's target
        uint32 TriggerSpellId = 0;
        ObjectGuid Exempt;              // a scripted cone's intended target: no hazard for it
        // A sweeping beam's fields (Hazard::Turn and the sweep fields).
        float Turn = 0.0f;
        float SweepStart = 0.0f;
        float SweepRate = 0.0f;
        float SweepTotal = 0.0f;
        float SweepBeamHalf = 0.0f;
        float SweepBeamHalfWidth = 0.0f;
        float SweepProgress = 0.0f;
        uint32 SweepStartsInMs = 0;
        AreaTrigger* Landed = nullptr;  // a cast_line row's line that has landed: no hazard for the units already inside it
    };

    struct SharedScan
    {
        std::vector<BotHazard::Hazard> Objects;     // dynamic objects: the same for everybody
        std::vector<SharedTrigger> Triggers;
        std::vector<SharedCreatureHazard> Creatures;
        std::vector<SharedCone> Cones;

        void Clear()
        {
            Objects.clear();
            Triggers.clear();
            Creatures.clear();
            Cones.clear();
        }
    };

    /// A creature casting a front-arc spell right now, with the spell it casts.
    void PushCone(SharedScan& scan, Creature* creature, float coneRadius, float halfAngle)
    {
        Spell const* const coneSpell = creature->GetCurrentSpell(CURRENT_GENERIC_SPELL)
            ? creature->GetCurrentSpell(CURRENT_GENERIC_SPELL)
            : creature->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        scan.Cones.push_back({ creature, coneRadius, halfAngle,
            coneSpell && coneSpell->GetSpellInfo() ? coneSpell->GetSpellInfo()->Id : 0 });
    }

    /// The three grid visits, centred on `centre`, with every bot-independent judgement made once. The
    /// hostility of a dynamic object's or trigger's caster is asked of `reference` (the first asker: a party's members are
    /// hostile to the same things).
    void ScanWorld(WorldObject* centre, Unit* reference, float range, SharedScan& scan)
    {
        BotPerf::Scope const perfScan(BotPerf::Id::HazardScan);
        scan.Clear();

        // 1) Persistent area auras (dynamic objects): burning ground, Flamestrike, Blizzard, ... (only those whose caster can
        //    attack `reference`; a friendly caster's Rain of Fire is not a hazard)
        std::vector<WorldObject*> objects;
        MapStoredObjectTypesContainer& onMap = centre->GetMap()->GetObjectsStore();
        if (!onMap.Data.FindContainer<DynamicObject>().empty())
        {
            DynamicObjectCheck check;
            Trinity::WorldObjectListSearcher searcher(centre, objects, check);
            Cell::VisitGridObjects(centre, searcher, range);
        }

        for (WorldObject* object : objects)
        {
            DynamicObject* dynObject = object->ToDynObject();
            if (!dynObject || !BotHazard::IsHarmfulGroundSpell(dynObject->GetSpellInfo()))
                continue;
            // a party warlock's Rain of Fire damages its caster's enemies only: not a ground hazard for `reference`
            // (a casterless dynamic object stays a hazard, as for static triggers)
            if (Unit* const caster = dynObject->GetCaster(); caster && (!caster->IsValidAttackTarget(reference, dynObject->GetSpellInfo())
                || BotHazard::PlayerSideCannotHurt(caster, reference, dynObject->GetSpellInfo())))
                continue;
            scan.Objects.push_back({ dynObject, std::max(dynObject->GetRadius(), BotHazard::MIN_RADIUS), false, 0.0f, 0.0f,
                dynObject->GetSpellId() });
        }

        // 2) Area triggers: the modern ground effect (Consecration, Leymor's Ley-Line Sprouts, ...), created
        //    by SPELL_EFFECT_CREATE_AREATRIGGER / SPELL_AURA_AREA_TRIGGER, which neither scan can see.
        std::vector<WorldObject*> triggers;
        if (!onMap.Data.FindContainer<AreaTrigger>().empty())
        {
            AreaTriggerCheck triggerCheck;
            Trinity::WorldObjectListSearcher triggerSearcher(centre, triggers, triggerCheck);
            Cell::VisitGridObjects(centre, triggerSearcher, range);
        }

        for (WorldObject* object : triggers)
        {
            AreaTrigger* areaTrigger = object->ToAreaTrigger();
            if (!areaTrigger)
                continue;

            // A cast_line row's line that has landed stays the same line for as long as it lasts (its bounding circle is
            // the line's whole length): the walks go round it, and a unit inside it was struck on entering and stays.
            if (!g_lineAreas.empty())
            {
                auto const row = std::find_if(g_lineAreas.begin(), g_lineAreas.end(), [areaTrigger](auto const& entry)
                    { return entry.second.LineHalfAngle <= 0.0f && entry.second.LineAreaTriggerId == areaTrigger->GetCreateProperties()->Id.Id; });
                if (row != g_lineAreas.end())
                {
                    if (Creature* const caster = areaTrigger->GetCaster() ? areaTrigger->GetCaster()->ToCreature() : nullptr)
                    {
                        SharedCone cone{ caster, row->second.LineLength, 0.0f, row->second.AreaSpellId, row->second.LineHalfWidth,
                            areaTrigger->GetStationaryPosition().GetOrientation(), row->second.TriggerSpellId };
                        cone.Landed = areaTrigger;
                        scan.Cones.push_back(cone);
                    }
                    continue;
                }
            }

            float radius = 0.0f;
            uint32 harmfulSpellId = 0;
            BotHazard::AreaTriggerVerdict const verdict = BotHazard::ClassifyAreaTriggerHarm(areaTrigger, reference, radius, harmfulSpellId);
            if (verdict == BotHazard::AreaTriggerVerdict::Hazard || verdict == BotHazard::AreaTriggerVerdict::ScriptedHazard)
            {
                // A cylinder or a disk holds a unit's own position (`AreaTrigger::SearchUnitInCylinder`), a sphere its body too:
                // every reader adds the bot's combat reach to the radius, so a player's reach comes off here.
                AreaTriggerCreateProperties const* const properties = areaTrigger->GetCreateProperties();
                if (properties && (std::holds_alternative<AreaTriggerShapeInfo::Cylinder>(properties->Shape.Data)
                    || std::holds_alternative<AreaTriggerShapeInfo::Disk>(properties->Shape.Data)))
                    radius = std::max(0.1f, radius - DEFAULT_PLAYER_COMBAT_REACH);
                scan.Triggers.push_back({ areaTrigger, radius, harmfulSpellId });
            }
        }

        // 3) Creatures carrying a harmful periodic-trigger aura (a fire that is a creature rather than a
        //    dynamic object), and the creatures casting a front-arc spell right now. The visit reaches
        //    CONE_EXTRA_REACH farther so a front-arc caster whose arc reaches a bot past the search range is seen;
        //    every other creature hazard counts only within `range` of the centre.
        std::vector<Creature*> creatures;
        AnyCreatureCheck creatureCheck;
        Trinity::CreatureListSearcher creatureSearcher(centre, creatures, creatureCheck);
        Cell::VisitGridObjects(centre, creatureSearcher, range + BotHazard::CONE_EXTRA_REACH);

        for (Creature* creature : creatures)
        {
            if (!creature->IsAlive())
                continue;

            if (centre->GetExactDist2d(creature) > range)
            {
                float coneRadius = 0.0f;
                float halfAngle = 0.0f;
                if (BotHazard::GetUnitConeGeometry(creature, coneRadius, halfAngle))
                    PushCone(scan, creature, coneRadius, halfAngle);
                continue;
            }

            float radius = 0.0f;
            uint32 auraSpellId = 0;
            uint32 auraTriggerSpellId = 0;
            if (BotHazard::GetCreatureHazardRadius(creature, radius, &auraSpellId, &auraTriggerSpellId))
            {
                SharedCreatureHazard hazard{ creature, radius };
                hazard.AuraSpellId = auraSpellId;
                hazard.AuraTriggerSpellId = auraTriggerSpellId;
                scan.Creatures.push_back(hazard);
            }

            // A cast that ends in an area around the caster (a `bot_hazard_spell_area` cast row): a ground effect
            // centred on the caster for as long as the cast is in progress.
            if (!g_castAreas.empty())
                if (Spell const* const cast = creature->GetCurrentSpell(CURRENT_GENERIC_SPELL))
                    if (auto const row = g_castAreas.find(cast->GetSpellInfo()->Id); row != g_castAreas.end())
                    {
                        SharedCreatureHazard hazard{ creature, row->second.CountedRadius(BotHazard::GetAreaSpellRadius(row->second.AreaSpellId, creature)),
                            row->second.AreaSpellId, row->second.TriggerSpellId };
                        // The area's target search adds the target's combat reach to the radius, never the caster's.
                        hazard.FromCentre = true;
                        hazard.CastEndsAtMs = int64(GameTime::GetGameTimeMS()) + std::max(cast->GetTimer(), 1);
                        scan.Creatures.push_back(hazard);
                    }

            // A cast that ends in a line from the caster toward the cast's target (a `bot_hazard_spell_area` cast_line row):
            // a front shape along that bearing for as long as the cast is in progress.
            if (!g_lineAreas.empty())
                if (Spell const* const cast = creature->GetCurrentSpell(CURRENT_GENERIC_SPELL))
                    if (auto const row = g_lineAreas.find(cast->GetSpellInfo()->Id); row != g_lineAreas.end())
                    {
                        WorldObject const* const target = cast->m_targets.GetUnitTarget();
                        float const facing = target ? creature->GetAbsoluteAngle(target) : creature->GetOrientation();
                        bool const wedge = row->second.LineHalfAngle > 0.0f;
                        SharedCone cone{ creature, row->second.LineLength, wedge ? row->second.LineHalfAngle : 0.0f,
                            row->second.AreaSpellId, wedge ? 0.0f : row->second.LineHalfWidth, facing, row->second.TriggerSpellId };
                        // A line aimed at a unit lands on that unit wherever it stands when the cast ends: its target cannot
                        // leave it, and a target that runs drags the line across the others. The target holds its place.
                        if (!wedge && target)
                            cone.Exempt = target->GetGUID();
                        scan.Cones.push_back(cone);
                    }

            // A cast that ends in an area at each player's cast-start position (a `bot_hazard_spell_area` cast_spots
            // row): the positions are taken the first time a scan sees the cast and emitted below until it has landed.
            if (!g_spotAreas.empty())
                if (Spell const* const cast = creature->GetCurrentSpell(CURRENT_GENERIC_SPELL))
                    if (auto const row = g_spotAreas.find(cast->GetSpellInfo()->Id); row != g_spotAreas.end())
                        NoteSpotCast(creature, cast, row->second, GameTime::GetGameTimeMS());

            // A creature that strikes the nearest player within its reach (a `bot_hazard_creature_reach` row): a
            // ground effect of that radius centred on it (while it stands still, for a still_only row).
            if (!g_creatureReach.empty())
                if (auto const row = g_creatureReach.find(creature->GetEntry()); row != g_creatureReach.end())
                    if (!row->second.StillOnly || creature->movespline->Finalized())
                    {
                        SharedCreatureHazard hazard{ creature, row->second.Reach, 0, 0, row->second.Entry };
                        hazard.FromCentre = row->second.FromCentre;
                        hazard.Wanders = !row->second.StillOnly && !creature->GetVictim();
                        scan.Creatures.push_back(hazard);
                    }

            float coneRadius = 0.0f;
            float halfAngle = 0.0f;
            if (!BotHazard::GetUnitConeGeometry(creature, coneRadius, halfAngle))
                continue;

            PushCone(scan, creature, coneRadius, halfAngle);
        }

        // 4) The cast_spots snapshots of this map instance: each spot is a ground hazard of the area's radius at the
        //    point, from the cast's first sight until SPOT_LINGER_MS after the area struck (it lands after the cast).
        if (!g_spotAreas.empty())
        {
            int64 const now = GameTime::GetGameTimeMS();
            std::lock_guard<std::mutex> guard(g_spotLock);
            std::erase_if(g_spotCasts, [&](SpotCast& entry)
            {
                // Only a scan of its own map reads the caster.
                if (entry.MapId != centre->GetMapId() || entry.InstanceId != centre->GetInstanceId())
                    return now > entry.Timing.CastEndsAtMs + BotHazard::SPOT_FORGOTTEN_MS;
                Creature* const caster = ObjectAccessor::GetCreature(*centre, entry.Caster);
                Spell const* const cast = caster ? caster->GetCurrentSpell(CURRENT_GENERIC_SPELL) : nullptr;
                bool const casting = cast && cast->m_castId == entry.CastId;
                return !entry.Timing.See(casting, casting ? cast->GetTimer() : 0, now);
            });
            for (SpotCast const& entry : g_spotCasts)
            {
                if (entry.MapId != centre->GetMapId() || entry.InstanceId != centre->GetInstanceId())
                    continue;
                Creature* const caster = ObjectAccessor::GetCreature(*centre, entry.Caster);
                if (!caster)
                    continue;
                int64 const strikesAtMs = BotHazard::SpotsStrikeAtMs(entry.Timing.CastEndsAtMs, entry.Timing.FlightMs, now, entry.Timing.Delay.LateMs);
                int64 const strikesByMs = std::max(strikesAtMs, entry.Timing.Delay.LatestMs(entry.Timing.CastEndsAtMs + entry.Timing.FlightMs));
                for (SpotCast::Point const& point : entry.Points)
                    if (centre->GetExactDist2d(point.X, point.Y) <= range + entry.Radius)
                    {
                        SharedCreatureHazard hazard{ caster, entry.Radius, entry.AreaSpellId, entry.TriggerSpellId };
                        hazard.HasPoint = true;
                        hazard.X = point.X;
                        hazard.Y = point.Y;
                        hazard.Spot = point.Spot;
                        hazard.StrikesAtMs = strikesAtMs;
                        hazard.StrikesByMs = strikesAtMs == now + 1 ? strikesByMs : strikesAtMs;
                        scan.Creatures.push_back(hazard);
                    }
            }
        }

        // 5) The scripted impacts announced on this map instance: each is a ground hazard at its point until it lands.
        {
            int64 const now = GameTime::GetGameTimeMS();
            std::lock_guard<std::mutex> guard(g_spotLock);
            std::erase_if(g_pendingImpacts, [&](PendingImpact& entry)
            {
                // Only a scan of its own map sees that map's updates.
                if (entry.MapId != centre->GetMapId() || entry.InstanceId != centre->GetInstanceId())
                    return now > entry.LandsAtMs + BotHazard::SPOT_FORGOTTEN_MS;
                entry.Delay.See(now);
                return now > entry.EndsMs();
            });
            for (PendingImpact const& entry : g_pendingImpacts)
            {
                if (entry.MapId != centre->GetMapId() || entry.InstanceId != centre->GetInstanceId()
                    || centre->GetExactDist2d(entry.X, entry.Y) > range + entry.Radius)
                    continue;
                Creature* const caster = ObjectAccessor::GetCreature(*centre, entry.Caster);
                if (!caster)
                    continue;
                if (entry.HalfAngle > 0.0f || entry.HalfWidth > 0.0f)
                {
                    SharedCone cone{ caster, entry.Radius, entry.HalfAngle, entry.SpellId, entry.HalfWidth, entry.Facing, entry.SpellId };
                    cone.Exempt = entry.Exempt;
                    if (entry.Turn != 0.0f)
                    {
                        // A sweep shows the part of the circle still to be swept: from the beam's trailing edge now to the
                        // leading edge at its end.
                        float const progress = std::clamp(float(std::max<int64>(now - entry.SweepStartMs, 0)) * entry.SweepRate / 1000.0f,
                            0.0f, entry.SweepTotal);
                        cone.Turn = entry.Turn;
                        cone.SweepStart = entry.SweepStart;
                        cone.SweepRate = entry.SweepRate;
                        cone.SweepTotal = entry.SweepTotal;
                        cone.SweepBeamHalf = entry.SweepBeamHalf;
                        cone.SweepBeamHalfWidth = entry.SweepBeamHalfWidth;
                        cone.SweepProgress = progress;
                        cone.SweepStartsInMs = uint32(std::max<int64>(entry.SweepStartMs - now, 0));
                        cone.HalfAngle = (entry.SweepTotal - progress) * 0.5f + entry.SweepBeamHalf;
                        cone.Facing = Position::NormalizeOrientation(entry.SweepStart + entry.Turn * (entry.SweepTotal + progress) * 0.5f);
                    }
                    scan.Cones.push_back(cone);
                    continue;
                }
                SharedCreatureHazard hazard{ caster, entry.Radius, entry.SpellId, entry.SpellId };
                hazard.HasPoint = true;
                hazard.X = entry.X;
                hazard.Y = entry.Y;
                hazard.Spot = entry.Spot;
                hazard.Exempt = entry.Exempt;
                hazard.LandsAtMs = BotHazard::StrikeAtMs(entry.LandsAtMs, entry.EndsMs(), now);
                if (!hazard.LandsAtMs)
                    continue;
                hazard.StrikesAtMs = hazard.LandsAtMs;
                hazard.StrikesByMs = hazard.LandsAtMs == entry.LandsAtMs ? hazard.LandsAtMs : entry.EndsMs();
                hazard.HasToward = entry.HasToward;
                hazard.TowardX = entry.TowardX;
                hazard.TowardY = entry.TowardY;
                scan.Creatures.push_back(hazard);
            }
        }

        // 6) The circles members carry to spots of their own, where they drop them: no other member stands there as they land. A bearer whose circle
        // the place lane plans walks out of the others itself.
        if (Player const* const player = reference ? reference->ToPlayer() : nullptr; player && player->GetGroup() && player->GetMap()->IsDungeon())
            for (GroupReference const& member : player->GetGroup()->GetMembers())
            {
                Player const* const bearer = member.GetSource();
                if (!bearer || !bearer->IsAlive() || !bearer->IsInMap(player))
                    continue;
                float x = 0.0f, y = 0.0f;
                BotAI const* const ai = dynamic_cast<BotAI const*>(bearer->GetAI());
                if (!ai || !ai->GetCarriedSpot(x, y))
                    continue;
                for (BotHazard::CarriedArea const& area : BotHazard::CarriedAurasOf(bearer))
                {
                    Creature* const caster = area.Row->GatherEntry || area.Row->DropEdge ? ObjectAccessor::GetCreature(*player, area.Caster) : nullptr;
                    if (!caster || centre->GetExactDist2d(x, y) > range + area.Radius)
                        continue;
                    SharedCreatureHazard hazard{ caster, area.Radius, area.Row->AreaSpellId, area.Row->AreaSpellId };
                    hazard.HasPoint = true;
                    hazard.X = x;
                    hazard.Y = y;
                    hazard.Spot = uint32(bearer->GetGUID().GetCounter());
                    hazard.Exempt = bearer->GetGUID();
                    hazard.Carried = true;
                    hazard.LandsAtMs = hazard.StrikesAtMs = int64(GameTime::GetGameTimeMS()) + area.RemainingMs;
                    scan.Creatures.push_back(hazard);
                }
            }
    }

    /// Whether \a bot keeps its place beside another's carried circle: it has a circle and a spot of its own, or the pack follows it.
    bool StaysWithCarried(Player* bot)
    {
        return !BotHazard::CarriedAurasOf(bot).empty() || (sBotLfgMgr->IsPartyTank(bot) && !bot->getAttackers().empty());
    }

    /// The per-bot half: what the shared scan means for this bot, plus the ground auras on it.
    /// `range` > 0 keeps only what lies within it of the bot (the shared scan reaches farther).
    /// A trigger on a spline path still under way: its line of travel (toward the path's end), speed and the yards left.
    void SetMovingPath(AreaTrigger* trigger, BotHazard::Hazard& hazard)
    {
        if (!trigger->HasSplines() || !trigger->GetTimeToTarget())
            return;
        uint32 const elapsedMs = trigger->GetElapsedTimeForMovement();
        if (elapsedMs >= trigger->GetTimeToTarget())
            return;
        ::Movement::Spline<float> const& spline = trigger->GetSpline();
        G3D::Vector3 const& last = spline.getPoint(spline.last());
        Position const end = trigger->GetStationaryPosition().GetPositionWithOffset(Position(last.x, last.y, last.z));
        float const dx = end.GetPositionX() - trigger->GetPositionX();
        float const dy = end.GetPositionY() - trigger->GetPositionY();
        float const left = std::hypot(dx, dy);
        if (left < 0.5f)
            return;
        hazard.Moving = true;
        hazard.MoveDirX = dx / left;
        hazard.MoveDirY = dy / left;
        hazard.MoveSpeed = spline.length() * 1000.0f / float(trigger->GetTimeToTarget());
        hazard.MoveLeftYd = left;
    }

    /// A creature with a reach row that wanders: its line of travel to its spline's end, so a bot steps out of its way before
    /// it arrives. One with a victim comes for that victim wherever it stands.
    void SetWanderPath(WorldObject const* source, BotHazard::Hazard& hazard)
    {
        Creature const* const creature = source ? source->ToCreature() : nullptr;
        if (!creature || creature->GetVictim() || creature->movespline->Finalized())
            return;
        G3D::Vector3 const& end = creature->movespline->FinalDestination();
        BotHazard::TravelLine const line = BotHazard::TravelTo(creature->GetPositionX(), creature->GetPositionY(), end.x, end.y);
        if (!line.Moving)
            return;
        hazard.Moving = true;
        hazard.MoveDirX = line.DirX;
        hazard.MoveDirY = line.DirY;
        hazard.MoveLeftYd = line.LeftYd;
        hazard.MoveSpeed = creature->movespline->Velocity();
        hazard.AheadMs = BotHazard::MOVING_CREATURE_AHEAD_MS;
    }

    /// The creatures of \a scan within \a range that are a hazard for \a bot; \a castAreas: only those `BotHazard::IsCastArea` names.
    void AddCreatureHazards(Player* bot, SharedScan const& scan, float range, bool castAreas, std::vector<BotHazard::Hazard>& hazards)
    {
        auto near = [bot, range](WorldObject const* object) { return range <= 0.0f || bot->GetExactDist2d(object) <= range; };
        auto nearPoint = [bot, range](float x, float y) { return range <= 0.0f || bot->GetExactDist2d(x, y) <= range; };

        for (SharedCreatureHazard const& creature : scan.Creatures)
            if ((!castAreas || (creature.TriggerSpellId && !creature.HasPoint)) && (creature.HasPoint ? nearPoint(creature.X, creature.Y) : near(creature.Source)) && !creature.Source->IsFriendlyTo(bot)
                && creature.Exempt != bot->GetGUID() && !(creature.Carried && StaysWithCarried(bot)) && !BotHazard::PlayerSideCannotHurt(creature.Source, bot, nullptr))
            {
                BotHazard::Hazard hazard{ creature.Source, creature.Radius, false, 0.0f, 0.0f, creature.SpellId };
                hazard.TriggerSpellId = creature.TriggerSpellId;
                hazard.ReachEntry = creature.ReachEntry;
                hazard.AuraSpellId = creature.AuraSpellId;
                hazard.AuraTriggerSpellId = creature.AuraTriggerSpellId;
                hazard.HasPoint = creature.HasPoint;
                hazard.PointX = creature.X;
                hazard.PointY = creature.Y;
                hazard.Spot = creature.Spot;
                hazard.FromCentre = creature.FromCentre;
                hazard.LandsAtMs = creature.LandsAtMs;
                hazard.StrikesAtMs = creature.StrikesAtMs;
                hazard.StrikesByMs = std::max(creature.StrikesAtMs, creature.StrikesByMs);
                hazard.CastEndsAtMs = creature.CastEndsAtMs;
                hazard.HasToward = creature.HasToward;
                hazard.TowardX = creature.TowardX;
                hazard.TowardY = creature.TowardY;
                hazard.Wanders = creature.Wanders;
                if (hazard.Wanders)
                    SetWanderPath(creature.Source, hazard);
                hazards.push_back(hazard);
            }
    }

    /// `outsideTriggers` keeps a trigger the bot is not inside, flagged, as a shape to avoid.
    void ApplyToBot(Player* bot, SharedScan const& scan, float range, bool outsideTriggers, std::vector<BotHazard::Hazard>& hazards)
    {
        if (!bot)
            return;

        auto near = [bot, range](WorldObject const* object) { return range <= 0.0f || bot->GetExactDist2d(object) <= range; };

        for (BotHazard::Hazard const& hazard : scan.Objects)
            if (near(hazard.Source))
                hazards.push_back(hazard);

        // Asked at the first trigger in reach that would be a hazard.
        std::optional<AreaTrigger const*> fightArea;
        for (SharedTrigger const& trigger : scan.Triggers)
        {
            if (!near(trigger.Trigger))
                continue;

            // An area trigger attached to a unit (an aura's areatrigger) moves with it. Its bearer cannot step out
            // of it: no escape exists, so it is no hazard for the bearer. When the aura that made it is a
            // `bot_hazard_spell_area` aura row the bearer carries (`GetCarriedArea`), the bearer takes it away from
            // the others: for them it is a shape the escape spot stays out of, not a reason to move.
            Unit* const bearer = trigger.Trigger->HasAreaTriggerFlag(AreaTriggerFieldFlags::Attached) ? trigger.Trigger->GetTarget() : nullptr;
            if (bearer == bot)
                continue;
            bool inside = trigger.Trigger->GetInsideUnits().contains(bot->GetGUID());
            if (inside && bearer && bearer->IsPlayer())
                if (BotHazard::CarriedArea carried; BotHazard::GetCarriedArea(bearer->ToPlayer(), carried)
                    && carried.Row->TriggerSpellId == trigger.Trigger->GetSpellId())
                    inside = false;
            if (!inside && !outsideTriggers)
                continue;
            if (!fightArea)
                fightArea = BotHazard::GetFightArea(bot);
            if (trigger.Trigger == *fightArea)
                continue;

            BotHazard::Hazard hazard{ trigger.Trigger, trigger.Radius, false, 0.0f, 0.0f, trigger.SpellId };
            hazard.Inside = inside;
            if (!bearer)
                SetMovingPath(trigger.Trigger, hazard);
            hazards.push_back(hazard);
        }

        AddCreatureHazards(bot, scan, range, false, hazards);

        // A bearer that shelters keeps its place (`BotAI::UpdateHazardAvoidance`): those in its circle leave it, the tank keeps its pack where it is.
        if (Group const* const group = bot->GetGroup(); group && !group->isRaidGroup() && bot->GetMap()->IsDungeon() && !sBotLfgMgr->IsPartyTank(bot))
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                BotHazard::CarriedArea carried;
                if (!member || member == bot || !member->IsAlive() || !member->IsInMap(bot) || !near(member) || !CarriedByAura(member, carried)
                    || carried.Row->Centre != BotHazard::SpellAreaCentre::Bearer || carried.Row->GatherEntry || carried.Row->DropEdge
                    || !BotHazard::LeavesCircle(BotShelterOrders::Seeking(member), carried.RemainingMs, sBotRotationMgr->DispelDueMs(member, carried.Row->TriggerSpellId)))
                    continue;
                BotHazard::Hazard hazard{ member, carried.Radius, false, 0.0f, 0.0f, carried.Row->AreaSpellId };
                hazard.FromCentre = true;
                hazard.AuraSpellId = carried.Row->TriggerSpellId;
                hazard.AuraTriggerSpellId = carried.Row->AreaSpellId;
                hazard.Inside = bot->GetExactDist2d(member) <= carried.Radius + bot->GetCombatReach() + BotHazard::COMBAT_TRIGGER_MARGIN;
                hazards.push_back(hazard);
            }

        // A front arc the caster is *holding* on us: the spell is in flight (a 0 s cast has no window, a
        // cast time has), so the bot can still leave the arc before it lands. Collected whenever the bot is
        // within reach of the arc - not only while it is inside, so an escape already under way is not
        // mistaken for the arc ending. The arc's own reach is the test, not `range`: an arc reaches past it.
        for (SharedCone const& cone : scan.Cones)
        {
            if (cone.Caster->IsFriendlyTo(bot) || BotHazard::PlayerSideCannotHurt(cone.Caster, bot, nullptr) || (!cone.Exempt.IsEmpty() && cone.Exempt == bot->GetGUID()))
                continue;
            if (cone.Landed && cone.Landed->GetInsideUnits().contains(bot->GetGUID()))
                continue;
            if (bot->GetDistance(cone.Caster) > cone.Radius + BotHazard::MARGIN)
                continue;

            // A cast_line row's shape (a line or a wedge) runs toward the cast's target, not along the caster's facing.
            BotHazard::Hazard hazard{ cone.Caster, cone.Radius, true, cone.HalfAngle,
                cone.HalfWidth > 0.0f || cone.TriggerSpellId ? cone.Facing : cone.Caster->GetOrientation() };
            hazard.SpellId = cone.SpellId;
            hazard.HalfWidth = cone.HalfWidth;
            hazard.TriggerSpellId = cone.TriggerSpellId;
            hazard.Turn = cone.Turn;
            hazard.SweepStart = cone.SweepStart;
            hazard.SweepRate = cone.SweepRate;
            hazard.SweepTotal = cone.SweepTotal;
            hazard.SweepBeamHalf = cone.SweepBeamHalf;
            hazard.SweepBeamHalfWidth = cone.SweepBeamHalfWidth;
            hazard.SweepProgress = cone.SweepProgress;
            hazard.SweepStartsInMs = cone.SweepStartsInMs;
            hazards.push_back(hazard);
        }

        // A harmful ground aura already on us: flee its owner even if the scans did not classify it.
        for (AuraEffect* auraEffect : bot->GetAuraEffectsByType(SPELL_AURA_PERIODIC_DAMAGE))
        {
            Aura* aura = auraEffect->GetBase();
            if (aura->GetType() != DYNOBJ_AURA_TYPE)
                continue;

            if (DynamicObject* dynObject = aura->GetDynobjOwner())
                hazards.push_back({ dynObject, std::max(dynObject->GetRadius(), BotHazard::MIN_RADIUS), false, 0.0f, 0.0f,
                    dynObject->GetSpellId() });
        }
    }

    std::atomic<uint64> g_scansRun{ 0 };
    std::atomic<uint64> g_scansReused{ 0 };
    std::atomic<uint64> g_scansOwn{ 0 };

    /// One party's shared scan for one map instance and one world tick. Maps update on different threads, so
    /// the cache is per thread; an entry from an older tick is dropped before any lookup, with its pointers.
    struct ScanCacheEntry
    {
        uint32 MapId = 0;
        uint32 InstanceId = 0;
        ObjectGuid Group;
        int64 TickMs = 0;
        float CentreX = 0.0f;
        float CentreY = 0.0f;
        float Range = 0.0f;
        SharedScan Scan;
    };

    thread_local std::vector<ScanCacheEntry> t_scanCache;
}

std::vector<BotHazard::Hazard> BotHazard::Collect(Player* bot, float searchRange)
{
    std::vector<Hazard> hazards;
    SharedScan scan;
    ScanWorld(bot, bot, searchRange, scan);
    ApplyToBot(bot, scan, 0.0f, false, hazards);
    return hazards;
}

BotHazard::ScanStats BotHazard::GetScanStats()
{
    return { g_scansRun.load(), g_scansReused.load(), g_scansOwn.load() };
}

namespace
{
/// The scan round \a bot this tick, read by \a use with the range its answers are cut to: the party's one that covers it, else a new one.
template <class Use>
void WithSharedScan(Player* bot, float searchRange, Use&& use)
{
    Group const* const group = bot->GetGroup();
    Map const* const map = bot->GetMap();
    if (!group || !map)
    {
        SharedScan scan;
        ScanWorld(bot, bot, searchRange, scan);
        g_scansRun.fetch_add(1, std::memory_order_relaxed);
        use(scan, 0.0f);
        return;
    }

    int64 const now = GameTime::GetGameTimeMS();
    std::erase_if(t_scanCache, [now](ScanCacheEntry const& entry) { return entry.TickMs != now; });

    // A scan covers a member near its centre. A member too far from every scan of the tick makes one round itself, which its own
    // later questions and the members beside it read.
    ObjectGuid const groupGuid = group->GetGUID();
    float const reach = searchRange + BotHazard::SHARED_SCAN_SPREAD;
    bool scanned = false;
    for (ScanCacheEntry const& entry : t_scanCache)
    {
        if (entry.InstanceId != map->GetInstanceId() || entry.MapId != map->GetId() || entry.Group != groupGuid)
            continue;
        scanned = true;
        float const dx = bot->GetPositionX() - entry.CentreX;
        float const dy = bot->GetPositionY() - entry.CentreY;
        if (entry.Range < reach || dx * dx + dy * dy > BotHazard::SHARED_SCAN_SPREAD * BotHazard::SHARED_SCAN_SPREAD)
            continue;
        g_scansReused.fetch_add(1, std::memory_order_relaxed);
        use(entry.Scan, searchRange);
        return;
    }

    ScanCacheEntry fresh;
    fresh.MapId = map->GetId();
    fresh.InstanceId = map->GetInstanceId();
    fresh.Group = groupGuid;
    fresh.TickMs = now;
    fresh.CentreX = bot->GetPositionX();
    fresh.CentreY = bot->GetPositionY();
    fresh.Range = reach;
    ScanWorld(bot, bot, reach, fresh.Scan);
    g_scansRun.fetch_add(1, std::memory_order_relaxed);
    if (scanned)
        g_scansOwn.fetch_add(1, std::memory_order_relaxed);
    t_scanCache.push_back(std::move(fresh));
    use(t_scanCache.back().Scan, searchRange);
}
}

std::vector<BotHazard::Hazard> BotHazard::CollectShared(Player* bot, float searchRange)
{
    std::vector<Hazard> hazards;
    WithSharedScan(bot, searchRange, [&](SharedScan const& scan, float range) { ApplyToBot(bot, scan, range, true, hazards); });
    return hazards;
}

std::vector<BotHazard::Hazard> BotHazard::CollectCastAreas(Player* bot, float searchRange)
{
    std::vector<Hazard> hazards;
    WithSharedScan(bot, searchRange, [&](SharedScan const& scan, float range) { AddCreatureHazards(bot, scan, range, true, hazards); });
    return hazards;
}

bool BotHazard::Hazard::SameAs(ObjectGuid const& source, uint32 spot) const
{
    return Source && Source->GetGUID() == source && Spot == spot;
}

float BotHazard::Hazard::SourceReach() const
{
    Unit const* const unit = Source && !HasPoint && !FromCentre ? Source->ToUnit() : nullptr;
    return unit ? unit->GetCombatReach() : 0.0f;
}

void BotHazard::GetCentre(Hazard const& hazard, float& x, float& y)
{
    if (hazard.HasPoint || !hazard.Source)
    {
        x = hazard.PointX;
        y = hazard.PointY;
        return;
    }
    x = hazard.Source->GetPositionX();
    y = hazard.Source->GetPositionY();
}

BotHazard::EscapeShape BotHazard::ShapeOf(Player const* bot, Hazard const& hazard)
{
    BotHazard::EscapeShape shape;
    BotHazard::GetCentre(hazard, shape.X, shape.Y);
    // A front arc hits a target within its radius plus the target's own combat reach of the caster's centre
    // (`WorldObjectSpellConeTargetCheck` -> `WorldObject::IsInRange2d`): the caster's reach is not counted.
    shape.Radius = hazard.Radius + bot->GetCombatReach() + (hazard.Frontal ? 0.0f : hazard.SourceReach());
    shape.Frontal = hazard.Frontal;
    shape.HalfAngle = hazard.HalfAngle;
    shape.Facing = hazard.Facing;
    if (hazard.ReachEntry)
    {
        shape.Weight = BotHazard::REACH_SHAPE_WEIGHT;
        shape.Touch = true;
    }
    else if (IsStandingPool(hazard) && hazard.Source->IsAreaTrigger())
    {
        shape.Ground = hazard.Source->GetGUID();
        shape.GroundSpellId = hazard.SpellId;
    }
    // An area at a point strikes when it lands, a creature's cast area when the cast ends.
    if (int64 const strikesAtMs = StrikesSpot(hazard) ? hazard.StrikesAtMs : hazard.CastEndsAtMs)
        shape.StrikesInSec = float(std::max<int64>(strikesAtMs - int64(GameTime::GetGameTimeMS()), 0)) / 1000.0f;
    Player const* const bearer = hazard.AuraSpellId && hazard.Source ? hazard.Source->ToPlayer() : nullptr;
    if (Aura const* const aura = bearer ? bearer->GetAura(hazard.AuraSpellId) : nullptr)
        if (int32 const passMs = CarriedPassMs(aura->GetDuration() < 0 ? CARRIED_PASS_MS : aura->GetMaxDuration() - aura->GetDuration(), aura->GetDuration()); passMs >= 0)
            shape.PassesInSec = float(passMs) / 1000.0f;
    if (hazard.HalfWidth > 0.0f)
    {
        // A line hits a target whose body reaches into it: its half width and its length grow by the bot's reach.
        shape.HalfWidth = hazard.HalfWidth + bot->GetCombatReach();
        shape.Radius = hazard.Radius + bot->GetCombatReach();
    }
    else if (hazard.Moving)
    {
        // A moving effect covers the ground ahead of it: a line from just behind it to where it is in
        // MOVING_PATH_HORIZON_MS, as wide as it is, so no spot is chosen in its way.
        float const width = hazard.Radius + bot->GetCombatReach();
        float const ahead = std::min(hazard.MoveLeftYd, hazard.MoveSpeed * float(BotHazard::MOVING_PATH_HORIZON_MS) / 1000.0f);
        shape.X -= hazard.MoveDirX * width;
        shape.Y -= hazard.MoveDirY * width;
        shape.Frontal = true;
        shape.Facing = std::atan2(hazard.MoveDirY, hazard.MoveDirX);
        shape.HalfWidth = width;
        shape.Radius = ahead + 2.0f * width;
    }
    return shape;
}

float BotHazard::GetHazardDistance(Player* bot, Hazard const& hazard)
{
    if (hazard.HasPoint)
        return std::max(0.0f, bot->GetExactDist2d(hazard.PointX, hazard.PointY) - bot->GetCombatReach());
    if (hazard.FromCentre)
        return std::max(0.0f, bot->GetExactDist2d(hazard.Source) - bot->GetCombatReach());
    return bot->GetDistance(hazard.Source);
}

BotHazard::Hazard const* BotHazard::Worst(Player* bot, std::vector<Hazard> const& hazards, float margin, float& clearance)
{
    Hazard const* threat = nullptr;
    clearance = std::numeric_limits<float>::max();

    for (Hazard const& hazard : hazards)
    {
        if (!hazard.Source || !IsInsideHazard(bot, hazard))
            continue;

        // A front arc keeps its own reach (MARGIN) whatever tighter margin a ground effect gets.
        float const distance = GetHazardDistance(bot, hazard);
        if (distance > hazard.Radius + (hazard.Frontal ? std::max(margin, MARGIN) : margin)
            && !(hazard.AheadMs && InMovingPath(hazard, bot->GetPositionX(), bot->GetPositionY(), bot->GetCombatReach() + margin, hazard.AheadMs)))
            continue;

        float const thisClearance = distance - hazard.Radius;
        if (!threat || thisClearance < clearance)
        {
            threat = &hazard;
            clearance = thisClearance;
        }
    }

    return threat;
}

bool BotHazard::StillThreatens(Player* bot, Hazard const& hazard, float margin)
{
    if (!hazard.Source)
        return false;

    // A front arc is *away* from the bot because the bot stepped out of it;
    // the caster still holding the cast is what keeps the manoeuvre going.
    if (hazard.Frontal)
        return true;

    // A moving effect the bot stepped out of the front of reaches it again: the manoeuvre lasts while the bot is in its way.
    if (hazard.Moving)
        return InMovingPath(hazard, bot->GetPositionX(), bot->GetPositionY(), bot->GetCombatReach() + margin,
            hazard.AheadMs ? hazard.AheadMs + MOVING_CREATURE_KEEP_MS : MOVING_PATH_HORIZON_MS);

    return GetHazardDistance(bot, hazard) <= hazard.Radius + margin;
}

bool BotHazard::InMovingPath(Hazard const& hazard, float x, float y, float reach, uint32 horizonMs)
{
    if (!hazard.Moving || !hazard.Source)
        return false;
    float const dx = x - hazard.Source->GetPositionX();
    float const dy = y - hazard.Source->GetPositionY();
    return OnTravelLine({ true, hazard.MoveDirX, hazard.MoveDirY, hazard.MoveLeftYd }, hazard.MoveSpeed, dx, dy, hazard.Radius + reach, horizonMs);
}

std::vector<BotHazard::Hazard> BotHazard::WithoutStayers(std::vector<Hazard> hazards)
{
    std::erase_if(hazards, [](Hazard const& hazard) { return StaysAbout(hazard); });
    return hazards;
}

float BotHazard::WandererYards(WorldObject const* near, float x, float y, float rangeYd)
{
    float nearest = rangeYd;
    if (g_creatureReach.empty())
        return nearest;
    std::vector<Creature*> creatures;
    near->GetCreatureListWithOptionsInGrid(creatures, near->GetExactDist2d(x, y) + rangeYd, FindCreatureOptions());
    for (Creature const* const creature : creatures)
        if (auto const row = g_creatureReach.find(creature->GetEntry()); row != g_creatureReach.end() && !row->second.StillOnly
            && creature->IsAlive() && !creature->GetVictim())
            nearest = std::min(nearest, creature->GetExactDist2d(x, y));
    return nearest;
}

bool BotHazard::WalkMeetsWanderer(Player const* bot, std::vector<Hazard> const& hazards, float x, float y, WorldObject const* except, float speed)
{
    for (Hazard const& hazard : hazards)
        if (hazard.Wanders && hazard.Source && hazard.Source != except
            && WalkMeets({ hazard.Moving, hazard.MoveDirX, hazard.MoveDirY, hazard.MoveLeftYd }, hazard.MoveSpeed,
                hazard.Source->GetPositionX(), hazard.Source->GetPositionY(), bot->GetPositionX(), bot->GetPositionY(), x, y,
                speed > 0.0f ? speed : bot->GetSpeed(MOVE_RUN), hazard.Radius + bot->GetCombatReach() + COMBAT_TRIGGER_MARGIN))
            return true;
    int64 const now = int64(GameTime::GetGameTimeMS());
    for (Hazard const& hazard : hazards)
        if (hazard.StrikesAtMs > now && hazard.HasPoint && !hazard.HasToward && !hazard.Frontal && hazard.HalfWidth <= 0.0f
            && WalkMeetsLateImpact(hazard.PointX, hazard.PointY, hazard.Radius + bot->GetCombatReach(), float(hazard.StrikesAtMs - now) / 1000.0f,
                float(hazard.StrikesByMs - now) / 1000.0f,
                bot->GetPositionX(), bot->GetPositionY(), x, y, speed > 0.0f ? speed : bot->GetSpeed(MOVE_RUN)))
            return true;
    return false;
}

bool BotHazard::WalkMeetsImpact(float centreX, float centreY, float radius, float landsInSec, float fromX, float fromY, float toX, float toY, float speed)
{
    // A bot inside it is held to no more than not going deeper: every way out starts there.
    constexpr float DeeperYd = 0.5f;
    float const walkYd = std::hypot(toX - fromX, toY - fromY);
    float const share = walkYd > 0.01f ? std::min(1.0f, speed * landsInSec / walkYd) : 1.0f;
    float const atLanding = std::hypot(fromX + (toX - fromX) * share - centreX, fromY + (toY - fromY) * share - centreY);
    return atLanding < radius && atLanding < std::hypot(fromX - centreX, fromY - centreY) - DeeperYd;
}

bool BotHazard::WalkMeetsLateImpact(float centreX, float centreY, float radius, float landsInSec, float latestSec, float fromX, float fromY, float toX, float toY,
    float speed)
{
    constexpr float StepSec = 0.1f;
    if (std::hypot(fromX - centreX, fromY - centreY) >= radius)
    {
        float const walkYd = std::hypot(toX - fromX, toY - fromY);
        float const lastSec = std::max(landsInSec, latestSec);
        for (float sec = std::max(0.0f, landsInSec - STRIKE_LAST_SEC);; sec += StepSec)
        {
            float const at = std::min(sec, lastSec);
            float const share = walkYd > 0.01f ? std::min(1.0f, speed * at / walkYd) : 1.0f;
            if (std::hypot(fromX + (toX - fromX) * share - centreX, fromY + (toY - fromY) * share - centreY) < radius)
                return true;
            if (at >= lastSec)
                return false;
        }
    }
    for (float sec = landsInSec; sec < latestSec; sec += StepSec)
        if (WalkMeetsImpact(centreX, centreY, radius, sec, fromX, fromY, toX, toY, speed))
            return true;
    return WalkMeetsImpact(centreX, centreY, radius, std::max(landsInSec, latestSec), fromX, fromY, toX, toY, speed);
}

bool BotHazard::OutWhenItLands(EscapeShape const& shape, float fromX, float fromY, float toX, float toY, float speed)
{
    if (shape.StrikesInSec < 0.0f)
        return true;
    float const walkYd = std::hypot(toX - fromX, toY - fromY);
    float const share = walkYd > 0.01f ? std::min(1.0f, speed * shape.StrikesInSec / walkYd) : 1.0f;
    return std::hypot(fromX + (toX - fromX) * share - shape.X, fromY + (toY - fromY) * share - shape.Y) > shape.Radius;
}

bool BotHazard::WalksOutOfStrike(EscapeShape shape, float fromX, float fromY, float toX, float toY, float speed)
{
    if (shape.StrikesInSec < 0.0f)
        return true;
    shape.StrikesInSec = std::max(0.0f, shape.StrikesInSec - STRIKE_EARLY_SEC);
    return std::hypot(toX - shape.X, toY - shape.Y) > shape.Radius && OutWhenItLands(shape, fromX, fromY, toX, toY, speed);
}

bool BotHazard::StepMeetsStrike(Player* bot, float x, float y)
{
    if (!bot->IsInCombat() || !bot->GetMap()->IsDungeon())
        return false;
    std::vector<Hazard> strikes = CollectShared(bot, SEARCH_RANGE);
    int64 const nowMs = int64(GameTime::GetGameTimeMS());
    for (Hazard& hazard : strikes)
        // A creature's cast area strikes as its cast ends. While there is time to walk in, strike and leave again it stops no walk.
        if (IsCastArea(hazard) && hazard.CastEndsAtMs && hazard.CastEndsAtMs - nowMs <= CAST_AREA_NEAR_MS)
        {
            GetCentre(hazard, hazard.PointX, hazard.PointY);
            hazard.Radius += hazard.SourceReach();
            hazard.HasPoint = true;
            hazard.StrikesAtMs = hazard.StrikesByMs = hazard.CastEndsAtMs;
        }
    std::erase_if(strikes, [](Hazard const& hazard) { return !hazard.StrikesAtMs || hazard.Wanders; });
    return !strikes.empty() && WalkMeetsWanderer(bot, strikes, x, y);
}

bool BotHazard::PathMeetsImpact(float centreX, float centreY, float radius, float landsInSec, std::vector<std::pair<float, float>> const& path, float speed)
{
    if (path.empty())
        return false;
    constexpr float DeeperYd = 0.5f;
    float left = std::max(0.0f, speed * landsInSec);
    std::pair<float, float> at = path.front();
    for (std::size_t i = 1; i < path.size() && left > 0.0f; ++i)
    {
        float const stepYd = std::hypot(path[i].first - at.first, path[i].second - at.second);
        float const share = stepYd > left ? left / stepYd : 1.0f;
        at.first += (path[i].first - at.first) * share;
        at.second += (path[i].second - at.second) * share;
        left -= stepYd;
    }
    float const atLanding = std::hypot(at.first - centreX, at.second - centreY);
    return atLanding < radius && atLanding < std::hypot(path.front().first - centreX, path.front().second - centreY) - DeeperYd;
}

namespace
{
    // An announced landing time is read a world update early or late.
    constexpr float STRIKE_TIME_SLACK_SEC = 0.3f;

    /// The point \a yards along \a path, its end when it is shorter.
    std::pair<float, float> PointAlong(std::vector<std::pair<float, float>> const& path, float yards)
    {
        for (std::size_t i = 1; i < path.size(); ++i)
        {
            float const stepYd = std::hypot(path[i].first - path[i - 1].first, path[i].second - path[i - 1].second);
            if (stepYd >= yards && stepYd > 0.0f)
                return { path[i - 1].first + (path[i].first - path[i - 1].first) * yards / stepYd,
                    path[i - 1].second + (path[i].second - path[i - 1].second) * yards / stepYd };
            yards -= stepYd;
        }
        return path.back();
    }

    bool PathMeetsStrikeAt(Player* bot, std::vector<std::pair<float, float>> const& path, float speed, float leadSec = 0.0f)
    {
        if (!bot->IsInCombat() || !bot->GetMap()->IsDungeon())
            return false;
        int64 const now = int64(GameTime::GetGameTimeMS());
        for (BotHazard::Hazard const& hazard : BotHazard::CollectShared(bot, BotHazard::SEARCH_RANGE))
        {
            if (hazard.StrikesAtMs <= now || !hazard.HasPoint || hazard.HasToward || hazard.Frontal || hazard.HalfWidth > 0.0f)
                continue;
            float const latestSec = float(hazard.StrikesByMs - now) / 1000.0f + STRIKE_TIME_SLACK_SEC;
            float const landsSec = float(hazard.StrikesAtMs - now) / 1000.0f;
            for (float sec = leadSec > 0.0f ? std::max(0.0f, landsSec - leadSec) : landsSec + STRIKE_TIME_SLACK_SEC; sec <= latestSec + 0.01f; sec += 0.1f)
                if (BotHazard::PathMeetsImpact(hazard.PointX, hazard.PointY, hazard.Radius + bot->GetCombatReach() + BotHazard::COMBAT_TRIGGER_MARGIN,
                        sec, path, speed))
                    return true;
        }
        return false;
    }
}

bool BotHazard::WaitsForStrike(float centreX, float centreY, float radius, float landsInSec, std::vector<std::pair<float, float>> const& path, float speed)
{
    if (path.size() < 2 || std::hypot(path.front().first - centreX, path.front().second - centreY) <= radius)
        return false;
    auto const inside = [&](float sec)
    {
        std::pair<float, float> const at = PointAlong(path, std::max(0.0f, sec) * speed);
        return std::hypot(at.first - centreX, at.second - centreY) <= radius;
    };
    return inside(STRIKE_HOLD_NEAR_SEC)
        && (landsInSec <= STRIKE_LAST_SEC || inside(landsInSec - STRIKE_TIME_SLACK_SEC) || inside(landsInSec) || inside(landsInSec + STRIKE_TIME_SLACK_SEC));
}

BotHazard::Hazard const* BotHazard::StrikeAhead(Player* bot, std::vector<Hazard> const& hazards)
{
    int64 const now = int64(GameTime::GetGameTimeMS());
    auto const strikes = [now](Hazard const& hazard)
        { return hazard.StrikesAtMs > now && hazard.HasPoint && !hazard.HasToward && !hazard.Frontal && hazard.HalfWidth <= 0.0f; };
    Movement::MoveSpline const* const spline = bot->movespline.get();
    if (std::none_of(hazards.begin(), hazards.end(), strikes) || !bot->IsSplineEnabled() || !spline->Initialized() || spline->Finalized()
        || bot->GetMotionMaster()->GetCurrentMovementGeneratorType() == EFFECT_MOTION_TYPE)
        return nullptr;
    std::vector<std::pair<float, float>> path{ { bot->GetPositionX(), bot->GetPositionY() } };
    auto const& points = spline->_Spline();
    for (int32 i = std::max(spline->_currentSplineIdx() + 1, points.first()); i <= points.last(); ++i)
        path.emplace_back(points.getPoint(i).x, points.getPoint(i).y);
    // A walk of short legs goes on from the end of this one.
    G3D::Vector3 const end = spline->FinalDestination();
    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (BotSteer::GetWalkTarget(bot->GetGUID(), end, x, y, z))
        path.emplace_back(x, y);
    for (Hazard const& hazard : hazards)
        if (strikes(hazard) && (WaitsForStrike(hazard.PointX, hazard.PointY, hazard.Radius + bot->GetCombatReach() + COMBAT_TRIGGER_MARGIN,
            float(hazard.StrikesAtMs - now) / 1000.0f, path, bot->GetSpeed(MOVE_RUN))
            || (hazard.StrikesByMs > hazard.StrikesAtMs && WaitsForStrike(hazard.PointX, hazard.PointY,
                hazard.Radius + bot->GetCombatReach() + COMBAT_TRIGGER_MARGIN, STRIKE_HOLD_NEAR_SEC, path, bot->GetSpeed(MOVE_RUN)))))
            return &hazard;
    return nullptr;
}

bool BotHazard::PathMeetsStrike(Player* bot, std::vector<std::pair<float, float>> const& path, float leadSec)
{
    return PathMeetsStrikeAt(bot, path, bot->GetSpeed(MOVE_RUN), leadSec);
}

bool BotHazard::ChargeLeavesInTime(std::vector<EscapeShape> const& shapes, ChargeWay const& way)
{
    constexpr uint32 Angles = 48;
    float const chargeSec = std::hypot(way.LandX - way.FromX, way.LandY - way.FromY) / std::max(way.ChargeSpeed, 1.0f);
    float const landedYd = std::hypot(way.LandX - way.VictimX, way.LandY - way.VictimY);
    for (float const rangeYd : { std::min(landedYd, way.VictimReachYd), way.VictimReachYd })
        for (uint32 i = 0; i < Angles; ++i)
        {
            float const angle = float(i) * 2.0f * float(M_PI) / float(Angles);
            float const x = way.VictimX + std::cos(angle) * rangeYd;
            float const y = way.VictimY + std::sin(angle) * rangeYd;
            float const walkYd = std::hypot(x - way.LandX, y - way.LandY);
            float const outSec = chargeSec + (walkYd + way.ExtraWalkYd) / std::max(way.RunSpeed, 1.0f) + BotTurn::LengthSec();
            if (std::none_of(shapes.begin(), shapes.end(), [&](EscapeShape const& shape)
                {
                    if (shape.Frontal || shape.HalfWidth > 0.0f)
                        return false;
                    if (std::hypot(x - shape.X, y - shape.Y) <= shape.Radius + COMBAT_SPOT_CLEARANCE)
                        return true;
                    if (shape.StrikesInSec < 0.0f || outSec <= shape.StrikesInSec)
                        return false;
                    // It strikes while the bot is on its way: that way must not pass through it.
                    float const share = walkYd > 0.01f ? std::clamp(((shape.X - way.LandX) * (x - way.LandX) + (shape.Y - way.LandY) * (y - way.LandY))
                        / (walkYd * walkYd), 0.0f, 1.0f) : 0.0f;
                    return std::hypot(way.LandX + (x - way.LandX) * share - shape.X, way.LandY + (y - way.LandY) * share - shape.Y)
                        <= shape.Radius + COMBAT_TRIGGER_MARGIN;
                }))
                return true;
        }
    return false;
}

bool BotHazard::ChargeMeetsStrike(Player* bot, float x, float y, Unit const* victim)
{
    constexpr float ChargeSpeedYd = 25.0f;
    // The spots the bot may walk out to lie this far inside its melee reach, so it still hits from them.
    constexpr float ReachSlackYd = 0.5f;
    if (!PathMeetsStrikeAt(bot, { { bot->GetPositionX(), bot->GetPositionY() }, { x, y } }, ChargeSpeedYd))
        return false;
    if (!victim || bot->IsWithinMeleeRange(victim))
        return true;
    std::vector<EscapeShape> shapes;
    for (Hazard const& hazard : CollectShared(bot, SEARCH_RANGE))
        if (!hazard.Moving)
        {
            shapes.push_back(ShapeOf(bot, hazard));
            if (hazard.HasPoint && hazard.StrikesAtMs)
                shapes.back().StrikesInSec = float(std::max<int64>(hazard.StrikesAtMs - int64(GameTime::GetGameTimeMS()), 0)) / 1000.0f;
        }
    return !ChargeLeavesInTime(shapes, { bot->GetPositionX(), bot->GetPositionY(), x, y, ChargeSpeedYd, bot->GetSpeed(MOVE_RUN),
        victim->GetPositionX(), victim->GetPositionY(), bot->GetMeleeRange(victim) - ReachSlackYd, bot->GetCombatReach() });
}

bool BotHazard::MoveEndsAtSpot(bool hasEnd, float endX, float endY, float spotX, float spotY, float arrivedYd)
{
    return !hasEnd || std::hypot(endX - spotX, endY - spotY) < arrivedYd;
}

std::vector<BotHazard::Hazard> BotHazard::WithoutStrikes(std::vector<Hazard> hazards)
{
    std::erase_if(hazards, [](Hazard const& hazard) { return !hazard.Wanders && hazard.HasPoint && hazard.StrikesAtMs; });
    return hazards;
}

bool BotHazard::ChargeMeetsWanderer(Player* bot, float x, float y, WorldObject const* except)
{
    constexpr float ChargeSpeedYd = 25.0f;
    if (!bot->IsInCombat())
        return false;
    std::vector<Hazard> const hazards = CollectShared(bot, SEARCH_RANGE);
    return WalkMeetsWanderer(bot, except ? WithoutStrikes(hazards) : hazards, x, y, except, ChargeSpeedYd);
}

bool BotHazard::WayMeetsTouch(std::vector<EscapeShape> const& shapes, float fromX, float fromY, float toX, float toY)
{
    constexpr float DeeperYd = 0.1f;
    float const sx = toX - fromX;
    float const sy = toY - fromY;
    float const lengthSq = sx * sx + sy * sy;
    return std::any_of(shapes.begin(), shapes.end(), [&](EscapeShape const& shape)
    {
        if (!shape.Touch || shape.Frontal || shape.HalfWidth > 0.0f)
            return false;
        float const share = lengthSq > 0.0f ? std::clamp(((shape.X - fromX) * sx + (shape.Y - fromY) * sy) / lengthSq, 0.0f, 1.0f) : 0.0f;
        float const nearestYd = std::hypot(fromX + share * sx - shape.X, fromY + share * sy - shape.Y);
        return nearestYd < shape.Radius + TOUCH_PASS_YD && nearestYd < std::hypot(fromX - shape.X, fromY - shape.Y) - DeeperYd;
    });
}

bool BotHazard::ChargeMeetsTouch(Player* bot, float x, float y, WorldObject const* except)
{
    if (!bot->IsInCombat())
        return false;
    std::vector<EscapeShape> touches;
    for (Hazard const& hazard : CollectShared(bot, SEARCH_RANGE))
        if (hazard.ReachEntry && !hazard.Moving && !hazard.Frontal && hazard.Source != except)
            touches.push_back(ShapeOf(bot, hazard));
    return WayMeetsTouch(touches, bot->GetPositionX(), bot->GetPositionY(), x, y);
}

bool BotHazard::IsCastArea(Hazard const& hazard)
{
    return hazard.TriggerSpellId && !hazard.Frontal && !hazard.HasPoint && hazard.Source && hazard.Source->ToCreature();
}

bool BotHazard::LandsInCastArea(Player* bot, float x, float y)
{
    if (!bot->IsInCombat())
        return false;
    for (Hazard const& hazard : CollectShared(bot, SEARCH_RANGE))
    {
        if (!IsCastArea(hazard))
            continue;
        float centreX = 0.0f;
        float centreY = 0.0f;
        GetCentre(hazard, centreX, centreY);
        if (std::hypot(x - centreX, y - centreY) < hazard.Radius + bot->GetCombatReach() + hazard.SourceReach() + COMBAT_TRIGGER_MARGIN)
            return true;
    }
    return false;
}

bool BotHazard::LandsInReach(Player* bot, float x, float y, WorldObject const* target)
{
    if (!bot->IsInCombat())
        return false;
    for (Hazard const& hazard : CollectShared(bot, SEARCH_RANGE))
    {
        if (!hazard.ReachEntry || hazard.Frontal || hazard.Source == target)
            continue;
        float centreX = 0.0f;
        float centreY = 0.0f;
        GetCentre(hazard, centreX, centreY);
        if (InReachOf(std::hypot(x - centreX, y - centreY), hazard.Radius, bot->GetCombatReach() + hazard.SourceReach()))
            return true;
    }
    return false;
}

bool BotHazard::GetEscapePoint(Player* bot, Hazard const& hazard, float margin, float buffer, float& x, float& y)
{
    if (!hazard.Source)
        return false;

    float sourceX = 0.0f;
    float sourceY = 0.0f;
    GetCentre(hazard, sourceX, sourceY);
    float dx = bot->GetPositionX() - sourceX;
    float dy = bot->GetPositionY() - sourceY;
    float distance = std::sqrt(dx * dx + dy * dy);

    // A front arc: walk square to the arc's near side edge and just past it. Staying inside the radius is safe -
    // only the angle is dangerous - so this repositions beside the caster, nearer to it, instead of
    // kiting out of the fight.
    // A line: step sideways out of it, to the nearer side, CONE_MIN_DISTANCE past its edge.
    if (hazard.Frontal && hazard.HalfWidth > 0.0f)
    {
        float const across = -dx * std::sin(hazard.Facing) + dy * std::cos(hazard.Facing);
        float const side = across >= 0.0f ? 1.0f : -1.0f;
        float const step = hazard.HalfWidth - std::fabs(across) + margin + buffer;
        x = bot->GetPositionX() - std::sin(hazard.Facing) * side * step;
        y = bot->GetPositionY() + std::cos(hazard.Facing) * side * step;
        return true;
    }

    if (hazard.Frontal)
    {
        if (distance < 0.5f)
        {
            dx = std::cos(hazard.Facing);
            dy = std::sin(hazard.Facing);
            distance = 1.0f;
        }

        float const delta = BotAngles::WrapPi(std::atan2(dy, dx) - hazard.Facing);

        float const side = delta >= 0.0f ? 1.0f : -1.0f;
        float const edge = hazard.Facing + side * hazard.HalfAngle;
        ConeExit const exit = NearestConeExit(distance, std::fabs(delta), hazard.HalfAngle, margin + 1.0f);

        x = sourceX + std::cos(edge) * exit.Along - std::sin(edge) * side * exit.Across;
        y = sourceY + std::sin(edge) * exit.Along + std::cos(edge) * side * exit.Across;
        return true;
    }

    // A moving effect: step sideways off its line of travel, to the side the bot is on; straight away from its
    // centre is along its travel when the bot is ahead of it, and it reaches that spot again.
    if (hazard.Moving)
    {
        float const across = -dx * hazard.MoveDirY + dy * hazard.MoveDirX;
        float const side = across >= 0.0f ? 1.0f : -1.0f;
        float const step = hazard.Radius + bot->GetCombatReach() - std::fabs(across) + margin + buffer;
        x = bot->GetPositionX() - hazard.MoveDirY * side * step;
        y = bot->GetPositionY() + hazard.MoveDirX * side * step;
        return true;
    }

    // A ground effect: run directly away from its centre.
    float const safeDistance = hazard.Radius + margin + buffer;
    if (distance < 0.5f)
    {
        // Standing on the centre: keep walking the way the bot is facing.
        float const facing = bot->GetOrientation();
        dx = std::cos(facing);
        dy = std::sin(facing);
        distance = 1.0f;
    }

    x = sourceX + dx / distance * safeDistance;
    y = sourceY + dy / distance * safeDistance;
    return true;
}

char const* BotHazard::GetEscapeKindName(EscapeKind kind)
{
    switch (kind)
    {
        case EscapeKind::Straight: return "straight";
        case EscapeKind::Cone: return "cone";
        case EscapeKind::Ring: return "ring";
        case EscapeKind::Shelter: return "shelter";
        case EscapeKind::Ordered: return "ordered";
        default: break;
    }
    return "refused";
}

namespace
{
    /// Whether a point (dx, dy) from a front arc's caster, `distance` yards away, lies inside the arc grown by
    /// `clearance`: within the arc's radius plus the clearance, and inside the caster's own body, inside the arc's
    /// angle, or within `clearance` yards of the arc's straight edge measured across it. A spot on the edge itself
    /// is inside, so a bot that arrives a little short of its spot is not left in the arc.
    bool InsideFrontArcShape(BotHazard::EscapeShape const& shape, float dx, float dy, float distance, float clearance)
    {
        if (shape.HalfWidth > 0.0f)
        {
            float const along = dx * std::cos(shape.Facing) + dy * std::sin(shape.Facing);
            float const across = -dx * std::sin(shape.Facing) + dy * std::cos(shape.Facing);
            return along >= -clearance && along <= shape.Radius + clearance && std::fabs(across) <= shape.HalfWidth + clearance;
        }
        if (distance > shape.Radius + clearance)
            return false;
        if (distance < BotHazard::CONE_MIN_DISTANCE)
            return true;
        float const off = std::fabs(BotAngles::WrapPi(std::atan2(dy, dx) - shape.Facing)) - shape.HalfAngle;
        if (off <= 0.0f)
            return true;
        return off < float(M_PI / 2.0) && distance * std::sin(off) <= clearance;
    }
}

bool BotHazard::IsEscapeSpotSafe(EscapeQuery const& query, float x, float y)
{
    if (query.HasArena && std::hypot(x - query.ArenaX, y - query.ArenaY) > query.ArenaRadius)
        return false;
    if (query.HasVictim && std::hypot(x - query.VictimX, y - query.VictimY) > query.HoldLimit)
        return false;

    for (EscapeShape const& shape : query.Shapes)
    {
        float const dx = x - shape.X;
        float const dy = y - shape.Y;
        float const distance = std::sqrt(dx * dx + dy * dy);

        if (!shape.Frontal)
        {
            if (distance <= shape.Radius + ClearanceOf(query, shape))
                return false;
            continue;
        }

        // A front arc is dangerous only inside its radius and its angle (each grown by the clearance); the
        // caster's own body counts whatever the bearing.
        if (InsideFrontArcShape(shape, dx, dy, distance, query.Clearance))
            return false;
    }

    return true;
}

namespace
{
    /// Whether (x, y) lies in the arc round the victim the posture of `query` keeps the bot in.
    bool InPreferArc(BotHazard::EscapeQuery const& query, float x, float y)
    {
        return !query.HasVictim || !query.HasPreferArc
            || std::fabs(BotAngles::WrapPi(std::atan2(y - query.VictimY, x - query.VictimX) - query.PreferBearing)) <= query.PreferHalfArc;
    }

    /// Whether (x, y) lies in the area the bot's fight is held in and in its band round the victim.
    bool InPreferBand(BotHazard::EscapeQuery const& query, float x, float y)
    {
        if (query.HasPreferDisk && std::hypot(x - query.PreferDiskX, y - query.PreferDiskY) > query.PreferDiskRadius)
            return false;
        return !query.HasVictim || query.PreferMin <= 0.0f || std::hypot(x - query.VictimX, y - query.VictimY) >= query.PreferMin;
    }
}

bool BotHazard::KeepsEscapePosture(EscapeQuery const& query, float x, float y)
{
    return InPreferBand(query, x, y) && InPreferArc(query, x, y);
}

float BotHazard::ScoreSpotDepth(EscapeQuery const& query, float x, float y)
{
    float inside = 0.0f;
    float depth = 0.0f;
    for (EscapeShape const& shape : query.Shapes)
    {
        float const dx = x - shape.X;
        float const dy = y - shape.Y;
        float const distance = std::sqrt(dx * dx + dy * dy);
        if (!shape.Frontal)
        {
            float const edge = shape.Radius + query.Clearance;
            if (distance <= edge)
            {
                inside += shape.Weight;
                depth += (edge - distance) * shape.Weight;
            }
            continue;
        }
        if (InsideFrontArcShape(shape, dx, dy, distance, query.Clearance))
        {
            inside += shape.Weight;
            depth += (shape.Radius + query.Clearance - distance) * shape.Weight;
        }
    }
    return inside * 1000.0f + depth;
}

std::vector<BotHazard::EscapeSpot> BotHazard::ChooseLeastBadSpots(EscapeQuery const& query, float currentScore, uint32& candidates,
    std::vector<float>* scores)
{
    std::vector<std::pair<std::pair<float, float>, EscapeSpot>> ranked;   // ((depth, travel), spot)
    candidates = 0;
    auto consider = [&](float x, float y)
    {
        ++candidates;
        if (query.HasArena && std::hypot(x - query.ArenaX, y - query.ArenaY) > query.ArenaRadius)
            return;
        if (query.HasVictim && std::hypot(x - query.VictimX, y - query.VictimY) > query.HoldLimit)
            return;
        float const score = ScoreSpotDepth(query, x, y);
        if (score > currentScore - LEAST_BAD_GAIN)
            return;
        EscapeSpot spot;
        spot.X = x;
        spot.Y = y;
        spot.Kind = EscapeKind::Ring;
        spot.Travel = std::hypot(x - query.BotX, y - query.BotY);
        spot.VictimYd = query.HasVictim ? std::hypot(x - query.VictimX, y - query.VictimY) : 0.0f;
        spot.KeepsPosture = KeepsEscapePosture(query, x, y);
        ranked.push_back({ { score, spot.Travel }, spot });
    };

    for (float const radius : { 3.0f, 6.0f, 9.0f, 12.0f, 15.0f, 18.0f, 21.0f, 24.0f, 27.0f, 30.0f })
        for (uint32 i = 0; i < RING_ANGLES; ++i)
        {
            float const angle = float(2.0 * M_PI) * float(i) / float(RING_ANGLES);
            consider(query.BotX + std::cos(angle) * radius, query.BotY + std::sin(angle) * radius);
        }
    if (query.HasVictim)
        for (float const fraction : { 0.98f, 0.8f, 0.6f, 0.4f, 0.2f })
            for (uint32 i = 0; i < RING_ANGLES; ++i)
            {
                float const angle = float(2.0 * M_PI) * float(i) / float(RING_ANGLES);
                consider(query.VictimX + std::cos(angle) * query.HoldLimit * fraction, query.VictimY + std::sin(angle) * query.HoldLimit * fraction);
            }

    // Least deep first; a spot within a yard of depth of the best ranks by its travel.
    std::stable_sort(ranked.begin(), ranked.end(), [](auto const& left, auto const& right)
    {
        float const l = std::floor(left.first.first), r = std::floor(right.first.first);
        return l != r ? l < r : left.first.second < right.first.second;
    });
    std::vector<EscapeSpot> spots;
    for (auto const& entry : ranked)
    {
        spots.push_back(entry.second);
        if (scores)
            scores->push_back(entry.first.first);
    }
    return spots;
}

void BotHazard::PreferClearWays(std::vector<EscapeSpot>& spots, std::vector<float>& scores, std::function<bool(EscapeSpot const&)> const& clearWay)
{
    std::vector<EscapeSpot> ordered;
    std::vector<float> orderedScores;
    for (bool const clear : { true, false })
        for (std::size_t i = 0; i < spots.size(); ++i)
            if (clearWay(spots[i]) == clear)
            {
                ordered.push_back(spots[i]);
                orderedScores.push_back(scores[i]);
            }
    spots = std::move(ordered);
    scores = std::move(orderedScores);
}

BotHazard::GroundTicks BotHazard::TicksOf(Player* bot, AreaTrigger const* ground, uint32 spellId)
{
    GroundTicks ticks;
    if (!ground)
        return ticks;
    std::optional<GroundTick> const told = NextGroundTick(bot, ground);
    ticks.SpellId = told ? told->SpellId : spellId;
    SpellInfo const* const info = sSpellMgr->GetSpellInfo(ticks.SpellId, bot->GetMap()->GetDifficultyID());
    if (!info || info->HasEffect(SPELL_EFFECT_SCHOOL_DAMAGE) || info->HasEffect(SPELL_EFFECT_HEALTH_LEECH))
        return ticks;
    for (SpellEffectInfo const& effect : info->GetEffects())
        if (effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE) && effect.ApplyAuraPeriod)
            ticks.PeriodMs = effect.ApplyAuraPeriod;
    ticks.FirstMs = info->HasAttribute(SPELL_ATTR5_EXTRA_INITIAL_PERIOD) ? 0 : ticks.PeriodMs;
    // Ground that has not begun to hurt begins its first period then.
    ticks.ArmsMs = told ? uint32(std::max(told->InMs, 0)) : 0;
    for (AuraEffect const* const effect : bot->GetAuraEffectsByType(SPELL_AURA_PERIODIC_DAMAGE))
        if (effect->GetId() == ticks.SpellId)
        {
            int32 const dueMs = std::max(effect->GetPeriod() - effect->GetPeriodicTimer(), 0);
            ticks.DueMs = ticks.DueMs < 0 ? dueMs : std::min(ticks.DueMs, dueMs);
        }
    return ticks;
}

void BotHazard::NoteTicks(Player* bot, EscapeQuery& query)
{
    for (EscapeShape& shape : query.Shapes)
    {
        if (shape.Ground.IsEmpty() || shape.Ticks.PeriodMs)
            continue;
        AreaTrigger const* const ground = ObjectAccessor::GetAreaTrigger(*bot, shape.Ground);
        shape.Ticks = TicksOf(bot, ground, shape.GroundSpellId);
        if (!shape.Ticks.PeriodMs)
            continue;
        Unit* const caster = ObjectAccessor::GetUnit(*bot, ground->GetCasterGuid());
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(shape.Ticks.SpellId, bot->GetMap()->GetDifficultyID());
        uint32 unused = 0;
        shape.Ticks.CostYd = caster && BotGroundCross::Survives(BotRotationDetail::AuraTickDamage(caster, info, bot, unused) * 100.0f
            / float(std::max<uint64>(bot->GetMaxHealth(), 1)), bot->GetHealthPct()) ? TICK_COST_YD : DEADLY_TICK_COST_YD;
    }
}

float BotHazard::TickCostOnWalk(EscapeQuery const& query, float x, float y, bool ownOnly)
{
    float const msPerYd = 1000.0f / std::max(query.Speed, 1.0f);
    float costYd = 0.0f;
    for (auto first = query.Shapes.begin(); first != query.Shapes.end(); ++first)
    {
        auto const sameAura = [&](EscapeShape const& shape) { return shape.Ticks.PeriodMs && shape.Ticks.SpellId == first->Ticks.SpellId; };
        if (!first->Ticks.PeriodMs || std::any_of(query.Shapes.begin(), first, sameAura))
            continue;
        GroundTicks ticks = first->Ticks;
        std::vector<BotGroundWalk::Disk> disks;
        for (auto shape = first; shape != query.Shapes.end(); ++shape)
            if (sameAura(*shape) && (!ownOnly || std::hypot(query.BotX - shape->X, query.BotY - shape->Y) <= shape->Radius))
            {
                disks.push_back({ shape->X, shape->Y, shape->Radius });
                ticks.ArmsMs = std::min(ticks.ArmsMs, shape->Ticks.ArmsMs);
            }
        for (auto const& [fromYd, toYd] : BotGroundWalk::InsideStretches(query.BotX, query.BotY, x, y, disks))
            costYd += ticks.CostYd * float(BotGroundCross::Ticks(uint32(toYd * msPerYd), BotGroundCross::FirstTickMs(ticks, uint32(fromYd * msPerYd)),
                ticks.PeriodMs));
    }
    return costYd;
}

namespace
{
    /// Whether the straight walk from the bot to (x, y) passes through a ground shape of `query` that the bot stands
    /// outside; with `touchOnly` a still creature's reach alone. Pools whose ticks are known count only when the way through them takes
    /// more ticks than the way out of those the bot stands in.
    bool WalkCrossesOtherShape(BotHazard::EscapeQuery const& query, float x, float y, bool touchOnly = false)
    {
        float const sx = x - query.BotX;
        float const sy = y - query.BotY;
        float const lengthSq = sx * sx + sy * sy;
        bool pools = false;
        for (BotHazard::EscapeShape const& shape : query.Shapes)
        {
            if (shape.Frontal || (touchOnly && !shape.Touch) || std::hypot(query.BotX - shape.X, query.BotY - shape.Y) <= shape.Radius)
                continue;
            float t = lengthSq > 0.0f ? ((shape.X - query.BotX) * sx + (shape.Y - query.BotY) * sy) / lengthSq : 0.0f;
            t = std::clamp(t, 0.0f, 1.0f);
            if (std::hypot(query.BotX + t * sx - shape.X, query.BotY + t * sy - shape.Y) >= shape.Radius)
                continue;
            if (!shape.Ticks.PeriodMs)
                return true;
            pools = true;
        }
        return pools && BotHazard::TickCostOnWalk(query, x, y) > BotHazard::TickCostOnWalk(query, x, y, true);
    }

    /// Whether the straight walk from the bot to (x, y), begun at once or WALK_START_SEC later, stands in the area of a creature's
    /// cast when that cast ends, or in a circle as it strikes (`WalkMeetsLateImpact`).
    bool WalkMeetsCastEnd(BotHazard::EscapeQuery const& query, float x, float y)
    {
        constexpr float WALK_START_SEC = 0.3f;
        for (BotHazard::EscapeShape const& shape : query.Shapes)
        {
            if (shape.Frontal || shape.StrikesInSec < 0.0f)
                continue;
            if (BotHazard::WalkMeetsLateImpact(shape.X, shape.Y, shape.Radius, std::max(shape.StrikesInSec - WALK_START_SEC, 0.0f), shape.StrikesInSec,
                    query.BotX, query.BotY, x, y, query.Speed))
                return true;
        }
        return false;
    }

    /// What the straight walk to (x, y) meets, in the yards it ranks behind: a creature's area as its cast ends before everything else, then a
    /// creature's reach, which strikes at once, then ground that hurts on the way, then each tick on the way out of the pools round the bot.
    float WalkRank(BotHazard::EscapeQuery const& query, float x, float y)
    {
        return (WalkMeetsCastEnd(query, x, y) ? 40000.0f : WalkCrossesOtherShape(query, x, y, true) ? 20000.0f
            : WalkCrossesOtherShape(query, x, y) ? 1000.0f : 0.0f) + BotHazard::TickCostOnWalk(query, x, y, true);
    }
}

BotHazard::EscapeChoice BotHazard::ChooseEscapeSpot(EscapeQuery const& query)
{
    EscapeChoice choice;
    std::vector<std::pair<float, EscapeSpot>> ranked;   // (sort key, spot)

    auto consider = [&](float x, float y, EscapeKind kind, float bonus)
    {
        ++choice.Candidates;
        if (!IsEscapeSpotSafe(query, x, y))
            return;

        EscapeSpot spot;
        spot.X = x;
        spot.Y = y;
        spot.Kind = kind;
        spot.Travel = std::hypot(x - query.BotX, y - query.BotY);
        spot.VictimYd = query.HasVictim ? std::hypot(x - query.VictimX, y - query.VictimY) : 0.0f;
        spot.KeepsPosture = KeepsEscapePosture(query, x, y);
        // A spot in the posture's band and the fight's area outranks every spot outside, whatever the travel. The side of the victim is worth
        // a few yards only: creatures bar no way, and a spot past the victim is as good as one on this side.
        float const postureRank = !InPreferBand(query, x, y) ? 10000.0f : spot.KeepsPosture ? 0.0f : FRONT_COST_YD;
        // With no victim, a spot that takes the bot more than TOWARD_SLACK_YD farther from its group comes after every
        // spot that does not.
        // An announced impact's toward point: a spot no nearer to it than the bot comes after every spot that is, and before
        // a spot whose walk crosses another shape (an impact field is walked through while it forms).
        float const towardBotYd = std::hypot(query.BotX - query.TowardX, query.BotY - query.TowardY);
        float const towardSpotYd = std::hypot(x - query.TowardX, y - query.TowardY);
        float const awayRank = !query.HasToward ? 0.0f
            : query.TowardImpact ? (towardSpotYd >= towardBotYd ? 5000.0f : 0.0f)
            : towardSpotYd > towardBotYd + TOWARD_SLACK_YD ? 500.0f : 0.0f;
        ranked.push_back({ postureRank + WalkRank(query, x, y) + awayRank + spot.Travel - bonus, spot });
    };

    // Today's point first: its direction is the one the manoeuvre has always used.
    if (query.HasPrimary)
        consider(query.PrimaryX, query.PrimaryY, query.PrimaryKind, PRIMARY_PREFERENCE_YD);

    // Rings: around the victim (several radii up to the hold limit), or around the bot without one.
    float cx = query.BotX;
    float cy = query.BotY;
    std::vector<float> radii;
    if (query.HasVictim)
    {
        cx = query.VictimX;
        cy = query.VictimY;
        // A hair inside the limit, so rounding cannot make a ring spot fail the hold it was built for.
        for (float const fraction : { 0.98f, 0.85f, 0.70f, 0.55f, 0.40f, 0.25f })
        {
            float const radius = query.HoldLimit * fraction;
            if (radius >= 1.0f)
                radii.push_back(radius);
        }

        // Rings inside the posture's band too, which the fractions above can step over (a 20-25 yd band
        // under a 20.5 yd hold has only the 0.98 ring in it).
        if (query.PreferMin > 0.0f && query.PreferMin < query.HoldLimit)
            for (float const fraction : { 0.15f, 0.55f })
                radii.push_back(query.PreferMin + (query.HoldLimit - query.PreferMin) * fraction);
    }
    else
    {
        // Out to 33 yd: a field of still creatures casting their areas at once can leave no spot nearer. An impact with a
        // point to go toward has its own reach.
        float const outerYd = query.TowardImpact ? TOWARD_IMPACT_RING_YD : 33.0f;
        for (float radius = 3.0f; radius <= outerYd; radius += 3.0f)
            radii.push_back(radius);
    }

    for (float const radius : radii)
        for (uint32 i = 0; i < RING_ANGLES; ++i)
        {
            float const angle = float(2.0 * M_PI) * float(i) / float(RING_ANGLES);
            consider(cx + std::cos(angle) * radius, cy + std::sin(angle) * radius, EscapeKind::Ring, 0.0f);
        }
    if (query.OwnRings && query.HasVictim)
        for (float const radius : { 3.0f, 6.0f, 9.0f, 12.0f })
            for (uint32 i = 0; i < RING_ANGLES; ++i)
            {
                float const angle = float(2.0 * M_PI) * float(i) / float(RING_ANGLES);
                consider(query.BotX + std::cos(angle) * radius, query.BotY + std::sin(angle) * radius, EscapeKind::Ring, 0.0f);
            }

    std::stable_sort(ranked.begin(), ranked.end(), [](auto const& left, auto const& right) { return left.first < right.first; });
    for (auto const& entry : ranked)
        choice.Safe.push_back(entry.second);
    return choice;
}

std::vector<BotHazard::ReachSpot> BotHazard::ChooseReachSpots(EscapeQuery const& query, std::vector<ReachDisk> const& pack)
{
    std::vector<std::pair<float, ReachSpot>> ranked;
    auto const add = [&](EscapeQuery const& of, bool ofVictim)
    {
        for (EscapeSpot spot : ChooseEscapeSpot(of).Safe)
        {
            spot.VictimYd = query.HasVictim ? std::hypot(spot.X - query.VictimX, spot.Y - query.VictimY) : 0.0f;
            // Before the victim only as far as its reach goes, whichever creature the spot is for.
            bool const front = query.HasVictim && spot.VictimYd <= query.HoldLimit && !InPreferArc(query, spot.X, spot.Y);
            float const rank = WalkRank(of, spot.X, spot.Y) + (ofVictim ? 0.0f : PACK_ONLY_COST_YD) + (front ? FRONT_COST_YD : 0.0f) + spot.Travel;
            ranked.push_back({ rank, ReachSpot{ spot, ofVictim } });
        }
    };

    EscapeQuery close = query;
    close.Clearance = CLOSE_SPOT_CLEARANCE;
    close.HasPrimary = false;
    if (close.HasVictim)
        add(close, true);
    close.HasVictim = true;
    close.HasPreferArc = false;
    close.PreferMin = 0.0f;
    for (ReachDisk const& disk : pack)
    {
        close.VictimX = disk.X;
        close.VictimY = disk.Y;
        close.HoldLimit = disk.Radius;
        add(close, false);
    }

    std::stable_sort(ranked.begin(), ranked.end(), [](auto const& left, auto const& right) { return left.first < right.first; });
    std::vector<ReachSpot> spots;
    spots.reserve(ranked.size());
    for (auto const& entry : ranked)
        spots.push_back(entry.second);
    return spots;
}

bool BotHazard::IsImpactGround(Hazard const& hazard)
{
    return hazard.HasPoint && hazard.LandsAtMs != 0 && hazard.Radius > 0.0f && !hazard.Frontal && !hazard.Moving && hazard.HalfWidth <= 0.0f;
}

bool BotHazard::IsLastingGround(Hazard const& hazard)
{
    return hazard.Source && !hazard.Frontal && hazard.HalfWidth <= 0.0f
        && (hazard.HasPoint ? hazard.LandsAtMs != 0 : hazard.Source->IsAreaTrigger() || hazard.Source->IsDynObject());
}

bool BotHazard::IsStandingPool(Hazard const& hazard)
{
    return IsLastingGround(hazard) && !hazard.HasPoint && !hazard.Moving && !hazard.LandsAtMs && !hazard.StrikesAtMs && !hazard.CastEndsAtMs;
}

bool BotHazard::GroundAt(Player const* bot, std::vector<Hazard> const& hazards, float x, float y)
{
    return std::any_of(hazards.begin(), hazards.end(), [&](Hazard const& hazard)
    {
        if (!IsLastingGround(hazard))
            return false;
        float centreX = 0.0f;
        float centreY = 0.0f;
        GetCentre(hazard, centreX, centreY);
        return std::hypot(x - centreX, y - centreY) <= hazard.Radius + bot->GetCombatReach();
    });
}

void BotHazard::PreferSpotsInReach(EscapeQuery const& query, std::vector<EscapeSpot>& spots, std::vector<ReachDisk> const& pack, float extraYd)
{
    if (spots.empty() || pack.empty())
        return;
    float nearest = spots.front().Travel;
    for (EscapeSpot const& spot : spots)
        nearest = std::min(nearest, spot.Travel);
    std::stable_partition(spots.begin(), spots.end(), [&](EscapeSpot const& spot)
    {
        return spot.Travel <= nearest + extraYd && std::any_of(pack.begin(), pack.end(), [&](ReachDisk const& disk)
        {
            return std::hypot(spot.X - disk.X, spot.Y - disk.Y) <= disk.Radius;
        }) && EscapeWalkOutOfGround(query, spot.X, spot.Y);
    });
}

void BotHazard::SpreadSpots(std::vector<EscapeSpot>& spots, float apartYd, std::size_t keepFirst)
{
    std::vector<EscapeSpot> spread;
    std::vector<EscapeSpot> beside;
    spread.reserve(spots.size());
    for (EscapeSpot const& spot : spots)
    {
        bool const apart = spread.size() < keepFirst || std::none_of(spread.begin(), spread.end(), [&](EscapeSpot const& other)
        {
            return std::hypot(spot.X - other.X, spot.Y - other.Y) < apartYd;
        });
        (apart ? spread : beside).push_back(spot);
    }
    spread.insert(spread.end(), beside.begin(), beside.end());
    spots = std::move(spread);
}

std::string BotHazard::GetSourceName(Hazard const& hazard)
{
    if (!hazard.Source)
        return {};

    // An area trigger is the one WorldObject with no name of its own - only
    // creatures and game objects are named from client data - and the log line
    // is the only place a hazard is ever named, so the mechanic's own spell name
    // stands in for it ('Ley-Line Sprout'), which is what a reader recognises.
    if (AreaTrigger* areaTrigger = hazard.Source->ToAreaTrigger())
    {
        std::string name = GetSpellName(areaTrigger->GetSpellId());
        if (!name.empty())
            return name;

        return "area trigger " + std::to_string(areaTrigger->GetEntry());
    }

    return hazard.Source->GetName();
}

std::string BotHazard::GetSpellName(uint32 spellId)
{
    if (!spellId)
        return {};

    SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
    if (!info || !info->SpellName)
        return {};

    return (*info->SpellName)[LOCALE_enUS];
}

namespace BotHazard
{
    bool IsHarmfulLiquidType(uint32 entry, uint32 typeFlags)
    {
        EnumFlag<map_liquidHeaderTypeFlags> const flags{ static_cast<map_liquidHeaderTypeFlags>(typeFlags) };
        if (!flags.HasFlag(map_liquidHeaderTypeFlags::Magma | map_liquidHeaderTypeFlags::Slime))
            return false;
        LiquidTypeEntry const* type = sLiquidTypeStore.LookupEntry(entry);
        if (!type || !type->SpellID)
            return flags.HasFlag(map_liquidHeaderTypeFlags::Magma);     // the core's lava tick; slime's is not dealt
        SpellInfo const* spell = sSpellMgr->GetSpellInfo(type->SpellID, DIFFICULTY_NONE);
        return spell && !spell->IsPositive();
    }

    // Immunity to a school that outlasts a walk through it: an aura with no end or at least a minute left. A short
    // immunity (a defensive cooldown) would end with the bot inside the liquid it planned through.
    bool HasLastingSchoolImmunity(Unit const* unit, SpellSchoolMask school)
    {
        for (AuraType type : { SPELL_AURA_SCHOOL_IMMUNITY, SPELL_AURA_DAMAGE_IMMUNITY })
            for (AuraEffect const* effect : unit->GetAuraEffectsByType(type))
                if ((effect->GetMiscValue() & school) == school)
                    if (Aura const* aura = effect->GetBase(); aura->GetDuration() < 0 || aura->GetDuration() >= 60000)
                        return true;
        return false;
    }

    bool LiquidHarmsBot(Player* bot, uint32 entry, uint32 typeFlags)
    {
        if (!IsHarmfulLiquidType(entry, typeFlags))
            return false;
        // The school the liquid hurts with: its SpellID's, else the core's lava tick (fire). A bot immune to it (a fire
        // elemental's disguise in lava) walks the liquid unhurt.
        SpellSchoolMask school = SPELL_SCHOOL_MASK_FIRE;
        if (LiquidTypeEntry const* type = sLiquidTypeStore.LookupEntry(entry); type && type->SpellID)
            if (SpellInfo const* spell = sSpellMgr->GetSpellInfo(type->SpellID, DIFFICULTY_NONE); spell && spell->GetSchoolMask())
                school = spell->GetSchoolMask();
        return !HasLastingSchoolImmunity(bot, school);
    }

    LiquidContact GetLiquidContact(Player* bot, float x, float y, float z)
    {
        LiquidContact contact;
        LiquidData data;
        ZLiquidStatus const status = bot->GetMap()->GetLiquidStatus(bot->GetPhaseShift(), x, y, z,
            map_liquidHeaderTypeFlags::Magma | map_liquidHeaderTypeFlags::Slime, &data, bot->GetCollisionHeight());
        if (!(status & MAP_LIQUID_STATUS_IN_CONTACT))
            return contact;
        if (!data.type_flags.HasFlag(map_liquidHeaderTypeFlags::Magma | map_liquidHeaderTypeFlags::Slime))
            return contact;
        contact.Contact = true;
        contact.Entry = data.entry;
        contact.Level = data.level;
        if (LiquidTypeEntry const* type = sLiquidTypeStore.LookupEntry(data.entry))
            contact.SpellId = type->SpellID;
        contact.Harmful = LiquidHarmsBot(bot, data.entry, data.type_flags.AsUnderlyingType());
        return contact;
    }

    bool InHarmfulLiquid(Player* bot, LiquidContact& contact)
    {
        if (!bot->IsAlive() || bot->IsImmuneToEnvironmentalDamage())
            return false;
        contact = GetLiquidContact(bot, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
        if (!contact.Contact || !contact.Harmful)
            return false;
        // Contact is enough: a surface the bot's z sits on to within a hundredth flips the core's status between
        // IN_WATER and WATER_WALK from one relocation to the next, and every flip back in re-casts the liquid's spell
        // (Unit::UpdateLiquidStatusOnPositionChange), whose aura is gone on the WATER_WALK frames.
        return true;
    }

    char const* SpotHarmName(SpotHarm harm)
    {
        switch (harm)
        {
            case SpotHarm::Breath:  return "breath";
            case SpotHarm::Lava:    return "lava";
            case SpotHarm::Fatigue: return "fatigue";
            default:                return "none";
        }
    }

    SpotHarm SpotHarmAt(Player* bot, float x, float y, float z)
    {
        // Player::EnvironmentalDamage deals nothing to a player it cannot attack (dead, a GM, on a taxi flight).
        if (bot->IsImmuneToEnvironmentalDamage())
            return SpotHarm::None;
        bool const breathes = bot->GetSession()->GetSecurity() < AccountTypes(sWorld->getIntConfig(CONFIG_DISABLE_BREATHING))
            && !bot->HasAuraType(SPELL_AURA_WATER_BREATHING);
        PositionFullTerrainStatus data;
        bot->GetMap()->GetFullTerrainStatusForPosition(bot->GetPhaseShift(), x, y, z, data, {}, bot->GetCollisionHeight());
        if (data.liquidStatus == LIQUID_MAP_NO_WATER || !data.liquidInfo)
            return breathes && bot->HasAuraType(SPELL_AURA_FORCE_BREATH_BAR) ? SpotHarm::Breath : SpotHarm::None;

        LiquidData const& liquid = *data.liquidInfo;
        // A magma or slime liquid whose LiquidType casts a harmful SpellID on the unit in it (Waking Shores
        // Lava 372339) is lava too - the same rule as the hazard step-out (IsHarmfulLiquidType).
        if (liquid.type_flags.HasFlag(map_liquidHeaderTypeFlags::Magma | map_liquidHeaderTypeFlags::Slime)
            && (data.liquidStatus & MAP_LIQUID_STATUS_IN_CONTACT)
            && LiquidHarmsBot(bot, liquid.entry, liquid.type_flags.AsUnderlyingType()))
            return SpotHarm::Lava;
        if (breathes && ((liquid.type_flags.HasFlag(map_liquidHeaderTypeFlags::AllLiquids) && (data.liquidStatus & LIQUID_MAP_UNDER_WATER))
            || bot->HasAuraType(SPELL_AURA_FORCE_BREATH_BAR)))
            return SpotHarm::Breath;
        if (liquid.type_flags.HasFlag(map_liquidHeaderTypeFlags::DarkWater) && !bot->IsInFlight() && !bot->GetTransport())
        {
            if (data.wmoLocation)
                if (WMOAreaTableEntry const* wmoEntry = DB2Manager::GetWMOAreaTable(data.wmoLocation->RootId, data.wmoLocation->NameSetId,
                        data.wmoLocation->GroupId, true))
                    if (wmoEntry->HasFlag(WMOAreaTableFlags::IgnoreFatigue))
                        return SpotHarm::None;
            if (Vehicle const* vehicle = bot->GetVehicle())
                if (VehicleSeatEntry const* seat = vehicle->GetSeatForPassenger(bot))
                    if (seat->HasFlag(VehicleSeatFlagsC::NoFatigue))
                        return SpotHarm::None;
            return SpotHarm::Fatigue;
        }
        return SpotHarm::None;
    }

    SafePoint FindSafePoint(Player* bot, SpotHarm harm)
    {
        SafePoint point;
        Map* const map = bot->GetMap();
        PhaseShift const& phaseShift = bot->GetPhaseShift();
        float const bx = bot->GetPositionX();
        float const by = bot->GetPositionY();
        float const bz = bot->GetPositionZ();
        static constexpr float RADII[] = { 5.0f, 10.0f, 15.0f, 20.0f, 25.0f, SAFE_POINT_MAX_YD };
        if (harm == SpotHarm::Breath)
        {
            LiquidData liquid;
            ZLiquidStatus const status = map->GetLiquidStatus(phaseShift, bx, by, bz, {}, &liquid, bot->GetCollisionHeight());
            if (status != LIQUID_MAP_NO_WATER)
                point.Level = liquid.level;
            if (status != LIQUID_MAP_NO_WATER && liquid.level > bz
                && map->isInLineOfSight(phaseShift, bx, by, bz + 0.5f, bx, by, liquid.level, LINEOFSIGHT_ALL_CHECKS,
                    VMAP::ModelIgnoreFlags::Nothing)
                && SpotHarmAt(bot, bx, by, liquid.level) == SpotHarm::None)
            {
                point.Found = true;
                point.Straight = true;
                point.Kind = "surface";
                point.X = bx;
                point.Y = by;
                point.Z = liquid.level;
                return point;
            }

            // The surface straight above is closed (a ledge, a roof, an ice sheet): the nearest open surface point
            // the bot swims to in a straight line - liquid there, its surface above the floor, nothing between.
            for (float r : RADII)
            {
                uint32 const bearings = r <= 10.0f ? 8 : 12;
                for (uint32 i = 0; i < bearings; ++i)
                {
                    ++point.Tried;
                    float const angle = bot->GetOrientation() + float(i) * 2.0f * float(M_PI) / float(bearings);
                    float const cx = bx + std::cos(angle) * r;
                    float const cy = by + std::sin(angle) * r;
                    LiquidData there;
                    if (map->GetLiquidStatus(phaseShift, cx, cy, bz, {}, &there, bot->GetCollisionHeight()) == LIQUID_MAP_NO_WATER
                        || !std::isfinite(there.level) || there.level <= bz)
                    {
                        ++point.NoFloor;
                        continue;
                    }
                    float const floor = map->GetHeight(phaseShift, cx, cy, there.level + 1.0f, true, 100.0f);
                    if (std::isfinite(floor) && floor > INVALID_HEIGHT && floor >= there.level)
                    {
                        ++point.NoFloor;
                        continue;
                    }
                    if (!map->isInLineOfSight(phaseShift, bx, by, bz + 0.5f, cx, cy, there.level, LINEOFSIGHT_ALL_CHECKS,
                            VMAP::ModelIgnoreFlags::Nothing))
                    {
                        ++point.NoSight;
                        continue;
                    }
                    if (SpotHarmAt(bot, cx, cy, there.level) != SpotHarm::None)
                    {
                        ++point.Harmful;
                        continue;
                    }
                    point.Found = true;
                    point.Straight = true;
                    point.Kind = "surface_ring";
                    point.X = cx;
                    point.Y = cy;
                    point.Z = there.level;
                    return point;
                }
            }
        }

        for (float r : RADII)
        {
            uint32 const bearings = r <= 10.0f ? 8 : 12;
            for (uint32 i = 0; i < bearings; ++i)
            {
                ++point.Tried;
                float const angle = bot->GetOrientation() + float(i) * 2.0f * float(M_PI) / float(bearings);
                float const cx = bx + std::cos(angle) * r;
                float const cy = by + std::sin(angle) * r;
                float const height = map->GetHeight(phaseShift, cx, cy, bz + 5.0f, true, 30.0f);
                if (!std::isfinite(height) || height <= INVALID_HEIGHT || std::fabs(height - bz) > std::max(6.0f, r * 0.5f))
                {
                    ++point.NoFloor;
                    continue;
                }
                if (SpotHarmAt(bot, cx, cy, height) != SpotHarm::None)
                {
                    ++point.Harmful;
                    continue;
                }
                PathGenerator path(bot);
                path.CalculatePath(cx, cy, height, false);
                Movement::PointsArray const& points = path.GetPath();
                float const walk = path.GetPathType() == PATHFIND_NORMAL && !points.empty() ? path.GetPathLength() : 0.0f;
                if (!walk || (points.back() - G3D::Vector3(cx, cy, height)).length() > 3.0f || walk > std::max(10.0f, r * 2.5f))
                {
                    ++point.NoWalk;
                    continue;
                }
                point.Found = true;
                point.Kind = "ring";
                point.X = cx;
                point.Y = cy;
                point.Z = height;
                return point;
            }
        }
        return point;
    }

    LiquidExit FindLiquidExit(Player* bot, G3D::Vector3 const* destination)
    {
        LiquidExit exit;
        LiquidExit best;
        float bestScore = std::numeric_limits<float>::max();
        uint32 ringsLeft = 0;           // rings still searched after the first one with a spot (destination only)
        float const bx = bot->GetPositionX();
        float const by = bot->GetPositionY();
        float const bz = bot->GetPositionZ();
        static constexpr float RADII[] = { 3.0f, 5.0f, 8.0f, 12.0f, 16.0f, 20.0f, 25.0f, 30.0f };
        for (float r : RADII)
        {
            if (best.Found)
            {
                if (!ringsLeft)
                    break;
                --ringsLeft;
            }
            uint32 const bearings = r <= 5.0f ? 8 : (r <= 12.0f ? 12 : 16);
            for (uint32 i = 0; i < bearings; ++i)
            {
                ++exit.Tried;
                float const angle = bot->GetOrientation() + float(i) * 2.0f * float(M_PI) / float(bearings);
                float const cx = bx + std::cos(angle) * r;
                float const cy = by + std::sin(angle) * r;
                float const height = bot->GetMap()->GetHeight(bot->GetPhaseShift(), cx, cy, bz + 5.0f, true, 30.0f);
                if (!std::isfinite(height) || height <= INVALID_HEIGHT || std::fabs(height - bz) > std::max(6.0f, r * 0.5f))
                {
                    ++exit.NoFloor;
                    continue;
                }
                float const ox = cx + std::cos(angle) * LIQUID_EXIT_CLEARANCE;
                float const oy = cy + std::sin(angle) * LIQUID_EXIT_CLEARANCE;
                if (GetLiquidContact(bot, cx, cy, height).Contact || GetLiquidContact(bot, ox, oy, height).Contact)
                {
                    ++exit.InLiquid;
                    continue;
                }
                PathGenerator path(bot);
                path.CalculatePath(cx, cy, height, false);
                Movement::PointsArray const& points = path.GetPath();
                float const walk = path.GetPathType() == PATHFIND_NORMAL && !points.empty() ? path.GetPathLength() : 0.0f;
                if (!walk || (points.back() - G3D::Vector3(cx, cy, height)).length() > 3.0f || walk > std::max(10.0f, r * 2.5f))
                {
                    ++exit.NoWalk;
                    continue;
                }
                // Where the walk really ends: the vmap height can be an object's top over the pool (a rock, a ledge), while
                // the bot stands on the navmesh's floor - the liquid is read there, and at the terrain under it.
                float const endZ = points.back().z;
                float const terrainZ = bot->GetMap()->GetHeight(bot->GetPhaseShift(), cx, cy, endZ + 2.0f, false, 6.0f);
                // ... and on a ring of LIQUID_EXIT_CLEARANCE round the spot: a walk ends up to that short of its point,
                // and a pool's edge runs between liquid cells.
                bool wet = GetLiquidContact(bot, cx, cy, endZ).Contact || GetLiquidContact(bot, ox, oy, endZ).Contact
                    || (terrainZ > INVALID_HEIGHT && std::fabs(terrainZ - endZ) <= 1.5f && GetLiquidContact(bot, cx, cy, terrainZ).Contact);
                for (uint32 k = 0; k < 8 && !wet; ++k)
                {
                    float const a = float(k) * float(M_PI) / 4.0f;
                    wet = GetLiquidContact(bot, cx + std::cos(a) * LIQUID_EXIT_CLEARANCE, cy + std::sin(a) * LIQUID_EXIT_CLEARANCE, endZ).Contact;
                }
                if (wet)
                {
                    ++exit.InLiquid;
                    continue;
                }
                if (!destination)
                {
                    exit.Found = true;
                    exit.X = cx;
                    exit.Y = cy;
                    exit.Z = endZ;
                    exit.Walk = walk;
                    return exit;
                }
                float const score = walk + std::hypot(destination->x - cx, destination->y - cy);
                if (!best.Found)
                    ringsLeft = LIQUID_EXIT_EXTRA_RINGS;
                if (score < bestScore)
                {
                    bestScore = score;
                    best.Found = true;
                    best.X = cx;
                    best.Y = cy;
                    best.Z = endZ;
                    best.Walk = walk;
                }
            }
        }
        if (best.Found)
        {
            best.Tried = exit.Tried;
            best.NoFloor = exit.NoFloor;
            best.InLiquid = exit.InLiquid;
            best.NoWalk = exit.NoWalk;
            return best;
        }
        return exit;
    }

    LiquidExit FindDryPointNear(Player* bot, float px, float py, float pz)
    {
        LiquidExit exit;
        if (!bot || !bot->GetMap())
            return exit;
        LiquidContact const at = GetLiquidContact(bot, px, py, pz);
        if (!at.Contact || !at.Harmful)
            return exit;
        static constexpr float RADII[] = { 3.0f, 5.0f, 8.0f, 12.0f, 16.0f, 20.0f, 25.0f, 30.0f };
        constexpr float DRY_POINT_Z_SLACK = 0.5f;
        for (float r : RADII)
        {
            uint32 const bearings = r <= 5.0f ? 8 : (r <= 12.0f ? 12 : 16);
            float bestWalk = std::numeric_limits<float>::max();   // the bot's 2D distance to the ring's best spot
            for (uint32 i = 0; i < bearings; ++i)
            {
                ++exit.Tried;
                float const angle = float(i) * 2.0f * float(M_PI) / float(bearings);
                float const cx = px + std::cos(angle) * r;
                float const cy = py + std::sin(angle) * r;
                float const height = bot->GetMap()->GetHeight(bot->GetPhaseShift(), cx, cy, pz + 5.0f, true, 30.0f);
                if (!std::isfinite(height) || height <= INVALID_HEIGHT || std::fabs(height - pz) > std::max(6.0f, r * 0.5f))
                {
                    ++exit.NoFloor;
                    continue;
                }
                float const ox = cx + std::cos(angle) * LIQUID_EXIT_CLEARANCE;
                float const oy = cy + std::sin(angle) * LIQUID_EXIT_CLEARANCE;
                if (GetLiquidContact(bot, cx, cy, height).Contact || GetLiquidContact(bot, ox, oy, height).Contact)
                {
                    ++exit.InLiquid;
                    continue;
                }
                PathGenerator path(bot);
                path.CalculatePath(px, py, pz, cx, cy, height, false);
                Movement::PointsArray const& points = path.GetPath();
                float const walk = path.GetPathType() == PATHFIND_NORMAL && !points.empty() ? path.GetPathLength() : 0.0f;
                if (!walk || (points.back() - G3D::Vector3(cx, cy, height)).length() > 3.0f || walk > std::max(10.0f, r * 2.5f))
                {
                    ++exit.NoWalk;
                    continue;
                }
                float const endZ = points.back().z;
                float const terrainZ = bot->GetMap()->GetHeight(bot->GetPhaseShift(), cx, cy, endZ + 2.0f, false, 6.0f);
                // The navmesh's z is up to half a yard off the floor a unit lands on (a flight lands on the vmap floor): the
                // spot is read there, and half a yard under the navmesh, as well.
                float const vmapZ = bot->GetMap()->GetHeight(bot->GetPhaseShift(), cx, cy, endZ + 2.0f, true, 6.0f);
                float const lowZ = endZ - DRY_POINT_Z_SLACK;
                bool wet = GetLiquidContact(bot, cx, cy, endZ).Contact || GetLiquidContact(bot, ox, oy, endZ).Contact
                    || GetLiquidContact(bot, cx, cy, lowZ).Contact
                    || (terrainZ > INVALID_HEIGHT && std::fabs(terrainZ - endZ) <= 1.5f && GetLiquidContact(bot, cx, cy, terrainZ).Contact)
                    || (vmapZ > INVALID_HEIGHT && std::fabs(vmapZ - endZ) <= 1.5f && GetLiquidContact(bot, cx, cy, vmapZ).Contact);
                for (uint32 k = 0; k < 8 && !wet; ++k)
                {
                    float const a = float(k) * float(M_PI) / 4.0f;
                    float const rx = cx + std::cos(a) * LIQUID_EXIT_CLEARANCE;
                    float const ry = cy + std::sin(a) * LIQUID_EXIT_CLEARANCE;
                    wet = GetLiquidContact(bot, rx, ry, endZ).Contact || GetLiquidContact(bot, rx, ry, lowZ).Contact;
                }
                if (wet)
                {
                    ++exit.InLiquid;
                    continue;
                }
                // Of one ring's dry spots, the one nearest the bot: the pool's edge on the side it comes from.
                float const fromBot = bot->GetExactDist2d(cx, cy);
                if (fromBot < bestWalk)
                {
                    bestWalk = fromBot;
                    exit.Found = true;
                    exit.X = cx;
                    exit.Y = cy;
                    exit.Z = endZ;
                    exit.Walk = walk;
                }
            }
            if (exit.Found)
                break;
        }
        return exit;
    }

    LiquidCrossing FindLiquidCrossing(Player* bot, float x, float y, float z, float scanYd)
    {
        LiquidCrossing out;
        PathGenerator path(bot);
        path.CalculatePath(x, y, z, false);
        out.PathType = uint32(path.GetPathType());
        Movement::PointsArray const& points = path.GetPath();
        if (points.size() < 2 || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_NOT_USING_PATH)))
            return out;
        out.PathEndX = points.back().x;
        out.PathEndY = points.back().y;
        out.PathEndZ = points.back().z;
        // A path point lies on the navmesh's polygon, which can stand up to half a yard over a shallow liquid's surface
        // (Lockeye's lava ring: the poly at 12.77 over the level 12.38): the liquid is read at the point and at the ground
        // under it, as the bot standing there is (Unit::UpdateSplinePosition snaps it to that ground).
        auto wetAt = [&](G3D::Vector3 const& p, uint32* entry)
        {
            LiquidContact c = GetLiquidContact(bot, p.x, p.y, p.z);
            if (!(c.Contact && c.Harmful))
            {
                float const ground = bot->GetMap()->GetHeight(bot->GetPhaseShift(), p.x, p.y, p.z + 1.0f, true, 4.0f);
                if (ground > INVALID_HEIGHT && std::fabs(ground - p.z) <= 1.5f)
                    c = GetLiquidContact(bot, p.x, p.y, ground);
            }
            if (c.Contact && c.Harmful && entry)
                *entry = c.Entry;
            return c.Contact && c.Harmful;
        };
        float along = 0.0f;
        bool lastWet = false;
        float dryRun = 0.0f;            // dry yards since the last wet sample (the exit's clearance)
        bool exitPending = false;
        for (size_t i = 1; i < points.size() && along < scanYd; ++i)
        {
            G3D::Vector3 const a = points[i - 1], b = points[i];
            float const seg = (b - a).length();
            uint32 const steps = std::max<uint32>(1, uint32(std::ceil(seg / LIQUID_CROSS_STEP_YD)));
            for (uint32 k = (i == 1 ? 0 : 1); k <= steps && along < scanYd; ++k)
            {
                float const t = float(k) / float(steps);
                G3D::Vector3 const p = a + (b - a) * t;
                float const yd = along + seg * t;
                uint32 entry = 0;
                bool const wet = wetAt(p, &entry);
                if (wet)
                {
                    if (!out.Crosses)
                    {
                        out.Crosses = true;
                        out.FirstWetYd = yd;
                        out.Entry = entry;
                    }
                    out.WetYd += LIQUID_CROSS_STEP_YD;
                    out.Exit = false;
                    exitPending = false;
                    dryRun = 0.0f;
                }
                else if (out.Crosses)
                {
                    if (lastWet)
                    {
                        exitPending = true;
                        out.ExitYd = yd;
                        dryRun = 0.0f;
                    }
                    else
                        dryRun += seg / float(steps);
                    if (exitPending && dryRun >= LIQUID_EXIT_CLEARANCE)
                    {
                        out.Exit = true;
                        out.ExitX = p.x;
                        out.ExitY = p.y;
                        out.ExitZ = p.z;
                        out.ExitYd = yd;
                        exitPending = false;
                    }
                }
                lastWet = wet;
                out.Scanned = yd;
            }
            along += seg;
        }
        return out;
    }
}

void BotHazard::NotePendingImpact(WorldObject const* caster, float x, float y, float radius, uint32 spellId, uint32 landsInMs,
    ObjectGuid exempt)
{
    if (!caster || !caster->IsInWorld())
        return;
    PendingImpact entry;
    entry.MapId = caster->GetMapId();
    entry.InstanceId = caster->GetInstanceId();
    entry.Caster = caster->GetGUID();
    entry.Exempt = exempt;
    entry.SpellId = spellId;
    entry.X = x;
    entry.Y = y;
    entry.Radius = std::max(radius, MIN_RADIUS);
    entry.LandsAtMs = int64(GameTime::GetGameTimeMS()) + int64(landsInMs);
    std::lock_guard<std::mutex> guard(g_spotLock);
    entry.Spot = ++g_nextSpot;
    if (!entry.Spot)
        entry.Spot = ++g_nextSpot;
    g_pendingImpacts.push_back(entry);
}

void BotHazard::NoteStruck(WorldObject const* caster, float x, float y, uint32 spellId)
{
    // Two spots of one cast lie this near each other when both players stood on one place: they strike in the same update.
    constexpr float SAME_YD = 0.5f;
    // What lands sooner than this before its time is another strike of the same spell.
    constexpr int64 SOONER_MS = 500;
    int64 const now = GameTime::GetGameTimeMS();
    uint32 const mapId = caster->GetMapId();
    uint32 const instanceId = caster->GetInstanceId();
    std::lock_guard<std::mutex> guard(g_spotLock);
    std::erase_if(g_spotCasts, [&](SpotCast& entry)
    {
        if (entry.MapId != mapId || entry.InstanceId != instanceId || entry.AreaSpellId != spellId || !entry.Timing.Ended
            || now + SOONER_MS < entry.Timing.CastEndsAtMs + entry.Timing.FlightMs)
            return false;
        std::erase_if(entry.Points, [&](SpotCast::Point const& point) { return std::hypot(point.X - x, point.Y - y) <= SAME_YD; });
        return entry.Points.empty();
    });
    std::erase_if(g_pendingImpacts, [&](PendingImpact const& entry)
    {
        return entry.MapId == mapId && entry.InstanceId == instanceId && entry.SpellId == spellId && now >= entry.LandsAtMs
            && entry.EndsMs() != entry.LandsAtMs && std::hypot(entry.X - x, entry.Y - y) <= SAME_YD;
    });
}

void BotHazard::NoteGroundTicks(AreaTrigger const* ground, uint32 tickSpell, uint32 armsInMs)
{
    int64 const now = GameTime::GetGameTimeMS();
    TickingGround const entry{ ground->GetGUID(), ground->GetCasterGuid(), ground->GetMapId(), ground->GetInstanceId(), tickSpell,
        now + int64(armsInMs), now + std::max<int64>(ground->GetDuration(), MINUTE * IN_MILLISECONDS) };
    std::lock_guard<std::mutex> guard(g_spotLock);
    std::erase_if(g_tickingGrounds, [now](TickingGround const& known) { return now > known.EndsAtMs; });
    g_tickingGrounds.push_back(entry);
}

std::optional<BotHazard::GroundTick> BotHazard::NextGroundTick(Player* bot, WorldObject const* ground)
{
    if (!ground || !ground->IsAreaTrigger())
        return {};
    TickingGround entry;
    {
        std::lock_guard<std::mutex> guard(g_spotLock);
        auto const at = std::find_if(g_tickingGrounds.begin(), g_tickingGrounds.end(), [ground](TickingGround const& known)
        {
            return known.Ground == ground->GetGUID() && known.MapId == ground->GetMapId() && known.InstanceId == ground->GetInstanceId();
        });
        if (at == g_tickingGrounds.end())
            return {};
        entry = *at;
    }
    SpellInfo const* const info = sSpellMgr->GetSpellInfo(entry.TickSpell, bot->GetMap()->GetDifficultyID());
    Unit* const caster = ObjectAccessor::GetUnit(*bot, entry.Caster);
    if (!info || !caster)
        return {};
    GroundTick tick;
    uint32 periodMs = 0;
    tick.SpellId = entry.TickSpell;
    tick.Damage = BotRotationDetail::AuraTickDamage(caster, info, bot, periodMs);
    tick.InMs = int32(std::max<int64>(entry.ArmsAtMs - int64(GameTime::GetGameTimeMS()), 0)) + int32(periodMs);
    for (AuraEffect const* const effect : bot->GetAuraEffectsByType(SPELL_AURA_PERIODIC_DAMAGE))
        if (effect->GetId() == entry.TickSpell && effect->GetCasterGUID() == entry.Caster)
            tick.InMs = std::max(effect->GetPeriod() - effect->GetPeriodicTimer(), 0);
    return tick;
}

void BotHazard::NotePendingImpactToward(WorldObject const* caster, float x, float y, float radius, uint32 spellId, uint32 landsInMs,
    float towardX, float towardY)
{
    if (!caster || !caster->IsInWorld())
        return;
    PendingImpact entry;
    entry.MapId = caster->GetMapId();
    entry.InstanceId = caster->GetInstanceId();
    entry.Caster = caster->GetGUID();
    entry.SpellId = spellId;
    entry.X = x;
    entry.Y = y;
    entry.Radius = std::max(radius, MIN_RADIUS);
    entry.LandsAtMs = int64(GameTime::GetGameTimeMS()) + int64(landsInMs);
    entry.HasToward = true;
    entry.TowardX = towardX;
    entry.TowardY = towardY;
    std::lock_guard<std::mutex> guard(g_spotLock);
    entry.Spot = ++g_nextSpot;
    if (!entry.Spot)
        entry.Spot = ++g_nextSpot;
    g_pendingImpacts.push_back(entry);
}

void BotHazard::CastMarks::Note(Cast const& cast, GuidVector members, int64 landsAtMs, int64 nowMs)
{
    std::erase_if(_entries, [&](Entry const& entry) { return entry.LandsAtMs + SPOT_LINGER_MS < nowMs || entry.What == cast; });
    _entries.push_back({ cast, std::move(members), landsAtMs });
}

BotHazard::CastMark BotHazard::CastMarks::Of(Cast const& cast, ObjectGuid member, int64 nowMs) const
{
    for (Entry const& entry : _entries)
        if (entry.What == cast && entry.LandsAtMs + SPOT_LINGER_MS >= nowMs)
            return std::ranges::find(entry.Members, member) != entry.Members.end() ? CastMark::Marked : CastMark::Other;
    return CastMark::None;
}

void BotHazard::NoteCastMembers(Unit const* caster, uint32 spellId, GuidVector const& members, uint32 landsInMs)
{
    int64 const now = int64(GameTime::GetGameTimeMS());
    std::lock_guard<std::mutex> guard(g_spotLock);
    g_castMarks.Note({ caster->GetInstanceId(), caster->GetGUID(), spellId }, members, now + int64(landsInMs), now);
}

void BotHazard::NoteCastSpots(Creature const* caster, Spell const* cast, std::vector<Position> const& spots)
{
    auto const row = g_spotAreas.find(cast->GetSpellInfo()->Id);
    if (row == g_spotAreas.end())
        return;
    std::vector<std::pair<Position, std::string>> named;
    for (Position const& spot : spots)
        named.emplace_back(spot, "spot");
    std::lock_guard<std::mutex> guard(g_spotLock);
    // The cast's timer is set once its script has been asked: the whole cast is ahead.
    PushSpotCast(caster, cast, row->second, named, cast->GetCastTime(), true, int64(GameTime::GetGameTimeMS()));
}

BotHazard::CastMark BotHazard::CastMarkOf(Unit const* caster, uint32 spellId, ObjectGuid member)
{
    std::lock_guard<std::mutex> guard(g_spotLock);
    return g_castMarks.Of({ caster->GetInstanceId(), caster->GetGUID(), spellId }, member, int64(GameTime::GetGameTimeMS()));
}

bool BotHazard::PendingImpactWindow(ObjectGuid exempt, int64& nextInMs, int64& lastInMs)
{
    int64 const now = GameTime::GetGameTimeMS();
    bool found = false;
    nextInMs = 0;
    lastInMs = 0;
    std::lock_guard<std::mutex> guard(g_spotLock);
    for (PendingImpact const& entry : g_pendingImpacts)
    {
        if (entry.Exempt != exempt || entry.LandsAtMs < now)
            continue;
        int64 const left = entry.LandsAtMs - now;
        nextInMs = found ? std::min(nextInMs, left) : left;
        lastInMs = found ? std::max(lastInMs, left) : left;
        found = true;
    }
    return found;
}

void BotHazard::SetImpactExempt(uint32 spot, ObjectGuid exempt)
{
    std::lock_guard<std::mutex> guard(g_spotLock);
    for (PendingImpact& entry : g_pendingImpacts)
        if (entry.Spot == spot)
            entry.Exempt = exempt;
}

std::vector<BotHazard::PendingImpactInfo> BotHazard::PendingImpactsOf(uint32 mapId, uint32 instanceId, uint32 spellId)
{
    std::vector<PendingImpactInfo> out;
    int64 const now = GameTime::GetGameTimeMS();
    std::lock_guard<std::mutex> guard(g_spotLock);
    for (PendingImpact const& entry : g_pendingImpacts)
    {
        if (entry.MapId != mapId || entry.InstanceId != instanceId || (spellId && entry.SpellId != spellId) || entry.LandsAtMs < now
            || entry.HalfAngle > 0.0f || entry.HalfWidth > 0.0f)
            continue;
        PendingImpactInfo info;
        info.Caster = entry.Caster;
        info.Exempt = entry.Exempt;
        info.SpellId = entry.SpellId;
        info.X = entry.X;
        info.Y = entry.Y;
        info.Radius = entry.Radius;
        info.InMs = entry.LandsAtMs - now;
        info.Spot = entry.Spot;
        out.push_back(info);
    }
    return out;
}

void BotHazard::NotePendingLine(Unit const* caster, float length, float halfWidth, float facing, uint32 spellId, uint32 landsInMs,
    ObjectGuid exempt)
{
    if (!caster || !caster->IsInWorld() || length <= 0.0f || halfWidth <= 0.0f)
        return;
    PendingImpact entry;
    entry.MapId = caster->GetMapId();
    entry.InstanceId = caster->GetInstanceId();
    entry.Caster = caster->GetGUID();
    entry.Exempt = exempt;
    entry.SpellId = spellId;
    entry.X = caster->GetPositionX();
    entry.Y = caster->GetPositionY();
    entry.Radius = length;
    entry.HalfWidth = halfWidth;
    entry.Facing = facing;
    entry.LandsAtMs = int64(GameTime::GetGameTimeMS()) + int64(landsInMs);
    std::lock_guard<std::mutex> guard(g_spotLock);
    entry.Spot = ++g_nextSpot;
    if (!entry.Spot)
        entry.Spot = ++g_nextSpot;
    g_pendingImpacts.push_back(entry);
}

void BotHazard::NotePendingCone(Unit const* caster, float radius, float arc, uint32 spellId, uint32 landsInMs, ObjectGuid exempt)
{
    if (!caster || !caster->IsInWorld())
        return;
    NotePendingCone(caster, radius, arc, caster->GetOrientation(), spellId, landsInMs, exempt);
}

void BotHazard::NotePendingCone(Unit const* caster, float radius, float arc, float facing, uint32 spellId, uint32 landsInMs, ObjectGuid exempt)
{
    if (!caster || !caster->IsInWorld())
        return;
    PendingImpact entry;
    entry.MapId = caster->GetMapId();
    entry.InstanceId = caster->GetInstanceId();
    entry.Caster = caster->GetGUID();
    entry.Exempt = exempt;
    entry.SpellId = spellId;
    entry.X = caster->GetPositionX();
    entry.Y = caster->GetPositionY();
    entry.Radius = std::max(radius, MIN_RADIUS);
    entry.HalfAngle = arc * 0.5f;
    entry.Facing = Position::NormalizeOrientation(facing);
    entry.LandsAtMs = int64(GameTime::GetGameTimeMS()) + int64(landsInMs);
    std::lock_guard<std::mutex> guard(g_spotLock);
    entry.Spot = ++g_nextSpot;
    if (!entry.Spot)
        entry.Spot = ++g_nextSpot;
    g_pendingImpacts.push_back(entry);
}

bool BotHazard::CarriedMayWait(float travelYd, float speed, int32 remainingMs)
{
    // The way round the target and the first step make the walk this much longer than the straight line.
    constexpr float WALK_FACTOR = 1.15f;
    return speed > 0.0f && float(remainingMs - CARRIED_EARLY_MS) > travelYd * WALK_FACTOR / speed * 1000.0f;
}

bool BotHazard::WalkCrosses(EscapeQuery const& grounds, float x, float y)
{
    return WalkCrossesOtherShape(grounds, x, y);
}

Optional<std::pair<float, float>> BotHazard::HeldDrop(bool atEnd, bool hadSpot, std::pair<float, float> spot, std::pair<float, float> bot, bool landsClear)
{
    if (!atEnd && landsClear)
        return bot;
    if (!atEnd)
        return {};
    return hadSpot ? spot : bot;
}

void BotHazard::PreferCleanWalks(EscapeQuery const& grounds, std::vector<EscapeSpot>& spots)
{
    std::stable_partition(spots.begin(), spots.end(), [&grounds](EscapeSpot const& spot) { return !WalkCrossesOtherShape(grounds, spot.X, spot.Y); });
}

bool BotHazard::EscapeWalkOutOfGround(EscapeQuery const& query, float x, float y)
{
    for (EscapeShape const& shape : query.Shapes)
        if (!shape.Frontal && std::hypot(x - shape.X, y - shape.Y) <= shape.Radius + query.Clearance)
            return false;
    return !WalkCrossesOtherShape(query, x, y);
}

void BotHazard::NotePendingSweep(Unit const* caster, float reach, float beamHalfAngle, float beamHalfWidthYd, float startBearing,
    float turn, float rateRad, float totalRad, uint32 startsInMs, uint32 spellId)
{
    if (!caster || !caster->IsInWorld() || rateRad <= 0.0f || totalRad <= 0.0f)
        return;
    PendingImpact entry;
    entry.MapId = caster->GetMapId();
    entry.InstanceId = caster->GetInstanceId();
    entry.Caster = caster->GetGUID();
    entry.SpellId = spellId;
    entry.X = caster->GetPositionX();
    entry.Y = caster->GetPositionY();
    entry.Radius = std::max(reach, MIN_RADIUS);
    entry.HalfAngle = totalRad * 0.5f + beamHalfAngle;
    entry.Turn = turn >= 0.0f ? 1.0f : -1.0f;
    entry.SweepStart = Position::NormalizeOrientation(startBearing);
    entry.SweepRate = rateRad;
    entry.SweepTotal = totalRad;
    entry.SweepBeamHalf = beamHalfAngle;
    entry.SweepBeamHalfWidth = std::max(beamHalfWidthYd, 0.0f);
    entry.Facing = Position::NormalizeOrientation(startBearing + entry.Turn * totalRad * 0.5f);
    int64 const now = int64(GameTime::GetGameTimeMS());
    entry.SweepStartMs = now + int64(startsInMs);
    entry.LandsAtMs = entry.SweepStartMs + int64(totalRad / rateRad * 1000.0f);
    std::lock_guard<std::mutex> guard(g_spotLock);
    std::erase_if(g_pendingImpacts, [&entry](PendingImpact const& other)
        { return other.Turn != 0.0f && other.Caster == entry.Caster && other.SpellId == entry.SpellId; });
    entry.Spot = ++g_nextSpot;
    if (!entry.Spot)
        entry.Spot = ++g_nextSpot;
    g_pendingImpacts.push_back(entry);
}

char const* BotHazard::GetSweepPlaceName(SweepPlace place)
{
    switch (place)
    {
        case SweepPlace::OutOfReach: return "out_of_reach";
        case SweepPlace::Behind: return "behind";
        case SweepPlace::NeverSwept: return "never_swept";
        case SweepPlace::Ahead: return "ahead";
        case SweepPlace::Caught: return "caught";
    }
    return "?";
}

BotHazard::SweepEscapeResult BotHazard::SweepEscape(SweepQuery const& query)
{
    SweepEscapeResult result;
    float const dx = query.BotX - query.CasterX;
    float const dy = query.BotY - query.CasterY;
    float const r = std::max(std::sqrt(dx * dx + dy * dy), 1.0f);
    if (r > query.Reach + query.Clearance)
    {
        result.NearEdge = r <= query.Reach + query.Clearance + SWEEP_HOLD_YD;
        return result;
    }
    // The beam's half angle at `radius` from the caster: a box keeps its width at every distance, an arc its angle; the
    // clearance is kept from its edge.
    auto const halfAt = [&](float radius)
    {
        float const half = query.BeamHalfWidthYd > 0.0f ? std::atan2(query.BeamHalfWidthYd, radius) : query.BeamHalfAngle;
        return half + std::min(query.Clearance / radius, 0.5f);
    };
    float const halfHere = halfAt(r);
    // The bot's angle in the beam's frame: 0 at the start bearing, growing the way the beam turns; the beam's own start
    // width (just behind the start) counts as in the sweep.
    float u = BotAngles::WrapPi(query.Turn * (std::atan2(dy, dx) - query.StartBearing));
    if (u < -halfHere)
        u += float(2.0 * M_PI);
    float const p = query.ProgressRad;
    if (u < p - halfHere)
    {
        result.Place = SweepPlace::Behind;
        result.NearEdge = u > p - halfHere - SWEEP_HOLD_RAD;
        return result;
    }
    if (u > query.TotalRad + halfHere)
    {
        result.Place = SweepPlace::NeverSwept;
        result.NearEdge = true;
        return result;
    }
    float const startsIn = float(query.StartsInMs) / 1000.0f;
    float const rate = std::max(query.RateRad, 0.001f);
    auto const at = [&](float angle, float radius)
    {
        float const bearing = query.StartBearing + query.Turn * angle;
        return std::pair<float, float>{ query.CasterX + radius * std::cos(bearing), query.CasterY + radius * std::sin(bearing) };
    };
    result.CatchSec = u <= p + halfHere ? 0.0f : startsIn + (u - p - halfHere) / rate;
    float const outR = query.Reach + query.Clearance + 0.5f;
    // Whether the straight walk to `point` at `speed` is caught: at each yard the beam, turned on by then, covers the spot
    // the bot has reached.
    auto const walkHit = [&](std::pair<float, float> const& point, float speed)
    {
        float const walkYd = std::hypot(point.first - query.BotX, point.second - query.BotY);
        uint32 const steps = std::max(1u, uint32(std::ceil(walkYd)));
        for (uint32 step = 0; step <= steps; ++step)
        {
            float const f = float(step) / float(steps);
            float const qx = query.BotX + (point.first - query.BotX) * f - query.CasterX;
            float const qy = query.BotY + (point.second - query.BotY) * f - query.CasterY;
            float const qr = std::max(std::sqrt(qx * qx + qy * qy), 1.0f);
            if (qr > query.Reach + query.Clearance)
                continue;
            // No torrent before the beam starts: a spot passed by then is not hit.
            float const t = walkYd * f / speed;
            if (t < startsIn)
                continue;
            float const beam = std::min(p + rate * (t - startsIn), query.TotalRad);
            float const qu = BotAngles::WrapPi(query.Turn * (std::atan2(qy, qx) - query.StartBearing) - beam);
            if (std::fabs(qu) <= halfAt(qr))
                return true;
        }
        return false;
    };
    float const spreadR = std::clamp(r + query.SpreadYd, SWEEP_MIN_RADIUS_YD, query.Reach);
    float const behindAngle = std::max(p, 0.0f) - halfAt(spreadR) - 0.02f - query.SpreadRad;
    std::pair<float, float> const behind = at(behindAngle, spreadR);
    std::pair<float, float> const out = at(u - query.SpreadRad, outR + std::fabs(query.SpreadYd));
    // Behind it (across its start edge while it still stands there), past its end bearing at the bot's distance or nearer
    // the caster (a walk inward turns faster round it), or out past its reach: the shortest walk the beam does not catch.
    std::vector<std::pair<float, float>> candidates{ behind, out };
    for (float const fraction : { 1.0f, 0.9f, 0.8f, 0.7f, 0.6f, 0.5f, 0.4f })
    {
        float const radius = spreadR * fraction;
        if (radius < SWEEP_MIN_RADIUS_YD && fraction < 1.0f)
            continue;
        for (float const past : { 0.05f, 0.3f })
            candidates.push_back(at(query.TotalRad + halfAt(radius) + past + query.SpreadRad, radius));
    }
    for (float const speedFactor : { 1.0f, SWEEP_SPEED_BOOST })
    {
        float const speed = std::max(query.SpeedYd, 0.1f) * speedFactor;
        std::vector<std::pair<float, std::pair<float, float>>> clear;
        for (std::pair<float, float> const& point : candidates)
            if (!walkHit(point, speed))
                clear.push_back({ std::hypot(point.first - query.BotX, point.second - query.BotY), point });
        if (clear.empty())
            continue;
        std::stable_sort(clear.begin(), clear.end(), [](auto const& a, auto const& b) { return a.first < b.first; });
        result.Place = SweepPlace::Ahead;
        result.RunSpeedClear = speedFactor == 1.0f;
        // A bot the beam reaches later than its shortest clear walk takes plus SWEEP_LEAVE_SLACK_S stays and fights; the
        // walk is judged again as the beam comes.
        if (result.RunSpeedClear && result.CatchSec > clear.front().first / speed + SWEEP_LEAVE_SLACK_S)
        {
            result.Waiting = true;
            return result;
        }
        for (auto const& entry : clear)
            result.Points.push_back(entry.second);
        return result;
    }
    result.Place = SweepPlace::Caught;
    result.RunSpeedClear = false;
    // Across the beam to just behind its trailing edge, or out past its reach, the shorter first.
    float const acrossYd = r * std::max(u - behindAngle, 0.0f) + std::fabs(spreadR - r);
    if (acrossYd <= outR - r)
    {
        result.Points.push_back(behind);
        result.Points.push_back(out);
    }
    else
    {
        result.Points.push_back(out);
        result.Points.push_back(behind);
    }
    return result;
}

uint32 BotHazard::ImpactLeadMs(Player const* bot, Hazard const& hazard)
{
    float cx = 0.0f;
    float cy = 0.0f;
    GetCentre(hazard, cx, cy);
    float const outYd = std::max(hazard.Radius + bot->GetCombatReach() + COMBAT_SPOT_CLEARANCE - bot->GetExactDist2d(cx, cy), 0.0f);
    float const speed = std::max(bot->GetSpeed(MOVE_RUN), 1.0f);
    return uint32(outYd / speed * 1000.0f) + IMPACT_LEAD_MARGIN_MS;
}

bool BotHazard::ImpactNotDue(Player const* bot, Hazard const& hazard)
{
    if (!hazard.LandsAtMs || !hazard.HasPoint)
        return false;
    return hazard.LandsAtMs - int64(GameTime::GetGameTimeMS()) > int64(ImpactLeadMs(bot, hazard));
}

int32 BotHazard::ImpactDueInMs(Player* bot)
{
    int64 const now = GameTime::GetGameTimeMS();
    // The rotation asks once per spell it weighs: one answer per bot and tick.
    thread_local ObjectGuid t_dueBot;
    thread_local int64 t_dueMs = -1;
    thread_local int32 t_dueIn = -1;
    if (t_dueMs == now && t_dueBot == bot->GetGUID())
        return t_dueIn;
    int32 dueIn = -1;
    for (Hazard const& hazard : CollectShared(bot, SEARCH_RANGE))
    {
        if (!hazard.LandsAtMs || !hazard.HasPoint)
            continue;
        if (GetHazardDistance(bot, hazard) > hazard.Radius + COMBAT_TRIGGER_MARGIN)
            continue;
        int32 const left = int32(std::max<int64>(hazard.LandsAtMs - now - int64(ImpactLeadMs(bot, hazard)), 0));
        if (dueIn < 0 || left < dueIn)
            dueIn = left;
    }
    t_dueBot = bot->GetGUID();
    t_dueMs = now;
    t_dueIn = dueIn;
    return dueIn;
}

int32 BotHazard::EnemyRootLeftMs(Player const* bot)
{
    int32 left = 0;
    for (AuraType const type : { SPELL_AURA_MOD_ROOT, SPELL_AURA_MOD_ROOT_2 })
        for (AuraEffect const* effect : bot->GetAuraEffectsByType(type))
        {
            // Only a root that carries the mechanic ends by a form, a freeing spell or an immunity.
            if (effect->GetCasterGUID() == bot->GetGUID() || !(effect->GetSpellInfo()->GetAllEffectsMechanicMask() & (UI64LIT(1) << MECHANIC_ROOT)))
                continue;
            int32 const duration = effect->GetBase()->GetDuration();
            if (duration < 0)
                return -1;
            left = std::max(left, duration);
        }
    return left;
}

bool BotHazard::HeldInStrike(Player* bot)
{
    int32 const rootLeftMs = EnemyRootLeftMs(bot);
    if (!rootLeftMs)
        return false;
    int64 const now = GameTime::GetGameTimeMS();
    for (Hazard const& hazard : CollectShared(bot, SEARCH_RANGE))
    {
        int64 const strikesAtMs = IsCastArea(hazard) ? hazard.CastEndsAtMs : hazard.HasPoint ? hazard.LandsAtMs : 0;
        if (!strikesAtMs || GetHazardDistance(bot, hazard) > hazard.Radius + COMBAT_TRIGGER_MARGIN)
            continue;
        if (BotRootBreak::Due(true, int32(strikesAtMs - now), ImpactLeadMs(bot, hazard), rootLeftMs))
            return true;
    }
    return BotShelterOrders::HeldOutside(bot, rootLeftMs);
}
