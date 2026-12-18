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

// BotQuestMgr: vehicles and possess, DoUse, summon/scene items, self buffs, scripted events, CastStepSpell, quest-item
// use, rewinds, StopCombat/AvoidHazards, the target layer, the loot queue, RetreatFromFight; and BotWorldIndex.

#include "BotQuestMgr.h"
#include "BotPerf.h"
#include "Loot.h"
#include "BotAI.h"
#include "AreaTrigger.h"
#include "AreaTriggerDataStore.h"
#include "SpellAuraEffects.h"
#include "BotGuideCondition.h"
#include "BotLootMgr.h"
#include "BotMgr.h"
#include "BotRotationMgr.h"
#include "BotWalkValidator.h"
#include "CellImpl.h"
#include "ConditionMgr.h"
#include "Config.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Item.h"
#include "Log.h"
#include <chrono>
#include <map>
#include <mutex>
#include "Map.h"
#include "MotionMaster.h"
#include "MovementDefines.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PhasingHandler.h"
#include "Opcodes.h"
#include "PetPackets.h"
#include "CharmInfo.h"
#include "MoveSplineInit.h"
#include "PathGenerator.h"
#include "Player.h"
#include "Vehicle.h"
#include "WaypointManager.h"
#include "QuestDef.h"
#include "SharedDefines.h"
#include "SmartScriptMgr.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "TemporarySummon.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "Timer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <unordered_map>
#include <cmath>
#include <limits>
#include <mutex>
#include "BotQuestMgrInternal.h"

using namespace BotQuestDetail;



namespace
{

    // Stop this close before using a quest item on its objective target. The
    // quest item's effect is often a short-range spray/cone (Milly's Fire
    // Extinguisher triggers the 80208 "spray water" cone), so the bot has to
    // stand right next to the fire for it to hit. This is just outside the
    // Northshire fire's own 3 yd damage radius.
    constexpr float BOT_QUEST_ITEM_RANGE = 4.0f;
    // The farthest a quest item aimed at a unit is cast from (TryUseQuestItemOnObjective), inside the spell's own range.
    constexpr float BOT_QUEST_ITEM_UNIT_REACH_MAX = 25.0f;
    // How near the step's point a quest item used on its caster is used from.
    constexpr float BOT_QUEST_ITEM_SELF_POINT_RANGE = 5.0f;
    // How near a creature this step's credit item already hit stays the bot's fight when it is not yet in combat with it.
    constexpr float BOT_CREDIT_ITEM_FIGHT_REACH = 40.0f;

    // Re-trying an incomplete quest must not loop forever: after this many
    // rewinds the step is skipped (and the route can move on).
    constexpr uint32 MAX_QUEST_RETRIES = 30;

    /// How many rewinds a quest gets before the route gives up on it when its objective total has
    /// not moved at all. The ledger records the defect on the first watchdog, so three round trips
    /// are enough to tell "slow" from "impossible".
    constexpr uint32 REWINDS_BEFORE_GIVING_UP = 3;
    // Same idea for rewinding the finished route to unresolved quests.
    constexpr uint32 MAX_ROUTE_REWINDS = 8;

    /// The spell (or one it triggers, two levels deep) summons a creature whose template has a vehicle.
    bool SpellSummonsVehicle(uint32 spellId, Difficulty difficulty, uint32 depth = 0)
    {
        SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId, difficulty);
        if (!info)
            return false;
        for (SpellEffectInfo const& effect : info->GetEffects())
            switch (effect.Effect)
            {
                case SPELL_EFFECT_SUMMON:
                    if (CreatureTemplate const* summoned = sObjectMgr->GetCreatureTemplate(uint32(effect.MiscValue)); summoned && summoned->VehicleId)
                        return true;
                    break;
                case SPELL_EFFECT_TRIGGER_SPELL:
                case SPELL_EFFECT_TRIGGER_SPELL_WITH_VALUE:
                case SPELL_EFFECT_FORCE_CAST:
                case SPELL_EFFECT_FORCE_CAST_WITH_VALUE:
                    if (depth < 2 && effect.TriggerSpell && effect.TriggerSpell != spellId
                        && SpellSummonsVehicle(effect.TriggerSpell, difficulty, depth + 1))
                        return true;
                    break;
                // A linked summon aura casts its trigger spell on apply (AuraEffect::HandleLinkedSummon): the Empowered
                // Dragonhawk 237221's click 1224696 summons the vehicle 240226 through 1224705 and seats the clicker.
                case SPELL_EFFECT_APPLY_AURA:
                    if (effect.ApplyAuraName == SPELL_AURA_LINKED_SUMMON && depth < 2 && effect.TriggerSpell
                        && effect.TriggerSpell != spellId && SpellSummonsVehicle(effect.TriggerSpell, difficulty, depth + 1))
                        return true;
                    break;
                default:
                    break;
            }
        return false;
    }

    /// A spellclick that can seat the bot on a vehicle: the creature has a vehicle kit, or its click spell
    /// summons a vehicle. The Scourge Gryphons 29501/29488 at Death's Breach (no VehicleId; 54575/54568 fly the clicker
    /// away) were picked as 12680's ride: five clicks, each 'no vehicle kit', then vehicle_not_seated.
    bool SpellClickSeatsOnVehicle(Creature const* creature, uint32 clickSpell)
    {
        return creature->GetVehicleKit() || SpellSummonsVehicle(clickSpell, creature->GetMap()->GetDifficultyID());
    }
    // A quest item whose own effect credits the caster is cast again at most this often.
    constexpr uint32 ITEM_SELF_CREDIT_RETRY_MS = 10000;
    // A launch from a quest vehicle (Forsaken Catapult 36283's Launch 68659): the seat change, the eject at 1.5 s and the
    // jump at 2.5 s (spell_ioc_launch), then the flight - the bot holds that long before its next vehicle decision.
    constexpr uint32 BOT_VEHICLE_LAUNCH_HOLD_MS = 10000;
    // A quest-vehicle spellclick is sent at most once per interval, and the step gives up after this many
    // clicks that left the bot unseated (Brann's Flying Machine 30134: 512 clicks in 128 s, never seated).
    constexpr uint32 BOT_RIDE_CLICK_INTERVAL_MS = 2000;
    constexpr uint32 BOT_RIDE_CLICK_MAX_UNSEATED = 5;

    // --- Pack retreat ----------------------------------
    // The `step_kills_bot` rows are not a level gap: every target resolves to the bot's own
    // level (`Kurzen Jungle Fighter`: `level 30 (for this bot 19)`, hp x0.488,
    // dmg x0.479) - they are a bot losing a fight at *correctly scaled* content.
    // The shape is a camp, not a mob: the target's neighbours join in (and the
    // assist/rotation only ever answer what is already hitting the bot), so the
    // bot trades blows with two or three scaled humanoids at once, or with one
    // elite, and dies. Self-defence cannot win that; breaking contact can.
    //
    // The retreat is the honest lever (a `creature_template_difficulty` change
    // would be a data lie for content that is fine for a human player at that
    // level): when the fight is going badly - its projection says the
    // bot dies before it kills, or it is below the health floor - the bot walks
    // out of it, holds until it is out of combat and recovered, and the step
    // re-approaches. `step_kills_bot` stays the last resort it was designed to be.
    //
    // A victim that is nearly dead is finished instead: retreating from a fight
    // the bot is winning wastes the kill (and the loot/credit) for nothing.
    constexpr float BOT_RETREAT_FLOOR_PCT = 20.0f;
    constexpr float BOT_RETREAT_FINISH_PCT = 25.0f;
    // Retreats on a step whose fight holds its own goal - its kill target among the attackers, or its point
    // inside the attackers' camp - after which the projection alone no longer starts one (the health floor still does).
    constexpr int32 BOT_RETREAT_OBJECTIVE_RETREATS = 2;
    // How near an attacker, or the home it evades back to, the step's point lies for the fight to hold the step's goal.
    constexpr float BOT_RETREAT_GOAL_CAMP_YD = 20.0f;
    constexpr float BOT_RETREAT_DISTANCE = 40.0f;
    constexpr uint32 BOT_RETREAT_MAX_MS = 20000;
    // How often the regroup walk is re-aimed while the bot is still being
    // chased: a blocked spline leaves the point generator installed but
    // motionless, so the destination is extended along the same direction and
    // re-issued, and the bot keeps opening the gap.
    constexpr uint32 BOT_RETREAT_REAIM_MS = 3000;
    // How often the hold is logged while the bot is out of the fight and
    // regenerating (the interesting wait, and the A/B's evidence).
    constexpr uint32 BOT_RETREAT_HOLD_LOG_MS = 2000;

    // --- A retreat that reaches a *safe* place -----------
    // A retreat only works when it ends out of the fight and recovered. A break-off that
    // runs out its budget hands the step back below the health floor or with an attacker still
    // on the bot, and the step action resumed there walks it straight back into the fight.
    //
    // Walking 40 yd along the line away from the attackers' centre fails two ways:
    //
    // - The line is chosen *geometrically*, so it can run the bot into a
    //   creature that is not in the fight yet (the escape line of quest 26743's
    //   `kill Bloodscalp Scavenger` step runs into a `River Crocolisk`, entry 1150, which
    //   joins the chasers).
    // - A re-aim that follows a walk which did *not* move the bot re-issues
    //   (almost) the same destination, and `MoveTo`'s de-duplication then skips
    //   it: the bot keeps aiming at the same blocked point while still in the fight.
    //
    // So the candidate escape points are scored and the one that does not *add* an
    // attacker is taken.
    /// How far around a candidate escape point a creature that is not already
    /// attacking the bot makes that point unsafe. 0 disables the preference
    /// (the plain straight-away line).
    constexpr float BOT_RETREAT_SAFE_RADIUS = 30.0f;
    /// How far the bot must have moved since the previous re-aim for the escape
    /// line to count as walkable. Below it the line is blocked and the direction
    /// is re-chosen.
    constexpr float BOT_RETREAT_PROGRESS_YD = 2.0f;

    /// how many living, attackable creatures stand within
    /// \a radius of (x, y) that are *not* already attacking the bot - i.e. how
    /// many the bot would *add* to its fight by running there. The retreat prefers a point that scores 0
    /// (a `River Crocolisk` on the escape line of the 26743 camp step). A radius of 0 scores
    /// 0, which leaves the straight-away line.
    uint32 CountNewHostiles(Player* bot, float x, float y, float radius)
    {
        if (radius <= 0.0f)
            return 0;

        std::vector<ObjectGuid> engaged;
        for (Unit* attacker : bot->getAttackers())
            if (attacker)
                engaged.push_back(attacker->GetGUID());

        struct NewHostileCheck
        {
            Player* Bot;
            float X;
            float Y;
            float RadiusSq;
            std::vector<ObjectGuid> const* Engaged;

            bool operator()(Unit* unit) const
            {
                Creature* const creature = unit ? unit->ToCreature() : nullptr;
                if (!creature || !creature->IsAlive())
                    return false;

                // Already on the bot: it is part of the fight being left, not a
                // reason the escape point is worse.
                if (std::find(Engaged->begin(), Engaged->end(), creature->GetGUID()) != Engaged->end())
                    return false;

                float const dx = creature->GetPositionX() - X;
                float const dy = creature->GetPositionY() - Y;
                if (dx * dx + dy * dy > RadiusSq)
                    return false;

                if (CreatureTemplate const* const info = creature->GetCreatureTemplate())
                    if (info->type == CREATURE_TYPE_CRITTER || info->type == CREATURE_TYPE_TOTEM
                        || info->type == CREATURE_TYPE_NON_COMBAT_PET)
                        return false;

                return Bot->IsValidAttackTarget(creature);
            }
        } check{ bot, x, y, radius * radius, &engaged };

        std::vector<Unit*> units;
        Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), units, check);
        Cell::VisitAllObjects(x, y, bot->GetMap(), searcher, radius);

        return uint32(units.size());
    }

    /// the point a break-off runs to. The ideal is still the
    /// line away from the attackers' centre, but it is only the *first candidate*:
    /// turns of +/-45/90/135 degrees are tried after it (never 180, which is back
    /// into the pack), and the first candidate with no creature that is not
    /// already on the bot within `Bot.Retreat.SafeRadius` wins. \a avoidIdeal drops
    /// the straight-away candidate, which is what a re-aim whose walk did not move
    /// the bot needs: the line it is on is blocked. Returns how many new hostiles
    /// the chosen point still has (0 when the preference is off).
    /// Whether (x, y, z) is in magma or slime, the liquids that deal environmental damage.
    bool IsHarmfulLiquidAt(Player* bot, float x, float y, float z)
    {
        LiquidData data;
        ZLiquidStatus const status = bot->GetMap()->GetLiquidStatus(bot->GetPhaseShift(), x, y, z, {}, &data,
            bot->GetCollisionHeight());
        return status != LIQUID_MAP_NO_WATER
            && data.type_flags.HasFlag(map_liquidHeaderTypeFlags::Magma | map_liquidHeaderTypeFlags::Slime);
    }

    /// The retreat line walked from the bot along (dirX, dirY) for \a distance with the walk validator
    /// following the ground (BotWalkValidator::Options::FollowGround). The end point is on the floor the bot walks:
    /// `UpdateAllowedPositionZ` at a point inside rock has no vmap floor and falls back to the ADT heightmap
    /// hundreds of yards under a cave. Reach is the distance walked before a wall, a ledge or a missing floor
    /// stops the line. A bot the validator does not judge (swimming, flying, a transport, a hover start) keeps
    /// the plain point and the full reach.
    struct RetreatLine
    {
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        float Reach = 0.0f;
        float OldZ = 0.0f;      // the UpdateAllowedPositionZ height at the line's end, for the diag
        uint64 Us = 0;
        bool Traced = false;
    };

    RetreatLine TraceRetreatLine(Player* bot, float dirX, float dirY, float distance)
    {
        RetreatLine line;
        line.X = bot->GetPositionX() + dirX * distance;
        line.Y = bot->GetPositionY() + dirY * distance;
        line.Z = bot->GetPositionZ();
        bot->UpdateAllowedPositionZ(line.X, line.Y, line.Z);
        line.OldZ = line.Z;
        line.Reach = distance;
        if (!BotWalkValidator::AppliesTo(bot))
            return line;

        Movement::PointsArray path;
        path.push_back(G3D::Vector3(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()));
        path.push_back(G3D::Vector3(line.X, line.Y, line.Z));
        BotWalkValidator::Options options;
        options.FollowGround = true;
        BotWalkValidator::Result const walk = BotWalkValidator::Validate(bot, path, options);
        line.Us = walk.Ns / 1000;
        if (!walk.Validated)
            return line;

        line.Traced = true;
        line.X = walk.EndX;
        line.Y = walk.EndY;
        line.Z = walk.EndZ;
        line.Reach = walk.WalkedYd;
        return line;
    }

    uint32 PickRetreatPoint(Player* bot, float idealDirX, float idealDirY, float distance, bool avoidIdeal,
        float& outX, float& outY, float& outZ, float& outDirX, float& outDirY)
    {
        float const safeRadius = std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Retreat.SafeRadius", BOT_RETREAT_SAFE_RADIUS));

        float const offsets[] = { 0.0f, 45.0f, -45.0f, 90.0f, -90.0f, 135.0f, -135.0f };

        bool haveBest = false;
        bool bestOpen = false;
        bool bestHarmful = false;
        uint32 bestScore = 0;

        for (float const offset : offsets)
        {
            if (avoidIdeal && offset == 0.0f)
                continue;

            float const angle = offset * float(M_PI) / 180.0f;
            float const cosA = std::cos(angle);
            float const sinA = std::sin(angle);
            float const dirX = idealDirX * cosA - idealDirY * sinA;
            float const dirY = idealDirX * sinA + idealDirY * cosA;

            // A line off a terrace's edge lands on the street below (the Gilneas cathedral square,
            // 12.6 yd under the z 29.2 stalker terrace); the bot drops there, re-approaches the step from under
            // the ledge and engages creatures it has no line of sight to and no chase path up to. The
            // line is walked on the bot's own floor (TraceRetreatLine), so its end is a point the bot reaches,
            // never the heightmap under a cave. A line that stops at a wall or a ledge within half the distance
            // loses to one that opens the gap; the hostile count ranks the points within each group.
            RetreatLine const line = TraceRetreatLine(bot, dirX, dirY, distance);
            float const x = line.X;
            float const y = line.Y;
            float const z = line.Z;
            bool const open = line.Reach >= distance * 0.5f;
            BotEvent("Combat", "retreat", "line").Bot(bot).Real("dir_x", dirX).Real("dir_y", dirY).Real("from_x", bot->GetPositionX())
                .Real("from_y", bot->GetPositionY()).Real("from_z", bot->GetPositionZ()).Real("old_z", line.OldZ).Bool("traced", line.Traced)
                .Real("z", z).Real("x", x).Real("y", y).Real("reach", line.Reach).UInt("us", line.Us).Emit();

            uint32 const score = CountNewHostiles(bot, x, y, safeRadius);

            // A point in lava or slime loses to any point out of it.
            bool const harmful = IsHarmfulLiquidAt(bot, x, y, z);

            if (!haveBest || (bestHarmful && !harmful) || (harmful == bestHarmful
                && ((open && !bestOpen) || (open == bestOpen && score < bestScore))))
            {
                haveBest = true;
                bestHarmful = harmful;
                bestOpen = open;
                bestScore = score;
                outX = x;
                outY = y;
                outZ = z;
                outDirX = dirX;
                outDirY = dirY;
            }

            if (score == 0 && open && !harmful)
                break;              // nothing new on this line, opening the gap: it is the point
        }

        return bestScore;
    }

    /// The spell a quest item's on-use should actually put on the objective.
    /// Some items are self periodic-trigger wrappers: Milly's Fire Extinguisher
    /// casts 80199, a 1 s aura on the caster that triggers the 80208 "spray
    /// water" cone. The triggered spell is what hits the target and fires the
    /// SmartAI, so it is aimed at the objective directly. Items with a normal
    /// on-use spell return the on-use spell unchanged.
    uint32 GetQuestItemCastSpell(Item* item, uint32 onUseSpell)
    {
        if (!item || !onUseSpell)
            return onUseSpell;

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(onUseSpell, DIFFICULTY_NONE);
        if (!spellInfo)
            return onUseSpell;

        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if (!effect.IsEffect())
                continue;
            if (effect.ApplyAuraName != SPELL_AURA_PERIODIC_TRIGGER_SPELL
                && effect.ApplyAuraName != SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE)
                continue;
            // An aura put on a creature the spell picks by entry reaches its target itself: the item is used.
            if (effect.TargetA.GetTarget() == TARGET_UNIT_NEARBY_ENTRY || effect.TargetB.GetTarget() == TARGET_UNIT_NEARBY_ENTRY)
                return onUseSpell;
            if (effect.TriggerSpell)
                return effect.TriggerSpell;
        }

        return onUseSpell;
    }

    /// How many uses of a self-buff item may end without its aura before the row fails (or the keep-up
    /// stops trying on this row), and how long after a use the aura is waited for.
    constexpr uint32 SELF_BUFF_MAX_FAILS = 3;
    constexpr uint32 SELF_BUFF_CONFIRM_MS = 3 * IN_MILLISECONDS;

    /// Consecutive landed uses (SPELL_CAST_OK) of a quest item on its target without the quest's objective
    /// total rising before the step fails. The credit of a projectile spell lands before the next use's 1500 ms
    /// throttle twice over, so six uses with no progress mean nothing credits.
    constexpr uint32 ITEM_USE_MAX_LANDED_NO_CREDIT = 6;

    /// The spell of a *self-buff use* row - a `use` row whose complete condition holds a non-negated
    /// `aura` leaf equal to its item's own on-use spell (ItemTemplate effects): the row is done on that aura, which
    /// the item puts on the bot itself. 0 for every other row (a targeted use: the item's spell differs from the
    /// buff the guide waits for, or the row has no aura condition).
    uint32 SelfBuffUseSpell(BotGuideStep const& step)
    {
        if (step.Action != BotGuideAction::Use || !step.ItemId || !step.HasComplete)
            return 0;
        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(step.ItemId);
        if (!proto)
            return 0;
        for (ItemEffectEntry const* effect : proto->Effects)
        {
            if (!effect || effect->TriggerType != ITEM_SPELLTRIGGER_ON_USE || effect->SpellID <= 0)
                continue;
            for (BotGuideStepCondition const& c : step.Conditions)
                if (c.StepRole == BotGuideStepCondition::Role::Complete && c.KindId == BotGuideCondKind::Aura && !c.Negate
                    && c.HasArg1 && c.Arg1 == effect->SpellID && sSpellMgr->GetSpellInfo(uint32(effect->SpellID), DIFFICULTY_NONE))
                    return uint32(effect->SpellID);
        }
        return 0;
    }

    /// The bot's copy of a self-buff item whose on-use spell is \a spellId (any item class: a potion is
    /// not always ITEM_CLASS_QUEST), or nullptr.
    Item* FindSelfBuffItem(Player* bot, uint32 itemId, uint32 spellId)
    {
        Item* found = nullptr;
        bot->ForEachItem(ItemSearchLocation::Inventory, [&](Item* item) -> ItemSearchCallbackResult
        {
            if (found || !item || item->GetEntry() != itemId)
                return ItemSearchCallbackResult::Continue;
            for (ItemEffectEntry const* effect : item->GetEffects())
                if (effect->TriggerType == ITEM_SPELLTRIGGER_ON_USE && uint32(effect->SpellID) == spellId)
                {
                    found = item;
                    return ItemSearchCallbackResult::Stop;
                }
            return ItemSearchCallbackResult::Continue;
        });
        return found;
    }

    /// The item's use on the bot itself, as Player::CastItemUseSpell does it, with the core's answer
    /// (Spell::prepare runs CheckCast - location, cooldown, combat, mount - and returns its result).
    SpellCastResult CastSelfBuffItem(Player* bot, Item* item, SpellInfo const* spellInfo)
    {
        Spell* spell = new Spell(bot, spellInfo, TRIGGERED_NONE);
        spell->m_fromClient = true;
        spell->m_CastItem = item;
        SpellCastTargets targets;
        targets.SetUnitTarget(bot);
        return spell->prepare(targets);
    }

    /// An item's on-use spell cast on \a targets as Player::CastItemUseSpell does it, but with the core's
    /// SpellCastResult (CheckCast: spell focus, range, line of sight, mount ...). SPELL_FAILED_UNKNOWN when the item
    /// does not carry the spell as an on-use effect.
    SpellCastResult CastItemUseSpellResult(Player* bot, Item* item, uint32 spellId, SpellCastTargets const& targets)
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        if (!spellInfo)
            return SPELL_FAILED_UNKNOWN;
        // The core's own validity test (Player::CastItemUseSpell): an on-use item effect on a non-legacy item,
        // else an enchantment's USE_SPELL.
        bool valid = false;
        if (!item->GetTemplate()->HasFlag(ITEM_FLAG_LEGACY))
            valid = std::ranges::any_of(item->GetEffects(), [spellId](ItemEffectEntry const* effect)
            {
                return effect->SpellID == int32(spellId) && effect->TriggerType == ITEM_SPELLTRIGGER_ON_USE;
            });
        if (!valid)
            for (uint8 slot = 0; slot < MAX_ENCHANTMENT_SLOT && !valid; ++slot)
                if (SpellItemEnchantmentEntry const* enchant = sSpellItemEnchantmentStore.LookupEntry(item->GetEnchantmentId(EnchantmentSlot(slot))))
                    for (uint8 e = 0; e < MAX_ITEM_ENCHANTMENT_EFFECTS; ++e)
                        if (enchant->Effect[e] == ITEM_ENCHANTMENT_TYPE_USE_SPELL && enchant->EffectArg[e] == spellId)
                            valid = true;
        if (!valid)
            return SPELL_FAILED_UNKNOWN;
        Spell* spell = new Spell(bot, spellInfo, TRIGGERED_NONE);
        spell->m_fromClient = true;
        spell->m_CastItem = item;
        return spell->prepare(targets);
    }

    /// The explicit targets of an item spell used on \a target. A spell whose explicit mask takes a unit gets
    /// \a target; one that takes only a destination (65455 Nature's Fury: TARGET_DEST_DEST with a 3-yd
    /// TARGET_UNIT_DEST_AREA_ENEMY) gets \a target's position, because with neither Spell::InitExplicitTargets puts the
    /// destination on the caster. A spell taking neither gets \a target as its unit when \a unitByDefault, else nothing.
    /// \a destYd is the destination's distance to \a caster, or a negative value when the targets carry no destination.
    SpellCastTargets ItemSpellTargetsAt(Unit const* caster, SpellInfo const* spellInfo, Unit* target, bool unitByDefault, float& destYd)
    {
        SpellCastTargets targets;
        destYd = -1.0f;
        uint32 const mask = spellInfo->GetExplicitTargetMask();
        if (mask & TARGET_FLAG_UNIT_MASK)
            targets.SetUnitTarget(target);
        else if (mask & TARGET_FLAG_DEST_LOCATION)
        {
            targets.SetDst(*target);
            destYd = caster->GetDistance(*target);
        }
        else if (unitByDefault)
            targets.SetUnitTarget(target);
        return targets;
    }

    /// The creature entries an item spell's own target selection accepts: an effect's `conditions`
    /// (CONDITION_OBJECT_ENTRY_GUID on a unit) name where the item works (51769 Emblazon Runeblade ->
    /// 28481 Runeforge; 79436 Wake Harvest Golem -> 42381; 65455 Nature's Fury -> 2002-2005), whatever the
    /// effect's target type.
    std::vector<uint32> SpellConditionCreatureEntries(SpellInfo const* spellInfo)
    {
        std::vector<uint32> entries;
        if (!spellInfo)
            return entries;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if (!effect.IsEffect() || !effect.ImplicitTargetConditions)
                continue;
            for (Condition const& condition : *effect.ImplicitTargetConditions)
                if (condition.ConditionType == CONDITION_OBJECT_ENTRY_GUID && condition.ConditionValue1 == TYPEID_UNIT
                    && condition.ConditionValue2 && !condition.NegativeCondition
                    && std::find(entries.begin(), entries.end(), condition.ConditionValue2) == entries.end())
                    entries.push_back(condition.ConditionValue2);
        }
        // A spell whose explicit unit target (TARGET_UNIT_TARGET_ANY) is not filtered by the effect's own conditions
        // (SourceType 13 is not evaluated for an explicit target) is limited by its CONDITION_SOURCE_TYPE_SPELL rows:
        // Spell::CheckCast tests them against ConditionTarget 1, the explicit object target (85144 Gather Liquid
        // Sample -> Blighted Surge 8519 / Plague Ravager 8520).
        if (ConditionContainer const* castConditions = sConditionMgr->GetConditionsForNotGroupedEntry(CONDITION_SOURCE_TYPE_SPELL, spellInfo->Id))
            for (Condition const& condition : *castConditions)
                if (condition.ConditionTarget == 1 && condition.ConditionType == CONDITION_OBJECT_ENTRY_GUID
                    && condition.ConditionValue1 == TYPEID_UNIT && condition.ConditionValue2 && !condition.NegativeCondition
                    && std::find(entries.begin(), entries.end(), condition.ConditionValue2) == entries.end())
                    entries.push_back(condition.ConditionValue2);
        return entries;
    }

    /// An action bar an item spell puts on its caster: the spell whose SPELL_AURA_OVERRIDE_SPELLS aura carries it and
    /// the OverrideSpellData id (Wulferd's Award-Winning Camera: 372822 -> TRIGGER_SPELL 372817 -> OverrideSpellData
    /// 2144, whose one spell is 372815 Catalog).
    struct ItemOverrideBar
    {
        uint32 AuraSpell = 0;
        uint32 OverrideId = 0;
    };

    /// The override bars \a spellInfo applies to its caster, directly or through the spells it triggers or forces
    /// (TRIGGER_SPELL, FORCE_CAST), up to three links deep.
    void CollectItemOverrideBars(SpellInfo const* spellInfo, std::vector<ItemOverrideBar>& bars, uint32 depth = 0)
    {
        if (!spellInfo || depth > 3)
            return;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if (effect.IsAura(SPELL_AURA_OVERRIDE_SPELLS) && effect.MiscValue > 0
                && sOverrideSpellDataStore.LookupEntry(uint32(effect.MiscValue)))
                bars.push_back({ spellInfo->Id, uint32(effect.MiscValue) });
            else if ((effect.Effect == SPELL_EFFECT_TRIGGER_SPELL || effect.Effect == SPELL_EFFECT_FORCE_CAST) && effect.TriggerSpell)
                CollectItemOverrideBars(sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE), bars, depth + 1);
        }
    }

    /// True when \a events has a SMART_EVENT_SPELLHIT row for \a spellId (or any spell) that ends in
    /// SMART_ACTION_CALL_KILLEDMONSTER for \a creditEntry, directly or through its link chain.
    bool EventsCreditSpellHit(SmartAIEventList const& events, uint32 spellId, uint32 creditEntry)
    {
        auto credits = [creditEntry](SmartScriptHolder const& holder)
        {
            return holder.action.type == SMART_ACTION_CALL_KILLEDMONSTER && holder.action.killedMonster.creature == creditEntry;
        };
        for (SmartScriptHolder const& holder : events)
        {
            if (holder.event.type != SMART_EVENT_SPELLHIT || (holder.event.spellHit.spell && holder.event.spellHit.spell != spellId))
                continue;
            if (credits(holder))
                return true;
            uint32 link = holder.link;
            for (uint32 hop = 0; link && hop < 8; ++hop)
            {
                auto next = std::find_if(events.begin(), events.end(),
                    [link](SmartScriptHolder const& e) { return e.event_id == link; });
                if (next == events.end())
                    break;
                if (credits(*next))
                    return true;
                link = next->link;
            }
        }
        return false;
    }

    /// The script a spawned creature runs: its own per-spawn script (entryorguid = -spawnId) replaces the entry's.
    SmartAIEventList SpawnScript(uint32 entry, ObjectGuid::LowType spawnId)
    {
        SmartAIEventList events = spawnId ? sSmartScriptMgr->GetScript(-int32(spawnId), SMART_SCRIPT_TYPE_CREATURE) : SmartAIEventList();
        return events.empty() ? sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE) : events;
    }

    /// True when this spawned creature's SmartAI credits \a creditEntry on a hit of \a spellId.
    bool CreatureSpellHitCredits(Creature const* creature, uint32 spellId, uint32 creditEntry)
    {
        if (!creature || !creature->GetCreatureTemplate() || creature->GetCreatureTemplate()->AIName != "SmartAI")
            return false;
        return EventsCreditSpellHit(SpawnScript(creature->GetEntry(), creature->GetSpawnId()), spellId, creditEntry);
    }

    /// The spawns that carry their own SmartAI script (entryorguid = -spawnId), by creature entry: built once from the
    /// creature spawns, so a per-spawn credit lookup does not walk every spawn of the world on each use.
    std::unordered_map<uint32, std::vector<ObjectGuid::LowType>> const& SpawnsWithOwnScript()
    {
        static std::unordered_map<uint32, std::vector<ObjectGuid::LowType>> const index = []
        {
            std::unordered_map<uint32, std::vector<ObjectGuid::LowType>> built;
            for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
                if (!sSmartScriptMgr->GetScript(-int32(spawnId), SMART_SCRIPT_TYPE_CREATURE).empty())
                    built[data.id].push_back(spawnId);
            return built;
        }();
        return index;
    }

    /// True when creature \a entry's SmartAI, or the per-spawn script of one of its spawns, has a SMART_EVENT_SPELLHIT
    /// row for \a spellId (or any spell) that ends in SMART_ACTION_CALL_KILLEDMONSTER for \a creditEntry, directly or
    /// through its link chain.
    bool SpellHitCreditsEntry(uint32 entry, uint32 spellId, uint32 creditEntry)
    {
        CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(entry);
        if (!creatureTemplate || creatureTemplate->AIName != "SmartAI")
            return false;
        if (EventsCreditSpellHit(sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE), spellId, creditEntry))
            return true;
        auto const spawns = SpawnsWithOwnScript().find(entry);
        if (spawns == SpawnsWithOwnScript().end())
            return false;
        for (ObjectGuid::LowType const spawnId : spawns->second)
            if (EventsCreditSpellHit(sSmartScriptMgr->GetScript(-int32(spawnId), SMART_SCRIPT_TYPE_CREATURE), spellId, creditEntry))
                return true;
        return false;
    }

    /// The creature entries an item spell reaches through the trap it places: the spell, or a spell it
    /// triggers (SPELL_EFFECT_TRIGGER_SPELL / TRIGGER_MISSILE), summons a GAMEOBJECT_TYPE_TRAP whose own spell's
    /// conditions name them (39253 Gift of the Harvester: 52481 -> 52482 places 190769, whose 52479 works on Scarlet
    /// Miner 28819 / 28822). Empty when no such chain exists.
    std::vector<uint32> TrapSpellCreatureEntries(SpellInfo const* spellInfo, uint32 depth = 0)
    {
        std::vector<uint32> entries;
        if (!spellInfo || depth > 2)
            return entries;
        auto add = [&entries](std::vector<uint32> const& more)
        {
            for (uint32 entry : more)
                if (std::find(entries.begin(), entries.end(), entry) == entries.end())
                    entries.push_back(entry);
        };
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            switch (effect.Effect)
            {
                case SPELL_EFFECT_TRIGGER_SPELL:
                case SPELL_EFFECT_TRIGGER_MISSILE:
                    if (effect.TriggerSpell)
                        add(TrapSpellCreatureEntries(sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE), depth + 1));
                    break;
                case SPELL_EFFECT_TRANS_DOOR:
                case SPELL_EFFECT_SUMMON_OBJECT_WILD:
                case SPELL_EFFECT_SUMMON_OBJECT_SLOT1:
                {
                    GameObjectTemplate const* go = effect.MiscValue > 0 ? sObjectMgr->GetGameObjectTemplate(uint32(effect.MiscValue)) : nullptr;
                    if (go && go->type == GAMEOBJECT_TYPE_TRAP && go->trap.spell)
                        if (SpellInfo const* trapSpell = sSpellMgr->GetSpellInfo(go->trap.spell, DIFFICULTY_NONE))
                            add(SpellConditionCreatureEntries(trapSpell));
                    break;
                }
                default:
                    break;
            }
        }
        return entries;
    }

    /// Creature entries a spell summons as the caster's own creature (SPELL_EFFECT_SUMMON whose
    /// SummonProperties are not SUMMON_CATEGORY_WILD: a minion, guardian, pet or ally that follows its owner -
    /// 52490 makes Scarlet Ghoul 28845 under properties 494, control 1). Built once.
    bool CreatureIsSummonedAsOwned(uint32 entry)
    {
        static std::unordered_set<uint32> const owned = []
        {
            std::unordered_set<uint32> built;
            sSpellMgr->ForEachSpellInfo([&](SpellInfo const* spellInfo)
            {
                for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                {
                    if (effect.Effect != SPELL_EFFECT_SUMMON || effect.MiscValue <= 0)
                        continue;
                    SummonPropertiesEntry const* properties = sSummonPropertiesStore.LookupEntry(uint32(effect.MiscValueB));
                    if (properties && properties->Control != SUMMON_CATEGORY_WILD)
                        built.insert(uint32(effect.MiscValue));
                }
            });
            return built;
        }();
        return owned.contains(entry);
    }

    /// The open MONSTER objective of \a quest whose creature the world never places, that a kill-credit spell
    /// credits and that a spell summons as its caster's own (12698's Scarlet Ghoul 28845), or null. Shared by the item
    /// use that makes the summons and the turn-in rewind that must go back to it.
    QuestObjective const* FindOpenOwnedSummonObjective(Player* bot, Quest const* quest)
    {
        for (QuestObjective const& o : quest->GetObjectives())
        {
            if (o.Type != QUEST_OBJECTIVE_MONSTER || o.ObjectID <= 0 || bot->GetQuestObjectiveData(o) >= o.Amount)
                continue;
            uint32 const entry = uint32(o.ObjectID);
            if (CreatureEntryIsSpawned(entry) || !GetSpellCreditIndex().contains(entry) || !CreatureIsSummonedAsOwned(entry))
                continue;
            return &o;
        }
        return nullptr;
    }

    /// How far from its owner a summon still counts as following it. One left behind (stuck on the path, or
    /// still fighting a Scarlet Ghost at the mine) never reaches the giver's credit radius (Gothik: 10 yd), so it is not
    /// counted: the bot makes another instead of waiting at the giver for it.
    constexpr float OWNED_SUMMON_FOLLOW_YD = 30.0f;

    uint32 CountLivingOwnedSummons(Player* bot, uint32 entry)
    {
        uint32 have = 0;
        std::list<TempSummon*> owned;
        bot->GetAllMinionsByEntry(owned, entry);
        for (TempSummon* summon : owned)
            if (summon->IsAlive() && bot->IsWithinDistInMap(summon, OWNED_SUMMON_FOLLOW_YD))
                ++have;
        return have;
    }

    /// FindNearestOfEntries (alive, any faction) preferring a creature not in \a skip - the ones this step's
    /// item use already landed on. With none of those left it falls back to the nearest one: a creature whose credit
    /// repeats takes every use (28521 Nass, the one summon 12630's item is used on 10 times), and one that is spent
    /// ends the step through NoteItemUseResult's no-credit streak. A creature in \a never (one this step's walk did not
    /// close on, ItemUseApproachStalled) is never returned, the fallback included: with only those left the answer
    /// is nullptr, the callers' no-target path.
    Creature* FindNearestOfEntriesExcept(Player* bot, std::vector<uint32> const& entries, float range, std::set<ObjectGuid> const* skip,
        std::set<ObjectGuid> const* never = nullptr)
    {
        if ((!skip || skip->empty()) && (!never || never->empty()))
            return FindNearestOfEntries(bot, entries, range, /*attackableOnly*/ false);
        Creature* best = nullptr;
        Creature* fallback = nullptr;
        float bestDistance = 0.0f;
        float fallbackDistance = 0.0f;
        for (Creature* creature : CreaturesOfEntries(bot, entries, range))
        {
            if (!creature->IsAlive() || !creature->IsInWorld() || (never && never->count(creature->GetGUID())))
                continue;
            float const distance = bot->GetDistance(creature);
            if (!fallback || distance < fallbackDistance)
            {
                fallback = creature;
                fallbackDistance = distance;
            }
            if (skip && skip->count(creature->GetGUID()))
                continue;
            if (!best || distance < bestDistance)
            {
                best = creature;
                bestDistance = distance;
            }
        }
        return best ? best : fallback;
    }

    /// The nearest living creature within \a range wearing \a aura and not \a excludeAura, any entry, skipping those in
    /// \a never (ones an item-use walk did not close on).
    Creature* FindNearestWearingAura(Player* bot, uint32 aura, uint32 excludeAura, float range, std::set<ObjectGuid> const* never)
    {
        FindCreatureOptions options;
        options.AuraSpellId = aura;
        options.IsAlive = FindCreatureAliveState::Alive;
        std::list<Creature*> creatures;
        bot->GetCreatureListWithOptionsInGrid(creatures, range, options);
        Creature* best = nullptr;
        float bestDistance = 0.0f;
        for (Creature* creature : creatures)
        {
            if (!creature->IsInWorld() || (never && never->count(creature->GetGUID()))
                || (excludeAura && creature->HasAura(excludeAura)))
                continue;
            float const distance = bot->GetDistance(creature);
            if (!best || distance < bestDistance)
            {
                best = creature;
                bestDistance = distance;
            }
        }
        return best;
    }

    /// An item-use walk to one creature whose distance does not drop a yard below its best for this long gives that
    /// creature up (ItemUseApproachStalled). Well inside the quest walk's own watchdog (ROUTED_WALK_STALL_MS), whose
    /// fire opens a routed trip that ends the step with hop_failed when the creature has no path to it.
    constexpr uint32 ITEM_USE_APPROACH_STALL_MS = 20000;
    static_assert(ITEM_USE_APPROACH_STALL_MS < BotRoutedWalk::ROUTED_WALK_STALL_MS);
    /// A gap this long between two ticks of one item-use walk (another action had the bot) starts its watch over.
    constexpr uint32 ITEM_USE_APPROACH_GAP_MS = 5000;

    /// A refusal that passes with the bot's next tick (position, motion, cooldown) and does not count
    /// toward the item-use bound; the others (spell focus missing, bad target, ...) repeat until the data changes.
    bool IsTransientItemUseResult(SpellCastResult result)
    {
        switch (result)
        {
            case SPELL_FAILED_LINE_OF_SIGHT:
            case SPELL_FAILED_OUT_OF_RANGE:
            case SPELL_FAILED_MOVING:
            case SPELL_FAILED_NOT_MOUNTED:
            case SPELL_FAILED_NOT_READY:
            case SPELL_FAILED_SPELL_IN_PROGRESS:
            case SPELL_FAILED_AFFECTING_COMBAT:
            case SPELL_FAILED_INTERRUPTED:
            case SPELL_FAILED_STUNNED:
            case SPELL_FAILED_NOT_STANDING:
                return true;
            default:
                return false;
        }
    }

    /// The objectives (QuestObjective::ID) of \a quest that a quest item's spell credits
    /// through an effect of its own - KILL_CREDIT/KILL_CREDIT2/SUMMON/SUMMON_OBJECT_WILD/QUEST_COMPLETE
    /// whose MiscValue is the objective's ObjectID, or CREATE_ITEM of an ITEM objective's item - over the on-use spell and the spell it actually
    /// casts (a periodic-trigger wrapper's triggered spell). \a selfCast: such an effect targets the
    /// caster (`TARGET_UNIT_CASTER`), so the spell is cast without a target. Empty when the credit is
    /// not a spell effect (the extinguisher's spray is credited by the fire trigger's SmartAI).
    void GetItemCreditedObjectives(uint32 onUseSpell, uint32 castSpell, Quest const* quest,
        std::vector<uint32>& objectiveIds, bool& selfCast)
    {
        objectiveIds.clear();
        selfCast = false;
        if (!quest)
            return;

        for (uint32 spellId : { onUseSpell, castSpell })
        {
            SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
            if (!spellInfo)
                continue;
            for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            {
                // A created item credits the quest's ITEM objective naming it; the other effects name their
                // objective's ObjectID in MiscValue.
                bool const createsItem = effect.Effect == SPELL_EFFECT_CREATE_ITEM;
                switch (effect.Effect)
                {
                    case SPELL_EFFECT_KILL_CREDIT:
                    case SPELL_EFFECT_KILL_CREDIT2:
                    case SPELL_EFFECT_SUMMON:
                    case SPELL_EFFECT_SUMMON_OBJECT_WILD:
                    case SPELL_EFFECT_QUEST_COMPLETE:
                    case SPELL_EFFECT_CREATE_ITEM:
                        break;
                    default:
                        continue;
                }
                for (QuestObjective const& objective : quest->GetObjectives())
                {
                    if (createsItem ? (objective.Type != QUEST_OBJECTIVE_ITEM || effect.ItemType != uint32(objective.ObjectID))
                        : uint32(effect.MiscValue) != uint32(objective.ObjectID))
                        continue;
                    if (std::find(objectiveIds.begin(), objectiveIds.end(), objective.ID) == objectiveIds.end())
                        objectiveIds.push_back(objective.ID);
                    if (effect.TargetA.GetTarget() == TARGET_UNIT_CASTER)
                        selfCast = true;
                }
            }
        }
    }

    /// True when \a entry is the target of an incomplete MONSTER objective of
    /// \a questId. Used to let the bot approach a fire it has to extinguish
    /// instead of fleeing it as a ground hazard.
    bool IsIncompleteQuestObjectiveCreature(Player* bot, uint32 questId, uint32 entry)
    {
        if (!bot || !questId || !entry)
            return false;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_MONSTER)
                continue;
            if (uint32(objective.ObjectID) != entry)
                continue;
            if (bot->GetQuestObjectiveData(objective) < objective.Amount)
                return true;
        }

        return false;
    }
    char const* const PROBLEM_VEHICLE_NOT_SEATED = "vehicle_not_seated";   // ride spellclicks that never seat the bot
    char const* const PROBLEM_QUEST_ITEM_MISSING = "quest_item_missing";
    /// A `cast` step whose spell cannot be cast or credited nothing: the `detail` is `CastStepSpell`'s
    /// reason (spell not known, no item-enchant ability for the main hand, the SpellCastResult, no credit).
    char const* const PROBLEM_CAST_STEP_FAILED = "cast_step_failed";
    /// A quest item used on its objective's target SELF_BUFF_MAX_FAILS times in a row with the core
    /// refusing the cast (the `detail` names the SpellCastResult, item and spell).
    char const* const PROBLEM_ITEM_USE_REFUSED = "item_use_refused";
    /// A quest item used ITEM_USE_MAX_LANDED_NO_CREDIT times in a row, every cast landed, with the quest's
    /// objective total unchanged (the world has nothing that credits the spell).
    char const* const PROBLEM_ITEM_USE_NO_CREDIT = "item_use_no_credit";
    /// A self-buff `use` row (its complete condition is its item's own on-use aura) whose item was used
    /// SELF_BUFF_MAX_FAILS times without the aura, or whose step group has no point where the spell may be cast.
    char const* const PROBLEM_SELF_BUFF_FAILED = "self_buff_failed";
    /// A grab_and_go step the bot broke off `Bot.Target.Grab.MaxBreakOffs` times (an attacker
    /// above `Bot.Target.MaxLevelAbove`, or an elite other than the step's objective while solo, came at it before the grab). The `detail`
    /// carries the break-off count and the strongest attacker's level difference.
    char const* const PROBLEM_STEP_BREAK_OFFS = "step_break_offs";
    /// A scripted event sent twice without its end signal (DoScriptedEvent).
    char const* const STOP_SCRIPTED_EVENT_TIMEOUT = "scripted_event_timeout";
    char const* const STOP_USE_NO_TARGET = "use_no_target";

    /// The scripted gameobject nearest the point \a x,\a y measured horizontally
    /// (any height within the grid search). A guide point carries no z, and on a stacked
    /// interior (the Non-Evoker Dracthyr War Creche, map 2785) the top-down height probe
    /// lands on the roof: a bot stands on the roof at (5811.8,-3032.6,425) over the portals at z 210.
    GameObject* FindObjectiveGameObject2d(Player* bot, float x, float y, float range)
    {
        constexpr float SEARCH_RANGE = 300.0f;
        std::list<GameObject*> gameObjects;
        bot->GetGameObjectListWithEntryInGrid(gameObjects, 0, SEARCH_RANGE);
        GameObject* nearest = nullptr;
        float nearestDistance = 0.0f;
        for (GameObject* go : gameObjects)
        {
            if (!go->InSamePhase(bot) || !GameObjectIsScripted(go) || IsOppositeFactionPortal(bot, go))
                continue;
            float const distance = go->GetExactDist2d(x, y);
            if (distance > range)
                continue;
            if (!nearest || distance < nearestDistance)
            {
                nearest = go;
                nearestDistance = distance;
            }
        }
        return nearest;
    }

    /// The quests whose *source item* (`quest_template.StartItem`) is \a itemId: the reverse
    /// of `Quest::GetSrcItemId()`. The item-use path needs it because a `use` step carries the
    /// item the guide names and not the quest ("use the Holy Censer##60225",
    /// `bot_guide_step.item_id`), and the quest that hands that item out at accept
    /// (`Player::GiveQuestSourceItem`, `quest_template_addon.ProvidedItemCount`) and takes it
    /// back at turn-in (`TakeQuestSourceItem`) is the item's own statement of which quest it
    /// belongs to. Cached for the lifetime of the process (a guarded lookup-and-fill,
    /// like every cache in this file).
    std::vector<uint32> const& GetQuestsHandingOutItem(uint32 itemId)
    {
        static std::unordered_map<uint32, std::vector<uint32>> cache;
        static std::mutex cacheMutex;

        std::lock_guard<std::mutex> lock(cacheMutex);

        auto itr = cache.find(itemId);
        if (itr != cache.end())
            return itr->second;

        std::vector<uint32>& quests = cache[itemId];
        if (itemId)
            for (auto const& pair : sObjectMgr->GetQuestTemplates())
                if (pair.second->GetSrcItemId() == itemId)
                    quests.push_back(pair.first);

        // A stable order: several quests share one source item (58165 "Lashtail Hatchling"
        // is handed out by twelve), and the caller has to resolve the same step the same way
        // every time.
        std::sort(quests.begin(), quests.end());

        return quests;
    }

    /// The quest a `use` step acts on: the one that hands its item out, not the most recent
    /// accept.
    ///
    /// Charging every `use` step to `state.CurrentQuest` ("the quest they belong to is the most
    /// recent accept") is wrong, because a Zygor guide interleaves quests. In Duskwood the
    /// route accepts 26720 "A Curse We Cannot Lift" at its own step, walks quest 26674's steps,
    /// and only twenty steps later uses quest 26777's Holy Censer - charging that step to 26720,
    /// whose incomplete objective (43860 "Lurking Worgen Kill Credit") is not what the censer is
    /// for. The misattribution does not fail loudly, because the item *is* the step's item for
    /// whatever quest is asked about (`IsQuestItemForQuest` accepts the guide's own item id):
    /// the path would look for the wrong target and, when it finds none, report the wrong
    /// quest.
    ///
    /// The caller's own answer is kept whenever it is consistent with the item (the item is
    /// handed out by `CurrentQuest` and that quest is still on the log), so a guide that
    /// accepts a quest and then uses its item keeps the caller's quest; otherwise the item's
    /// own quest wins - still on the log if possible, the lowest id when several quests share
    /// the item, and the item's quest even when it is not on the log, because a step whose
    /// item belongs to no quest the bot has must not use that item on `CurrentQuest`'s
    /// objective. The client's "this item starts the quest" link (`ItemTemplate::GetStartQuest()`)
    /// is a second, independent source of the same fact.
    uint32 ResolveUseStepQuest(Player* bot, uint32 currentQuest, uint32 itemId)
    {
        if (!bot || !itemId)
            return currentQuest;

        std::vector<uint32> quests = GetQuestsHandingOutItem(itemId);
        if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId))
            if (uint32 const startQuest = proto->GetStartQuest())
                if (std::find(quests.begin(), quests.end(), startQuest) == quests.end())
                    quests.push_back(startQuest);

        if (quests.empty())
            return currentQuest;

        auto stillOnTheLog = [bot](uint32 questId)
        {
            return questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE;
        };
        auto handsOutTheItem = [&quests](uint32 questId)
        {
            return std::find(quests.begin(), quests.end(), questId) != quests.end();
        };

        // The caller's answer wins when this item really is that quest's: a guide that
        // interleaves quests still accepts a quest before using its own item (26720's ampule
        // step follows 26720's accept and 26720's objective), and an item shared by twelve
        // quests keeps the guide's own "most recent accept".
        if (stillOnTheLog(currentQuest) && handsOutTheItem(currentQuest))
            return currentQuest;

        for (uint32 questId : quests)
            if (stillOnTheLog(questId))
                return questId;

        // The item's own quest, on the log or not: the step has nothing to act on (the item
        // is not this quest's, or the quest is done) and using it on whatever `CurrentQuest`
        // happens to be would be using one quest's item on another's objective.
        return quests.front();
    }

    /// The `quest_item_missing` detail: what the *item* side is missing, or "" when the item is
    /// not what stopped the step (see `DoUse`, which then writes no row for this reason).
    ///
    /// A generic "no usable ITEM_CLASS_QUEST on-use item" text would also cover the `use` steps
    /// whose item sits in the bot's bags and whose *objective* is the dead end: quest
    /// 26674's Mistmantle Family Ring (59363) and 26720's Harris's Ampule (60206) are carried,
    /// while the objectives they have to be used on - 315 Stalvan
    /// Mistmantle and 43860 "Lurking Worgen Kill Credit" - have no spawn in the world at all.
    /// The bucket is only for an item the bot does not have and cannot use.
    std::string DescribeQuestItemUseBlocker(Player* bot, uint32 questId, uint32 guideItemId)
    {
        if (!bot || !questId)
            return "";

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return "the quest template could not be loaded";

        if (guideItemId)
        {
            // The step named the item and the bot carries a usable one: whatever stopped
            // `TryUseQuestItemOnObjective`, it was not the item.
            if (FindUsableQuestItem(bot, guideItemId))
                return "";

            std::string detail = "the guide's item " + std::to_string(guideItemId)
                + " is not in the bot's bags for quest " + std::to_string(questId);
            if (quest->GetSrcItemId() == guideItemId)
                detail += " (the quest hands it out at accept - quest_template.StartItem,"
                    " quest_template_addon.ProvidedItemCount - and it has no loot or vendor source)";
            return detail;
        }

        return "no usable ITEM_CLASS_QUEST on-use item in the bot's bags for the quest's incomplete monster/gameobject objective";
    }

    /// True when \a itemId's *creature* sources are all unspawned: the hunt's own resolution
    /// (GetItemSourceCreatures) finds them in `creature_loot_template`, but no grid search can
    /// ever see one, so the drop can only arrive from a creature something else summons - the
    /// shape of quest 26731, whose Heart of Naias (23681) is looted off Naias (17207) and no
    /// `creature` row exists for him: the Gift of Naias (23680, the quest's own provided item) is
    /// what summons him (`SPELL_EFFECT_SEND_EVENT` 30015 -> `event_scripts` 10554
    /// `SCRIPT_COMMAND_TEMP_SUMMON_CREATURE`). An empty source list is *not* a special case here -
    /// the caller tests "no source at all" itself, and a gameobject source is reachable on its own.
    bool ItemSourceCreaturesAreUnspawned(uint32 itemId)
    {
        for (uint32 entry : GetItemSourceCreatures(itemId))
            if (CreatureEntryIsSpawned(entry))
                return false;

        return true;
    }
}

BotQuestDetail::SpellHitCreditSources const& BotQuestDetail::ItemSpellHitCreditSources(uint32 itemId, uint32 creditEntry)
{
    static std::mutex cacheMutex;
    static std::map<std::pair<uint32, uint32>, SpellHitCreditSources> cache;
    std::pair<uint32, uint32> const key{ itemId, creditEntry };
    {
        std::lock_guard<std::mutex> lock(cacheMutex);
        if (auto const itr = cache.find(key); itr != cache.end())
            return itr->second;
    }

    SpellHitCreditSources sources;
    ItemTemplate const* itemTemplate = itemId && creditEntry ? sObjectMgr->GetItemTemplate(itemId) : nullptr;
    std::vector<uint32> spells;
    if (itemTemplate)
        for (ItemEffectEntry const* effect : itemTemplate->Effects)
            if (effect->TriggerType == ITEM_SPELLTRIGGER_ON_USE && effect->SpellID > 0
                && sSpellMgr->GetSpellInfo(uint32(effect->SpellID), DIFFICULTY_NONE))
            {
                spells.push_back(uint32(effect->SpellID));
                std::vector<ItemOverrideBar> bars;
                CollectItemOverrideBars(sSpellMgr->GetSpellInfo(uint32(effect->SpellID), DIFFICULTY_NONE), bars);
                for (ItemOverrideBar const& bar : bars)
                    if (OverrideSpellDataEntry const* data = sOverrideSpellDataStore.LookupEntry(bar.OverrideId))
                        for (uint32 barSpell : data->Spells)
                            if (barSpell && std::ranges::find(spells, barSpell) == spells.end())
                                spells.push_back(barSpell);
                break;
            }
    for (uint32 spellId : spells)
        for (uint32 entry : SpellConditionCreatureEntries(sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE)))
            if (std::ranges::find(sources.Creatures, entry) == sources.Creatures.end() && SpellHitCreditsEntry(entry, spellId, creditEntry))
                sources.Creatures.push_back(entry);
    if (!sources.Creatures.empty())
        for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
            if (data.spawntimesecs > 0 && std::ranges::find(sources.Creatures, data.id) != sources.Creatures.end())
                sources.RespawnS = std::max(sources.RespawnS, uint32(data.spawntimesecs));

    std::lock_guard<std::mutex> lock(cacheMutex);
    return cache.emplace(key, std::move(sources)).first->second;
}

namespace
{
    bool VehicleRunsOwnPath(Creature const* vehicle);

    /// \a vehicle is the one the step's scene item summoned for \a bot (the Incense Burner's 79586 summons
    /// Vision of the Past 42693 and seats its caster): its script runs the scene and sets the bot down. Neither driven
    /// nor left; the step's own action (UseSceneItem) holds the seat and its budget.
    bool IsSceneItemVehicle(Player const* bot, Unit const* vehicle, bool sceneUsedThisStep)
    {
        return sceneUsedThisStep && vehicle && vehicle->IsSummon() && vehicle->ToTempSummon()->GetSummonerGUID() == bot->GetGUID();
    }
}

bool BotQuestMgr::DriveControlledVehicle(Player* bot, State& state, BotGuideStep const& step)
{
    Unit* const vehicle = bot->GetVehicleBase();
    uint32 const rideQuest = step.QuestId ? step.QuestId : state.CurrentQuest;

    // The weapon memory ends with the seat. A seat the bot did not leave itself is reported with what became of the
    // vehicle (killed, despawned, or still there).
    if (!state.WeaponVehicle.IsEmpty() && (!vehicle || vehicle->GetGUID() != state.WeaponVehicle))
    {
        if (!state.SelfLeftVehicle)
        {
            Creature const* const lost = ObjectAccessor::GetCreature(*bot, state.WeaponVehicle);
            InteractEv("ride", bot, state, lost ? lost->GetEntry() : 0, state.WeaponVehicle, rideQuest, "lost")
                .Bool("found", lost != nullptr).Bool("alive", lost && lost->IsAlive())
                .Real("hp_pct", lost ? lost->GetHealthPct() : 0.0f).UInt("vehicle_level", lost ? lost->GetLevel() : 0)
                .UInt("vehicle_max_hp", lost ? lost->GetMaxHealth() : 0).UInt("attackers", lost ? uint32(lost->getAttackers().size()) : 0)
                .Emit();
        }
        state.WeaponVehicle.Clear();
    }

    // A carried ride has ended (the script set the bot down): one event with where it landed.
    if (!state.CarriedRideSeat.IsEmpty() && (!vehicle || vehicle->GetGUID() != state.CarriedRideSeat))
    {
        InteractEv("ride", bot, state, state.CarriedRideEntry, state.CarriedRideSeat, rideQuest, "set_down")
            .UInt("root_entry", state.CarriedRideRootEntry).Emit();
        state.CarriedRideSeat.Clear();
        state.CarriedRideEntry = 0;
        state.CarriedRideRootEntry = 0;
        BotSteer::Forget(bot->GetGUID());
        state.SetDownWatchUntilMs = getMSTime() + 45000;
        state.SetDownWatchLastMs = 0;
    }

    // The bot sits in a vehicle that is itself a passenger (24438: seat 1 of the caravan 44928, which rides
    // in seat 2 of the Stagecoach Harness 43336). Such a vehicle cannot move on its own, whether or not the seat charms
    // it: the vehicle at the root of the chain carries the bot. The next step (talk to Liam at the road's end) opened
    // a 912 yd walk trip with a steer leg every tick for the whole ride. The bot holds, seated, until it is set down.
    // A ride the bot's own spell summoned for it and that it does not steer (the Scourge Gryphon 28864 of the
    // Scarlet Cannon's escape 52588 flies its path to Death's Breach; the Mine Car 28817 follows its miner) carries the
    // bot the same way while it moves. The turn-in step after the escape steered the seated bot toward Valanar every few
    // seconds of the flight; the bot was set down 58 yd under the gryphon at the path's end.
    Unit* carrier = vehicle ? vehicle->GetVehicleBase() : nullptr;
    if (!carrier && vehicle && vehicle->GetCharmerGUID() != bot->GetGUID())
        if (TempSummon const* const summon = vehicle->ToTempSummon(); summon && summon->GetSummonerGUID() == bot->GetGUID()
            && (!vehicle->movespline->Finalized() || vehicle->GetMotionMaster()->GetCurrentMovementGeneratorType() == WAYPOINT_MOTION_TYPE
                || vehicle->IsFlying()))
            carrier = vehicle;
    if (carrier)
    {
        Unit* root = carrier;
        while (root->GetVehicleBase())
            root = root->GetVehicleBase();
        {
            if (state.CarriedRideSeat != vehicle->GetGUID())
            {
                state.CarriedRideSeat = vehicle->GetGUID();
                state.CarriedRideEntry = vehicle->GetEntry();
                state.CarriedRideRootEntry = root->GetEntry();
                InteractEv("ride", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), rideQuest, "seated")
                    .UInt("root_entry", root->GetEntry()).Emit();
                // A trip the step opened before the bot was seated is not walked: the ride ends it, and the step plans
                // afresh from where the bot is set down.
                CloseTripEvent(bot, state, "carried", "seated in entry " + std::to_string(vehicle->GetEntry()));
                ClearTravelPlan(state);
                // The trip's last walk leg (issued the tick before the seat: 24438's router leg toward the manor gate)
                // stays in the active slot under the ride and resumes after the exit spline, re-pathing to that stale
                // point - and the steer, seeing a point move running to the same target, issues no new leg: the bot
                // ran ~250 yd back up the road for ~40 s. The ride ends the walk and its steering state.
                if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
                    bot->GetMotionMaster()->Remove(POINT_MOTION_TYPE, MOTION_SLOT_ACTIVE);
                BotSteer::Forget(bot->GetGUID());
            }
            BOT_QUEST_DIAG(bot, state, "carried by '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry()) + ") on '"
                + root->GetName() + "' (entry " + std::to_string(root->GetEntry()) + "); holding seated",
                "at (" + std::to_string(int32(root->GetPositionX())) + ", " + std::to_string(int32(root->GetPositionY())) + ")");
            if (!root->movespline->Finalized() || root->GetMotionMaster()->GetCurrentMovementGeneratorType() == WAYPOINT_MOTION_TYPE)
                RefreshStepBudget(state, getMSTime());
            return true;
        }
    }

    if (!vehicle || vehicle->GetCharmerGUID() != bot->GetGUID())
        return false;
    state.SelfLeftVehicle = false;
    if (state.RideBoardVehicle != vehicle->GetGUID())
    {
        state.RideBoardVehicle = vehicle->GetGUID();
        state.RideBoardPos = vehicle->GetPosition();
    }

    // The vehicle the step's scene item summoned for the bot (the Incense Burner's 79586 summons Vision of the
    // Past 42693 and seats its caster) runs the scene: it is neither driven to the step's point nor left. The step's own
    // action holds the seat (UseSceneItem refreshes the budget while the bot rides) until the scene sets the bot down.
    // Driven, the vision was carried back toward the entrance once its path ended and the use step's 30 s ran out seated.
    if (IsSceneItemVehicle(bot, vehicle, state.SceneStep == state.Step && state.SceneUseMs))
        return false;

    // A quest vehicle whose own spells serve the step's quest's open MONSTER objective
    // (the Overloaded Harvest Golem 42601's Reaping Blows at Energized Harvest Reapers 42342 for
    // 26257) is the step's weapon: drive it to the targets and cast, instead of riding it to the
    // step's point and leaving it - leaving despawns such a vehicle and the objective with it.
    // With no target in its area yet it is driven to the step's point and held there, seated.
    // A vehicle whose own script runs a path (Crowley's Horse 35231: path 35231, eject at node 33) carries
    // the bot: no movement is issued to it and the bot does not leave it - the script's eject ends the ride. Its
    // spells are still the bot's part.
    if (Creature* const scripted = vehicle->ToCreature(); scripted && VehicleRunsOwnPath(scripted))
    {
        uint32 const questId = step.QuestId ? step.QuestId : state.CurrentQuest;
        // Asked with no quest too - the ride's attackers are its spells' targets whatever the step.
        VehicleEngage const engage = EngageFromQuestVehicle(bot, state, questId, scripted, /*drive*/ false);
        if (engage != VehicleEngage::Cast)
            BOT_QUEST_DIAG(bot, state, "riding quest vehicle '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry())
                + ") on its own path; no target in its spell's range", "at (" + std::to_string(int32(vehicle->GetPositionX()))
                + ", " + std::to_string(int32(vehicle->GetPositionY())) + ")");
        // The ride is the step's progress while the vehicle moves (the next step - the turn-in at the path's end - timed
        // out on the horse and the relog took the bot off it at node 18); a vehicle that stands still lets the budget run.
        if (!vehicle->movespline->Finalized() || vehicle->GetMotionMaster()->GetCurrentMovementGeneratorType() == WAYPOINT_MOTION_TYPE)
            RefreshStepBudget(state, getMSTime());
        return true;
    }

    bool holdSeated = false;
    if (Creature* const quested = vehicle->ToCreature())
    {
        // The escape spell was cast from this seat: its summon boards the bot on the carrier within a moment
        // (52588 -> 52589 -> Scourge Gryphon 28864). Until then the bot holds; a bot still in the weapon after that is not
        // carried (the summon failed or seated nobody), and leaves the weapon plainly rather than staying in it.
        if (!state.EscapeCastVehicle.IsEmpty() && state.EscapeCastVehicle == vehicle->GetGUID())
        {
            constexpr uint32 BOT_ESCAPE_SEAT_MS = 6000;
            if (getMSTimeDiff(state.EscapeCastMs, getMSTime()) < BOT_ESCAPE_SEAT_MS)
            {
                BOT_QUEST_DIAG(bot, state, "cast the escape spell of '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry())
                    + "); holding for its carrier");
                return true;
            }
            InteractEv("ride", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), 0, "left").Str("why", "escape_carried_nobody")
                .UInt("escape_ms", getMSTimeDiff(state.EscapeCastMs, getMSTime())).Emit();
            state.EscapeCastVehicle.Clear();
            state.EscapeCastMs = 0;
            state.HasMoveTarget = false;
            state.SelfLeftVehicle = true;
            bot->ExitVehicle();
            return true;
        }
        uint32 const questId = step.QuestId ? step.QuestId : state.CurrentQuest;
        VehicleEngage const engage = questId ? EngageFromQuestVehicle(bot, state, questId, quested, /*drive*/ true) : VehicleEngage::None;
        if (engage == VehicleEngage::Cast || engage == VehicleEngage::Driving)
            return true;
        holdSeated = engage == VehicleEngage::Waiting;
        // A used weapon whose spells serve no open objective any more is left at once, not driven to the
        // step's point (the golem 42601 despawns on leaving its area and the turn-in step times out). An airborne one
        // (Wyrmrest Vanquisher 27996, Wintergarde Gryphon 27258) is still driven to the step's point and left there:
        // leaving it in the air drops the bot.
        // A ride summoned for the bot itself is its mount while the quest is open, also once its spells have no target
        // left: it is driven to the step's point below, not left.
        TempSummon const* const ownRide = quested->ToTempSummon();
        bool const ridesOn = ownRide && ownRide->GetSummonerGUID() == bot->GetGUID() && questId
            && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE && step.HasCoordinate();
        if (engage == VehicleEngage::None && state.WeaponVehicle == vehicle->GetGUID() && !vehicle->IsFlying() && !ridesOn)
        {
            // A weapon with an escape of its own (Scarlet Cannon 28833's Skeletal Gryphon Escape 52588 hands the
            // rider to a Scourge Gryphon 28864 that flies it back to Death's Breach) is left by that spell, as a player
            // does. Left plainly, the bot stood on the Scarlet ship and walked back across the defended beach.
            if (CastVehicleEscapeSpell(bot, state, quested))
                return true;
            InteractEv("ride", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), 0, "left").Str("why", "spells_serve_no_open_objective").Emit();
            state.HasMoveTarget = false;
            state.WeaponVehicle.Clear();
            state.SelfLeftVehicle = true;
            bot->ExitVehicle();
            return true;
        }
        // A flying weapon the bot summoned (the Ruby Whelpling 186771 of Training Wings 70061) is flown back to where
        // the bot boarded it and left there, as the retail whelp sets its rider down on the training platform: driven to
        // the guide's next point, it carried the bot across the zone at 300 yd up.
        if (engage == VehicleEngage::None && state.WeaponVehicle == vehicle->GetGUID() && vehicle->IsFlying() && !ridesOn
            && state.RideBoardVehicle == vehicle->GetGUID())
            if (TempSummon const* const summon = quested->ToTempSummon(); summon && summon->GetSummonerGUID() == bot->GetGUID())
            {
                Position const& home = state.RideBoardPos;
                if (vehicle->GetExactDist(home) > 3.0f)
                {
                    if (!state.HasMoveTarget || std::fabs(state.MoveX - home.GetPositionX()) > 1.0f
                        || std::fabs(state.MoveY - home.GetPositionY()) > 1.0f || vehicle->movespline->Finalized())
                    {
                        state.HasMoveTarget = true;
                        state.MoveX = home.GetPositionX();
                        state.MoveY = home.GetPositionY();
                        state.MoveZ = home.GetPositionZ();
                        vehicle->GetMotionMaster()->MovePoint(0, home.GetPositionX(), home.GetPositionY(), home.GetPositionZ(), true);
                        BOT_QUEST_DIAG(bot, state, "flying quest vehicle '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry())
                            + ") back to where it was boarded", std::to_string(uint32(vehicle->GetExactDist(home))) + " yd away");
                    }
                    CastVehicleSpeedSpell(bot, state, quested, vehicle->GetExactDist(home));
                    RefreshStepBudget(state, getMSTime());
                    return true;
                }
                InteractEv("ride", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), 0, "left").Str("why", "returned_to_boarding_point")
                    .Real("x", vehicle->GetPositionX()).Real("y", vehicle->GetPositionY()).Real("z", vehicle->GetPositionZ()).Emit();
                state.HasMoveTarget = false;
                state.WeaponVehicle.Clear();
                state.SelfLeftVehicle = true;
                bot->ExitVehicle();
                return true;
            }
    }

    // Boarded at the end of an approach lane: the ride leaves by that lane (BotTargetMgr::LeaveWaypoint) until the
    // vehicle is outside every threat's reach, then drives on to the step's point. Straight at the guide's next point, the
    // Havenshire horse rode through the paddock past Stable Master Kitrik 28683.
    if (!holdSeated)
        if (G3D::Vector3 leave; BotTargetMgr::LeaveWaypoint(bot, vehicle, state.Layer, leave))
        {
            if (!state.HasMoveTarget || std::fabs(state.MoveX - leave.x) > 1.0f || std::fabs(state.MoveY - leave.y) > 1.0f
                || vehicle->movespline->Finalized())
            {
                state.HasMoveTarget = true;
                state.MoveX = leave.x;
                state.MoveY = leave.y;
                state.MoveZ = leave.z;
                vehicle->GetMotionMaster()->MovePoint(0, leave.x, leave.y, leave.z, true);
                BOT_QUEST_DIAG(bot, state, "driving quest vehicle '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry())
                    + ") out by the approach lane", std::to_string(uint32(vehicle->GetDistance(leave.x, leave.y, leave.z))) + " yd to its next point");
            }
            if (Creature* const driven = vehicle->ToCreature())
                CastVehicleSpeedSpell(bot, state, driven, vehicle->GetDistance(leave.x, leave.y, leave.z));
            RefreshStepBudget(state, getMSTime());
            return true;
        }

    // A `use` row with no item is the vehicle's own ability (Horseman's Call 52362 for 12687, whose quest has no
    // objective for EngageFromQuestVehicle to serve): cast where the spell may be cast, and never leave the vehicle for
    // it. Left at the row's point, the bot rewound to the leg, re-boarded and left again until the rewind cap.
    if (!holdSeated && step.Action == BotGuideAction::Use && !step.ItemId)
        if (Creature* const driven = vehicle->ToCreature(); driven && UseVehicleRowSpell(bot, state, step, driven))
            return true;

    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (step.HasCoordinate() && sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z)
        && vehicle->GetMapId() == bot->GetMapId() && vehicle->GetDistance(x, y, z) > BOT_ARRIVE_RANGE * 2.0f)
    {
        if (!state.HasMoveTarget || std::fabs(state.MoveX - x) > 1.0f || std::fabs(state.MoveY - y) > 1.0f
            || vehicle->movespline->Finalized())
        {
            state.HasMoveTarget = true;
            state.MoveX = x;
            state.MoveY = y;
            state.MoveZ = z;
            vehicle->GetMotionMaster()->MovePoint(0, x, y, z, true);
            BOT_QUEST_DIAG(bot, state, "driving quest vehicle '" + vehicle->GetName() + "' (entry "
                + std::to_string(vehicle->GetEntry()) + ") to the step's point",
                std::to_string(uint32(vehicle->GetDistance(x, y, z))) + " yd away");
        }
        // The vehicle's speed buff on the way; a moving ride is the step's progress.
        if (Creature* const driven = vehicle->ToCreature())
            CastVehicleSpeedSpell(bot, state, driven, vehicle->GetDistance(x, y, z));
        if (!vehicle->movespline->Finalized())
            RefreshStepBudget(state, getMSTime());
        return true;
    }

    if (holdSeated)
    {
        BOT_QUEST_DIAG(bot, state, "holding quest vehicle '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry())
            + "): its spells serve an open objective with no target in its area yet");
        return true;
    }

    InteractEv("ride", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), 0, "left")
        .Str("why", step.HasCoordinate() ? "arrived_at_point" : "no_point_to_drive_to").Emit();
    state.HasMoveTarget = false;
    state.SelfLeftVehicle = true;
    bot->ExitVehicle();
    return true;
}

bool BotQuestMgr::LeaveUncontrolledRide(Player* bot, State& state, uint32 questId)
{
    constexpr uint32 BOT_RIDE_NO_CONTROL_MS = 8000;
    Unit* const base = bot->GetVehicleBase();
    Creature* const vehicle = base ? base->ToCreature() : nullptr;
    if (!vehicle || vehicle->GetCharmerGUID() == bot->GetGUID() || vehicle->GetVehicleBase() || VehicleRunsOwnPath(vehicle)
        || !vehicle->movespline->Finalized() || !state.RideSeatedMs || state.RideSeatedVehicle != vehicle->GetGUID()
        || getMSTimeDiff(state.RideSeatedMs, getMSTime()) < BOT_RIDE_NO_CONTROL_MS)
        return false;
    VehicleSeatEntry const* const seat = bot->GetVehicle() ? bot->GetVehicle()->GetSeatForPassenger(bot) : nullptr;
    if (!seat || !seat->HasFlag(VEHICLE_SEAT_FLAG_CAN_CONTROL))
        return false;               // a passenger seat: someone else drives
    InteractEv("ride", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), questId, "left").Str("why", "seat_gives_no_control")
        .Str("vehicle_charmer", vehicle->GetCharmerGUID().ToString()).UInt("seated_ms", getMSTimeDiff(state.RideSeatedMs, getMSTime())).Emit();
    state.RideSkip.insert(vehicle->GetGUID());
    state.RideSeatedVehicle.Clear();
    state.RideSeatedMs = 0;
    state.RidePick.Clear();
    state.HasMoveTarget = false;
    bot->ExitVehicle();
    return true;
}

bool BotQuestMgr::DriveVehicleLeg(Player* bot, State& state, BotGuideStep const& step, uint32 carrySpell)
{
    uint32 const questId = step.QuestId ? step.QuestId : state.CurrentQuest;
    if (!questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
    {
        if (Unit* const ride = bot->GetVehicleBase())
        {
            // The quest is done but the ride is not: the vehicle's spells still answer what attacks it.
            if (Creature* const rideCreature = ride->ToCreature())
                if (CastVehicleSpellAtAttackers(bot, state, questId, rideCreature))
                {
                    RefreshStepBudget(state, getMSTime());
                    return true;
                }
            BOT_QUEST_DIAG(bot, state, "riding a quest vehicle whose quest " + std::to_string(questId) + " is done; waiting for the ride to end");
            if (!ride->movespline->Finalized() || ride->GetMotionMaster()->GetCurrentMovementGeneratorType() == WAYPOINT_MOTION_TYPE)
                RefreshStepBudget(state, getMSTime());
            return true;
        }
        return false;
    }

    // A launch in flight (a trajectory spell cast from the vehicle: the seat change, the eject, then the jump to the
    // aimed point a few seconds later): the bot neither re-boards the launcher nor stops the jump.
    if (state.VehicleLaunchMs && getMSTimeDiff(state.VehicleLaunchMs, getMSTime()) < BOT_VEHICLE_LAUNCH_HOLD_MS)
    {
        BOT_QUEST_DIAG(bot, state, "launched from a quest vehicle for quest " + std::to_string(questId) + "; holding for the landing");
        RefreshStepBudget(state, getMSTime());
        return true;
    }

    // The unseated-click count is per step attempt; a seat resets it.
    if (state.RideClickRoute != state.Route || state.RideClickStep != state.Step || state.RideClickAttempt != state.EvAttemptId)
    {
        state.RideClickRoute = state.Route;
        state.RideClickStep = state.Step;
        state.RideClickAttempt = state.EvAttemptId;
        state.RideClickCount = 0;
        state.RideClickOutcome.clear();
    }

    Unit* const seatedOn = bot->GetVehicleBase();
    if (!seatedOn)
        state.RideSeatedVehicle.Clear();

    // Seated (or boarding): the ride is the vehicle's; its spells are the bot's part.
    if (seatedOn || bot->HasAuraType(SPELL_AURA_CONTROL_VEHICLE))
    {
        if (seatedOn && state.RideSeatedVehicle != seatedOn->GetGUID())
        {
            state.RideSeatedVehicle = seatedOn->GetGUID();
            state.RideSeatedMs = getMSTime();
            InteractEv("ride", bot, state, seatedOn->GetEntry(), seatedOn->GetGUID(), questId, "seated").Int("seat", int32(bot->GetTransSeat()))
                .UInt("clicks", state.RideClickCount).Str("vehicle_charmer", seatedOn->GetCharmerGUID().ToString())
                .Bool("bot_controls", seatedOn->GetCharmerGUID() == bot->GetGUID()).Emit();
        }
        if (LeaveUncontrolledRide(bot, state, questId))
            return true;
        state.RideClickCount = 0;
        state.RideClickOutcome.clear();
        state.RidePick.Clear();
        state.SelfLeftVehicle = false;
        // Boarded for a `use` row's vehicle spell: the row itself is ridden (DriveControlledVehicle).
        if (carrySpell)
        {
            RefreshStepBudget(state, getMSTime());
            return true;
        }

        // A vehicle the seat lets the bot steer (its charmer is the bot: the Havenshire horses' 52263 for
        // 12680), that runs no path of its own (Crowley's Horse 35231 does), is not fixed in place (a cannon), not
        // carried by another vehicle and not a scene item's: the leg is done on the seat. The guide's following rows
        // are ridden in it - DriveControlledVehicle drives it to their points and casts its spells there. Held here,
        // the bot sat on the horse at the stable until Stable Master Kitrik 28683 came round and killed it.
        if (Creature* const ridden = seatedOn ? seatedOn->ToCreature() : nullptr;
            ridden && ridden->GetCharmerGUID() == bot->GetGUID() && !ridden->GetVehicleBase() && !VehicleRunsOwnPath(ridden)
            && !IsSceneItemVehicle(bot, ridden, state.SceneStep == state.Step && state.SceneUseMs)
            && !(ridden->GetVehicleKit() && ridden->GetVehicleKit()->GetVehicleInfo()
                 && (ridden->GetVehicleKit()->GetVehicleInfo()->Flags & VEHICLE_FLAG_FIXED_POSITION)))
        {
            Creature const* nearestElite = nullptr;
            std::list<Creature*> around;
            ridden->GetCreatureListWithEntryInGrid(around, 0, 100.0f);
            for (Creature const* creature : around)
                if (creature->IsAlive() && creature->IsElite() && creature->IsHostileTo(bot) && !creature->IsVehicle()
                    && !creature->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK)
                    && (!nearestElite || ridden->GetExactDist2d(creature) < ridden->GetExactDist2d(nearestElite)))
                    nearestElite = creature;
            InteractEv("ride", bot, state, ridden->GetEntry(), ridden->GetGUID(), questId, "leg_done")
                .Str("why", "seated_in_controlled_vehicle").Real("x", ridden->GetPositionX()).Real("y", ridden->GetPositionY())
                .UInt("elite_entry", nearestElite ? nearestElite->GetEntry() : 0)
                .Real("elite_yd", nearestElite ? ridden->GetExactDist2d(nearestElite) : -1.0f)
                .Bool("in_combat", bot->IsInCombat()).Emit();
            state.EvDoneWhy = "seated_in_controlled_vehicle";
            Advance(bot, state);
            return true;
        }

        UseQuestVehicleSpell(bot, state, questId);
        RefreshStepBudget(state, getMSTime());
        return true;
    }

    // The hostile elites around the stable (Stable Master Kitrik 28683, whose Repo 52265 on aggro despawns the
    // horse and engages its rider) and where each can be by the time the bot is seated: its own position and, on a
    // patrol, its waypoint path's nodes it can walk to meanwhile. A vehicle is clear when neither it, nor the walk to it,
    // nor the ride from it toward the guide's next point comes within an elite's aggro range of any of those.
    struct EliteWatch
    {
        Creature const* Elite;
        float Aggro;
        float Speed;
        std::vector<Position> Reach;    // the elite's position, then its path nodes (all, filtered per pick by time)
    };
    std::vector<EliteWatch> elites;
    {
        std::list<Creature*> around;
        bot->GetCreatureListWithEntryInGrid(around, 0, BOT_CREATURE_SEARCH_RANGE + 60.0f);
        for (Creature const* creature : around)
        {
            // The vehicles themselves are what the bot boards, never a threat (an Acherus Deathcharger 28782 is elite).
            if (!creature->IsAlive() || !creature->IsElite() || !creature->IsHostileTo(bot) || creature->IsInEvadeMode()
                || creature->IsVehicle() || creature->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
                continue;
            WaypointPath const* path = creature->GetWaypointPathId() ? sWaypointMgr->GetPath(creature->GetWaypointPathId()) : nullptr;
            // A patrol moves at its path's pace (Kitrik's path 10276400 is walked), anything else at its current gait.
            bool const walks = path ? path->MoveType == WaypointMoveType::Walk : creature->IsWalking();
            EliteWatch watch{ creature, creature->GetAttackDistance(bot), creature->GetSpeed(walks ? MOVE_WALK : MOVE_RUN), {} };
            watch.Reach.push_back(creature->GetPosition());
            if (path)
                for (WaypointNode const& node : path->Nodes)
                    watch.Reach.emplace_back(node.X, node.Y, node.Z);
            elites.push_back(std::move(watch));
        }
    }
    bool hasRideDest = false;
    float rideDestX = 0.0f, rideDestY = 0.0f, rideDestZ = 0.0f;
    if (state.Route)
        for (uint32 i = state.Step + 1; i < state.Route->Steps.size() && i <= state.Step + 3 && !hasRideDest; ++i)
        {
            BotGuideStep const& next = state.Route->Steps[i];
            if (next.HasCoordinate() && next.HasMapId && next.MapId == bot->GetMapId()
                && sBotGuideMgr->ResolveCoordinate(bot, next, rideDestX, rideDestY, rideDestZ))
                hasRideDest = true;
        }
    auto segmentDist = [](float ax, float ay, float bx, float by, float px, float py)
    {
        float const dx = bx - ax, dy = by - ay;
        float const len2 = dx * dx + dy * dy;
        float t = len2 > 0.01f ? ((px - ax) * dx + (py - ay) * dy) / len2 : 0.0f;
        t = std::clamp(t, 0.0f, 1.0f);
        float const qx = ax + t * dx - px, qy = ay + t * dy - py;
        return std::sqrt(qx * qx + qy * qy);
    };
    float const botSpeed = std::max(1.0f, bot->GetSpeed(MOVE_RUN));
    // The yards a vehicle keeps beyond the elites' aggro ranges (a negative value: inside one).
    auto clearance = [&](Creature const* vehicle, EliteWatch const** worst)
    {
        float result = std::numeric_limits<float>::max();
        float const boardSecs = bot->GetExactDist2d(vehicle) / botSpeed + 2.0f;
        for (EliteWatch const& watch : elites)
        {
            Position const& now = watch.Reach.front();
            float const walkable = watch.Speed * boardSecs;
            for (size_t i = 0; i < watch.Reach.size(); ++i)
            {
                Position const& at = watch.Reach[i];
                // A path node counts once the elite can get there before the bot is seated.
                float slack = 0.0f;
                if (i == 0)
                    slack = walkable;
                else if (now.GetExactDist2d(at) > walkable)
                    continue;
                float d = vehicle->GetExactDist2d(at.GetPositionX(), at.GetPositionY());
                d = std::min(d, segmentDist(bot->GetPositionX(), bot->GetPositionY(), vehicle->GetPositionX(), vehicle->GetPositionY(),
                    at.GetPositionX(), at.GetPositionY()));
                if (hasRideDest)
                    d = std::min(d, segmentDist(vehicle->GetPositionX(), vehicle->GetPositionY(), rideDestX, rideDestY,
                        at.GetPositionX(), at.GetPositionY()));
                float const margin = d - watch.Aggro - slack;
                if (margin < result)
                {
                    result = margin;
                    if (worst)
                        *worst = &watch;
                }
            }
        }
        return result;
    };
    constexpr float BOT_VEHICLE_CLEAR_YD = 5.0f;

    // Not seated yet: a creature the bot may spellclick - one clear of the hostile elites first, then the last
    // talked-to NPC's entry (the guide's `talk` line before an `|invehicle` leg names it), then the nearest; with no
    // clear one, the one farthest from their reach.
    // Beside the vehicles in reach of the bot, those around the leg's point on its side toward the guide's next
    // point (the Havenshire stable's northeast fence, toward Death's Breach): a bot arriving from the west otherwise saw
    // only the horses on Kitrik's spawn and patrol nodes 1-2.
    float legX = 0.0f, legY = 0.0f, legZ = 0.0f;
    // Only once the bot is at the leg (within BOT_VEHICLE_PICK_RANGE of its point): from afar the bot walks the routed
    // way to the point first - a straight walk at a horse 120 yd off crossed Havenshire's mobs.
    bool const legResolved = !carrySpell && step.HasCoordinate() && step.HasMapId && step.MapId == bot->GetMapId()
        && sBotGuideMgr->ResolveCoordinate(bot, step, legX, legY, legZ);
    bool const hasLeg = legResolved && bot->GetExactDist2d(legX, legY) <= BOT_VEHICLE_PICK_RANGE;
    // A `use` row's vehicle spell names its vehicle; once phased (aura 52359 from Salanar's accept) the Acherus
    // Deathchargers 28782 stand within BOT_CREATURE_SEARCH_RANGE (ride bot_yd 9.3 and 39.4), so the normal range finds them.
    float const searchRange = carrySpell ? BOT_CREATURE_SEARCH_RANGE
        : hasLeg ? std::min(BOT_CREATURE_SEARCH_RANGE, bot->GetExactDist2d(legX, legY) + BOT_VEHICLE_PICK_RANGE * 1.5f) : BOT_VEHICLE_PICK_RANGE;
    auto inPickArea = [&](Creature const* creature)
    {
        if (carrySpell)
            return true;
        // Far from a leg whose point is known, nothing around the bot is the leg's ride: the bot walks the
        // routed way to the point and picks there. At Death's Breach, 270 yd from 12680's stable, the Scourge Gryphons
        // in reach were picked.
        if (legResolved && !hasLeg)
            return false;
        if (bot->GetExactDist2d(creature) <= BOT_VEHICLE_PICK_RANGE)
            return true;
        if (!hasLeg || creature->GetExactDist2d(legX, legY) > BOT_VEHICLE_PICK_RANGE * 1.5f)
            return false;
        if (!hasRideDest)
            return creature->GetExactDist2d(legX, legY) <= BOT_VEHICLE_PICK_RANGE;
        return (creature->GetPositionX() - legX) * (rideDestX - legX) + (creature->GetPositionY() - legY) * (rideDestY - legY) > 0.0f;
    };
    std::list<Creature*> creatures;
    bot->GetCreatureListWithEntryInGrid(creatures, 0, searchRange);
    Creature* best = nullptr;
    uint32 bestSpell = 0;
    float bestClear = 0.0f;
    bool bestBound = false, bestIsClear = false, bestKept = false, bestNamed = false;
    uint32 candidates = 0;
    for (Creature* creature : creatures)
    {
        if (!creature->IsAlive() || !creature->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) || !bot->CanSeeOrDetect(creature) || !inPickArea(creature)
            || state.RideSkip.count(creature->GetGUID()))
            continue;
        if (carrySpell && std::find(std::begin(creature->m_spells), std::end(creature->m_spells), carrySpell) == std::end(creature->m_spells))
            continue;

        uint32 clickSpell = 0;
        for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(creature->GetEntry()))
            if (info.IsFitToRequirements(bot, creature)
                && sConditionMgr->IsObjectMeetingSpellClickConditions(creature->GetEntry(), info.spellId, bot, creature))
            {
                clickSpell = info.spellId;
                break;
            }
        if (!clickSpell)
            continue;
        // A creature whose click seats no one is no ride for the leg.
        if (!SpellClickSeatsOnVehicle(creature, clickSpell))
            continue;

        ++candidates;
        float const clear = elites.empty() ? std::numeric_limits<float>::max() : clearance(creature, nullptr);
        bool const isClear = clear >= BOT_VEHICLE_CLEAR_YD;
        // A vehicle the bot's quest state alone lets it board (its spellclick carries conditions the bot
        // meets: the Acherus Deathcharger 28782's 52280 needs 12687 taken) or one carrying a spell a following row of
        // the quest names ranks first: the Havenshire horses stand clickable around the 12687 leg's point too.
        // Bound only by a condition that names the leg's quest: the Scourge Gryphon 29501's 54575 (class Death
        // Knight) and 29488's 54568 (12670 rewarded) were counted bound for 12680.
        bool bound = sConditionMgr->SpellClickEventConditionsNameQuest(creature->GetEntry(), clickSpell, questId);
        if (!bound && state.Route)
            for (uint32 i = state.Step; i < state.Route->Steps.size() && i <= state.Step + 3 && !bound; ++i)
            {
                BotGuideStep const& row = state.Route->Steps[i];
                if (row.SpellId && row.QuestId == questId
                    && std::find(std::begin(creature->m_spells), std::end(creature->m_spells), row.SpellId) != std::end(creature->m_spells))
                    bound = true;
            }
        bool const kept = creature->GetGUID() == state.RidePick;
        bool const named = creature->GetEntry() == state.LastInteractNpcId;
        // A vehicle past the bot's own reach (around the leg point, toward the next row) is walked to only when it is
        // clear: the walk across the paddock to a horse that is no safer pulled Citizens of Havenshire onto the bot.
        if (!bound && !isClear && !carrySpell && bot->GetExactDist2d(creature) > BOT_VEHICLE_PICK_RANGE)
            continue;
        // The vehicle already walked to keeps the pick unless another is clearly better (a 10 yd margin while neither
        // is clear): a patrol's step otherwise flipped the pick between horses every tick.
        constexpr float BOT_VEHICLE_PICK_MARGIN_YD = 10.0f;
        bool better = !best;
        if (!better && bound != bestBound)
            better = bound;
        else if (!better && isClear != bestIsClear)
            better = isClear;
        else if (!better && isClear && kept != bestKept)
            better = kept;              // the vehicle already walked to stays the pick while it is clear
        else if (!better && !isClear)
            better = clear + (kept ? BOT_VEHICLE_PICK_MARGIN_YD : 0.0f) > bestClear + (bestKept ? BOT_VEHICLE_PICK_MARGIN_YD : 0.0f);
        else if (!better)
            better = (named && !bestNamed) || (named == bestNamed && bot->GetDistance(creature) < bot->GetDistance(best));
        if (better)
        {
            best = creature;
            bestSpell = clickSpell;
            bestClear = clear;
            bestBound = bound;
            bestIsClear = isClear;
            bestKept = kept;
            bestNamed = named;
        }
    }

    // The approach lane planner's vehicle for this leg (BotTargetMgr: the cheapest lane no elite's reach covers,
    // its pulls and its hold are the target layer's) replaces the leg's own pick and its wait for a clear vehicle.
    bool planned = false;
    if (!carrySpell)
        if (ObjectGuid const plannedGuid = BotTargetMgr::ApproachPick(state.Layer, TargetHintKey(state, &step)); !plannedGuid.IsEmpty())
            if (Creature* const vehicle = ObjectAccessor::GetCreature(*bot, plannedGuid); vehicle && vehicle->IsAlive()
                && vehicle->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) && !state.RideSkip.count(plannedGuid))
                for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(vehicle->GetEntry()))
                    if (info.IsFitToRequirements(bot, vehicle)
                        && sConditionMgr->IsObjectMeetingSpellClickConditions(vehicle->GetEntry(), info.spellId, bot, vehicle))
                    {
                        planned = true;
                        best = vehicle;
                        bestSpell = info.spellId;
                        bestClear = elites.empty() ? std::numeric_limits<float>::max() : clearance(vehicle, nullptr);
                        bestIsClear = true;
                        bestBound = sConditionMgr->SpellClickEventConditionsNameQuest(vehicle->GetEntry(), info.spellId, questId);
                        break;
                    }

    // No vehicle of the leg's quest where the bot stands (none, or only one the quest does not bind): what the
    // quest gave the bot may be gone - a relog drops the Realm of Shadows phase 52693 Salanar's accept cast, and with it
    // every Acherus Deathcharger 28782, leaving only the Havenshire horses in sight. The quest's own gossip option, when
    // one is offered for its state, is how a player gets it back.
    // A walk to the quest's NPC already under way goes on although it takes the bot out of the leg's pick area (the
    // approach planner's pick of a Havenshire horse took over 30 s into the walk to Salanar).
    bool const questGossipWalking = state.QuestGossipRoute == state.Route && state.QuestGossipStep == state.Step
        && state.QuestGossipAttempt == state.EvAttemptId && !state.QuestGossipDone && state.QuestGossipEntry;
    // A vehicle carrying the row's spell in sight (ridden or not) shows the bot still holds what the quest gave it.
    bool const carryVehicleSeen = carrySpell && std::any_of(creatures.begin(), creatures.end(), [&](Creature* creature)
        {
            return creature->IsAlive() && bot->CanSeeOrDetect(creature)
                && std::find(std::begin(creature->m_spells), std::end(creature->m_spells), carrySpell) != std::end(creature->m_spells);
        });
    if ((questGossipWalking || ((!best || !bestBound) && !carryVehicleSeen && !(legResolved && !hasLeg))) && ReenterQuestGossip(bot, state, questId))
        return true;

    // A vehicle to board: the passenger kill this step handed to the target layer is over.
    if (best && !state.KillPassenger.IsEmpty())
    {
        state.KillPassenger.Clear();
        state.KillPassengerVehicle.Clear();
        state.LayerHints.Entries.clear();
        state.LayerHints.PointTried = false;
        state.LayerHints.HasPoint = false;
    }

    if (!best)
    {
        // A vehicle in reach that carries the row's spell but is ridden by a hostile passenger is no seat until
        // that passenger dies (the Acherus Deathcharger 28782's Dark Rider of Acherus 28768 accessory: its script clears the
        // vehicle's spellclick until it dies). The passenger is the step's kill target, handed to the target layer as a kill
        // step's objectives are; the nearest such vehicle clear of the elites' reach first.
        if (carrySpell)
        {
            Creature* riddenVehicle = nullptr;
            Creature* rider = nullptr;
            bool riderClear = false;
            for (Creature* creature : creatures)
            {
                if (!creature->IsAlive() || !bot->CanSeeOrDetect(creature) || state.RideSkip.count(creature->GetGUID())
                    || std::find(std::begin(creature->m_spells), std::end(creature->m_spells), carrySpell) == std::end(creature->m_spells))
                    continue;
                Vehicle const* const kit = creature->GetVehicleKit();
                if (!kit)
                    continue;
                Creature* hostile = nullptr;
                for (auto const& [seatId, seat] : kit->Seats)
                    if (Creature* const passenger = seat.Passenger.Guid.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*creature, seat.Passenger.Guid))
                        if (BotTargetMgr::IsFightable(bot, passenger, &state.LayerHints.EventActors))
                        {
                            hostile = passenger;
                            break;
                        }
                if (!hostile)
                    continue;
                bool const isClear = elites.empty() || clearance(creature, nullptr) >= BOT_VEHICLE_CLEAR_YD;
                if (!rider || (isClear && !riderClear)
                    || (isClear == riderClear && bot->GetDistance(creature) < bot->GetDistance(riddenVehicle)))
                {
                    riddenVehicle = creature;
                    rider = hostile;
                    riderClear = isClear;
                }
            }
            if (rider)
            {
                if (state.KillPassenger != rider->GetGUID() || state.KillPassengerStep != state.Step || state.KillPassengerRoute != state.Route)
                {
                    state.KillPassenger = rider->GetGUID();
                    state.KillPassengerVehicle = riddenVehicle->GetGUID();
                    state.KillPassengerStep = state.Step;
                    state.KillPassengerRoute = state.Route;
                    state.RideSpawnDone = true;     // the walk to a spawn has brought the bot to its ride
                    InteractEv("ride", bot, state, riddenVehicle->GetEntry(), riddenVehicle->GetGUID(), questId, "kill_passenger")
                        .UInt("carry_spell", carrySpell).UInt("passenger_entry", rider->GetEntry()).Str("passenger_guid", rider->GetGUID().ToString())
                        .Real("bot_yd", bot->GetExactDist2d(riddenVehicle)).Bool("clear", riderClear).Real("search_yd", searchRange).Emit();
                }
                RefreshStepBudget(state, getMSTime());
                if (HandObjectivesToLayer(bot, state, { rider->GetEntry() }, questId, 0))
                    return true;
                ApproachUnfoughtObjective(bot, state, rider);
                return true;
            }
        }
        if (carrySpell && WalkToCarryVehicleSpawn(bot, state, questId, carrySpell, searchRange))
            return true;
        if (carrySpell && state.RideNoneStep != state.Step)
        {
            state.RideNoneStep = state.Step;
            uint32 flagged = 0, seen = 0, withSpell = 0, alive = 0, fits = 0;
            for (Creature* creature : creatures)
            {
                if (!creature->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
                    continue;
                ++flagged;
                if (creature->IsAlive()) ++alive;
                if (bot->CanSeeOrDetect(creature)) ++seen;
                if (std::find(std::begin(creature->m_spells), std::end(creature->m_spells), carrySpell) != std::end(creature->m_spells)) ++withSpell;
                for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(creature->GetEntry()))
                    if (info.IsFitToRequirements(bot, creature) && sConditionMgr->IsObjectMeetingSpellClickConditions(creature->GetEntry(), info.spellId, bot, creature))
                        ++fits;
            }
            InteractEv("ride", bot, state, 0, ObjectGuid::Empty, questId, "no_candidate").UInt("carry_spell", carrySpell)
                .UInt("listed", uint32(creatures.size())).UInt("flagged", flagged).UInt("alive", alive).UInt("seen", seen)
                .UInt("with_spell", withSpell).UInt("fits", fits).Real("search_yd", searchRange).Emit();
        }
        return false;
    }

    // No vehicle is clear of the elites: the bot waits where it stands, out of their reach, for up to
    // BOT_RIDE_WAIT_CLEAR_MS (a patrol moves on: Kitrik's loop takes about 100 s), then takes the least exposed one.
    constexpr uint32 BOT_RIDE_WAIT_CLEAR_MS = 30000;
    if (!bestIsClear && !elites.empty() && !carrySpell)
    {
        uint32 const nowWait = getMSTime();
        if (state.RideWaitStep != state.Step || state.RideWaitRoute != state.Route)
        {
            state.RideWaitStep = state.Step;
            state.RideWaitRoute = state.Route;
            state.RideWaitMs = nowWait;
            InteractEv("ride", bot, state, best->GetEntry(), best->GetGUID(), questId, "waiting_for_clear")
                .Real("clearance_yd", bestClear).UInt("candidates", candidates).Real("bot_yd", bot->GetExactDist2d(best)).Emit();
        }
        if (getMSTimeDiff(state.RideWaitMs, nowWait) < BOT_RIDE_WAIT_CLEAR_MS && !bot->IsInCombat())
        {
            if (bot->isMoving())
                bot->StopMoving();
            state.HasMoveTarget = false;
            RefreshStepBudget(state, nowWait);
            return true;
        }
    }

    // A trip the leg opened toward its point (the walk back from the graveyard) ends where a vehicle is in reach.
    if (state.Trip.Mode && !state.Trip.ForRoute)
    {
        CloseTripEvent(bot, state, "arrived", "spellclick vehicle " + std::to_string(best->GetEntry()) + " in reach");
        ClearTravelPlan(state);
    }
    if (state.RidePick != best->GetGUID())
    {
        state.RidePick = best->GetGUID();
        state.RidePickWalkBestYd = std::numeric_limits<float>::max();
        EliteWatch const* worst = nullptr;
        if (!elites.empty())
            clearance(best, &worst);
        InteractEv("ride", bot, state, best->GetEntry(), best->GetGUID(), questId, "picked")
            .UInt("candidates", candidates).UInt("elites", uint32(elites.size()))
            .Real("clearance_yd", elites.empty() ? -1.0f : bestClear).Bool("clear", bestIsClear).Bool("quest_bound", bestBound)
            .Real("search_yd", searchRange).UInt("carry_spell", carrySpell).Bool("planner", planned)
            .UInt("elite_entry", worst ? worst->Elite->GetEntry() : 0)
            .Real("elite_yd", worst ? best->GetExactDist2d(worst->Elite) : -1.0f)
            .Real("bot_yd", bot->GetExactDist2d(best)).Real("x", best->GetPositionX()).Real("y", best->GetPositionY()).Emit();
    }

    // The click casts its spell between the two (Unit::HandleSpellClick), so the spell's own range applies:
    // a self-range force-cast (Crowley's Horse 44427's 67766) lands only within the two combat reaches.
    bool inClickReach = best->IsWithinDistInMap(bot, INTERACTION_DISTANCE);
    if (SpellInfo const* clickInfo = sSpellMgr->GetSpellInfo(bestSpell, best->GetMap()->GetDifficultyID());
        clickInfo && clickInfo->GetMaxRange(true) < INTERACTION_DISTANCE)
        inClickReach = best->IsWithinCombatRange(bot, clickInfo->GetMaxRange(true));
    if (!inClickReach)
    {
        BOT_QUEST_DIAG(bot, state, "walking to spellclick quest vehicle '" + best->GetName() + "' (entry "
            + std::to_string(best->GetEntry()) + ") for quest " + std::to_string(questId),
            std::to_string(best->GetExactDist(bot)) + " yd (3D) away");
        // The click's reach is tighter than MoveTo's 3 yd arrival (a self-range click spell lands within
        // the two combat reaches, measured in 3D): a bot parked 3.9 yd from Crowley's Horse 44427, 2 yd above it,
        // never clicked. Walk onto the vehicle's own spot.
        MoveToArriving(bot, state, best->GetPositionX(), best->GetPositionY(), best->GetPositionZ(), 0.5f, /*allowFly*/ false);
        // A `use` row's vehicle picked far off (a freed Acherus Deathcharger 120 yd away, walking its own
        // path) is the row's action: the walk to it, while it closes the distance, is not charged as standing in place
        // (the row failed objective_no_credit 40 yd short of the horse).
        if (float const yd = bot->GetExactDist2d(best); carrySpell && yd < state.RidePickWalkBestYd - 1.0f)
        {
            state.RidePickWalkBestYd = yd;
            RefreshStepBudget(state, getMSTime());
        }
        return true;
    }

    if (bot->isMoving())
        bot->StopMoving();

    // The planner's vehicle is boarded only while no avoid creature's reach (with the hold margins, at its
    // current position) covers it: the lane's hold backs the bot off meanwhile (BotTargetMgr). Seated within Stable Master
    // Kitrik 28683's reach, the bot took his hits on the horse and died.
    if (planned && !state.Layer.LaneHoldSpent)
    {
        float line = -1.0f;
        G3D::Vector3 const from(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
        G3D::Vector3 const at(best->GetPositionX(), best->GetPositionY(), best->GetPositionZ());
        if (Creature* const avoid = BotTargetMgr::AvoidCovering(bot, from, at, &line))
        {
            if (state.Layer.LaneBoardWaitBy != avoid->GetGUID())
                InteractEv("ride", bot, state, best->GetEntry(), best->GetGUID(), questId, "board_wait")
                    .UInt("avoid_entry", avoid->GetEntry()).Str("avoid_guid", avoid->GetGUID().ToString())
                    .Real("avoid_yd", best->GetExactDist2d(avoid)).Real("avoid_line_yd", line).Bool("in_combat", bot->IsInCombat()).Emit();
            state.Layer.LaneBoardWaitBy = avoid->GetGUID();
            BOT_QUEST_DIAG(bot, state, "waiting to board '" + best->GetName() + "': '" + avoid->GetName() + "' (entry "
                + std::to_string(avoid->GetEntry()) + ") covers it");
            RefreshStepBudget(state, getMSTime());
            return true;
        }
    }

    // One click per interval; the previous click's seat join runs on the bot's next update, so a seat that
    // comes is seen above before the next click. Each click that finds the bot still unseated counts; the fifth gives up.
    uint32 const now = getMSTime();
    if (state.RideClickMs && getMSTimeDiff(state.RideClickMs, now) < BOT_RIDE_CLICK_INTERVAL_MS)
    {
        BOT_QUEST_DIAG(bot, state, "waiting to re-click quest vehicle '" + best->GetName() + "' (entry " + std::to_string(best->GetEntry())
            + ") for quest " + std::to_string(questId), state.RideClickOutcome);
        return true;
    }
    if (state.RideClickCount >= BOT_RIDE_CLICK_MAX_UNSEATED)
    {
        std::string const detail = "vehicle '" + best->GetName() + "' (entry " + std::to_string(best->GetEntry()) + ") spell "
            + std::to_string(bestSpell) + ": " + std::to_string(state.RideClickCount) + " ride clicks left the bot unseated; last click "
            + state.RideClickOutcome;
        state.RideClickCount = 0;
        state.RideClickMs = 0;
        FailStep(bot, state, questId, PROBLEM_VEHICLE_NOT_SEATED, detail);
        return true;
    }

    // The client's right-click: CMSG_SPELL_CLICK -> Unit::HandleSpellClick.
    InteractEv("click", bot, state, best->GetEntry(), best->GetGUID(), questId, "spell_click_ride").Str("kind", "ride").UInt("spell", bestSpell).Emit();
    // Unit::HandleSpellClick(Unit*)'s loop with its verdict kept (the void overload swallows it), as BotTravelMgr's
    // spellclick hop does: each fitting row's cast, then the creature AI's OnSpellClick.
    // The click's cast carries no trigger flags (Unit::HandleSpellClick's seat -1 path), so Spell::CheckCast refuses a
    // mounted player with SPELL_FAILED_NOT_MOUNTED: Brann's Flying Machine 30134's 56603 was refused on every click of
    // a bot that rode up to it. A player dismounts first.
    bool const wasMounted = bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED);
    if (wasMounted)
        BotTravelMgr::Dismount(bot);
    bool handled = false;
    uint32 const clickEntry = best->GetVehicleKit() ? best->GetVehicleKit()->GetCreatureEntry() : best->GetEntry();
    for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(clickEntry))
        if (info.IsFitToRequirements(bot, best) && sConditionMgr->IsObjectMeetingSpellClickConditions(clickEntry, info.spellId, bot, best))
            handled = best->HandleSpellClick(bot, -1, info.spellId, TRIGGERED_NONE, &info) || handled;
    // A handled click credits a talk-to objective naming the creature, as the core's loop does. Without it a sequenced
    // objective after that talk-to stays closed, and the ride's spells serve no open objective once seated.
    if (handled)
        bot->TalkedToCreature(best->GetEntry(), best->GetGUID());
    if (best->IsAIEnabled())
        best->AI()->OnSpellClick(bot, handled);
    state.RideClickMs = now;
    ++state.RideClickCount;

    // What the click left: the cast verdict, the control-vehicle aura the bot's cast put on the vehicle, the bot's own
    // vehicle and the vehicle's seats (who holds each), and the summoner of the clicked vehicle.
    std::string outcome = "cast " + std::string(handled ? "handled" : "refused") + (wasMounted ? " (bot dismounted first)" : "")
        + (bot->IsInCombat() ? " (bot in combat)" : "")
        + ", aura " + std::to_string(bestSpell) + (best->HasAura(bestSpell, bot->GetGUID()) ? " on vehicle" : " absent")
        + ", bot vehicle " + (bot->GetVehicleBase() ? std::to_string(bot->GetVehicleBase()->GetEntry()) : std::string("none"));
    if (Vehicle const* kit = best->GetVehicleKit())
    {
        outcome += ", seats";
        for (auto const& [seatIndex, seat] : kit->Seats)
        {
            Unit const* passenger = kit->GetPassenger(seatIndex);
            outcome += " " + std::to_string(int32(seatIndex)) + "=" + (passenger ? std::to_string(passenger->GetEntry())
                + (passenger->IsPlayer() ? std::string("(player ") + passenger->GetName() + ")" : std::string()) : std::string(seat.IsEmpty() ? "empty" : "held"));
        }
    }
    else
        outcome += ", no vehicle kit";
    if (TempSummon const* summon = best->ToTempSummon())
        outcome += ", summoner " + summon->GetSummonerGUID().ToString();
    state.RideClickOutcome = outcome;
    InteractEv("click", bot, state, best->GetEntry(), best->GetGUID(), questId, "ride_click").Str("kind", "ride").UInt("click", state.RideClickCount)
        .UInt("spell", bestSpell).Str("outcome", outcome).Emit();
    return true;
}

namespace
{
    /// The unit \a bot possesses (CHARM_TYPE_POSSESS: Unit::isPossessed, its charmer the bot); none while
    /// the bot is seated on a vehicle (that charm is DriveControlledVehicle's).
    Unit* GetPossessedUnit(Player* bot)
    {
        Unit* const charm = bot->GetCharmed();
        if (!charm || !charm->isPossessed() || charm->GetCharmerGUID() != bot->GetGUID() || bot->GetVehicleBase())
            return nullptr;
        return charm;
    }

    /// The client's CMSG_PET_ACTION for \a pet (WorldSession::HandlePetAction, then HandlePetActionHelper:
    /// the ownership, alive, known-spell and CheckPetCast checks a player's click goes through).
    void SendPetAction(Player* bot, Unit* pet, uint32 packedAction, ObjectGuid target)
    {
        WorldPackets::Pet::PetAction packet((WorldPacket(CMSG_PET_ACTION)));
        packet.PetGUID = pet->GetGUID();
        packet.Action = packedAction;
        packet.TargetGUID = target;
        packet.ActionPosition = Position(pet->GetPositionX(), pet->GetPositionY(), pet->GetPositionZ());
        bot->GetSession()->HandlePetAction(packet);
    }

    /// The height a possessed flyer keeps over its target ("stay floating high enough, the soldiers will
    /// not attack you"), well inside a 100 yd siphon.
    constexpr float BOT_POSSESS_HOVER = 30.0f;
    constexpr uint32 BOT_PET_ACTION_REFIRE_MS = 8000;      // Siphon of Acherus 51859: a 6 s aura, one tick at its end
    constexpr uint32 BOT_POSSESS_MAX_REGAINS = 4;
    constexpr uint32 BOT_POSSESS_SETTLE_MS = 3000;
    char const* const STOP_PET_ACTION_SLOT_EMPTY = "pet_action_slot_empty";
}

void BotQuestMgr::TrackPetActionCredits(Player* bot, State& state)
{
    if (!state.PetActionQuestId)
        return;

    uint32 const questId = state.PetActionQuestId;
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    QuestStatus const status = bot->GetQuestStatus(questId);
    if (!quest || (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE))
    {
        state.PetActionQuestId = 0;
        state.PetActionObjectiveData.clear();
        return;
    }

    std::vector<QuestObjective> const& objectives = quest->GetObjectives();
    if (state.PetActionObjectiveData.size() != objectives.size())
        state.PetActionObjectiveData.resize(objectives.size(), 0);
    for (size_t i = 0; i < objectives.size(); ++i)
    {
        QuestObjective const& objective = objectives[i];
        if (objective.StorageIndex < 0)
            continue;
        int32 const data = bot->GetQuestObjectiveData(objective);
        if (data <= state.PetActionObjectiveData[i])
            continue;

        state.PetActionObjectiveData[i] = data;
        std::string name;
        if (objective.Type == QUEST_OBJECTIVE_MONSTER)
            if (CreatureTemplate const* tmpl = sObjectMgr->GetCreatureTemplate(uint32(objective.ObjectID)))
                name = tmpl->Name;
        Unit* const charm = GetPossessedUnit(bot);
        BotEvent("Guide", "pet_action", "credited").Bot(bot).UInt("quest_id", questId).UInt("objective", uint32(i + 1))
            .Int("object_id", objective.ObjectID).Int("count", data).UInt("spell", state.PetActionSpell)
            .Str("name", name).UInt("amount", objective.Amount).UInt("slot", state.PetActionSlot)
            .UInt("charm_entry", charm ? charm->GetEntry() : 0u).Bool("complete", status == QUEST_STATUS_COMPLETE).Emit();
    }
}

bool BotQuestMgr::ReleasePossession(Player* bot, State& state, char const* why)
{
    Unit* const charm = GetPossessedUnit(bot);
    if (!charm)
        return false;
    InteractEv("pet_action", bot, state, charm->GetEntry(), charm->GetGUID(), state.PetActionQuestId, "dismissed").Str("why", why).Emit();
    if (charm->isMoving())
        charm->StopMoving();
    SendPetAction(bot, charm, MAKE_UNIT_ACTION_BUTTON(COMMAND_ABANDON, ACT_COMMAND), ObjectGuid::Empty);
    state.PossessedGuid.Clear();
    state.PossessMoving = false;
    return true;
}

bool BotQuestMgr::DrivePossessedUnit(Player* bot, State& state, BotGuideStep const& step)
{
    if (!state.Route)
        return false;

    Unit* const charm = GetPossessedUnit(bot);
    uint32 const now = getMSTime();

    if (!step.PetAction)
    {
        // A possession the pet actions took for a quest that is done (or a step of another quest is up) is left the
        // way a player leaves it: the pet bar's dismiss command (COMMAND_ABANDON -> Player::StopCastingCharm).
        if (charm && state.PetActionQuestId && charm->GetGUID() == state.PossessedGuid
            && (bot->GetQuestStatus(state.PetActionQuestId) != QUEST_STATUS_INCOMPLETE
                || (step.QuestId && step.QuestId != state.PetActionQuestId)))
        {
            InteractEv("pet_action", bot, state, charm->GetEntry(), charm->GetGUID(), state.PetActionQuestId, "dismissed")
                .Str("why", "no_pet_action_at_step")
                .Str("quest_status", bot->GetQuestStatus(state.PetActionQuestId) == QUEST_STATUS_INCOMPLETE ? "incomplete" : "done")
                .Str("step_action", ActionName(step.Action)).UInt("step_quest", step.QuestId).Emit();
            if (charm->isMoving())
                charm->StopMoving();
            SendPetAction(bot, charm, MAKE_UNIT_ACTION_BUTTON(COMMAND_ABANDON, ACT_COMMAND), ObjectGuid::Empty);
            state.PossessedGuid.Clear();
            state.PossessMoving = false;
            return true;
        }
        return false;
    }

    // Seated on a vehicle, the pet bar is the vehicle's own spells (Deliver Stolen Horse 52264 is slot 1 of
    // the Havenshire horses for 12680's `|petaction 1` row): DriveControlledVehicle / UseQuestVehicleSpell cast them.
    if (bot->GetVehicle())
        return false;

    uint32 const questId = step.QuestId ? step.QuestId : state.CurrentQuest;
    Quest const* quest = questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
    if (!quest || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
    {
        // A pet action with no open objective to serve (`Use the "Recall Eye of Acherus" ability |petaction 5` once
        // 12641's objectives are in): fired once while the unit is still possessed; the step's own rules do the rest.
        if (!charm || state.PetActionFiredStep == state.Step + 1)
            return false;
        CharmInfo* const info = charm->GetCharmInfo();
        UnitActionBarEntry const* const entry = (info && step.PetAction <= MAX_UNIT_ACTION_BAR_INDEX)
            ? info->GetActionBarEntry(uint8(step.PetAction - 1)) : nullptr;
        if (!entry || !entry->IsActionBarForSpell() || !entry->GetAction())
            return false;
        state.PetActionFiredStep = state.Step + 1;
        if (charm->isMoving())
            charm->StopMoving();
        InteractEv("pet_action", bot, state, charm->GetEntry(), charm->GetGUID(), questId, "fired").Str("why", "no_open_objective")
            .UInt("slot", step.PetAction).UInt("spell", entry->GetAction()).Emit();
        SendPetAction(bot, charm, entry->packedData, ObjectGuid::Empty);
        RefreshStepBudget(state, now);
        return true;
    }

    // The row's own objective (Zygor's 1-based `|q` index): full means the bound/done rules advance the row.
    QuestObjective const* objective = nullptr;
    if (step.ObjectiveIndex >= 1 && size_t(step.ObjectiveIndex) <= quest->GetObjectives().size())
    {
        objective = &quest->GetObjectives()[size_t(step.ObjectiveIndex - 1)];
        if (objective->StorageIndex >= 0 && bot->GetQuestObjectiveData(*objective) >= objective->Amount)
            return false;
    }

    if (!charm)
    {
        // The possession ended before the quest did (the aura ran out, the unit was dismissed or died): the bot takes
        // it again through the quest's click step (GO 191609 for the Eye), the way a player re-clicks the mechanism.
        uint32 clickIndex = uint32(state.Route->Steps.size());
        for (uint32 i = state.Step; i > 0; --i)
        {
            BotGuideStep const& candidate = state.Route->Steps[i - 1];
            // Zygor's click line carries no `|q` of its own (`click Eye of Acherus Control Mechanism##191609`).
            if ((candidate.QuestId == questId || !candidate.QuestId) && candidate.Action == BotGuideAction::Click)
            {
                clickIndex = i - 1;
                break;
            }
            if (candidate.QuestId == questId && candidate.Action == BotGuideAction::Accept)
                break;
            // The quest's `|invehicle` leg boarded the vehicle whose bar the slot is: the row's own action
            // (DoUse -> RewindToVehicleLeg) rides it again, not a possession click further back.
            if (candidate.QuestId == questId && candidate.InVehicle)
                return false;
        }
        if (clickIndex == state.Route->Steps.size() || state.PossessRegainCount >= BOT_POSSESS_MAX_REGAINS)
        {
            BOT_QUEST_DIAG(bot, state, "step " + std::to_string(state.Step) + " fires pet-bar slot " + std::to_string(step.PetAction)
                + " of a possessed unit and the bot possesses none" + (clickIndex == state.Route->Steps.size()
                    ? std::string("; the quest has no click step before it") : std::string("; regains spent")));
            return false;
        }
        ++state.PossessRegainCount;
        BotGuideStep const& click = state.Route->Steps[clickIndex];
        InteractEv("pet_action", bot, state, 0, ObjectGuid::Empty, questId, "regaining").UInt("slot", step.PetAction)
            .UInt("click_step", clickIndex).UInt("gameobject", click.GameObjectId).UInt("attempt", state.PossessRegainCount).Emit();
        state.Step = clickIndex;
        state.EvWhy = "rewind";
        RefreshStepBudget(state, now);
        state.AttackTarget.Clear();
        state.HasMoveTarget = false;
        state.PossessedGuid.Clear();
        state.PossessMoving = false;
        ClearTravelPlan(state);
        state.CursorDirty = true;
        return true;
    }

    // The body stays where it is: its movement is the possessed unit's now.
    if (bot->isMoving())
        bot->StopMoving();
    state.HasMoveTarget = false;

    if (state.PossessedGuid != charm->GetGUID())
    {
        state.PossessedGuid = charm->GetGUID();
        state.PossessMoving = false;
        state.PossessControlled = false;
        state.PossessFreeMs = 0;
        state.PetActionFiredMs = 0;
        InteractEv("pet_action", bot, state, charm->GetEntry(), charm->GetGUID(), questId, "possessed").UInt("slot", step.PetAction).Emit();
    }

    CharmInfo* const charmInfo = charm->GetCharmInfo();
    UnitActionBarEntry const* const slot = (charmInfo && step.PetAction <= MAX_UNIT_ACTION_BAR_INDEX)
        ? charmInfo->GetActionBarEntry(uint8(step.PetAction - 1)) : nullptr;
    SpellInfo const* const slotSpell = (slot && slot->IsActionBarForSpell() && slot->GetAction())
        ? sSpellMgr->GetSpellInfo(slot->GetAction(), charm->GetMap()->GetDifficultyID()) : nullptr;
    if (!slotSpell)
    {
        std::string const detail = "pet-bar slot " + std::to_string(step.PetAction) + " of possessed '" + charm->GetName()
            + "' (entry " + std::to_string(charm->GetEntry()) + ") holds no spell";
        RecordProblem(bot, state, questId, STOP_PET_ACTION_SLOT_EMPTY, detail);
        FailStep(bot, state, questId, STOP_PET_ACTION_SLOT_EMPTY, detail);
        return true;
    }

    if (state.PetActionQuestId != questId)
    {
        state.PetActionQuestId = questId;
        state.PetActionObjectiveData.assign(quest->GetObjectives().size(), 0);
        for (size_t i = 0; i < quest->GetObjectives().size(); ++i)
            if (quest->GetObjectives()[i].StorageIndex >= 0)
                state.PetActionObjectiveData[i] = bot->GetQuestObjectiveData(quest->GetObjectives()[i]);
    }
    state.PetActionSlot = step.PetAction;
    state.PetActionSpell = slotSpell->Id;

    // Not controllable yet: the unit's own script holds it (rooted, or flying its scripted path - the Eye roots 7 s,
    // flies to New Avalon, roots again and grants control 2.5 s after it arrives).
    if (state.PossessMoving && charm->movespline->Finalized())
        state.PossessMoving = false;
    bool const rooted = charm->HasUnitState(UNIT_STATE_ROOT) || charm->HasAuraType(SPELL_AURA_MOD_ROOT)
        || charm->HasAuraType(SPELL_AURA_MOD_ROOT_2);
    bool const scripted = !charm->movespline->Finalized() && !state.PossessMoving;
    if (rooted || scripted)
        state.PossessFreeMs = 0;
    else if (!state.PossessFreeMs)
        state.PossessFreeMs = now;
    // Free for BOT_POSSESS_SETTLE_MS before the first flight: the Eye is unrooted 1.2 s before its script launches the
    // scripted path, and a flight issued in that gap would be replaced by (or cut short) the script's own.
    bool const settling = !state.PossessMoving && state.PossessFreeMs && getMSTimeDiff(state.PossessFreeMs, now) < BOT_POSSESS_SETTLE_MS
        && !state.PossessControlled;
    if (rooted || scripted || settling)
    {
        if (!state.PossessWaitLogMs || getMSTimeDiff(state.PossessWaitLogMs, now) >= 5000)
        {
            state.PossessWaitLogMs = now;
            BOT_QUEST_DIAG(bot, state, "waiting for control of possessed '" + charm->GetName() + "' (entry "
                + std::to_string(charm->GetEntry()) + "): " + (rooted ? "rooted" : scripted ? "moving on its own path" : "settling"),
                "at (" + std::to_string(int32(charm->GetPositionX())) + ", " + std::to_string(int32(charm->GetPositionY()))
                + ", " + std::to_string(int32(charm->GetPositionZ())) + ")");
        }
        RefreshStepBudget(state, now);
        return true;
    }

    state.PossessControlled = true;

    // Where to fly: above the row's objective creature when the unit sees it, else above the step's point.
    Creature* target = nullptr;
    if (objective && objective->Type == QUEST_OBJECTIVE_MONSTER && objective->ObjectID > 0)
        target = charm->FindNearestCreature(uint32(objective->ObjectID), 400.0f, true);
    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (target)
    {
        x = target->GetPositionX();
        y = target->GetPositionY();
        z = target->GetPositionZ();
    }
    else if (!step.HasCoordinate() || !sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
    {
        x = charm->GetPositionX();
        y = charm->GetPositionY();
        z = charm->GetPositionZ() - BOT_POSSESS_HOVER;
    }
    float const hoverZ = std::max(z + BOT_POSSESS_HOVER, charm->GetMap()->GetHeight(charm->GetPhaseShift(), x, y, z + 50.0f, true, 200.0f) + BOT_POSSESS_HOVER);

    if (charm->GetExactDist2d(x, y) > 6.0f || std::fabs(charm->GetPositionZ() - hoverZ) > 10.0f)
    {
        if (!state.PossessMoving || std::fabs(state.PossessMoveX - x) > 2.0f || std::fabs(state.PossessMoveY - y) > 2.0f)
        {
            state.PossessMoving = true;
            state.PossessMoveX = x;
            state.PossessMoveY = y;
            state.PossessMoveZ = hoverZ;
            float const speed = std::max(charm->GetSpeed(MOVE_FLIGHT), charm->GetSpeed(MOVE_RUN));
            std::function<void(Movement::MoveSplineInit&)> initializer = [x, y, hoverZ, speed](Movement::MoveSplineInit& init)
            {
                init.MoveTo(x, y, hoverZ, false);
                init.SetFly();
                init.SetVelocity(speed);
            };
            charm->GetMotionMaster()->LaunchMoveSpline(std::move(initializer), 0, MOTION_PRIORITY_NORMAL, POINT_MOTION_TYPE);
            InteractEv("pet_action", bot, state, charm->GetEntry(), charm->GetGUID(), questId, "flying").UInt("objective", step.ObjectiveIndex)
                .Real("x", x).Real("y", y).Real("z", hoverZ).UInt("target_entry", target ? target->GetEntry() : 0u)
                .Real("yd", charm->GetExactDist(x, y, hoverZ)).Real("speed", speed).Emit();
        }
        RefreshStepBudget(state, now);
        return true;
    }

    // Fired from a standstill: a siphon started while the flight's last yards still run does not credit.
    if (!charm->movespline->Finalized())
        return true;
    if (state.PetActionFiredMs && getMSTimeDiff(state.PetActionFiredMs, now) < BOT_PET_ACTION_REFIRE_MS)
        return true;    // the last firing's effect is still running (Siphon of Acherus credits at its 6 s tick)

    state.PetActionFiredMs = now;
    ++state.PetActionFireCount;
    InteractEv("pet_action", bot, state, charm->GetEntry(), charm->GetGUID(), questId, "fired").UInt("slot", step.PetAction)
        .UInt("spell", slotSpell->Id).Str("spell_name", slotSpell->SpellName->Str[LOCALE_enUS]).UInt("objective", step.ObjectiveIndex)
        .UInt("target_entry", target ? target->GetEntry() : 0u).Int("yd", target ? int32(charm->GetExactDist(target)) : -1)
        .UInt("firing", state.PetActionFireCount).Emit();
    SendPetAction(bot, charm, slot->packedData, ObjectGuid::Empty);
    return true;
}

bool BotQuestMgr::UseQuestVehicleSpell(Player* bot, State& state, uint32 questId)
{
    Unit* const vehicleBase = bot->GetVehicleBase();
    if (!vehicleBase)
    {
        // The ride aura is on but the seat is joined on the vehicle's next update
        // (Unit::_EnterVehicle's VehicleJoinEvent): hold instead of failing the step.
        if (bot->HasAuraType(SPELL_AURA_CONTROL_VEHICLE))
        {
            BOT_QUEST_DIAG(bot, state, "boarding a quest vehicle for quest " + std::to_string(questId));
            return true;
        }
        return false;
    }

    Creature* const vehicle = vehicleBase->ToCreature();
    if (!vehicle || !sObjectMgr->GetQuestTemplate(questId) || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    // The scene item's own vehicle is held by UseSceneItem (this returned true every tick, so the hold that
    // refreshes the step's budget never ran and the 30 s use budget expired seated).
    if (IsSceneItemVehicle(bot, vehicle, state.SceneStep == state.Step && state.SceneUseMs))
        return false;

    if (bot->isMoving())
        bot->StopMoving();

    // A vehicle the bot controls is driven into its spell's range (Reaping Blows only lands
    // within melee reach); one a script drives keeps its own ride.
    // A vehicle whose own script runs a path (Crowley's Horse 35231 for 14212) is never driven.
    bool const drive = vehicle->GetCharmerGUID() == bot->GetGUID() && !VehicleRunsOwnPath(vehicle);
    VehicleEngage const engage = EngageFromQuestVehicle(bot, state, questId, vehicle, drive);
    if (engage == VehicleEngage::Cast || engage == VehicleEngage::Driving)
        return true;

    BOT_QUEST_DIAG(bot, state, "riding quest vehicle '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry())
        + ") for quest " + std::to_string(questId) + ": no objective target in reach of its spells yet");
    return true;
}

namespace
{
    /// \a caster is in \a spellInfo's range of \a target: the melee reach for a melee-range spell
    /// (Spell::GetMinMaxRange), else the spell's max range less a margin; a spell that takes no unit
    /// target (a self buff) is "in range" of anything within \a selfReach.
    bool IsInSpellReach(Unit const* caster, Unit const* target, SpellInfo const* spellInfo, float selfReach)
    {
        if (!(spellInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK))
            return caster->GetDistance(target) <= selfReach;
        if (spellInfo->RangeEntry && (spellInfo->RangeEntry->Flags & SPELL_RANGE_MELEE))
            return caster->IsWithinMeleeRange(target);
        return caster->GetDistance(target) <= std::max(2.0f, spellInfo->GetMaxRange(false, caster) - 1.5f);
    }

    /// \a caster's \a spellInfo reaches \a target by the server's own measure (Spell::GetMinMaxRange +
    /// Spell::CheckRange, strict): the exact distance between the two against the spell's min/max range for that
    /// target plus both combat reaches, with no movement bonus or spell mod (a conservative pick) and a 0.5 yd margin.
    bool InServerSpellRange(Unit const* caster, Unit const* target, SpellInfo const* spellInfo)
    {
        if (!spellInfo->RangeEntry)
            return true;
        if (spellInfo->RangeEntry->Flags & SPELL_RANGE_MELEE)
            return caster->IsWithinMeleeRange(target);

        // A spell aimed at a point (Throw Torch 67063: TARGET_UNIT_DEST_AREA_ENTRY, explicit mask DEST_LOCATION) is
        // cast at the target's position: Spell::InitExplicitTargets drops the unit, so the server measures the exact
        // distance to that point with no combat reach - a stalker at 42 yd by GetDistance is out of its 45 yd.
        bool const unitAimed = (spellInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK) != 0;
        SpellRange range = caster->GetSpellMinMaxRangeForTarget(unitAimed ? target : nullptr, spellInfo);
        if (spellInfo->RangeEntry->Flags & SPELL_RANGE_RANGED)
            range.Min += caster->GetMeleeRange(unitAimed ? target : caster);
        float const reach = unitAimed ? caster->GetCombatReach() + target->GetCombatReach() : 0.0f;
        if (range.Min > 0.0f && !(spellInfo->RangeEntry->Flags & SPELL_RANGE_RANGED))
            range.Min += reach;
        float const maxRange = std::max(0.0f, range.Max + reach - 1.0f);
        float const distSq = caster->GetExactDistSq(target);
        return distSq <= maxRange * maxRange && (range.Min <= 0.0f || distSq >= (range.Min + 0.5f) * (range.Min + 0.5f));
    }

    /// \a vehicle's own script moves it - its waypoint path is running, or its SmartAI starts one
    /// (SMART_ACTION_WP_START in its creature script or in a timed actionlist the script calls). Crowley's Horse
    /// 35231 starts path 35231 5 s after the summon and ejects the rider at the end: the rider only casts.
    bool VehicleRunsOwnPath(Creature const* vehicle)
    {
        // A waypoint generator counts while it moves the vehicle: an Acherus Deathcharger 28782 left by its
        // Dark Rider kept a stalled one, and the bot that boarded it sat at the stable without the leg completing.
        if (vehicle->GetMotionMaster()->GetCurrentMovementGeneratorType() == WAYPOINT_MOTION_TYPE && !vehicle->movespline->Finalized())
            return true;
        if (vehicle->GetAIName() != "SmartAI")
            return false;

        static std::mutex cacheMutex;
        static std::unordered_map<uint32, bool> cache;
        uint32 const entry = vehicle->GetEntry();
        std::lock_guard<std::mutex> lock(cacheMutex);
        if (auto itr = cache.find(entry); itr != cache.end())
            return itr->second;

        bool starts = false;
        for (SmartScriptHolder const& e : sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE))
        {
            if (e.GetActionType() == SMART_ACTION_WP_START)
                starts = true;
            else if (e.GetActionType() == SMART_ACTION_CALL_TIMED_ACTIONLIST)
                for (SmartScriptHolder const& a : sSmartScriptMgr->GetScript(int32(e.action.timedActionList.id), SMART_SCRIPT_TYPE_TIMED_ACTIONLIST))
                    if (a.GetActionType() == SMART_ACTION_WP_START)
                        starts = true;
            if (starts)
                break;
        }
        cache.emplace(entry, starts);
        return starts;
    }

    /// Every creature template whose KillCredit names \a creditEntry, spawned or not. A quest vehicle aims at the
    /// living creatures around it, so a credit creature that exists only as an event's summons (the Primalist army
    /// the Arcane Disc 193845 fires on) is a target too; GetKillCreditCreatures keeps only spawned templates, the
    /// ones a walk can be planned to.
    std::vector<uint32> const& KillCreditEntriesInWorld(uint32 creditEntry)
    {
        static std::vector<uint32> const none;
        auto const& index = GetKillCreditIndex();
        auto const itr = index.find(creditEntry);
        return itr != index.end() ? itr->second : none;
    }

    /// How long a quest vehicle's spell skips a target it hit or the server refused as out of range.
    constexpr uint32 BOT_VEHICLE_TARGET_SKIP_MS = 30 * IN_MILLISECONDS;

    /// How long an attacker of the ride is not aimed at again after a hit or a range refusal: Throw Torch's
    /// stalker despawns 3 s after its hit, so one still on the ride after this was missed.
    constexpr uint32 BOT_VEHICLE_ATTACKER_SKIP_MS = 4 * IN_MILLISECONDS;

    /// How far a bot throws itself with a vehicle's trajectory spell: the Two By Sea ships lie 115-140 yd off the catapults.
    constexpr float BOT_VEHICLE_LAUNCH_REACH = 200.0f;

    /// \a spellInfo has an effect aimed with a trajectory (TARGET_DEST_TRAJ): the client sends its pitch and speed.
    bool HasTrajDestEffect(SpellInfo const* spellInfo)
    {
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            if (effect.TargetA.GetTarget() == TARGET_DEST_TRAJ || effect.TargetB.GetTarget() == TARGET_DEST_TRAJ)
                return true;
        return false;
    }

    /// \a spellInfo throws the rider (Forsaken Catapult 36283's Launch 68659: a trajectory with neither damage nor a
    /// missile of its own), as opposed to a missile fired along a trajectory at the target (Burning Bark 382778:
    /// TRIGGER_MISSILE to the aimed point, plus a cone of damage).
    bool IsRiderLaunch(SpellInfo const* spellInfo)
    {
        if (!HasTrajDestEffect(spellInfo))
            return false;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE) || effect.IsEffect(SPELL_EFFECT_TRIGGER_MISSILE))
                return false;
        return true;
    }

    /// The area a vehicle spell hits around or in front of \a caster: the largest radius of an area or cone it selects
    /// from the caster, its own or that of the spell it triggers on the caster (Call of Life 383133: a periodic trigger
    /// of 383135, a 35 yd cone, every 250 ms), whether that is a cone (the caster must face the target), and whether a
    /// harmful spell hits that area (a self aura that only triggers it reads as a helpful spell).
    void SelfAreaOf(SpellInfo const* spellInfo, Unit const* caster, float& reach, bool& cone, bool& harmful, bool triggered = false)
    {
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if (effect.TargetA.GetSelectionCategory() == TARGET_SELECT_CATEGORY_CONE)
            {
                cone = true;
                harmful = harmful || !spellInfo->IsPositive();
                reach = std::max(reach, effect.CalcRadius(caster, SpellTargetIndex::TargetA).Max);
            }
            Targets const a = effect.TargetA.GetTarget();
            if (a == TARGET_DEST_CASTER || a == TARGET_SRC_CASTER || a == TARGET_UNIT_CASTER)
            {
                SpellTargetSelectionCategories const b = effect.TargetB.GetSelectionCategory();
                if (b == TARGET_SELECT_CATEGORY_AREA || b == TARGET_SELECT_CATEGORY_CONE)
                {
                    cone = cone || b == TARGET_SELECT_CATEGORY_CONE;
                    harmful = harmful || !spellInfo->IsPositive();
                    reach = std::max(reach, effect.CalcRadius(caster, SpellTargetIndex::TargetB).Max);
                }
                else if (effect.TargetA.GetSelectionCategory() == TARGET_SELECT_CATEGORY_AREA)
                    reach = std::max(reach, effect.CalcRadius(caster, SpellTargetIndex::TargetA).Max);

                if (!triggered && a == TARGET_UNIT_CASTER && effect.TriggerSpell
                    && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL)))
                    if (SpellInfo const* const next = sSpellMgr->GetSpellInfo(effect.TriggerSpell, caster->GetMap()->GetDifficultyID()))
                        SelfAreaOf(next, caster, reach, cone, harmful, true);
            }
        }
    }

    /// \a spellInfo wears its target down (damage, a damaging missile, or a harmful area it triggers): a target it hit stays
    /// its target until it dies. A spell whose hit is the credit (Throw Torch 67063) is not aimed at the same target again.
    bool WearsTargetDown(SpellInfo const* spellInfo, bool harmfulArea)
    {
        if (harmfulArea)
            return true;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE) || effect.IsEffect(SPELL_EFFECT_TRIGGER_MISSILE)
                || effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE))
                return true;
        return false;
    }

    /// How far from its target a vehicle casts a spell that hits an area around or in front of it. A self aura that
    /// triggers a harmful cone (Call of Life 383133: 383135 every 250 ms for 3 s) is cast from half the cone's reach,
    /// where the target stays in it while both move: cast from the edge (34 yd of 35), it hit the Relentless Gust 194159
    /// and the Pupstingers 194142 almost never and held the whelp there.
    float SelfAreaCastReach(SpellInfo const* spellInfo, float selfReach, bool harmfulArea)
    {
        if (harmfulArea && spellInfo->IsPositive())
            return std::max(2.0f, selfReach / 2.0f);
        return std::max(2.0f, selfReach - 2.0f);
    }

    /// A cone spell hits what is in front of the vehicle: one that does not face \a target is turned to it first (the
    /// cast waits for the next tick). True when the vehicle was turned. A target almost straight above or below the
    /// vehicle has no stable bearing (the whelp flipped between north and south over a Weedling 1 yd off its axis and
    /// never cast): it is cast at as it is.
    bool TurnVehicleForCone(Unit* vehicle, Unit const* target, bool cone)
    {
        if (!cone || vehicle->HasInArc(float(M_PI) / 3.0f, target) || vehicle->GetExactDist2d(target) < 5.0f)
            return false;
        vehicle->StopMoving();
        vehicle->SetFacingToObject(target);
        return true;
    }

    /// The aim a player gives a trajectory spell cast from \a caster at \a target: the destination is the highest
    /// surface over the target within 30 yd (a ship's deck over a captain below it, else the target's own floor),
    /// reached by a 45-degree arc (the pitch and speed of a projectile that lands there under Movement::gravity).
    SpellCastTargets AimTrajectory(Unit* caster, Unit const* target)
    {
        Position dest = target->GetPosition();
        float const top = caster->GetMap()->GetHeight(caster->GetPhaseShift(), dest.GetPositionX(), dest.GetPositionY(),
            dest.GetPositionZ() + 30.0f, true, 35.0f);
        if (top > dest.GetPositionZ() && top > INVALID_HEIGHT)
            dest.m_positionZ = top;

        SpellCastTargets targets;
        targets.SetSrc(*caster);
        targets.SetDst(dest);
        float const pitch = float(M_PI) / 4.0f;
        float const d = caster->GetExactDist2d(dest);
        float const dz = dest.GetPositionZ() - caster->GetPositionZ();
        float const cosPitch = std::cos(pitch);
        float const denom = 2.0f * cosPitch * cosPitch * (d * std::tan(pitch) - dz);
        targets.SetPitch(pitch);
        targets.SetSpeed(denom > 0.0f ? std::sqrt(Movement::gravity * d * d / denom) : 0.0f);
        return targets;
    }
}

bool BotQuestMgr::CastVehicleSpellAtAttackers(Player* bot, State& state, uint32 questId, Creature* vehicle)
{
    if (!vehicle || vehicle->HasUnitState(UNIT_STATE_CASTING))
        return false;

    // Who is on the ride: the rider's attackers and the vehicle's own (a stalker that bites the horse).
    std::vector<Unit*> attackers;
    for (Unit* const attacker : bot->getAttackers())
        if (attacker && attacker->IsAlive() && attacker != vehicle && attacker->IsCreature())
            attackers.push_back(attacker);
    for (Unit* const attacker : vehicle->getAttackers())
        if (attacker && attacker->IsAlive() && attacker != bot && attacker->IsCreature()
            && std::find(attackers.begin(), attackers.end(), attacker) == attackers.end())
            attackers.push_back(attacker);
    if (attackers.empty())
        return false;

    Quest const* const quest = questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
    uint32 const nowMs = getMSTime();
    for (uint32 spellId : vehicle->m_spells)
    {
        SpellInfo const* const spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, vehicle->GetMap()->GetDifficultyID()) : nullptr;
        if (!spellInfo)
            continue;
        float selfReach = 0.0f;
        bool cone = false;
        bool harmfulArea = false;
        SelfAreaOf(spellInfo, vehicle, selfReach, cone, harmfulArea);
        // A launcher (TARGET_DEST_TRAJ) throws the rider itself; it is never a defence.
        if ((spellInfo->IsPositive() && !harmfulArea) || IsRiderLaunch(spellInfo))
            continue;

        // What the spell is for, as EngageFromQuestVehicle reads it: the creatures its implicit-target conditions let
        // it hit, and the quest's MONSTER objectives (open or not) with their kill-credit creatures.
        std::vector<uint32> entries;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            if (effect.ImplicitTargetConditions)
                for (Condition const& condition : *effect.ImplicitTargetConditions)
                    if (condition.ConditionType == CONDITION_OBJECT_ENTRY_GUID && !condition.NegativeCondition
                        && condition.ConditionValue1 == TYPEID_UNIT && condition.ConditionValue2)
                        entries.push_back(condition.ConditionValue2);
        if (quest)
            for (QuestObjective const& objective : quest->GetObjectives())
                if (objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0)
                {
                    entries.push_back(uint32(objective.ObjectID));
                    for (uint32 entry : KillCreditEntriesInWorld(uint32(objective.ObjectID)))
                        entries.push_back(entry);
                }
        if (entries.empty())
            continue;

        bool const traj = HasTrajDestEffect(spellInfo);
        bool const aimed = traj || (spellInfo->GetExplicitTargetMask() & (TARGET_FLAG_UNIT_MASK | TARGET_FLAG_DEST_LOCATION)) != 0;
        float const castReach = !aimed && selfReach > 0.0f ? SelfAreaCastReach(spellInfo, selfReach, harmfulArea)
                                                           : std::max(spellInfo->GetMaxRange(false), 50.0f);
        // An area spell (Throw Torch: TARGET_UNIT_DEST_AREA_ENTRY, 5 yd) hits every listed creature around its point: the
        // attacker whose area covers the most attackers is aimed at, the nearest of those first.
        float areaRadius = 0.0f;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if (effect.TargetA.GetSelectionCategory() == TARGET_SELECT_CATEGORY_AREA)
                areaRadius = std::max(areaRadius, effect.CalcRadius(vehicle, SpellTargetIndex::TargetA).Max);
            if (effect.TargetB.GetSelectionCategory() == TARGET_SELECT_CATEGORY_AREA)
                areaRadius = std::max(areaRadius, effect.CalcRadius(vehicle, SpellTargetIndex::TargetB).Max);
        }
        auto covered = [&](Unit const* center)
        {
            uint32 n = 0;
            for (Unit const* other : attackers)
                if (std::find(entries.begin(), entries.end(), other->GetEntry()) != entries.end()
                    && (other == center || (areaRadius > 0.0f && center->GetExactDist(other) <= areaRadius)))
                    ++n;
            return n;
        };
        Unit* target = nullptr;
        uint32 targetCovers = 0;
        for (Unit* const attacker : attackers)
        {
            if (std::find(entries.begin(), entries.end(), attacker->GetEntry()) == entries.end())
                continue;
            // One the spell just hit is on its way out (Throw Torch's stalker despawns 3 s after the hit): not aimed at
            // again until that has had time to happen. The objective pass's 30 s skip does not hold an attacker back.
            if (auto skip = state.VehicleTargetSkip.find(attacker->GetGUID());
                skip != state.VehicleTargetSkip.end() && getMSTimeDiff(skip->second, nowMs) < BOT_VEHICLE_ATTACKER_SKIP_MS)
                continue;
            bool const inRange = aimed ? InServerSpellRange(vehicle, attacker, spellInfo)
                                       : IsInSpellReach(vehicle, attacker, spellInfo, castReach)
                                         && (selfReach <= 0.0f || vehicle->IsWithinLOSInMap(attacker));
            if (!inRange)
                continue;
            uint32 const covers = covered(attacker);
            if (!target || covers > targetCovers
                || (covers == targetCovers && vehicle->GetExactDistSq(attacker) < vehicle->GetExactDistSq(target)))
            {
                target = attacker;
                targetCovers = covers;
            }
        }
        if (!target || vehicle->GetSpellHistory()->HasCooldown(spellInfo))
            continue;
        if (TurnVehicleForCone(vehicle, target, cone))
            return true;

        SpellCastResult const result = traj ? vehicle->CastSpell(AimTrajectory(vehicle, target), spellId, CastSpellExtraArgs())
                                            : vehicle->CastSpell(target, spellId, CastSpellExtraArgs());
        if (result == SPELL_FAILED_NOT_READY)
            continue;
        if (result == SPELL_CAST_OK || result == SPELL_FAILED_OUT_OF_RANGE || result == SPELL_FAILED_LINE_OF_SIGHT)
            state.VehicleTargetSkip[target->GetGUID()] = nowMs;
        InteractEv("cast", bot, state, target->GetEntry(), target->GetGUID(), questId, result == SPELL_CAST_OK ? "cast" : "refused")
            .Str("kind", "vehicle_attacker").UInt("spell", spellId).UInt("vehicle", vehicle->GetEntry()).UInt("cast_result", uint32(result))
            .Str("victim_is", target->GetVictim() == vehicle ? "vehicle" : target->GetVictim() == bot ? "rider" : "ride")
            .Real("exact_yd", vehicle->GetExactDist(target)).Int("area_covers", int64(targetCovers))
            .UInt("target_hp", uint32(target->GetHealth())).UInt("target_max_hp", uint32(target->GetMaxHealth()))
            .UInt("target_level", target->GetLevel()).Bool("target_evading", target->IsCreature() && target->ToCreature()->IsInEvadeMode())
            .UInt("rider_attackers", uint32(bot->getAttackers().size())).UInt("vehicle_attackers", uint32(vehicle->getAttackers().size()))
            .Real("rider_hp_pct", bot->GetHealthPct())
            .Real("vehicle_hp_pct", vehicle->GetHealthPct()).UInt("vehicle_max_hp", vehicle->GetMaxHealth()).UInt("vehicle_level", vehicle->GetLevel())
            .Str("quest_status", !quest ? "no_quest" : bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE ? "open" : "done").Emit();
        if (result == SPELL_CAST_OK)
        {
            RefreshStepBudget(state, nowMs);
            state.WeaponVehicle = vehicle->GetGUID();
            return true;
        }
    }
    return false;
}

BotQuestMgr::VehicleEngage BotQuestMgr::EngageFromQuestVehicle(Player* bot, State& state, uint32 questId, Creature* vehicle, bool drive)
{
    for (auto itr = state.VehicleTargetSkip.begin(); itr != state.VehicleTargetSkip.end();)
        itr = getMSTimeDiff(itr->second, getMSTime()) >= BOT_VEHICLE_TARGET_SKIP_MS ? state.VehicleTargetSkip.erase(itr) : std::next(itr);

    // A leap the vehicle's spell started (a jump to its target) runs to its landing: a drive order issued meanwhile
    // replaces the jump's spline and sets the vehicle down short of the target.
    if (vehicle && vehicle->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == EFFECT_MOTION_TYPE)
    {
        RefreshStepBudget(state, getMSTime());
        return drive ? VehicleEngage::Driving : VehicleEngage::Cast;
    }

    // The ride's own attackers first - each Throw Torch hit despawns its stalker 3 s later and credits it - and
    // after the objective is done too: the 14212 riders reached 30/30 and were then killed on the horse by the
    // stalkers that kept pace with it, with no torch thrown at them.
    if (vehicle && CastVehicleSpellAtAttackers(bot, state, questId, vehicle))
        return VehicleEngage::Cast;

    Quest const* const quest = sObjectMgr->GetQuestTemplate(questId);
    if (!vehicle || !quest || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return VehicleEngage::None;

    Creature* driveTarget = nullptr;
    bool serves = false;
    for (QuestObjective const& objective : quest->GetObjectives())
    {
        // An optional objective (Luminous Wings 86806's hidden per-civilian "Distressed rescued N", flags 28) never
        // holds the quest: the vehicle is not kept on it once the required ones are done.
        // An objective after an incomplete SEQUENCED one takes no credit yet (Training Wings 70061: the Pupstingers and
        // the Gust count only once the 12 Weedlings are done): its creatures are not the vehicle's targets.
        if (objective.Type != QUEST_OBJECTIVE_MONSTER || (objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL)
            || bot->IsQuestObjectiveComplete(questId, objective.ID) || !bot->IsQuestObjectiveCompletable(questId, objective.ID))
            continue;

        for (uint32 spellId : vehicle->m_spells)
        {
            SpellInfo const* const spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, vehicle->GetMap()->GetDifficultyID()) : nullptr;
            if (!spellInfo)
                continue;

            // What the spell is for: the objective's own entry, the creatures whose death
            // credits it (KillCredit), and the creatures the spell's implicit-target
            // conditions let it hit (Throw Torch 67063 -> Bloodfang Stalker 35229, whose
            // spellhit credits "Bloodfang Stalker rounded up" 35582).
            std::vector<uint32> entries = { uint32(objective.ObjectID) };
            for (uint32 entry : KillCreditEntriesInWorld(uint32(objective.ObjectID)))
                entries.push_back(entry);
            // A target condition that the spell's target stand near a creature (Deliver Stolen Horse 52264:
            // CONDITION_NEAR_CREATURE Salanar the Horseman 28653 within 5 yd) names where the spell is cast: beside that
            // creature, wherever it is (Salanar patrols Death's Breach, outside the stable's area the horse is taken in).
            std::unordered_map<uint32, float> nearDist;
            // The entries the spell's own target conditions name: a harmful spell is aimed only at these or at a
            // creature it may attack (Spiraling Light 1224774 is not aimed at the Distressed civilians of 86806).
            std::vector<uint32> conditionEntries;
            for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                if (effect.ImplicitTargetConditions)
                    for (Condition const& condition : *effect.ImplicitTargetConditions)
                    {
                        if (condition.ConditionType == CONDITION_OBJECT_ENTRY_GUID && !condition.NegativeCondition
                            && condition.ConditionValue1 == TYPEID_UNIT && condition.ConditionValue2)
                        {
                            entries.push_back(condition.ConditionValue2);
                            conditionEntries.push_back(condition.ConditionValue2);
                        }
                        else if (condition.ConditionType == CONDITION_NEAR_CREATURE && !condition.NegativeCondition
                            && condition.ConditionValue1 && condition.ConditionValue2 && !condition.ConditionValue3)
                        {
                            entries.push_back(condition.ConditionValue1);
                            nearDist[condition.ConditionValue1] = float(condition.ConditionValue2);
                        }
                    }

            // A helpful spell that is neither aimed nor named by target conditions acts on the vehicle itself (Speed of
            // Light 1227878 of the Empowered Dragonhawk 240226): it serves no creature objective, and a cast "at" one would
            // only hold that creature back from the spell that does (Grappling Rope 1227927).
            // A self aura that triggers a harmful area (Call of Life 383133) is aimed by facing the target from its reach.
            float selfReach = 0.0f;
            bool cone = false;
            bool harmfulArea = false;
            SelfAreaOf(spellInfo, vehicle, selfReach, cone, harmfulArea);
            bool const selfOnly = spellInfo->IsPositive() && !harmfulArea && conditionEntries.empty() && nearDist.empty()
                && !(spellInfo->GetExplicitTargetMask() & (TARGET_FLAG_UNIT_MASK | TARGET_FLAG_DEST_LOCATION));
            if (selfOnly)
            {
                serves = true;      // still the quest's vehicle: held seated as before
                continue;
            }

            // A launcher (a TARGET_DEST_TRAJ spell: Forsaken Catapult 36283's Launch 68659) is not driven to its target:
            // it throws the rider at one in another area (a ship off the shore), within a throw's reach.
            bool const launch = IsRiderLaunch(spellInfo);
            bool const traj = HasTrajDestEffect(spellInfo);
            float castReach = launch ? BOT_VEHICLE_LAUNCH_REACH : std::max(spellInfo->GetMaxRange(false), 50.0f);
            // A spell aimed at a unit is measured the server's way; a self spell (Reaping Blows) keeps its reach.
            bool const aimed = traj || (spellInfo->GetExplicitTargetMask() & (TARGET_FLAG_UNIT_MASK | TARGET_FLAG_DEST_LOCATION)) != 0;
            // A spell that is not aimed and hits an area around the vehicle (Grappling Rope 1227927: TARGET_DEST_CASTER
            // then TARGET_UNIT_DEST_AREA_ENTRY, 40 yd) reaches only that far, whatever its range: cast from farther, it hits nothing.
            if (!aimed && !launch && selfReach > 0.0f)
                castReach = std::min(castReach, SelfAreaCastReach(spellInfo, selfReach, harmfulArea));
            // Driving: the nearest target in the vehicle's area within the creature search range
            // (the vehicle's script may despawn it outside the area it was given in).
            float const searchReach = drive && !launch ? std::max(castReach, BOT_CREATURE_SEARCH_RANGE) : castReach;
            // The nearest live target the server's own range check accepts from the vehicle (the caster),
            // never one it already hit (Throw Torch's stalker despawns 3 s later) or refused as out of range; the
            // nearest other one is where a driven vehicle goes. A scripted ride waits for its path to bring one in.
            uint32 const nowMs = getMSTime();
            Creature* target = nullptr;
            Creature* nearest = nullptr;
            for (uint32 entry : entries)
            {
                auto const near = nearDist.find(entry);
                bool const nearTarget = near != nearDist.end();
                std::list<Creature*> found;
                vehicle->GetCreatureListWithEntryInGrid(found, entry, nearTarget ? std::max(searchReach, BOT_CREATURE_SEARCH_RANGE) : searchReach);
                for (Creature* candidate : found)
                {
                    // Never the vehicle itself: its own entry can be the quest's credit (42601 is
                    // both the Overloaded Harvest Golem the bot rides and objective 1's entry).
                    if (candidate == vehicle || !candidate->IsAlive()
                        || (drive && !launch && !nearTarget && candidate->GetAreaId() != vehicle->GetAreaId()))
                        continue;
                    if ((!spellInfo->IsPositive() || harmfulArea) && !nearTarget
                        && std::find(conditionEntries.begin(), conditionEntries.end(), candidate->GetEntry()) == conditionEntries.end()
                        && !vehicle->IsValidAttackTarget(candidate, spellInfo))
                        continue;
                    if (auto skip = state.VehicleTargetSkip.find(candidate->GetGUID());
                        skip != state.VehicleTargetSkip.end() && getMSTimeDiff(skip->second, nowMs) < BOT_VEHICLE_TARGET_SKIP_MS)
                        continue;
                    // A near-creature target is in reach once the vehicle stands well inside the condition's distance
                    // (WorldObject::IsWithinDist adds both combat reaches; the margin keeps a patrolling one in it).
                    // An area or cone hits only what the vehicle sees (Spell::CheckEffectTarget): one behind the wall
                    // of a ledge is driven to, not cast at from the edge of the reach (Call of Life 383133 at the
                    // Relentless Gust 194159 in its niche, 37 yd off, never hit it).
                    bool const inRange = nearTarget ? vehicle->GetExactDist(candidate) <= std::max(1.0f, near->second - 1.5f)
                        : launch || !aimed ? IsInSpellReach(vehicle, candidate, spellInfo, castReach)
                                             && (launch || selfReach <= 0.0f || vehicle->IsWithinLOSInMap(candidate))
                                           : InServerSpellRange(vehicle, candidate, spellInfo);
                    float const distSq = vehicle->GetExactDistSq(candidate);
                    if (inRange && (!target || distSq < vehicle->GetExactDistSq(target)))
                        target = candidate;
                    if (!nearest || distSq < vehicle->GetExactDistSq(nearest))
                        nearest = candidate;
                }
            }
            serves = true;
            if (!target)
            {
                if (nearest && (!driveTarget || vehicle->GetDistance(nearest) < vehicle->GetDistance(driveTarget)))
                    driveTarget = nearest;
                continue;
            }
            if (vehicle->GetSpellHistory()->HasCooldown(spellInfo) || vehicle->HasUnitState(UNIT_STATE_CASTING))
                continue;
            if (TurnVehicleForCone(vehicle, target, cone))
            {
                BOT_QUEST_DIAG(bot, state, "turning quest vehicle '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry())
                    + ") to face '" + target->GetName() + "' for its cone spell " + std::to_string(spellId));
                RefreshStepBudget(state, getMSTime());
                return VehicleEngage::Driving;
            }

            // A trajectory spell (Forsaken Catapult 36283's Launch 68659, Burning Bark 382778: TARGET_DEST_TRAJ) is aimed at
            // a point with an arc, as the client's aim gives it: the top surface above the objective (the deck over a captain below it).
            SpellCastResult const result = traj
                ? vehicle->CastSpell(AimTrajectory(vehicle, target), spellId, CastSpellExtraArgs())
                : vehicle->CastSpell(target, spellId, CastSpellExtraArgs());
            if (result == SPELL_FAILED_NOT_READY)
                continue;
            // Hit by a spell whose hit is the credit, or refused (out of range, out of sight), the target is not aimed at
            // again for a while. One a damage spell hit is aimed at again after the attackers' short skip: it takes
            // several hits (Relentless Gust 194159), and a cone that missed it from the edge of its reach lets the
            // vehicle turn to the other targets meanwhile.
            if (result == SPELL_CAST_OK && WearsTargetDown(spellInfo, harmfulArea))
                state.VehicleTargetSkip[target->GetGUID()] = nowMs - (BOT_VEHICLE_TARGET_SKIP_MS - BOT_VEHICLE_ATTACKER_SKIP_MS);
            else if (result == SPELL_CAST_OK || result == SPELL_FAILED_OUT_OF_RANGE || result == SPELL_FAILED_LINE_OF_SIGHT)
                state.VehicleTargetSkip[target->GetGUID()] = nowMs;
            InteractEv("cast", bot, state, target->GetEntry(), target->GetGUID(), questId, result == SPELL_CAST_OK ? "cast" : "refused")
                .Str("kind", "vehicle_target").UInt("spell", spellId).UInt("vehicle", vehicle->GetEntry()).UInt("cast_result", uint32(result))
                .Real("yd", vehicle->GetDistance(target)).Real("exact_yd", vehicle->GetExactDist(target))
                .UInt("target_hp", uint32(target->GetHealth())).UInt("target_max_hp", uint32(target->GetMaxHealth()))
                .UInt("target_level", target->GetLevel()).Bool("target_evading", target->IsInEvadeMode())
                .Bool("target_engaged", target->IsEngaged()).Bool("target_cannot_reach", target->CanNotReachTarget())
                .Real("x", vehicle->GetPositionX()).Real("y", vehicle->GetPositionY()).Real("z", vehicle->GetPositionZ()).Emit();
            if (result == SPELL_CAST_OK)
            {
                if (launch)
                    state.VehicleLaunchMs = getMSTime();
                RefreshStepBudget(state, getMSTime());
                state.WeaponVehicle = vehicle->GetGUID();
                return VehicleEngage::Cast;
            }
        }
    }

    if (serves || driveTarget)
        state.WeaponVehicle = vehicle->GetGUID();
    if (!drive || !driveTarget)
        return drive && serves ? VehicleEngage::Waiting : VehicleEngage::None;

    // Steer the vehicle at the target, as a player drives it into the spell's reach; re-aimed when the
    // target moved or the last leg ended.
    if (!state.HasMoveTarget || std::fabs(state.MoveX - driveTarget->GetPositionX()) > 1.0f
        || std::fabs(state.MoveY - driveTarget->GetPositionY()) > 1.0f || vehicle->movespline->Finalized())
    {
        state.HasMoveTarget = true;
        state.MoveX = driveTarget->GetPositionX();
        state.MoveY = driveTarget->GetPositionY();
        state.MoveZ = driveTarget->GetPositionZ();
        vehicle->GetMotionMaster()->MovePoint(0, state.MoveX, state.MoveY, state.MoveZ, true);
        BOT_QUEST_DIAG(bot, state, "driving quest vehicle '" + vehicle->GetName() + "' (entry " + std::to_string(vehicle->GetEntry())
            + ") into its spell's range of '" + driveTarget->GetName() + "' (entry " + std::to_string(driveTarget->GetEntry())
            + ") for quest " + std::to_string(questId),
            std::to_string(uint32(vehicle->GetDistance(driveTarget))) + " yd away");
    }
    // The vehicle's speed buff on a long drive; a moving drive is the step's progress.
    CastVehicleSpeedSpell(bot, state, vehicle, vehicle->GetDistance(driveTarget));
    if (!vehicle->movespline->Finalized())
        RefreshStepBudget(state, getMSTime());
    return VehicleEngage::Driving;
}

namespace
{
    /// \a spellInfo is a self speed buff (Gallop 52268: aura 31 on the caster).
    bool IsSelfSpeedBuff(SpellInfo const* spellInfo)
    {
        if (!spellInfo->IsPositive())
            return false;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            if (effect.IsAura() && effect.TargetA.GetTarget() == TARGET_UNIT_CASTER
                && (effect.ApplyAuraName == SPELL_AURA_MOD_INCREASE_SPEED || effect.ApplyAuraName == SPELL_AURA_MOD_SPEED_ALWAYS
                    || effect.ApplyAuraName == SPELL_AURA_MOD_INCREASE_MOUNTED_SPEED || effect.ApplyAuraName == SPELL_AURA_MOD_SPEED_NOT_STACK))
                return true;
        return false;
    }

    /// A vehicle row spell's cast is held for this long while the quest's credit comes (refreshing the budget).
    constexpr uint32 BOT_VEHICLE_ROW_HOLD_MS = 20000;
    constexpr uint32 BOT_VEHICLE_ROW_RECAST_MS = 5000;
}

bool BotQuestMgr::UseVehicleRowSpell(Player* bot, State& state, BotGuideStep const& step, Creature* vehicle)
{
    uint32 const questId = step.QuestId ? step.QuestId : state.CurrentQuest;
    if (!questId || !state.Route || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    auto onBar = [&](uint32 id) { return id && std::find(std::begin(vehicle->m_spells), std::end(vehicle->m_spells), id) != std::end(vehicle->m_spells); };

    uint32 spellId = 0;
    char const* source = "";
    if (step.SpellId)
    {
        if (!onBar(step.SpellId))
            return false;           // the row's spell is not this vehicle's
        spellId = step.SpellId;
        source = "row_spell";
    }
    else if (step.PetAction >= 1 && step.PetAction <= MAX_CREATURE_SPELLS && vehicle->m_spells[step.PetAction - 1])
    {
        spellId = vehicle->m_spells[step.PetAction - 1];
        source = "pet_action";
    }
    else
        for (uint32 id : vehicle->m_spells)
        {
            SpellInfo const* info = id ? sSpellMgr->GetSpellInfo(id, vehicle->GetMap()->GetDifficultyID()) : nullptr;
            if (!info || IsSelfSpeedBuff(info) || (info->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK))
                continue;
            spellId = id;
            source = "bar_first";
            break;
        }
    SpellInfo const* const spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, vehicle->GetMap()->GetDifficultyID()) : nullptr;
    if (!spellInfo)
        return false;

    uint32 const now = getMSTime();
    std::vector<uint32> const areas = spellInfo->RequiredAreasID > 0 ? sDB2Manager.GetAreasForGroup(spellInfo->RequiredAreasID) : std::vector<uint32>();
    auto inRequired = [&](uint32 areaId)
    {
        if (areas.empty())
            return true;
        for (uint32 area : areas)
            if (DB2Manager::IsInArea(areaId, area))
                return true;
        return false;
    };

    // Where it is cast: here when the vehicle stands in the spell's required area; else the row's point, then the
    // following rows' points, the first that lies inside it (a spell with no area requirement is cast at the row's point).
    bool castHere = !areas.empty() && inRequired(vehicle->GetAreaId());
    float tx = 0.0f, ty = 0.0f, tz = 0.0f;
    uint32 targetArea = 0;
    bool haveTarget = false;
    if (!castHere)
        for (uint32 i = state.Step; i < state.Route->Steps.size() && i <= state.Step + 4 && !haveTarget; ++i)
        {
            BotGuideStep const& row = state.Route->Steps[i];
            float x = 0.0f, y = 0.0f, z = 0.0f;
            if (!row.HasCoordinate() || !row.HasMapId || row.MapId != bot->GetMapId() || !sBotGuideMgr->ResolveCoordinate(bot, row, x, y, z))
                continue;
            uint32 const area = vehicle->GetMap()->GetAreaId(vehicle->GetPhaseShift(), x, y, z);
            if (inRequired(area))
            {
                haveTarget = true;
                tx = x;
                ty = y;
                tz = z;
                targetArea = area;
            }
            if (areas.empty())
                break;              // no area: the row's own point only
        }
    if (!castHere && !haveTarget)
    {
        BOT_QUEST_DIAG(bot, state, "vehicle spell " + std::to_string(spellId) + " for the row needs area group " + std::to_string(spellInfo->RequiredAreasID)
            + " and no row point ahead lies in it");
        return false;
    }
    if (!castHere && vehicle->GetDistance(tx, ty, tz) <= BOT_ARRIVE_RANGE * 2.0f)
        castHere = true;
    if (!castHere)
    {
        if (!state.HasMoveTarget || std::fabs(state.MoveX - tx) > 1.0f || std::fabs(state.MoveY - ty) > 1.0f || vehicle->movespline->Finalized())
        {
            state.HasMoveTarget = true;
            state.MoveX = tx;
            state.MoveY = ty;
            state.MoveZ = tz;
            vehicle->GetMotionMaster()->MovePoint(0, tx, ty, tz, true);
            InteractEv("ride", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), questId, "driving")
                .Str("why", areas.empty() ? "row_point" : "spell_required_area").UInt("spell", spellId)
                .UInt("required_areas", spellInfo->RequiredAreasID).UInt("target_area", targetArea).UInt("vehicle_area", vehicle->GetAreaId())
                .Real("to_x", tx).Real("to_y", ty).Real("yd", vehicle->GetDistance(tx, ty, tz)).Emit();
        }
        CastVehicleSpeedSpell(bot, state, vehicle, vehicle->GetDistance(tx, ty, tz));
        if (!vehicle->movespline->Finalized())
            RefreshStepBudget(state, now);
        return true;
    }

    // The creature the spell summons (its own SPELL_EFFECT_SUMMON, or one of the spell it triggers or force-casts):
    // Horseman's Call 52362 force-casts Call Salanar 52363 on the rider, which summons Salanar the Horseman 28788 in
    // front of him; that Salanar credits 12687 for a vehicle charmed by the player within 5 yd of him. Once summoned
    // for this bot it is driven up to, as the player rides up to him.
    std::vector<uint32> summoned;
    auto addSummons = [&](SpellInfo const* info, auto const& self, uint32 depth) -> void
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (effect.Effect == SPELL_EFFECT_SUMMON && effect.MiscValue > 0)
                summoned.push_back(uint32(effect.MiscValue));
            else if (depth < 2 && effect.TriggerSpell && (effect.Effect == SPELL_EFFECT_FORCE_CAST || effect.Effect == SPELL_EFFECT_TRIGGER_SPELL
                || effect.Effect == SPELL_EFFECT_FORCE_CAST_WITH_VALUE || effect.Effect == SPELL_EFFECT_TRIGGER_SPELL_WITH_VALUE))
                if (SpellInfo const* next = sSpellMgr->GetSpellInfo(effect.TriggerSpell, vehicle->GetMap()->GetDifficultyID()))
                    self(next, self, depth + 1);
        }
    };
    addSummons(spellInfo, addSummons, 0);
    Creature* summon = nullptr;
    for (uint32 entry : summoned)
    {
        std::list<Creature*> found;
        vehicle->GetCreatureListWithEntryInGrid(found, entry, 60.0f);
        for (Creature* candidate : found)
            if (candidate->IsAlive() && candidate->IsSummon()
                && (candidate->ToTempSummon()->GetSummonerGUID() == bot->GetGUID() || candidate->ToTempSummon()->GetSummonerGUID() == vehicle->GetGUID())
                && (!summon || vehicle->GetExactDist2d(candidate) < vehicle->GetExactDist2d(summon)))
                summon = candidate;
    }
    // Diagnostic: what the summon's own sight test reads of the vehicle once beside it (once per step).
    if (summon && vehicle->GetExactDist2d(summon) <= 6.0f && state.VehicleRowSummonDiagStep != state.Step)
    {
        state.VehicleRowSummonDiagStep = state.Step;
        Unit const* charmer = vehicle->GetCharmer();
        InteractEv("ride", bot, state, summon->GetEntry(), summon->GetGUID(), questId, "beside_summon")
            .Real("exact_yd", vehicle->GetExactDist(summon)).Real("dz", vehicle->GetPositionZ() - summon->GetPositionZ())
            .Bool("within_5", summon->IsWithinDistInMap(vehicle, 5.0f)).Bool("ai_enabled", summon->IsAIEnabled())
            .Bool("sees_vehicle", summon->CanSeeOrDetect(vehicle, { .DistanceCheck = true }))
            .Bool("same_phase", summon->InSamePhase(vehicle)).Bool("vehicle_is_vehicle", vehicle->IsVehicle())
            .Str("vehicle_charmer", charmer ? charmer->GetGUID().ToString() : std::string("none"))
            .Bool("summon_engaged", summon->IsEngaged()).Bool("sightless", summon->HasUnitState(UNIT_STATE_SIGHTLESS))
            .Bool("vehicle_needs_notify", vehicle->isNeedNotify(NOTIFY_VISIBILITY_CHANGED)).Emit();
    }
    if (summon && vehicle->GetExactDist2d(summon) > 2.5f)
    {
        if (!state.HasMoveTarget || std::fabs(state.MoveX - summon->GetPositionX()) > 1.0f || std::fabs(state.MoveY - summon->GetPositionY()) > 1.0f
            || vehicle->movespline->Finalized())
        {
            state.HasMoveTarget = true;
            state.MoveX = summon->GetPositionX();
            state.MoveY = summon->GetPositionY();
            state.MoveZ = summon->GetPositionZ();
            vehicle->GetMotionMaster()->MovePoint(0, state.MoveX, state.MoveY, state.MoveZ, true);
            InteractEv("ride", bot, state, summon->GetEntry(), summon->GetGUID(), questId, "approach_summon")
                .UInt("spell", spellId).UInt("vehicle", vehicle->GetEntry()).Real("yd", vehicle->GetExactDist2d(summon)).Emit();
        }
        RefreshStepBudget(state, now);
        return true;
    }

    // In place: stop, cast when the spell is ready, and hold seated while the quest's credit comes.
    if (state.HasMoveTarget && vehicle->isMoving())
        vehicle->StopMoving();
    state.HasMoveTarget = false;
    bool const castThisStep = state.VehicleRowCastStep == state.Step && state.VehicleRowCastMs;
    if (!vehicle->HasUnitState(UNIT_STATE_CASTING) && !vehicle->GetSpellHistory()->HasCooldown(spellInfo)
        && (!castThisStep || getMSTimeDiff(state.VehicleRowCastMs, now) >= BOT_VEHICLE_ROW_RECAST_MS))
    {
        SpellCastResult const result = vehicle->CastSpell(vehicle, spellId, CastSpellExtraArgs());
        InteractEv("cast", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), questId, result == SPELL_CAST_OK ? "cast" : "refused")
            .Str("kind", "vehicle_row_spell").Str("source", source).UInt("spell", spellId).UInt("cast_result", uint32(result))
            .UInt("area", vehicle->GetAreaId()).UInt("required_areas", spellInfo->RequiredAreasID)
            .Real("x", vehicle->GetPositionX()).Real("y", vehicle->GetPositionY()).Emit();
        state.VehicleRowCastStep = state.Step;
        state.VehicleRowCastMs = now;
        if (result == SPELL_CAST_OK)
            state.VehicleRowCastOk = true;
        else if (!castThisStep)
            state.VehicleRowCastOk = false;
    }
    BOT_QUEST_DIAG(bot, state, "seated on '" + vehicle->GetName() + "' after its spell " + std::to_string(spellId) + "; holding for quest "
        + std::to_string(questId) + "'s credit");
    if (state.VehicleRowCastOk && state.VehicleRowCastStep == state.Step && getMSTimeDiff(state.VehicleRowCastMs, now) < BOT_VEHICLE_ROW_HOLD_MS)
        RefreshStepBudget(state, now);
    return true;
}

/// \a vehicle's own way out - a spell that force-casts on its rider a spell summoning another vehicle for it
/// (SummonProperties control 4: the rider boards the summon). Skeletal Gryphon Escape 52588 of the Scarlet Cannon 28833
/// force-casts 52589, which summons the Scourge Gryphon 28864 that flies its rider to Death's Breach. Cast once per seat.
bool BotQuestMgr::CastVehicleEscapeSpell(Player* bot, State& state, Creature* vehicle)
{
    if (!vehicle || state.EscapeCastVehicle == vehicle->GetGUID())
        return false;
    Difficulty const difficulty = vehicle->GetMap()->GetDifficultyID();
    auto summonsCarrier = [difficulty](uint32 triggered)
    {
        SpellInfo const* const info = triggered ? sSpellMgr->GetSpellInfo(triggered, difficulty) : nullptr;
        if (!info)
            return false;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.Effect == SPELL_EFFECT_SUMMON)
            {
                // The summoner rides the summon when its properties name a seat or a ride spell (summon_properties_addon:
                // Spell::EffectSummonType casts the ride on the summon whatever the category); 52589's 161 is control 4.
                SummonPropertiesEffectValueType const valueType = sObjectMgr->GetSummonPropertiesEffectValueType(uint32(effect.MiscValueB));
                if (valueType == SummonPropertiesEffectValueType::SeatNumber || valueType == SummonPropertiesEffectValueType::RideSpell)
                    return true;
                if (SummonPropertiesEntry const* properties = sSummonPropertiesStore.LookupEntry(uint32(effect.MiscValueB)))
                    if (properties->Control == SUMMON_CATEGORY_VEHICLE)
                        return true;
            }
        return false;
    };
    for (uint32 spellId : vehicle->m_spells)
    {
        SpellInfo const* const spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, difficulty) : nullptr;
        if (!spellInfo || vehicle->GetSpellHistory()->HasCooldown(spellInfo))
            continue;
        bool escape = false;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            if ((effect.Effect == SPELL_EFFECT_FORCE_CAST || effect.Effect == SPELL_EFFECT_FORCE_CAST_2) && summonsCarrier(effect.TriggerSpell))
                escape = true;
        if (!escape)
            continue;
        if (vehicle->HasUnitState(UNIT_STATE_CASTING))
            return true;    // the weapon's last shot is still casting: the escape follows it on a later tick
        SpellCastResult const result = vehicle->CastSpell(vehicle, spellId, CastSpellExtraArgs());
        InteractEv("ride", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), state.CurrentQuest, result == SPELL_CAST_OK ? "escape" : "escape_refused")
            .UInt("spell", spellId).UInt("cast_result", uint32(result)).Emit();
        if (result != SPELL_CAST_OK)
            continue;
        state.EscapeCastVehicle = vehicle->GetGUID();
        state.EscapeCastMs = getMSTime();
        state.HasMoveTarget = false;
        state.WeaponVehicle.Clear();
        return true;
    }
    return false;
}

bool BotQuestMgr::CastVehicleSpeedSpell(Player* bot, State& state, Creature* vehicle, float remaining)
{
    constexpr float BOT_VEHICLE_SPEED_MIN_YD = 25.0f;
    if (!vehicle || remaining < BOT_VEHICLE_SPEED_MIN_YD || vehicle->HasUnitState(UNIT_STATE_CASTING))
        return false;
    for (uint32 spellId : vehicle->m_spells)
    {
        SpellInfo const* const spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, vehicle->GetMap()->GetDifficultyID()) : nullptr;
        if (!spellInfo || !spellInfo->IsPositive() || (spellInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK))
            continue;
        bool speed = false;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            if (effect.IsAura() && effect.TargetA.GetTarget() == TARGET_UNIT_CASTER
                && (effect.ApplyAuraName == SPELL_AURA_MOD_INCREASE_SPEED || effect.ApplyAuraName == SPELL_AURA_MOD_SPEED_ALWAYS
                    || effect.ApplyAuraName == SPELL_AURA_MOD_INCREASE_MOUNTED_SPEED || effect.ApplyAuraName == SPELL_AURA_MOD_SPEED_NOT_STACK))
                speed = true;
        if (!speed || vehicle->HasAura(spellId) || vehicle->GetSpellHistory()->HasCooldown(spellInfo))
            continue;
        SpellCastResult const result = vehicle->CastSpell(vehicle, spellId, CastSpellExtraArgs());
        InteractEv("cast", bot, state, vehicle->GetEntry(), vehicle->GetGUID(), state.CurrentQuest, result == SPELL_CAST_OK ? "cast" : "refused")
            .Str("kind", "vehicle_speed").UInt("spell", spellId).UInt("cast_result", uint32(result)).Real("remaining_yd", remaining).Emit();
        if (result == SPELL_CAST_OK)
            return true;
    }
    return false;
}

bool BotQuestMgr::RewindToVehicleLeg(Player* bot, State& state, BotGuideStep const& step, uint32 questId)
{
    constexpr uint32 VEHICLE_LEG_ROWS = 6;          // the `|invehicle` leg is this close before the row
    constexpr uint32 MAX_VEHICLE_LEG_REWINDS = 5;
    if (!state.Route || step.ItemId || !questId || bot->GetVehicle() || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    uint32 leg = UINT32_MAX;
    for (uint32 i = state.Step; i > 0 && state.Step - i < VEHICLE_LEG_ROWS; --i)
    {
        BotGuideStep const& row = state.Route->Steps[i - 1];
        if (row.InVehicle && row.QuestId == questId)
        {
            leg = i - 1;
            break;
        }
    }
    if (leg == UINT32_MAX)
        return false;
    // Only a lost vehicle (a death, a despawn, an ejection) is ridden again: one the bot left itself was done with.
    if (state.SelfLeftVehicle)
        return false;
    if (state.VehicleLegRewindRoute != state.Route || state.VehicleLegRewindQuest != questId)
    {
        state.VehicleLegRewindRoute = state.Route;
        state.VehicleLegRewindQuest = questId;
        state.VehicleLegRewinds = 0;
    }
    if (state.VehicleLegRewinds >= MAX_VEHICLE_LEG_REWINDS)
    {
        GuideEv("cursor", "rewound", bot, state).Str("result", "refused").Str("reason", "vehicle_leg_cap").UInt("to_step", leg)
            .UInt("quest", questId).UInt("rewinds", state.VehicleLegRewinds).Emit();
        return false;
    }
    ++state.VehicleLegRewinds;
    uint32 const from = state.Step;
    state.Step = leg;
    state.EvWhy = "rewind";
    RefreshStepBudget(state, getMSTime());
    state.AttackTarget.Clear();
    state.HasMoveTarget = false;
    state.HazardAvoidCount = 0;
    state.RetreatActive = false;
    state.RetreatCount = 0;
    state.RidePick.Clear();
    ClearTravelPlan(state);
    state.CursorDirty = true;
    GuideEv("cursor", "rewound", bot, state).Str("result", "rewound").Str("reason", "vehicle_leg").UInt("to_step", leg)
        .UInt("from_step", from).UInt("from_order", step.Order).UInt("quest", questId).UInt("rewinds", state.VehicleLegRewinds).Emit();
    return true;
}

void BotQuestMgr::DoUse(Player* bot, State& state, BotGuideStep const& step)
{
    // `use` steps name the item to use (`use the Milly's Fire Extinguisher##58362`, carried
    // in `bot_guide_step.item_id`) and the quest is the one *that item* belongs
    // to, not the most recent accept - the compiler drops the quest from these steps and
    // a guide interleaves quests (see ResolveUseStepQuest). A `cast` step's id is a
    // spell, not an item, so it keeps the most recent accept; the item goes on the
    // incomplete objective's target either way.
    uint32 const guideItemId = step.Action == BotGuideAction::Use ? step.ItemId : 0;
    uint32 const questId = ResolveUseStepQuest(bot,
        step.QuestId ? step.QuestId : state.CurrentQuest, guideItemId);

    // A self-buff use (the row is done on its item's own aura) is the bot drinking the potion where its
    // spell may be cast; none of the targeted paths below applies to it.
    if (uint32 const selfBuffSpell = SelfBuffUseSpell(step))
        if (DoSelfBuffUse(bot, state, step, questId, selfBuffSpell))
            return;

    if (questId && UseQuestVehicleSpell(bot, state, questId))
        return;

    // A row with no item whose quest's `|invehicle` leg just before it boarded the vehicle the row's ability is
    // on: the vehicle is gone (the rider died, Repo 52265 despawned the horse), so the leg is ridden again - not a
    // missing quest item.
    if (questId && !guideItemId && step.Action == BotGuideAction::Use && RewindToVehicleLeg(bot, state, step, questId))
        return;

    // A `cast` step carrying its spell casts it (a trade-skill opener: one of its recipes). A spell the
    // bot cannot cast for want of the ability (not known, no credit, no recipe) is skipped: the step
    // advances with a `cast` `skipped` event. A cast the core rejects (a SpellCastResult error) fails the
    // step with `cast_step_failed`. Neither falls through to the quest-item paths below, which have no
    // item to use for it and would misreport it as `quest_item_missing`.
    if (step.Action == BotGuideAction::Cast && step.SpellId)
    {
        std::string castFailure;
        bool castError = false;
        if (CastStepSpell(bot, state, step, questId, castFailure, castError))
            return;
        if (!castFailure.empty())
        {
            if (castError)
            {
                RecordProblem(bot, state, questId, PROBLEM_CAST_STEP_FAILED, castFailure);
                FailStep(bot, state, questId, PROBLEM_CAST_STEP_FAILED, castFailure);
                return;
            }
            BOT_QUEST_DIAG(bot, state, "cast step skipped: " + castFailure);
            InteractEv("cast", bot, state, step.SpellId, ObjectGuid::Empty, questId, "skipped")
                .UInt("spell", step.SpellId).Str("reason", castFailure).Emit();
            Advance(bot, state);
            return;
        }
    }

    // An objective credited for each of the bot's own summoned creatures brought to its giver, which the
    // item makes out of the creatures its trap works on (12698's Scarlet Ghouls): gather them here first.
    if (questId && guideItemId && GatherOwnedSummonsWithItem(bot, state, questId, guideItemId))
        return;

    // The item landed on a creature whose gossip hello credits the row's objective: that hello is the credit, on the
    // creature the item reached wherever it stands around the row's point.
    if (questId && guideItemId && state.ItemUseHelloStep == state.Step && state.ItemUseHelloKey == state.EvStepOpenMs
        && step.QuestId == questId)
    {
        constexpr float ITEM_AREA_RADIUS = 120.0f;
        if (CreditGossipHelloProxyObjective(bot, state, step, {}, ITEM_AREA_RADIUS))
            return;
    }

    // The row names the creature the item works on (compiled from its spell's conditions).
    if (questId && guideItemId && step.NpcId && UseItemOnStepCreature(bot, state, step, questId, guideItemId))
        return;

    // A row compile left without a creature (its spell's conditions name several): the conditions
    // pick the nearest of them while a creature objective is open, before the objective-target and
    // self-cast paths below aim the item elsewhere.
    if (questId && guideItemId && !step.NpcId
        && UseItemAtSpellTargetCreature(bot, state, questId, guideItemId, /*interactionObjective*/ true))
        return;

    // A bound row whose item is used beside its group's kills' corpses (an area spell that takes the dead).
    if (questId && guideItemId && step.Bound && UseItemBesideCorpse(bot, state, step, questId))
        return;

    uint32 const landedBefore = state.ItemUseLandedCount;
    uint32 const stepBefore = state.Step;
    int32 const totalBefore = questId ? GetQuestObjectiveTotal(bot, questId) : 0;
    if (questId && TryUseQuestItemOnObjective(bot, state, questId, guideItemId))
    {
        if (step.Bound)
        {
            // A target to use the item on: the row is acting, not waiting.
            state.BoundIdleRows = 0;
            state.BoundWaitStep = UINT32_MAX;
            // The use landed and credited nothing: the group's talk row on that creature is the one that credits.
            if (!state.Halted && state.Step == stepBefore && state.ItemUseLandedCount != landedBefore
                && GetQuestObjectiveTotal(bot, questId) == totalBefore)
                HandOverToBoundTalkRow(bot, state, state.ItemUseLandedEntry);
        }
        return;
    }

    // An itemless use row whose own objective nothing in the world data credits (a client-side mechanic such as the
    // Rostrum of Transformation's appearance change): credited at the row's point.
    if (questId && !guideItemId && step.Action == BotGuideAction::Use && step.QuestId == questId
        && MechanicSkipRowObjective(bot, state, step))
    {
        if (!step.Bound && StepOwnObjectiveFull(bot, step, questId))
        {
            state.EvDoneWhy = PROBLEM_MECHANIC_SKIP;
            Advance(bot, state);
        }
        return;
    }

    if (questId && !guideItemId && UseStepPointGameObject(bot, state, step, questId))
        return;

    if (questId && guideItemId && !step.NpcId && UseItemAtSpellTargetCreature(bot, state, questId, guideItemId))
        return;

    // A row carrying a scripted event is the executor's (DoScriptedEvent); UseSceneItem stays for
    // the rows of an older import without the event columns.
    if (questId && guideItemId && !step.HasScriptedEvent() && UseSceneItem(bot, state, step, questId, guideItemId))
        return;

    // The step cannot be executed. Only the *item* being absent is this bucket's defect:
    // the guide named an item the bot does not have (or the quest has an item objective
    // and the bot carries no usable item for it). A `use` step whose item is in the bags
    // and whose objective's target is not in the world is a different defect, and this is
    // where that was misreported: quests 26674 and 26720 filled `quest_item_missing` (63
    // and 79 row hits) with "no usable ITEM_CLASS_QUEST on-use item ..." while the ring
    // and the ampule sat in their bags and the objective's creature (315 Stalvan
    // Mistmantle, 43860 "Lurking Worgen Kill Credit") has no spawn at all. Say what is
    // actually missing; leave the quest to the give-up path, whose `objective_no_credit`
    // row is the honest bucket for "the world cannot credit this objective" and now names
    // the objective (RecordObjectiveDefect).
    // The guide's item has credited everything its own spell serves (the Teleportation Scroll 227669's
    // KILL_CREDIT 228581 "Use the teleportation scroll", its DUMMY the teleport): the row's use is done, and the
    // quest's other objectives ("Meet Jaina in Silithus") are the next rows'. Zygor's `|complete zone("Silithus")`.
    if (questId && guideItemId && !step.Bound)
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
            if (Item* item = FindUsableQuestItem(bot, guideItemId))
                if (uint32 const spellId = GetItemOnUseSpell(item))
                {
                    std::vector<uint32> served;
                    bool selfCast = false;
                    GetItemCreditedObjectives(spellId, GetQuestItemCastSpell(item, spellId), quest, served, selfCast);
                    bool const allFull = !served.empty() && std::ranges::all_of(served, [&](uint32 objectiveId)
                    {
                        QuestObjective const* objective = sObjectMgr->GetQuestObjective(objectiveId);
                        return objective && (objective->StorageIndex < 0
                            ? bot->IsQuestObjectiveComplete(quest->GetQuestId(), objective->ID)
                            : bot->GetQuestObjectiveData(*objective) >= objective->Amount);
                    });
                    if (allFull)
                    {
                        BOT_QUEST_DIAG(bot, state, "the item's own credit is full; the quest's other objectives are the next rows'",
                            "item " + std::to_string(guideItemId) + " spell " + std::to_string(spellId));
                        Advance(bot, state);
                        return;
                    }
                }

    // The guide's item is not in the bags and no creature or gameobject loots it, while the quest's open required
    // objective is one nothing in the world data credits (the mechanic the item starts is client-side): the use is
    // passed, and the objective's own row credits it (MechanicSkipObjectives).
    if (questId && guideItemId && !step.Bound && !bot->HasItemCount(guideItemId, 1, true)
        && GetItemSourceCreatures(guideItemId).empty() && GetItemSourceGameObjects(guideItemId).empty()
        && !UncreditableObjectives(bot, questId).empty())
    {
        std::string detail = "item " + std::to_string(guideItemId) + " is not in the bags and no creature or gameobject loots it";
        for (QuestObjective const* objective : UncreditableObjectives(bot, questId))
            detail += "; " + DescribeUncreditableObjective(*objective);
        GuideEv("quest", PROBLEM_MECHANIC_SKIP, bot, state).UInt("quest", questId).Str("kind", "item").UInt("item", guideItemId)
            .Str("missing_credit", detail).Emit();
        RecordProblem(bot, state, questId, PROBLEM_MECHANIC_SKIP, "use row passed: " + detail);
        state.EvDoneWhy = PROBLEM_MECHANIC_SKIP;
        Advance(bot, state);
        return;
    }

    if (questId && HasIncompleteInteractionObjective(bot, questId))
    {
        // The use cannot credit the quest's open objective - stop, not skip.
        std::string const blocker = DescribeQuestItemUseBlocker(bot, questId, guideItemId);

        // The guide's item cannot reach the bags on this server (no item template, or no loot source and not the
        // quest's start item) while the row's MONSTER objective is credited by a creature's SmartAI gossip hello:
        // that hello is the server's interaction for the objective, opened on the crediting creatures around the
        // row's point; with none standing there the row holds for their respawn.
        if (!blocker.empty() && guideItemId && step.QuestId == questId && !FindUsableQuestItem(bot, guideItemId))
        {
            Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
            bool const unobtainable = !sObjectMgr->GetItemTemplate(guideItemId)
                || (quest && quest->GetSrcItemId() != guideItemId && GetItemSourceCreatures(guideItemId).empty()
                    && GetItemSourceGameObjects(guideItemId).empty());
            QuestObjective const* objective = quest && step.ObjectiveIndex > 0 ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
            if (unobtainable && objective && objective->Type == QUEST_OBJECTIVE_MONSTER && objective->ObjectID > 0
                && GossipHelloCreditRespawnS(uint32(objective->ObjectID)) > 0)
            {
                constexpr float ITEM_AREA_RADIUS = 120.0f;
                if (CreditGossipHelloProxyObjective(bot, state, step, {}, ITEM_AREA_RADIUS))
                    return;
                if (step.Bound && HoldBoundRow(bot, state, step, questId, uint32(objective->ObjectID), /*walkToPoint*/ true))
                    return;
            }
        }

        if (!blocker.empty())
        {
            RecordProblem(bot, state, questId, PROBLEM_QUEST_ITEM_MISSING, blocker);
            FailStep(bot, state, questId, PROBLEM_QUEST_ITEM_MISSING, blocker);
        }
        else if (step.Bound)
        {
            // The item has nothing in the world to land on and the row's MONSTER objective is credited by a creature's
            // gossip hello: that hello is the credit, opened the way a talk row opens it (the item's own effect cannot land,
            // as when its missile needs terrain data this world lacks).
            if (CreditGossipHelloProxyObjective(bot, state, step))
                return;

            // A bound `use` row is its step's objective - with no living target it waits
            // at its point for a respawn (or lets its group's other rows act) instead of handing
            // the objective to a following step.
            // The creature it waits for is the row's own: its group's row naming a creature (`kill X` before `use the
            // item on its corpse`), else the creature whose death credits the row's open objective, else the creature
            // the row's item credits it on by a spell hit, else that objective's entry. Only without an own objective is
            // it the quest's first open required one.
            uint32 entry = 0;
            Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
            QuestObjective const* own = quest && step.QuestId == questId && step.ObjectiveIndex >= 1
                ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
            if (own && (own->Type == QUEST_OBJECTIVE_MONSTER || own->Type == QUEST_OBJECTIVE_GAMEOBJECT) && own->ObjectID > 0
                && own->StorageIndex >= 0 && bot->GetQuestObjectiveData(*own) < own->Amount)
            {
                uint32 first = 0, end = 0;
                BoundGroupRange(state, state.Step, first, end);
                for (uint32 i = first; i < end && !entry; ++i)
                {
                    BotGuideStep const& row = state.Route->Steps[i];
                    if (i != state.Step && row.NpcId && row.QuestId == questId && row.ObjectiveIndex == step.ObjectiveIndex)
                        entry = row.NpcId;
                }
                if (!entry && own->Type == QUEST_OBJECTIVE_MONSTER)
                    if (std::vector<uint32> const& killers = GetKillCreditCreatures(uint32(own->ObjectID)); !killers.empty())
                        entry = killers.front();
                if (!entry && own->Type == QUEST_OBJECTIVE_MONSTER && guideItemId)
                    if (SpellHitCreditSources const& hit = ItemSpellHitCreditSources(guideItemId, uint32(own->ObjectID));
                        !hit.Creatures.empty())
                        entry = hit.Creatures.front();
                if (!entry)
                    entry = uint32(own->ObjectID);
            }
            if (!entry && quest)
                for (QuestObjective const& objective : quest->GetObjectives())
                    if ((objective.Type == QUEST_OBJECTIVE_MONSTER || objective.Type == QUEST_OBJECTIVE_GAMEOBJECT)
                        && !(objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL)
                        && objective.ObjectID > 0 && bot->GetQuestObjectiveData(objective) < objective.Amount)
                    {
                        entry = uint32(objective.ObjectID);
                        break;
                    }
            HoldBoundRow(bot, state, step, questId, entry, /*walkToPoint*/ true);
        }
        else
        {
            // A `use` line that its own step group follows with an objective step of the same
            // quest (`use the Milly's Fire Extinguisher##58362` + `|q 26391/1` at the vineyard)
            // is that step's hint: the objective step hunts the targets' spawns and has its own
            // budget and its own stop. Handing over is a normal advance, not a skip.
            if (state.Route)
                for (uint32 i = state.Step + 1; i < state.Route->Steps.size(); ++i)
                {
                    BotGuideStep const& next = state.Route->Steps[i];
                    if (next.Order != step.Order)
                        break;
                    if (next.QuestId == questId
                        && (next.Action == BotGuideAction::Objective || next.Action == BotGuideAction::Collect
                            || next.Action == BotGuideAction::Complete || next.Action == BotGuideAction::Kill))
                    {
                        BOT_QUEST_DIAG(bot, state, "no target for the quest item in range; the group's "
                            + std::string(ActionName(next.Action)) + " step " + std::to_string(i) + " of quest "
                            + std::to_string(questId) + " carries the objective");
                        Advance(bot, state);
                        return;
                    }
                }

            // Otherwise the target is judged where the step means it: a `use` line usually carries
            // no point of its own and inherits its group's, so a bot not there yet walks there first.
            float x = 0.0f;
            float y = 0.0f;
            float z = 0.0f;
            if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE * 3.0f)
            {
                BOT_QUEST_DIAG(bot, state, "no target for the quest item in range; walking to the use step's point",
                    DescribeTravelTarget(bot, step));
                WalkToTarget(bot, state, x, y, z);
                return;
            }

            std::string const undeliverable = DescribeUndeliverableObjectives(bot, questId);
            std::string const detail = "no objective target for the carried quest item of quest "
                + std::to_string(questId) + " at the step's point" + (undeliverable.empty() ? std::string() : (": " + undeliverable));
            BOT_QUEST_DIAG(bot, state, detail);
            FailStep(bot, state, questId, STOP_USE_NO_TARGET, detail);
        }
        return;
    }
    else
        BOT_QUEST_DIAG(bot, state, questId ? "no usable quest item for this objective"
                                     : "use step without a quest to use the item on");

    Advance(bot, state);
}

Creature* BotQuestMgr::UseStepCreatureInReach(Player* bot, State const& state, BotGuideStep const& step) const
{
    if (step.Action != BotGuideAction::Use || !step.ItemId || !step.NpcId || SelfBuffUseSpell(step))
        return nullptr;
    // DoUse's quest and UseItemOnStepCreature's gates: the quest in progress, the row's own objective still open.
    uint32 const questId = ResolveUseStepQuest(bot, step.QuestId ? step.QuestId : state.CurrentQuest, step.ItemId);
    if (!questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return nullptr;
    if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
        if (step.QuestId == questId && step.ObjectiveIndex >= 1 && size_t(step.ObjectiveIndex) <= quest->GetObjectives().size())
        {
            QuestObjective const& objective = quest->GetObjectives()[size_t(step.ObjectiveIndex - 1)];
            if (IsGuideQuestObjectiveDone(bot, questId, objective))
                return nullptr;
        }
    Item* item = FindUsableQuestItem(bot, step.ItemId);
    uint32 const spellId = GetItemOnUseSpell(item);
    SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
    if (!item || !spellInfo)
        return nullptr;
    // The nearest living one within the spell's reach is the one UseItemOnStepCreature picks (its nearest in search range).
    float const searchYd = std::max(BOT_QUEST_ITEM_RANGE, spellInfo->GetMaxRange(false, bot)) + 5.0f;
    Creature* target = FindNearestOfEntriesExcept(bot, { step.NpcId }, searchYd, ItemUseSeededThisStep(state),
        ItemUseUnreachableThisStep(state));
    if (!target || !IsInSpellReach(bot, target, spellInfo, BOT_QUEST_ITEM_RANGE) || !bot->IsWithinLOSInMap(target))
        return nullptr;
    return target;
}

BotGuideStep const* BotQuestMgr::OpenConditionUseRow(Player* bot, State const& state, uint32& questId, uint32& spellId,
    std::vector<uint32>& entries) const
{
    if (!state.Route || state.Step >= state.Route->Steps.size())
        return nullptr;
    uint32 first = 0;
    uint32 end = 0;
    BoundGroupRange(state, state.Step, first, end);
    for (uint32 i = first; i < end && i < state.Route->Steps.size(); ++i)
    {
        BotGuideStep const& row = state.Route->Steps[i];
        if (row.Action != BotGuideAction::Use || row.NpcId || !row.ItemId)
            continue;
        uint32 const rowQuest = ResolveUseStepQuest(bot, row.QuestId ? row.QuestId : state.CurrentQuest, row.ItemId);
        if (!rowQuest || bot->GetQuestStatus(rowQuest) != QUEST_STATUS_INCOMPLETE)
            continue;
        if (row.QuestId == rowQuest && row.ObjectiveIndex >= 1)
            if (Quest const* quest = sObjectMgr->GetQuestTemplate(rowQuest))
                if (QuestObjective const* objective = GetGuideQuestObjective(quest, row.ObjectiveIndex))
                    if (IsGuideQuestObjectiveDone(bot, rowQuest, *objective))
                        continue;
        Item* const item = FindUsableQuestItem(bot, row.ItemId);
        if (!item || item->GetEntry() != row.ItemId)
            continue;
        uint32 const rowSpell = GetItemOnUseSpell(item);
        SpellInfo const* const spellInfo = rowSpell ? sSpellMgr->GetSpellInfo(rowSpell, DIFFICULTY_NONE) : nullptr;
        if (!spellInfo)
            continue;
        std::vector<uint32> rowEntries = SpellConditionCreatureEntries(spellInfo);
        if (rowEntries.empty())
            continue;
        questId = rowQuest;
        spellId = rowSpell;
        entries = std::move(rowEntries);
        return &row;
    }
    return nullptr;
}

bool BotQuestMgr::UseConditionItemBeforeFight(Player* bot, State& state, Creature* target)
{
    if (!target || !target->IsAlive())
        return false;
    uint32 questId = 0;
    uint32 spellId = 0;
    std::vector<uint32> entries;
    BotGuideStep const* const row = OpenConditionUseRow(bot, state, questId, spellId, entries);
    if (!row || std::find(entries.begin(), entries.end(), target->GetEntry()) == entries.end())
        return false;

    SyncItemUseStreak(state);
    // Used on it already (or refused on it once): the fight is all that is left.
    if (state.ItemUseSeeded.count(target->GetGUID()) || state.ItemUseUnreachable.count(target->GetGUID())
        || target->HasAura(spellId, bot->GetGUID()))
        return false;

    Item* const item = FindUsableQuestItem(bot, row->ItemId);
    SpellInfo const* const spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
    if (!item || !spellInfo)
        return false;
    bool const explicitUnit = (spellInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK) != 0;
    bool const inReach = explicitUnit ? IsInSpellReach(bot, target, spellInfo, BOT_QUEST_ITEM_RANGE)
        : bot->GetDistance(target) <= std::max(2.0f, spellInfo->GetMaxRange(false, bot) - 3.0f);
    if (!inReach || !bot->IsWithinLOSInMap(target))
        return false;           // out of the spell's reach: the fight closes in, the next tick tries again

    if (HoldForLanding(bot, state))
        return true;
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    if (explicitUnit)
        BotAI::FaceForAction(bot, target);
    float destYd = -1.0f;
    SpellCastTargets const targets = ItemSpellTargetsAt(bot, spellInfo, target, /*unitByDefault*/ false, destYd);
    SpellCastResult const result = CastItemUseSpellResult(bot, item, spellId, targets);
    {
        BotEvent ev = InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "used");
        ev.Str("kind", "quest_item").UInt("item", row->ItemId).UInt("spell", spellId).UInt("cast_result", uint32(result))
            .Real("yd", bot->GetDistance(target)).Str("why", "attacker_before_fight");
        if (destYd >= 0.0f)
            ev.Real("dest_yd", destYd);
        ev.Emit();
    }
    state.LastItemUseMs = getMSTime();
    if (result == SPELL_CAST_OK)
    {
        state.ItemUseSeeded.insert(target->GetGUID());
        RefreshStepBudget(state, state.LastItemUseMs);
        return true;
    }
    state.ItemUseUnreachable.insert(target->GetGUID());
    return false;
}

bool BotQuestMgr::UseItemOnStepCreature(Player* bot, State& state, BotGuideStep const& step, uint32 questId, uint32 guideItemId)
{
    if (bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;

    // The row's own objective (Zygor's 1-based `|q` index) already full: nothing to use the item for.
    if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
        if (step.QuestId == questId && step.ObjectiveIndex >= 1 && size_t(step.ObjectiveIndex) <= quest->GetObjectives().size())
        {
            QuestObjective const& objective = quest->GetObjectives()[size_t(step.ObjectiveIndex - 1)];
            if (IsGuideQuestObjectiveDone(bot, questId, objective))
                return false;
        }

    Item* item = FindUsableQuestItem(bot, guideItemId);
    uint32 const spellId = GetItemOnUseSpell(item);
    SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
    if (!item || !spellInfo)
        return false;

    if (bot->HasUnitState(UNIT_STATE_CASTING))
    {
        RefreshStepBudget(state, getMSTime());
        return true;
    }

    SyncItemUseStreak(state);
    Creature* target = FindNearestOfEntriesExcept(bot, { step.NpcId }, BOT_QUEST_ITEM_SEARCH_RANGE, &state.ItemUseSeeded,
        &state.ItemUseUnreachable);
    if (!target)
    {
        // None living in reach: walk to the row's point, then a bound row waits there for a respawn.
        // Never the self-cast the paths below fall back to - the row says what the item is for.
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE * 3.0f)
        {
            BOT_QUEST_DIAG(bot, state, "no creature " + std::to_string(step.NpcId) + " for item " + std::to_string(guideItemId)
                + " in reach; walking to the use step's point", DescribeTravelTarget(bot, step));
            WalkToTarget(bot, state, x, y, z);
            return true;
        }
        if (step.Bound)
            return HoldBoundRow(bot, state, step, questId, step.NpcId, /*walkToPoint*/ true);
        return false;
    }

    // The spell is in flight on it (an aura the item's spell keeps on the creature).
    if (target->HasAura(spellId, bot->GetGUID()))
    {
        RefreshStepBudget(state, getMSTime());
        return true;
    }

    if (!IsInSpellReach(bot, target, spellInfo, BOT_QUEST_ITEM_RANGE) || !bot->IsWithinLOSInMap(target))
    {
        BOT_QUEST_DIAG(bot, state, "walking to " + target->GetName() + " (entry " + std::to_string(target->GetEntry())
            + ") to use item " + std::to_string(guideItemId) + " on it",
            std::to_string(uint32(bot->GetDistance(target))) + " yd away");
        if (ItemUseApproachStalled(bot, state, target, questId))
            return true;        // the next tick picks another one
        WalkToTarget(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        return true;
    }

    ResetItemUseApproach(state);        // in reach: a later walk to it starts a new watch
    uint32 const now = getMSTime();
    if (state.LastItemUseMs && getMSTimeDiff(state.LastItemUseMs, now) < 1500)
        return true;
    state.LastItemUseMs = now;

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
        bot->GetMotionMaster()->MoveIdle();
    if (bot->isMoving())
        bot->StopMoving();
    BotAI::FaceForAction(bot, target);
    if (HoldForLanding(bot, state))
        return true;    // no dismount in the air: wait for the landing
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);

    float destYd = -1.0f;
    SpellCastTargets const targets = ItemSpellTargetsAt(bot, spellInfo, target, /*unitByDefault*/ true, destYd);
    SpellCastResult const result = CastItemUseSpellResult(bot, item, spellId, targets);
    {
        BotEvent ev = InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "used");
        ev.Str("kind", "quest_item").UInt("item", guideItemId).UInt("spell", spellId).UInt("cast_result", uint32(result))
            .Real("yd", bot->GetDistance(target));
        if (destYd >= 0.0f)
            ev.Real("dest_yd", destYd);
        ev.Emit();
    }
    if (result == SPELL_CAST_OK)
        state.ItemUseSeeded.insert(target->GetGUID());
    if (NoteItemUseResult(bot, state, questId, item->GetEntry(), spellId, target->GetEntry(), result))
        return true;        // the step failed on the refusal or no-credit bound
    RefreshStepBudget(state, now);
    if (step.Bound)
    {
        state.BoundIdleRows = 0;
        state.BoundWaitStep = UINT32_MAX;
    }
    return true;
}

namespace
{
    constexpr float CORPSE_USE_SEARCH_RANGE = 60.0f;      // the corpses the use row walks to around the bot
    constexpr float CORPSE_USE_HUNT_RADIUS = 60.0f;       // "enemies around this area": around the row's point
    constexpr float CORPSE_USE_HUNT_HEIGHT = 25.0f;       // ... and within this height of it
    constexpr uint32 CORPSE_USE_CREDIT_WAIT_MS = 2500;    // the use's credit lands with the cast; then it is judged
    constexpr uint32 CORPSE_USE_MISSES = 2;               // uses in a row beside an entry's corpses that credit nothing

    /// The item spell is used beside a corpse: it may hit dead units, takes no explicit unit target, and an effect hits
    /// the units in an area around the caster. \a radius is that area's.
    bool CorpseItemSpell(SpellInfo const* info, float& radius)
    {
        if (!info || !info->IsAllowingDeadTarget() || (info->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK))
            return false;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsEffect())
                continue;
            for (SpellTargetIndex index : { SpellTargetIndex::TargetA, SpellTargetIndex::TargetB })
            {
                SpellImplicitTargetInfo const& target = index == SpellTargetIndex::TargetA ? effect.TargetA : effect.TargetB;
                if (target.GetSelectionCategory() != TARGET_SELECT_CATEGORY_AREA || target.GetObjectType() != TARGET_OBJECT_TYPE_UNIT)
                    continue;
                if (target.GetReferenceType() != TARGET_REFERENCE_TYPE_SRC && target.GetReferenceType() != TARGET_REFERENCE_TYPE_CASTER)
                    continue;
                radius = effect.CalcRadius(nullptr, index).Max;
                if (radius > 0.0f)
                    return true;
            }
        }
        return false;
    }
}

uint32 BotQuestMgr::CorpseUseRow(Player* bot, State const& state, uint32 index, uint32& questId, Item*& item, uint32& spellId,
    float& radius) const
{
    if (!state.Route || index >= state.Route->Steps.size() || !state.Route->Steps[index].Bound)
        return UINT32_MAX;
    uint32 first = 0, end = 0;
    BoundGroupRange(state, index, first, end);
    std::vector<BotGuideStep> const& rows = state.Route->Steps;
    for (uint32 i = first; i < end; ++i)
    {
        BotGuideStep const& row = rows[i];
        if (row.Action != BotGuideAction::Use || !row.ItemId || !row.QuestId || row.NpcId || !BoundRowApplies(bot, row)
            || bot->GetQuestStatus(row.QuestId) != QUEST_STATUS_INCOMPLETE)
            continue;
        bool const killRow = std::ranges::any_of(rows.begin() + first, rows.begin() + end, [&](BotGuideStep const& other)
        {
            return other.Action == BotGuideAction::Kill && other.QuestId == row.QuestId;
        });
        if (!killRow)
            continue;
        Quest const* quest = sObjectMgr->GetQuestTemplate(row.QuestId);
        QuestObjective const* own = quest && row.ObjectiveIndex >= 1 ? GetGuideQuestObjective(quest, row.ObjectiveIndex) : nullptr;
        if (own && IsGuideQuestObjectiveDone(bot, row.QuestId, *own))
            continue;
        Item* carried = FindUsableQuestItem(bot, row.ItemId);
        uint32 const carriedSpell = GetItemOnUseSpell(carried);
        if (!carried || !carriedSpell || !CorpseItemSpell(sSpellMgr->GetSpellInfo(carriedSpell, DIFFICULTY_NONE), radius))
            continue;
        questId = row.QuestId;
        item = carried;
        spellId = carriedSpell;
        return i;
    }
    return UINT32_MAX;
}

std::vector<uint32> BotQuestMgr::CorpseUseKillEntries(Player* bot, State const& state, uint32 useRow) const
{
    std::vector<uint32> entries;
    if (!state.Route || useRow >= state.Route->Steps.size())
        return entries;
    BotGuideStep const& use = state.Route->Steps[useRow];
    uint32 first = 0, end = 0;
    BoundGroupRange(state, useRow, first, end);
    for (uint32 i = first; i < end; ++i)
    {
        BotGuideStep const& row = state.Route->Steps[i];
        if (row.Action == BotGuideAction::Kill && row.QuestId == use.QuestId)
            for (uint32 entry : row.NpcEntries())
                if (std::ranges::find(entries, entry) == entries.end())
                    entries.push_back(entry);
    }

    // The kill rows name no creature: the creatures the bot may fight around the row's point.
    if (entries.empty())
    {
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (!sBotGuideMgr->ResolveCoordinate(bot, use, x, y, z)
            || bot->GetExactDist2d(x, y) > CORPSE_USE_HUNT_RADIUS + BOT_CREATURE_SEARCH_RANGE)
            return entries;
        std::list<Creature*> nearby;
        bot->GetCreatureListWithOptionsInGrid(nearby, BOT_CREATURE_SEARCH_RANGE, FindCreatureOptions());
        for (Creature* creature : nearby)
        {
            if (creature->GetExactDist2d(x, y) > CORPSE_USE_HUNT_RADIUS || std::ranges::find(entries, creature->GetEntry()) != entries.end())
                continue;
            // An enemy of the area stands on its ground: no ambient effect (a creature of no type) and none hovering
            // far above or below the point.
            if (creature->GetCreatureType() == CREATURE_TYPE_NOT_SPECIFIED || std::fabs(creature->GetPositionZ() - z) > CORPSE_USE_HUNT_HEIGHT)
                continue;
            // A corpse counts as the kill it was: the entries of the dead ones around are kept with the living.
            if (creature->IsAlive() ? BotTargetMgr::IsFightable(bot, creature) : bot->IsHostileTo(creature))
                entries.push_back(creature->GetEntry());
        }
    }
    std::erase_if(entries, [&](uint32 entry) { return state.CorpseUseNoCredit.contains(entry); });
    return entries;
}

Creature* BotQuestMgr::FindUnusedCorpse(Player* bot, State const& state, std::vector<uint32> const& entries) const
{
    Creature* nearest = nullptr;
    float best = 0.0f;
    for (uint32 entry : entries)
    {
        std::list<Creature*> creatures;
        bot->GetCreatureListWithEntryInGrid(creatures, entry, CORPSE_USE_SEARCH_RANGE);
        for (Creature* creature : creatures)
        {
            if (creature->IsAlive() || !creature->IsInWorld() || state.CorpseUseDone.contains(creature->GetGUID()))
                continue;
            float const distance = bot->GetExactDist(creature);
            if (!nearest || distance < best)
            {
                nearest = creature;
                best = distance;
            }
        }
    }
    return nearest;
}

bool BotQuestMgr::UseItemBesideCorpse(Player* bot, State& state, BotGuideStep const& step, uint32 questId)
{
    uint32 rowQuest = 0;
    Item* item = nullptr;
    uint32 spellId = 0;
    float radius = 0.0f;
    uint32 const useRow = CorpseUseRow(bot, state, state.Step, rowQuest, item, spellId, radius);
    if (useRow != state.Step || rowQuest != questId)
        return false;

    uint32 const now = getMSTime();
    int32 const total = GetQuestObjectiveTotal(bot, questId);
    if (state.CorpseUsePendingEntry)
    {
        if (total != state.CorpseUsePendingTotal)
        {
            state.CorpseUseMisses.erase(state.CorpseUsePendingEntry);
            state.CorpseUsePendingEntry = 0;
        }
        else if (getMSTimeDiff(state.CorpseUsePendingMs, now) >= CORPSE_USE_CREDIT_WAIT_MS)
        {
            // The item was used beside that corpse and nothing rose. A second corpse of the entry in a row that credits
            // nothing: its entry's corpses credit nothing.
            uint32 const misses = ++state.CorpseUseMisses[state.CorpseUsePendingEntry];
            GuideEv("quest", "corpse_use_no_credit", bot, state).UInt("quest", questId).UInt("entry", state.CorpseUsePendingEntry)
                .UInt("item", step.ItemId).UInt("spell", spellId).UInt("misses", misses).Emit();
            if (misses >= CORPSE_USE_MISSES)
                state.CorpseUseNoCredit.insert(state.CorpseUsePendingEntry);
            state.CorpseUsePendingEntry = 0;
        }
        else
            return true;
    }

    if (bot->HasUnitState(UNIT_STATE_CASTING))
    {
        RefreshStepBudget(state, now);
        return true;
    }

    std::vector<uint32> const entries = CorpseUseKillEntries(bot, state, useRow);
    Creature* corpse = FindUnusedCorpse(bot, state, entries);
    if (!corpse)
    {
        // No fresh corpse: the group's kill row makes one.
        uint32 first = 0, end = 0;
        BoundGroupRange(state, state.Step, first, end);
        for (uint32 n = end - first; n > 0; --n)
        {
            uint32 const before = state.Step;
            NextBoundRow(bot, state);
            if (state.Step == before || state.Route->Steps[state.Step].Action == BotGuideAction::Kill)
                break;
        }
        if (state.Step != useRow)
        {
            BOT_QUEST_DIAG(bot, state, "no fresh corpse for item " + std::to_string(step.ItemId) + "; the group's kill row makes one");
            return true;
        }
        return HoldBoundRow(bot, state, step, questId, entries.empty() ? 0 : entries.front(), /*walkToPoint*/ true);
    }

    // Beside it, well inside the spell's area around the caster.
    float const reach = std::max(1.5f, radius - 2.0f);
    if (bot->GetExactDist(corpse) > reach)
    {
        BOT_QUEST_DIAG(bot, state, "walking beside " + corpse->GetName() + "'s corpse (entry " + std::to_string(corpse->GetEntry())
            + ") to use item " + std::to_string(step.ItemId), std::to_string(uint32(bot->GetExactDist(corpse))) + " yd away");
        WalkToTarget(bot, state, corpse->GetPositionX(), corpse->GetPositionY(), corpse->GetPositionZ());
        RefreshStepBudget(state, now);
        return true;
    }

    if (state.LastItemUseMs && getMSTimeDiff(state.LastItemUseMs, now) < 1500)
        return true;
    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
        bot->GetMotionMaster()->MoveIdle();
    if (bot->isMoving() || !bot->movespline->Finalized())
    {
        bot->StopMoving();
        return true;
    }
    if (HoldForLanding(bot, state))
        return true;    // no dismount in the air: wait for the landing
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);

    state.LastItemUseMs = now;
    SpellCastResult const result = CastItemUseSpellResult(bot, item, spellId, SpellCastTargets());
    InteractEv("use", bot, state, corpse->GetEntry(), corpse->GetGUID(), questId, "used").Str("kind", "quest_item_corpse")
        .UInt("item", step.ItemId).UInt("spell", spellId).UInt("cast_result", uint32(result)).Real("yd", bot->GetExactDist(corpse))
        .Int("total", total).Emit();
    if (result == SPELL_CAST_OK)
    {
        // The spell takes every corpse in its area: the others beside this one are used with it.
        for (uint32 entry : entries)
        {
            std::list<Creature*> around;
            bot->GetCreatureListWithEntryInGrid(around, entry, radius);
            for (Creature* other : around)
                if (!other->IsAlive())
                    state.CorpseUseDone.insert(other->GetGUID());
        }
        state.CorpseUseDone.insert(corpse->GetGUID());
        state.CorpseUsePendingEntry = corpse->GetEntry();
        state.CorpseUsePendingTotal = total;
        state.CorpseUsePendingMs = now;
    }
    else if (NoteItemUseResult(bot, state, questId, item->GetEntry(), spellId, corpse->GetEntry(), result))
        return true;        // the step failed on the refusal
    RefreshStepBudget(state, now);
    state.BoundIdleRows = 0;
    state.BoundWaitStep = UINT32_MAX;
    return true;
}

bool BotQuestMgr::GatherOwnedSummonsWithItem(Player* bot, State& state, uint32 questId, uint32 guideItemId)
{
    if (bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
        return false;

    // The open MONSTER objective whose creature the world never places, that a kill-credit spell credits and that a
    // spell summons as its caster's own (follows it): the credit comes from bringing those summons to the giver's
    // script (npc_dkc1_gothik casts 52517 for each Scarlet Ghoul 28845 within 10 yd whose owner is on 12698).
    QuestObjective const* objective = FindOpenOwnedSummonObjective(bot, quest);
    if (!objective)
        return false;

    Item* item = FindUsableQuestItem(bot, guideItemId);
    uint32 const spellId = GetItemOnUseSpell(item);
    SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
    if (!item || !spellInfo)
        return false;
    // Where the item works: its trap's spell conditions, else its own.
    std::vector<uint32> entries = TrapSpellCreatureEntries(spellInfo);
    if (entries.empty())
        entries = SpellConditionCreatureEntries(spellInfo);
    if (entries.empty())
        return false;

    uint32 const summonEntry = uint32(objective->ObjectID);
    uint32 const have = CountLivingOwnedSummons(bot, summonEntry);
    int32 const need = objective->Amount - bot->GetQuestObjectiveData(*objective);

    SyncItemUseStreak(state);
    if (int32(have) >= need)
    {
        // Enough of them follow the bot: the guide's next rows walk them to the giver.
        InteractEv("use", bot, state, summonEntry, ObjectGuid::Empty, questId, "summons_ready").Str("kind", "owned_summon_item")
            .UInt("item", guideItemId).UInt("spell", spellId).UInt("summon", summonEntry).UInt("have", have).Int("need", need)
            .UInt("objective", objective->ID).UInt("casts", state.ItemUseLanded).Emit();
        Advance(bot, state);
        return true;
    }

    // A new summon resets the streak of uses that made none.
    if (int32(have) > state.ItemUseTotal)
    {
        state.ItemUseTotal = int32(have);
        state.ItemUseLanded = 0;
    }
    else if (int32(have) < state.ItemUseTotal)
        state.ItemUseTotal = int32(have);       // one died or despawned: the count to beat is the one left

    if (bot->HasUnitState(UNIT_STATE_CASTING) || bot->IsInCombat())
        return true;                            // the rotation answers what attacks (a Scarlet Ghost), then the next use

    Creature* target = FindNearestOfEntriesExcept(bot, entries, BOT_QUEST_ITEM_SEARCH_RANGE, &state.ItemUseSeeded,
        &state.ItemUseUnreachable);
    if (!target)
    {
        BOT_QUEST_DIAG(bot, state, "no creature the item works on in reach",
            "item " + std::to_string(guideItemId) + ", " + std::to_string(have) + " of " + std::to_string(need) + " summons");
        return false;                           // the step's other paths (its point) take the tick
    }

    float const reachYd = std::max(2.0f, spellInfo->GetMaxRange(false, bot) - 3.0f);
    if (bot->GetDistance(target) > reachYd || !bot->IsWithinLOSInMap(target))
    {
        if (ItemUseApproachStalled(bot, state, target, questId))
            return true;        // the next tick picks another one
        WalkToTarget(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        return true;
    }

    ResetItemUseApproach(state);        // in reach: a later walk to it starts a new watch
    uint32 const now = getMSTime();
    if (state.LastItemUseMs && getMSTimeDiff(state.LastItemUseMs, now) < 1500)
        return true;
    if (!bot->GetSpellHistory()->IsReady(spellInfo, item->GetEntry()))
    {
        RefreshStepBudget(state, now);          // the item's own cooldown between two uses
        return true;
    }

    if (state.ItemUseLanded >= ITEM_USE_MAX_LANDED_NO_CREDIT * 2)
    {
        std::string const detail = "item " + std::to_string(guideItemId) + " (spell " + std::to_string(spellId) + ") used "
            + std::to_string(state.ItemUseLanded) + " time(s) at creatures " + BotQuestDetail::JoinCapped(entries, [](uint32 e) { return std::to_string(e); })
            + " with no new summon " + std::to_string(summonEntry) + ": " + std::to_string(have) + " of " + std::to_string(need);
        RecordProblem(bot, state, questId, PROBLEM_ITEM_USE_NO_CREDIT, detail);
        FailStep(bot, state, questId, PROBLEM_ITEM_USE_NO_CREDIT, detail);
        return true;
    }

    state.LastItemUseMs = now;
    if (bot->isMoving())
        bot->StopMoving();
    if (HoldForLanding(bot, state))
        return true;
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);

    float destYd = -1.0f;
    SpellCastTargets const targets = ItemSpellTargetsAt(bot, spellInfo, target, /*unitByDefault*/ false, destYd);
    SpellCastResult const result = CastItemUseSpellResult(bot, item, spellId, targets);
    {
        BotEvent ev = InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "used");
        ev.Str("kind", "owned_summon_item").UInt("item", guideItemId).UInt("spell", spellId).UInt("cast_result", uint32(result))
            .Real("yd", bot->GetDistance(target)).UInt("summon", summonEntry).UInt("have", have).Int("need", need)
            .UInt("casts", state.ItemUseLanded);
        if (destYd >= 0.0f)
            ev.Real("dest_yd", destYd);
        ev.Emit();
    }
    if (result == SPELL_CAST_OK)
    {
        ++state.ItemUseLanded;
        state.ItemUseSeeded.insert(target->GetGUID());
        RefreshStepBudget(state, now);
    }
    else if (!IsTransientItemUseResult(result) && ++state.ItemUseFails >= SELF_BUFF_MAX_FAILS)
    {
        std::string const detail = "item " + std::to_string(guideItemId) + " (spell " + std::to_string(spellId) + ") at "
            + std::to_string(target->GetEntry()) + " refused by the core " + std::to_string(state.ItemUseFails)
            + " time(s) in a row: SpellCastResult " + std::to_string(uint32(result));
        RecordProblem(bot, state, questId, PROBLEM_ITEM_USE_REFUSED, detail);
        FailStep(bot, state, questId, PROBLEM_ITEM_USE_REFUSED, detail);
    }
    return true;
}

bool BotQuestMgr::UseItemAtSpellTargetCreature(Player* bot, State& state, uint32 questId, uint32 guideItemId,
    bool interactionObjective)
{
    if (bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;

    // Item mode: only while an ITEM objective is open (the item is used to make that item).
    // Interaction mode: only while a MONSTER/TALKTO objective is open - the spell's
    // conditions then name the creature whose hit credits it.
    uint32 objectiveItemId = 0;
    if (!interactionObjective && !FindIncompleteItemObjective(bot, questId, objectiveItemId))
        return false;
    if (interactionObjective)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        bool open = false;
        if (quest)
            for (QuestObjective const& objective : quest->GetObjectives())
                if ((objective.Type == QUEST_OBJECTIVE_MONSTER || objective.Type == QUEST_OBJECTIVE_TALKTO)
                    && (!IsGuideQuestObjectiveDone(bot, questId, objective)))
                    open = true;
        if (!open)
            return false;
    }

    Item* item = FindUsableQuestItem(bot, guideItemId);
    uint32 const spellId = GetItemOnUseSpell(item);
    SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
    if (!item || !spellInfo)
        return false;
    if (SpellReagentsMissing(bot, item, spellInfo))
        return false;           // the spell's reagents are still being collected

    // The creature entries the spell's own target selection accepts (its conditions), less those whose own MONSTER
    // objective of the quest is already full: the use credits the creature it lands on.
    std::vector<uint32> entries = SpellConditionCreatureEntries(spellInfo);
    if (Quest const* quest = interactionObjective ? sObjectMgr->GetQuestTemplate(questId) : nullptr)
        std::erase_if(entries, [&](uint32 entry)
        {
            return std::ranges::any_of(quest->GetObjectives(), [&](QuestObjective const& objective)
            {
                return objective.Type == QUEST_OBJECTIVE_MONSTER && uint32(objective.ObjectID) == entry
                    && IsGuideQuestObjectiveDone(bot, questId, objective);
            });
        });
    // No condition names a creature, but the spell summons the open objective's own creature
    // and that summon's SmartAI acts on creatures in range (57991 Westfall Stew -> 79450 summons 42617,
    // whose "just summoned" rows set data on the homeless within 8 yd; each one that eats credits 42617).
    // Those entries are where the item is used, inside that range, skipping one already wearing the
    // aura its own script puts on itself when it answers (79451 Full Belly).
    SummonReach reach;
    if (entries.empty() && interactionObjective)
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
            reach = GetSummonReach(bot, quest, spellInfo);
    // No condition and no summon names a creature, but the spell's own effect credits an open MONSTER objective and
    // the spell only takes a target wearing an aura (SpellInfo::TargetAuraSpell): its targets are the creatures that
    // wear that aura, whatever their entry, and the use takes the aura off (each one serves once).
    bool auraTargets = false;
    if (entries.empty() && reach.Entries.empty() && interactionObjective && spellInfo->TargetAuraSpell)
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
        {
            std::vector<uint32> credited;
            bool selfCast = false;
            GetItemCreditedObjectives(spellId, 0, quest, credited, selfCast);
            for (QuestObjective const& objective : quest->GetObjectives())
                if (objective.Type == QUEST_OBJECTIVE_MONSTER && !IsGuideQuestObjectiveDone(bot, questId, objective)
                    && std::ranges::find(credited, objective.ID) != credited.end())
                    auraTargets = true;
        }
    if (entries.empty() && reach.Entries.empty() && !auraTargets)
        return false;

    SyncItemUseStreak(state);
    Creature* target = nullptr;
    if (auraTargets)
        target = FindNearestWearingAura(bot, spellInfo->TargetAuraSpell, spellInfo->ExcludeTargetAuraSpell,
            BOT_QUEST_ITEM_SEARCH_RANGE, &state.ItemUseUnreachable);
    else
        target = reach.Entries.empty()
            ? FindNearestOfEntriesExcept(bot, entries, BOT_QUEST_ITEM_SEARCH_RANGE, &state.ItemUseSeeded, &state.ItemUseUnreachable)
            : FindNearestUnmarkedOfEntries(bot, reach.Entries, reach.Markers, BOT_QUEST_ITEM_SEARCH_RANGE);
    if (!target)
        return false;

    if (!reach.Entries.empty())
        return UseSummonItemNear(bot, state, questId, guideItemId, item, spellId, reach, target);

    // The spell is in flight: its cast, or the aura it put on the creature (the item is made when
    // the aura's periodic trigger fires).
    if (bot->HasUnitState(UNIT_STATE_CASTING) || target->HasAura(spellId, bot->GetGUID()))
    {
        RefreshStepBudget(state, getMSTime());
        return true;
    }

    bool const explicitUnit = (spellInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK) != 0;
    bool const inReach = explicitUnit ? IsInSpellReach(bot, target, spellInfo, BOT_QUEST_ITEM_RANGE)
        : bot->GetDistance(target) <= std::max(2.0f, spellInfo->GetMaxRange(false, bot) - 3.0f);
    // Line of sight as the spell's own target check measures it: from the creature to the caster, M2 doodads ignored.
    bool const inSight = spellInfo->HasAttribute(SPELL_ATTR2_IGNORE_LINE_OF_SIGHT)
        || target->IsWithinLOSInMap(bot, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::M2);
    if (!inReach || !inSight)
    {
        BOT_QUEST_DIAG(bot, state, "walking to " + target->GetName() + " (entry " + std::to_string(target->GetEntry())
            + ") to use item " + std::to_string(guideItemId) + " in its spell's range",
            std::to_string(uint32(bot->GetDistance(target))) + " yd away");
        if (ItemUseApproachStalled(bot, state, target, questId))
            return true;        // the next tick picks another one
        WalkToTarget(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        return true;
    }

    ResetItemUseApproach(state);        // in reach: a later walk to it starts a new watch
    uint32 const now = getMSTime();
    // The item's spell is on its recovery: hold beside the target until it is ready.
    if (!bot->GetSpellHistory()->IsReady(spellInfo, item->GetEntry()))
    {
        RefreshStepBudget(state, now);
        return true;
    }
    if (state.LastItemUseMs && getMSTimeDiff(state.LastItemUseMs, now) < 1500)
        return true;
    state.LastItemUseMs = now;

    if (bot->isMoving())
        bot->StopMoving();
    if (HoldForLanding(bot, state))
        return true;    // no dismount in the air: wait for the landing
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    if (explicitUnit)
        BotAI::FaceForAction(bot, target);
    float destYd = -1.0f;
    SpellCastTargets const targets = ItemSpellTargetsAt(bot, spellInfo, target, /*unitByDefault*/ false, destYd);
    SpellCastResult const result = CastItemUseSpellResult(bot, item, spellId, targets);
    {
        BotEvent ev = InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "used");
        ev.Str("kind", "quest_item").UInt("item", guideItemId).UInt("spell", spellId).UInt("cast_result", uint32(result))
            .Real("yd", bot->GetDistance(target));
        if (destYd >= 0.0f)
            ev.Real("dest_yd", destYd);
        if (auraTargets)
            ev.Str("why", "spell_target_aura").UInt("target_aura", spellInfo->TargetAuraSpell);
        else if (interactionObjective)
            ev.Str("why", "spell_conditions_name_creature");
        else
            ev.Str("why", "spell_makes_objective_item").UInt("objective_item", objectiveItemId);
        ev.Emit();
    }
    if (result == SPELL_CAST_OK)
        state.ItemUseSeeded.insert(target->GetGUID());
    uint32 const stepBefore = state.Step;
    bool const stepFailed = NoteItemUseResult(bot, state, questId, item->GetEntry(), spellId, target->GetEntry(), result);
    if (!stepFailed && state.Step == stepBefore)
        RefreshStepBudget(state, now);
    return true;
}

BotQuestMgr::SummonReach BotQuestMgr::GetSummonReach(Player* bot, Quest const* quest, SpellInfo const* spellInfo)
{
    SummonReach reach;
    if (!bot || !quest || !spellInfo)
        return reach;

    for (SpellEffectInfo const& effect : spellInfo->GetEffects())
    {
        if (effect.Effect != SPELL_EFFECT_SUMMON || effect.MiscValue <= 0)
            continue;
        uint32 const summoned = uint32(effect.MiscValue);
        // Only the open objective's own creature: the summon is the credit (one per creature it serves).
        bool objective = false;
        for (QuestObjective const& o : quest->GetObjectives())
            if (o.Type == QUEST_OBJECTIVE_MONSTER && uint32(o.ObjectID) == summoned
                && bot->GetQuestObjectiveData(o) < o.Amount)
                objective = true;
        if (!objective)
            continue;

        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(summoned), SMART_SCRIPT_TYPE_CREATURE))
        {
            uint32 entry = 0;
            uint32 range = 0;
            if (holder.GetTargetType() == SMART_TARGET_CREATURE_DISTANCE)
            {
                entry = holder.target.unitDistance.creature;
                range = holder.target.unitDistance.dist;
            }
            else if (holder.GetTargetType() == SMART_TARGET_CREATURE_RANGE)
            {
                entry = holder.target.unitRange.creature;
                range = holder.target.unitRange.maxDist;
            }
            if (!entry || entry == summoned || !range)
                continue;
            if (std::find(reach.Entries.begin(), reach.Entries.end(), entry) == reach.Entries.end())
                reach.Entries.push_back(entry);
            if (!reach.Range || float(range) < reach.Range)
                reach.Range = float(range);
        }
        if (reach.Entries.empty())
            continue;
        reach.Summoned = summoned;

        // What a served one wears: the spell its own data-set (or the row linked from it) casts on itself.
        for (uint32 entry : reach.Entries)
            for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE))
                if (holder.GetActionType() == SMART_ACTION_CAST && holder.GetTargetType() == SMART_TARGET_SELF
                    && (holder.GetEventType() == SMART_EVENT_DATA_SET || holder.GetEventType() == SMART_EVENT_LINK)
                    && holder.action.cast.spell
                    && std::find(reach.Markers.begin(), reach.Markers.end(), holder.action.cast.spell) == reach.Markers.end())
                    reach.Markers.push_back(holder.action.cast.spell);
        break;
    }
    return reach;
}

Creature* BotQuestMgr::FindNearestUnmarkedOfEntries(Player* bot, std::vector<uint32> const& entries,
    std::vector<uint32> const& markers, float range)
{
    Creature* best = nullptr;
    float bestDistance = 0.0f;
    for (Creature* creature : CreaturesOfEntries(bot, entries, range))
    {
        if (!creature->IsAlive() || !creature->IsInWorld())
            continue;
        if (std::any_of(markers.begin(), markers.end(), [creature](uint32 spell) { return creature->HasAura(spell); }))
            continue;
        float const distance = bot->GetDistance(creature);
        if (!best || distance < bestDistance)
        {
            best = creature;
            bestDistance = distance;
        }
    }
    return best;
}

bool BotQuestMgr::UseSummonItemNear(Player* bot, State& state, uint32 questId, uint32 guideItemId, Item* item,
    uint32 spellId, SummonReach const& reach, Creature* target)
{
    // The cast is in flight (79450 has a cast time): wait it out.
    if (bot->HasUnitState(UNIT_STATE_CASTING))
    {
        RefreshStepBudget(state, getMSTime());
        return true;
    }

    // The summon lands in front of the caster, so stand well inside the script's range of the target.
    float const reachYd = std::max(2.0f, reach.Range * 0.5f);
    float const distance = bot->GetDistance(target);
    if (distance > reachYd || !bot->IsWithinLOSInMap(target))
    {
        BOT_QUEST_DIAG(bot, state, "walking to " + target->GetName() + " (entry " + std::to_string(target->GetEntry())
            + ") to use item " + std::to_string(guideItemId) + ": its summon " + std::to_string(reach.Summoned)
            + " acts on it within " + std::to_string(uint32(reach.Range)) + " yd",
            std::to_string(uint32(distance)) + " yd away");
        WalkToTarget(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        return true;
    }

    uint32 const now = getMSTime();
    // In place next to the target: the item's own cooldown (57991: 6 s category cooldown) is a wait at
    // it, not a cast refused with SPELL_FAILED_NOT_READY every throttle window.
    if (bot->GetSpellHistory()->HasCooldown(spellId, item->GetEntry()))
    {
        if (bot->isMoving())
            bot->StopMoving();
        RefreshStepBudget(state, now);
        return true;
    }
    if (state.LastItemUseMs && getMSTimeDiff(state.LastItemUseMs, now) < 1500)
        return true;
    state.LastItemUseMs = now;

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
        bot->GetMotionMaster()->MoveIdle();
    if (bot->isMoving())
        bot->StopMoving();
    if (HoldForLanding(bot, state))
        return true;    // no dismount in the air: wait for the landing
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    BotAI::FaceForAction(bot, target);
    bot->CastItemUseSpell(item, spellId, SpellCastTargets(), ObjectGuid::Empty, {});
    InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "summon_near")
        .UInt("item", guideItemId).UInt("spell", spellId).UInt("summon", reach.Summoned)
        .Real("distance", distance).Real("range", reach.Range).Emit();
    RefreshStepBudget(state, now);
    return true;
}

bool BotQuestMgr::UseSceneItem(Player* bot, State& state, BotGuideStep const& step, uint32 questId, uint32 guideItemId)
{
    if (bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    // Only a quest the item cannot be aimed at: no objective at all (Quest::GetObjectives empty), so
    // its credit is an event (QUEST_FLAGS_COMPLETION_EVENT) the item's own spell sets going.
    if (!quest || !quest->GetObjectives().empty())
        return false;

    if (state.SceneStep != state.Step)
    {
        state.SceneStep = state.Step;
        state.SceneUseMs = 0;
        state.SceneUses = 0;
        state.SceneSeated = false;
        state.SceneWalkStep = UINT32_MAX;
        state.SceneFocusStep = UINT32_MAX;
    }

    uint32 const now = getMSTime();
    if (state.SceneUseMs)
    {
        uint32 const holdMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Questing.SceneHoldSeconds", 120))) * IN_MILLISECONDS;
        uint32 const elapsed = getMSTimeDiff(state.SceneUseMs, now);
        // The scene is running while the bot rides its vehicle (42500 seats the bot; its
        // "passenger removed" event despawns the actors), else until the hold runs out. A cast still
        // in flight (the item's own cast time) is part of it.
        if (bot->GetVehicle() && !state.SceneSeated)
        {
            state.SceneSeated = true;
            InteractEv("use", bot, state, bot->GetVehicleBase() ? bot->GetVehicleBase()->GetEntry() : 0, ObjectGuid::Empty, questId, "seated")
                .UInt("item", guideItemId).UInt("ms_after_use", elapsed).Emit();
        }
        if (bot->GetVehicle() || bot->HasUnitState(UNIT_STATE_CASTING) || elapsed < holdMs)
        {
            if (bot->isMoving())
                bot->StopMoving();
            RefreshStepBudget(state, now);
            return true;
        }
        InteractEv("use", bot, state, 0, ObjectGuid::Empty, questId, "scene_ended_no_credit")
            .UInt("item", guideItemId).UInt("seconds", elapsed / IN_MILLISECONDS).UInt("use_no", state.SceneUses).Emit();
        if (state.SceneUses >= 2)
            return false;                       // the give-up path below records it
        state.SceneUseMs = 0;                   // the scene may have been cut short: use it again
    }

    int32 const used = WalkAndUseSceneItem(bot, state, step, questId, guideItemId);
    if (used < 0)
        return false;
    if (used > 0)
    {
        state.SceneUseMs = now;
        ++state.SceneUses;
        RefreshStepBudget(state, now);
        InteractEv("use", bot, state, 0, ObjectGuid::Empty, questId, "holding").UInt("item", guideItemId).UInt("use_no", state.SceneUses).Emit();
    }
    return true;
}

bool BotQuestMgr::DoSelfBuffUse(Player* bot, State& state, BotGuideStep const& step, uint32 questId, uint32 spellId)
{
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
    if (!spellInfo)
        return false;
    if (state.SelfBuffStep != state.Step || state.SelfBuffKey != state.EvStepOpenMs)
    {
        state.SelfBuffStep = state.Step;
        state.SelfBuffKey = state.EvStepOpenMs;
        state.SelfBuffFails = 0;
        state.SelfBuffCasts = 0;
        state.SelfBuffWalkPoint = -1;
    }

    // Done on the aura (the skip pass normally sees it first, through the row's complete condition).
    if (bot->HasAura(spellId))
    {
        InteractEv("use", bot, state, step.ItemId, ObjectGuid::Empty, questId, "done").Str("kind", "self_buff").UInt("item", step.ItemId)
            .UInt("spell", spellId).UInt("casts", state.SelfBuffCasts).UInt("area", bot->GetAreaId()).Emit();
        state.EvDoneWhy = "aura_up";
        Advance(bot, state);
        return true;
    }

    // A use in flight: NoteSelfBuffAura confirms it (or counts it failed) within its window.
    if (state.SelfBuffPendingKind || bot->HasUnitState(UNIT_STATE_CASTING))
        return true;

    if (state.SelfBuffFails >= SELF_BUFF_MAX_FAILS)
    {
        std::string const detail = "self-buff item " + std::to_string(step.ItemId) + " (spell " + std::to_string(spellId) + ") used "
            + std::to_string(state.SelfBuffCasts) + " time(s), " + std::to_string(state.SelfBuffFails) + " without the aura (area "
            + std::to_string(bot->GetAreaId()) + ")";
        InteractEv("use", bot, state, step.ItemId, ObjectGuid::Empty, questId, "gave_up").Str("kind", "self_buff").UInt("item", step.ItemId)
            .UInt("spell", spellId).Str("reason", "casts_failed").UInt("fails", state.SelfBuffFails).Emit();
        RecordProblem(bot, state, questId, PROBLEM_SELF_BUFF_FAILED, detail);
        FailStep(bot, state, questId, PROBLEM_SELF_BUFF_FAILED, detail);
        return true;
    }

    Item* item = FindSelfBuffItem(bot, step.ItemId, spellId);
    if (!item)
    {
        std::string const detail = "self-buff item " + std::to_string(step.ItemId) + " (spell " + std::to_string(spellId)
            + ") is not in the bags";
        InteractEv("use", bot, state, step.ItemId, ObjectGuid::Empty, questId, "gave_up").Str("kind", "self_buff").UInt("item", step.ItemId)
            .UInt("spell", spellId).Str("reason", "no_item").Emit();
        RecordProblem(bot, state, questId, PROBLEM_QUEST_ITEM_MISSING, detail);
        FailStep(bot, state, questId, PROBLEM_QUEST_ITEM_MISSING, detail);
        return true;
    }

    // Where the spell may be cast is the core's own rule (SpellInfo::CheckLocation: RequiredAreasID, flying-only,
    // instance kind). Off it, the bot walks to the first point of the row's step group - its own, then each later
    // located row of the same step_order - that lies inside; with none inside, to each of them in turn.
    SpellCastResult const where = spellInfo->CheckLocation(bot->GetMapId(), bot->GetZoneId(), bot->GetAreaId(), bot);
    if (where != SPELL_CAST_OK)
    {
        struct Candidate { uint32 Index; float X, Y, Z; uint32 Area; bool Inside; };
        std::vector<Candidate> points;
        for (uint32 i = state.Step; state.Route && i < state.Route->Steps.size(); ++i)
        {
            BotGuideStep const& row = state.Route->Steps[i];
            if (i != state.Step && row.Order != step.Order)
                break;
            float x = 0.0f, y = 0.0f, z = 0.0f;
            if (!row.HasCoordinate() || !sBotGuideMgr->ResolveCoordinate(bot, row, x, y, z))
                continue;
            uint32 const area = bot->GetMap()->GetAreaId(bot->GetPhaseShift(), x, y, z);
            uint32 const zone = bot->GetMap()->GetZoneId(bot->GetPhaseShift(), x, y, z);
            points.push_back({ i, x, y, z, area, spellInfo->CheckLocation(bot->GetMapId(), zone, area, bot) == SPELL_CAST_OK });
        }
        Candidate const* target = nullptr;
        // A point already reached that still fails the check (its probed height read another floor's area) is passed.
        for (Candidate const& c : points)
            if (c.Inside && bot->GetDistance(c.X, c.Y, c.Z) > BOT_ARRIVE_RANGE * 2.0f)
            {
                target = &c;
                break;
            }
        if (!target)
            for (Candidate const& c : points)
                if (bot->GetDistance(c.X, c.Y, c.Z) > BOT_ARRIVE_RANGE * 2.0f && int32(c.Index) >= state.SelfBuffWalkPoint)
                {
                    target = &c;
                    break;
                }
        if (!target)
        {
            std::string const detail = "self-buff item " + std::to_string(step.ItemId) + " (spell " + std::to_string(spellId)
                + ") cannot be used here (cast result " + std::to_string(uint32(where)) + ", area " + std::to_string(bot->GetAreaId())
                + ") and no point of step group " + std::to_string(step.Order) + " lies where it can";
            InteractEv("use", bot, state, step.ItemId, ObjectGuid::Empty, questId, "gave_up").Str("kind", "self_buff").UInt("item", step.ItemId)
                .UInt("spell", spellId).Str("reason", "no_point_in_area").UInt("cast_result", uint32(where)).UInt("area", bot->GetAreaId())
                .UInt("points", points.size()).Emit();
            RecordProblem(bot, state, questId, PROBLEM_SELF_BUFF_FAILED, detail);
            FailStep(bot, state, questId, PROBLEM_SELF_BUFF_FAILED, detail);
            return true;
        }
        if (state.SelfBuffWalkPoint != int32(target->Index))
        {
            state.SelfBuffWalkPoint = int32(target->Index);
            InteractEv("use", bot, state, step.ItemId, ObjectGuid::Empty, questId, "walking").Str("kind", "self_buff").UInt("item", step.ItemId)
                .UInt("spell", spellId).UInt("cast_result", uint32(where)).UInt("area", bot->GetAreaId()).UInt("point_step", target->Index)
                .UInt("point_area", target->Area).Bool("point_inside", target->Inside).Real("x", target->X).Real("y", target->Y)
                .Real("z", target->Z).Real("yards", bot->GetDistance(target->X, target->Y, target->Z)).Emit();
            BOT_QUEST_DIAG(bot, state, "self-buff item " + std::to_string(step.ItemId) + " cannot be used in area " + std::to_string(bot->GetAreaId())
                + " (cast result " + std::to_string(uint32(where)) + "): walking to step " + std::to_string(target->Index) + "'s point (area "
                + std::to_string(target->Area) + (target->Inside ? ", inside" : ", outside") + ")");
        }
        WalkToTarget(bot, state, target->X, target->Y, target->Z);
        return true;
    }

    if (HoldForLanding(bot, state))
        return true;    // no dismount in the air: wait for the landing
    if ((bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED)) && !spellInfo->HasAttribute(SPELL_ATTR0_ALLOW_WHILE_MOUNTED))
        BotTravelMgr::Dismount(bot);
    // The item's cooldown or the global cooldown is a wait, not a failed use.
    if (!bot->GetSpellHistory()->IsReady(spellInfo, item->GetEntry()) || bot->GetSpellHistory()->HasGlobalCooldown(spellInfo))
        return true;

    SpellCastResult const result = CastSelfBuffItem(bot, item, spellInfo);
    ++state.SelfBuffCasts;
    InteractEv("use", bot, state, step.ItemId, ObjectGuid::Empty, questId, result == SPELL_CAST_OK ? "used" : "cast_failed")
        .Str("kind", "self_buff").UInt("item", step.ItemId).UInt("spell", spellId).UInt("cast_result", uint32(result))
        .UInt("area", bot->GetAreaId()).UInt("zone", bot->GetZoneId()).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY())
        .Real("z", bot->GetPositionZ()).UInt("use_no", state.SelfBuffCasts).Emit();
    if (result == SPELL_CAST_OK)
    {
        state.SelfBuffPendingKind = 1;
        state.SelfBuffPendingSpell = spellId;
        state.SelfBuffPendingItem = step.ItemId;
        state.SelfBuffPendingQuest = questId;
        state.SelfBuffPendingMs = getMSTime();
    }
    else
    {
        ++state.SelfBuffFails;
        BOT_QUEST_DIAG(bot, state, "self-buff item " + std::to_string(step.ItemId) + " use failed: cast result " + std::to_string(uint32(result)));
    }
    return true;
}

bool BotQuestMgr::KeepSelfBuffUp(Player* bot, State& state, BotGuideStep const& step)
{
    if (!state.Route)
        return false;
    if (state.KeepUpRoute != state.Route || state.KeepUpStep != state.Step || state.KeepUpOpenMs != state.EvStepOpenMs)
    {
        state.KeepUpRoute = state.Route;
        state.KeepUpStep = state.Step;
        state.KeepUpOpenMs = state.EvStepOpenMs;
        state.KeepUpQuest = 0;
        state.KeepUpItem = 0;
        state.KeepUpSpell = 0;
        state.KeepUpUseStep = 0;
        state.KeepUpFails = 0;
        state.KeepUpStopLogged = false;
        // The row's quest, and the nearest earlier self-buff use row of that quest (a self-buff row is its own
        // action's: DoSelfBuffUse).
        uint32 const quest = step.QuestId ? step.QuestId : ResolveStepQuest(state, step);
        if (quest && !SelfBuffUseSpell(step))
            for (uint32 i = std::min<uint32>(state.Step, uint32(state.Route->Steps.size())); i-- > 0;)
            {
                BotGuideStep const& row = state.Route->Steps[i];
                if (row.QuestId != quest)
                    continue;
                if (uint32 const spell = SelfBuffUseSpell(row))
                {
                    state.KeepUpQuest = quest;
                    state.KeepUpItem = row.ItemId;
                    state.KeepUpSpell = spell;
                    state.KeepUpUseStep = i;
                    break;
                }
            }
    }
    if (!state.KeepUpSpell)
        return false;
    if (bot->GetQuestStatus(state.KeepUpQuest) != QUEST_STATUS_INCOMPLETE)
    {
        if (!state.KeepUpStopLogged)
        {
            state.KeepUpStopLogged = true;
            InteractEv("use", bot, state, state.KeepUpItem, ObjectGuid::Empty, state.KeepUpQuest, "stopped").Str("kind", "self_buff_keepup")
                .UInt("item", state.KeepUpItem).UInt("spell", state.KeepUpSpell).UInt("quest_status", uint32(bot->GetQuestStatus(state.KeepUpQuest)))
                .Emit();
        }
        return false;
    }
    if (bot->HasAura(state.KeepUpSpell) || state.SelfBuffPendingKind || state.KeepUpFails >= SELF_BUFF_MAX_FAILS
        || bot->GetVehicle() || bot->HasUnitState(UNIT_STATE_CASTING))
        return false;
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(state.KeepUpSpell, DIFFICULTY_NONE);
    Item* item = FindSelfBuffItem(bot, state.KeepUpItem, state.KeepUpSpell);
    if (!spellInfo || !item)
        return false;
    // Outside the spell's area (the walk back from the graveyard) the bot carries on; it is checked again each tick.
    if (spellInfo->CheckLocation(bot->GetMapId(), bot->GetZoneId(), bot->GetAreaId(), bot) != SPELL_CAST_OK)
        return false;
    if (!bot->GetSpellHistory()->IsReady(spellInfo, item->GetEntry()) || bot->GetSpellHistory()->HasGlobalCooldown(spellInfo))
        return false;
    if (BotTravelMgr::InAir(bot))
        return false;   // no dismount in the air; the travel lands it first
    if ((bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED)) && !spellInfo->HasAttribute(SPELL_ATTR0_ALLOW_WHILE_MOUNTED))
        BotTravelMgr::Dismount(bot);

    SpellCastResult const result = CastSelfBuffItem(bot, item, spellInfo);
    InteractEv("use", bot, state, state.KeepUpItem, ObjectGuid::Empty, state.KeepUpQuest, result == SPELL_CAST_OK ? "used" : "cast_failed")
        .Str("kind", "self_buff_keepup").UInt("item", state.KeepUpItem).UInt("spell", state.KeepUpSpell).UInt("cast_result", uint32(result))
        .UInt("use_step", state.KeepUpUseStep).Str("action", ActionName(step.Action)).UInt("area", bot->GetAreaId()).UInt("zone", bot->GetZoneId())
        .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Bool("moving", bot->isMoving()).Emit();
    if (result != SPELL_CAST_OK)
    {
        ++state.KeepUpFails;
        return false;
    }
    state.SelfBuffPendingKind = 2;
    state.SelfBuffPendingSpell = state.KeepUpSpell;
    state.SelfBuffPendingItem = state.KeepUpItem;
    state.SelfBuffPendingQuest = state.KeepUpQuest;
    state.SelfBuffPendingMs = getMSTime();
    return true;
}

void BotQuestMgr::NoteSelfBuffAura(Player* bot, State& state)
{
    if (!state.SelfBuffPendingKind)
        return;
    char const* const kind = state.SelfBuffPendingKind == 2 ? "self_buff_keepup" : "self_buff";
    uint32 const waited = getMSTimeDiff(state.SelfBuffPendingMs, getMSTime());
    if (Aura const* aura = bot->GetAura(state.SelfBuffPendingSpell))
    {
        InteractEv("use", bot, state, state.SelfBuffPendingItem, ObjectGuid::Empty, state.SelfBuffPendingQuest, "aura_up").Str("kind", kind)
            .UInt("item", state.SelfBuffPendingItem).UInt("spell", state.SelfBuffPendingSpell).UInt("ms_after_use", waited)
            .Int("aura_ms", aura->GetDuration()).UInt("area", bot->GetAreaId()).Emit();
        state.SelfBuffPendingKind = 0;
        return;
    }
    if (bot->HasUnitState(UNIT_STATE_CASTING) || waited < SELF_BUFF_CONFIRM_MS)
        return;
    InteractEv("use", bot, state, state.SelfBuffPendingItem, ObjectGuid::Empty, state.SelfBuffPendingQuest, "no_aura").Str("kind", kind)
        .UInt("item", state.SelfBuffPendingItem).UInt("spell", state.SelfBuffPendingSpell).UInt("ms_after_use", waited)
        .UInt("area", bot->GetAreaId()).Emit();
    if (state.SelfBuffPendingKind == 2)
        ++state.KeepUpFails;
    else
        ++state.SelfBuffFails;
    state.SelfBuffPendingKind = 0;
}

namespace
{
    /// How far around a scene step's point its item spell's spell-focus object is looked for.
    constexpr float SCENE_FOCUS_SEARCH_RANGE = 60.0f;

    /// The nearest spawned spell-focus gameobject of one focus type (GameObjectFocusCheck without its
    /// in-radius test: the bot is walking to it, not yet casting).
    class NearestSpellFocus
    {
    public:
        NearestSpellFocus(WorldObject const* bot, uint32 focusId, float range) : _bot(bot), _focusId(focusId), _range(range) { }

        bool operator()(GameObject* go)
        {
            if (go->GetGOInfo()->GetSpellFocusType() != _focusId || !go->isSpawned() || !_bot->IsWithinDist(go, _range))
                return false;
            _range = _bot->GetDistance(go);
            return true;
        }

    private:
        WorldObject const* _bot;
        uint32 _focusId;
        float _range;
    };
}

int32 BotQuestMgr::WalkAndUseSceneItem(Player* bot, State& state, BotGuideStep const& step, uint32 questId, uint32 guideItemId)
{
    Item* item = FindUsableQuestItem(bot, guideItemId);
    uint32 const spellId = GetItemOnUseSpell(item);
    if (!item || !spellId)
        return -1;

    // The scene plays where the guide's point is (the back of Jangolode Mine): walk there first. The
    // point is resolved once, from where the walk starts: re-resolved from a bot already on the hill
    // above the cave it would be the hilltop (ResolveCoordinate probes from the bot's own height).
    if (state.SceneWalkStep != state.Step)
    {
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, state.SceneX, state.SceneY, state.SceneZ))
            return -1;
    }
    float x = state.SceneX, y = state.SceneY, z = state.SceneZ;

    // A scene spell that needs a spell focus (79262 Summon Lou's House: focus 1672, the Jangolode Mine
    // Spell Focus at the back of the cave) is cast at that object. The guide point's height is a probe
    // from wherever the walk started: from the hill above the cave it is the hillside (z 45.5 against the
    // focus' 38.1 and the bot's 51.5), which the bot never comes within BOT_ARRIVE_RANGE of. Near the
    // point, the focus object itself is the target, and the use is due once the core's own focus check
    // (radius and line of sight) would pass.
    GameObject* focus = nullptr;
    if (SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE); spellInfo && spellInfo->RequiresSpellFocus
        && bot->GetExactDist2d(x, y) <= SCENE_FOCUS_SEARCH_RANGE)
    {
        NearestSpellFocus check(bot, spellInfo->RequiresSpellFocus, SCENE_FOCUS_SEARCH_RANGE);
        Trinity::GameObjectLastSearcher<NearestSpellFocus> searcher(bot, focus, check);
        Cell::VisitGridObjects(bot, searcher, SCENE_FOCUS_SEARCH_RANGE);
    }
    if (focus)
    {
        x = focus->GetPositionX();
        y = focus->GetPositionY();
        z = focus->GetPositionZ();
        if (state.SceneFocusStep != state.Step)
        {
            state.SceneFocusStep = state.Step;
            InteractEv("use", bot, state, focus->GetEntry(), focus->GetGUID(), questId, "needs_focus").UInt("item", guideItemId)
                .UInt("gameobject", focus->GetEntry()).UInt("focus_type", focus->GetGOInfo()->GetSpellFocusType())
                .Real("x", x).Real("y", y).Real("z", z).Real("yards", bot->GetDistance(focus)).Emit();
        }
    }
    bool const arrived = focus
        ? (bot->GetDistance(x, y, z) <= BOT_ARRIVE_RANGE
            || (focus->IsWithinDist(bot, focus->GetGOInfo()->GetSpellFocusRadius() - BOT_ARRIVE_RANGE) && bot->IsWithinLOSInMap(focus)))
        : bot->GetDistance(x, y, z) <= BOT_ARRIVE_RANGE;
    if (!arrived)
    {
        if (state.SceneWalkStep != state.Step)
        {
            state.SceneWalkStep = state.Step;
            InteractEv("use", bot, state, 0, ObjectGuid::Empty, questId, "walking_to_scene").UInt("item", guideItemId)
                .Real("x", x).Real("y", y).Real("z", z).Real("yards", bot->GetDistance(x, y, z)).Emit();
        }
        WalkToTarget(bot, state, x, y, z);
        return 0;
    }

    if (HoldForLanding(bot, state))
        return 0;       // no dismount in the air: wait for the landing
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    if (bot->isMoving())
        bot->StopMoving();
    SpellCastTargets targets;
    targets.SetUnitTarget(bot);
    bot->CastItemUseSpell(item, spellId, targets, ObjectGuid::Empty, {});
    InteractEv("use", bot, state, 0, ObjectGuid::Empty, questId, "used").UInt("item", guideItemId).UInt("spell", spellId)
        .Real("yards", bot->GetDistance(x, y, z)).Emit();
    return 1;
}

namespace
{
    char const* EventTriggerName(BotGuideEventTrigger t)
    {
        switch (t)
        {
            case BotGuideEventTrigger::Use:         return "use";
            case BotGuideEventTrigger::AreaTrigger: return "areatrigger";
            case BotGuideEventTrigger::Talk:        return "talk";
            case BotGuideEventTrigger::Click:       return "click";
            case BotGuideEventTrigger::AtSpawn:     return "at_spawn";
            default:                                return "none";
        }
    }

    char const* EventEndName(BotGuideEventEnd e)
    {
        switch (e)
        {
            case BotGuideEventEnd::VehicleExit:       return "vehicle_exit";
            case BotGuideEventEnd::TargetsAttackable: return "targets_attackable";
            case BotGuideEventEnd::Credit:            return "credit";
            default:                                  return "none";
        }
    }

    /// How far around the bot the step's actors are looked for (the Westfall Thugs stand ~5 yd
    /// from the areatrigger's centre; a scene's actors are inside its phase around the point).
    constexpr float SCRIPTED_EVENT_ACTOR_RANGE = 40.0f;
    // How often one step's event is started again after it ended without this bot's credit
    // (another player was its invoker); each start then has its own two sends.
    constexpr uint8 SCRIPTED_EVENT_MAX_REARMS = 3;
    /// The margin after a known hold before the hold is over without its signal: a fifth of the hold, at
    /// least 10 s (the server's event timers run on its own update, the bot's tick on another).
    /// Longest a bot waits inside a trigger for the script's reset (an actor alive again) before it gives up.
    constexpr uint32 SCRIPTED_EVENT_RESET_WAIT_MS = 120 * IN_MILLISECONDS;
    uint32 ScriptedEventMarginMs(uint32 holdMs) { return std::max<uint32>(10 * IN_MILLISECONDS, holdMs / 5); }
    /// How long a bot standing at a spawned areatrigger's centre waits for its inside set to take it
    /// (the trigger's own update adds it) before the event is the step's own path's.
    constexpr uint32 SCRIPTED_EVENT_INSIDE_WAIT_MS = 10 * IN_MILLISECONDS;

    /// An event started by a place (a client areatrigger or a spawned one): one entry runs it once, so a
    /// later step of the same quest naming the same trigger is the same event.
    bool IsLocationEventTrigger(BotGuideEventTrigger t)
    {
        return t == BotGuideEventTrigger::AreaTrigger || t == BotGuideEventTrigger::AtSpawn;
    }

    /// Remember that this bot held through (or got credit from) a location-triggered event.
    template <typename StateT>
    void NoteLocationEventDone(StateT& state, BotGuideStep const& step)
    {
        if (!IsLocationEventTrigger(step.EventTrigger))
            return;
        state.EventDoneQuest = step.QuestId;
        state.EventDoneTrigger = uint8(step.EventTrigger);
        state.EventDoneTriggerId = step.EventTriggerId;
    }

    /// The creature entries a scripted event's kill row stands for - every id its target line names
    /// (BotGuideStep::NpcEntries) plus every creature whose entry or KillCredit1/2 is the row's MONSTER objective
    /// (GetKillCreditCreatures). A prison click starts the event on whichever prisoner the script binds (12848's
    /// prison 191577 holds 29567 while the Horde line names only 29565), and that prisoner credits the objective.
    void AddScriptedEventActorEntries(BotGuideStep const& row, std::vector<uint32>& out)
    {
        auto add = [&out](uint32 entry)
        {
            if (entry && std::find(out.begin(), out.end(), entry) == out.end())
                out.push_back(entry);
        };
        for (uint32 entry : row.NpcEntries())
            add(entry);
        if (!row.QuestId || row.ObjectiveIndex < 0)
            return;
        Quest const* quest = sObjectMgr->GetQuestTemplate(row.QuestId);
        if (!quest)
            return;
        QuestObjective const* objective = GetGuideQuestObjective(quest, row.ObjectiveIndex);
        if (!objective || objective->Type != QUEST_OBJECTIVE_MONSTER || objective->ObjectID <= 0)
            return;
        for (uint32 entry : GetKillCreditCreatures(uint32(objective->ObjectID)))
            add(entry);
    }
}

void BotQuestMgr::ScriptedEventActors(Player* bot, State const& state, BotGuideStep const& step, bool& attackable, Player*& otherOwner, uint32* alive) const
{
    attackable = false;
    otherOwner = nullptr;
    if (alive)
        *alive = 0;
    // The step's kill targets: this row's, or its step's kill rows' (a talk row's npc is the speaker).
    // Each kill row's every id and the creatures crediting its MONSTER objective.
    std::vector<uint32> entries;
    if (state.Route)
        for (BotGuideStep const& row : state.Route->Steps)
            if (row.Order == step.Order && (row.Action == BotGuideAction::Kill || row.Action == BotGuideAction::Mob))
                AddScriptedEventActorEntries(row, entries);
    if (entries.empty() && (step.Action == BotGuideAction::Kill || step.Action == BotGuideAction::Mob))
        AddScriptedEventActorEntries(step, entries);
    std::list<Creature*> actors;
    for (uint32 entry : entries)
        bot->GetCreatureListWithEntryInGrid(actors, entry, SCRIPTED_EVENT_ACTOR_RANGE);
    uint32 living = 0;
    for (Creature* c : actors)
    {
        if (!c->IsAlive())
            continue;
        ++living;
        Unit* victim = c->GetVictim();
        if (victim == bot || (bot->IsValidAttackTarget(c) && !c->IsImmuneToPC()))
            attackable = true;
        if (victim && victim != bot && victim->GetTypeId() == TYPEID_PLAYER)
            otherOwner = victim->ToPlayer();
    }
    if (alive)
        *alive = living;

    // The event's talk phase. An areatrigger event's actors stand there immune whether or not
    // it runs (Westfall's trigger NPC summons its Thugs on spawn and on every reset, before any invoker), so
    // a living actor says nothing; another player with the quest incomplete standing inside the trigger
    // is the one the trigger fired for - the script takes the first player in and ignores the rest.
    if (!otherOwner && living && !attackable && step.EventTrigger == BotGuideEventTrigger::AreaTrigger)
        if (AreaTriggerEntry const* at = sAreaTriggerStore.LookupEntry(step.EventTriggerId))
        {
            std::list<Player*> players;
            bot->GetPlayerListInGrid(players, SCRIPTED_EVENT_ACTOR_RANGE);
            for (Player* player : players)
                if (player != bot && player->IsAlive() && player->IsInAreaTrigger(at)
                    && player->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE)
                {
                    otherOwner = player;
                    break;
                }
        }
}

std::vector<uint32> BotQuestMgr::ScriptedEventActorEntries(Player* bot, State const& state, BotGuideStep const* step) const
{
    // The act phase of this step's event only - its actors are then fought even in another
    // player's fight (the script credits every tapper); every other creature keeps Fightable's rule.
    std::vector<uint32> entries;
    if (!bot || !step || !step->HasScriptedEvent() || state.EventStep != step->Order
        || state.EventQuest != step->QuestId || state.EventPhase != 2 || !state.Route)
        return entries;
    for (BotGuideStep const& row : state.Route->Steps)
        if (row.Order == step->Order && (row.Action == BotGuideAction::Kill || row.Action == BotGuideAction::Mob))
            AddScriptedEventActorEntries(row, entries);
    if (entries.empty() && (step->Action == BotGuideAction::Kill || step->Action == BotGuideAction::Mob))
        AddScriptedEventActorEntries(*step, entries);
    return entries;
}

void BotQuestMgr::NoteScriptedEventEnd(Player* bot, State& state)
{
    // Every tick, before the fight/retreat and the satisfied-step skip can take it: the hold's end
    // signal is observed when it happens, not only when the step's own action runs (DoScriptedEvent).
    if (state.EventPhase != 1 || !state.Route || state.Step >= state.Route->Steps.size())
        return;
    BotGuideStep const& step = state.Route->Steps[state.Step];
    if (!step.HasScriptedEvent() || step.Order != state.EventStep || step.QuestId != state.EventQuest)
        return;

    if (bot->GetVehicle())
        state.EventSeated = true;
    char const* ended = nullptr;
    switch (step.EventEnd)
    {
        case BotGuideEventEnd::VehicleExit:
            if (state.EventSeated && !bot->GetVehicle())
                ended = "vehicle_exit";
            break;
        case BotGuideEventEnd::TargetsAttackable:
        {
            bool attackable = false;
            Player* other = nullptr;
            ScriptedEventActors(bot, state, step, attackable, other);
            if (attackable)
                ended = "targets_attackable";
            break;
        }
        default:
            break;
    }
    if (!ended && IsScriptedEventCredited(bot, step))
        ended = "credit";
    if (!ended && IsScriptedEventProgressed(bot, state, step))
        ended = "progress";
    if (!ended)
        return;
    GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "event_ended").Str("how", ended)
        .UInt("ms", getMSTimeDiff(state.EventStartMs, getMSTime())).Emit();
    NoteLocationEventDone(state, step);
    state.EventPhase = 2;
}

bool BotQuestMgr::IsScriptedEventCredited(Player* bot, BotGuideStep const& step) const
{
    if (bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return true;
    if (step.Bound && IsBoundStepDone(bot, step))
        return true;
    // The row's own objective (Zygor's 1-based `|q q/n`): a quest whose other objectives are still open
    // (46727: 337817 credits at the end of the conversation while 337818 waits for the click) has this row's event over.
    if (step.ObjectiveIndex >= 1)
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId))
            if (QuestObjective const* objective = GetGuideQuestObjective(quest, step.ObjectiveIndex))
                return IsGuideQuestObjectiveDone(bot, step.QuestId, *objective);
    return false;
}

int64 BotQuestMgr::ScriptedEventProgress(Player* bot, BotGuideStep const& step) const
{
    if (step.ObjectiveIndex < 1 || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return -1;
    Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
    QuestObjective const* objective = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    if (!objective)
        return -1;
    if (objective->StorageIndex < 0)
        return bot->IsQuestObjectiveComplete(step.QuestId, objective->ID) ? 1 : 0;
    return bot->GetQuestObjectiveData(*objective);
}

bool BotQuestMgr::IsScriptedEventProgressed(Player* bot, State const& state, BotGuideStep const& step) const
{
    if (state.EventProgressAtStart < 0)
        return false;
    return ScriptedEventProgress(bot, step) > state.EventProgressAtStart;
}

int32 BotQuestMgr::WalkIntoSpawnedAreaTrigger(Player* bot, State& state, BotGuideStep const& step, uint32 questId, std::string const& trigger)
{
    // The spawn (`world.areatrigger`) says where and on which map; the AreaTrigger object exists only while its
    // grid is loaded, so a bot still far away walks to the spawn's place until the object is there.
    ObjectGuid::LowType const spawnId = step.EventTriggerId;
    AreaTriggerSpawn const* spawn = sAreaTriggerDataStore->GetAreaTriggerSpawn(spawnId);
    if (!spawn || spawn->mapId != bot->GetMapId())
        return -1;
    AreaTrigger* at = bot->GetMap()->GetAreaTriggerBySpawnId(spawnId);
    // Inside: the set the trigger's own update keeps (AreaTrigger::HandleUnitEnterExit), the one its script's
    // OnUnitEnter fired from.
    if (at && at->GetInsideUnits().count(bot->GetGUID()))
        return 1;

    float const cx = at ? at->GetPositionX() : spawn->spawnPoint.GetPositionX();
    float const cy = at ? at->GetPositionY() : spawn->spawnPoint.GetPositionY();
    float const cz = at ? at->GetPositionZ() : spawn->spawnPoint.GetPositionZ();

    // The step's point is resolved on the floor the guide means (the war room, z 147); it is the walk target while
    // it lies within the trigger's reach, else the trigger's centre. Resolved once per step.
    if (state.SceneWalkStep != state.Step)
    {
        state.SceneWalkStep = state.Step;
        state.EventAtCentre = false;
        state.EventInsideWaitMs = 0;
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, state.SceneX, state.SceneY, state.SceneZ))
            state.EventAtCentre = true;
    }
    float const reach = at ? at->GetMaxSearchRadius() : SCRIPTED_EVENT_ACTOR_RANGE;
    if (!state.EventAtCentre && std::sqrt((state.SceneX - cx) * (state.SceneX - cx) + (state.SceneY - cy) * (state.SceneY - cy) + (state.SceneZ - cz) * (state.SceneZ - cz)) > reach)
        state.EventAtCentre = true;
    // At the step point and still outside: the centre instead.
    if (!state.EventAtCentre && at && bot->GetDistance(state.SceneX, state.SceneY, state.SceneZ) <= BOT_ARRIVE_RANGE)
    {
        state.EventAtCentre = true;
        BOT_QUEST_DIAG(bot, state, "scripted event " + trigger + ": at the step point but outside the areatrigger; walking to its centre");
    }
    float const x = state.EventAtCentre ? cx : state.SceneX;
    float const y = state.EventAtCentre ? cy : state.SceneY;
    float const z = state.EventAtCentre ? cz : state.SceneZ;

    if (!state.EventWalkLogged)
    {
        state.EventWalkLogged = true;
        GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "walking_to_scene").UInt("quest", questId)
            .Str("trigger", trigger).Real("yd", bot->GetDistance(x, y, z)).UInt("areatrigger", spawnId)
            .UInt("loaded", at ? 1 : 0).Real("x", x).Real("y", y).Real("z", z).Emit();
    }

    // At the centre and still outside (another phase, a condition the trigger checks): wait for the trigger's
    // update a little, then the step's own path runs.
    if (state.EventAtCentre && at && bot->GetDistance(cx, cy, cz) <= BOT_ARRIVE_RANGE)
    {
        uint32 const now = getMSTime();
        if (!state.EventInsideWaitMs)
            state.EventInsideWaitMs = now;
        else if (getMSTimeDiff(state.EventInsideWaitMs, now) >= SCRIPTED_EVENT_INSIDE_WAIT_MS)
        {
            BOT_QUEST_DIAG(bot, state, "scripted event " + trigger + ": at the areatrigger's centre for "
                + std::to_string(SCRIPTED_EVENT_INSIDE_WAIT_MS) + " ms and not inside it (phase or condition)");
            return -2;
        }
        if (bot->isMoving())
            bot->StopMoving();
        return 0;
    }
    WalkToTarget(bot, state, x, y, z);
    return 0;
}

bool BotQuestMgr::DoScriptedEvent(Player* bot, State& state, BotGuideStep const& step)
{
    uint32 const questId = step.QuestId;
    if (!questId || !step.HasScriptedEvent())
        return false;

    // One event per guide step (its step_order), shared by the rows of a bound group: the talk row that starts
    // it and the kill row that acts on it are the same event.
    if (state.EventStep != step.Order || state.EventQuest != questId)
    {
        state.EventStep = step.Order;
        state.EventQuest = questId;
        state.EventPhase = 0;
        state.EventStartMs = 0;
        state.EventProgressAtStart = -1;
        state.EventSends = 0;
        state.EventRearms = 0;
        state.EventResetWaitMs = 0;
        state.EventSeated = false;
        state.EventWalkLogged = false;
        state.EventAtCentre = false;
        state.EventInsideWaitMs = 0;
        state.SceneWalkStep = UINT32_MAX;
        state.SceneFocusStep = UINT32_MAX;
        // The same place's event already ran for this quest (an earlier step held through it or got its
        // credit; 46727's two objectives share at_spawn:55): no second hold - this step acts at once.
        if (IsLocationEventTrigger(step.EventTrigger) && state.EventDoneQuest == questId
            && state.EventDoneTrigger == uint8(step.EventTrigger) && state.EventDoneTriggerId == step.EventTriggerId)
        {
            state.EventPhase = 2;
            GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "already_ran").UInt("quest", questId)
                .Str("trigger", std::string(EventTriggerName(step.EventTrigger)) + ":" + std::to_string(step.EventTriggerId)).Emit();
        }
    }

    uint32 const now = getMSTime();
    // The step is credited (or the quest left the log): the event is over, whatever the phase.
    if (IsScriptedEventCredited(bot, step))
    {
        if (state.EventPhase == 1)
        {
            GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "credited")
                .UInt("ms", getMSTimeDiff(state.EventStartMs, now)).Emit();
            NoteLocationEventDone(state, step);
            state.EventPhase = 2;
        }
        return false;
    }
    std::string const trigger = std::string(EventTriggerName(step.EventTrigger)) + ":" + std::to_string(step.EventTriggerId);

    if (state.EventPhase == 2)
    {
        // The act phase, also of an event another player invoked (joined in its talk phase or its fight):
        // the bot waits beside the actors while they are immune, then fights them even in the invoker's fight
        // (ScriptedEventActorEntries -> the target layer's EventActors), so it is on their tap lists. The
        // script credits its invoker and every player on those tap lists or in the invoker's group within
        // range (zone_westfall.cpp ThugCredit), so this covers only a bot that got no credit (e.g. one out
        // of range). Once its
        // actors are back and immune again (the script reset, so it takes a new invoker) and
        // this bot is still uncredited and out of the fight, the event is this bot's to start. While
        // they are dead the script has not reset yet (Westfall: 60 s after the 4th death) and a
        // trigger sent then is ignored - the step's own wait for a respawn runs instead.
        if (step.EventEnd == BotGuideEventEnd::TargetsAttackable && !bot->IsInCombat()
            && state.EventRearms < SCRIPTED_EVENT_MAX_REARMS)
        {
            bool attackable = false;
            Player* other = nullptr;
            uint32 alive = 0;
            ScriptedEventActors(bot, state, step, attackable, other, &alive);
            if (alive && !attackable && !other)
            {
                ++state.EventRearms;
                GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "rearm").UInt("quest", questId)
                    .Str("trigger", trigger).UInt("rearm", state.EventRearms).UInt("of", SCRIPTED_EVENT_MAX_REARMS).Emit();
                state.EventPhase = 0;
                state.EventSends = 0;
                state.EventResetWaitMs = 0;
                state.EventWalkLogged = false;
                return true;
            }
        }
        return false;                               // the step's own action runs (the act phase)
    }

    // The step's named actors near the bot: attackable by it, or fighting it / another player.
    auto actorState = [&](bool& attackable, Player*& otherOwner) { ScriptedEventActors(bot, state, step, attackable, otherOwner); };

    if (state.EventPhase == 0)
    {
        // Lock: the event already runs for someone else (its actors fight another player, or - still in its talk
        // phase - another uncredited player stands in its areatrigger): join and tag them instead of sending the
        // trigger again (a second invoker is ignored by the script anyway).
        if (step.EventEnd == BotGuideEventEnd::TargetsAttackable)
        {
            bool attackable = false;
            Player* other = nullptr;
            actorState(attackable, other);
            if (other || attackable)
            {
                GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "joining_fight").UInt("quest", questId)
                    .Str("trigger", trigger).Str("other", other ? other->GetName() : std::string()).Emit();
                state.EventPhase = 2;
                return false;
            }
        }

        bool started = false;
        switch (step.EventTrigger)
        {
            case BotGuideEventTrigger::Use:
            {
                // A scene item used mid-fight does not seat the bot (a 26228 use in combat: no vehicle, and the
                // hold is lost before the retry): the fight comes first, the use after it.
                if (bot->IsInCombat())
                    return true;
                int32 const used =WalkAndUseSceneItem(bot, state, step, questId, step.EventTriggerId);
                if (used < 0)
                {
                    BOT_QUEST_DIAG(bot, state, "scripted event " + trigger + ": the item or the step point is missing");
                    state.EventPhase = 2;           // the step's own path reports what is missing
                    return false;
                }
                if (used == 0)
                    return true;
                started = true;
                break;
            }
            case BotGuideEventTrigger::AtSpawn:
            {
                int32 const inside = WalkIntoSpawnedAreaTrigger(bot, state, step, questId, trigger);
                if (inside == -1)
                {
                    BOT_QUEST_DIAG(bot, state, "scripted event " + trigger + ": no such areatrigger on this map");
                    state.EventPhase = 2;
                    return false;
                }
                if (inside < 0)
                {
                    state.EventPhase = 2;           // the step's own path runs (WalkIntoSpawnedAreaTrigger said why)
                    return false;
                }
                if (inside == 0)
                    return true;
                if (HoldForLanding(bot, state))
                    return true;    // no dismount in the air: wait for the landing
                if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
                    BotTravelMgr::Dismount(bot);
                if (bot->isMoving())
                    bot->StopMoving();
                // Inside: the trigger's own update ran its script's OnUnitEnter on the entry; the event runs from there.
                started = true;
                break;
            }
            case BotGuideEventTrigger::AreaTrigger:
            {
                AreaTriggerEntry const* at = sAreaTriggerStore.LookupEntry(step.EventTriggerId);
                if (!at || uint32(at->ContinentID) != bot->GetMapId())
                {
                    BOT_QUEST_DIAG(bot, state, "scripted event " + trigger + ": no such areatrigger on this map");
                    state.EventPhase = 2;
                    return false;
                }
                if (!bot->IsInAreaTrigger(at))
                {
                    if (!state.EventWalkLogged)
                    {
                        state.EventWalkLogged = true;
                        GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "walking_to_scene").UInt("quest", questId)
                            .Real("yd", bot->GetDistance(at->Pos.X, at->Pos.Y, at->Pos.Z)).UInt("areatrigger", step.EventTriggerId)
                            .Real("x", at->Pos.X).Real("y", at->Pos.Y).Real("z", at->Pos.Z).Emit();
                    }
                    WalkToTarget(bot, state, at->Pos.X, at->Pos.Y, at->Pos.Z);
                    return true;
                }
                if (HoldForLanding(bot, state))
                    return true;    // no dismount in the air: wait for the landing
                if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
                    BotTravelMgr::Dismount(bot);
                if (bot->isMoving())
                    bot->StopMoving();
                // Inside the trigger and none of the event's actors alive: another player's run of it is over and
                // the script has not reset yet (Westfall: 60 s after the 4th death, and until then it ignores a
                // new invoker). Stay inside and wait for them up to SCRIPTED_EVENT_RESET_WAIT_MS: the bot sends nothing,
                // the script's respawn starts the scene for a player already inside (actors the trigger itself
                // summons are never there before it).
                if (step.EventEnd == BotGuideEventEnd::TargetsAttackable && step.EventHoldMs)
                {
                    bool attackable = false;
                    Player* other = nullptr;
                    uint32 alive = 0;
                    ScriptedEventActors(bot, state, step, attackable, other, &alive);
                    uint32 const waitMs = SCRIPTED_EVENT_RESET_WAIT_MS;
                    if (!alive && (!state.EventResetWaitMs || getMSTimeDiff(state.EventResetWaitMs, now) < waitMs))
                    {
                        if (!state.EventResetWaitMs)
                        {
                            state.EventResetWaitMs = now;
                            GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "holding").UInt("quest", questId)
                                .Str("trigger", trigger).Str("why", "no_actor_alive").UInt("wait_ms", waitMs).Emit();
                        }
                        RefreshStepBudget(state, now);
                        return true;
                    }
                }
                // Inside the trigger: the client stand-in (BotMgr::ReportAreaTriggers) sent the packet on entry,
                // as a client does; the event runs from there.
                started = true;
                break;
            }
            case BotGuideEventTrigger::Talk:
            case BotGuideEventTrigger::Click:
            {
                // The step's own talk / click path does the interaction: the hold starts once the bot is at the
                // target, and this tick still runs that path.
                // So that path has to be the one on the cursor. A start (a restart after a hold with no
                // end, a rearm) reached on another row of the bound group - the kill row the click's Advance moved
                // to - puts the cursor back on the group's talk / click row first; holding from the kill row
                // counted a send that never talked or clicked.
                BotGuideAction const sender = step.EventTrigger == BotGuideEventTrigger::Talk ? BotGuideAction::Talk : BotGuideAction::Click;
                if (step.Action != sender && step.Bound && state.Route)
                {
                    uint32 first = 0, end = 0;
                    BoundGroupRange(state, state.Step, first, end);
                    for (uint32 row = first; row < end; ++row)
                        if (state.Route->Steps[row].Action == sender && BoundRowApplies(bot, state.Route->Steps[row]))
                        {
                            uint32 const from = state.Step;
                            for (uint32 n = end - first; n && state.Step != row; --n)
                                NextBoundRow(bot, state);
                            if (state.Step == row)
                            {
                                GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "to_sender").UInt("quest", questId)
                                    .Str("trigger", trigger).UInt("from_step", from).UInt("to_step", row).Emit();
                                return true;    // the next tick starts the event from the row that sends it
                            }
                            break;
                        }
                }
                // A click's trigger is the object the click row uses (DoClick's own pick: its entries or
                // same-named ones, a ready one before one an earlier click left used), not only the pinned entry.
                WorldObject* target = nullptr;
                if (step.EventTrigger == BotGuideEventTrigger::Talk)
                    target = bot->FindNearestCreature(step.EventTriggerId, INTERACTION_DISTANCE);
                else
                {
                    std::vector<uint32> entries = { step.EventTriggerId };
                    if (step.Action == BotGuideAction::Click)
                        for (uint32 entry : step.GameObjectEntries())
                            if (std::find(entries.begin(), entries.end(), entry) == entries.end())
                                entries.push_back(entry);
                    // In the reach the click row acts from: the core's interaction box, and for a chest the
                    // loot path's own range (LootQuestGameObject walks closer first, which a hold would stop).
                    if (GameObject* go = PickClickObject(bot, entries); go && go->IsWithinDistInMap(bot)
                        && (go->GetGoType() != GAMEOBJECT_TYPE_CHEST || bot->GetDistance(go) <= BOT_INTERACT_RANGE))
                        target = go;
                }
                if (!target)
                    return false;
                state.EventPhase = 1;
                state.EventStartMs = now;
                state.EventProgressAtStart = ScriptedEventProgress(bot, step);
                ++state.EventSends;
                GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "started").UInt("quest", questId)
                    .Str("trigger", trigger).UInt("object", target->GetEntry()).UInt("object_guid", target->GetGUID().GetCounter())
                    .UInt("hold_ms", step.EventHoldMs).Str("hold_src", step.EventHoldSrc.empty() ? "none" : step.EventHoldSrc)
                    .Str("end", EventEndName(step.EventEnd)).Emit();
                return false;
            }
            default:
                return false;
        }

        if (started)
        {
            state.EventPhase = 1;
            state.EventStartMs = now;
            state.EventProgressAtStart = ScriptedEventProgress(bot, step);
            state.EventSeated = false;
            ++state.EventSends;
            RefreshStepBudget(state, now);
            GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "started").UInt("quest", questId)
                .Str("trigger", trigger).UInt("hold_ms", step.EventHoldMs).Str("hold_src", step.EventHoldSrc.empty() ? "none" : step.EventHoldSrc)
                .Str("end", EventEndName(step.EventEnd)).Emit();
        }
        return true;
    }

    // The hold: stay at the point, pull nothing, attack nothing the scene keeps immune.
    uint32 const elapsed = getMSTimeDiff(state.EventStartMs, now);
    if (bot->GetVehicle())
        state.EventSeated = true;

    char const* ended = nullptr;
    switch (step.EventEnd)
    {
        case BotGuideEventEnd::VehicleExit:
            if (state.EventSeated && !bot->GetVehicle())
                ended = "vehicle_exit";
            break;
        case BotGuideEventEnd::TargetsAttackable:
        {
            bool attackable = false;
            Player* other = nullptr;
            actorState(attackable, other);
            if (attackable)
                ended = "targets_attackable";
            break;
        }
        default:
            break;
    }
    if (!ended && IsScriptedEventProgressed(bot, state, step))
        ended = "progress";

    uint32 const capMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Questing.SceneHoldSeconds", 120))) * IN_MILLISECONDS;
    uint32 const limitMs = step.EventHoldMs ? step.EventHoldMs + ScriptedEventMarginMs(step.EventHoldMs) : capMs;
    bool const busy = bot->GetVehicle() || bot->HasUnitState(UNIT_STATE_CASTING);
    if (!ended && elapsed >= limitMs && !busy)
    {
        // A known hold with no signal of its own (`credit`) is simply over: act.
        if (step.EventEnd == BotGuideEventEnd::Credit && step.EventHoldMs)
            ended = "hold";
        else if (state.EventSends < 2)
        {
            GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "restarted").UInt("quest", questId)
                .Str("trigger", trigger).Str("why", "no_end").Str("end", EventEndName(step.EventEnd)).UInt("ms", elapsed).Emit();
            state.EventPhase = 0;
            state.EventWalkLogged = false;
            return true;
        }
        else
        {
            GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "gave_up").UInt("quest", questId)
                .Str("trigger", trigger).Str("why", "no_end").Str("end", EventEndName(step.EventEnd)).UInt("ms", elapsed)
                .UInt("triggers", state.EventSends).Emit();
            FailStep(bot, state, questId, STOP_SCRIPTED_EVENT_TIMEOUT, "scripted event " + trigger + " sent "
                + std::to_string(state.EventSends) + " times, no " + EventEndName(step.EventEnd) + " within "
                + std::to_string(limitMs) + " ms");
            return true;
        }
    }
    // Still seated past the hold: the scene owns the bot until the cap on top of the hold.
    if (!ended && busy && elapsed >= limitMs + capMs)
    {
        FailStep(bot, state, questId, STOP_SCRIPTED_EVENT_TIMEOUT, "scripted event " + trigger + " still running after "
            + std::to_string(elapsed) + " ms");
        return true;
    }

    if (ended)
    {
        GuideEv("interact", "use", bot, state).Str("kind", "scripted").Str("result", "event_ended").Str("how", ended).UInt("ms", elapsed).Emit();
        NoteLocationEventDone(state, step);
        state.EventPhase = 2;
        return false;                               // this tick already acts on the step
    }

    if (bot->isMoving() && !bot->GetVehicle())
        bot->StopMoving();
    if (Unit* victim = bot->GetVictim())
        if (!bot->IsValidAttackTarget(victim))
            bot->AttackStop();
    RefreshStepBudget(state, now);
    return true;
}

bool BotQuestMgr::UseStepPointGameObject(Player* bot, State& state, BotGuideStep const& step, uint32 questId)
{
    // A use already made: wait for the cast (and the teleport it may start) to
    // land the credit, then move on.
    if (state.GoUseBefore >= 0)
    {
        if (bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE || GetQuestObjectiveTotal(bot, questId) > state.GoUseBefore)
        {
            InteractEv("use", bot, state, state.GoUseEntry, ObjectGuid::Empty, questId, "credited").UInt("gameobject", state.GoUseEntry).Emit();
            Advance(bot, state);
            return true;
        }
        if (bot->HasUnitState(UNIT_STATE_CASTING) || bot->IsBeingTeleported() || getMSTimeDiff(state.GoUseMs, getMSTime()) < 10 * IN_MILLISECONDS)
            return true;
        BOT_QUEST_DIAG(bot, state, "gameobject " + std::to_string(state.GoUseEntry) + " credited nothing for quest "
            + std::to_string(questId));
        return false;
    }

    if (step.GameObjectId || !step.HasCoordinate() || state.ObjectiveCreditStalled || bot->HasUnitState(UNIT_STATE_CASTING))
        return false;
    if (GetSpawnlessMonsterObjectives(bot, questId).empty())
        return false;

    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
        return false;

    constexpr float USE_OBJECT_RANGE = 15.0f;
    // Walk to the height of the object standing at the point, not to whatever floor the
    // top-down probe found there.
    if (GameObject* pointObject = FindObjectiveGameObject2d(bot, x, y, USE_OBJECT_RANGE))
        if (std::fabs(pointObject->GetPositionZ() - z) > 10.0f)
            z = pointObject->GetPositionZ();

    if (bot->GetExactDist2d(x, y) > USE_OBJECT_RANGE)
    {
        WalkToTarget(bot, state, x, y, z);
        return true;
    }

    GameObject* go = FindObjectiveGameObject(bot, x, y, bot->GetPositionZ(), USE_OBJECT_RANGE);
    if (!go)
        go = FindObjectiveGameObject2d(bot, x, y, USE_OBJECT_RANGE);
    if (!go)
    {
        BOT_QUEST_DIAG(bot, state, "no scripted gameobject within " + std::to_string(uint32(USE_OBJECT_RANGE))
            + " yd of the use point for quest " + std::to_string(questId));
        return false;
    }

    if (!go->IsWithinDistInMap(bot, INTERACTION_DISTANCE - 1.0f))
    {
        BOT_QUEST_DIAG(bot, state, "walking to gameobject '" + go->GetName() + "' (entry " + std::to_string(go->GetEntry())
            + ") to use it for quest " + std::to_string(questId));
        WalkToTarget(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        return true;
    }

    state.GoUseBefore = GetQuestObjectiveTotal(bot, questId);
    state.GoUseEntry = go->GetEntry();
    state.GoUseMs = getMSTime();
    InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), questId, "used").UInt("gameobject", go->GetEntry()).Emit();
    go->Use(bot);
    BotReportGameObjectUse(bot, go);
    SelectGameObjectGossipOption(bot, go, step.GossipOptionId, questId, step.GossipOptionText);
    return true;
}

namespace
{
    /// A fishing cast: a spell that summons a fishing bobber (a FISHINGNODE gameobject), or an active ability of the
    /// Fishing skill line or one of its expansion child lines (the cast whose script picks the bobber spell).
    bool IsFishingCast(SpellInfo const* spell)
    {
        if (!spell || spell->IsPassive())
            return false;
        for (SpellEffectInfo const& effect : spell->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_SUMMON_OBJECT_WILD))
                if (GameObjectTemplate const* go = sObjectMgr->GetGameObjectTemplate(uint32(effect.MiscValue)))
                    if (go->type == GAMEOBJECT_TYPE_FISHINGNODE)
                        return true;
        SkillLineAbilityMapBounds const bounds = sSpellMgr->GetSkillLineAbilityMapBounds(spell->Id);
        for (auto itr = bounds.first; itr != bounds.second; ++itr)
        {
            SkillLineEntry const* line = sSkillLineStore.LookupEntry(itr->second->SkillLine);
            if (line && (line->ID == SKILL_FISHING || line->ParentSkillLineID == SKILL_FISHING))
                return true;
        }
        return false;
    }

    /// The fishing cast's reach: the bobber lands 12-15 yd ahead within 17.5 degrees of the caster's facing
    /// (TARGET_DEST_CASTER_FISHING), on liquid at least 0.75 yd deep. Every sampled landing point of a bearing
    /// from (x, y, z) must pass the core's own test for the bearing to count.
    constexpr float FISH_MIN_RANGE = 12.0f;
    constexpr float FISH_MAX_RANGE = 15.0f;
    constexpr float FISH_SPREAD = float(M_PI) * 17.5f / 180.0f;

    bool FishableAt(Player* bot, float x, float y, float fromZ)
    {
        Map* map = bot->GetMap();
        float const ground = map->GetHeight(bot->GetPhaseShift(), x, y, fromZ + 2.0f, true, 60.0f);
        if (ground <= INVALID_HEIGHT)
            return false;
        LiquidData liquid;
        if (!map->GetLiquidStatus(bot->GetPhaseShift(), x, y, ground + 0.1f, {}, &liquid, bot->GetCollisionHeight()))
            return false;
        return liquid.level > ground + 0.75f && liquid.level <= fromZ + 2.0f;
    }

    bool FishableBearing(Player* bot, float x, float y, float z, float angle)
    {
        for (float const offset : { -FISH_SPREAD, 0.0f, FISH_SPREAD })
            for (float const distance : { FISH_MIN_RANGE, (FISH_MIN_RANGE + FISH_MAX_RANGE) / 2.0f, FISH_MAX_RANGE })
            {
                float const a = angle + offset;
                if (!FishableAt(bot, x + distance * std::cos(a), y + distance * std::sin(a), z))
                    return false;
            }
        return true;
    }

    /// A bearing from (x, y, z) whose whole landing fan is fishable water, the first of 36 tried from \a preferred.
    bool FindFishingBearing(Player* bot, float x, float y, float z, float preferred, float& angle)
    {
        constexpr uint32 BEARINGS = 36;
        for (uint32 i = 0; i < BEARINGS; ++i)
        {
            // preferred, then alternating either side of it
            float const step = float(2 * M_PI) / BEARINGS * float((i + 1) / 2) * (i % 2 ? 1.0f : -1.0f);
            float const a = Position::NormalizeOrientation(preferred + step);
            if (FishableBearing(bot, x, y, z, a))
            {
                angle = a;
                return true;
            }
        }
        return false;
    }

    /// The bot's own bobber near it, the one not already used.
    GameObject* FindOwnBobber(Player* bot, std::set<ObjectGuid> const& used)
    {
        std::list<GameObject*> objects;
        bot->GetGameObjectListWithEntryInGrid(objects, 0, FISH_MAX_RANGE + 10.0f);
        for (GameObject* go : objects)
            if (go->GetGoType() == GAMEOBJECT_TYPE_FISHINGNODE && go->GetOwnerGUID() == bot->GetGUID() && go->IsInWorld()
                && go->getLootState() != GO_JUST_DEACTIVATED && !used.contains(go->GetGUID()))
                return go;
        return nullptr;
    }
}

/// A `cast` step's fishing channel whose bobber has splashed: the bobber is used and the catch looted now
/// (FishStepSpell), while the channel still runs. True when it acted.
bool BotQuestMgr::UseSplashedBobber(Player* bot, State& state, BotGuideStep const& step)
{
    if (step.Action != BotGuideAction::Cast || !step.SpellId || !bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL)
        || state.FishKey != state.EvStepOpenMs)
        return false;
    SpellInfo const* fishing = sSpellMgr->GetSpellInfo(step.SpellId, DIFFICULTY_NONE);
    if (!fishing || !IsFishingCast(fishing))
        return false;
    GameObject* bobber = FindOwnBobber(bot, state.FishUsedBobbers);
    if (!bobber || bobber->getLootState() != GO_READY)
        return false;
    uint32 const questId = ResolveUseStepQuest(bot, step.QuestId ? step.QuestId : state.CurrentQuest, 0);
    std::string failure;
    bool castError = false;
    return FishStepSpell(bot, state, step, questId, fishing, failure, castError);
}

/// A `cast` step whose spell is a fishing cast fishes until the step's objective is full, as a player does: stand
/// on dry ground with open water 12-15 yd ahead (searched around the step's point when the bot's own spot has
/// none), face it, cast, wait for the bobber's splash (its loot state turns GO_READY), use the bobber
/// (CMSG_GAME_OBJ_USE) and loot the catch, then cast again. Each cast holds the step's budget; FISH_MAX_DRY_CASTS
/// casts in a row with no rise of the objective fail the step.
bool BotQuestMgr::FishStepSpell(Player* bot, State& state, BotGuideStep const& step, uint32 questId, SpellInfo const* fishingCast,
    std::string& failure, bool& castError)
{
    constexpr uint32 FISH_MAX_DRY_CASTS = 12;
    constexpr uint32 FISH_MAX_WALKS = 3;
    constexpr float FISH_SPOT_SEARCH_RADIUS = 40.0f;

    if (state.FishKey != state.EvStepOpenMs || !state.FishKey)
    {
        state.FishKey = state.EvStepOpenMs ? state.EvStepOpenMs : 1;
        state.FishSpotSet = false;
        state.FishCasts = 0;
        state.FishCastsSinceCredit = 0;
        state.FishCount = -1;
        state.FishWalks = 0;
        state.FishUsedBobbers.clear();
    }

    Quest const* quest = questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
    QuestObjective const* objective = quest && step.ObjectiveIndex >= 1 ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    bool const questOpen = questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE;
    int32 const count = objective ? bot->GetQuestObjectiveData(*objective) : (questOpen ? int32(GetQuestObjectiveTotal(bot, questId)) : 0);
    bool const full = !questOpen || (objective && count >= objective->Amount);
    if (state.FishCount < 0)
        state.FishCount = count;
    else if (count > state.FishCount)
    {
        state.FishCount = count;
        state.FishCastsSinceCredit = 0;
    }

    GameObject* bobber = FindOwnBobber(bot, state.FishUsedBobbers);
    if (full)
    {
        if (bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
            bot->InterruptSpell(CURRENT_CHANNELED_SPELL);
        InteractEv("cast", bot, state, fishingCast->Id, ObjectGuid::Empty, questId, "credited")
            .UInt("spell", fishingCast->Id).UInt("casts", state.FishCasts).Int("count", count).Emit();
        Advance(bot, state);
        return true;
    }

    // The bobber splashed: the client's click on it, then the catch's loot.
    if (bobber && bobber->getLootState() == GO_READY)
    {
        state.FishUsedBobbers.insert(bobber->GetGUID());
        uint32 const wantedItem = objective && objective->Type == QUEST_OBJECTIVE_ITEM ? uint32(objective->ObjectID) : 0;
        int32 const itemsBefore = wantedItem ? bot->GetQuestObjectiveData(*objective) : 0;
        std::string why;
        bool const looted = sBotLootMgr->LootGameObject(bot, bobber, &why);
        if (looted)
            BotEvent("Items", "loot", "looted").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("from", "fishing")
                .UInt("entry", bobber->GetEntry()).UInt("guid", bobber->GetGUID().GetCounter()).Str("name", bobber->GetName())
                .UInt("quest", questId)
                .UInt("item", wantedItem && bot->GetQuestObjectiveData(*objective) > itemsBefore ? wantedItem : 0)
                .Str("via", "loot_view").Emit();
        InteractEv("use", bot, state, bobber->GetEntry(), bobber->GetGUID(), questId, looted ? "looted" : "loot_failed")
            .UInt("gameobject", bobber->GetEntry()).Str("why", why).UInt("cast", state.FishCasts).Emit();
        BOT_QUEST_DIAG(bot, state, "used the fishing bobber: " + std::string(looted ? "looted" : "nothing looted") + (why.empty() ? "" : " (" + why + ")"));
        if (bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
            bot->InterruptSpell(CURRENT_CHANNELED_SPELL);
        RefreshStepBudget(state, getMSTime());
        return true;
    }
    // A cast in flight: the channel holds the bobber until it splashes or the fish escapes.
    if (bobber || bot->HasUnitState(UNIT_STATE_CASTING) || bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
        return true;

    if (state.FishCastsSinceCredit >= FISH_MAX_DRY_CASTS)
    {
        failure = "fishing: " + std::to_string(state.FishCastsSinceCredit) + " casts without a catch for objective "
            + std::to_string(objective ? objective->ID : 0) + " (" + std::to_string(count) + " so far)";
        BOT_QUEST_DIAG(bot, state, failure);
        castError = true;
        return false;
    }

    // The standing spot: the bot's own place when open water lies in reach of it, else the nearest dry point
    // around the step's point that has some.
    if (!state.FishSpotSet)
    {
        float angle = 0.0f;
        float px = bot->GetPositionX(), py = bot->GetPositionY(), pz = bot->GetPositionZ();
        if (step.HasCoordinate())
        {
            float x = 0.0f, y = 0.0f, z = 0.0f;
            if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
            {
                px = x;
                py = y;
                pz = z;
            }
        }
        bool found = !bot->IsInWater() && FindFishingBearing(bot, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(),
            bot->GetAbsoluteAngle(px, py), angle);
        if (found)
        {
            state.FishX = bot->GetPositionX();
            state.FishY = bot->GetPositionY();
            state.FishZ = bot->GetPositionZ();
        }
        Map* map = bot->GetMap();
        for (float radius = 0.0f; !found && radius <= FISH_SPOT_SEARCH_RADIUS; radius += 4.0f)
        {
            uint32 const points = radius > 0.0f ? uint32(radius * 2.0f) : 1;
            float bestDist = std::numeric_limits<float>::max();
            for (uint32 i = 0; i < points; ++i)
            {
                float const a = float(2 * M_PI) * float(i) / float(points);
                float const cx = px + radius * std::cos(a);
                float const cy = py + radius * std::sin(a);
                float const cz = map->GetHeight(bot->GetPhaseShift(), cx, cy, pz + 5.0f, true, 30.0f);
                if (cz <= INVALID_HEIGHT || std::fabs(cz - pz) > 15.0f)
                    continue;
                LiquidData liquid;
                if (map->GetLiquidStatus(bot->GetPhaseShift(), cx, cy, cz + 0.1f, {}, &liquid, bot->GetCollisionHeight())
                    && liquid.level > cz + 0.5f)
                    continue;   // a standing spot is dry ground, not the water itself
                float candidate = 0.0f;
                if (!FindFishingBearing(bot, cx, cy, cz, std::atan2(cy - py, cx - px), candidate))
                    continue;
                float const dist = bot->GetExactDist2d(cx, cy);
                if (dist < bestDist)
                {
                    bestDist = dist;
                    angle = candidate;
                    state.FishX = cx;
                    state.FishY = cy;
                    state.FishZ = cz;
                    found = true;
                }
            }
        }
        if (!found)
        {
            failure = "fishing: no dry spot within " + std::to_string(uint32(FISH_SPOT_SEARCH_RADIUS))
                + " yd of the step's point with open water 12-15 yd ahead";
            BOT_QUEST_DIAG(bot, state, failure);
            castError = true;
            return false;
        }
        state.FishAngle = angle;
        state.FishSpotSet = true;
        BOT_QUEST_DIAG(bot, state, Trinity::StringFormat("fishing spot ({:.1f}, {:.1f}, {:.1f}) facing {:.2f}",
            state.FishX, state.FishY, state.FishZ, state.FishAngle));
    }

    if (bot->GetExactDist2d(state.FishX, state.FishY) > 3.0f)
    {
        if (bot->isMoving() && !bot->movespline->Finalized())
            return true;
        if (state.FishWalks >= FISH_MAX_WALKS)
        {
            failure = Trinity::StringFormat("fishing: the bot did not reach its fishing spot ({:.1f}, {:.1f}, {:.1f}); {:.1f} yd away",
                state.FishX, state.FishY, state.FishZ, bot->GetExactDist2d(state.FishX, state.FishY));
            BOT_QUEST_DIAG(bot, state, failure);
            castError = true;
            return false;
        }
        ++state.FishWalks;
        BOT_QUEST_DIAG(bot, state, "walking to the fishing spot");
        WalkToTarget(bot, state, state.FishX, state.FishY, state.FishZ);
        return true;
    }
    state.FishWalks = 0;    // the walk budget is per trip to the spot
    if (bot->isMoving() || !bot->movespline->Finalized())
    {
        bot->StopMoving();
        return true;
    }
    if (HoldForLanding(bot, state))
        return true;
    if ((bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED)) && !fishingCast->HasAttribute(SPELL_ATTR0_ALLOW_WHILE_MOUNTED))
        BotTravelMgr::Dismount(bot);
    if (!bot->GetSpellHistory()->IsReady(fishingCast) || bot->GetSpellHistory()->HasGlobalCooldown(fishingCast))
        return true;

    // Face the water, then cast: the core lands the bobber along the caster's facing.
    if (std::fabs(Position::NormalizeOrientation(bot->GetOrientation() - state.FishAngle)) > 0.05f)
    {
        bot->SetFacingTo(state.FishAngle, true);
        bot->SetOrientation(state.FishAngle);
        return true;
    }

    SpellCastResult const result = bot->CastSpell(bot, fishingCast->Id);
    ++state.FishCasts;
    ++state.FishCastsSinceCredit;
    state.CastMs = getMSTime();
    RefreshStepBudget(state, state.CastMs);
    InteractEv("cast", bot, state, fishingCast->Id, ObjectGuid::Empty, questId, result == SPELL_CAST_OK ? "cast" : "cast_failed")
        .UInt("spell", fishingCast->Id).UInt("step_spell", step.SpellId).UInt("cast", state.FishCasts)
        .Int("cast_result", int32(result)).Int("count", count).Emit();
    if (result != SPELL_CAST_OK)
    {
        // The landing point missed the water (the fan's edge, a phase's liquid): look for the water again.
        state.FishSpotSet = false;
        BOT_QUEST_DIAG(bot, state, "fishing cast " + std::to_string(fishingCast->Id) + " failed: " + std::to_string(uint32(result)));
    }
    return true;
}

/// A `cast` step casts the spell it names. A spell that only opens a trade-skill window
/// (SPELL_EFFECT_TRADE_SKILL: Runeforging 53428) stands for using that window, which a bot has none of: it
/// casts one known ability of the same skill line instead - an item-enchant one (a rune) on the equipped
/// main-hand. A spell focus the cast needs (the Runeforge) is walked to first; with none, the step's point.
/// The step advances once the quest's objective total rises (or at once when no quest is open).
/// Returns true while the step is acting. False with \a failure set is a soft failure (spell not known, no
/// known item-enchant ability, no credit): the caller skips the step. \a castError is also set when
/// the core rejected the cast (a SpellCastResult error): the caller fails the step.
bool BotQuestMgr::CastStepSpell(Player* bot, State& state, BotGuideStep const& step, uint32 questId, std::string& failure, bool& castError)
{
    bool const questOpen = questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE;
    if (state.CastSpell)
    {
        bool const credited = !questOpen
            || (state.CastBefore >= 0 && GetQuestObjectiveTotal(bot, questId) > state.CastBefore);
        if (credited)
        {
            InteractEv("cast", bot, state, state.CastSpell, ObjectGuid::Empty, questId, "credited")
                .UInt("spell", state.CastSpell).Emit();
            state.CastBefore = -1;
            state.CastSpell = 0;
            Advance(bot, state);
            return true;
        }
        if (bot->HasUnitState(UNIT_STATE_CASTING) || bot->IsBeingTeleported()
            || getMSTimeDiff(state.CastMs, getMSTime()) < 10 * IN_MILLISECONDS)
            return true;
        failure = "spell " + std::to_string(state.CastSpell) + " credited nothing for quest "
            + std::to_string(questId);
        BOT_QUEST_DIAG(bot, state, failure);
        state.CastBefore = -1;
        state.CastSpell = 0;
        return false;
    }

    // A fishing cast runs its own loop, which waits out its channel and ends the step itself.
    if (SpellInfo const* fishing = sSpellMgr->GetSpellInfo(step.SpellId, DIFFICULTY_NONE);
        fishing && IsFishingCast(fishing) && bot->HasSpell(step.SpellId))
        return FishStepSpell(bot, state, step, questId, fishing, failure, castError);

    if (questId && !questOpen)
        return false;
    if (bot->HasUnitState(UNIT_STATE_CASTING))
        return true;

    SpellInfo const* stepSpell = sSpellMgr->GetSpellInfo(step.SpellId, DIFFICULTY_NONE);
    if (!stepSpell || !bot->HasSpell(step.SpellId))
    {
        failure = "cast step spell " + std::to_string(step.SpellId) + " is not known";
        BOT_QUEST_DIAG(bot, state, failure);
        return false;
    }

    uint32 castId = step.SpellId;
    Item* targetItem = nullptr;
    if (stepSpell->HasEffect(SPELL_EFFECT_TRADE_SKILL))
    {
        castId = 0;
        Item* weapon = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
        SkillLineAbilityMapBounds const bounds = sSpellMgr->GetSkillLineAbilityMapBounds(step.SpellId);
        for (auto itr = bounds.first; itr != bounds.second && !castId && weapon; ++itr)
            if (std::vector<SkillLineAbilityEntry const*> const* abilities = sDB2Manager.GetSkillLineAbilitiesBySkill(itr->second->SkillLine))
                for (SkillLineAbilityEntry const* ability : *abilities)
                {
                    if (uint32(ability->Spell) == step.SpellId || !bot->HasSpell(ability->Spell))
                        continue;
                    SpellInfo const* recipe = sSpellMgr->GetSpellInfo(ability->Spell, DIFFICULTY_NONE);
                    if (!recipe || !recipe->HasEffect(SPELL_EFFECT_ENCHANT_ITEM))
                        continue;
                    castId = ability->Spell;
                    targetItem = weapon;
                    break;
                }
        if (!castId)
        {
            failure = "trade skill spell " + std::to_string(step.SpellId)
                + " has no known item-enchant ability for the equipped main-hand";
            BOT_QUEST_DIAG(bot, state, failure);
            return false;
        }
    }

    SpellInfo const* castInfo = sSpellMgr->GetSpellInfo(castId, DIFFICULTY_NONE);
    if (uint32 const focus = castInfo->RequiresSpellFocus)
    {
        // The nearest spawned focus of that type: walk into its radius.
        constexpr float FOCUS_SEARCH_RANGE = 60.0f;
        std::list<GameObject*> objects;
        bot->GetGameObjectListWithEntryInGrid(objects, 0, FOCUS_SEARCH_RANGE);
        GameObject* nearest = nullptr;
        for (GameObject* go : objects)
            if (go->isSpawned() && go->GetGOInfo()->GetSpellFocusType() == focus
                && (!nearest || bot->GetExactDist(go) < bot->GetExactDist(nearest)))
                nearest = go;
        if (nearest)
        {
            float const radius = std::max(1.0f, float(nearest->GetGOInfo()->GetSpellFocusRadius()) - 1.0f);
            if (!nearest->IsWithinDist(bot, radius))
            {
                WalkToTarget(bot, state, nearest->GetPositionX(), nearest->GetPositionY(), nearest->GetPositionZ());
                return true;
            }
        }
        else if (step.HasCoordinate())
        {
            float x = 0.0f, y = 0.0f, z = 0.0f;
            if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetExactDist2d(x, y) > 5.0f)
            {
                WalkToTarget(bot, state, x, y, z);
                return true;
            }
        }
    }

    // The step opens on the travel's arrival, while the last leg's spline is still running: a cast now
    // fails SPELL_FAILED_MOVING. Stop, as a player stops before casting, and cast on the next tick.
    if (bot->isMoving() || !bot->movespline->Finalized())
    {
        bot->StopMoving();
        BOT_QUEST_DIAG(bot, state, "cast step spell " + std::to_string(castId) + " (step spell "
            + std::to_string(step.SpellId) + ") waits for the bot to stop moving");
        return true;
    }

    // A bot arriving on its travel mount: the core refuses a mounted cast (SPELL_FAILED_NOT_MOUNTED) of a
    // spell without SPELL_ATTR0_ALLOW_WHILE_MOUNTED. Dismount, as the quest-item paths do, before casting.
    if (HoldForLanding(bot, state))
        return true;    // no dismount in the air: wait for the landing
    if ((bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED)) && !castInfo->HasAttribute(SPELL_ATTR0_ALLOW_WHILE_MOUNTED))
        BotTravelMgr::Dismount(bot);

    // The spell's own cooldown or the global cooldown (a bound row recasting right after its skip, a
    // rotation cast just before the step) is a wait, not a cast error: a cast now fails
    // SPELL_FAILED_NOT_READY. Cast once it is ready; the step's watchdog bounds a long cooldown.
    if (!bot->GetSpellHistory()->IsReady(castInfo) || bot->GetSpellHistory()->HasGlobalCooldown(castInfo))
        return true;

    int32 const before = questOpen ? int32(GetQuestObjectiveTotal(bot, questId)) : -1;
    SpellCastResult const result = targetItem
        ? bot->CastSpell(CastSpellTargetArg(targetItem), castId)
        : bot->CastSpell(bot, castId);
    if (result != SPELL_CAST_OK)
    {
        failure = "cast step spell " + std::to_string(castId) + " (step spell "
            + std::to_string(step.SpellId) + ") failed: " + std::to_string(uint32(result));
        castError = true;
        BOT_QUEST_DIAG(bot, state, failure);
        return false;
    }
    state.CastBefore = before;
    state.CastSpell = castId;
    state.CastMs = getMSTime();
    InteractEv("cast", bot, state, castId, ObjectGuid::Empty, questId, "cast")
        .UInt("spell", castId).UInt("step_spell", step.SpellId).Emit();
    return true;
}

/// Count the core's refusals of a quest item used on its target; the step fails with
/// PROBLEM_ITEM_USE_REFUSED after SELF_BUFF_MAX_FAILS consecutive non-transient ones. Also count the landed
/// uses with no rise of the quest's objective total; the step fails with PROBLEM_ITEM_USE_NO_CREDIT after
/// ITEM_USE_MAX_LANDED_NO_CREDIT of them. Returns true when this call failed the step.
void BotQuestMgr::SyncItemUseStreak(State& state)
{
    if (state.ItemUseStep == state.Step && state.ItemUseKey == state.EvStepOpenMs)
        return;
    state.ItemUseStep = state.Step;
    state.ItemUseKey = state.EvStepOpenMs;
    state.ItemUseFails = 0;
    state.ItemUseLanded = 0;
    state.ItemUseTotal = 0;
    state.ItemUseSeeded.clear();
    state.ItemUseUnreachable.clear();
    ResetItemUseApproach(state);
}

std::set<ObjectGuid> const* BotQuestMgr::ItemUseSeededThisStep(State const& state)
{
    return state.ItemUseStep == state.Step && state.ItemUseKey == state.EvStepOpenMs ? &state.ItemUseSeeded : nullptr;
}

std::set<ObjectGuid> const* BotQuestMgr::ItemUseUnreachableThisStep(State const& state)
{
    return state.ItemUseStep == state.Step && state.ItemUseKey == state.EvStepOpenMs ? &state.ItemUseUnreachable : nullptr;
}

void BotQuestMgr::ResetItemUseApproach(State& state)
{
    state.ItemUseApproachTarget.Clear();
    state.ItemUseApproachSinceMs = 0;
    state.ItemUseApproachTickMs = 0;
    state.ItemUseApproachBest = 0.0f;
}

bool BotQuestMgr::ItemUseApproachStalled(Player* bot, State& state, Creature* target, uint32 questId)
{
    uint32 const now = getMSTime();
    float const distance = bot->GetExactDist(target);
    // Combat, a cast, or a gap where another action had the bot: the walk was not the bot's to make, so the watch
    // starts over from where it stands.
    bool const held = bot->IsInCombat() || bot->HasUnitState(UNIT_STATE_CASTING)
        || (state.ItemUseApproachTickMs && getMSTimeDiff(state.ItemUseApproachTickMs, now) > ITEM_USE_APPROACH_GAP_MS);
    state.ItemUseApproachTickMs = now;
    if (state.ItemUseApproachTarget != target->GetGUID() || held || distance < state.ItemUseApproachBest - 1.0f)
    {
        state.ItemUseApproachTarget = target->GetGUID();
        state.ItemUseApproachSinceMs = now;
        state.ItemUseApproachBest = distance;
        return false;
    }
    uint32 const stalledMs = getMSTimeDiff(state.ItemUseApproachSinceMs, now);
    if (stalledMs < ITEM_USE_APPROACH_STALL_MS)
        return false;

    state.ItemUseUnreachable.insert(target->GetGUID());
    InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "target_unreachable")
        .UInt("spawn", uint32(target->GetSpawnId())).Real("closest_yd", state.ItemUseApproachBest).Real("yd", distance)
        .UInt("ms", stalledMs).UInt("excluded", uint32(state.ItemUseUnreachable.size()))
        .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ())
        .Real("target_x", target->GetPositionX()).Real("target_y", target->GetPositionY()).Real("target_z", target->GetPositionZ())
        .Emit();
    ResetItemUseApproach(state);

    // The walk to it ends here. The step's own walk has no trip (a trip owns the bot and the step action does not run
    // under one); one still open is closed so its watchdog does not keep timing a walk nobody makes.
    if (state.Trip.Mode && !state.Trip.ForRoute)
    {
        CloseTripEvent(bot, state, "abandoned", "item-use target " + std::to_string(target->GetEntry()) + " gave up: no closer in "
            + std::to_string(stalledMs) + " ms");
        ClearTravelPlan(state);
    }
    // The quest walk's watchdog (WatchQuestWalk) starts over with the next target instead of carrying this walk's clock.
    state.HasMoveTarget = false;
    state.QuestWalkBest = 0.0f;
    state.QuestWalkGauge = BotWalkGauge();
    state.QuestWalkAwayLeg = false;
    state.QuestWalkAwaySinceMs = 0;
    state.QuestWalkEvWatch = 0;
    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
        bot->GetMotionMaster()->MoveIdle();
    if (bot->isMoving())
        bot->StopMoving();
    return true;
}

bool BotQuestMgr::NoteItemUseResult(Player* bot, State& state, uint32 questId, uint32 itemId, uint32 spellId, uint32 targetEntry, SpellCastResult result)
{
    SyncItemUseStreak(state);
    if (result == SPELL_CAST_OK)
    {
        ++state.ItemUseLandedCount;
        state.ItemUseLandedEntry = targetEntry;
        state.ItemUseFails = 0;
        int32 const total = GetQuestObjectiveTotal(bot, questId);
        if (state.ItemUseLanded == 0 || total > state.ItemUseTotal)
        {
            state.ItemUseTotal = total;     // a new streak starts at the total it saw
            state.ItemUseLanded = 1;
            return false;
        }
        if (++state.ItemUseLanded < ITEM_USE_MAX_LANDED_NO_CREDIT)
            return false;
        // The creature the item lands on credits the row's objective through its gossip hello: the row opens that
        // gossip from here on instead of giving up.
        if (state.Route && state.Step < state.Route->Steps.size()
            && GossipHelloCreditsStepObjective(targetEntry, state.Route->Steps[state.Step]))
        {
            state.ItemUseHelloStep = state.Step;
            state.ItemUseHelloKey = state.EvStepOpenMs;
            state.ItemUseLanded = 0;
            return false;
        }
        std::string const detail = "item " + std::to_string(itemId) + " (spell " + std::to_string(spellId) + ") on " + std::to_string(targetEntry)
            + " landed " + std::to_string(state.ItemUseLanded) + " time(s) in a row with no quest objective progress: objective total "
            + std::to_string(total);
        RecordProblem(bot, state, questId, PROBLEM_ITEM_USE_NO_CREDIT, detail);
        FailStep(bot, state, questId, PROBLEM_ITEM_USE_NO_CREDIT, detail);
        return true;
    }
    // A transient result (the item's cooldown, SPELL_FAILED_NOT_READY, between two landed uses) leaves the landed
    // streak alone; only a refusal the core holds to ends it.
    if (IsTransientItemUseResult(result))
        return false;
    state.ItemUseLanded = 0;
    if (++state.ItemUseFails < SELF_BUFF_MAX_FAILS)
        return false;
    std::string const detail = "item " + std::to_string(itemId) + " (spell " + std::to_string(spellId) + ") on " + std::to_string(targetEntry)
        + " refused by the core " + std::to_string(state.ItemUseFails) + " time(s) in a row: SpellCastResult " + std::to_string(uint32(result));
    RecordProblem(bot, state, questId, PROBLEM_ITEM_USE_REFUSED, detail);
    FailStep(bot, state, questId, PROBLEM_ITEM_USE_REFUSED, detail);
    return true;
}

bool BotQuestMgr::UseCreditItemOnQuestCreature(Player* bot, State& state, Quest const* quest, Item* item, uint32 spellId,
    SpellInfo const* spellInfo, std::vector<uint32> const& served, bool servedOpen)
{
    uint32 const questId = quest->GetQuestId();

    // The creatures the spell is for: its conditions, else the quest's other MONSTER objectives (the Ruby Spear's
    // proto-dragons credit "Slay 3 Proto-Dragons" 189618 through their KillCredit1).
    std::vector<uint32> entries = SpellConditionCreatureEntries(spellInfo);
    bool const byCondition = !entries.empty();
    bool otherOpen = false;
    for (QuestObjective const& objective : quest->GetObjectives())
    {
        if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0
            || std::find(served.begin(), served.end(), objective.ID) != served.end())
            continue;
        std::vector<uint32> const& crediting = GetKillCreditCreatures(uint32(objective.ObjectID));
        bool const listed = std::ranges::any_of(crediting, [&](uint32 entry)
            { return std::find(entries.begin(), entries.end(), entry) != entries.end(); });
        if (bot->GetQuestObjectiveData(objective) < objective.Amount && (listed || !byCondition))
            otherOpen = true;
        if (!byCondition)
        {
            entries.push_back(uint32(objective.ObjectID));
            entries.insert(entries.end(), crediting.begin(), crediting.end());
        }
    }
    if ((!servedOpen && !otherOpen) || entries.empty())
        return false;

    // The nearest creature the spell accepts as its explicit target (Spell::CheckExplicitTarget: hostile for an enemy
    // target), a grounded one before one in the air: a walk ends under a flyer. One this step's item already hit (the
    // spell's aura from this bot, or ItemUseSeeded) is the fight's while one of the quest's kill objectives is open.
    SyncItemUseStreak(state);
    Creature* target = nullptr;
    bool targetGrounded = false;
    float targetDistance = 0.0f;
    Creature* hit = nullptr;
    for (uint32 entry : entries)
    {
        std::list<Creature*> candidates;
        bot->GetCreatureListWithEntryInGrid(candidates, entry, BOT_QUEST_ITEM_SEARCH_RANGE);
        for (Creature* candidate : candidates)
        {
            if (!candidate->IsAlive() || !candidate->IsInWorld() || !bot->InSamePhase(candidate)
                || state.ItemUseUnreachable.count(candidate->GetGUID())
                || spellInfo->CheckExplicitTarget(bot, candidate) != SPELL_CAST_OK)
                continue;
            float const distance = bot->GetDistance(candidate);
            if (candidate->HasAura(spellId, bot->GetGUID()) || state.ItemUseSeeded.count(candidate->GetGUID()))
            {
                if ((candidate->IsInCombatWith(bot) || distance <= BOT_CREDIT_ITEM_FIGHT_REACH)
                    && (!hit || distance < bot->GetDistance(hit)))
                    hit = candidate;
                continue;
            }
            float const floor = candidate->GetMap()->GetHeight(candidate->GetPhaseShift(), candidate->GetPositionX(),
                candidate->GetPositionY(), candidate->GetPositionZ() + 0.5f, true, 400.0f);
            bool const grounded = floor > INVALID_HEIGHT ? candidate->GetPositionZ() - floor <= BOT_OBJECTIVE_AIRBORNE_HEIGHT
                                                         : !candidate->IsFlying();
            if (!target || (grounded && !targetGrounded) || (grounded == targetGrounded && distance < targetDistance))
            {
                target = candidate;
                targetGrounded = grounded;
                targetDistance = distance;
            }
        }
    }
    if (hit && otherOpen)
    {
        EngageObjectiveCreature(bot, state, hit, questId, 0, /*isKillObjective*/ true);
        return true;
    }
    if (!target)
        return false;

    // The item's cooldown: the creature is fought without it while a kill objective is open.
    bool const ready = bot->GetSpellHistory()->IsReady(spellInfo, item->GetEntry());
    if (!ready && otherOpen)
    {
        EngageObjectiveCreature(bot, state, target, questId, 0, /*isKillObjective*/ true);
        return true;
    }

    if (!IsInSpellReach(bot, target, spellInfo, BOT_QUEST_ITEM_RANGE) || !bot->IsWithinLOSInMap(target))
    {
        // No navmesh path to it (a ledge spawn): the next tick picks another one instead of a walk that never ends.
        if (state.ItemUseApproachTarget != target->GetGUID())
        {
            PathGenerator path(bot);
            path.CalculatePath(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), false);
            if (path.GetPathType() & PATHFIND_NOPATH)
            {
                state.ItemUseUnreachable.insert(target->GetGUID());
                InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "target_unreachable")
                    .UInt("spawn", uint32(target->GetSpawnId())).Str("why", "no_path").Real("yd", targetDistance)
                    .Real("target_x", target->GetPositionX()).Real("target_y", target->GetPositionY())
                    .Real("target_z", target->GetPositionZ()).Emit();
                return true;
            }
        }
        BOT_QUEST_DIAG(bot, state, "walking to " + target->GetName() + " (entry " + std::to_string(target->GetEntry())
            + ") to hit it with item " + std::to_string(item->GetEntry()) + ": its spell credits the caster on the hit",
            std::to_string(uint32(targetDistance)) + " yd away");
        if (ItemUseApproachStalled(bot, state, target, questId))
            return true;        // the next tick picks another one
        WalkToTarget(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        return true;
    }
    if (!ready)
        return true;            // the credit is open: the item's cooldown runs out first

    ResetItemUseApproach(state);
    state.LastItemUseMs = getMSTime();
    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
        bot->GetMotionMaster()->MoveIdle();
    bot->StopMoving();
    if (HoldForLanding(bot, state))
        return true;    // no dismount in the air: wait for the landing
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    BotAI::FaceForAction(bot, target);

    SpellCastTargets targets;
    targets.SetUnitTarget(target);
    SpellCastResult const result = CastItemUseSpellResult(bot, item, spellId, targets);
    InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "used").Str("kind", "quest_item")
        .UInt("item", item->GetEntry()).UInt("spell", spellId).UInt("cast_result", uint32(result))
        .Real("yd", bot->GetDistance(target)).Str("why", "credit_on_hit").Bool("credit_open", servedOpen).Emit();
    if (result == SPELL_CAST_OK)
        state.ItemUseSeeded.insert(target->GetGUID());
    NoteItemUseResult(bot, state, questId, item->GetEntry(), spellId, target->GetEntry(), result);
    return true;
}

bool BotQuestMgr::UseOverrideBarBeforeFight(Player* bot, State& state, Creature* target)
{
    if (!target || !target->IsAlive() || !state.Route || state.Step >= state.Route->Steps.size())
        return false;
    BotGuideStep const& step = state.Route->Steps[state.Step];
    if (step.Action != BotGuideAction::Use || !step.ItemId)
        return false;
    uint32 const questId = ResolveUseStepQuest(bot, step.QuestId ? step.QuestId : state.CurrentQuest, step.ItemId);
    Quest const* quest = questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE
        ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
    if (!quest)
        return false;
    Item* const item = FindUsableQuestItem(bot, step.ItemId);
    uint32 const spellId = GetItemOnUseSpell(item);
    if (!item || item->GetEntry() != step.ItemId || !spellId)
        return false;

    // The objectives of the group's rows that use this item (the cursor's row alone outside a bound group).
    std::vector<uint32> served;
    uint32 first = state.Step;
    uint32 end = state.Step + 1;
    if (step.Bound)
        BoundGroupRange(state, state.Step, first, end);
    for (uint32 i = first; i < end && i < state.Route->Steps.size(); ++i)
    {
        BotGuideStep const& row = state.Route->Steps[i];
        if (row.Action == BotGuideAction::Use && row.ItemId == step.ItemId && row.QuestId == questId && row.ObjectiveIndex >= 1)
            if (QuestObjective const* objective = GetGuideQuestObjective(quest, row.ObjectiveIndex))
                served.push_back(objective->ID);
    }
    if (served.empty())
        return false;
    return UseOverrideBarOnQuestCreature(bot, state, quest, item, spellId, served, target);
}

bool BotQuestMgr::UseOverrideBarOnQuestCreature(Player* bot, State& state, Quest const* quest, Item* item, uint32 spellId,
    std::vector<uint32> const& served, Creature* only)
{
    std::vector<ItemOverrideBar> bars;
    CollectItemOverrideBars(sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE), bars);
    if (bars.empty())
        return false;

    uint32 const questId = quest->GetQuestId();
    Difficulty const difficulty = bot->GetMap()->GetDifficultyID();

    // One bar spell, an open objective it credits and the creatures whose spell hit credits it.
    struct Aim
    {
        ItemOverrideBar Bar;
        SpellInfo const* Spell = nullptr;
        QuestObjective const* Objective = nullptr;
        std::vector<uint32> Creatures;
    };
    std::vector<Aim> aims;
    for (ItemOverrideBar const& bar : bars)
    {
        OverrideSpellDataEntry const* data = sOverrideSpellDataStore.LookupEntry(bar.OverrideId);
        for (uint32 barSpell : data->Spells)
        {
            SpellInfo const* barInfo = barSpell ? sSpellMgr->GetSpellInfo(barSpell, difficulty) : nullptr;
            if (!barInfo)
                continue;
            std::vector<uint32> const entries = SpellConditionCreatureEntries(barInfo);
            for (QuestObjective const& objective : quest->GetObjectives())
            {
                if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0
                    || bot->GetQuestObjectiveData(objective) >= objective.Amount
                    || (!served.empty() && std::find(served.begin(), served.end(), objective.ID) == served.end()))
                    continue;
                Aim aim{ bar, barInfo, &objective, {} };
                for (uint32 entry : entries)
                    if (SpellHitCreditsEntry(entry, barSpell, uint32(objective.ObjectID)))
                        aim.Creatures.push_back(entry);
                if (!aim.Creatures.empty())
                    aims.push_back(std::move(aim));
            }
        }
    }
    if (aims.empty())
        return false;

    auto hasBar = [bot](ItemOverrideBar const& bar)
    {
        for (AuraEffect const* aurEff : bot->GetAuraEffectsByType(SPELL_AURA_OVERRIDE_SPELLS))
            if (uint32(aurEff->GetMiscValue()) == bar.OverrideId)
                return true;
        return false;
    };

    // The nearest creature one of the bar's spells credits on the hit (\a only, when given).
    if (only && state.LastItemUseMs && getMSTimeDiff(state.LastItemUseMs, getMSTime()) < 1500)
        return false;
    Aim const* chosen = nullptr;
    Creature* target = nullptr;
    for (Aim const& aim : aims)
        for (uint32 entry : aim.Creatures)
        {
            std::list<Creature*> candidates;
            if (only)
            {
                if (only->GetEntry() == entry)
                    candidates.push_back(only);
            }
            else
                bot->GetCreatureListWithEntryInGrid(candidates, entry, BOT_QUEST_ITEM_SEARCH_RANGE);
            for (Creature* candidate : candidates)
                if (candidate->IsAlive() && candidate->IsInWorld() && bot->InSamePhase(candidate)
                    && CreatureSpellHitCredits(candidate, aim.Spell->Id, uint32(aim.Objective->ObjectID))
                    && !state.ItemUseUnreachable.count(candidate->GetGUID())
                    && (!target || bot->GetDistance(candidate) < bot->GetDistance(target)))
                {
                    target = candidate;
                    chosen = &aim;
                }
        }
    if (!target && only)
        return false;
    if (!target)
    {
        BOT_QUEST_DIAG(bot, state, "the item's action bar credits on a creature's spell hit, none is in range",
            Trinity::StringFormat("item {} spell {} objective {}", item->GetEntry(), aims.front().Spell->Id, aims.front().Objective->ID));
        return false;
    }

    // The bar's spell picks its targets itself (a cone in front of the caster: Catalog 372815, 30 degrees, 70 yd):
    // the bot closes to well inside the radius and line of sight, then faces the creature.
    float reach = chosen->Spell->GetMaxRange(true, bot);
    for (SpellEffectInfo const& effect : chosen->Spell->GetEffects())
        if (effect.IsEffect() && effect.HasRadius(SpellTargetIndex::TargetA))
            reach = std::max(reach, effect.CalcRadius(bot, SpellTargetIndex::TargetA).Max);
    reach = std::clamp(reach - 5.0f, BOT_QUEST_ITEM_RANGE, 25.0f);
    float const distance = bot->GetDistance(target);
    if (only && (distance > reach || !bot->IsWithinLOSInMap(target) || !bot->GetSpellHistory()->IsReady(chosen->Spell)))
        return false;       // the fight closes in or waits out the spell's cooldown; a later tick casts it
    if (distance > reach || !bot->IsWithinLOSInMap(target))
    {
        BOT_QUEST_DIAG(bot, state, "walking to " + target->GetName() + " (entry " + std::to_string(target->GetEntry())
            + ") to aim the item's action bar spell " + std::to_string(chosen->Spell->Id) + " at it",
            std::to_string(uint32(distance)) + " yd away");
        if (ItemUseApproachStalled(bot, state, target, questId))
            return true;
        WalkToTarget(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        return true;
    }
    ResetItemUseApproach(state);

    if (bot->HasUnitState(UNIT_STATE_CASTING))
        return true;
    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
        bot->GetMotionMaster()->MoveIdle();
    bot->StopMoving();
    if (HoldForLanding(bot, state))
        return true;    // no dismount in the air: wait for the landing
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    state.LastItemUseMs = getMSTime();

    // The item's use puts the bar on the bot (the client's action bar swap). A bar the use applies at once has its
    // spell pressed in the same tick, before the creature it is aimed at can turn the bot's fight on it and die;
    // otherwise it is pressed on a later tick.
    if (!hasBar(chosen->Bar))
    {
        SpellCastResult const result = CastItemUseSpellResult(bot, item, spellId, SpellCastTargets());
        bool const barUp = result == SPELL_CAST_OK && hasBar(chosen->Bar);
        InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "used").Str("kind", "quest_item_override_bar")
            .UInt("item", item->GetEntry()).UInt("spell", spellId).UInt("override", chosen->Bar.OverrideId)
            .UInt("objective", chosen->Objective->ID).UInt("cast_result", uint32(result)).Bool("bar_up", barUp)
            .Bool("in_fight", only != nullptr).Emit();
        // The bar goes when the bot moves, attacks or takes damage: its spell is pressed on the next tick, not after
        // the retry throttle.
        if (result == SPELL_CAST_OK)
            state.LastItemUseMs = 0;
        if (!barUp || !bot->GetSpellHistory()->IsReady(chosen->Spell) || bot->HasUnitState(UNIT_STATE_CASTING))
            return true;
    }

    BotAI::FaceForAction(bot, target);
    int32 const before = GetQuestObjectiveTotal(bot, questId);
    SpellCastResult const result = bot->CastSpell(target, chosen->Spell->Id, CastSpellExtraArgs(TRIGGERED_NONE));
    int32 const after = GetQuestObjectiveTotal(bot, questId);
    InteractEv("cast", bot, state, target->GetEntry(), target->GetGUID(), questId,
        result == SPELL_CAST_OK ? (after != before ? "credited" : "cast") : "cast_failed")
        .Str("kind", "override_spell_aimed").UInt("spell", chosen->Spell->Id).UInt("override", chosen->Bar.OverrideId)
        .UInt("aura", chosen->Bar.AuraSpell).UInt("objective", chosen->Objective->ID).Int("cast_result", int32(result))
        .Real("yd", distance).Bool("in_fight", only != nullptr).Emit();

    // The bar stays until the client leaves it: once nothing of the quest is left for it, the bot leaves it too.
    std::vector<uint32> const entries = SpellConditionCreatureEntries(chosen->Spell);
    bool barNeeded = false;
    for (QuestObjective const& objective : quest->GetObjectives())
        if (objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0
            && bot->GetQuestObjectiveData(objective) < objective.Amount
            && std::ranges::any_of(entries, [&](uint32 entry)
                { return SpellHitCreditsEntry(entry, chosen->Spell->Id, uint32(objective.ObjectID)); }))
            barNeeded = true;
    if (!barNeeded)
        bot->RemoveAurasDueToSpell(chosen->Bar.AuraSpell);
    return true;
}

namespace
{
    /// \a spellInfo and the spells it triggers or forces (TRIGGER_SPELL, TRIGGER_MISSILE, FORCE_CAST), up to three links
    /// deep: the spells whose hit a creature may take from one cast of it.
    void CollectSpellHitChain(SpellInfo const* spellInfo, Difficulty difficulty, std::vector<SpellInfo const*>& chain, uint32 depth = 0)
    {
        if (!spellInfo || depth > 3 || std::ranges::find(chain, spellInfo) != chain.end())
            return;
        chain.push_back(spellInfo);
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            if ((effect.Effect == SPELL_EFFECT_TRIGGER_SPELL || effect.Effect == SPELL_EFFECT_TRIGGER_MISSILE
                || effect.Effect == SPELL_EFFECT_FORCE_CAST) && effect.TriggerSpell)
                CollectSpellHitChain(sSpellMgr->GetSpellInfo(effect.TriggerSpell, difficulty), difficulty, chain, depth + 1);
    }
}

bool BotQuestMgr::CastOverrideSpellAtQuestCreature(Player* bot, State& state, Quest const* quest)
{
    if (!bot || !quest)
        return false;
    uint32 const questId = quest->GetQuestId();
    uint16 const slot = bot->FindQuestSlot(questId);
    if (slot >= MAX_QUEST_LOG_SIZE)
        return false;
    Difficulty const difficulty = bot->GetMap()->GetDifficultyID();

    // One bar spell, the open objective it credits, the creature entries whose hit credits it and the spell of the
    // chain that hit is.
    struct Aim
    {
        uint32 OverrideId = 0;
        uint32 AuraSpell = 0;
        SpellInfo const* Spell = nullptr;
        QuestObjective const* Objective = nullptr;
        std::vector<std::pair<uint32, uint32>> Creatures;   // entry, hit spell
    };
    std::vector<Aim> aims;
    for (AuraEffect const* aurEff : bot->GetAuraEffectsByType(SPELL_AURA_OVERRIDE_SPELLS))
    {
        OverrideSpellDataEntry const* data = sOverrideSpellDataStore.LookupEntry(uint32(aurEff->GetMiscValue()));
        if (!data)
            continue;
        for (uint32 barSpell : data->Spells)
        {
            SpellInfo const* barInfo = barSpell ? sSpellMgr->GetSpellInfo(barSpell, difficulty) : nullptr;
            if (!barInfo)
                continue;
            std::vector<SpellInfo const*> chain;
            CollectSpellHitChain(barInfo, difficulty, chain);
            for (QuestObjective const& objective : quest->GetObjectives())
            {
                if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0 || objective.StorageIndex < 0
                    || bot->IsQuestObjectiveComplete(slot, quest, objective) || !bot->IsQuestObjectiveCompletable(slot, quest, objective))
                    continue;
                Aim aim{ uint32(aurEff->GetMiscValue()), aurEff->GetId(), barInfo, &objective, {} };
                for (SpellInfo const* hit : chain)
                {
                    std::vector<uint32> entries = SpellConditionCreatureEntries(hit);
                    if (std::ranges::find(entries, uint32(objective.ObjectID)) == entries.end())
                        entries.push_back(uint32(objective.ObjectID));
                    for (uint32 entry : entries)
                        if (SpellHitCreditsEntry(entry, hit->Id, uint32(objective.ObjectID)))
                            aim.Creatures.emplace_back(entry, hit->Id);
                }
                if (!aim.Creatures.empty())
                    aims.push_back(std::move(aim));
            }
        }
    }
    if (aims.empty())
        return false;

    // The cast in flight, and the moment after it while its missile flies and the credit lands.
    if (bot->HasUnitState(UNIT_STATE_CASTING))
        return true;
    uint32 const now = getMSTime();
    if (state.LastItemUseMs && getMSTimeDiff(state.LastItemUseMs, now) < 1500)
        return true;

    Aim const* chosen = nullptr;
    Creature* target = nullptr;
    for (Aim const& aim : aims)
        for (auto const& [entry, hitSpell] : aim.Creatures)
        {
            std::list<Creature*> candidates;
            bot->GetCreatureListWithEntryInGrid(candidates, entry, BOT_QUEST_ITEM_SEARCH_RANGE);
            for (Creature* candidate : candidates)
                if (candidate->IsAlive() && candidate->IsInWorld() && bot->InSamePhase(candidate)
                    && CreatureSpellHitCredits(candidate, hitSpell, uint32(aim.Objective->ObjectID))
                    && !state.ItemUseUnreachable.count(candidate->GetGUID())
                    && (!target || bot->GetDistance(candidate) < bot->GetDistance(target)))
                {
                    target = candidate;
                    chosen = &aim;
                }
        }
    if (!target)
    {
        BOT_QUEST_DIAG(bot, state, "the override bar's spell credits on a creature's spell hit, none is in range",
            Trinity::StringFormat("spell {} objective {}", aims.front().Spell->Id, aims.front().Objective->ID));
        return false;
    }

    float const reach = std::clamp(chosen->Spell->GetMaxRange(false, bot) - 5.0f, BOT_QUEST_ITEM_RANGE, 25.0f);
    float const distance = bot->GetDistance(target);
    if (distance > reach || !bot->IsWithinLOSInMap(target))
    {
        BOT_QUEST_DIAG(bot, state, "walking to " + target->GetName() + " (entry " + std::to_string(target->GetEntry())
            + ") to aim the override bar's spell " + std::to_string(chosen->Spell->Id) + " at it",
            std::to_string(uint32(distance)) + " yd away");
        if (ItemUseApproachStalled(bot, state, target, questId))
            return true;
        WalkToTarget(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        return true;
    }
    ResetItemUseApproach(state);

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
        bot->GetMotionMaster()->MoveIdle();
    bot->StopMoving();
    state.HasMoveTarget = false;
    if (HoldForLanding(bot, state))
        return true;    // no dismount in the air: wait for the landing
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    if (!bot->GetSpellHistory()->IsReady(chosen->Spell))
        return true;
    state.LastItemUseMs = now;

    BotAI::FaceForAction(bot, target);
    float destYd = -1.0f;
    SpellCastTargets targets = ItemSpellTargetsAt(bot, chosen->Spell, target, /*unitByDefault*/ true, destYd);
    int32 const before = GetQuestObjectiveTotal(bot, questId);
    SpellCastResult const result = bot->CastSpell(CastSpellTargetArg(std::move(targets)), chosen->Spell->Id, CastSpellExtraArgs(TRIGGERED_NONE));
    int32 const after = GetQuestObjectiveTotal(bot, questId);
    InteractEv("cast", bot, state, target->GetEntry(), target->GetGUID(), questId,
        result == SPELL_CAST_OK ? (after != before ? "credited" : "cast") : "cast_failed")
        .Str("kind", "override_spell_aimed").UInt("spell", chosen->Spell->Id).UInt("override", chosen->OverrideId)
        .UInt("aura", chosen->AuraSpell).UInt("objective", chosen->Objective->ID).Int("cast_result", int32(result))
        .Real("yd", distance).Real("dest_yd", destYd).Emit();
    return true;
}

bool BotQuestMgr::TryUseQuestItemOnObjective(Player* bot, State& state, uint32 questId, uint32 guideItemId)
{
    if (!bot || !questId)
        return false;

    QuestStatus const status = bot->GetQuestStatus(questId);
    if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_COMPLETE
        || status == QUEST_STATUS_REWARDED || status == QUEST_STATUS_FAILED)
        return false;

    // While the item's cast/channel is in flight, wait it out instead of
    // starting another one (the extinguisher channels for 5 seconds).
    if (bot->HasUnitState(UNIT_STATE_CASTING))
        return true;

    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
        return false;

    // Throttle failed attempts so a bad cast (line of sight, cooldown, ...)
    // does not fire the item every action tick.
    uint32 const now = getMSTime();
    if (state.LastItemUseMs && now - state.LastItemUseMs < 1500)
        return true;

    // The guide's item first; then any carried item that is *this quest's* (see
    // IsQuestItemForQuest). An unrelated quest item must not be used: it credits nothing and, by
    // reporting "busy", keeps the step looping until its watchdog fires.
    Item* item = FindUsableQuestItem(bot, guideItemId);
    if (!item && !guideItemId)
        item = FindUsableQuestItem(bot);

    uint32 const spellId = GetItemOnUseSpell(item);
    if (!item || !spellId || !IsQuestItemForQuest(item, spellId, quest, guideItemId))
        return false;
    if (SpellInfo const* useInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE))
        if (SpellReagentsMissing(bot, item, useInfo))
            return false;       // the spell's reagents (7 x 48106) are still being collected

    // The item is aimed only at an objective it serves. A spell that credits an objective
    // through its own effect serves that objective alone - and once it is full the item is not used
    // at all (191763's disguise, KILL_CREDIT 187351, was cast 180 times at Matriarch Avethyra, the
    // quest's *kill* objective). A guide item (`##id` on a bound row) serves the row's `|q` pairs.
    std::vector<uint32> served;
    bool selfCast = false;
    GetItemCreditedObjectives(spellId, GetQuestItemCastSpell(item, spellId), quest, served, selfCast);
    if (!served.empty())
    {
        QuestObjective const* open = nullptr;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (std::find(served.begin(), served.end(), objective.ID) != served.end()
                && (objective.StorageIndex < 0
                    ? !bot->IsQuestObjectiveComplete(quest->GetQuestId(), objective.ID)
                    : bot->GetQuestObjectiveData(objective) < objective.Amount))
            {
                open = &objective;
                break;
            }
        // A credit on the caster that lands only when the spell hits its explicit unit target (Ruby Spear 372533:
        // KILL_CREDIT 195126 on the caster, its auras on TARGET_UNIT_TARGET_ENEMY) is not a self-cast: the item is
        // aimed at the creatures it is for.
        SpellInfo const* aimInfo = selfCast ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
        if (aimInfo && (aimInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK))
            return UseCreditItemOnQuestCreature(bot, state, quest, item, spellId, aimInfo, served, open != nullptr);

        if (!open)
            return false;       // what the item credits is full: nothing to use it for

        if (selfCast)
        {
            // The credit lands on the caster: no target to aim at. One cast per retry window - a
            // credit that did not land (sequenced behind another objective) is not spammed.
            if (state.ItemSelfCastMs && getMSTimeDiff(state.ItemSelfCastMs, now) < ITEM_SELF_CREDIT_RETRY_MS)
                return true;
            state.LastItemUseMs = now;
            state.ItemSelfCastMs = now;
            if (HoldForLanding(bot, state))
                return true;    // no dismount in the air: wait for the landing
            if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
                BotTravelMgr::Dismount(bot);
            bot->CastItemUseSpell(item, spellId, SpellCastTargets(), ObjectGuid::Empty, {});
            InteractEv("use", bot, state, 0, ObjectGuid::Empty, questId, "used").Str("kind", "quest_item_self").UInt("item", item->GetEntry())
                .UInt("spell", spellId).UInt("objective", open->ID).UInt("objective_entry", open->ObjectID).Emit();
            return true;
        }
    }
    else if (guideItemId && item->GetEntry() == guideItemId && state.Route && state.Step < state.Route->Steps.size()
        && state.Route->Steps[state.Step].Bound)
    {
        BotGuideStep const& row = state.Route->Steps[state.Step];
        auto const addPair = [&](uint32 pairQuest, int32 index)
        {
            auto const& objs = quest->GetObjectives();
            if (pairQuest == questId && index >= 1 && size_t(index) <= objs.size())
                served.push_back(objs[size_t(index - 1)].ID);     // Zygor's 1-based objective index
        };
        if (row.QuestId)
            addPair(row.QuestId, row.ObjectiveIndex);
        for (BotGuideStepCondition const& c : row.Conditions)
            if (c.StepRole == BotGuideStepCondition::Role::Complete && c.KindId == BotGuideCondKind::ObjectiveRemaining
                && c.HasArg1 && c.HasArg2)
                addPair(uint32(c.Arg1), c.Arg2);

        // A row's open ITEM objective counting another item than the guide's is that item's source: the use yields
        // it (a bag searched for the tool the quest counts). A spell that takes no unit or gameobject target is cast
        // on the bot itself, once per retry window.
        SpellInfo const* yieldInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
        auto const yields = std::ranges::find_if(served, [&](uint32 objectiveId)
        {
            QuestObjective const* objective = sObjectMgr->GetQuestObjective(objectiveId);
            return objective && objective->Type == QUEST_OBJECTIVE_ITEM && uint32(objective->ObjectID) != item->GetEntry()
                && !IsGuideQuestObjectiveDone(bot, questId, *objective);
        });
        if (yields != served.end() && yieldInfo
            && !(yieldInfo->GetExplicitTargetMask() & (TARGET_FLAG_UNIT_MASK | TARGET_FLAG_GAMEOBJECT_MASK)))
        {
            if (state.ItemSelfCastMs && getMSTimeDiff(state.ItemSelfCastMs, now) < ITEM_SELF_CREDIT_RETRY_MS)
                return true;
            state.LastItemUseMs = now;
            state.ItemSelfCastMs = now;
            if (HoldForLanding(bot, state))
                return true;    // no dismount in the air: wait for the landing
            if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
                BotTravelMgr::Dismount(bot);
            bot->StopMoving();
            SpellCastResult const result = CastItemUseSpellResult(bot, item, spellId, SpellCastTargets());
            QuestObjective const* yielded = sObjectMgr->GetQuestObjective(*yields);
            InteractEv("use", bot, state, 0, ObjectGuid::Empty, questId, "used").Str("kind", "quest_item_yield").UInt("item", item->GetEntry())
                .UInt("spell", spellId).UInt("cast_result", uint32(result)).UInt("objective", *yields)
                .UInt("objective_entry", yielded ? uint32(yielded->ObjectID) : 0u).Emit();
            return true;
        }
    }

    // The item's use swaps in an action bar whose spell credits on the hit of a creature (Catalog on a Proto-Dragon
    // Egg): the bar's spell is aimed at that creature.
    if (UseOverrideBarOnQuestCreature(bot, state, quest, item, spellId, served))
        return true;

    for (QuestObjective const& objective : quest->GetObjectives())
    {
        if (objective.Type != QUEST_OBJECTIVE_MONSTER && objective.Type != QUEST_OBJECTIVE_GAMEOBJECT)
            continue;
        if (bot->GetQuestObjectiveData(objective) >= objective.Amount)
            continue;
        if (!served.empty() && std::find(served.begin(), served.end(), objective.ID) == served.end())
            continue;

        // A creature the walk could not bring into the item's reach this step (ItemUseApproachStalled) is not picked again.
        WorldObject* target = nullptr;
        if (objective.Type == QUEST_OBJECTIVE_MONSTER)
        {
            SyncItemUseStreak(state);
            target = FindNearestOfEntriesExcept(bot, { uint32(objective.ObjectID) }, BOT_QUEST_ITEM_SEARCH_RANGE, nullptr,
                &state.ItemUseUnreachable);
        }
        else
            target = bot->FindNearestGameObject(objective.ObjectID, BOT_QUEST_ITEM_SEARCH_RANGE);

        if (!target)
            continue;

        // A spell aimed at a unit (Throw Rake 375570 at a Ripened Dragonfruit on a tree) is cast from its own range:
        // the creature of the entry in that range and in line of sight is the target, nearest first; with none, the
        // walk below closes on the nearest one. A creature up in a tree is never within the 4 yd walk reach. "In that
        // range" is the bot's own distance measure, the one the reach test below uses; the grid search counts the
        // creature's size, so a large creature found by it can stand outside that range. A creature above the bot (a
        // flyer over the floor the walk ends on) within that range horizontally is in reach up to the spell's own range.
        float unitReach = 0.0f;
        float unitSpellReach = 0.0f;
        if (objective.Type == QUEST_OBJECTIVE_MONSTER)
            if (SpellInfo const* aimInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
                aimInfo && (aimInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK))
            {
                unitSpellReach = aimInfo->GetMaxRange(false, bot) - 4.0f;
                unitReach = std::min(BOT_QUEST_ITEM_UNIT_REACH_MAX, unitSpellReach);
            }
        auto const inUnitReach = [&](WorldObject const* object)
        {
            float const distance = bot->GetDistance(object);
            return (distance <= unitReach || (bot->GetExactDist2d(object) <= unitReach && distance <= unitSpellReach))
                && bot->IsWithinLOSInMap(object);
        };
        if (unitReach > BOT_QUEST_ITEM_RANGE)
        {
            std::list<Creature*> candidates;
            bot->GetCreatureListWithEntryInGrid(candidates, uint32(objective.ObjectID), std::max(unitReach, unitSpellReach));
            Creature* aimed = nullptr;
            for (Creature* candidate : candidates)
                if (candidate->IsAlive() && bot->InSamePhase(candidate) && !state.ItemUseUnreachable.count(candidate->GetGUID())
                    && inUnitReach(candidate) && (!aimed || bot->GetDistance(candidate) < bot->GetDistance(aimed)))
                    aimed = candidate;
            if (aimed)
                target = aimed;
        }

        // A spell that picks its target itself by entry (TARGET_UNIT_NEARBY_ENTRY, no explicit unit target:
        // Signal Flare 77488 on the Frostmane Retreat bunnies) searches the caster's max range in 3D
        // (Spell::SelectImplicitNearbyTargets), so the bot stops walking once the target is inside that range less a
        // margin and in line of sight - a bunny floating 16 yd over the walkable ground is never within 4 yd.
        float itemReach = BOT_QUEST_ITEM_RANGE;
        if (SpellInfo const* reachInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE))
        {
            bool nearbyEntry = false;
            for (SpellEffectInfo const& effect : reachInfo->GetEffects())
                if (effect.IsEffect() && effect.TargetA.GetTarget() == TARGET_UNIT_NEARBY_ENTRY)
                    nearbyEntry = true;
            if (nearbyEntry && !(reachInfo->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK))
            {
                float const maxRange = reachInfo->GetMaxRange(false, bot);
                if (maxRange > 0.0f)
                    itemReach = std::max(BOT_QUEST_ITEM_RANGE, maxRange - 4.0f);
            }
        }
        bool const inItemReach = unitReach > itemReach ? inUnitReach(target)
            : bot->GetDistance(target) <= itemReach && (itemReach <= BOT_QUEST_ITEM_RANGE || bot->IsWithinLOSInMap(target));
        if (!inItemReach)
        {
            // The item's spell range (200 yd for the extinguisher) is longer
            // than the walk distance, but closing in keeps the bot in line of
            // sight and lets it reach targets outside the search radius.
            if (Creature* creature = target->ToCreature(); creature && ItemUseApproachStalled(bot, state, creature, questId))
                return true;        // the next tick picks another one
            WalkToTarget(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
            return true;
        }

        state.LastItemUseMs = now;

        // Stop inside the item's range instead of walking onto the target; the
        // extinguisher's channel must not keep dragging the bot into the fire.
        if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
            bot->GetMotionMaster()->MoveIdle();
        bot->StopMoving();
        BotAI::FaceForAction(bot, target);

        // A mounted player cannot cast the item's on-use spell (mounted bots were
        // refused every quest item with SPELL_FAILED_NOT_MOUNTED), so step off the
        // mount first.
        if (HoldForLanding(bot, state))
            return true;    // no dismount in the air: wait for the landing
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(bot);

        uint32 const castSpell = GetQuestItemCastSpell(item, spellId);

        if (castSpell != spellId)
        {
            // Periodic-trigger wrapper: the triggered spell is the "point and
            // shoot" hit the objective's SmartAI reacts to, so cast it at the
            // target directly (the wrapper only ever targets the caster).
            SpellCastResult const result = bot->CastSpell(target, castSpell);
            InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "used").Str("kind", "quest_item_cast")
                .UInt("item", item->GetEntry()).UInt("spell", spellId).UInt("cast_spell", castSpell).UInt("cast_result", uint32(result))
                .Bool("guide_item", item->GetEntry() == guideItemId).Emit();
        }
        else
        {
            SpellCastTargets targets;
            if (target->IsCreature())
                targets.SetUnitTarget(target->ToUnit());
            else if (target->IsGameObject())
                targets.SetGOTarget(target->ToGameObject());

            SpellCastResult const result = CastItemUseSpellResult(bot, item, spellId, targets);
            InteractEv("use", bot, state, target->GetEntry(), target->GetGUID(), questId, "used").Str("kind", "quest_item")
                .UInt("item", item->GetEntry()).UInt("spell", spellId).UInt("cast_result", uint32(result))
                .Bool("guide_item", item->GetEntry() == guideItemId).Emit();
            NoteItemUseResult(bot, state, questId, item->GetEntry(), spellId, target->GetEntry(), result);
        }
        return true;
    }

    // The guide's own `use` step, on the item the quest *hands out*, with nothing left to point
    // it at: the on-use spell is then the quest's own action and it acts on its caster. Quest
    // 26746 "A Nose for This Sort of Thing" hands the bot 58165 "Lashtail Raptor Egg Fragment" at
    // accept (quest_template.StartItem + quest_template_addon.ProvidedItemCount 1, so
    // Player::GiveQuestSourceItem puts it in the bags) and using it summons the Lashtail Hatchling
    // (spell 79648 -> creature 42736), whose dig is what creates the Tkashi Fetish (60291, spell
    // 82324) the quest's ITEM objective collects eight of. The loop above found no
    // monster/gameobject objective - the remaining objective is an ITEM one - so before this
    // branch the step never used the item and the objective stayed at 0 forever.
    //
    // The item is the world's deliverer in three shapes, and the gates below are the tests that
    // tell them apart from a quest the world *can* deliver (which must keep its existing path - the
    // `use` step would otherwise stay on this branch forever):
    //  * the objective item has no drop source at all (neither loot table names it). 26746's
    //    Tkashi Fetish is created by the summoned hatchling's own script, and quest 26730
    //    "You Can Take the Murloc Out of the Ocean..." - whose provided Telling-Sphere summons
    //    Emerine but whose 60274 Sea Salt is a real drop - keeps its existing path;
    //  * every creature its loot tables name has no spawn anywhere (ItemSourceCreaturesAreUnspawned):
    //    26731's Heart of Naias (23681) is the loot of Naias (17207), whom the *Gift of Naias*
    //    (23680, the quest's own provided item) summons through its on-use spell's
    //    `SPELL_EFFECT_SEND_EVENT` -> `event_scripts` 10554 `SCRIPT_COMMAND_TEMP_SUMMON_CREATURE`.
    //    Nothing else can place him, so the hunt loop above only ever walks to the guide point and
    //    times out (the `objective_no_credit` rows at 21 live hits);
    //  * an incomplete MONSTER objective no kill can deliver (MonsterObjectiveIsUndeliverable):
    //    26674's 315 Stalvan Mistmantle is credited by the Mistmantle Family Ring's own use
    //    (`event_scripts` 25759 `SCRIPT_COMMAND_KILL_CREDIT`), and the ring (59363) is the quest's
    //    provided item; the guide's `use the Mistmantle Family Ring##59363` step is the client's
    //    own instruction for it;
    // and the last one is the same as it was: the item belongs on an interaction target when
    // there is one, which the loop above already tried - *unless* that MONSTER objective cannot
    // be delivered at all (no spawn anywhere, nothing credits it), because then there is no
    // target left to point the item at and the client's own `use` is the summon or the credit.
    // The step stays on this path until the objective is credited, exactly like the extinguisher's
    // "one use per fire" path (`HasIncompleteQuestItemObjective`).
    if (guideItemId && item->GetEntry() == guideItemId && quest->GetSrcItemId() == item->GetEntry())
    {
        uint32 objectiveItemId = 0;

        // An ITEM objective the world cannot drop for this bot: the item is in no loot table at
        // all, or every creature that loots it has no spawn anywhere (a summoned/missing dropper).
        bool const unreachableItemObjective = FindIncompleteItemObjective(bot, questId, objectiveItemId)
            && GetItemSourceGameObjects(objectiveItemId).empty()
            && ItemSourceCreaturesAreUnspawned(objectiveItemId);

        // A MONSTER objective the world cannot deliver: the item's own use is the summon or the
        // credit the client's data spells for it (`event_scripts`: the ring, the Gift of Naias).
        std::string const undeliverable = DescribeUndeliverableObjectives(bot, questId);
        bool const unreachableMonsterObjective = !undeliverable.empty();

        if (!unreachableMonsterObjective && HasIncompleteInteractionObjective(bot, questId))
            return false;   // the item belongs on that (reachable) target, which the loop above tried

        // The item's spell names the creatures it works on (its conditions): the item belongs on them, through
        // UseItemAtSpellTargetCreature, and a cast on its caster only makes the objective item from nothing.
        if (unreachableItemObjective && !SpellConditionCreatureEntries(sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE)).empty())
            return false;

        if (unreachableItemObjective || unreachableMonsterObjective)
        {
            // One use per step entry. The summon the spell starts needs a tick to appear and the
            // credit is the following kill/collect step's business (the guide pairs them: 26731's
            // `use` is followed by its `kill Naias`/`collect Heart of Naias`), so the step is done
            // once the item has been used - casting it every action tick would only pile up
            // summons (the Gift of Naias' event spawns Naias with a 50-minute despawn).
            if (state.ItemUseSelfStep == state.Step)
            {
                Advance(bot, state);
                return true;
            }

            // A step that names a point is used at that point: what the use summons or credits is around it (the
            // corpse whose spirit a totem calls), so a use from wherever the bot stands - its revive spot - is
            // wasted and would spend the step's one use. The bot walks there first.
            if (state.Route && state.Step < state.Route->Steps.size())
            {
                BotGuideStep const& row = state.Route->Steps[state.Step];
                float x = 0.0f, y = 0.0f, z = 0.0f;
                if (row.HasCoordinate() && (!row.HasMapId || row.MapId == bot->GetMapId())
                    && sBotGuideMgr->ResolveCoordinate(bot, row, x, y, z) && bot->GetExactDist2d(x, y) > BOT_QUEST_ITEM_SELF_POINT_RANGE)
                {
                    WalkToTarget(bot, state, x, y, z);
                    return true;
                }
                // The walk's spline is still running on arrival: a cast now fails while moving.
                if (bot->isMoving() || !bot->movespline->Finalized())
                {
                    bot->StopMoving();
                    return true;
                }
            }

            state.LastItemUseMs = now;
            state.ItemUseSelfStep = state.Step;

            // A mounted player cannot cast the item's on-use spell (see the note on the target
            // path above), so step off the mount first.
            if (HoldForLanding(bot, state))
                return true;    // no dismount in the air: wait for the landing
            if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
                BotTravelMgr::Dismount(bot);

            bot->CastItemUseSpell(item, spellId, SpellCastTargets(), ObjectGuid::Empty, {});
            InteractEv("use", bot, state, 0, ObjectGuid::Empty, questId, "used").Str("kind", "quest_item_self").UInt("item", item->GetEntry())
                .UInt("spell", spellId).Str("why", unreachableMonsterObjective ? "monster_objective_not_in_world" : "objective_item_no_source")
                .Str("detail", unreachableMonsterObjective ? undeliverable : std::to_string(objectiveItemId)).Emit();
            return true;
        }
    }

    return false;
}

bool BotQuestMgr::RewindToPrerequisite(Player* bot, State& state, uint32 prereqQuestId, uint32 questId)
{
    if (!bot || !state.Route || !prereqQuestId)
        return false;

    // A prerequisite this route already gave up on is skipped as a unit by design, and one rewind
    // per prerequisite per route pass bounds the whole mechanism. Both refusals are logged: this
    // function returning false is what makes the caller write the successor's ledger row, so which
    // refusal fired is the difference between "the route deliberately abandoned the prerequisite"
    // and "the walk back had nowhere to go".
    if (state.GivenUpQuests.count(prereqQuestId))
    {
        GuideEv("cursor", "rewound", bot, state).Str("result", "refused").Str("reason", "given_up_this_pass").UInt("prereq", prereqQuestId).UInt("quest", questId).Str("detail", DescribeGiveUpHead(state.GivenUpQuests.at(prereqQuestId))).Emit();
        return false;
    }

    if (!state.PrereqRewound.insert(prereqQuestId).second)
    {
        GuideEv("cursor", "rewound", bot, state).Str("result", "refused").Str("reason", "already_rewound_this_pass").UInt("prereq", prereqQuestId).UInt("quest", questId).Emit();
        return false;
    }

    QuestStatus const status = bot->GetQuestStatus(prereqQuestId);

    // A rewarded or failed quest is not something the bot can still act on - and a rewarded one
    // would not have blocked the accept in the first place.
    if (status == QUEST_STATUS_REWARDED || status == QUEST_STATUS_FAILED)
    {
        GuideEv("cursor", "rewound", bot, state).Str("result", "refused").Str("reason", "prereq_status_final").UInt("prereq", prereqQuestId).UInt("quest", questId).Str("prereq_status", QuestStatusName(status)).Emit();
        return false;
    }

    // The step of the prerequisite that can make progress: hand it in while it is COMPLETE, take
    // it while it is not on the log, and re-enter its objectives while they are unfinished. Scanned
    // backwards, so the last such step before the cursor wins (a variant `accept` of the same step
    // group is reached first, and skips itself for a class/race it is not for).
    uint32 target = UINT32_MAX;
    for (uint32 i = state.Step; i > 0; --i)
    {
        BotGuideStep const& candidate = state.Route->Steps[i - 1];
        if (candidate.QuestId != prereqQuestId)
            continue;

        bool usable = false;
        switch (candidate.Action)
        {
            case BotGuideAction::TurnIn:
                usable = status == QUEST_STATUS_COMPLETE;
                break;
            case BotGuideAction::Accept:
                usable = status == QUEST_STATUS_NONE;
                break;
            case BotGuideAction::Collect:
            case BotGuideAction::Objective:
            case BotGuideAction::Complete:
            case BotGuideAction::Kill:
            case BotGuideAction::Mob:
            case BotGuideAction::Use:
            case BotGuideAction::Cast:
            case BotGuideAction::Click:
                usable = status == QUEST_STATUS_INCOMPLETE;
                break;
            default:
                break;
        }

        if (usable)
        {
            target = i - 1;
            break;
        }
    }

    if (target == UINT32_MAX)
    {
        std::string const routeSteps = DescribeRouteStepsFor(state, prereqQuestId);

        GuideEv("cursor", "rewound", bot, state).Str("result", "refused").Str("reason", "no_step_can_make_progress").UInt("prereq", prereqQuestId).UInt("quest", questId)
            .Str("route_steps", routeSteps).Bool("has_route_step", !routeSteps.empty()).UInt("cursor", state.Step)
            .Str("prereq_status", QuestStatusName(status)).Emit();
        return false;
    }

    state.Step = target;
    state.EvWhy = "rewind";
    ResetStepInteraction(state);
    RefreshStepBudget(state, getMSTime());
    state.AttackTarget.Clear();
    state.HasMoveTarget = false;
    state.HazardAvoidCount = 0;
    state.DeathCount = 0;   // a new step starts with a clean death count
    state.OutmatchedDeaths = 0;
    state.RetreatActive = false;
    state.RetreatCount = 0;
    ClearTravelPlan(state);
    state.CursorDirty = true;

    GuideEv("cursor", "rewound", bot, state).Str("result", "rewound").Str("reason", "prereq_step_not_run").UInt("to_step", state.Step).Str("action", ActionName(state.Route->Steps[state.Step].Action))
        .UInt("prereq", prereqQuestId).UInt("quest", questId).Str("prereq_status", QuestStatusName(status)).Emit();
    return true;
}

std::string BotQuestMgr::DescribeGiveUpHead(State::GiveUpNote const& note)
{
    if (note.Reason.empty())
        return std::to_string(note.Head) + " (no ledger row)";

    return std::to_string(note.Head) + " (ledger row '" + note.Reason + "')";
}

std::string BotQuestMgr::DescribeGivenUpBlocker(State const& state, uint32 blocking)
{
    auto const itr = state.GivenUpQuests.find(blocking);
    if (!blocking || itr == state.GivenUpQuests.end())
        return "";

    // This refusal is not the step-order defect the bare gate text reads like: the predecessor is
    // not merely behind the cursor, the route has already abandoned it for this pass (its own
    // step burned its budget with no credit and the ledger recorded why). Nothing can walk back
    // to satisfy it, so the row names the head of the skip and the head's own ledger row - which
    // is the row a human can act on - and says the successor is skipped with it.
    std::string detail = "; this route already gave up on " + DescribeGiveUpHead(itr->second) + " for this pass";
    if (itr->second.Head != blocking)
        detail += ", and " + std::to_string(blocking) + " was skipped with it";

    return detail + ", so no walk back can satisfy the prerequisite: the quest is skipped until a"
        " later pass can finish quest " + std::to_string(itr->second.Head);
}

std::string BotQuestMgr::DescribeRouteStepsFor(State const& state, uint32 questId)
{
    std::string result;
    if (!state.Route || !questId)
        return result;

    for (size_t i = 0; i < state.Route->Steps.size(); ++i)
        if (state.Route->Steps[i].QuestId == questId)
            result += (result.empty() ? "" : ", ") + std::to_string(uint32(i)) + ":"
                + ActionName(state.Route->Steps[i].Action);

    return result;
}

bool BotQuestMgr::RewindToQuestObjectives(Player* bot, State& state, uint32 questId)
{
    if (!bot || !state.Route || !questId)
        return false;

    // Never rewind into a quest this route already gave up on: the rewind would walk the bot back
    // to the objective steps that cannot credit anything.
    if (state.GivenUpQuests.count(questId))
        return false;

    // A quest whose step already proved unactionable (`objective_step_unactionable`, recorded by
    // DoHint's "nothing left to try" exit) has nothing to rewind *to*: the only step the rewind
    // could land on is the same no-op, so the three rewinds below would spend three turn-in budgets
    // (`Bot.Questing.TurnInTimeout` each - nine minutes at the default) standing at the giver for
    // no change. Give the quest up on the first request instead, naming the row the step produced.
    // This path is defensive: DoHint already gives such a quest up at the step itself, so it is
    // reached only when the cursor resumes *on* the turn-in.
    if (sBotMgr->HasQuestProblem(questId, PROBLEM_OBJECTIVE_STEP_UNACTIONABLE,
            uint8(bot->GetRace()), uint8(bot->GetClass())))
    {
        FailStep(bot, state, questId, PROBLEM_OBJECTIVE_STEP_UNACTIONABLE,
            "turn-in of quest " + std::to_string(questId) + " with its objectives open; the ledger's "
            + PROBLEM_OBJECTIVE_STEP_UNACTIONABLE + " row says no step of it can be run, so no rewind can finish it");
        return true;
    }

    if (state.RetryQuestId != questId)
    {
        state.RetryQuestId = questId;
        state.RetryCount = 0;
        state.RetryObjectiveTotal = GetQuestObjectiveTotal(bot, questId);
    }

    // A quest whose objective total has not moved across REWINDS_BEFORE_GIVING_UP rewinds cannot be
    // credited by anything this data offers (a spawn-less objective, a missing drop source, a stale
    // trigger): stop walking back to the same steps - the route gives up on the quest and keeps
    // questing somewhere it can progress.
    //
    // This path is only ever reached from a *turn-in* step (the only caller of this function), so
    // the step watchdog - which covers objective/collect/complete steps - never ran for the quest:
    // the row has to be written here, or the line below would name one the ledger does not have.
    // It did exactly that for quest 26616 ("It's Never Over"): 19 give-ups, zero ledger rows, 19
    // characters holding it INCOMPLETE with `objective total 0`.
    if (state.RetryCount >= REWINDS_BEFORE_GIVING_UP
        && GetQuestObjectiveTotal(bot, questId) == state.RetryObjectiveTotal
        && !state.GivenUpQuests.count(questId))
    {
        char const* const recorded = RecordObjectiveDefect(bot, state, questId,
            " at the give-up after " + std::to_string(state.RetryCount) + " rewind(s)");

        // Stop at the turn-in (the relog retry first) instead of moving past the quest.
        FailStep(bot, state, questId, recorded ? recorded : PROBLEM_OBJECTIVE_NO_CREDIT,
            "objective total " + std::to_string(GetQuestObjectiveTotal(bot, questId)) + " unchanged after "
            + std::to_string(state.RetryCount) + " rewind(s) to its objective steps");
        return true;
    }

    if (state.RetryCount >= MAX_QUEST_RETRIES)
    {
        GuideEv("cursor", "rewound", bot, state).Str("result", "refused").Str("reason", "no_rewind_left").UInt("quest", questId).UInt("retries", state.RetryCount).Emit();
        return false;
    }

    // The objective leg of the quest's last block before the turn-in. A bound row (an
    // action line bound to its step's `|q`) carries the step's objective itself, so it is the
    // leg to rewind to - the first row of its group - over the block's completion-only line; a
    // bound `talk`/`target` row is such a leg too.
    uint32 rewindIndex = uint32(state.Route->Steps.size());
    uint32 objectiveOrder = uint32(state.Route->Steps.size());
    uint32 fallbackIndex = uint32(state.Route->Steps.size());   // the last objective block when no one's objective is open and creditable
    for (uint32 i = state.Step; i > 0; --i)
    {
        BotGuideStep const& candidate = state.Route->Steps[i - 1];
        if (candidate.QuestId == questId)
        {
            bool objectiveLeg = false;
            switch (candidate.Action)
            {
                case BotGuideAction::Objective:
                case BotGuideAction::Collect:
                case BotGuideAction::Complete:
                case BotGuideAction::Kill:
                case BotGuideAction::Mob:
                case BotGuideAction::Use:
                case BotGuideAction::Cast:
                case BotGuideAction::Click:
                    objectiveLeg = true;
                    break;
                case BotGuideAction::Talk:
                case BotGuideAction::Target:
                    objectiveLeg = candidate.Bound;
                    break;
                default:
                    break;
            }
            // The leg's own objective must still be open and creditable now (a step with no objective index may
            // credit): a sequenced objective behind an open one (Player::IsQuestObjectiveCompletable) takes no credit,
            // so the rewind goes on back to the row of the objective that blocks it.
            if (objectiveLeg && rewindIndex == state.Route->Steps.size() && candidate.ObjectiveIndex >= 1)
                if (Quest const* rewindQuest = sObjectMgr->GetQuestTemplate(questId))
                    if (QuestObjective const* own = GetGuideQuestObjective(rewindQuest, candidate.ObjectiveIndex))
                    {
                        uint16 const ownSlot = bot->FindQuestSlot(questId);
                        if (ownSlot < MAX_QUEST_LOG_SIZE && (bot->IsQuestObjectiveComplete(ownSlot, rewindQuest, *own)
                                || !bot->IsQuestObjectiveCompletable(ownSlot, rewindQuest, *own)))
                        {
                            if (fallbackIndex == state.Route->Steps.size())
                                fallbackIndex = i - 1;
                            objectiveLeg = false;
                        }
                    }
            if (objectiveLeg)
            {
                if (rewindIndex == state.Route->Steps.size())
                {
                    rewindIndex = i - 1;
                    objectiveOrder = candidate.Order;
                }
                else if (candidate.Bound && candidate.Order == objectiveOrder)
                    rewindIndex = i - 1;
            }
        }
        if (rewindIndex != state.Route->Steps.size() && candidate.Order != objectiveOrder)
            break;
    }

    if (rewindIndex == state.Route->Steps.size())
        rewindIndex = fallbackIndex;    // no leg names an open objective - today's last block

    if (rewindIndex != state.Route->Steps.size() && state.Route->Steps[rewindIndex].Bound)
    {
        uint32 first = 0, end = 0;
        BoundGroupRange(state, rewindIndex, first, end);
        rewindIndex = first;
    }

    if (rewindIndex == state.Route->Steps.size())
        return false;

    // An objective credited for owned summons (12698's Scarlet Ghouls) is open and fewer of them follow the
    // bot (within OWNED_SUMMON_FOLLOW_YD) than it lacks: the objective leg is a bare hint at the giver that finishes on arrival, so go back to the
    // item use that makes the summons - the nearest earlier `use` row of this quest's item, back to its accept.
    if (Quest const* summonQuest = sObjectMgr->GetQuestTemplate(questId))
        if (QuestObjective const* summonObjective = FindOpenOwnedSummonObjective(bot, summonQuest))
        {
            uint32 const ownedHave = CountLivingOwnedSummons(bot, uint32(summonObjective->ObjectID));
            int32 const lacking = summonObjective->Amount - bot->GetQuestObjectiveData(*summonObjective);
            GuideEv("cursor", "owned_summons", bot, state).UInt("quest", questId).UInt("have", ownedHave).Int("lacking", lacking).Emit();
            if (int32(ownedHave) < lacking)
                for (uint32 i = std::min(rewindIndex, state.Step); i > 0; --i)
                {
                    BotGuideStep const& useRow = state.Route->Steps[i - 1];
                    if (useRow.Action == BotGuideAction::Accept && useRow.QuestId == questId)
                        break;
                    if (useRow.Action == BotGuideAction::Use && useRow.ItemId
                        && ResolveUseStepQuest(bot, questId, useRow.ItemId) == questId)
                    {
                        rewindIndex = i - 1;
                        break;
                    }
                }
        }

    state.Step = rewindIndex;
    state.EvWhy = "rewind";
    ResetStepInteraction(state);
    BotGuideStep const& candidate = state.Route->Steps[state.Step];
    RefreshStepBudget(state, getMSTime());
    state.AttackTarget.Clear();
    state.HasMoveTarget = false;
    state.HazardAvoidCount = 0;
    state.DeathCount = 0;   // a new step starts with a clean death count
    state.OutmatchedDeaths = 0;
    state.RetreatActive = false;
    state.RetreatCount = 0;
    ClearTravelPlan(state);
    state.CursorDirty = true;
    ++state.RetryCount;

    GuideEv("cursor", "rewound", bot, state).Str("result", "retry").Str("reason", "objectives").UInt("quest", questId).UInt("to_step", state.Step).Str("action", ActionName(candidate.Action)).UInt("attempt", state.RetryCount).Emit();
    return true;
}

bool BotQuestMgr::RewindToUnfinishedQuest(Player* bot, State& state)
{
    if (!bot || !state.Route)
        return false;

    if (state.RouteRewinds >= MAX_ROUTE_REWINDS)
        return false;

    for (uint32 i = 0; i < state.Route->Steps.size(); ++i)
    {
        BotGuideStep const& candidate = state.Route->Steps[i];
        if (!candidate.QuestId)
            continue;

        if (state.GivenUpQuests.count(candidate.QuestId))
            continue;

        QuestStatus const status = bot->GetQuestStatus(candidate.QuestId);
        if (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE)
            continue;

        bool const turnInReady = status == QUEST_STATUS_COMPLETE;
        switch (candidate.Action)
        {
            case BotGuideAction::TurnIn:
                if (!turnInReady)
                    continue;
                break;
            case BotGuideAction::Objective:
            case BotGuideAction::Collect:
            case BotGuideAction::Complete:
            case BotGuideAction::Kill:
            case BotGuideAction::Mob:
            case BotGuideAction::Use:
            case BotGuideAction::Cast:
            case BotGuideAction::Click:
                if (turnInReady)
                    continue;
                break;
            default:
                continue;
        }

        state.Step = i;
        state.EvWhy = "rewind";
        RefreshStepBudget(state, getMSTime());
        state.AttackTarget.Clear();
        state.HasMoveTarget = false;
        state.HazardAvoidCount = 0;
        state.DeathCount = 0;   // a new step starts with a clean death count
        state.OutmatchedDeaths = 0;
        state.RetreatActive = false;
        state.RetreatCount = 0;
        ClearTravelPlan(state);
        state.CursorDirty = true;
        state.Finished = false;
        ++state.RouteRewinds;

        GuideEv("cursor", "rewound", bot, state).Str("result", "requeued").Str("reason", "unfinished_quest").UInt("quest", candidate.QuestId).UInt("to_step", state.Step).Str("action", ActionName(candidate.Action)).UInt("rewind", state.RouteRewinds).Emit();
        return true;
    }

    return false;
}

void BotQuestMgr::StopCombat(Player* bot, State& state)
{
    if (bot->GetVictim())
        bot->AttackStop();

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
        bot->GetMotionMaster()->Remove(CHASE_MOTION_TYPE);

    state.AttackTarget.Clear();
}

bool BotQuestMgr::AvoidHazards(Player* bot, State& state)
{
    if (!sConfigMgr->GetBoolDefault("Bot.Avoid.Hazards", true))
        return false;

    // The scan is the shared detector; what is quest-specific
    // is only what must *not* be fled: the mob we are already fighting, and a
    // fire that is the target of an incomplete objective - the bot's quest item
    // will extinguish it, so it must be approached, not avoided. The item is
    // computed once so the per-creature test is cheap.
    std::vector<BotHazard::Hazard> hazards = BotHazard::Collect(bot, BotHazard::SEARCH_RANGE);

    Item* const objectiveItem = FindUsableQuestItem(bot);
    hazards.erase(std::remove_if(hazards.begin(), hazards.end(), [&](BotHazard::Hazard const& hazard)
    {
        // A front arc is a spell being cast, never a quest object; a point hazard lands away from its caster.
        if (hazard.Frontal || hazard.HasPoint)
            return false;

        Creature* const creature = hazard.Source ? hazard.Source->ToCreature() : nullptr;
        if (!creature)
            return false;

        if (creature == bot->GetVictim())
            return true;

        return objectiveItem && IsIncompleteQuestObjectiveCreature(bot, state.CurrentQuest, creature->GetEntry());
    }), hazards.end());

    // Pick the hazard we are most deeply inside of (smallest distance - radius).
    float threatClearance = 0.0f;
    BotHazard::Hazard const* const threat = BotHazard::Worst(bot, hazards, BotHazard::MARGIN, threatClearance);

    if (!threat)
    {
        if (state.HazardAvoidActive)
        {
            state.HazardAvoidActive = false;
            state.HazardSource.Clear();
            BotEvent("Combat", "avoid", "hazard").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("what", "clear").Emit();
        }
        return false;
    }

    float safeX = 0.0f;
    float safeY = 0.0f;
    if (!BotHazard::GetEscapePoint(bot, *threat, BotHazard::MARGIN, BotHazard::BUFFER, safeX, safeY))
        return false;

    float const safeZ = bot->GetPositionZ();

    if (bot->HasUnitState(UNIT_STATE_CASTING))
    {
        Spell const* spell = bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        if (!spell)
            spell = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        BotEvent("Combat", "avoid", "hazard").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("what", "cancel_cast")
            .UInt("spell", spell ? spell->GetSpellInfo()->Id : 0u).Str("source", BotHazard::GetSourceName(*threat)).Emit();
        bot->InterruptNonMeleeSpells(false);
    }

    if (!state.HazardAvoidActive)
    {
        state.HazardAvoidActive = true;
        state.HazardSource = threat->Source->GetGUID();
        ++state.HazardAvoidCount;
        BotEvent("Combat", "avoid", "hazard").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("what", "avoiding")
            .Str("source", BotHazard::GetSourceName(*threat)).Real("radius", threat->Radius).Emit();

        // Do not run into the effect while chasing: break off for now. The
        // next DoKill tick re-engages once we are clear.
        if (bot->GetVictim())
            bot->AttackStop();
        if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
            bot->GetMotionMaster()->Remove(CHASE_MOTION_TYPE);
    }

    // MoveTo() is a no-op while already pathing to the same spot.
    MoveTo(bot, state, safeX, safeY, safeZ);
    return true;
}

namespace
{
    /// The step actions that work an objective in the world (the same list the step's travel/interact
    /// budget split reads as an objective leg).
    bool IsObjectiveLegAction(BotGuideAction action)
    {
        return action == BotGuideAction::Kill || action == BotGuideAction::Mob
            || action == BotGuideAction::Collect || action == BotGuideAction::Objective
            || action == BotGuideAction::Complete || action == BotGuideAction::Use
            || action == BotGuideAction::Cast || action == BotGuideAction::Click;
    }

    // A corpse lasts `Corpse.Decay.Normal` (300 s); the queue keeps one for 120 s.
    constexpr uint32 LOOT_QUEUE_MAX_MS = 120 * IN_MILLISECONDS;  // a corpse not reached by then is left
    constexpr float LOOT_QUEUE_RANGE = 60.0f;                    // ... and one farther than this
    constexpr float LOOT_REACH = 25.0f;                          // inside the loot manager's own 30 yd
    constexpr float LOOT_COVER = 28.0f;                          // where the bot stands covers a corpse
    constexpr uint32 LOOT_LEG_MAX_MS = 20 * IN_MILLISECONDS;     // a loot leg not done by then loots where it is
}

bool BotQuestMgr::IsGrabAndGoStep(State& state, BotGuideStep const& step)
{
    if (step.Action == BotGuideAction::Click && step.GameObjectId)
        return true;

    // "Needs one": the step's quest objective asks for an amount of 1 - by the guide's objective index,
    // else the objective its item or creature names.
    uint32 const questId = step.QuestId ? step.QuestId : ResolveStepQuest(state, step);
    Quest const* const quest = questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
    if (!quest)
        return false;
    QuestObjective const* objective = step.ObjectiveIndex >= 1 ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    if (!objective)
        for (QuestObjective const& candidate : quest->GetObjectives())
            if ((step.ItemId && candidate.Type == QUEST_OBJECTIVE_ITEM && uint32(candidate.ObjectID) == step.ItemId)
                || (step.NpcId && candidate.Type == QUEST_OBJECTIVE_MONSTER && uint32(candidate.ObjectID) == step.NpcId))
            {
                objective = &candidate;
                break;
            }
    if (!objective || objective->Amount != 1)
        return false;

    switch (step.Action)
    {
        // A Collect needing one: a gameobject's loot, or a single drop from a creature.
        case BotGuideAction::Collect:
            return (step.ItemId && HasGameObjectLootSource(step.ItemId)) || objective->Type == QUEST_OBJECTIVE_ITEM;
        // A Use or Cast needing one, and any other objective (a kill) that needs one.
        default:
            return true;
    }
}

bool BotQuestMgr::TargetLayerOwns(Player* bot) const
{
    State const* const state = bot ? FindState(bot->GetGUID()) : nullptr;
    return state && state->Layer.LastRunMs && getMSTimeDiff(state->Layer.LastRunMs, getMSTime()) < 1000;
}

std::string BotQuestMgr::DescribeTargetLayer(Player* bot) const
{
    State const* const state = bot ? FindState(bot->GetGUID()) : nullptr;
    if (!state)
        return std::string();
    return sBotTargetMgr->Describe(bot, state->Layer, state->LayerHints)
        + Trinity::StringFormat("\nloot queue: {} corpse(s)", state->PendingLoot.size());
}

bool BotQuestMgr::ForceLeave(Player* bot, std::string& error)
{
    State* const state = bot ? FindState(bot->GetGUID()) : nullptr;
    if (!state)
    {
        error = "the bot has no questing state";
        return false;
    }
    return sBotTargetMgr->ForceLeave(bot, state->Layer, state->LayerHints, error);
}

bool BotQuestMgr::GrindStillNeeded(Player* bot, State& state, BotGuideStep const& step) const
{
    if (step.Action == BotGuideAction::Ding)
        return step.DingLevel && bot->GetLevel() < step.DingLevel;

    int32 const delta = sConfigMgr->GetIntDefault("Bot.Questing.MaxTargetLevelDelta", MAX_TARGET_LEVEL_DELTA);
    if (delta < 0)
        return false;
    uint32 entry = 0;
    uint16 const targetLevel = GetStepTargetLevel(bot, state, step, entry);
    return targetLevel && int32(targetLevel) > int32(bot->GetLevel()) + delta;
}

uint32 BotQuestMgr::TargetHintKey(State& state, BotGuideStep const* step) const
{
    // A bound group's rows are worked as one (the cursor moves between them as each runs out of
    // targets), so they share one set of hints: keyed by the group's first row.
    if (!step)
        return UINT32_MAX;
    if (!step->Bound)
        return state.Step;
    uint32 first = 0;
    uint32 end = 0;
    BoundGroupRange(state, state.Step, first, end);
    return first;
}

void BotQuestMgr::BuildTargetHints(Player* bot, State& state, BotGuideStep const* step)
{
    BotTargetHints& hints = state.LayerHints;
    uint32 const cursor = TargetHintKey(state, step);
    if (hints.Step != cursor)
    {
        hints = BotTargetHints();
        hints.Step = cursor;
    }

    uint32 const now = getMSTime();
    // A Zygor `|invehicle` leg's objective is the seat, not a fight: the layer answers what attacks the bot
    // and leaves the objective area alone (12680's ride step engaged every mob in the Havenshire paddock - a Havenshire
    // Stallion among them - while Stable Master Kitrik 28683's patrol closed in).
    hints.ObjectiveLeg = step && !step->InVehicle && IsObjectiveLegAction(step->Action);
    // A step that acts at its point - a click, a use, a cast, or boarding an `|invehicle` leg's vehicle -
    // plays the approach lane planner near that point (BotTargetMgr: the lane's pullable mobs cleared from the edge,
    // an elite's reach waited out) instead of the objective area's sweep or the travelling block's walk-through.
    hints.Approach = step && !hints.Grinding && !bot->GetVehicleBase()
        && (step->InVehicle || step->Action == BotGuideAction::Click || step->Action == BotGuideAction::Use
            || step->Action == BotGuideAction::Cast);
    hints.Order = step ? step->Order : 0;
    // An objective row's kill hunt ends with its quest's objective: the creatures it handed the layer are not fought on.
    if (step && step->Action == BotGuideAction::Objective && state.ObjectiveKillStep == state.Step
        && state.ObjectiveKillRoute == state.Route && step->QuestId && bot->GetQuestStatus(step->QuestId) != QUEST_STATUS_INCOMPLETE)
        hints.Entries.clear();
    if (step && !hints.QuestId)
        hints.QuestId = ResolveStepQuest(state, *step);

    // A step that takes one thing and leaves plays grab_and_go - a click on a gameobject, or an
    // objective that needs exactly one (a gameobject's loot, a single drop or kill, one use or cast).
    if (!hints.GrabChecked)
    {
        hints.GrabChecked = true;
        hints.GrabAndGo = step && hints.ObjectiveLeg && IsGrabAndGoStep(state, *step);
    }

    // A kill step's named creature is the layer's objective from the step's first tick, not only once `DoKill` runs:
    // the routed trip to the guide point owns every tick until it arrives (`UpdateTravelPlan` returns first), and a
    // layer without the objective fights only what catches it on the way. 14222 Last Stand: the guide point is in
    // the middle of the cathedral's Frenzied Stalker pack, 73 yd from Crowley; a mage whose step opened into that trip
    // walked into the pack and died to 2-4 stalkers, one whose layer had the objective killed them at range from
    // beside Crowley, among the Northgate Rebels. An open objective only: a full row is `DoKill`'s to advance.
    // A bound kill row's are the same: the objective's own creature and the named creatures of its group's kill rows
    // for that objective, so an elite among them is the step's grab, not a non-objective elite to break off from.
    if (step && hints.Entries.empty() && step->NpcId
        && (step->Action == BotGuideAction::Kill || step->Action == BotGuideAction::Mob))
    {
        std::vector<uint32> entries;
        StepKillObjectiveEntries(bot, state, *step, entries);
        if (!entries.empty())
        {
            hints.Entries = std::move(entries);
            hints.QuestId = ResolveStepQuest(state, *step);
        }
    }
    // A kill row whose objective is sequenced behind an open objective credited by entering a spawned areatrigger hands
    // the layer no objective: the trip and EnterSequenceAreaTrigger walk into the trigger first, and a kill before its
    // credit credits nothing. Once the walk gave the trigger up for the step, the row's creatures are the layer's again.
    if (step && step->Action == BotGuideAction::Kill && !hints.Entries.empty()
        && !(state.SequenceTriggerStep == state.Step && state.SequenceTriggerGaveUp))
        if (AreaTriggerSpawn const* ahead = sBotGuideMgr->FindCreditAreaTrigger(bot, *step))
        {
            hints.Entries.clear();
            NoteSequenceTriggerWalk(bot, state, *step, ahead);
        }

    // The hunt point: the guide's coordinate, else the nearest spawn of the step's first objective.
    if (step && (hints.ObjectiveLeg || hints.Approach))
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        // An objective row hunting its quest's kill objective (`objective_kill`) has no camp at its point: the hunt
        // point is the nearest spawn of the creature.
        bool const objectiveHunt = state.ObjectiveKillStep == state.Step && state.ObjectiveKillRoute == state.Route
            && step->Action == BotGuideAction::Objective;
        if (!hints.PointTried && !objectiveHunt)
        {
            hints.PointTried = true;
            if (sBotGuideMgr->ResolveCoordinate(bot, *step, x, y, z))
            {
                hints.HasPoint = true;
                hints.X = x;
                hints.Y = y;
                hints.Z = z;
            }
        }
        if (!hints.HasPoint && !hints.SpawnTried && !hints.Entries.empty())
        {
            hints.SpawnTried = true;
            if (FindCreatureSpawn(bot, hints.Entries.front(), x, y, z))
            {
                hints.HasPoint = true;
                hints.X = x;
                hints.Y = y;
                hints.Z = z;
            }
        }
    }

    // The approach's alternative action points, every 2 s - an `|invehicle` leg's spellclick vehicles around
    // its point (the ones the bot's quest state binds first, as DriveVehicleLeg ranks them), a click step's gameobject
    // spawns around its point - and the guide's next point (the lane's exit leg). The lane planner picks among them.
    if (step && hints.Approach && hints.HasPoint && (!hints.ApproachTargetsMs || getMSTimeDiff(hints.ApproachTargetsMs, now) >= 2000))
    {
        hints.ApproachTargetsMs = now;
        hints.ApproachTargets.clear();
        hints.ApproachVehicle = false;
        float const toPoint = bot->GetExactDist2d(hints.X, hints.Y);
        float const searchYd = std::min(150.0f, toPoint + 50.0f);
        if (step->InVehicle && toPoint <= 150.0f)
        {
            uint32 const legQuest = step->QuestId ? step->QuestId : state.CurrentQuest;
            std::list<Creature*> creatures;
            bot->GetCreatureListWithEntryInGrid(creatures, 0, searchYd);
            std::vector<std::pair<bool, Creature*>> found;
            for (Creature* creature : creatures)
            {
                if (!creature->IsAlive() || !creature->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) || !bot->CanSeeOrDetect(creature)
                    || state.RideSkip.count(creature->GetGUID()) || creature->GetExactDist2d(hints.X, hints.Y) > 50.0f
                    || (creature->GetVehicleKit() && creature->GetVehicleKit()->IsVehicleInUse()))
                    continue;
                uint32 clickSpell = 0;
                for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(creature->GetEntry()))
                    if (info.IsFitToRequirements(bot, creature)
                        && sConditionMgr->IsObjectMeetingSpellClickConditions(creature->GetEntry(), info.spellId, bot, creature))
                    {
                        clickSpell = info.spellId;
                        break;
                    }
                // The leg's rides only: a click that seats on a vehicle, bound by a condition naming the quest.
                if (!clickSpell || !SpellClickSeatsOnVehicle(creature, clickSpell))
                    continue;
                bool bound = sConditionMgr->SpellClickEventConditionsNameQuest(creature->GetEntry(), clickSpell, legQuest);
                if (!bound && state.Route)
                    for (uint32 i = state.Step; i < state.Route->Steps.size() && i <= state.Step + 3 && !bound; ++i)
                    {
                        BotGuideStep const& row = state.Route->Steps[i];
                        if (row.SpellId && row.QuestId == legQuest
                            && std::find(std::begin(creature->m_spells), std::end(creature->m_spells), row.SpellId) != std::end(creature->m_spells))
                            bound = true;
                    }
                found.emplace_back(bound, creature);
            }
            bool const anyBound = std::any_of(found.begin(), found.end(), [](auto const& f) { return f.first; });
            for (auto const& [bound, creature] : found)
                if (bound || !anyBound)
                    hints.ApproachTargets.push_back(BotTargetHints::ApproachTarget{ creature->GetGUID(),
                        creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ() });
            hints.ApproachVehicle = !hints.ApproachTargets.empty();
        }
        else if (step->Action == BotGuideAction::Click && toPoint <= 150.0f)
        {
            // The spawns around the point that the click can still use: a chest this bot already emptied, or one
            // not ready to loot, is not where the step acts. With none close to the point (the guide's point lies
            // between scattered spawns) the spawns farther out are the action points, so the lane leads to an
            // object rather than to an empty point the click then walks away from.
            std::vector<uint32> const entries = step->GameObjectEntries();
            std::list<GameObject*> objects;
            bot->GetGameObjectListWithEntryInGrid(objects, 0, std::max(searchYd, toPoint + 60.0f));
            auto const usable = [&](GameObject* object)
            {
                if (!object->isSpawned() || std::find(entries.begin(), entries.end(), object->GetEntry()) == entries.end()
                    || !object->InSamePhase(bot) || object->IsInvisibleDueToDespawn(bot) || !BotLootMgr::ChestOpenableBy(bot, object))
                    return false;
                Loot const* loot = object->GetGoType() == GAMEOBJECT_TYPE_CHEST ? object->GetLootForPlayer(bot) : nullptr;
                return !loot || !loot->isLooted();
            };
            for (float const radius : { 25.0f, 60.0f })
            {
                for (GameObject* object : objects)
                    if (object->GetExactDist2d(hints.X, hints.Y) <= radius && usable(object))
                        hints.ApproachTargets.push_back(BotTargetHints::ApproachTarget{ object->GetGUID(),
                            object->GetPositionX(), object->GetPositionY(), object->GetPositionZ() });
                if (!hints.ApproachTargets.empty())
                    break;
            }
        }
        hints.HasExit = false;
        if (state.Route)
            for (uint32 i = state.Step + 1; i < state.Route->Steps.size() && i <= state.Step + 3 && !hints.HasExit; ++i)
            {
                BotGuideStep const& next = state.Route->Steps[i];
                float nx = 0.0f, ny = 0.0f, nz = 0.0f;
                if (next.HasCoordinate() && next.HasMapId && next.MapId == bot->GetMapId() && sBotGuideMgr->ResolveCoordinate(bot, next, nx, ny, nz)
                    && std::hypot(nx - hints.X, ny - hints.Y) > 5.0f)
                {
                    hints.HasExit = true;
                    hints.ExitX = nx;
                    hints.ExitY = ny;
                }
            }
    }

    // The walk to the quest's gossip NPC (ReenterQuestGossip) is the approach lane planner's, as a step's way in
    // to its action point is: the 198 yd from the Havenshire stable leg to Salanar dragged Citizens of Havenshire and
    // Scarlet Infantrymen (level 30) onto a level 9 bot. A ridden vehicle's passenger being killed is the step's hunt point
    // (an objective-area fight, not an approach: the approach block pulls no objectives). The guide's own point and
    // alternatives come back the tick after either ends.
    if (step && state.QuestGossipRoute == state.Route && state.QuestGossipStep == state.Step && state.QuestGossipAttempt == state.EvAttemptId
        && !state.QuestGossipDone && state.QuestGossipEntry)
    {
        Creature const* const npc = bot->FindNearestCreature(state.QuestGossipEntry, 40.0f);
        hints.Approach = !bot->GetVehicleBase();
        hints.HasPoint = true;
        hints.X = npc ? npc->GetPositionX() : state.QuestGossipX;
        hints.Y = npc ? npc->GetPositionY() : state.QuestGossipY;
        hints.Z = npc ? npc->GetPositionZ() : state.QuestGossipZ;
        hints.PointTried = false;
        hints.ApproachTargets.clear();
        hints.ApproachVehicle = false;
        hints.ApproachTargetsMs = 0;
        hints.HasExit = false;
    }
    else if (step && !state.KillPassenger.IsEmpty() && state.KillPassengerRoute == state.Route && state.KillPassengerStep == state.Step)
    {
        if (Creature const* const rider = ObjectAccessor::GetCreature(*bot, state.KillPassenger); rider && rider->IsAlive())
        {
            hints.Approach = false;
            hints.ObjectiveLeg = true;
            hints.HasPoint = true;
            hints.X = rider->GetPositionX();
            hints.Y = rider->GetPositionY();
            hints.Z = rider->GetPositionZ();
            hints.PointTried = false;
            hints.ApproachTargetsMs = 0;
        }
    }

    // The heading the approach corridor looks along: where the bot is walking, else the hunt point.
    hints.HasHeading = state.HasMoveTarget || hints.HasPoint;
    hints.HeadingX = state.HasMoveTarget ? state.MoveX : hints.X;
    hints.HeadingY = state.HasMoveTarget ? state.MoveY : hints.Y;

    // Sticky kills, refreshed on a timer (an objective that fills drops off the list) - but not
    // while a scripted event of this step holds the bot at its point.
    if (step && (!hints.StickyMs || getMSTimeDiff(hints.StickyMs, now) >= 2000))
    {
        hints.StickyMs = now;
        bool const eventHolding = step->HasScriptedEvent() && state.EventStep == step->Order && state.EventPhase == 1;
        if (eventHolding)
            hints.StickyEntries.clear();
        else
            CollectStickyEntries(bot, state, *step, hints.StickyEntries);
    }

    // What the step itself works on is never "in the way" (killing the creature a quest item is
    // used on loses the credit), and a bot an event holds at its point or an escort leads answers
    // its attackers only.
    hints.Protected.clear();
    // The quest NPC the bot walks to for its gossip is the step's own.
    if (step && state.QuestGossipRoute == state.Route && state.QuestGossipStep == state.Step && !state.QuestGossipDone && state.QuestGossipEntry)
        hints.Protected.push_back(state.QuestGossipEntry);
    if (step && step->NpcId && (step->Action == BotGuideAction::Use || step->Action == BotGuideAction::Cast
        || step->Action == BotGuideAction::Click || step->Action == BotGuideAction::Talk
        || step->Action == BotGuideAction::Target))
        hints.Protected.push_back(step->NpcId);
    // A `use` row of an item without a creature, whose own quest objective is an open MONSTER one: that creature is
    // what the item is used on (Ruby Spear 192436 on Jadzigeth 188447, quest 66123's kill), so the approach lane does
    // not hold off it as an elite blocker and the step's item use (TryUseQuestItemOnObjective) walks to it instead.
    if (step && !step->NpcId && step->ItemId && step->Action == BotGuideAction::Use && step->QuestId
        && step->ObjectiveIndex >= 1 && bot->GetQuestStatus(step->QuestId) == QUEST_STATUS_INCOMPLETE)
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(step->QuestId))
            if (QuestObjective const* objective = GetGuideQuestObjective(quest, step->ObjectiveIndex))
                if (objective->Type == QUEST_OBJECTIVE_MONSTER && objective->ObjectID > 0
                    && bot->GetQuestObjectiveData(*objective) < objective->Amount
                    && std::find(hints.Protected.begin(), hints.Protected.end(), uint32(objective->ObjectID)) == hints.Protected.end())
                    hints.Protected.push_back(uint32(objective->ObjectID));
    // A `use` row without a creature whose item spell's conditions name the creatures it works on
    // (46716 Ireroot Seeds -> 65455 -> the 2002-2005 sprites of quest 13946): those are the step's own targets too,
    // not trash for the layer to pull - the step's every tick went to fighting them and none to the seeds.
    // They are the whole bound group's, whichever of its rows the cursor is on (a `collect` row of the item the use
    // makes moves the cursor off the `use` row), and never kill objectives while that row's objective is open: an
    // objective entry handed to the layer by another row is dropped. An attacker among them is still fought, after
    // the item is used on it (UseConditionItemBeforeFight).
    if (step)
    {
        uint32 useQuest = 0;
        uint32 useSpell = 0;
        std::vector<uint32> useEntries;
        if (OpenConditionUseRow(bot, state, useQuest, useSpell, useEntries))
            for (uint32 entry : useEntries)
            {
                if (std::find(hints.Protected.begin(), hints.Protected.end(), entry) == hints.Protected.end())
                    hints.Protected.push_back(entry);
                hints.Entries.erase(std::remove(hints.Entries.begin(), hints.Entries.end(), entry), hints.Entries.end());
                hints.StickyEntries.erase(std::remove(hints.StickyEntries.begin(), hints.StickyEntries.end(), entry),
                    hints.StickyEntries.end());
            }
    }
    hints.EventActors = ScriptedEventActorEntries(bot, state, step);
    StepGroupEntries(state, hints.GroupNpcs, hints.GroupKills);
    hints.HoldPosition = (step && step->HasScriptedEvent() && state.EventStep == step->Order && state.EventPhase == 1)
        || bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == FOLLOW_MOTION_TYPE;

    hints.Grinding = step && state.GrindStep == state.Step && GrindStillNeeded(bot, state, *step);
    if (hints.Grinding)
    {
        hints.GrindX = state.GrindX;
        hints.GrindY = state.GrindY;
        hints.GrindRadius = std::max(10.0f, sConfigMgr->GetFloatDefault("Bot.Questing.GrindRadius", GRIND_RADIUS_DEFAULT));
    }
}

void BotQuestMgr::ForgetObjectiveRow(State& state)
{
    BotTargetHints& hints = state.LayerHints;
    if (hints.RowEntries.erase(state.Step))
    {
        std::vector<uint32> wanted;
        for (auto const& [row, rowEntries] : hints.RowEntries)
            for (uint32 entry : rowEntries)
                if (std::find(wanted.begin(), wanted.end(), entry) == wanted.end())
                    wanted.push_back(entry);
        hints.Entries = std::move(wanted);
    }
}

bool BotQuestMgr::HandObjectivesToLayer(Player* bot, State& state, std::vector<uint32> const& entries, uint32 questId, uint32 itemId)
{
    BotGuideStep const* const step = state.Route && state.Step < state.Route->Steps.size()
        ? &state.Route->Steps[state.Step] : nullptr;
    uint32 const key = TargetHintKey(state, step);

    BotTargetHints& hints = state.LayerHints;
    if (hints.Step != key)
    {
        hints = BotTargetHints();
        hints.Step = key;
    }

    // A bound group's entries are the union of its rows' own (a row that is done drops its share,
    // `ForgetObjectiveRow`); a plain step's are its own.
    std::vector<uint32> wanted = entries;
    if (step && step->Bound)
    {
        hints.RowEntries[state.Step] = entries;
        wanted.clear();
        for (auto const& [row, rowEntries] : hints.RowEntries)
            for (uint32 entry : rowEntries)
                if (std::find(wanted.begin(), wanted.end(), entry) == wanted.end())
                    wanted.push_back(entry);
    }
    bool const fresh = hints.Entries != wanted;
    hints.Entries = std::move(wanted);
    hints.QuestId = questId;
    hints.ItemId = itemId;
    if (!fresh)
        return false;
    hints.SpawnTried = false;

    // The layer decided this tick without them: let it decide again with them.
    return RunTargetLayer(bot, state, step);
}

bool BotQuestMgr::WalkableObjective(Player* bot, State& state, Creature* creature)
{
    if (!creature)
        return false;
    bool const layerHolds = state.Layer.Excluded.count(creature->GetGUID()) != 0;
    bool const walkRefused = !layerHolds && state.WalkBlockedStep == state.Step && state.WalkBlocked.count(creature->GetGUID()) != 0;
    bool const botHolds = !layerHolds && !walkRefused && BotAI::HoldsUnreachable(bot, creature->GetGUID());
    // A creature hovering high over the floor below it (a flying spawn over a valley) is above any ground a walk
    // reaches: the walk ends under it, out of reach, and stalls there. One that comes down is walkable again.
    float airborne = 0.0f;
    if (!layerHolds && !botHolds && !walkRefused)
    {
        float const floor = creature->GetMap()->GetHeight(creature->GetPhaseShift(), creature->GetPositionX(),
            creature->GetPositionY(), creature->GetPositionZ() + 0.5f, true, 400.0f);
        float const above = creature->GetPositionZ() - floor;
        if (floor > INVALID_HEIGHT && above > BOT_OBJECTIVE_AIRBORNE_HEIGHT)
            airborne = above;
        else if (floor <= INVALID_HEIGHT && creature->IsFlying())
            airborne = BOT_OBJECTIVE_AIRBORNE_HEIGHT;
        // No floor under it at all and far off the bot's height (a creature fallen through the world): no walk reaches it.
        else if (floor <= INVALID_HEIGHT && std::fabs(creature->GetPositionZ() - bot->GetPositionZ()) > BOT_OBJECTIVE_AIRBORNE_HEIGHT)
            airborne = std::fabs(creature->GetPositionZ() - bot->GetPositionZ());
    }
    // A creature on a perch high above the navmesh the bot stands on (a spire top, a ledge): the navmesh path toward
    // it ends far below it. The answer is kept a few seconds per creature, longer while it stays where it was.
    float perch = 0.0f;
    if (!layerHolds && !botHolds && !walkRefused && airborne <= 0.0f && !bot->IsFlying())
    {
        uint32 const now = getMSTime();
        State::ObjectiveReach& reach = state.ObjectiveReachCache[creature->GetGUID()];
        if (!reach.CheckedMs || getMSTimeDiff(reach.CheckedMs, now) >= 5000
            || creature->GetExactDist(reach.X, reach.Y, reach.Z) > 5.0f)
        {
            reach.CheckedMs = now;
            reach.X = creature->GetPositionX();
            reach.Y = creature->GetPositionY();
            reach.Z = creature->GetPositionZ();
            reach.Below = 0.0f;
            PathGenerator path(bot);
            path.CalculatePath(reach.X, reach.Y, reach.Z, false);
            Movement::PointsArray const& points = path.GetPath();
            // No navmesh polygon near the creature (a spire top far above the mesh): the generator returns a straight
            // shortcut that ends on the creature itself. The walk still ends on the mesh below, so the creature's
            // height over the bot is how far under it the walk ends.
            if (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_SHORTCUT))
            {
                float const below = reach.Z - bot->GetPositionZ();
                if (below > BOT_OBJECTIVE_PERCH_HEIGHT)
                    reach.Below = below;
            }
            else if (!points.empty())
            {
                G3D::Vector3 const& end = points.back();
                float const below = reach.Z - end.z;
                if (below > BOT_OBJECTIVE_PERCH_HEIGHT && creature->GetExactDist(end.x, end.y, end.z) > BOT_OBJECTIVE_PERCH_HEIGHT)
                    reach.Below = below;
            }
        }
        perch = reach.Below;
    }
    if (!layerHolds && !botHolds && !walkRefused && airborne <= 0.0f && perch <= 0.0f)
        return true;
    char const* const heldBy = layerHolds ? "target_layer" : walkRefused ? "walk_refused" : botHolds ? "bot" : airborne > 0.0f ? "airborne" : "perch";

    if (state.UnreachableSkipStep != state.Step)
    {
        state.UnreachableSkipStep = state.Step;
        state.UnreachableSkipped.clear();
    }
    if (state.UnreachableSkipped.insert(creature->GetGUID()).second)
    {
        GuideEv("step", "skip_unreachable", bot, state).UInt("entry", creature->GetEntry()).UInt("spawn", creature->GetSpawnId())
            .Str("guid", creature->GetGUID().ToString()).Str("held_by", heldBy).Real("above_floor", airborne).Real("above_path_end", perch)
            .Real("distance", bot->GetDistance(creature)).Real("x", creature->GetPositionX()).Real("y", creature->GetPositionY())
            .Real("z", creature->GetPositionZ()).Emit();
        BOT_QUEST_DIAG(bot, state, "skipping objective '" + creature->GetName() + "' (entry " + std::to_string(creature->GetEntry())
            + ", spawn " + std::to_string(creature->GetSpawnId()) + "): "
            + (airborne > 0.0f ? Trinity::StringFormat("it hovers {:.0f} yd above the floor under it", airborne)
                : perch > 0.0f ? Trinity::StringFormat("the navmesh path toward it ends {:.0f} yd below it", perch)
                : walkRefused ? std::string("the walk toward it was refused")
                : std::string("the ") + (layerHolds ? "target layer" : "bot") + " holds it unreachable")
            + ", the step does not walk to it",
            Trinity::StringFormat("({:.0f}, {:.0f}, {:.0f}) {} yd away", creature->GetPositionX(), creature->GetPositionY(),
                creature->GetPositionZ(), uint32(bot->GetDistance(creature))));
    }
    return false;
}

void BotQuestMgr::ApproachUnfoughtObjective(Player* bot, State& state, Creature* target)
{
    float const distance = bot->GetDistance(target);
    std::string const what = "'" + target->GetName() + "' (entry " + std::to_string(target->GetEntry()) + ")";
    if (distance > BOT_APPROACH_RANGE * 0.5f)
    {
        BOT_QUEST_DIAG(bot, state, "walking to objective " + what + " the target layer has not engaged ("
            + BotSituationName(state.Layer.Situation) + ")", std::to_string(uint32(distance)) + " yd away");
        MoveTo(bot, state, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        return;
    }

    // The target layer decides nothing for an airborne bot that nothing attacks (RunTargetLayer), so a bot that
    // stops here in the air hovers over the objective and never engages it. It lands first: a flight converging on
    // the objective runs on, a flight heading elsewhere stops, and a finished one comes straight down
    // (HoldForLanding); on the ground the layer engages.
    if (bot->IsFlying() && !bot->IsInFlight() && !bot->GetVehicle() && !bot->GetTransport() && bot->getAttackers().empty())
    {
        BOT_QUEST_DIAG(bot, state, "landing beside objective " + what + ": the target layer does not engage from the air",
            Trinity::StringFormat("{} yd away, {:.1f} yd up", uint32(distance),
                bot->GetPositionZ() - bot->GetMap()->GetHeight(bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(),
                    bot->GetPositionZ() + 0.5f, true, 200.0f)));
        if (!bot->movespline->Finalized())
        {
            G3D::Vector3 const& end = bot->movespline->FinalDestination();
            if (target->GetExactDist2d(end.x, end.y) > BOT_APPROACH_RANGE * 0.5f)
                bot->StopMoving();
            return;
        }
        if (HoldForLanding(bot, state))
            return;
    }

    if (bot->isMoving())
        bot->StopMoving();
    state.HasMoveTarget = false;
    BOT_QUEST_DIAG(bot, state, "waiting beside objective " + what + ": it is not the bot's to fight yet (tapped, or in another fight)",
        std::to_string(uint32(distance)) + " yd away");
}

bool BotQuestMgr::ServeLootQueue(Player* bot, State& state)
{
    // A corpse the engaged-target bookkeeping never saw die (a damage-over-time or area kill, a creature that
    // attacked the bot and was fought by the rotation's own target) is queued once the bot is out of combat.
    uint32 const scanNow = getMSTime();
    if (!bot->IsInCombat() && getMSTimeDiff(state.LootScanMs, scanNow) >= 1000)
    {
        state.LootScanMs = scanNow;
        std::list<Creature*> nearby;
        bot->GetCreatureListWithEntryInGrid(nearby, 0, LOOT_COVER);
        for (Creature* corpse : nearby)
        {
            if (corpse->IsAlive() || !bot->isAllowedToLoot(corpse))
                continue;
            Loot const* loot = corpse->GetLootForPlayer(bot);
            if (!loot || loot->isLooted())
                continue;
            if (std::ranges::find(state.LootScanQueued, corpse->GetGUID()) != state.LootScanQueued.end())
                continue;   // queued once already: a corpse the queue dropped (nothing in it could be opened) stays dropped
            if (state.LootScanQueued.size() >= 64)
                state.LootScanQueued.erase(state.LootScanQueued.begin());
            state.LootScanQueued.push_back(corpse->GetGUID());
            if (std::none_of(state.PendingLoot.begin(), state.PendingLoot.end(),
                [&](std::pair<ObjectGuid, uint32> const& entry) { return entry.first == corpse->GetGUID(); }))
                state.PendingLoot.emplace_back(corpse->GetGUID(), scanNow);
        }
    }

    if (state.PendingLoot.empty() || bot->IsInCombat())
    {
        // A fight (or an empty queue) ends a loot leg; the next lull plans afresh.
        state.LootLegActive = false;
        return false;
    }

    uint32 const now = getMSTime();
    Creature* nearest = nullptr;
    float nearestDistance = 0.0f;
    std::vector<Creature*> corpses;
    for (auto itr = state.PendingLoot.begin(); itr != state.PendingLoot.end();)
    {
        Creature* const corpse = ObjectAccessor::GetCreature(*bot, itr->first);
        float const distance = corpse ? bot->GetDistance(corpse) : 0.0f;
        if (!corpse || corpse->IsAlive() || !bot->isAllowedToLoot(corpse)
            || getMSTimeDiff(itr->second, now) > LOOT_QUEUE_MAX_MS || distance > LOOT_QUEUE_RANGE)
        {
            itr = state.PendingLoot.erase(itr);
            continue;
        }
        corpses.push_back(corpse);
        if (!nearest || distance < nearestDistance)
        {
            nearest = corpse;
            nearestDistance = distance;
        }
        ++itr;
    }
    if (!nearest)
    {
        state.LootLegActive = false;
        return false;
    }

    if (!sConfigMgr->GetBoolDefault("Bot.Loot.Area", true))
    {
        // One corpse per tick, nearest first, walking to each one out of reach.
        if (nearestDistance > LOOT_REACH)
        {
            BOT_QUEST_DIAG(bot, state, "walking to loot '" + nearest->GetName() + "' (entry " + std::to_string(nearest->GetEntry()) + ")",
                std::to_string(uint32(nearestDistance)) + " yd away");
            MoveTo(bot, state, nearest->GetPositionX(), nearest->GetPositionY(), nearest->GetPositionZ());
            return true;
        }

        // The same looting the step's own kill gets (`LootKilledTarget`): the item objective credit and
        // the emptied hunt spawn.
        ObjectGuid const saved = state.AttackTarget;
        state.AttackTarget = nearest->GetGUID();
        LootKilledTarget(bot, state);
        state.AttackTarget = saved == nearest->GetGUID() ? ObjectGuid::Empty : saved;
        state.PendingLoot.erase(std::remove_if(state.PendingLoot.begin(), state.PendingLoot.end(),
            [&](std::pair<ObjectGuid, uint32> const& entry) { return entry.first == nearest->GetGUID(); }), state.PendingLoot.end());
        return true;
    }

    // Area loot. The leg under way: the yards it walked since the last tick.
    float const bx = bot->GetPositionX();
    float const by = bot->GetPositionY();
    if (state.LootLegActive)
    {
        float const moved = std::sqrt((bx - state.LootLegLastX) * (bx - state.LootLegLastX)
            + (by - state.LootLegLastY) * (by - state.LootLegLastY));
        if (moved < 20.0f)
            state.LootLegYards += moved;
        state.LootLegLastX = bx;
        state.LootLegLastY = by;
    }

    // The stand spot: the candidate within LOOT_REACH of the most queued corpses, the nearest one
    // on a tie. Candidates are each corpse, the point short of each corpse by LOOT_REACH on the
    // line from the bot, and the midpoint of each pair.
    auto coverAt = [&](float x, float y, float z, float reach)
    {
        uint32 n = 0;
        for (Creature* corpse : corpses)
            if (corpse->GetExactDist(x, y, z) <= reach)
                ++n;
        return n;
    };
    struct Spot { float x, y, z; };
    std::vector<Spot> candidates;
    for (size_t i = 0; i < corpses.size(); ++i)
    {
        Creature* const a = corpses[i];
        candidates.push_back({ a->GetPositionX(), a->GetPositionY(), a->GetPositionZ() });
        float const d = bot->GetExactDist2d(a);
        if (d > LOOT_REACH)
        {
            float const f = (d - (LOOT_REACH - 2.0f)) / d;
            Spot spot{ bx + (a->GetPositionX() - bx) * f, by + (a->GetPositionY() - by) * f,
                bot->GetPositionZ() + (a->GetPositionZ() - bot->GetPositionZ()) * f };
            bot->UpdateAllowedPositionZ(spot.x, spot.y, spot.z);
            candidates.push_back(spot);
        }
        for (size_t j = i + 1; j < corpses.size(); ++j)
        {
            Creature* const b = corpses[j];
            Spot spot{ (a->GetPositionX() + b->GetPositionX()) / 2.0f, (a->GetPositionY() + b->GetPositionY()) / 2.0f,
                (a->GetPositionZ() + b->GetPositionZ()) / 2.0f };
            bot->UpdateAllowedPositionZ(spot.x, spot.y, spot.z);
            candidates.push_back(spot);
        }
    }
    Spot best{ bx, by, bot->GetPositionZ() };
    uint32 bestCount = 0;
    float bestDistance = 0.0f;
    for (Spot const& spot : candidates)
    {
        uint32 const n = coverAt(spot.x, spot.y, spot.z, LOOT_REACH);
        float const d = bot->GetExactDist(spot.x, spot.y, spot.z);
        if (n > bestCount || (n == bestCount && d < bestDistance))
        {
            best = spot;
            bestCount = n;
            bestDistance = d;
        }
    }

    // Where the bot stands already covers the chosen set (or the leg is spent): one pass, here.
    uint32 const legs = state.LootLegActive ? 1 : 0;
    bool const legSpent = state.LootLegActive && getMSTimeDiff(state.LootLegStartMs, now) > LOOT_LEG_MAX_MS;
    if (coverAt(bx, by, bot->GetPositionZ(), LOOT_COVER) >= bestCount || legSpent)
    {
        float const yards = state.LootLegActive ? state.LootLegYards : 0.0f;
        state.LootLegActive = false;
        if (bot->isMoving())
            bot->StopMoving();
        state.HasMoveTarget = false;
        if (!RunLootPass(bot, state, legs, yards, "lull"))
        {
            // Nothing in reach could be opened from here: those corpses are dropped, never re-walked.
            state.PendingLoot.erase(std::remove_if(state.PendingLoot.begin(), state.PendingLoot.end(),
                [&](std::pair<ObjectGuid, uint32> const& entry)
                {
                    Creature* const corpse = ObjectAccessor::GetCreature(*bot, entry.first);
                    return !corpse || corpse->GetExactDist(bx, by, bot->GetPositionZ()) <= LOOT_COVER || legSpent;
                }), state.PendingLoot.end());
        }
        return true;
    }

    // One leg to the stand spot.
    if (!state.LootLegActive)
    {
        state.LootLegActive = true;
        state.LootLegStartMs = now;
        state.LootLegYards = 0.0f;
        state.LootLegLastX = bx;
        state.LootLegLastY = by;
    }
    BOT_QUEST_DIAG(bot, state, "walking to a loot spot",
        Trinity::StringFormat("{} queued corpse(s) within {:.0f} yd of it, {:.0f} yd away", bestCount, LOOT_REACH, bestDistance));
    if (MoveToArriving(bot, state, best.x, best.y, best.z, 2.0f) == BotMoveOutcome::Arrived)
    {
        // Standing on the spot without covering the set (a height difference): loot what is in reach.
        float const yards = state.LootLegYards;
        state.LootLegActive = false;
        state.HasMoveTarget = false;
        if (!RunLootPass(bot, state, 1, yards, "lull"))
            state.PendingLoot.erase(std::remove_if(state.PendingLoot.begin(), state.PendingLoot.end(),
                [&](std::pair<ObjectGuid, uint32> const& entry)
                {
                    Creature* const corpse = ObjectAccessor::GetCreature(*bot, entry.first);
                    return !corpse || corpse->GetExactDist(best.x, best.y, best.z) <= LOOT_COVER;
                }), state.PendingLoot.end());
    }
    return true;
}

uint32 BotQuestMgr::RunLootPass(Player* bot, State& state, uint32 legs, float yards, char const* why)
{
    // Every queued corpse within the core's loot range, nearest first.
    std::vector<Creature*> inReach;
    for (auto const& [guid, diedMs] : state.PendingLoot)
        if (Creature* const corpse = ObjectAccessor::GetCreature(*bot, guid))
            if (!corpse->IsAlive() && bot->IsWithinDist(corpse, 30.0f))
                inReach.push_back(corpse);
    std::sort(inReach.begin(), inReach.end(),
        [&](Creature* a, Creature* b) { return bot->GetExactDistSq(a) < bot->GetExactDistSq(b); });

    std::vector<Creature*> opened;
    sBotLootMgr->LootCreatures(bot, inReach, opened);
    if (opened.empty())
        return 0;

    for (Creature* corpse : opened)
    {
        BotEvent("Items", "loot", "looted").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("from", "creature")
            .UInt("entry", corpse->GetEntry()).UInt("guid", corpse->GetGUID().GetCounter()).Str("name", corpse->GetName())
            .UInt("quest", 0).UInt("item", 0).Emit();
        NoteLootedCorpse(bot, state, corpse);
        if (state.AttackTarget == corpse->GetGUID())
            state.AttackTarget.Clear();
    }
    state.PendingLoot.erase(std::remove_if(state.PendingLoot.begin(), state.PendingLoot.end(),
        [&](std::pair<ObjectGuid, uint32> const& entry)
        {
            return std::any_of(opened.begin(), opened.end(), [&](Creature* corpse) { return corpse->GetGUID() == entry.first; });
        }), state.PendingLoot.end());

    BotEvent("Items", "loot", "pass").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
        .UInt("corpses", opened.size()).UInt("legs", legs).Real("yards", yards).Str("why", why).Emit();
    return uint32(opened.size());
}

bool BotQuestMgr::RunTargetLayer(Player* bot, State& state, BotGuideStep const* step)
{
    BotPerf::Scope const perfScope(BotPerf::Id::QuestTargetLayer);
    // The yards a fighting stint walks (a vehicle or a flight path is not walking).
    sBotTargetMgr->Odometer(bot, state.Layer, !bot->GetVehicle() && !bot->IsInFlight() && !bot->IsFlying());

    // Riding a vehicle, on a flight path, airborne and unbothered, or mid-cast: nothing to decide.
    if (bot->GetVehicle() || bot->IsInFlight() || (bot->IsFlying() && bot->getAttackers().empty())
        || bot->HasUnitState(UNIT_STATE_CASTING))
        return false;

    uint32 const now = getMSTime();
    state.LayerFightOrRest = false;
    BuildTargetHints(bot, state, step);

    // Feign Death (the leaving kit's escape) holds the bot down (`UNIT_STATE_DIED`) until it is cancelled -
    // a player cancels it by moving. Once its threat drop has emptied the attacker list, the bot stands and walks on.
    if (bot->HasAuraType(SPELL_AURA_FEIGN_DEATH) && bot->getAttackers().empty())
    {
        bot->RemoveAurasByType(SPELL_AURA_FEIGN_DEATH);
        bot->SetStandState(UNIT_STAND_STATE_STAND);
        state.HasMoveTarget = false;
        BotEvent("Combat", "retreat", "feign_death_end").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Emit();
    }

    // The creature the layer engaged has died: its corpse joins the loot queue, the kill is the
    // step's progress (the watchdog is refreshed), and a grind counts it.
    if (!state.Layer.Target.IsEmpty())
    {
        Creature* const previous = ObjectAccessor::GetCreature(*bot, state.Layer.Target);
        if (!previous || !previous->IsAlive())
        {
            if (previous)
            {
                sBotTargetMgr->NoteKill(state.Layer);
                if (std::none_of(state.PendingLoot.begin(), state.PendingLoot.end(),
                    [&](std::pair<ObjectGuid, uint32> const& entry) { return entry.first == previous->GetGUID(); }))
                    state.PendingLoot.emplace_back(previous->GetGUID(), now);
                // A corpse holding an item a quest still needs, in reach, is looted now
                // with no walking - in the same pass as every other queued corpse in reach.
                if (sConfigMgr->GetBoolDefault("Bot.Loot.Area", true) && bot->IsWithinDist(previous, LOOT_COVER)
                    && BotLootMgr::HoldsNeededQuestItem(bot, previous, state.LayerHints.ItemId))
                    RunLootPass(bot, state, 0, 0.0f, "quest_item");
                // An objective's death is the step's progress; clearing the way to it is not, so
                // trash that keeps respawning cannot hold the step's watchdog off forever.
                if (state.Layer.TargetIsObjective)
                    RefreshStepBudget(state, now);
                if (state.GrindStep == state.Step)
                {
                    ++state.GrindKills;
                    BotEvent("Combat", "target", "grind").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("what", "kill")
                        .UInt("kills", state.GrindKills).Str("name", previous->GetName()).UInt("entry", previous->GetEntry())
                        .UInt("level", uint32(bot->GetLevel())).Emit();
                }
            }
            if (state.AttackTarget == state.Layer.Target)
                state.AttackTarget.Clear();
            state.Layer.Target.Clear();
        }
    }

    // Nothing on the bot: the corpses before the next pull.
    if (bot->getAttackers().empty() && ServeLootQueue(bot, state))
    {
        if (state.GrindStep == state.Step)
            state.GrindNoMobMs = 0;
        return true;
    }

    state.LayerHints.EvAttemptId = state.EvAttemptId;
    state.LayerHints.EvTripId = state.Trip.EvTripId;
    BotTargetDecision const decision = sBotTargetMgr->Decide(bot, state.Layer, state.LayerHints);

    // The leaving phase replaces a retreat in flight (both walk away; only one may steer).
    if (state.Layer.Leaving && state.RetreatActive)
    {
        BotEvent("Combat", "retreat", "end").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
            .Str("ended_by", "leaving").UInt("ms", now - state.RetreatStartMs).Real("hp", bot->GetHealthPct())
            .UInt("attackers", uint32(bot->getAttackers().size())).Bool("in_combat", bot->IsInCombat()).Emit();
        state.RetreatActive = false;
    }

    // The `Bot.Target.Grab.MaxBreakOffs`-th break-off on this grab_and_go step has ended: the step goes
    // down the step-failure path (a relog and one retry, then the stop).
    if (state.Layer.BreakOffsSpent)
    {
        state.Layer.BreakOffsSpent = false;
        if (step && state.Layer.BreakOffStep == state.LayerHints.Step)
        {
            uint32 const questId = ResolveStepQuest(state, *step);
            std::string const detail = Trinity::StringFormat("broke off {} time(s) at this {} step ({}): an attacker "
                "above Bot.Target.MaxLevelAbove or a non-objective elite while solo, max level diff {}",
                state.Layer.BreakOffs, state.Layer.LeaveReason == "travel_break_off" ? "travelling" : "grab_and_go",
                ActionName(step->Action), state.Layer.LeaveMaxLevelDiff);
            state.Layer.BreakOffs = 0;
            state.Layer.BreakOffStep = UINT32_MAX;
            if (questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE)
                RecordProblem(bot, state, questId, PROBLEM_STEP_BREAK_OFFS, detail);
            // A solo bot outclassed by non-objective elites or over-level attackers leaves the quest for good: it is
            // given up, its steps and its dependents' are skipped, the log slot is freed and the set persists
            // with the route cursor. A group's break-off keeps the step-failure path.
            if (!bot->GetGroup() && questId && bot->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE
                && !state.Layer.BreakOffAttackers.empty())
            {
                std::string elites;
                for (auto const& [entry, label] : state.Layer.BreakOffAttackers)
                    elites += Trinity::StringFormat("{}{} ({})", elites.empty() ? "" : ", ", entry, label);
                std::string const why = Trinity::StringFormat("the solo bot is outclassed by [{}]: {}", elites, detail);
                state.Layer.BreakOffAttackers.clear();
                state.Layer.BreakOffAttackersStep = UINT32_MAX;
                GuideEv("quest", "given_up", bot, state).UInt("quest", questId).Str("reason", PROBLEM_STEP_BREAK_OFFS)
                    .Str("then", "skip_quest").Str("elites", elites).Str("detail", why).Emit();
                state.GivenUpQuests.emplace(questId, State::GiveUpNote{ questId, PROBLEM_STEP_BREAK_OFFS });
                LeaveGivenUpQuest(bot, state, questId);
                AbandonLogQuest(bot, questId, why);
                SaveRouteCursor(bot, state);
                return true;
            }
            FailStep(bot, state, questId, PROBLEM_STEP_BREAK_OFFS, detail);
            return true;
        }
    }

    // A grind's "no mob" clock runs only on ticks the layer had nothing to do (a rest or a loot walk
    // is not an empty grind area).
    if (decision.Verb != BotTargetDecision::Kind::Yield && state.GrindStep == state.Step)
        state.GrindNoMobMs = 0;
    switch (decision.Verb)
    {
        case BotTargetDecision::Kind::Engage:
        {
            state.AttackTarget = decision.Target->GetGUID();
            state.LayerFightOrRest = true;
            if (state.RestActive)
                state.RestExit = "engage";
            // One of the open condition `use` row's creatures that attacked the bot gets the item before the fight.
            if (UseConditionItemBeforeFight(bot, state, decision.Target))
            {
                state.LayerFightOrRest = true;
                return true;
            }
            // The use row's action bar spell credits on its hit: it is cast at the creature before the fight kills it.
            if (UseOverrideBarBeforeFight(bot, state, decision.Target))
                return true;
            bool const item = decision.IsObjective && state.LayerHints.ItemId;
            EngageObjectiveCreature(bot, state, decision.Target, decision.IsObjective ? state.LayerHints.QuestId : 0,
                item ? state.LayerHints.ItemId : 0, !item);
            return true;
        }
        case BotTargetDecision::Kind::Rest:
            // A refused rest (a harmful spot, no safe point) falls through as a Yield.
            if (RestInPlace(bot, state, decision.RestPct, decision.RestMana, decision.RestReady))
            {
                state.LayerFightOrRest = true;
                return true;
            }
            break;
        case BotTargetDecision::Kind::Hold:
            // Held in a fight, the bot does not chase what stands in the hold creature's reach.
            if (decision.StopAttack && bot->GetVictim())
                StopCombat(bot, state);
            if (bot->isMoving())
                bot->StopMoving();
            state.HasMoveTarget = false;
            return true;
        case BotTargetDecision::Kind::Walk:
            // The approach lane goes round a block through a detour point; the step walks on from there.
            if (bot->GetVictim())
                StopCombat(bot, state);
            MoveToArriving(bot, state, decision.WalkX, decision.WalkY, decision.WalkZ, 2.0f, /*allowFly*/ false, "approach");
            return true;
        case BotTargetDecision::Kind::Yield:
            break;
    }

    // Yielded: a victim the layer no longer wants is let go - a pick it dropped, or an attacker a
    // travelling bot outruns instead of answering.
    if (bot->GetVictim())
        StopCombat(bot, state);

    // A break-off walks away from what is on the bot (the step would walk it into the grab); a
    // leaving after the grab yields to the next step, which walks on.
    bool const travelLeave = state.Layer.Leaving && state.Layer.LeaveReason == "travel_break_off";
    if (state.Layer.Leaving && (state.Layer.LeaveReason == "break_off" || travelLeave))
    {
        if (now >= state.Layer.LeaveMoveMs)
        {
            state.Layer.LeaveMoveMs = now + BOT_RETREAT_REAIM_MS;
            float centreX = 0.0f;
            float centreY = 0.0f;
            uint32 count = 0;
            for (Unit* attacker : bot->getAttackers())
                if (attacker && attacker->IsAlive())
                {
                    // A travelling break-off sheds the chase at the creature's leash from its home: away from the home.
                    float ax = attacker->GetPositionX();
                    float ay = attacker->GetPositionY();
                    if (Creature* const creature = attacker->ToCreature(); creature && travelLeave)
                        creature->GetHomePosition().GetPosition(ax, ay);
                    centreX += ax;
                    centreY += ay;
                    ++count;
                }
            float dirX = count ? bot->GetPositionX() - centreX / float(count) : 0.0f;
            float dirY = count ? bot->GetPositionY() - centreY / float(count) : 0.0f;
            float const length = std::sqrt(dirX * dirX + dirY * dirY);
            if (length < 0.5f)
            {
                // On top of it: away from the grab point's step, else straight on.
                dirX = std::cos(bot->GetOrientation());
                dirY = std::sin(bot->GetOrientation());
            }
            else
            {
                dirX /= length;
                dirY /= length;
            }
            float x = 0.0f;
            float y = 0.0f;
            float z = 0.0f;
            float const distance = sConfigMgr->GetFloatDefault("Bot.Target.Leave.ClearYd", 40.0f) + 10.0f;
            PickRetreatPoint(bot, dirX, dirY, distance, /*avoidIdeal*/ false, x, y, z, dirX, dirY);
            state.HasMoveTarget = false;
            MoveTo(bot, state, x, y, z);
        }
        return true;
    }
    return false;
}

void BotQuestMgr::StepKillObjectiveEntries(Player* bot, State& state, BotGuideStep const& step, std::vector<uint32>& entries) const
{
    entries.clear();
    if (step.Action != BotGuideAction::Kill && step.Action != BotGuideAction::Mob)
        return;
    uint32 const questId = ResolveStepQuest(state, step);
    if (!questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return;

    auto const add = [&entries](uint32 entry)
    {
        if (entry && std::ranges::find(entries, entry) == entries.end())
            entries.push_back(entry);
    };
    for (uint32 entry : step.NpcEntries())
        add(entry);
    if (step.QuestId != questId || step.ObjectiveIndex < 1)
        return;
    Quest const* const quest = sObjectMgr->GetQuestTemplate(questId);
    QuestObjective const* const objective = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
    if (!objective)
        return;
    if (IsGuideQuestObjectiveDone(bot, questId, *objective))
    {
        entries.clear();
        return;
    }
    if (objective->Type == QUEST_OBJECTIVE_MONSTER && objective->ObjectID > 0
        && sObjectMgr->GetCreatureTemplate(uint32(objective->ObjectID)))
        add(uint32(objective->ObjectID));
    if (!state.Route)
        return;
    std::vector<BotGuideStep> const& steps = state.Route->Steps;
    for (BotGuideStep const& row : steps)
        if (row.Order == step.Order && &row != &step && row.QuestId == step.QuestId && row.ObjectiveIndex == step.ObjectiveIndex
            && (row.Action == BotGuideAction::Kill || row.Action == BotGuideAction::Mob))
            for (uint32 entry : row.NpcEntries())
                add(entry);
}

void BotQuestMgr::StepGroupEntries(State const& state, std::vector<uint32>& npcs, std::vector<uint32>& kills) const
{
    npcs.clear();
    kills.clear();
    if (!state.Route || state.Step >= state.Route->Steps.size())
        return;

    std::vector<BotGuideStep> const& steps = state.Route->Steps;
    uint32 const order = steps[state.Step].Order;
    uint32 first = state.Step;
    uint32 end = state.Step + 1;
    while (first > 0 && steps[first - 1].Order == order)
        --first;
    while (end < steps.size() && steps[end].Order == order)
        ++end;
    for (uint32 i = first; i < end; ++i)
        for (uint32 entry : steps[i].NpcEntries())
        {
            if (std::ranges::find(npcs, entry) == npcs.end())
                npcs.push_back(entry);
            if ((steps[i].Action == BotGuideAction::Kill || steps[i].Action == BotGuideAction::Mob)
                && std::ranges::find(kills, entry) == kills.end())
                kills.push_back(entry);
        }
}

bool BotQuestMgr::RetreatFromFight(Player* bot, State& state)
{
    if (!sConfigMgr->GetBoolDefault("Bot.Retreat.Enabled", true))
    {
        // A reload can turn the retreat off mid-flight; a stale one must not
        // keep the step frozen.
        state.RetreatActive = false;
        return false;
    }

    uint32 const now = getMSTime();

    // A seated bot cannot walk away - the vehicle carries it (Crowley's Horse 35231 runs its own path for
    // 14212) - and a retreat returning true holds the step action that casts the vehicle's spells. No retreat starts
    // while seated, and one in flight ends the tick the bot is seated.
    if (bot->GetVehicle())
    {
        if (state.RetreatActive)
        {
            BotEvent("Combat", "retreat", "end").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
                .Str("ended_by", "seated").UInt("ms", now - state.RetreatStartMs).Real("hp", bot->GetHealthPct())
                .UInt("attackers", uint32(bot->getAttackers().size())).Bool("in_combat", bot->IsInCombat())
                .UInt("vehicle_entry", bot->GetVehicleBase() ? bot->GetVehicleBase()->GetEntry() : 0).Emit();
            state.RetreatActive = false;
            state.HasMoveTarget = false;
        }
        return false;
    }

    // What the decision is made on: the live enemies on the bot (the same list
    // the rotation defends itself from) and how hurt the bot is. The attacker
    // centre is the direction the regroup walks away from.
    uint32 attackers = 0;
    float attackerX = 0.0f;
    float attackerY = 0.0f;
    std::string attackersText;
    BotGuideStep const* const routeStep = (state.Route && state.Step < state.Route->Steps.size())
        ? &state.Route->Steps[state.Step] : nullptr;
    std::vector<uint32> const killEntries = routeStep
        && (routeStep->Action == BotGuideAction::Kill || routeStep->Action == BotGuideAction::Mob)
        ? routeStep->NpcEntries() : std::vector<uint32>{};
    bool killTargetOn = false;
    // The step's point, when the step works an objective in the world: the spot the bot has to stand on.
    float goalX = 0.0f;
    float goalY = 0.0f;
    float goalZ = 0.0f;
    bool const hasGoal = routeStep && IsObjectiveLegAction(routeStep->Action) && !state.RetreatActive
        && !bot->getAttackers().empty() && state.RetreatCount >= uint32(BOT_RETREAT_OBJECTIVE_RETREATS)
        && sBotGuideMgr->ResolveCoordinate(bot, *routeStep, goalX, goalY, goalZ);
    bool goalInCamp = false;
    std::vector<uint32> groupNpcs;
    std::vector<uint32> groupKills;
    StepGroupEntries(state, groupNpcs, groupKills);
    uint32 eventSummons = 0;

    for (Unit* attacker : bot->getAttackers())
    {
        if (!attacker || !attacker->IsAlive())
            continue;

        ++attackers;
        if (BotTargetMgr::IsStepEventSummon(attacker, groupNpcs, groupKills))
            ++eventSummons;
        if (std::ranges::find(killEntries, attacker->GetEntry()) != killEntries.end())
            killTargetOn = true;
        if (hasGoal && !goalInCamp)
        {
            float homeX = attacker->GetPositionX();
            float homeY = attacker->GetPositionY();
            if (Creature const* const creature = attacker->ToCreature())
                creature->GetHomePosition().GetPosition(homeX, homeY);
            goalInCamp = attacker->GetExactDist2d(goalX, goalY) <= BOT_RETREAT_GOAL_CAMP_YD
                || std::hypot(homeX - goalX, homeY - goalY) <= BOT_RETREAT_GOAL_CAMP_YD;
        }
        attackerX += attacker->GetPositionX();
        attackerY += attacker->GetPositionY();

        // Enough of the pack to name in the log, not the whole camp.
        if (attackers <= 4)
            attackersText += Trinity::StringFormat("{}{} (entry {}, level {}, {:.0f}% hp)",
                attackersText.empty() ? "" : ", ", attacker->GetName(), attacker->GetEntry(),
                uint32(attacker->GetLevelForTarget(bot)), attacker->GetHealthPct());
    }

    float const healthPct = bot->GetHealthPct();
    char const* const action = (state.Route && state.Step < state.Route->Steps.size())
        ? ActionName(state.Route->Steps[state.Step].Action) : "?";

    // --- A retreat already in flight ---------------------------------------
    if (state.RetreatActive)
    {
        uint32 const maxMs = uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Retreat.MaxMs", int32(BOT_RETREAT_MAX_MS))));
        float const recoverPct = sConfigMgr->GetFloatDefault("Bot.Retreat.RecoverPct", BOT_RETREAT_RECOVER_PCT);

        bool const clear = attackers == 0;
        bool const recovered = healthPct >= recoverPct;
        bool const expired = maxMs && now - state.RetreatStartMs >= maxMs;

        // Over when the bot is out of the fight *and* back on its feet:
        // the one exit the retreat is for.
        if (clear && recovered)
        {
            BotEvent("Combat", "retreat", "end").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
                .Str("ended_by", "recovered").UInt("ms", now - state.RetreatStartMs).Real("hp", healthPct)
                .Real("recover_pct", recoverPct).UInt("attackers", attackers).Bool("in_combat", bot->IsInCombat()).Emit();
            (void)action;

            state.RetreatActive = false;
            // Drop the enemy the bot was holding and the chase the step had
            // installed, so the step re-approaches from a clean slate. This is
            // the retreat's own decision to stop swinging, not a change to
            // self-defence: the rotation re-acquires the moment anything hits
            // the bot again.
            StopCombat(bot, state);
            return false;       // the step's own action runs on this tick
        }

        // The budget's own purpose is the *route's*: a bot chased forever must not
        // stand in a corner. When it is spent the step resumes and
        // the target layer fights whatever is still on the bot (attackers first); the
        // projection then decides afresh whether the fight is worth breaking off again.
        if (expired)
        {
            // A bot the fight followed out is not turned round again at once - it fights
            // for `Bot.Retreat.CooldownMs` (the floor and the projection are held off meanwhile).
            if (attackers)
                state.RetreatQuietUntilMs = now + uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Retreat.CooldownMs", 10000)));
            BotEvent("Combat", "retreat", "end").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
                .Str("ended_by", "budget").UInt("ms", now - state.RetreatStartMs).Real("hp", healthPct)
                .Real("recover_pct", recoverPct).UInt("attackers", attackers).Bool("in_combat", bot->IsInCombat()).Emit();
            (void)action;

            state.RetreatActive = false;
            StopCombat(bot, state);
            return false;       // the step's own action runs on this tick
        }

        if (attackers)
        {
            // Still being chased: keep opening the gap. The walk is re-aimed on
            // a timer because a blocked spline leaves the point generator
            // installed but motionless - the destination is recomputed from the
            // bot's *current* position along the same direction, so the retreat
            // is monotone and never turns back into the pack.
            if (now >= state.RetreatMoveMs)
            {
                state.RetreatMoveMs = now + BOT_RETREAT_REAIM_MS;

                // A re-aim that follows a walk which did *not* move the bot is not a
                // running line, it is a blocked one - and `MoveTo`'s de-duplication
                // (same point within 0.5 yd -> no new spline) would then skip every
                // retry, leaving the bot standing in the fight.
                // The line is then re-chosen without the straight-away direction.
                // While the line *is* working it is kept as it is:
                // a direction that jitters every re-aim is not monotone, and the
                // scored pick is a creature-grid search per candidate.
                float const progressYd = sConfigMgr->GetFloatDefault("Bot.Retreat.ProgressYd", BOT_RETREAT_PROGRESS_YD);
                bool const moved = (state.RetreatLastX != 0.0f || state.RetreatLastY != 0.0f)
                    && bot->GetExactDist2d(state.RetreatLastX, state.RetreatLastY) >= progressYd;

                float const distance = sConfigMgr->GetFloatDefault("Bot.Retreat.Distance", BOT_RETREAT_DISTANCE);
                float x = 0.0f;
                float y = 0.0f;
                float z = 0.0f;
                float dirX = state.RetreatDirX;
                float dirY = state.RetreatDirY;
                uint32 newHostiles = 0;
                bool reachShort = false;

                if (moved)
                {
                    // The line is walked on the bot's floor; one that stops short is re-picked. Each re-aim
                    // extends the walk by a fresh `distance` from where the bot stands, so the continued line is
                    // scored like a new one: a line that now ends beside a creature not yet in the fight is re-picked.
                    RetreatLine const line = TraceRetreatLine(bot, dirX, dirY, distance);
                    x = line.X;
                    y = line.Y;
                    z = line.Z;
                    reachShort = line.Reach < distance * 0.5f;
                    newHostiles = CountNewHostiles(bot, x, y,
                        std::max(0.0f, sConfigMgr->GetFloatDefault("Bot.Retreat.SafeRadius", BOT_RETREAT_SAFE_RADIUS)));
                }

                if (!moved || reachShort || newHostiles || IsHarmfulLiquidAt(bot, x, y, z)) // a working line that now ends in lava is re-picked
                {
                    newHostiles = PickRetreatPoint(bot, dirX, dirY, distance, /*avoidIdeal*/ true, x, y, z, dirX, dirY);
                }

                // A bot already out of the fight's first spot whose every line runs into creatures not yet
                // in the fight stops there: the walk would pull the next pack onto the chasers. The step
                // resumes and the target layer fights the chasers where the bot stands.
                if (moved && newHostiles)
                {
                    state.RetreatQuietUntilMs = now + uint32(std::max(0, sConfigMgr->GetIntDefault("Bot.Retreat.CooldownMs", 10000)));
                    BotEvent("Combat", "retreat", "end").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
                        .Str("ended_by", "no_safe_line").UInt("ms", now - state.RetreatStartMs).Real("hp", healthPct)
                        .Real("recover_pct", recoverPct).UInt("attackers", attackers).UInt("new_hostiles", newHostiles)
                        .Bool("in_combat", bot->IsInCombat()).Emit();
                    state.RetreatActive = false;
                    StopCombat(bot, state);
                    return false;       // the step's own action runs on this tick
                }

                // DIAG: the blocked line is the case worth a line of its
                // own - the working ones are cheap and repetitive, and the cycle's
                // own start line already names the chosen line and its score.
                if (!moved)
                    BotEvent("Combat", "retreat", "blocked").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("step", state.Step)
                        .Real("at_x", bot->GetPositionX()).Real("at_y", bot->GetPositionY()).Real("at_z", bot->GetPositionZ())
                        .Real("hp", healthPct).UInt("attackers", attackers).Real("progress_yd", progressYd)
                        .Real("to_x", x).Real("to_y", y).Real("to_z", z).Real("away_yd", bot->GetExactDist2d(x, y))
                        .UInt("new_hostiles", newHostiles).Real("in_s", float(now - state.RetreatStartMs) / 1000.0f).Emit();

                state.RetreatDirX = dirX;
                state.RetreatDirY = dirY;
                state.RetreatLastX = bot->GetPositionX();
                state.RetreatLastY = bot->GetPositionY();
                state.RetreatX = x;
                state.RetreatY = y;
                state.RetreatZ = z;

                // A blocked line must not be re-issued through the de-duplication.
                if (!moved)
                    state.HasMoveTarget = false;

                MoveTo(bot, state, x, y, z);
            }
        }
        else if (now >= state.RetreatLogMs)
        {
            // Out of the fight but not recovered: the regroup proper. Logged on
            // a timer because it is a wait, and the wait is the evidence.
            state.RetreatLogMs = now + BOT_RETREAT_HOLD_LOG_MS;
            BotEvent("Combat", "retreat", "regroup").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("step", state.Step)
                .Str("action", action).Real("hp", healthPct).Real("recover_pct", recoverPct).Emit();
        }

        // The step does not run while the bot is breaking off: that is what
        // stops `DoKill` from walking it straight back into the mobs.
        return true;
    }

    // --- Should a retreat start? -------------------------------------------
    // Something has to be hitting the bot: an attacker is the shape of "this step's fight is on".
    if (!attackers)
        return false;
    if (state.RetreatQuietUntilMs && int32(state.RetreatQuietUntilMs - now) > 0)
        return false;

    // A lone attacker follows the bot and keeps hitting it for the whole retreat, so running never
    // sheds it: the bot stays and fights it out with its own heals.
    if (attackers == 1)
        return false;

    // The fight's projection - time to die against time to kill, from the target
    // layer's samples - and a health floor whatever the numbers. How many attackers there are is
    // not itself a reason: a bot that kills them faster than they kill it stays.
    float timeToDie = 0.0f;
    float timeToKill = 0.0f;
    bool const losing = sBotTargetMgr->ProjectsLoss(bot, state.Layer, timeToDie, timeToKill);

    float const healthLine = sConfigMgr->GetFloatDefault("Bot.Retreat.FloorPct", BOT_RETREAT_FLOOR_PCT);
    bool const lowHealth = healthLine > 0.0f && healthPct <= healthLine;

    // Every creature of a broken-off fight walks home and returns to full health, so a retreat from a fight that
    // holds the step's own goal - its kill target is an attacker, or its point lies in the attackers' camp (within
    // BOT_RETREAT_GOAL_CAMP_YD of an attacker or its home) - keeps only the kills already made, and the next approach
    // meets the same camp. After BOT_RETREAT_OBJECTIVE_RETREATS retreats on this step the projection no longer breaks
    // such a fight off: the bot fights until the health floor, and the kills it makes on the way stay made for the
    // next pull.
    bool const committed = (killTargetOn || goalInCamp) && state.RetreatCount >= uint32(BOT_RETREAT_OBJECTIVE_RETREATS);
    if (losing && committed && !lowHealth && now >= state.RetreatLogMs)
    {
        state.RetreatLogMs = now + BOT_RETREAT_HOLD_LOG_MS;
        BotEvent("Combat", "retreat", "committed").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
            .Int("step", state.Route ? int64(state.Step) : -1).Real("hp", healthPct).Real("floor_pct", healthLine)
            .Real("ttd_s", timeToDie).Real("ttk_s", timeToKill).UInt("attackers", attackers)
            .UInt("retreats", state.RetreatCount).Bool("kill_target_on", killTargetOn).Bool("goal_in_camp", goalInCamp)
            .Str("attackers_text", attackersText).Emit();
    }

    // A summon of the step's own event on the bot (a wave its quest NPC sent, or the step's kill target summoned) is a
    // fight the bot started and the event's goal: breaking it off despawns the event and the next try starts it over,
    // so the projection never breaks it off. The health floor still does.
    if (eventSummons && !lowHealth)
    {
        if (losing && now >= state.RetreatLogMs)
        {
            state.RetreatLogMs = now + BOT_RETREAT_HOLD_LOG_MS;
            BotEvent("Combat", "retreat", "event_held").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
                .Int("step", state.Route ? int64(state.Step) : -1).Real("hp", healthPct).Real("floor_pct", healthLine)
                .Real("ttd_s", timeToDie).Real("ttk_s", timeToKill).UInt("attackers", attackers)
                .UInt("event_summons", eventSummons).Str("attackers_text", attackersText).Emit();
        }
        return false;
    }

    if ((!losing || committed) && !lowHealth)
        return false;

    // The fight is nearly won: finish it. Retreating from a kill that is one
    // swing away throws away the loot and the credit for nothing - this is what
    // keeps a fight the bot *can* win fought to the end.
    if (Unit* const victim = bot->GetVictim())
    {
        float const finishPct = sConfigMgr->GetFloatDefault("Bot.Retreat.FinishPct", BOT_RETREAT_FINISH_PCT);
        if (victim->IsAlive() && finishPct > 0.0f && victim->GetHealthPct() <= finishPct)
            return false;
    }

    // The escape point: still the way the reference's flee
    // geometry does it - a point away from everything that is hitting the bot -
    // but *scored*, so the line that runs into a creature the fight has not
    // picked up yet is not taken. A bot standing on the centre has no direction
    // to run in, so it keeps facing forward instead.
    float const distance = sConfigMgr->GetFloatDefault("Bot.Retreat.Distance", BOT_RETREAT_DISTANCE);
    float dirX = bot->GetPositionX() - attackerX / float(attackers);
    float dirY = bot->GetPositionY() - attackerY / float(attackers);
    float const length = std::sqrt(dirX * dirX + dirY * dirY);

    if (length < 0.5f)
    {
        dirX = std::cos(bot->GetOrientation());
        dirY = std::sin(bot->GetOrientation());
    }
    else
    {
        dirX /= length;
        dirY /= length;
    }

    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    uint32 const newHostiles = PickRetreatPoint(bot, dirX, dirY, distance, /*avoidIdeal*/ false, x, y, z, dirX, dirY);

    state.RetreatActive = true;
    sBotFightMgr->OnRetreat(bot);
    state.RetreatStartMs = now;
    // The first walk is issued below; the first re-aim waits one interval. A re-aim on the
    // next tick would measure the bot's progress over ~0.2 s and report 'the line is blocked' for a line
    // that has not had time to move the bot 2 yd.
    state.RetreatMoveMs = now + BOT_RETREAT_REAIM_MS;
    state.RetreatLogMs = 0;
    state.RetreatDirX = dirX;
    state.RetreatDirY = dirY;
    state.RetreatLastX = bot->GetPositionX();
    state.RetreatLastY = bot->GetPositionY();
    ++state.RetreatCount;

    state.RetreatX = x;
    state.RetreatY = y;
    state.RetreatZ = z;

    // The same `MOTION_SLOT_ACTIVE` point walk the follow and the assist use, so
    // the ownership of the movement generator stays in one place.
    MoveTo(bot, state, x, y, z);

    BotEvent("Combat", "retreat", "start").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
        .Int("step", state.Route ? int64(state.Step) : -1).Real("hp", healthPct).Real("floor_pct", healthLine)
        .Real("ttd_s", timeToDie).Real("ttk_s", timeToKill).Bool("losing", losing).UInt("attackers", attackers)
        .UInt("event_summons", eventSummons)
        .Real("distance", distance).UInt("new_hostiles", newHostiles).UInt("retreat_no", state.RetreatCount)
        .Bool("kill_target_on", killTargetOn).Bool("goal_in_camp", goalInCamp).Bool("committed", committed)
        .Str("attackers_text", attackersText).Emit();

    return true;
}

namespace BotWorldIndex
{
    namespace
    {
        bool s_built = false;
        std::unordered_map<uint32, SpawnSummary> s_creatures;
        std::unordered_map<uint32, SpawnSummary> s_gameObjects;
        std::unordered_map<uint32, std::vector<SpawnPos>> s_gameObjectSpawns;
        std::unordered_map<uint32, std::vector<uint32>> s_questAreaTriggers;
        SpawnSummary const s_noSpawns;
        std::vector<SpawnPos> const s_noSpawnPos;
        std::vector<uint32> const s_noTriggers;

        template <typename Data>
        void Count(std::unordered_map<uint32, SpawnSummary>& index, Data const& data)
        {
            SpawnSummary& info = index[data.id];
            ++info.Spawns;
            PhaseShift shift;
            PhasingHandler::InitDbPhaseShift(shift, data.phaseUseFlags, data.phaseId, data.phaseGroup);
            // the core's own visibility test against a bot with no special phase: Unphased (no phase /
            // DEFAULT_PHASE / ALWAYS_VISIBLE) or Inverse (seen by everyone outside the phase) is visible
            static PhaseShift const noSpecialPhase;
            if (noSpecialPhase.CanSee(shift))
                ++info.Unphased;
            for (PhaseShift::PhaseRef const& phase : shift.GetPhases())
                info.Phases.push_back(phase.Id);
        }

        void SortPhases(std::unordered_map<uint32, SpawnSummary>& index)
        {
            for (auto& [entry, info] : index)
            {
                std::ranges::sort(info.Phases);
                info.Phases.erase(std::unique(info.Phases.begin(), info.Phases.end()), info.Phases.end());
            }
        }

        template <typename Map, typename Value>
        Value const& Find(Map const& index, uint32 key, Value const& none)
        {
            auto const itr = index.find(key);
            return itr == index.end() ? none : itr->second;
        }
    }

    void Build()
    {
        if (s_built)
            return;
        s_built = true;

        auto const start = std::chrono::steady_clock::now();
        for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
            Count(s_creatures, data);
        for (auto const& [spawnId, data] : sObjectMgr->GetAllGameObjectData())
        {
            Count(s_gameObjects, data);
            s_gameObjectSpawns[data.id].push_back({ data.mapId, data.spawnPoint.GetPositionX(),
                data.spawnPoint.GetPositionY(), data.spawnPoint.GetPositionZ() });
        }
        SortPhases(s_creatures);
        SortPhases(s_gameObjects);

        // ObjectMgr keeps trigger -> quests; the questing code asks quest -> triggers. The store also holds the
        // ObjectID of every AREATRIGGER objective, which is -1 (no trigger) on most of them: only a trigger the
        // AreaTrigger DB2 has is a place to walk to.
        for (auto const& [trigger, quests] : sObjectMgr->GetAllQuestAreaTriggers())
        {
            if (!sAreaTriggerStore.LookupEntry(trigger))
                continue;
            for (uint32 quest : quests)
                s_questAreaTriggers[quest].push_back(trigger);
        }
        for (auto& [quest, triggers] : s_questAreaTriggers)
            std::ranges::sort(triggers);

        TC_LOG_INFO("server.loading", "BotWorldIndex: {} creature entries, {} gameobject entries ({} gameobject spawns), "
            "{} quests with area triggers, built in {} ms", uint32(s_creatures.size()), uint32(s_gameObjects.size()),
            uint32(sObjectMgr->GetAllGameObjectData().size()), uint32(s_questAreaTriggers.size()),
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count());
    }

    SpawnSummary const& Creature(uint32 entry) { return Find(s_creatures, entry, s_noSpawns); }
    SpawnSummary const& GameObject(uint32 entry) { return Find(s_gameObjects, entry, s_noSpawns); }
    std::vector<SpawnPos> const& GameObjectSpawns(uint32 entry) { return Find(s_gameObjectSpawns, entry, s_noSpawnPos); }
    std::vector<uint32> const& QuestAreaTriggers(uint32 questId) { return Find(s_questAreaTriggers, questId, s_noTriggers); }
}

bool BotQuestMgr::WalkToCarryVehicleSpawn(Player* bot, State& state, uint32 questId, uint32 carrySpell, float searchRange)
{
    if (state.RideSpawnRoute != state.Route || state.RideSpawnStep != state.Step || state.RideSpawnAttempt != state.EvAttemptId)
    {
        state.RideSpawnRoute = state.Route;
        state.RideSpawnStep = state.Step;
        state.RideSpawnAttempt = state.EvAttemptId;
        state.RideSpawnDone = false;
        state.RideSpawnEntry = 0;
    }
    if (state.RideSpawnDone)
        return false;

    uint32 const now = getMSTime();
    if (!state.RideSpawnEntry)
    {
        state.RideSpawnDone = true;
        // The spellclick creatures whose spells carry the row's spell.
        std::unordered_set<uint32> entries;
        for (auto const& [entry, tmpl] : sObjectMgr->GetCreatureTemplates())
            if (std::find(std::begin(tmpl.spells), std::end(tmpl.spells), carrySpell) != std::end(tmpl.spells)
                && sObjectMgr->GetSpellClickInfoMapBounds(entry).begin() != sObjectMgr->GetSpellClickInfoMapBounds(entry).end())
                entries.insert(entry);
        if (entries.empty())
            return false;
        float bestDist = -1.0f;
        for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
        {
            if (!entries.count(data.id) || data.mapId != bot->GetMapId()
                || !PhasingHandler::InDbPhaseShift(bot, data.phaseUseFlags, data.phaseId, data.phaseGroup))
                continue;
            float const dist = bot->GetExactDist(data.spawnPoint);
            if (bestDist < 0.0f || dist < bestDist)
            {
                bestDist = dist;
                state.RideSpawnEntry = data.id;
                data.spawnPoint.GetPosition(state.RideSpawnX, state.RideSpawnY, state.RideSpawnZ);
            }
        }
        // None, or the nearest is in reach already (taken, dead or not clickable): nothing a walk changes.
        if (!state.RideSpawnEntry || bestDist <= searchRange * 0.5f)
            return false;
        state.RideSpawnDone = false;
        state.RideSpawnStartMs = now;
        InteractEv("ride", bot, state, state.RideSpawnEntry, ObjectGuid::Empty, questId, "walk_to_spawn").UInt("carry_spell", carrySpell)
            .Real("spawn_yd", bestDist).Real("search_yd", searchRange).Real("x", state.RideSpawnX).Real("y", state.RideSpawnY).Emit();
    }

    constexpr uint32 BOT_RIDE_SPAWN_WALK_MS = 180000;
    if (bot->GetExactDist2d(state.RideSpawnX, state.RideSpawnY) <= 10.0f || getMSTimeDiff(state.RideSpawnStartMs, now) > BOT_RIDE_SPAWN_WALK_MS)
    {
        state.RideSpawnDone = true;
        InteractEv("ride", bot, state, state.RideSpawnEntry, ObjectGuid::Empty, questId, "spawn_reached_none")
            .UInt("walk_ms", getMSTimeDiff(state.RideSpawnStartMs, now)).Real("spawn_yd", bot->GetExactDist2d(state.RideSpawnX, state.RideSpawnY)).Emit();
        return false;
    }
    WalkToTarget(bot, state, state.RideSpawnX, state.RideSpawnY, state.RideSpawnZ);
    RefreshStepBudget(state, now);
    return true;
}

namespace BotQuestDetail
{
    /// The credit entries a spell gives through the creatures it hits: the creatures its effects' implicit-target
    /// conditions name (SpellConditionCreatureEntries) whose SmartAI has a SMART_EVENT_SPELLHIT row for the spell
    /// ending in SMART_ACTION_CALL_KILLEDMONSTER, directly or through its link chain. A goober whose use spell is a
    /// dummy aimed at a nearby creature credits that way: the creature's own script gives the kill credit.
    std::vector<uint32> SpellTargetSaiCreditEntries(uint32 spellId)
    {
        std::vector<uint32> credits;
        SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
        if (!spellInfo)
            return credits;
        for (uint32 entry : SpellConditionCreatureEntries(spellInfo))
        {
            CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(entry);
            if (!creatureTemplate || creatureTemplate->AIName != "SmartAI")
                continue;
            SmartAIEventList const events = sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE);
            for (SmartScriptHolder const& holder : events)
            {
                if (holder.event.type != SMART_EVENT_SPELLHIT || (holder.event.spellHit.spell && holder.event.spellHit.spell != spellId))
                    continue;
                SmartScriptHolder const* row = &holder;
                for (uint32 hop = 0; row && hop < 8; ++hop)
                {
                    if (row->action.type == SMART_ACTION_CALL_KILLEDMONSTER && row->action.killedMonster.creature
                        && std::find(credits.begin(), credits.end(), row->action.killedMonster.creature) == credits.end())
                        credits.push_back(row->action.killedMonster.creature);
                    uint32 const link = row->link;
                    auto next = link ? std::find_if(events.begin(), events.end(),
                        [link](SmartScriptHolder const& e) { return e.event_id == link; }) : events.end();
                    row = next == events.end() ? nullptr : &*next;
                }
            }
        }
        return credits;
    }
} // namespace BotQuestDetail
