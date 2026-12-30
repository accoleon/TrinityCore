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

#include "BotGroundCross.h"
#include "BotAI.h"
#include "BotAIInternal.h"
#include "BotAreaReach.h"
#include "BotBoonOrders.h"
#include "BotDefensiveValue.h"
#include "BotEncounter.h"
#include "BotEncounterBoss.h"
#include "BotEventLog.h"
#include "BotFloor.h"
#include "BotGapCloser.h"
#include "BotGatherKit.h"
#include "BotGroundWalk.h"
#include "BotHealerReach.h"
#include "BotInstanceController.h"
#include "BotLeapLanding.h"
#include "BotLfgMgr.h"
#include "BotOrderEmit.h"
#include "BotPaceRules.h"
#include "BotPassageOrders.h"
#include "BotPassageRules.h"
#include "BotPerf.h"
#include "BotPlaceOrders.h"
#include "BotPositionPlanner.h"
#include "BotPullApproachOrders.h"
#include "BotPullChainOrders.h"
#include "BotPullChainRules.h"
#include "BotPullLead.h"
#include "BotPaceOrders.h"
#include "BotRotationMgr.h"
#include "BotShelterOrders.h"
#include "BotSoakOrders.h"
#include "BotTankRules.h"
#include "BotTankTools.h"
#include "BotWakeGate.h"
#include "BotWayOrders.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

namespace
{

    /// A member's role word for the encounter's lines.
    char const* EncounterRole(Player* bot)
    {
        if (sBotLfgMgr->IsPartyTank(bot))
            return "tank";
        if (sBotRotationMgr->IsPartyHealer(bot))
            return "healer";
        return BotAI::ResolveCombatPosture(bot) == BotAI::CombatPosture::Melee ? "melee" : "ranged";
    }
    /// How a movement ability carries the bot.
    enum class WalkAbilityKind : uint8
    {
        ForwardTeleport, // a teleport or dash along the bot's facing (Blink, Shimmer, Roll): faced to the destination, landing checked
        SelfSpeed,       // a speed aura on the bot (Ghost Wolf, Sprint, Body and Soul's Power Word: Shield)
        GroundSpeed,     // a ground effect at the bot's feet that speeds whoever enters it (Angelic Feather)
        TargetCharge,    // a charge or teleport to the walk's victim (Charge, Wild Charge, Shadowstep)
        PointLeap,       // a leap to a point (Heroic Leap, Infernal Strike): the walk's end, or the victim's side, landing checked
        GroupSpeed,      // a speed aura on the bot and the party round it (Stampeding Roar)
        BackLeap,        // a leap backward (Vengeful Retreat): faced away from the destination, landing checked; an open-world hazard escape only
    };

    /// One movement ability players spend on a walk in a fight. A row is used on a walk of at least MinYd when the bot
    /// knows Spell (and NeedsSpell, a talent that gives Spell its speed), is in one of Forms (0: any), does not carry Aura,
    /// and the spell is ready. A row that costs a global cooldown (OutOfReach) is used only while the bot's victim is out
    /// of its reach (melee reach for a melee bot, cast reach otherwise), when the walk has nothing to hit anyway. A
    /// TargetCharge row is used only on a walk to the victim. On an urgent walk every usable row is used from
    /// URGENT_WALK_MIN_YD whatever the victim's reach. The first usable row in table order is cast.
    struct WalkAbility
    {
        uint32 Spell;
        WalkAbilityKind Kind;
        float MinYd;
        float RangeYd;
        uint32 Aura;
        uint32 NeedsSpell;
        bool OutOfReach;
        char const* Name;
        WalkUse Use = WalkUse::Any;
        bool Tank = false;
        uint64 Forms = 0;
        bool EndsRoot = false;      // it also ends an enemy's root: kept for that while a creature that imprisons members fights the party or comes next
    };
    constexpr float URGENT_WALK_MIN_YD = 4.0f;
    constexpr uint32 SPELL_FEL_RUSH = 195072;
    constexpr uint32 SPELL_FEL_RUSH_MOVE = 197922;     // the run at a set speed 195072's script casts
    constexpr uint32 SPELL_FEL_RUSH_STRIKE = 192611;
    constexpr uint32 SPELL_FELBLADE = 232893;
    /// A tank's gather walk before it draws anything (out of combat) spends a charged row only while it banks more than this
    /// many charges: the rest are for the walk with the drawn creatures at its heels, as logged tanks spend theirs.
    constexpr int32 GATHER_KEEP_CHARGES = 2;
    /// The tank's gather walk with creatures drawn (in combat) is paced as logged tanks pace theirs, the pack 10-40 yd
    /// behind them: a dash or leap when a creature attacking it is
    /// within GATHER_HEELS_YD (about to swing), or for a leg of GATHER_LONG_LEG_YD or more, at most once per
    /// GATHER_DASH_SPACING_MS either way; no charge is kept for the walk back (speed spells, the
    /// tank's and the party's, carry it). A speed spell waits for the pack: two or more creatures attacking it
    /// within GATHER_PACK_YD, a leg of `BotGatherKit::LONG_RUN_YD`, or the walk back, each with enough of the walk left for the speed.
    constexpr float GATHER_HEELS_YD = 8.0f;
    constexpr float GATHER_LONG_LEG_YD = 20.0f;
    constexpr uint32 GATHER_DASH_SPACING_MS = 3000;
    constexpr float GATHER_PACK_YD = 12.0f;
    constexpr uint32 GATHER_PACK_MIN = 2;
    constexpr int32 GATHER_KEEP_FOR_REGROUP = 0;
    constexpr uint64 FORMS_CAT = uint64(1) << FORM_CAT_FORM;
    constexpr uint64 FORMS_CAT_BEAR = FORMS_CAT | (uint64(1) << FORM_BEAR_FORM);

    constexpr WalkAbility WalkAbilities[] =
    {
        { 212653, WalkAbilityKind::ForwardTeleport, 18.0f, 20.0f, 0,      0,     false, "Shimmer" },
        { 1953,   WalkAbilityKind::ForwardTeleport, 18.0f, 20.0f, 0,      0,     false, "Blink" },
        { 2645,   WalkAbilityKind::SelfSpeed,       20.0f, 0.0f,  2645,   0,     true,  "Ghost Wolf" },
        { 121536, WalkAbilityKind::GroundSpeed,     15.0f, 0.0f,  121557, 0,     false, "Angelic Feather" },
        { 17,     WalkAbilityKind::SelfSpeed,       15.0f, 0.0f,  65081,  64129, true,  "Power Word: Shield (Body and Soul)" },
        // Gap closers to the victim; Wild Charge is cast as its form's charge (`WalkAbilityCastSpell`).
        { 100,    WalkAbilityKind::TargetCharge,    8.0f,  0.0f,  0,      0,     false, "Charge",          WalkUse::Melee, true },
        { 102401, WalkAbilityKind::TargetCharge,    8.0f,  0.0f,  0,      0,     false, "Wild Charge",     WalkUse::Melee, true, FORMS_CAT_BEAR },
        { 36554,  WalkAbilityKind::TargetCharge,    8.0f,  0.0f,  0,      0,     false, "Shadowstep",      WalkUse::Melee },
        // Leaps to a point.
        { 6544,   WalkAbilityKind::PointLeap,       12.0f, 40.0f, 0,      0,     false, "Heroic Leap",     WalkUse::Melee, true },
        { 195457, WalkAbilityKind::PointLeap,       10.0f, 40.0f, 0,      0,     false, "Grappling Hook",  WalkUse::Melee },
        { 189110, WalkAbilityKind::PointLeap,       12.0f, 30.0f, 0,      0,     false, "Infernal Strike", WalkUse::Melee, true },
        // Speed and dashes, which cost no global cooldown or are cast only when there is nothing to hit.
        { 106898, WalkAbilityKind::GroupSpeed,      15.0f, 0.0f,  106898, 0,     true,  "Stampeding Roar", WalkUse::Melee, false, FORMS_CAT_BEAR },
        { 190784, WalkAbilityKind::SelfSpeed,       10.0f, 0.0f,  0,      0,     false, "Divine Steed",    WalkUse::Melee },
        { 2983,   WalkAbilityKind::SelfSpeed,       10.0f, 0.0f,  2983,   0,     false, "Sprint",          WalkUse::Melee },
        { 58875,  WalkAbilityKind::SelfSpeed,       10.0f, 0.0f,  58875,  0,     false, "Spirit Walk",     WalkUse::Any, false, 0, true },
        { 252216, WalkAbilityKind::SelfSpeed,       10.0f, 0.0f,  252216, 0,     true,  "Tiger Dash",      WalkUse::Melee, false, FORMS_CAT },
        { 1850,   WalkAbilityKind::SelfSpeed,       10.0f, 0.0f,  1850,   0,     true,  "Dash",            WalkUse::Melee, false, FORMS_CAT },
        { 48265,  WalkAbilityKind::SelfSpeed,       10.0f, 0.0f,  48265,  0,     false, "Death's Advance", WalkUse::Melee },
        { 116841, WalkAbilityKind::SelfSpeed,       10.0f, 0.0f,  116841, 0,     false, "Tiger's Lust",    WalkUse::Melee, false, 0, true },
        { 195072, WalkAbilityKind::ForwardTeleport, 10.0f, 16.5f, 0,      0,     false, "Fel Rush",        WalkUse::Melee },
        // Off the global cooldown, which holds Fel Rush. 17.5 yd/s for the 1.04 s its 10 yd/s upward speed keeps the bot in the air.
        { 198793, WalkAbilityKind::BackLeap,        10.0f, 18.0f, 0,      0,     false, "Vengeful Retreat", WalkUse::Melee },
        { 115008, WalkAbilityKind::ForwardTeleport, 10.0f, 15.0f, 0,      0,     false, "Chi Torpedo",     WalkUse::Melee },
        { 109132, WalkAbilityKind::ForwardTeleport, 10.0f, 15.0f, 0,      0,     false, "Roll",            WalkUse::Melee },
        // The speed spells retail players cast to outrun a sweeping torrent.
        { 186257, WalkAbilityKind::SelfSpeed,       0.0f,  0.0f,  186257, 0,     false, "Aspect of the Cheetah", WalkUse::Urgent },
        { 358267, WalkAbilityKind::SelfSpeed,       0.0f,  0.0f,  358267, 0,     false, "Hover",                 WalkUse::Urgent },
        { 192063, WalkAbilityKind::ForwardTeleport, 0.0f,  15.0f, 0,      0,     false, "Gust of Wind",          WalkUse::Urgent },
    };
    constexpr uint8 WALK_ABILITY_COUNT = uint8(std::size(WalkAbilities));

    constexpr uint32 STAMPEDING_ROAR = 106898;          // shifts its caster into Bear Form
    constexpr uint32 STAMPEDING_ROAR_CAT = 77764;       // what the button casts in Cat Form (aura 332 of the form's passive), which keeps the form
    constexpr uint32 STAMPEDING_ROAR_BEAR = 77761;

    /// Stampeding Roar as \a bot's form casts it. The three share one cooldown.
    uint32 StampedingRoarOf(Player const* bot)
    {
        switch (bot->GetShapeshiftForm())
        {
            case FORM_CAT_FORM:  return STAMPEDING_ROAR_CAT;
            case FORM_BEAR_FORM: return STAMPEDING_ROAR_BEAR;
            default:             return STAMPEDING_ROAR;
        }
    }

    /// The spell a row casts in the bot's current form: Wild Charge is its cat or bear form charge, 0 when none; Stampeding Roar the form's own.
    uint32 WalkAbilityCastSpell(Player const* bot, WalkAbility const& row)
    {
        if (row.Spell == STAMPEDING_ROAR)
            return StampedingRoarOf(bot);
        if (row.Spell != 102401)
            return row.Spell;
        switch (bot->GetShapeshiftForm())
        {
            case FORM_CAT_FORM:  return 49376;
            case FORM_BEAR_FORM: return 16979;
            default:             return 0;
        }
    }

    /// The spell with which the leap \a spell strikes what stands where it lands; 0 when it strikes nothing.
    constexpr uint32 LeapStrikeSpell(uint32 spell)
    {
        switch (spell)
        {
            case 6544:   return 52174;  // Heroic Leap
            case 189110: return 189112; // Infernal Strike
            default:     return 0;
        }
    }

    /// Whether Fel Rush toward (x, y, z) strikes nothing nobody has pulled: it hits all along a line from the bot, past where it stops.
    bool RushStrikeAllowed(Player* bot, float x, float y, float z)
    {
        SpellInfo const* const strike = sSpellMgr->GetSpellInfo(SPELL_FEL_RUSH_STRIKE, bot->GetMap()->GetDifficultyID());
        if (!strike)
            return true;
        float const longYd = strike->GetEffect(EFFECT_0).CalcRadius(bot, SpellTargetIndex::TargetB).Max;
        float const wideYd = strike->Width / 2.0f;
        float const angle = bot->GetAbsoluteAngle(x, y);
        for (float yd = BotAreaReach::NextOrbYd(0.0f, wideYd, longYd); yd > 0.0f; yd = BotAreaReach::NextOrbYd(yd, wideYd, longYd))
            if (!BotWakeGate::AreaOpenAllowed(bot, bot->GetPositionX() + std::cos(angle) * yd, bot->GetPositionY() + std::sin(angle) * yd, z, wideYd,
                "leap_area", strike->Id, true, nullptr, nullptr, BotAreaReach::INSTANT_MARGIN_YD))
                return false;
        return true;
    }

    /// Whether a member's leap \a spell may strike what stands round (x, y, z): its landing is an area spell like any other of its rotation.
    bool LeapStrikeAllowed(Player* bot, uint32 spell, float x, float y, float z)
    {
        if (spell == SPELL_FEL_RUSH)
            return RushStrikeAllowed(bot, x, y, z);
        SpellInfo const* const strike = sSpellMgr->GetSpellInfo(LeapStrikeSpell(spell), bot->GetMap()->GetDifficultyID());
        if (!strike)
            return true;
        float radius = 0.0f;
        for (SpellEffectInfo const& effect : strike->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE))
                radius = std::max(radius, effect.CalcRadius(bot).Max);
        return BotWakeGate::AreaOpenAllowed(bot, x, y, z, radius, "leap_area", strike->Id, true, nullptr, nullptr, BotAreaReach::INSTANT_MARGIN_YD);
    }

    /// A dash or leap about to be pressed and the point it ends at.
    struct Leap
    {
        uint32 Spell = 0;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        float Yd = 0.0f;                    // its length
        Unit const* Chased = nullptr;       // the creature it goes for
        bool Tank = false;
        bool Escapes = false;               // it leaves an area or runs to cover
        bool Passage = false;               // it is a passage's own
        bool Touches = false;               // it runs through the reach of a creature that strikes at a touch
    };

    /// Why \a leap is not pressed, null when it is. The landing lies on the floor, in sight, within the fight's arena, outside its no-go disk and its ground
    /// hazards, wakes and strikes nothing nobody has pulled, and is reached by a walk about as long as the leap (not a ledge or a wall's far side).
    char const* LeapRefused(Player* bot, BotAI const& ai, Leap const& leap)
    {
        BotEncounter::NoGo noGo;
        bool const noGoOn = BotEncounter::ActiveNoGo(bot, noGo);
        if (!bot->IsWithinLOS(leap.X, leap.Y, leap.Z + 2.0f))
            return "landing_los";
        if (noGoOn && BotEncounter::InsideNoGo(noGo, leap.X, leap.Y, bot->GetCombatReach() + 1.0f))
            return "landing_no_go";
        // Past the rim the bot walks back and strikes nothing. Out of an area it may leap there while the ground outside hurts nobody.
        BotEncounter::Policy const* const policy = bot->IsInCombat() && bot->GetGroup() && !leap.Passage ? BotEncounter::ActiveArena(bot) : nullptr;
        if (policy && (!leap.Escapes || policy->Arena.HarmSpell)
            && !BotEncounter::LegStaysInArena(ai.ArenaLimitAt(*policy, leap.X, leap.Y), ai.ArenaYardsOf(bot),
                std::hypot(leap.X - policy->Arena.X, leap.Y - policy->Arena.Y)))
            return "landing_outside_arena";
        if (EncounterSpotHazardAhead(bot, BotHazard::CollectShared(bot, BotHazard::SEARCH_RANGE), noGoOn ? noGo.Rule : nullptr, leap.X, leap.Y, 3000))
            return "landing_hazard";
        if (ai.WayEntersGround(leap.X, leap.Y))
            return "through_ground";
        if (BotHazard::ChargeMeetsWanderer(bot, leap.X, leap.Y))
            return "wanderer";
        if (BotHazard::ChargeMeetsStrike(bot, leap.X, leap.Y))
            return "strike";
        if (leap.Touches && BotHazard::ChargeMeetsTouch(bot, leap.X, leap.Y))
            return "touch";
        if (!leap.Passage && BotWayOrders::Wakes(bot, leap.X, leap.Y, leap.Z))   // a passage leaps outside every reach of its creatures
            return "wakes_unpulled";
        if (!leap.Tank && !LeapStrikeAllowed(bot, leap.Spell, leap.X, leap.Y, leap.Z))
            return "strikes_unheld";
        if (char const* const off = ai.RefusedLanding(leap.X, leap.Y, leap.Z, leap.Chased, leap.Escapes))
            return off;
        PathGenerator path(bot);
        path.CalculatePath(leap.X, leap.Y, leap.Z, false);
        if ((path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE)) || path.GetPathLength() > leap.Yd * 1.3f + 2.0f)
            return "landing_path";
        return BotFloor::StepRefused(bot, leap.X, leap.Y, leap.Z) ? "landing_floor" : nullptr;
    }

    /// The row whose spell (or form variant) \a spellId is; WALK_ABILITY_COUNT when none.
    uint8 WalkAbilityRowOf(uint32 spellId)
    {
        if (spellId == 49376 || spellId == 16979)
            spellId = 102401;
        else if (spellId == STAMPEDING_ROAR_BEAR || spellId == STAMPEDING_ROAR_CAT)
            spellId = STAMPEDING_ROAR;
        for (uint8 i = 0; i < WALK_ABILITY_COUNT; ++i)
            if (WalkAbilities[i].Spell == spellId)
                return i;
        return WALK_ABILITY_COUNT;
    }

    /// Whether the bot may spend \a row on this walk, whatever its length and landing: the row's use, the bot's role and
    /// form, a walk to the victim (\a chase) or to a point, an urgent walk, and for a global cooldown row the victim's reach.
    /// A tank's gather walk (\a gather: it walks ahead of the creatures it drew to the next pack) spends its speed, dash and leap
    /// rows, those its form allows: a speed spell of another form would take it out of its own. So does its escape from a cast
    /// area it cannot leave in time at a run (\a escape).
    bool WalkAbilityApplies(Player* bot, WalkAbility const& row, bool tank, bool chase, bool urgent, bool outOfReach, bool gather, bool escape)
    {
        if (row.Use == WalkUse::Urgent && !urgent)
            return false;
        if (row.Kind == WalkAbilityKind::BackLeap && (tank || chase || bot->GetMap()->IsDungeon()))
            return false;
        if (tank && (gather || escape))
            return (row.Kind == WalkAbilityKind::SelfSpeed || row.Kind == WalkAbilityKind::GroupSpeed || row.Kind == WalkAbilityKind::PointLeap
                    || row.Kind == WalkAbilityKind::ForwardTeleport || row.Kind == WalkAbilityKind::GroundSpeed)
                && (!row.Forms || (row.Forms & (uint64(1) << bot->GetShapeshiftForm())));
        if (tank && (!row.Tank || !chase || urgent))
            return false;
        if (row.Kind == WalkAbilityKind::TargetCharge && !chase)
            return false;
        if (row.Forms && !(row.Forms & (uint64(1) << bot->GetShapeshiftForm())))
            return false;
        if (row.OutOfReach && !outOfReach && !urgent)
            return false;
        return true;
    }

    /// Whether the bot knows \a row and has it ready now (its cooldown or a charge, its aura not already on it).
    bool WalkAbilityReady(Player* bot, WalkAbility const& row)
    {
        if (!bot->HasSpell(row.Spell) || (row.NeedsSpell && !bot->HasSpell(row.NeedsSpell)) || (row.Aura && bot->HasAura(row.Aura)))
            return false;
        uint32 const cast = WalkAbilityCastSpell(bot, row);
        SpellInfo const* const info = cast ? sSpellMgr->GetSpellInfo(cast, bot->GetMap()->GetDifficultyID()) : nullptr;
        return info && bot->GetSpellHistory()->IsReady(info);
    }

    /// The victim is out of the bot's reach: melee reach for a melee bot, cast reach otherwise.
    bool WalkVictimOutOfReach(Player* bot)
    {
        Unit* const victim = bot->GetVictim();
        if (!victim)
            return true;
        if (BotAI::ResolveCombatPosture(bot) == BotAI::CombatPosture::Melee)
            return !bot->IsWithinMeleeRange(victim);
        return bot->GetExactDist(victim) - victim->GetCombatReach() > BotAI::PostureReach(bot, BotAI::CombatPosture::Ranged);
    }

    /// Whether \a target is a boss that the living tank of \a me's party does not stand at yet: a charge there takes its first swing.
    bool BossAheadOfTank(Player const* me, Unit const* target)
    {
        Creature const* const boss = target->ToCreature();
        Group const* const group = me->GetGroup();
        if (!boss || !group || group->isRaidGroup() || !me->GetMap()->IsDungeon() || !BotDungeonDetail::IsEncounterBoss(boss))
            return false;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsInWorld() && member->IsAlive() && member->GetMap() == me->GetMap()
                && sBotLfgMgr->IsPartyTank(member))
                return !member->IsWithinMeleeRange(target);
        return false;
    }

    char const* WalkAbilityKindName(WalkAbilityKind kind)
    {
        switch (kind)
        {
            case WalkAbilityKind::BackLeap:        return "back_leap";
            case WalkAbilityKind::ForwardTeleport: return "forward_teleport";
            case WalkAbilityKind::SelfSpeed:       return "self_speed";
            case WalkAbilityKind::TargetCharge:    return "target_charge";
            case WalkAbilityKind::PointLeap:       return "point_leap";
            case WalkAbilityKind::GroupSpeed:      return "group_speed";
            default:                               return "ground_speed";
        }
    }

    constexpr float FIGHT_WALK_MIN_YD = 10.0f;
    constexpr uint32 FIGHT_WALK_STILL_MS = 600;
}


void BotAI::NoteWalkWhy(char const* why)
{
    _walkWhy = why;
    _walkWhyMs = getMSTime();
    if (!_walkWhyMs)
        _walkWhyMs = 1;
}

void BotAI::NoteWalkSkip(uint8 row, char const* reason, float yd)
{
    if (row >= _walkSkip.size())
        return;
    // A reason that says the walk was not one for the row (too short, the victim beyond the row's range, a walk the row is
    // not for) gives way to any other; among reasons of one sort, the call with the most walk left wins.
    auto const weak = [](char const* r)
    {
        return !strcmp(r, "short") || !strcmp(r, "range_far") || !strcmp(r, "not_applicable");
    };
    if (char const* const had = _walkSkip[row])
        if ((weak(reason) && !weak(had)) || (weak(reason) == weak(had) && yd < _walkSkipYd[row]))
            return;
    _walkSkip[row] = reason;
    _walkSkipYd[row] = yd;
}

void BotAI::NoteWalkGate(char const* reason)
{
    _walkGate = reason;
}

void BotAI::ResetWalkNotes()
{
    _walkSkip.fill(nullptr);
    _walkSkipYd.fill(0.0f);
    _walkGate = nullptr;
    _walkCalls = 0;
    _walkMaxYd = 0.0f;
    _walkMaxChaseYd = 0.0f;
    _walkMaxLeftYd = 0.0f;
}

void BotAI::NoteWalkCast(uint32 spellId)
{
    uint8 const row = WalkAbilityRowOf(spellId);
    if (row >= WALK_ABILITY_COUNT)
        return;
    if (_fightWalk.Active)
    {
        if (std::find(_fightWalk.Used.begin(), _fightWalk.Used.end(), row) == _fightWalk.Used.end())
            _fightWalk.Used.push_back(row);
        return;
    }
    _walkPreCastRow = row;
    _walkPreCastMs = getMSTime();
}

void BotAI::UpdateFightWalk(uint32 now)
{
    bool const fighting = me->IsAlive() && me->IsInCombat() && !me->IsMounted() && !me->GetVehicle() && !me->IsBeingTeleported();
    if (!_fightWalk.Active)
    {
        if (!fighting || !me->isMoving())
            return;
        _fightWalk = FightWalk();
        _fightWalk.Active = true;
        _fightWalk.StartMs = now;
        _fightWalk.LastMoveMs = now;
        _fightWalk.LastX = me->GetPositionX();
        _fightWalk.LastY = me->GetPositionY();
        bool const chaseGen = me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE;
        bool const whyFresh = _walkWhyMs && getMSTimeDiff(_walkWhyMs, now) <= 1500;
        _fightWalk.Why = chaseGen ? std::string("chase") : whyFresh ? _walkWhy : std::string("move");
        _fightWalk.Chase = chaseGen || _fightWalk.Why.compare(0, 5, "chase") == 0;
        _fightWalk.Urgent = _fightWalk.Why == "sweep_outrun" || _fightWalk.Why == "cone_escape" || _fightWalk.Why == "area_escape";
        if (!_walkSkipMs || getMSTimeDiff(_walkSkipMs, now) > 1500)
            ResetWalkNotes();
        bool const tank = sBotLfgMgr->IsPartyTank(me);
        bool const outOfReach = WalkVictimOutOfReach(me);
        for (uint8 i = 0; i < WALK_ABILITY_COUNT; ++i)
            if (WalkAbilityApplies(me, WalkAbilities[i], tank, _fightWalk.Chase, _fightWalk.Urgent, outOfReach, _fightWalk.Why == "gather",
                _fightWalk.Why == "area_escape")
                && WalkAbilityReady(me, WalkAbilities[i]))
                _fightWalk.Ready.push_back(i);
        if (_walkPreCastRow < WALK_ABILITY_COUNT && getMSTimeDiff(_walkPreCastMs, now) <= 1000)
            _fightWalk.Used.push_back(_walkPreCastRow);
        _walkPreCastRow = 0xFF;
        return;
    }
    if (!fighting)
    {
        EndFightWalk(now, "combat_end");
        return;
    }
    float const step = std::hypot(me->GetPositionX() - _fightWalk.LastX, me->GetPositionY() - _fightWalk.LastY);
    // A teleport within the fight (Blink, Shadowstep, a leap) is walked distance; a map-scale jump is not.
    if (step < 60.0f)
        _fightWalk.Yd += step;
    _fightWalk.LastX = me->GetPositionX();
    _fightWalk.LastY = me->GetPositionY();
    if (me->isMoving() || step > 0.05f)
        _fightWalk.LastMoveMs = now;
    else if (getMSTimeDiff(_fightWalk.LastMoveMs, now) >= FIGHT_WALK_STILL_MS)
    {
        EndFightWalk(now, "stood");
        return;
    }
    // A walk spends a ready ability on the way (`UseWalkAbility`) every tick, whichever layer gave the order: a chase of an
    // enemy toward it (the engage, a dungeon pull, a restored band, the posture chase), a follow toward the unit followed,
    // any other walk toward the end of its spline; a layer that asked only when it gave the order may have met the global
    // cooldown of the rotation's last cast.
    // A moving tick that does not ask says why (`FightWalkNoAsk`): the fight_walk line of a walk no layer asked on names it.
    MotionMaster* const motion = me->GetMotionMaster();
    MovementGeneratorType const type = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    auto noAsk = [&](FightWalkNoAsk why)
    {
        ++_fightWalk.NoAsk[uint8(why)];
        _fightWalk.NoAskGen = uint8(type);
    };
    if (!me->isMoving())
    {
        if (step > 0.05f)
            noAsk(FightWalkNoAsk::NotMoving);
        return;
    }
    std::string const why = _fightWalk.Chase ? std::string("move") : _fightWalk.Why;
    if (type == CHASE_MOTION_TYPE || type == FOLLOW_MOTION_TYPE)
    {
        AbstractFollower const* const follower = dynamic_cast<AbstractFollower const*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE));
        Unit* const target = follower ? follower->GetTarget() : nullptr;
        // A chase left over from before a mechanic took the bot's feet is not hurried on: the mechanic has a place for the bot.
        if (!target || !target->IsInWorld() || me->IsWithinMeleeRange(target) || BotLeapLanding::PlaceHeld(me))
            noAsk(FightWalkNoAsk::InReach);
        else if (std::max(me->GetExactDist2d(target) - target->GetCombatReach(), SplineLeftYd(me)) < FIGHT_WALK_MIN_YD)
            noAsk(FightWalkNoAsk::GapShort);
        else if (type == CHASE_MOTION_TYPE && me->IsValidAttackTarget(target))
            UseWalkAbility(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), "chase", false, target);
        else
            UseWalkAbility(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), why.c_str(), _fightWalk.Urgent);
        return;
    }
    if (me->movespline->Finalized())
    {
        noAsk(FightWalkNoAsk::SplineDone);
        return;
    }
    G3D::Vector3 const dest = me->movespline->FinalDestination();
    bool const thrown = type == EFFECT_MOTION_TYPE && Thrown();
    Unit* const victim = me->GetVictim();
    switch (BotGroundWalk::AskInFlight(thrown, !sBotLfgMgr->IsPartyTank(me) && ResolveCombatPosture(me) == CombatPosture::Melee,
        victim && victim->IsAlive() && victim->IsInCombat() && me->IsValidAttackTarget(victim), _hazardAvoidActive || !_encounterSoakCaster.IsEmpty()))
    {
        case BotGroundWalk::FlightAsk::Return:
            UseWalkAbility(victim->GetPositionX(), victim->GetPositionY(), victim->GetPositionZ(), "thrown", false, victim);
            return;
        case BotGroundWalk::FlightAsk::Nothing:
            noAsk(FightWalkNoAsk::Thrown);
            return;
        case BotGroundWalk::FlightAsk::Walk:
            break;
    }
    // A melee dealer on its way to the creature it is ordered to kill first charges at it as a chase does: the walk itself ends at a point beside it.
    if (Creature* const ordered = _strikeWalking && ResolveCombatPosture(me) == CombatPosture::Melee ? OrderedKillFirst() : nullptr;
        ordered && me->IsValidAttackTarget(ordered) && me->GetExactDist2d(ordered) - ordered->GetCombatReach() >= FIGHT_WALK_MIN_YD
        && UseWalkAbility(ordered->GetPositionX(), ordered->GetPositionY(), ordered->GetPositionZ(), "chase", false, ordered) == 2)
        return;
    // A walk of short legs (path corners, follow stops) toward a farther target asks toward that target.
    float tx = dest.x;
    float ty = dest.y;
    float tz = dest.z;
    if (me->GetExactDist2d(tx, ty) < FIGHT_WALK_MIN_YD)
        BotSteer::GetWalkTarget(me->GetGUID(), dest, tx, ty, tz);
    if (me->GetExactDist2d(tx, ty) < FIGHT_WALK_MIN_YD)
    {
        noAsk(FightWalkNoAsk::LegShort);
        return;
    }
    UseWalkAbility(tx, ty, tz, why.c_str(), _fightWalk.Urgent);
}

void BotAI::EndFightWalk(uint32 now, char const* how)
{
    FightWalk const walk = std::move(_fightWalk);
    _fightWalk = FightWalk();
    std::array<char const*, 32> const skip = _walkSkip;
    std::array<float, 32> const skipYd = _walkSkipYd;
    char const* const gate = _walkGate;
    uint32 const calls = _walkCalls;
    float const maxYd = _walkMaxYd;
    float const maxChaseYd = _walkMaxChaseYd;
    float const maxLeftYd = std::max(_walkMaxLeftYd, _walkMaxYd);
    ResetWalkNotes();
    _walkSkipMs = 0;
    if (walk.Yd < FIGHT_WALK_MIN_YD)
        return;
    uint32 const walkMs = getMSTimeDiff(walk.StartMs, walk.LastMoveMs ? walk.LastMoveMs : now);
    std::string readyUnused;
    std::string unusedWhy;
    uint32 readyUnusedN = 0;
    for (uint8 row : walk.Ready)
    {
        if (std::find(walk.Used.begin(), walk.Used.end(), row) != walk.Used.end())
            continue;
        // A row the walk was too short for was not owed.
        if (!walk.Urgent && walk.Yd < WalkAbilities[row].MinYd)
            continue;
        if (!readyUnused.empty())
            readyUnused += ',';
        readyUnused += WalkAbilities[row].Name;
        ++readyUnusedN;
        // Why the row stayed unused: the last reason `UseWalkAbility` passed over it, else why it returned before the
        // table, else that no layer asked it on this walk.
        if (!unusedWhy.empty())
            unusedWhy += ',';
        unusedWhy += WalkAbilities[row].Name;
        unusedWhy += ':';
        unusedWhy += skip[row] ? skip[row] : gate ? gate : calls ? "not_reached" : "no_call";
        if (skip[row])
            unusedWhy += Trinity::StringFormat("@{:.0f}", skipYd[row]);
    }
    // A ready row is owed when some call on the walk had at least the row's minimum left: the gap or the walk's end for a
    // gap closer, dash or leap (toward the victim for a charge), the spline's walk left for a speed row.
    std::string owed;
    uint32 owedN = 0;
    for (uint8 row : walk.Ready)
    {
        WalkAbility const& r = WalkAbilities[row];
        bool const speed = r.Kind == WalkAbilityKind::SelfSpeed || r.Kind == WalkAbilityKind::GroupSpeed
            || r.Kind == WalkAbilityKind::GroundSpeed;
        float const had = speed ? maxLeftYd : r.Kind == WalkAbilityKind::TargetCharge ? maxChaseYd : maxYd;
        if (had < (walk.Urgent ? std::min(r.MinYd, URGENT_WALK_MIN_YD) : r.MinYd))
            continue;
        if (!owed.empty())
            owed += ',';
        owed += r.Name;
        ++owedN;
    }
    std::string noAsk;
    static char const* const NoAskNames[] = { "in_reach", "gap_short", "leg_short", "spline_done", "not_moving", "thrown" };
    for (uint8 i = 0; i < walk.NoAsk.size(); ++i)
        if (walk.NoAsk[i])
            noAsk += Trinity::StringFormat("{}{}:{}", noAsk.empty() ? "" : ",", NoAskNames[i], walk.NoAsk[i]);
    std::string used;
    for (uint8 row : walk.Used)
    {
        if (!used.empty())
            used += ',';
        used += WalkAbilities[row].Name;
    }
    std::string const spec = BotRotationMgr::GetSpecName(uint32(me->GetPrimarySpecialization()));
    char const* const role = EncounterRole(me);
    BotEvent("Combat", "encounter", "walk").Bot(me).UInt("class", me->GetClass()).Str("spec", spec).Str("role", role)
        .Str("why", walk.Why).Bool("chase", walk.Chase).Bool("urgent", walk.Urgent).Real("walk_yd", walk.Yd)
        .Real("walk_s", walkMs / 1000.0).Str("ready_unused", readyUnused).UInt("ready_unused_n", readyUnusedN)
        .Str("used", used).Str("end", how).Str("unused_why", unusedWhy).UInt("calls", calls).Str("owed", owed).UInt("owed_n", owedN)
        .Real("max_yd", maxYd).Real("max_left_yd", maxLeftYd).Str("no_ask", noAsk).UInt("no_ask_gen", walk.NoAskGen).Emit();
    TC_LOG_INFO("bots", "Bot '{}' fight_walk class {} spec {} role {} why {} yd {:.1f} s {:.2f} ready_unused [{}] used [{}] end {} map {} unused_why [{}] calls {} owed [{}] max_yd {:.1f} no_ask [{}] gen {}",
        me->GetName(), uint32(me->GetClass()), spec, role, walk.Why, walk.Yd, walkMs / 1000.0, readyUnused, used, how, me->GetMapId(),
        unusedWhy, calls, owed, maxYd, noAsk, uint32(walk.NoAskGen));
}

bool BotAI::PaceAbilityKind(uint32 spell, bool& jump, bool& group)
{
    uint8 const row = WalkAbilityRowOf(spell);
    if (row >= WALK_ABILITY_COUNT || WalkAbilities[row].Kind == WalkAbilityKind::TargetCharge)
        return false;
    jump = WalkAbilities[row].Kind == WalkAbilityKind::ForwardTeleport || WalkAbilities[row].Kind == WalkAbilityKind::PointLeap;
    group = WalkAbilities[row].Kind == WalkAbilityKind::GroupSpeed;
    return true;
}

bool BotAI::UsePaceAbility(Player* bot, uint32 spell, float x, float y, float z)
{
    BotAI* const ai = bot ? dynamic_cast<BotAI*>(bot->GetAI()) : nullptr;
    return ai && !BotPassageOrders::CastUncovers(bot) && ai->UseWalkAbility(x, y, z, "travel", false, nullptr, spell) != 0;
}

namespace
{
    /// The milliseconds until \a bot has \a row again: its cooldown, or the next charge with none banked.
    uint32 WalkAbilityWaitMs(Player* bot, WalkAbility const& row)
    {
        uint32 const cast = WalkAbilityCastSpell(bot, row);
        SpellInfo const* const info = cast ? sSpellMgr->GetSpellInfo(cast, bot->GetMap()->GetDifficultyID()) : nullptr;
        if (!info)
            return std::numeric_limits<uint32>::max();
        int64 leftMs = duration_cast<Milliseconds>(bot->GetSpellHistory()->GetRemainingCooldown(info)).count();
        if (!bot->GetSpellHistory()->HasCharge(info->ChargeCategoryId))
            leftMs = std::max<int64>(leftMs, bot->GetSpellHistory()->GetChargeRecoveryRemaining(info->ChargeCategoryId));
        return uint32(std::clamp<int64>(leftMs, 0, std::numeric_limits<uint32>::max()));
    }

    /// Whether \a row is a speed ability, the bot's own or one for the party round it (\a leap: a leap), a passage counts on and \a bot has it,
    /// ready within \a withinMs.
    bool PassageRow(Player* bot, WalkAbility const& row, bool leap, uint32 withinMs = 0)
    {
        if (!(leap ? row.Kind == WalkAbilityKind::PointLeap : row.Kind == WalkAbilityKind::SelfSpeed || row.Kind == WalkAbilityKind::GroupSpeed)
            || row.Use == WalkUse::Urgent
            || (row.Forms && !(row.Forms & (uint64(1) << bot->GetShapeshiftForm()))))
            return false;
        return WalkAbilityReady(bot, row) || (withinMs && bot->HasSpell(row.Spell) && (!row.NeedsSpell || bot->HasSpell(row.NeedsSpell))
            && WalkAbilityWaitMs(bot, row) <= withinMs);
    }

    /// The spell that carries the row's speed: Divine Steed casts another one on the paladin.
    SpellInfo const* PassageSpell(Player* bot, WalkAbility const& row)
    {
        constexpr uint32 SPELL_DIVINE_STEED = 190784, SPELL_DIVINE_STEED_SPEED = 221883;
        uint32 const spell = WalkAbilityCastSpell(bot, row);
        return sSpellMgr->GetSpellInfo(spell == SPELL_DIVINE_STEED ? SPELL_DIVINE_STEED_SPEED : spell, bot->GetMap()->GetDifficultyID());
    }
}

bool BotAI::UsePassageAbility(Player* bot, bool leap, float minSec, float x, float y, float z)
{
    BotAI* const ai = bot ? dynamic_cast<BotAI*>(bot->GetAI()) : nullptr;
    if (!ai)
        return false;
    // One in its own swift form gains nothing from another speed spell, but the party round it does: the plan of the walk counts on that one.
    bool const spedUp = !leap && BotPaceOrders::EffectRate(bot) >= BotPaceRules::SPED_UP_RATE;
    auto const lasts = [&](WalkAbility const& row)
    {
        SpellInfo const* const info = PassageSpell(bot, row);
        return info && (info->CalcDuration(bot) < 0 || info->CalcDuration(bot) / 1000.0f >= minSec);
    };
    for (WalkAbility const& row : WalkAbilities)
        if (!(spedUp && row.Kind != WalkAbilityKind::GroupSpeed) && PassageRow(bot, row, leap) && (leap || lasts(row)) && ai->UseWalkAbility(x, y, z, "passage", false, nullptr, row.Spell))
            return true;
    return false;
}

std::vector<uint32> BotAI::PassageWaits(Player* bot)
{
    std::vector<uint32> waits;
    for (WalkAbility const& row : WalkAbilities)
        for (bool const leap : { false, true })
            if (!PassageRow(bot, row, leap) && PassageRow(bot, row, leap, std::numeric_limits<uint32>::max()))
                waits.push_back(WalkAbilityWaitMs(bot, row));
    return waits;
}

std::pair<float, float> BotAI::PassageAllySpeed(Player* bot, uint32 withinMs)
{
    constexpr uint32 SPELL_DEATHS_ADVANCE = 48265, SPELL_VAMPIRIC_SPEED = 434028, SPELL_VAMPIRIC_SPEED_ALLIES = 434029;
    std::pair<float, float> best{ 0.0f, 0.0f };
    for (WalkAbility const& row : WalkAbilities)
    {
        // Allies gain from a speed cast on the party, and from Death's Advance with Vampiric Speed.
        bool const vampiric = row.Spell == SPELL_DEATHS_ADVANCE && bot->HasSpell(SPELL_VAMPIRIC_SPEED);
        if ((row.Kind != WalkAbilityKind::GroupSpeed && !vampiric) || !PassageRow(bot, row, false, withinMs))
            continue;
        SpellInfo const* const info = vampiric ? sSpellMgr->GetSpellInfo(SPELL_VAMPIRIC_SPEED_ALLIES, bot->GetMap()->GetDifficultyID()) : PassageSpell(bot, row);
        if (!info)
            continue;
        float share = 0.0f;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsAura(SPELL_AURA_MOD_INCREASE_SPEED))
                share = std::max(share, float(effect.CalcValue(bot)) / 100.0f);
        float const sec = std::max(0, info->CalcDuration(bot)) / 1000.0f;
        if (share * sec > best.first * best.second)
            best = { share, sec };
    }
    return best;
}

BotPassageRules::Gain BotAI::PassageGain(Player* bot, uint32 withinMs)
{
    BotPassageRules::Gain gain;
    for (WalkAbility const& row : WalkAbilities)
    {
        if (PassageRow(bot, row, true, withinMs))
            gain.LeapYd = std::max(gain.LeapYd, row.RangeYd * 0.9f);
        if (!PassageRow(bot, row, false, withinMs))
            continue;
        SpellInfo const* const info = PassageSpell(bot, row);
        if (!info)
            continue;
        float share = 0.0f;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsAura(SPELL_AURA_MOD_INCREASE_SPEED) || effect.IsAura(SPELL_AURA_MOD_SPEED_ALWAYS))
                share = std::max(share, float(effect.CalcValue(bot)) / 100.0f);
        if (int32 const lasts = info->CalcDuration(bot); lasts > 0)
            gain.SpeedSec = std::max(gain.SpeedSec, lasts / 1000.0f * share);
        else if (lasts < 0)
            gain.Rate = std::max(gain.Rate, 1.0f + share);
    }
    return gain;
}

bool BotAI::BeyondHealer(Player* bot, float x, float y)
{
    Group const* const group = bot->GetGroup();
    if (!group || group->isRaidGroup() || !bot->GetMap()->IsDungeon())
        return false;
    bool beyond = false;
    for (GroupReference const& ref : group->GetMembers())
        if (Player* const healer = ref.GetSource(); healer && healer->IsAlive() && healer->IsInMap(bot) && sBotRotationMgr->IsPartyHealer(healer))
        {
            Position place;
            if (!BotPullChainOrders::StackAnchor(healer, place))
                place = healer->GetPosition();
            if (!BotHealerReach::BeyondHealer(place.GetExactDist2d(x, y), sBotRotationMgr->HealRange(healer)))
                return false;
            beyond = true;
        }
    return beyond;
}

bool BotAI::PartsFromParty(Unit const* target) const
{
    Group const* const group = me->GetGroup();
    if (!group || group->isRaidGroup() || !me->GetMap()->IsDungeon() || sBotLfgMgr->IsPartyTank(me))
        return false;
    if (InstanceScript const* const script = me->GetInstanceScript(); script && script->IsEncounterInProgress())
        return false;
    // The prison of a member left behind is where the party goes.
    if (Creature const* const creature = target->ToCreature(); creature && BotPullChainOrders::HoldsMember(me, creature))
        return false;
    // One that burns the whole party until it is dead costs more than the heals on the way to it.
    if (Creature const* const creature = target->ToCreature(); creature && !sBotRotationMgr->IsPartyHealer(me) && creature->IsInCombat() && BurnsParty(creature) > 0.0)
        return false;
    constexpr float RangedReachYd = 30.0f;
    float const reachYd = ResolveCombatPosture(me) == CombatPosture::Melee ? me->GetMeleeRange(target) : target->GetCombatReach() + RangedReachYd;
    float const walkYd = std::max(0.0f, me->GetExactDist2d(target) - reachYd);
    if (walkYd <= 0.0f)
        return false;
    float const angle = me->GetAbsoluteAngle(target);
    Position const place(me->GetPositionX() + walkYd * std::cos(angle), me->GetPositionY() + walkYd * std::sin(angle), me->GetPositionZ());
    Player const* tank = nullptr;
    Player* healer = nullptr;
    for (GroupReference const& ref : group->GetMembers())
        if (Player* const member = ref.GetSource(); member && member->IsAlive() && member->IsInMap(me))
        {
            tank = sBotLfgMgr->IsPartyTank(member) ? member : tank;
            healer = sBotRotationMgr->IsPartyHealer(member) ? member : healer;
        }
    bool const isHealer = healer == me;
    if (!healer || (isHealer && !tank))
        return false;
    return BotHealerReach::PartsFromParty(isHealer, walkYd, !isHealer && BeyondHealer(me, place.GetPositionX(), place.GetPositionY()) ? std::numeric_limits<float>::max() : 0.0f,
        tank ? tank->GetExactDist2d(place) : 0.0f, tank ? tank->GetExactDist2d(target) : std::numeric_limits<float>::max(), sBotRotationMgr->HealRange(healer));
}

char const* BotAI::RefusedLanding(float landX, float landY, float landZ, Unit const* chased, bool escapes) const
{
    BotGapCloser::Landing landing;
    landing.Swims = Swims(landX, landY, landZ);
    landing.SwimsNow = landing.Swims && me->IsInWater();
    landing.InFight = me->IsInCombat() && me->GetMap()->IsDungeon() && !sBotLfgMgr->IsPartyTank(me) && !sBotRotationMgr->IsPartyHealer(me);
    landing.Escapes = escapes;
    if (landing.InFight && !landing.Escapes)
    {
        if (Unit* const held = chased ? chased->GetVictim() : nullptr; held && held != me && held->IsPlayer() && sBotLfgMgr->IsPartyTank(held->ToPlayer()))
        {
            Position stand;
            if (!BotPullChainOrders::StackAnchor(me, stand))
                stand = held->GetPosition();
            landing.VictimComes = BotPullChainRules::ChargeWaits(chased->isMoving(), true, stand.GetExactDist2d(landX, landY), stand.GetExactDist2d(me));
        }
        if (Group const* const group = me->GetGroup())
            for (GroupReference const& ref : group->GetMembers())
                if (Player* const member = ref.GetSource(); member && member->IsAlive() && member->IsInMap(me) && sBotRotationMgr->IsPartyHealer(member))
                {
                    float const yd = member->GetExactDist2d(landX, landY);
                    if (landing.HealerYd >= 0.0f && landing.HealerYd <= yd)
                        continue;
                    landing.HealerYd = yd;
                    landing.HealerNowYd = member->GetExactDist2d(me);
                }
    }
    return BotGapCloser::Refuses(landing);
}

BotLeapLanding::Carry BotLeapLanding::CarryOf(SpellInfo const* info)
{
    if (info->Id == SPELL_FEL_RUSH)
    {
        SpellInfo const* const run = sSpellMgr->GetSpellInfo(SPELL_FEL_RUSH_MOVE, DIFFICULTY_NONE);
        if (run)
            for (SpellEffectInfo const& effect : run->GetEffects())
                if (effect.IsAura(SPELL_AURA_SET_SPEED))
                    return { float(effect.CalcValue()) * float(run->GetDuration()) / float(IN_MILLISECONDS), false };
        return {};
    }
    // A knockback of the caster from the point in front of it.
    for (SpellEffectInfo const& effect : info->GetEffects())
        if (effect.IsEffect(SPELL_EFFECT_KNOCK_BACK_DEST) && effect.TargetA.GetTarget() == TARGET_UNIT_CASTER
            && effect.TargetB.GetTarget() == TARGET_DEST_CASTER_FRONT)
        {
            RadialKnock const knock{ std::fabs(float(effect.MiscValue) * 0.1f), std::max(0.0f, float(effect.CalcValue()) * 0.1f) };
            return { knock.LevelYd(), true, knock.SpeedXY, knock.SpeedZ };
        }
    return {};
}

bool BotLeapLanding::PlaceHeld(Player const* bot)
{
    BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI());
    switch (ai ? ai->MoveOwnerLive() : MoveOwner::None)
    {
        case MoveOwner::Soak:
        case MoveOwner::Intercept:
        case MoveOwner::Arena:
        case MoveOwner::WalkOut:
        case MoveOwner::Cover:
            return true;
        default:
            return false;
    }
}

char const* BotLeapLanding::Refused(Player* bot, SpellInfo const* info, Ask const& ask, float& facing)
{
    facing = bot->GetOrientation();
    Carry const carry = CarryOf(info);
    BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI());
    if (carry.Yd <= 0.0f || !ai)
        return nullptr;
    if (bot->HasUnitState(UNIT_STATE_ROOT) || bot->HasUnitMovementFlag(MOVEMENTFLAG_ROOT))
        return "rooted";
    if (bot->HasUnitState(UNIT_STATE_JUMPING | UNIT_STATE_CHARGING) || (carry.Back && BotAI::IsThrown(bot)))
        return "in_flight";
    // A mechanic, an order or a shelter that holds the bot's feet has a place for it. The assist gives way to the claims of a stand,
    // the stand to the mechanics an assist's chase would replace.
    float dropX = 0.0f;
    float dropY = 0.0f;
    if (!ask.Escapes && (!BotAI::WouldMoveBot(bot, MoveOwner::Assist) || !BotAI::WouldMoveBot(bot, MoveOwner::Stand) || BotShelterOrders::HoldsMember(bot)
        || BotPassageOrders::HoldsBot(bot) || ai->IsEncounterWalkingOut() || ai->IsHazardEscaping() || ai->IsChaseHeldAtGround()
        || ai->GetCarriedSpot(dropX, dropY)))
        return "ordered_place";

    auto const refusedAt = [&](float x, float y, float z) -> char const*
    {
        if (ask.Goal && ask.Goal->GetExactDist2d(x, y) > ask.Goal->GetExactDist2d(bot))
            return "off_way";
        if (BotEncounter::WalkEntersFrontShape(bot, x, y))
            return "through_front_shape";
        if (BotHazard::LandsInCastArea(bot, x, y))
            return "lands_in_cast_area";
        if (!ask.Escapes && BotSoakOrders::LeavesWholePartyCircle(bot, x, y))
            return "leaves_circle";
        if (!bot->IsImmuneToEnvironmentalDamage())
            if (BotHazard::LiquidContact const liquid = BotHazard::GetLiquidContact(bot, x, y, z); liquid.Contact && liquid.Harmful)
                return "lands_in_liquid";
        if (!ask.Escapes && BotPlaceOrders::LandsLateForArc(bot, x, y, carry.Back ? 2.0f * carry.SpeedZ / float(Movement::gravity) : 0.0f))
            return "late_for_arc";
        if (carry.Back && ask.Victim && !ask.Victim->IsWithinLOS(x, y, z + bot->GetCollisionHeight()))
            return "victim_unseen";
        if (bot->GetMap()->IsDungeon() && !BotWakeGate::MemberMoveAllowed(bot, x, y, z, "gap_closer", 0.0f, false))
            return "near_unpulled";
        return LeapRefused(bot, *ai, { .Spell = info->Id, .X = x, .Y = y, .Z = z, .Yd = carry.Yd, .Chased = carry.Back ? nullptr : ask.Victim,
            .Tank = sBotLfgMgr->IsPartyTank(bot), .Escapes = ask.Escapes, .Touches = true });
    };

    // The way the bot goes: at the goal, else a rush at the victim and a retreat straight back.
    float const wanted = ask.Goal ? bot->GetAbsoluteAngle(*ask.Goal) : !carry.Back ? (ask.Victim ? bot->GetAbsoluteAngle(ask.Victim) : facing)
        : facing + float(M_PI);
    constexpr float FALL_STEP_SEC = 0.1f;
    constexpr float FALL_MAX_SEC = 0.6f;        // 14 yd below where it began
    constexpr float FALL_MEETS_YD = 1.0f;
    constexpr float SIDES[] = { 0.0f, float(M_PI) / 4.0f, -float(M_PI) / 4.0f, float(M_PI) / 2.0f, -float(M_PI) / 2.0f };
    char const* first = nullptr;
    for (float const side : SIDES)
    {
        float const way = wanted + side;
        float x = bot->GetPositionX() + std::cos(way) * carry.Yd;
        float y = bot->GetPositionY() + std::sin(way) * carry.Yd;
        float floor = EncounterSpotFloor(bot, x, y);
        // Over ground that falls away the flight goes on past its level length until it meets the floor: over an edge it ends far below.
        bool meets = !carry.Back;
        for (float sec = carry.Back ? 2.0f * carry.SpeedZ / float(Movement::gravity) : 0.0f, last = sec + FALL_MAX_SEC; !meets && sec <= last; sec += FALL_STEP_SEC)
        {
            x = bot->GetPositionX() + std::cos(way) * carry.SpeedXY * sec;
            y = bot->GetPositionY() + std::sin(way) * carry.SpeedXY * sec;
            floor = EncounterSpotFloor(bot, x, y);
            meets = bot->GetPositionZ() + carry.SpeedZ * sec - float(Movement::gravity) / 2.0f * sec * sec <= floor + FALL_MEETS_YD;
        }
        char const* const refused = meets ? refusedAt(x, y, floor) : "flies_off_edge";
        if (!refused)
        {
            facing = Position::NormalizeOrientation(carry.Back ? way + float(M_PI) : way);
            return nullptr;
        }
        if (!first)
            first = refused;
        // A rush goes where it is aimed or not at all.
        if (!carry.Back)
            break;
    }
    return first;
}

void BotLeapLanding::Turn(Player* bot, float facing)
{
    if (bot->isMoving())
        bot->StopMoving();
    bot->SetOrientation(facing);
    bot->SetFacingTo(facing);
}

uint8 BotAI::UseWalkAbility(float x, float y, float z, char const* why, bool urgent, Unit* target, uint32 only)
{
    BotPerf::Scope const perf(BotPerf::Id::WalkAbility);
    NoteWalkWhy(why);
    uint32 const now = getMSTime();
    _walkSkipMs = now ? now : 1;
    ++_walkCalls;
    // At most one attempt a second: a walk re-issued every tick asks once.
    constexpr uint32 WalkAbilityRetryMs = 1000;
    if (!me->IsAlive() || me->IsMounted() || me->GetVehicle() || me->IsBeingTeleported())
    {
        NoteWalkGate("unable");
        return 0;
    }
    bool const tank = sBotLfgMgr->IsPartyTank(me);
    // A melee bot's walk to a point beside its victim (a melee stand, a chase that a layer goes on with as point orders) is
    // a walk to the victim: the gap closers apply to it.
    if (!target && !urgent && !tank && (!strcmp(why, "move") || !strcmp(why, "melee") || !strcmp(why, "reach"))
        && ResolveCombatPosture(me) == CombatPosture::Melee)
        if (Unit* const victim = me->GetVictim())
            if (victim->IsInWorld() && victim->IsInCombat() && me->IsValidAttackTarget(victim)
                && victim->GetExactDist2d(x, y) <= victim->GetCombatReach() + me->GetMeleeRange(victim) + 2.0f)
            {
                target = victim;
                x = victim->GetPositionX();
                y = victim->GetPositionY();
                z = victim->GetPositionZ();
            }
    // The tank spends a row only on its approach to its victim: on a walk to a point (a hazard escape) it would drag the
    // boss through the raid. Another bot closes only on an enemy already in the fight.
    // A tank's gather walk (`BotPullApproachOrders`) is a walk to a point ahead of the creatures it drew.
    bool const gather = tank && !target && !strcmp(why, "gather");
    // A tank that a cast area is about to strike leaves it at once: its creatures follow it out.
    bool const escape = tank && !target && urgent && !strcmp(why, "area_escape");
    // A gather tagger's walk to its creature starts before the party's fight reaches it.
    // So does a member's walk behind the puller; it spends speed alone, a leap off the puller's trail lands beside what is not drawn.
    // On its own clear way to the stand it blinks too: the landing is asked for what is not drawn.
    bool const standWay = !tank && !target && !strcmp(why, "stand_way");
    bool const follow = standWay || (!tank && !target && !strcmp(why, "follow"));
    bool const tag = follow || (!tank && !target && !strcmp(why, "tag"));
    if (char const* const gate = target ? (tank ? nullptr : !me->IsInCombat() ? "bot_out_of_combat"
            : !target->IsInCombat() ? "victim_out_of_combat" : nullptr)
        : gather || escape || tag || only ? nullptr : tank ? "tank_point" : !me->IsInCombat() ? "bot_out_of_combat" : nullptr)
    {
        NoteWalkGate(gate);
        return 0;
    }
    // The puller of a gather spends none on a creature that is on it: that one follows, and a leap to it leaves the planned way. Nor while the draw
    // waits for the healer or the trail: the way goes on from there.
    if (tank && target && target->GetVictim() == me && BotPullApproachOrders::DrawsGather(me))
    {
        NoteWalkGate("gather_follows");
        return 0;
    }
    bool const chase = target != nullptr;
    // A walk to the victim is as long as the gap to its melee edge. A speed spell is worth the walk the bot has left on
    // its spline when that is longer (a chase round the victim to its back).
    float const yd = chase ? std::max(0.0f, me->GetExactDist2d(target) - target->GetCombatReach() - me->GetCombatReach())
        : me->GetExactDist2d(x, y);
    float const walkLeft = me->isMoving() ? std::max(yd, SplineLeftYd(me)) : yd;
    _walkMaxYd = std::max(_walkMaxYd, yd);
    _walkMaxLeftYd = std::max(_walkMaxLeftYd, walkLeft);
    if (chase)
        _walkMaxChaseYd = std::max(_walkMaxChaseYd, yd);
    // A walk that began as one to a point turns into one to the victim: the gap closers ready now were ready on it.
    if (chase && _fightWalk.Active)
        for (uint8 i = 0; i < WALK_ABILITY_COUNT; ++i)
            if (WalkAbilities[i].Kind == WalkAbilityKind::TargetCharge && yd >= WalkAbilities[i].MinYd
                && std::find(_fightWalk.Ready.begin(), _fightWalk.Ready.end(), i) == _fightWalk.Ready.end()
                && WalkAbilityApplies(me, WalkAbilities[i], tank, chase, urgent, true, false, false) && WalkAbilityReady(me, WalkAbilities[i]))
                _fightWalk.Ready.push_back(i);
    if (me->HasUnitState(UNIT_STATE_CASTING))
    {
        NoteWalkGate("casting");
        return 0;
    }
    if (_walkAbilityMs && getMSTimeDiff(_walkAbilityMs, now) < WalkAbilityRetryMs)
        return 0;
    // On a passage, from the walk to its start on, only its own casts are made: the way under a concealment takes them all.
    bool const passage = !strcmp(why, "passage");
    if (!passage && BotPassageOrders::HoldsBot(me))
    {
        NoteWalkGate("passage");
        return 0;
    }
    // A victim off its floor is not jumped to: one that hovers or stands perched over the floor under it (the bot would
    // land in the air beside it). A charge or teleport to a victim standing on a floor lands on that floor; a dash or leap
    // toward a victim on another level (a ledge above or below) has its landing checked (floor, sight, a walk about as long
    // as the jump). Read once, for the first row that gets that far.
    int8 hoverState = -1;
    auto victimOffFloor = [&]() -> char const*
    {
        if (!chase)
            return nullptr;
        if (hoverState >= 0)
            return hoverState ? "off_floor_hover" : nullptr;
        float under = target->GetPositionZ() + 0.5f;
        me->UpdateAllowedPositionZ(target->GetPositionX(), target->GetPositionY(), under);
        hoverState = target->GetPositionZ() - under > 3.0f ? 1 : 0;
        if (!hoverState)
            return nullptr;
        _walkAbilityMs = now ? now : 1;
        BotEvent("Combat", "encounter", "move_ability").Bot(me).Str("why", why).Str("result", "off_floor_hover").UInt("entry", target->GetEntry())
            .Real("victim_z", target->GetPositionZ()).Real("floor_z", under).Real("bot_z", me->GetPositionZ())
            .Real("gap_yd", me->GetExactDist2d(target)).Emit();
        return "off_floor_hover";
    };
    bool const outOfReach = chase || WalkVictimOutOfReach(me);
    float const angle = chase ? me->GetAbsoluteAngle(target) : me->GetAbsoluteAngle(x, y);
    // The walk's navmesh path, computed once for the first teleport or leap considered: a dash or leap is aimed along it
    // (the point it reaches after the jump's length), not straight at the walk's end round a corner.
    bool pathDone = false;
    Movement::PointsArray pathPoints;
    float pathYd = 0.0f;
    auto aimAlongPath = [&](float along, float& ax, float& ay)
    {
        ax = me->GetPositionX() + std::cos(angle) * along;
        ay = me->GetPositionY() + std::sin(angle) * along;
        if (pathPoints.size() < 2)
            return;
        float left = along;
        for (std::size_t i = 1; i < pathPoints.size(); ++i)
        {
            G3D::Vector3 const& a = pathPoints[i - 1];
            G3D::Vector3 const& b = pathPoints[i];
            float const seg = std::hypot(b.x - a.x, b.y - a.y);
            if (seg >= left && seg > 0.0f)
            {
                ax = a.x + (b.x - a.x) * (left / seg);
                ay = a.y + (b.y - a.y) * (left / seg);
                return;
            }
            left -= seg;
        }
        ax = pathPoints.back().x;
        ay = pathPoints.back().y;
    };
    bool const escapes = (urgent && !chase) || escape || !strcmp(why, "hazard_escape") || !strcmp(why, "cover")
        || !strcmp(why, "kick");
    auto const refusedLanding = [&](float landX, float landY, float landZ) { return RefusedLanding(landX, landY, landZ, chase ? target : nullptr, escapes); };
    // The drawn creatures at the gathering tank's heels and round it (`GATHER_*`).
    bool const gatherDrawn = gather && me->IsInCombat();
    bool const regroup = gather && _gatherRegroup;
    uint32 heels = 0;
    uint32 pack = 0;
    if (gatherDrawn)
        for (Unit* const attacker : me->getAttackers())
        {
            if (!attacker || !attacker->IsAlive())
                continue;
            float const d = me->GetExactDist2d(attacker);
            if (d <= GATHER_HEELS_YD)
                ++heels;
            if (d <= GATHER_PACK_YD)
                ++pack;
        }
    char const* pace = "";
    for (uint8 i = 0; i < WALK_ABILITY_COUNT; ++i)
    {
        WalkAbility const& row = WalkAbilities[i];
        pace = "";
        // A walk between two pulls spends the one row the controller names, by its form alone.
        if (only ? row.Spell != only || (row.Forms && !(row.Forms & (uint64(1) << me->GetShapeshiftForm())))
            : !WalkAbilityApplies(me, row, tank, chase, urgent, outOfReach, gather, escape)
                || (row.Kind == WalkAbilityKind::BackLeap && strcmp(why, "hazard_escape")))
        {
            NoteWalkSkip(i, "not_applicable", yd);
            continue;
        }
        bool const speed = row.Kind == WalkAbilityKind::SelfSpeed || row.Kind == WalkAbilityKind::GroupSpeed
            || row.Kind == WalkAbilityKind::GroundSpeed;
        if (follow && !speed && !(standWay && row.Kind == WalkAbilityKind::ForwardTeleport))
        {
            NoteWalkSkip(i, "not_applicable", yd);
            continue;
        }
        if ((speed ? walkLeft : yd) < (urgent ? std::min(row.MinYd, URGENT_WALK_MIN_YD) : row.MinYd))
        {
            NoteWalkSkip(i, "short", speed ? walkLeft : yd);
            continue;
        }
        if (!WalkAbilityReady(me, row))
        {
            NoteWalkSkip(i, "not_ready", yd);
            continue;
        }
        // The gather's walk to a creature that imprisons spends it: that is ready again soon after the creature's first prison.
        if (row.EndsRoot && (BotPullApproachOrders::JailerFights(me) || (!gather && BotPullApproachOrders::JailerAhead(me))))
        {
            NoteWalkSkip(i, "kept_for_root", yd);
            continue;
        }
        if (gather && !me->IsInCombat())
            if (SpellInfo const* const charged = sSpellMgr->GetSpellInfo(WalkAbilityCastSpell(me, row), me->GetMap()->GetDifficultyID());
                charged && charged->ChargeCategoryId && me->GetSpellHistory()->GetMaxCharges(charged->ChargeCategoryId) > 0
                && me->GetSpellHistory()->GetCharges(charged->ChargeCategoryId) <= GATHER_KEEP_CHARGES)
            {
                NoteWalkSkip(i, "kept_for_gather", yd);
                continue;
            }
        bool const dash = row.Kind == WalkAbilityKind::ForwardTeleport || row.Kind == WalkAbilityKind::PointLeap;
        bool const speedCast = row.Kind == WalkAbilityKind::SelfSpeed || row.Kind == WalkAbilityKind::GroupSpeed;
        if (gather && (dash || speedCast))
        {
            SpellInfo const* const charged = sSpellMgr->GetSpellInfo(WalkAbilityCastSpell(me, row), me->GetMap()->GetDifficultyID());
            int32 const charges = charged && charged->ChargeCategoryId && me->GetSpellHistory()->GetMaxCharges(charged->ChargeCategoryId) > 0
                ? me->GetSpellHistory()->GetCharges(charged->ChargeCategoryId) : -1;
            BotGatherKit::Pace decided = BotGatherKit::Pace::Hold;
            if (speedCast)
                decided = BotGatherKit::SpeedPace(gatherDrawn, pack, regroup, GATHER_PACK_MIN, _gatherWalkLeftSec, yd);
            else if (gatherDrawn)
                decided = BotGatherKit::DashPace(heels, yd, _gatherDashMs ? getMSTimeDiff(_gatherDashMs, now) : 0, charges, regroup,
                    BotGatherKit::LongLegYd(_gatherLastLeg, GATHER_LONG_LEG_YD, row.RangeYd,
                        _gatherLastLeg ? BotTankRules::DrawYd(BotTankTools::GatherTag(me).RangeYd) : 0.0f), GATHER_DASH_SPACING_MS, GATHER_KEEP_FOR_REGROUP);
            else
                decided = BotGatherKit::Pace::Regroup;   // out of combat: the charge keep above paces it
            if (dash && decided == BotGatherKit::Pace::LongLeg && BotPullApproachOrders::StrikeAwaitsUntouched(me))
            {
                NoteWalkSkip(i, "strike_first", yd);
                continue;
            }
            if (decided == BotGatherKit::Pace::Hold || decided == BotGatherKit::Pace::KeepCharge)
            {
                NoteWalkSkip(i, BotGatherKit::PaceName(decided), yd);
                continue;
            }
            pace = gatherDrawn ? BotGatherKit::PaceName(decided) : "walk_out";
        }
        // A speed spell on a bot already well sped up (another speed spell; not a form's own speed, Cat Form's 30%) is spent
        // for nothing.
        if ((row.Kind == WalkAbilityKind::SelfSpeed || (row.Kind == WalkAbilityKind::GroupSpeed && strcmp(why, "passage"))) && BotPaceOrders::EffectRate(me) >= 1.5f)
        {
            NoteWalkSkip(i, "sped_up", yd);
            continue;
        }
        // Felblade closes the gap with its strike: Fel Rush is kept while the victim is in its range.
        if (row.Spell == SPELL_FEL_RUSH && chase && me->HasSpell(SPELL_FELBLADE))
            if (SpellInfo const* const felblade = sSpellMgr->GetSpellInfo(SPELL_FELBLADE, me->GetMap()->GetDifficultyID());
                felblade && me->GetSpellHistory()->IsReady(felblade) && yd <= felblade->GetMaxRange(false, me))
            {
                NoteWalkSkip(i, "felblade_first", yd);
                continue;
            }
        // The global cooldown needs only the cast spell: read before the off-floor read and the path.
        uint32 const castId = WalkAbilityCastSpell(me, row);
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(castId, me->GetMap()->GetDifficultyID());
        if (!info || me->GetSpellHistory()->HasGlobalCooldown(info))
        {
            NoteWalkSkip(i, "gcd", yd);
            continue;
        }
        if (info->StartRecoveryTime && sBotRotationMgr->DeadlyDispelWaits(me))
        {
            NoteWalkSkip(i, "dispel_first", yd);
            continue;
        }
        if (speedCast && !urgent && BotBoonOrders::KeepsSpeed(me, std::max(info->RecoveryTime, info->CategoryRecoveryTime)))
        {
            NoteWalkSkip(i, "kept_for_way_on", yd);
            continue;
        }
        if (row.Kind == WalkAbilityKind::TargetCharge || row.Kind == WalkAbilityKind::PointLeap
            || row.Kind == WalkAbilityKind::ForwardTeleport)
            if (char const* const off = victimOffFloor())
            {
                NoteWalkSkip(i, off, yd);
                continue;
            }
        bool const jump = row.Kind == WalkAbilityKind::ForwardTeleport || row.Kind == WalkAbilityKind::PointLeap || row.Kind == WalkAbilityKind::BackLeap;
        // A dash of fixed length on a walk to the victim shorter than the dash by more than 5 yd would carry the bot well
        // past it; that needs no path.
        if (row.Kind == WalkAbilityKind::ForwardTeleport && !urgent && chase && yd < row.RangeYd - 5.0f)
        {
            NoteWalkSkip(i, "dash_long", yd);
            continue;
        }
        if (jump && !pathDone)
        {
            pathDone = true;
            BotPerf::CountActed(BotPerf::Id::WalkAbility);
            PathGenerator path(me);
            path.CalculatePath(x, y, z, false);
            if (!(path.GetPathType() & PATHFIND_NOPATH))
            {
                pathPoints = path.GetPath();
                for (std::size_t p = 1; p < pathPoints.size(); ++p)
                    pathYd += std::hypot(pathPoints[p].x - pathPoints[p - 1].x, pathPoints[p].y - pathPoints[p - 1].y);
            }
        }
        // The same on a walk to a point, along its path.
        if (row.Kind == WalkAbilityKind::ForwardTeleport && !urgent && !chase
            && (pathPoints.size() >= 2 ? pathYd : yd) < row.RangeYd - 5.0f)
        {
            NoteWalkSkip(i, "dash_long", yd);
            // The path was read for this call: the next is a second away, as after a refused landing.
            _walkAbilityMs = now ? now : 1;
            continue;
        }
        if (row.Kind == WalkAbilityKind::TargetCharge)
        {
            float const dist = me->GetExactDist(target) - target->GetCombatReach() - me->GetCombatReach();
            // Where it lands: behind the victim for Shadowstep, at its near side for a charge; not in the fight's no-go disk.
            float const landAngle = row.Spell == 36554 ? target->GetOrientation() + float(M_PI) : target->GetAbsoluteAngle(me);
            float const landX = target->GetPositionX() + std::cos(landAngle) * target->GetCombatReach();
            float const landY = target->GetPositionY() + std::sin(landAngle) * target->GetCombatReach();
            BotEncounter::NoGo noGo;
            char const* const refusedCharge = dist > info->GetMaxRange(false, me) ? "range_far"
                : dist < info->GetMinRange(false) ? "range_near" : !me->IsWithinLOSInMap(target) ? "los"
                : !me->IsValidAttackTarget(target) ? "invalid_target"
                : !tank && BossAheadOfTank(me, target) ? "ahead_of_tank"
                : BotFloor::DoorBetween(me, target) ? "door"
                : BotEncounter::ActiveNoGo(me, noGo) && BotEncounter::InsideNoGo(noGo, landX, landY, me->GetCombatReach()) ? "landing_no_go"
                : BotHazard::ChargeMeetsWanderer(me, landX, landY, target) ? "wanderer"
                : BotHazard::ChargeMeetsStrike(me, landX, landY, tank ? nullptr : target) ? "strike"
                : row.Spell != 36554 && BotHazard::ChargeMeetsTouch(me, landX, landY, target) ? "touch"
                : BotHazard::LandsInCastArea(me, landX, landY) || WayEntersGround(landX, landY) ? "landing_hazard"
                : BotHazard::LandsInReach(me, landX, landY, target) ? "landing_reach"
                : !tank && !BotGroundCross::LandsIn(BotGroundCross::TickPctAt(me, landX, landY), me->GetHealthPct()) ? "landing_ground"
                : BotWayOrders::Wakes(me, landX, landY, target->GetPositionZ()) ? "wakes_unpulled"
                : refusedLanding(landX, landY, target->GetPositionZ());
            if (refusedCharge)
            {
                NoteWalkSkip(i, refusedCharge, yd);
                continue;
            }
        }
        char const* refused = nullptr;
        float lx = 0.0f;
        float ly = 0.0f;
        float lz = 0.0f;
        float aim = angle;
        if (jump)
        {
            // The landing (`LeapRefused`). A teleport lands RangeYd along the
            // direction to the path's point RangeYd on; a leap lands on the path at the walk's end (the victim's near
            // side on a walk to it), or RangeYd along it.
            float reach = row.RangeYd;
            float ax = 0.0f;
            float ay = 0.0f;
            if (row.Kind == WalkAbilityKind::PointLeap)
            {
                float const toEnd = chase ? me->GetExactDist2d(target) - target->GetCombatReach() - 1.0f
                    : (pathPoints.size() >= 2 ? pathYd : yd);
                reach = std::min(std::max(0.0f, toEnd), row.RangeYd * 0.9f);
                aimAlongPath(reach, ax, ay);
                lx = ax;
                ly = ay;
                aim = me->GetAbsoluteAngle(ax, ay);
                reach = std::max(0.1f, me->GetExactDist2d(ax, ay));
            }
            else
            {
                aimAlongPath(reach, ax, ay);
                if (me->GetExactDist2d(ax, ay) > 1.0f)
                    aim = me->GetAbsoluteAngle(ax, ay);
                lx = me->GetPositionX() + std::cos(aim) * reach;
                ly = me->GetPositionY() + std::sin(aim) * reach;
            }
            lz = EncounterSpotFloor(me, lx, ly);
            refused = LeapRefused(me, *this, { .Spell = row.Spell, .X = lx, .Y = ly, .Z = lz, .Yd = reach, .Chased = chase ? target : nullptr, .Tank = tank,
                .Escapes = escapes, .Passage = passage, .Touches = row.Kind == WalkAbilityKind::PointLeap });
        }
        if (refused)
        {
            NoteWalkSkip(i, refused, yd);
            _walkAbilityMs = now ? now : 1;
            BotEvent("Combat", "encounter", "move_ability").Bot(me).UInt("spell", row.Spell).Str("name", row.Name)
                .Str("kind", WalkAbilityKindName(row.Kind)).Str("why", why).Real("walk_yd", yd).Str("result", refused)
                .Real("land_x", lx).Real("land_y", ly).Real("land_z", lz).Emit();
            continue;
        }
        _walkAbilityMs = now ? now : 1;
        if (row.Kind == WalkAbilityKind::ForwardTeleport)
            BotLeapLanding::Turn(me, aim);
        else if (row.Kind == WalkAbilityKind::BackLeap)
            BotLeapLanding::Turn(me, Position::NormalizeOrientation(aim + float(M_PI)));
        SpellCastResult result;
        switch (row.Kind)
        {
            case WalkAbilityKind::GroundSpeed:  result = me->CastSpell(me->GetPosition(), castId, CastSpellExtraArgs()); break;
            case WalkAbilityKind::PointLeap:    result = me->CastSpell(Position(lx, ly, lz), castId, CastSpellExtraArgs()); break;
            case WalkAbilityKind::TargetCharge: result = me->CastSpell(target, castId, CastSpellExtraArgs()); break;
            default:                            result = me->CastSpell(me, castId, CastSpellExtraArgs()); break;
        }
        BotEvent("Combat", "encounter", "move_ability").Bot(me).UInt("spell", castId).Str("name", row.Name)
            .Str("kind", WalkAbilityKindName(row.Kind)).Str("why", why).Real("walk_yd", yd).Bool("urgent", urgent)
            .Bool("victim_out_of_reach", outOfReach).Bool("tank", tank).Str("result", result == SPELL_CAST_OK ? "ok" : "refused")
            .UInt("cast_result", uint32(result)).Str("pace", pace).UInt("heels", heels).UInt("pack", pack).Bool("regroup", regroup).Emit();
        if (result != SPELL_CAST_OK)
        {
            NoteWalkSkip(i, "cast_refused", yd);
            continue;
        }
        if (row.Kind != WalkAbilityKind::SelfSpeed && row.Kind != WalkAbilityKind::GroupSpeed && row.Kind != WalkAbilityKind::GroundSpeed)
            NoteMover("walk_ability", castId);
        if (gatherDrawn && dash)
            _gatherDashMs = now ? now : 1;
        TC_LOG_INFO("bots", "Bot '{}' walk_ability {} ({}) kind {} why {} walk_yd {:.1f} tank {} pace {} heels {} pack {} regroup {}", me->GetName(),
            row.Name, castId, WalkAbilityKindName(row.Kind), why, yd, tank ? 1 : 0, *pace ? pace : "-", heels, pack, regroup ? 1 : 0);
        bool const moved = row.Kind == WalkAbilityKind::ForwardTeleport || row.Kind == WalkAbilityKind::PointLeap
            || row.Kind == WalkAbilityKind::TargetCharge || row.Kind == WalkAbilityKind::BackLeap;
        return moved ? 2 : 1;
    }
    return 0;
}

namespace
{
    constexpr uint32 WIND_RUSH_TOTEM = 192077;
    constexpr uint32 WIND_RUSH_TOTEM_UNIT = 97285;
    constexpr float STAMPEDING_ROAR_YD = 15.0f;   // 106898's radius (EffectRadiusIndex 18)
    constexpr float WIND_RUSH_TOTEM_RANGE_YD = 40.0f;
    constexpr float WIND_RUSH_TOTEM_AHEAD_YD = 6.0f;
    constexpr float WIND_RUSH_TOTEM_AHEAD_MAX_YD = 18.0f;
    constexpr float GATHER_SPEED_MIN_WALK_YD = 15.0f;
    constexpr uint32 GATHER_PARTY_SPEED_RETRY_MS = 1000;

    /// \a member puts its Wind Rush Totem ahead of \a tank on its bearing \a angle; true once it is cast. A tank beyond the totem's
    /// range has it put as far ahead as the shaman reaches.
    bool PutWindRush(Player* tank, Player* member, float angle, char const* phase)
    {
        float const ahead = std::max(WIND_RUSH_TOTEM_AHEAD_YD, tank->GetExactDist2d(member) - WIND_RUSH_TOTEM_RANGE_YD + 2.0f);
        float const tx = tank->GetPositionX() + std::cos(angle) * ahead;
        float const ty = tank->GetPositionY() + std::sin(angle) * ahead;
        float const tz = EncounterSpotFloor(tank, tx, ty);
        if (!member->IsWithinLOS(tx, ty, tz + 2.0f) || member->GetExactDist2d(tx, ty) > WIND_RUSH_TOTEM_RANGE_YD)
            return false;
        // A creature nobody has pulled notices a totem as it does a member.
        SpellInfo const* const totem = sSpellMgr->GetSpellInfo(WIND_RUSH_TOTEM, DIFFICULTY_NONE);
        if (totem && !BotWayOrders::StandsUnnoticed(member, tx, ty, tz, totem->GetDuration() / 1000.0f, BotWayOrders::SummonedReach(WIND_RUSH_TOTEM_UNIT)))
            return false;
        SpellCastResult const result = member->CastSpell(Position(tx, ty, tz), WIND_RUSH_TOTEM, CastSpellExtraArgs());
        BotEvent("Combat", "encounter", "gather_speed").Bot(member).UInt("spell", WIND_RUSH_TOTEM).Str("tank", tank->GetName())
            .Str("phase", phase).Real("tank_yd", member->GetExactDist2d(tank)).Str("result", result == SPELL_CAST_OK ? "ok" : "refused")
            .UInt("cast_result", uint32(result)).Emit();
        TC_LOG_INFO("bots", "Bot '{}' gather_speed Wind Rush Totem for {} phase {} result {}", member->GetName(), tank->GetName(), phase,
            uint32(result));
        return result == SPELL_CAST_OK;
    }

    /// Whether \a member may cast \a spell now for the tank's gather: a bot of the party, alive, in the world beside the
    /// tank, not casting or under control, knowing the spell and with it and the global cooldown ready.
    bool PartySpeedCaster(Player* tank, Player* member, uint32 spell)
    {
        if (!member || member == tank || !member->IsInWorld() || member->GetMap() != tank->GetMap() || !member->IsAlive()
            || !sBotMgr->IsBotLoggedIn(member->GetGUID()) || member->IsMounted()
            || member->HasUnitState(UNIT_STATE_CASTING | UNIT_STATE_CONTROLLED) || !member->HasSpell(spell))
            return false;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, member->GetMap()->GetDifficultyID());
        return info && member->GetSpellHistory()->IsReady(info) && !member->GetSpellHistory()->HasGlobalCooldown(info);
    }

    /// The party's speed spells on the tank's gather walk, as the reference party's (Rq8vjW6TXLaMwYPA#1): the Feral's
    /// Stampeding Roar as the tank sets out to the first pack within its radius, the Shaman's Wind Rush Totem ahead of the
    /// tank on a long walk out and on its walk back to the stand. \a regroup: the walk back; \a x, \a y: the walk's next point. The walk back's
    /// points are a few yards apart and the Shaman waits at the stand, so the walk left there is the tank's distance to the
    /// Shaman, and the totem goes toward it; the tank's own Tiger's Lust or Roll on that walk does not hold the totem back
    /// (the reference casts both, Tiger's Lust 1.6 s before the totem).
    void GatherPartySpeed(Player* tank, float x, float y, bool regroup)
    {
        Group* const group = tank->GetGroup();
        if (!group)
            return;
        if (!regroup && (tank->IsInCombat() || tank->GetExactDist2d(x, y) < GATHER_SPEED_MIN_WALK_YD || BotPaceOrders::EffectRate(tank) >= 1.5f))
            return;
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!regroup)
            {
                if (member && member->GetClass() == CLASS_DRUID && tank->IsWithinDistInMap(member, STAMPEDING_ROAR_YD)
                    && PartySpeedCaster(tank, member, STAMPEDING_ROAR))
                {
                    uint32 const roar = StampedingRoarOf(member);
                    SpellCastResult const result = member->CastSpell(member, roar, CastSpellExtraArgs());
                    BotEvent("Combat", "encounter", "gather_speed").Bot(member).UInt("spell", roar).Str("tank", tank->GetName())
                        .Str("phase", "begin").Real("tank_yd", member->GetExactDist2d(tank)).Str("result", result == SPELL_CAST_OK ? "ok" : "refused")
                        .UInt("cast_result", uint32(result)).Emit();
                    TC_LOG_INFO("bots", "Bot '{}' gather_speed Stampeding Roar for {} phase begin result {}", member->GetName(), tank->GetName(),
                        uint32(result));
                    if (result == SPELL_CAST_OK)
                        return;
                }
                // The long walk out, once no other speed effect carries the tank.
                if (member && member->GetClass() == CLASS_SHAMAN && tank->GetExactDist2d(x, y) >= BotPaceRules::GATHER_OUT_YD
                    && BotPaceOrders::EffectRate(tank) < BotPaceRules::SPED_UP_RATE
                    && tank->GetExactDist2d(member) <= WIND_RUSH_TOTEM_RANGE_YD && PartySpeedCaster(tank, member, WIND_RUSH_TOTEM)
                    && PutWindRush(tank, member, tank->GetAbsoluteAngle(x, y), "begin"))
                    return;
                continue;
            }
            if (!member || member->GetClass() != CLASS_SHAMAN || tank->GetExactDist2d(member) > WIND_RUSH_TOTEM_RANGE_YD + WIND_RUSH_TOTEM_AHEAD_MAX_YD - 2.0f
                || tank->GetExactDist2d(member) < GATHER_SPEED_MIN_WALK_YD || !PartySpeedCaster(tank, member, WIND_RUSH_TOTEM))
                continue;
            if (PutWindRush(tank, member, tank->GetAbsoluteAngle(member), "regroup"))
                return;
        }
    }
}

void BotAI::UseTagWalkAbility(Player* bot, float x, float y, float z)
{
    if (BotAI* const ai = bot ? dynamic_cast<BotAI*>(bot->GetAI()) : nullptr)
        ai->UseWalkAbility(x, y, z, "tag", false, nullptr);
}

void BotAI::UseFollowWalkAbility(Player* bot, float x, float y, float z, bool clearWay)
{
    if (BotAI* const ai = bot ? dynamic_cast<BotAI*>(bot->GetAI()) : nullptr)
        ai->UseWalkAbility(x, y, z, clearWay ? "stand_way" : "follow", false, nullptr);
}

bool BotAI::UseGatherWalkAbility(Player* bot, float x, float y, float z, bool regroup, float walkLeftSec, bool lastLeg)
{
    BotAI* const ai = bot ? dynamic_cast<BotAI*>(bot->GetAI()) : nullptr;
    if (!ai || !sBotLfgMgr->IsPartyTank(bot))
        return false;
    // Its healer behind has none of the speed: the creatures drawn would part the two.
    if (!BotPullLead::SpendsSpeed(BotPullApproachOrders::HealerBehindYd(bot), regroup))
        return false;
    uint32 const now = getMSTime();
    if (!ai->_gatherPartySpeedMs || getMSTimeDiff(ai->_gatherPartySpeedMs, now) >= GATHER_PARTY_SPEED_RETRY_MS)
    {
        ai->_gatherPartySpeedMs = now ? now : 1;
        GatherPartySpeed(bot, x, y, regroup);
    }
    if (bot->GetExactDist2d(x, y) < FIGHT_WALK_MIN_YD)
        return false;
    ai->_gatherRegroup = regroup;
    ai->_gatherWalkLeftSec = walkLeftSec;
    ai->_gatherLastLeg = lastLeg;
    uint8 const used = ai->UseWalkAbility(x, y, z, "gather", false, nullptr);
    ai->_gatherRegroup = false;
    return used == 2;
}

bool BotAI::UsePullWalkAbility(Player* bot, Unit* target)
{
    BotAI* const ai = bot && target ? dynamic_cast<BotAI*>(bot->GetAI()) : nullptr;
    if (!ai || !sBotLfgMgr->IsPartyTank(bot) || bot->IsWithinMeleeRange(target)
        || bot->GetExactDist2d(target) - target->GetCombatReach() < FIGHT_WALK_MIN_YD)
        return false;
    return ai->UseWalkAbility(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), "pull", false, target) == 2;
}

bool BotAI::UseKickWalkAbility(Player* bot, Unit* caster)
{
    BotAI* const ai = bot && caster ? dynamic_cast<BotAI*>(bot->GetAI()) : nullptr;
    if (!ai || sBotLfgMgr->IsPartyTank(bot))
        return false;
    return ai->UseWalkAbility(caster->GetPositionX(), caster->GetPositionY(), caster->GetPositionZ(), "kick", true, caster) == 2;
}

BotAI::WandererWay BotAI::WalkPastWanderers(float& x, float& y) const
{
    std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE);
    if (!BotHazard::WalkMeetsWanderer(me, hazards, x, y))
        return WandererWay::Clear;
    float const yards = me->GetExactDist2d(x, y);
    float const bearing = me->GetAbsoluteAngle(x, y);
    // `UpdateEncounterArena` walks the bot back from a leg that ends past the arena's rim, and the two walks would take turns.
    BotEncounter::Policy const* const policy = me->IsInCombat() && me->GetGroup() ? BotEncounter::ActiveArena(me) : nullptr;
    auto const centreYd = [policy](float atX, float atY) { return std::hypot(atX - policy->Arena.X, atY - policy->Arena.Y); };
    // The first leg of a way round, the nearest bearing and the longer leg first.
    for (float const off : { 0.5f, 0.85f, 1.2f, 1.6f })
        for (float const leg : { 9.0f, 5.0f })
            for (float const side : { 1.0f, -1.0f })
            {
                if (leg > yards + 3.0f)
                    continue;
                float const wx = me->GetPositionX() + std::cos(bearing + side * off) * leg;
                float const wy = me->GetPositionY() + std::sin(bearing + side * off) * leg;
                if ((policy && !BotEncounter::LegStaysInArena(ArenaLimitAt(*policy, wx, wy), centreYd(me->GetPositionX(), me->GetPositionY()), centreYd(wx, wy)))
                    || BotHazard::WalkMeetsWanderer(me, hazards, wx, wy)
                    || EncounterSpotHazardAhead(me, hazards, nullptr, wx, wy, 1000)
                    || !me->IsWithinLOS(wx, wy, EncounterSpotFloor(me, wx, wy) + 2.0f))
                    continue;
                x = wx;
                y = wy;
                return WandererWay::Round;
            }
    return WandererWay::Blocked;
}

bool BotAI::ClearTankWay(float& x, float& y)
{
    // A way is searched this often.
    constexpr uint32 AgainMs = 400;
    // A disk nobody enters and an announced line or cone have ways of their own (`StandWalkDest`).
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me);
    if ((policy && policy->NoGoRadius > 0.0f) || BotEncounter::FrontShapeHeld(me))
        return false;
    std::vector<BotGroundWalk::Disk> ground = LastingGround(nullptr);
    for (BotHazard::Hazard const& hazard : BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE))
        if (BotHazard::StrikesPoint(hazard) && !hazard.HasToward && hazard.HalfWidth <= 0.0f)
        {
            BotHazard::EscapeShape const shape = BotHazard::ShapeOf(me, hazard);
            ground.push_back({ shape.X, shape.Y, shape.Radius });
        }
    if (BotGroundWalk::InsideYards(me->GetPositionX(), me->GetPositionY(), x, y, ground) <= 0.0f)
    {
        _tankWay.Ms = 0;
        return false;
    }
    uint32 const now = getMSTime();
    if (!_tankWay.Ms || _tankWay.ToX != x || _tankWay.ToY != y || getMSTimeDiff(_tankWay.Ms, now) >= AgainMs)
    {
        _tankWay = { x, y, now ? now : 1, std::nullopt };
        std::optional<BotGroundWalk::Step> const way = BotGroundWalk::ClearWay(me->GetPositionX(), me->GetPositionY(), x, y, ground,
            { BotHazard::CLOSE_RELEASE_MARGIN, BotHazard::EDGE_MARGIN }, BotGroundWalk::TankWay(FloorWay()));
        if (way && way->Around && me->IsWithinLOS(way->X, way->Y, EncounterSpotFloor(me, way->X, way->Y) + 2.0f))
            _tankWay.Leg = std::pair(way->X, way->Y);
    }
    // At the leg's end the next one is searched.
    if (!_tankWay.Leg || me->GetExactDist2d(_tankWay.Leg->first, _tankWay.Leg->second) < 0.5f)
        return false;
    std::tie(x, y) = *_tankWay.Leg;
    return true;
}

void BotAI::EncounterMoveTo(float x, float y, float z, char const* why, bool hazards)
{
    // The owner of the encounter's move, by its kind.
    MoveOwner const owner = !strcmp(why, "walk_out") ? MoveOwner::WalkOut : !strcmp(why, "cover") ? MoveOwner::Cover
        : !strcmp(why, "arena") ? MoveOwner::Arena
        : !strcmp(why, "taunt_return") || !strcmp(why, "taunt_close") ? MoveOwner::TankSwap : MoveOwner::Stand;
    if (!MayMove(owner, why))
        return;
    uint32 const now = getMSTime();
    float tx = x;
    float ty = y;
    // A tank on its way to a spot goes the whole way clear of what lies there and of what is about to land, when there is one.
    bool const clearWay = hazards && !strcmp(why, "tank_at") && ClearTankWay(tx, ty);
    if (clearWay)
        z = EncounterSpotFloor(me, tx, ty);
    // Round the no-go disk and the fight's ground hazards; a waypoint under the bot is no walk (`StandWalkDest`).
    else
    {
        StandWalkDest(me, tx, ty, z, hazards);
        // A walk that begins close beside a creature that strikes at a touch finds no waypoint round it there: it steps round that one first.
        if (hazards)
            if (std::optional<BotGroundWalk::Step> const round = EscapeBetweenTouches(tx, ty); round && me->GetExactDist2d(round->X, round->Y) >= 0.5f)
            {
                tx = round->X;
                ty = round->Y;
                z = EncounterSpotFloor(me, tx, ty);
            }
    }
    // An announced line or cone with no way round: the walk waits where it stands until it has landed.
    if (me->GetExactDist2d(tx, ty) < 1.0f && BotEncounter::FrontShapeHeld(me))
    {
        if (me->isMoving() && _encounterMoveGen
            && me->GetMotionMaster()->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE) == _encounterMoveGen)
            me->StopMoving();
        return;
    }
    // Past the wandering creatures on the way, or a wait until they have gone by. A walk back into the arena goes on: what
    // lies outside it hurts all the while.
    if (hazards && !clearWay && owner != MoveOwner::Cover)
    {
        constexpr uint32 WandererWaitMaxMs = 3000;
        float wx = tx;
        float wy = ty;
        WandererWay const way = WalkPastWanderers(wx, wy);
        if (way != WandererWay::Blocked)
            _wandererWaitMs = 0;
        else if (!_wandererWaitMs)
            _wandererWaitMs = now ? now : 1;
        bool const waits = way == WandererWay::Blocked && owner != MoveOwner::Arena && getMSTimeDiff(_wandererWaitMs, now) < WandererWaitMaxMs;
        if (way != WandererWay::Clear && (!_wandererWaitLogMs || getMSTimeDiff(_wandererWaitLogMs, now) >= 1000))
        {
            _wandererWaitLogMs = now ? now : 1;
            BotEvent("Combat", "encounter", "wanderer").Bot(me).Str("why", why).Str("way", way == WandererWay::Round ? "round" : waits ? "wait" : "through")
                .Real("dest_x", tx).Real("dest_y", ty).Real("way_x", wx).Real("way_y", wy).Emit();
        }
        if (waits)
        {
            if (me->isMoving() && _encounterMoveGen
                && me->GetMotionMaster()->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE) == _encounterMoveGen)
                me->StopMoving();
            return;
        }
        if (way == WandererWay::Round)
        {
            tx = wx;
            ty = wy;
            z = EncounterSpotFloor(me, tx, ty);
        }
    }
    bool const samePoint = std::hypot(tx - _encounterMoveX, ty - _encounterMoveY) < 1.0f;
    // A move of this layer still under way is not re-issued at once; one another layer replaced (a chase) is.
    bool const oursActive = _encounterMoveGen && me->GetMotionMaster()->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE) == _encounterMoveGen;
    if (me->isMoving() && _encounterMoveMs && oursActive)
    {
        uint32 const since = getMSTimeDiff(_encounterMoveMs, now);
        if (since < (samePoint ? 1500u : 400u))
            return;
    }

    // A movement ability on a walk long enough for it; a teleport issues the walk again from where it lands.
    if (UseWalkAbility(tx, ty, z, why) == 2)
        return;

    MotionMaster* const motion = me->GetMotionMaster();
    // How the previous order fared: whether its generator is still the active one and how far the bot went since.
    MovementGenerator const* const activeBefore = motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
    MovementGeneratorType const activeTypeBefore = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
    bool const movingBefore = me->isMoving();
    uint32 const prevOrderMs = _encounterMoveMs;
    // A cast that holds the bot in place gives way to the move.
    bool const interrupted = me->IsMovementPreventedByCasting();
    if (interrupted)
    {
        Spell const* const generic = me->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        Spell const* const channel = me->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        Spell const* const stopped = generic ? generic : channel;
        BotEvent("Combat", "encounter", "move_interrupt").Bot(me).Str("why", why)
            .UInt("spell", stopped ? stopped->GetSpellInfo()->Id : 0).Bool("channel", !generic && channel).Emit();
        me->InterruptNonMeleeSpells(false);
    }
    _encounterMoveMs = now ? now : 1;
    _encounterMoveX = tx;
    _encounterMoveY = ty;
    _meleeChaseGenerator = nullptr;
    motion->MovePoint(0, tx, ty, z, true);

    MovementGenerator const* const installed = motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
    if (!_encounterMoveLogMs || getMSTimeDiff(_encounterMoveLogMs, now) >= 1000)
    {
        _encounterMoveLogMs = now ? now : 1;
        PathGenerator path(me);
        bool const pathOk = path.CalculatePath(tx, ty, z, false);
        Movement::PointsArray const& points = path.GetPath();
        float pathYd = 0.0f;
        for (std::size_t i = 1; i < points.size(); ++i)
            pathYd += (points[i] - points[i - 1]).length();
        float const pathEndYd = points.empty() ? -1.0f : std::hypot(points.back().x - tx, points.back().y - ty);
        G3D::Vector3 const splineEnd = me->movespline->FinalDestination();
        BotEvent("Combat", "encounter", "move").Bot(me).Str("why", why).Real("spot_x", x).Real("spot_y", y)
            .Real("dest_x", tx).Real("dest_y", ty).Real("dest_z", z).Bool("detoured", std::hypot(tx - x, ty - y) > 0.1f)
            .Real("dest_yd", me->GetExactDist2d(tx, ty)).Real("spot_yd", me->GetExactDist2d(x, y))
            .UInt("active_type", uint32(motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE)))
            .Bool("installed", installed && installed != activeBefore).Bool("finalized", me->movespline->Finalized())
            .Int("spline_ms", me->movespline->Duration())
            .Real("spline_end_yd", me->movespline->Finalized() ? -1.0f : me->GetExactDist2d(splineEnd.x, splineEnd.y))
            .Bool("path_ok", pathOk).UInt("path_type", uint32(path.GetPathType())).UInt("path_points", uint32(points.size()))
            .Real("path_yd", pathYd).Real("path_end_dest_yd", pathEndYd)
            .UInt("prev_active_type", uint32(activeTypeBefore)).Bool("prev_ours", activeBefore && activeBefore == _encounterMoveGen)
            .Bool("moving_before", movingBefore).UInt("prev_order_ms", prevOrderMs ? getMSTimeDiff(prevOrderMs, now) : 0)
            .Real("moved_since_yd", std::hypot(me->GetPositionX() - _encounterMoveFromX, me->GetPositionY() - _encounterMoveFromY))
            .Bool("cast_interrupted", interrupted)
            .Bool("rooted", me->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED) || me->HasAuraType(SPELL_AURA_MOD_ROOT) || me->HasAuraType(SPELL_AURA_MOD_ROOT_2))
            .Bool("casting", me->HasUnitState(UNIT_STATE_CASTING)).Emit();
        _encounterMoveFromX = me->GetPositionX();
        _encounterMoveFromY = me->GetPositionY();
    }
    _encounterMoveGen = installed;
}

void BotAI::SampleEncounterStand()
{
    BotPerf::Scope const perfScope(BotPerf::Id::EncounterStand);
    if (!me->IsAlive() || !me->IsInCombat())
        return;
    uint32 const now = getMSTime();
    if (_encounterSampleMs && getMSTimeDiff(_encounterSampleMs, now) < 5000)
        return;
    BotEncounter::NoGo noGo;
    if (!BotEncounter::ActiveNoGo(me, noGo))
        return;
    _encounterSampleMs = now ? now : 1;
    Unit* const bossVictim = noGo.Boss->GetVictim();
    BotEvent("Combat", "encounter", "stand_sample").Bot(me).UInt("encounter", noGo.Rule->DungeonEncounterId)
        .Str("role", EncounterRole(me)).Real("no_go_yd", std::hypot(me->GetPositionX() - noGo.X, me->GetPositionY() - noGo.Y))
        .Real("boss_no_go_yd", std::hypot(noGo.Boss->GetPositionX() - noGo.X, noGo.Boss->GetPositionY() - noGo.Y))
        .Real("boss_yd", me->GetExactDist2d(noGo.Boss)).Bool("boss_on_me", bossVictim == me)
        .Bool("boss_in_reach", me->IsWithinMeleeRange(noGo.Boss)).Real("boss_reach", me->GetMeleeRange(noGo.Boss))
        .Bool("on_boss", me->GetVictim() == noGo.Boss)
        .Real("x", me->GetPositionX()).Real("y", me->GetPositionY()).Emit();
}

bool BotAI::WalkOutSpotUsable(Player* bot, float x, float y)
{
    if (!bot || !bot->IsInWorld())
        return false;
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(bot);
    std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(bot, BotHazard::SEARCH_RANGE);
    if (EncounterSpotInHazard(bot, hazards, policy, x, y))
        return false;
    VictimHold const noHold;
    float z = 0.0f;
    return EscapeSpotUsable(bot, noHold, x, y, z);
}

BotDefensiveValue::Ground BotAI::GroundAt(Player* bot, float x, float y)
{
    using BotDefensiveValue::Ground;
    std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(bot, BotHazard::SEARCH_RANGE);
    BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(bot);
    Ground ground = Ground::Clear;
    for (BotHazard::Hazard const& hazard : hazards)
        if (EncounterSpotInHazard(bot, { hazard }, policy, x, y))
        {
            if (hazard.LandsAtMs || hazard.StrikesAtMs || hazard.CastEndsAtMs)
                return Ground::Strike;
            ground = Ground::Area;
        }
    return ground;
}

void BotAI::AckPositionOrders()
{
    Group const* const group = me->GetGroup();
    if (!group)
        return;
    BotControllerRef const controller = BotControllerRef::OfObject(me);
    if (!controller || !controller->PositionLane().Planned(group->GetGUID()))
        return;
    BotOrder::Board& board = controller->OrderBoard();
    std::vector<uint64> ids;
    for (BotOrder::OrderKind const kind : { BotOrder::OrderKind::WalkOut, BotOrder::OrderKind::Stand, BotOrder::OrderKind::Spread, BotOrder::OrderKind::Stack })
        for (BotOrder::Order const& order : std::as_const(board).Of(kind))
            if (order.Bot == me->GetGUID() && order.State == BotOrder::OrderState::Issued)
                ids.push_back(order.Id);
    if (ids.empty())
        return;
    std::ranges::sort(ids);
    bool const held = me->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING | UNIT_STATE_ROOT);
    BotOrder::Reason const refusal = !me->IsAlive() ? BotOrder::Reason::Dead : held ? BotOrder::Reason::Stunned : BotOrder::Reason::None;
    uint32 const now = getMSTime();
    for (uint64 const id : ids)
        board.Ack(id, refusal, now);
    BotOrder::EmitChanges(board, me->GetMap());
}

bool BotAI::UpdateEncounterGather()
{
    Optional<BotOrder::Order> const order = me->IsAlive() && me->IsInCombat() ? StandOrder(BotOrder::PositionRole::Gather) : Optional<BotOrder::Order>();
    if (!order || order->State != BotOrder::OrderState::Accepted)
        return false;
    if (me->GetExactDist2d(order->Position.X, order->Position.Y) <= 1.5f)
    {
        FireStandOrder(order->Id);
        return false;
    }
    EncounterMoveTo(order->Position.X, order->Position.Y, EncounterSpotFloor(me, order->Position.X, order->Position.Y), "gather");
    return true;
}

Optional<BotOrder::Order> BotAI::StandOrder(BotOrder::PositionRole role)
{
    Group const* const group = me->GetGroup();
    if (!group)
        return {};
    BotControllerRef const controller = BotControllerRef::OfObject(me);
    if (!controller)
        return {};
    BotPositionPlan::Lane lane = controller->PositionLane();
    if (!lane.Planned(group->GetGUID()))
        return {};
    BotOrder::Order const* const order = lane.StandOf(me->GetGUID());
    if (!order || order->Position.Role != role)
        return {};
    return *order;
}

void BotAI::FireStandOrder(uint64 id)
{
    BotControllerRef const controller = BotControllerRef::OfObject(me);
    if (controller && controller->PositionLane().Fire(id, getMSTime()))
        BotOrder::EmitChanges(controller->OrderBoard(), me->GetMap());
}
