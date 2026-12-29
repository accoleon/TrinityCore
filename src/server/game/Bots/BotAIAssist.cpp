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

#include "BotAIInternal.h"
#include "BotTravelMgr.h"
#include "BotAI.h"
#include "BotAssistRules.h"
#include "BotConfig.h"
#include "BotEncounter.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotPullChainOrders.h"
#include "BotPullJail.h"
#include "BotQuestMgr.h"
#include "BotRootOrders.h"
#include "BotRotationMgr.h"
#include "BotTankOrders.h"
#include "BotTargetMarks.h"
#include "BotTargetPlanner.h"
#include "BotThreatPictures.h"
#include "BotTurnMemo.h"
#include "BotPaceOrders.h"
#include "BotWakeGate.h"
#include "ChallengeModeRun.h"
#include "BotEncounterBoss.h"
#include "BotGatherCapacity.h"
#include "BotPickUpRules.h"
#include "BotPullApproachOrders.h"
#include "BotShelterOrders.h"
#include "BotStandOpener.h"

namespace
{
    // How far from a rooted party member its prison (a hostile summon of the member) is looked for.
    constexpr float BOT_MEMBER_PRISON_SEARCH_YARDS = 8.0f;
    constexpr std::ptrdiff_t SWARMED_BY = 3;        // creatures striking the tank from which on it does not turn to a member's prison

    // ... and how often a *held* swing says so again. The hold is deliberate - a
    // dps rides the tank's threat line and stops swinging - but the rotation has
    // no "nothing castable, so auto-attack" fallback, so a held bot with every
    // step on cooldown really does nothing at all: the live report is "once it's
    // on cooldown, it just stands still and not auto-attack". A transition line
    // alone leaves a pause of minutes unexplained, so a hold re-states itself
    // (with the fresh numbers) once per this interval.
    constexpr uint32 BOT_ASSIST_HOLD_RELOG_MS = 10000;

    char const* const AssistIconNames[TARGET_ICONS_COUNT] = { "Star", "Circle", "Diamond", "Triangle", "Moon", "Square", "Cross", "Skull" };
    char const* const AssistIconReasons[TARGET_ICONS_COUNT] =
    {
        "it carries the party's Star mark", "it carries the party's Circle mark", "it carries the party's Diamond mark",
        "it carries the party's Triangle mark", "it carries the party's Moon mark", "it carries the party's Square mark",
        "it carries the party's Cross mark", "it carries the party's Skull mark"
    };
}


std::vector<uint8> const& BotAI::AssistMarkList() const
{
    if (sBotLfgMgr->IsPartyTank(me))
        return sBotConfig->Assist.Marks.TankIcons;

    return ResolveCombatPosture(me) == CombatPosture::Melee
        ? sBotConfig->Assist.Marks.MeleeIcons
        : sBotConfig->Assist.Marks.RangedIcons;
}

int BotAI::AssistIconOn(Unit const* unit) const
{
    Group const* const group = me->GetGroup();
    if (!group || !unit)
        return -1;

    for (uint8 i = 0; i < TARGET_ICONS_COUNT; ++i)
        if (group->GetTargetIcon(i) == unit->GetGUID())
            return i;
    return -1;
}

int BotAI::AssistMarkRank(Unit const* unit) const
{
    int const icon = AssistIconOn(unit);
    if (icon < 0)
        return INT_MAX;

    std::vector<uint8> const& list = AssistMarkList();
    for (size_t i = 0; i < list.size(); ++i)
        if (list[i] == icon)
            return int(i);
    return INT_MAX;
}

bool BotAI::CarriesNoDamageMark(Unit const* unit) const
{
    int const icon = AssistIconOn(unit);
    if (icon < 0 || sBotLfgMgr->IsPartyTank(me))
        return false;

    for (uint8 noDamage : sBotConfig->Assist.Marks.NoDamageIcons)
        if (noDamage == icon)
            return true;
    return false;
}

Unit* BotAI::PickMarkedTarget(uint8* iconOut)
{
    Group const* const group = me->GetGroup();
    if (!group)
        return nullptr;

    for (uint8 icon : AssistMarkList())
    {
        ObjectGuid const guid = group->GetTargetIcon(icon);
        if (guid.IsEmpty())
            continue;

        Unit* const unit = ObjectAccessor::GetUnit(*me, guid);
        if (unit && IsAssistTargetInReach(unit) && IsPartyFighting(unit))
        {
            if (iconOut)
                *iconOut = icon;
            return unit;
        }
    }
    return nullptr;
}

void BotAI::TankPlaceSkull(Unit* target)
{
    constexpr uint8 SKULL = 7;
    if (!target || !sBotLfgMgr->IsPartyTank(me) || !sBotConfig->Assist.Marks.TankPlaces)
        return;

    Group* const group = me->GetGroup();
    if (!group)
        return;

    uint32 const now = getMSTime();
    if (_tankMarkTryMs && getMSTimeDiff(_tankMarkTryMs, now) < 2000)
        return;
    _tankMarkTryMs = now;

    ObjectGuid const held = group->GetTargetIcon(SKULL);
    if (held == target->GetGUID())
        return;

    // A Skull on a live unit is never moved, fought or not: a human marks the next pack before its pull.
    if (!held.IsEmpty())
    {
        Unit* const holder = ObjectAccessor::GetUnit(*me, held);
        if (holder && holder->IsAlive())
            return;
    }

    // A unit that already carries another icon (a crowd-control mark) keeps it.
    if (AssistIconOn(target) >= 0)
        return;

    group->SetTargetIcon(SKULL, target->GetGUID(), me->GetGUID());
    BotEvent("Combat", "target", "mark").Bot(me).By("bot").UInt("icon", SKULL).Bool("cleared", false)
        .UInt("entry", target->GetEntry()).Str("target", target->GetName()).Str("icon_name", AssistIconNames[SKULL]).Emit();
}

bool BotAI::HealerDamageOutOfReach(Unit* target)
{
    // A ranged healer stands where it heals from (its healer spot, its heal band) and never walks to an enemy; an
    // enemy beyond its damage spells is one it only refuses casts at. A melee healer closes in like a melee dealer.
    // Only the party's healer has the healer's posture.
    if (!target || !sBotRotationMgr->IsPartyHealer(me) || ResolveCombatPosture(me) != CombatPosture::Healer)
        return false;

    float range = 0.0f;
    ResolveEngageStandOff(me, nullptr, &range);
    if (range <= 0.0f)
        return false;

    // The kept target is let go only once out of its spell range; a new pick has to be a few yards inside it, so an
    // enemy at the edge does not flip the healer between two targets.
    constexpr float BOT_HEALER_DAMAGE_PICK_MARGIN_YD = 3.0f;
    float const pickRange = std::max(range - BOT_HEALER_DAMAGE_PICK_MARGIN_YD, 5.0f);
    float const distance = me->GetDistance(target);
    if (distance <= (target->GetGUID() == _assistTarget || target == me->GetVictim() ? range : pickRange))
        return false;

    // With no enemy of the party's fight in its reach, the healer keeps the party's target (its heals are its work).
    uint32 const now = getMSTime();
    if (!_healerReachScanMs || getMSTimeDiff(_healerReachScanMs, now) >= 500)
    {
        _healerReachScanMs = now ? now : 1;
        _healerReachHasEnemy = false;
        // An encounter's boss under its shield aura takes no damage: it is no enemy in the healer's reach.
        Creature* shieldBoss = nullptr;
        if (BotEncounter::Policy const* const encounter = BotEncounter::ActivePolicy(me, &shieldBoss);
            !encounter || !encounter->BossShieldAura || !shieldBoss || !shieldBoss->HasAura(encounter->BossShieldAura))
            shieldBoss = nullptr;
        for (Unit* const enemy : PartyFightEnemies(me))
            if (enemy != shieldBoss && enemy->IsAlive() && BotTurnMemo::MayAttack(me, enemy) && me->GetDistance(enemy) <= pickRange
                && !CarriesNoDamageMark(enemy) && me->IsWithinLOSInMap(enemy))
            {
                _healerReachHasEnemy = true;
                break;
            }
    }
    return _healerReachHasEnemy;
}

BotAI::AssistPick BotAI::ResolvePartyAssistTarget(Player* anchor, Unit* current)
{
    AssistPick pick;

    Group* const group = me->GetGroup();
    if (!group)
        return pick;

    // A member that holds an accepted target order of the instance controller damages its target (`RunTargetOrder`, run
    // by `UpdateInstanceParty` this tick); with none it picks as below.
    if (_targetOrder.Accepted)
    {
        Unit* const ordered = BotOrder::TargetRole(_targetOrder.Role) == BotOrder::TargetRole::Hold ? nullptr
            : ObjectAccessor::GetUnit(*me, _targetOrder.Target);
        if (ordered && IsAssistTargetInReach(ordered) && TakesOrdered(ordered))
        {
            pick.Target = ordered;
            pick.Aided = anchor ? anchor : me;
            pick.Reason = Trinity::StringFormat("the controller's {} order {}",
                BotOrder::TargetRoleName(BotOrder::TargetRole(_targetOrder.Role)), _targetOrder.Id);
            pick.Ordered = true;
            return pick;
        }
    }
    // A creature that targets nobody - a pull target that has not aggroed, or one the pull
    // gave up on - is not the party's fight while another creature is hitting a member. Assisting it
    // walked the party after it, the fight trailing behind (Shadowfang Keep: the healer and a rogue
    // walked 45 yd up the ramp after a Skull-marked, idle Corpse Eater while a Frantic Geist pack
    // hit the healer).
    int8 underAttack = -1;
    auto idleWhileHit = [&](Unit* unit)
    {
        if (!unit || !BotAssistRules::LeavesIdle(IdleViewOf(unit), true))
            return false;
        if (underAttack < 0)
            underAttack = PartyMemberUnderAttack(me, unit) ? 1 : 0;
        return underAttack == 1;
    };

    // An encounter's priority add that stands still over no floor (risen from a pool, its bed far below) is the ranged's
    // kill: a melee dealer has no spot beside it and stays on the boss. A walking one (a Restless Amani crossing above the
    // cavern) reaches a floor.
    bool const meleeDealer = !sBotLfgMgr->IsPartyTank(me) && !sBotRotationMgr->IsPartyHealer(me)
        && ResolveCombatPosture(me) == CombatPosture::Melee;
    auto const addOverNoFloor = [&](Unit* unit)
    {
        if (!meleeDealer || !unit || !BotEncounter::IsPriorityAddInCombat(unit) || !unit->movespline->Finalized())
            return false;
        constexpr float AddFloorDropYards = 5.0f;
        float const floor = unit->GetMap()->GetHeight(unit->GetPhaseShift(), unit->GetPositionX(), unit->GetPositionY(),
            unit->GetPositionZ() + 1.0f, true, 50.0f);
        return floor < unit->GetPositionZ() - AddFloorDropYards;
    };

    auto considerVictim = [&](Player* member, char const* reason)
    {
        if (pick.Target || !IsPartyMate(member))
            return;

        Unit* const victim = member->GetVictim();
        if (!IsAssistTargetInReach(victim) || CarriesNoDamageMark(victim) || idleWhileHit(victim) || addOverNoFloor(victim))
            return;

        pick.Target = victim;
        pick.Aided = member;
        pick.Reason = reason;
    };

    // The in-instance party tank picks from its threat view. TrinityCore's threat lists
    // say which mob is hitting whom: the tank stays on its target until that target hits the tank,
    // then takes the next mob that does not (`ResolveTankThreatPick`). The old coverage sweep
    // counted a mob as covered once the tank had any threat on it, so one Shield Slam sent the tank
    // to the next mob 30 yd away and the healer's peel pulled it straight back.
    if (sBotLfgMgr->IsPartyTank(me))
    {
        uint8 shieldIcon = 0;
        if (Unit* const add = EncounterShieldedTankPick(&shieldIcon))
        {
            pick.Target = add;
            pick.Aided = anchor ? anchor : me;
            pick.Reason = shieldIcon == 0xFF ? std::string("a priority add no other tank holds while the boss is shielded")
                : std::string(AssistIconReasons[shieldIcon]) + " while the boss is shielded";
        }
        else
            pick = ResolveTankThreatPick(anchor, current);
    }

    // A damage dealer takes its share of the encounter's walking adds before any mark.
    if (!pick.Target && !sBotLfgMgr->IsPartyTank(me) && !sBotRotationMgr->IsPartyHealer(me))
        if (Unit* const add = EncounterSpreadPick())
        {
            pick.Target = add;
            pick.Aided = anchor ? anchor : me;
            bool const onAdd = add->GetTypeId() == TYPEID_UNIT && BotEncounter::PriorityRank(add->GetMapId(), add->GetEntry()) >= 0;
            pick.Reason = onAdd ? "its share of the encounter's adds" : "the boss: the encounter's walking adds have their dealers";
            pick.Spread = onAdd || _spreadRelease;
        }

    // Between the death of its creature and the controller's next plan a member with a strike order goes on with that, not with the party's mark.
    if (!pick.Target && !sBotLfgMgr->IsPartyTank(me))
        if (BotControllerRef const controller = BotControllerRef::OfObject(me); controller && controller->TargetLane().StrikesByOrder(me->GetGUID()))
            for (uint32 const kind : controller->TargetLane().StrikesAhead(me->GetGUID()))
            {
                uint32 pickMarks = 0;
                for (GroupReference const& reference : group->GetMembers())
                    if (Player* const member = reference.GetSource(); member && member->GetMap() == me->GetMap())
                        for (Unit* const attacker : member->getAttackers())
                            if (attacker->GetEntry() == kind && IsAssistTargetInReach(attacker) && !CarriesNoDamageMark(attacker))
                                if (uint32 const marks = BotTargetMarks::On(me, attacker); !pick.Target || marks > pickMarks
                                    || (marks == pickMarks && attacker->GetHealth() > pick.Target->GetHealth()))
                                {
                                    pick.Target = attacker;
                                    pickMarks = marks;
                                }
                if (pick.Target)
                {
                    pick.Aided = anchor ? anchor : me;
                    pick.Reason = "the next of its strike order";
                    break;
                }
            }

    // A non-tank takes the first marked enemy of its role's icon list before the anchor's victim.
    if (!pick.Target && !sBotLfgMgr->IsPartyTank(me))
    {
        uint8 markIcon = 0;
        // A walking add under its magic barrier is shared out by `EncounterSpreadPick`: a melee or hunter dealer takes
        // only the one near it from there, never a marked one across the room, and a caster no marked one beyond its cast
        // reach.
        bool const caster = me->GetClass() != CLASS_HUNTER && ResolveCombatPosture(me) == CombatPosture::Ranged;
        auto const casterShare = [this, caster](Unit* unit)
        {
            return BotEncounter::IsWalkingSpreadAdd(unit) && !unit->GetAuraEffectsByType(SPELL_AURA_SCHOOL_ABSORB).empty()
                && (!caster || me->GetExactDist(unit) - unit->GetCombatReach() > PostureReach(me, CombatPosture::Ranged) - 1.0f);
        };
        if (Unit* const marked = PickMarkedTarget(&markIcon); marked && !idleWhileHit(marked) && !casterShare(marked)
            && !addOverNoFloor(marked))
        {
            pick.Target = marked;
            pick.Aided = anchor ? anchor : me;
            pick.Reason = AssistIconReasons[markIcon];
        }
    }

    // For every other party role, retain the existing victim-first assist order.
    if (!pick.Target)
        considerVictim(anchor, "the anchor's victim");

    if (!pick.Target)
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!IsPartyMate(member) || !sBotLfgMgr->IsPartyTank(member))
                continue;
            considerVictim(member, "the party tank's victim");
        }

    if (!pick.Target)
        for (GroupReference const& reference : group->GetMembers())
            considerVictim(reference.GetSource(), "a party member's victim");

    if (!pick.Target)
    {
        // The nearest enemy attacking a member, the same self-defence the
        // rotation performs on its own, given a target the assist can keep and
        // leash. Nothing else is ever considered: no scan for a nearby enemy, so
        // an out-of-combat follower stays out of combat and never pulls.
        auto nearestAttacker = [&](Player* member, char const* reason)
        {
            AssistPick best;
            if (!member || !member->IsAlive() || member->GetMap() != me->GetMap())
                return best;

            float bestDistance = 0.0f;
            for (Unit* attacker : member->getAttackers())
            {
                if (!IsAssistTargetInReach(attacker) || CarriesNoDamageMark(attacker))
                    continue;

                float const distance = me->GetDistance(attacker);
                if (!best.Target || distance < bestDistance)
                {
                    best.Target = attacker;
                    best.Aided = member;
                    best.Reason = reason;
                    bestDistance = distance;
                }
            }

            return best;
        };

        // The tank's own attacker is the last incoming-aggro choice; an enemy
        // attacking the healer or another party member takes precedence above.
        if (sBotLfgMgr->IsPartyTank(me))
            pick = nearestAttacker(me, "it is attacking the tank itself");
        else
            pick = nearestAttacker(me, "it is attacking the bot itself");

        if (!pick.Target && anchor)
            pick = nearestAttacker(anchor, "it is attacking the anchor");

        if (!pick.Target)
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (member == anchor)
                    continue;
                pick = nearestAttacker(member, "it is attacking a party member");
                if (pick.Target)
                    break;
            }
    }

    // A hostile summon whose summoner is a rooted party member is a prison around that member (Glacial Tomb 246591 in
    // Den of Nalorakk): it holds the member until it dies. It attacks nobody and leaves the party's combat when the
    // fight ends, so no step above picks it out of combat; the party breaks it.
    if (!pick.Target)
        pick = ResolveMemberPrison();

    return pick;
}

BotAI::AssistPick BotAI::ResolveMemberPrison()
{
    AssistPick pick;
    Group* const group = me->GetGroup();
    if (!group)
        return pick;

    float bestDistance = 0.0f;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsAlive() || !member->IsInWorld() || member->GetMap() != me->GetMap()
            || !(member->HasAuraType(SPELL_AURA_MOD_ROOT) || member->HasAuraType(SPELL_AURA_MOD_ROOT_2)))
            continue;

        struct PrisonCheck
        {
            Player* Member;
            bool operator()(Unit* unit) const
            {
                Creature* const creature = unit ? unit->ToCreature() : nullptr;
                TempSummon const* const summon = creature && creature->IsAlive() ? creature->ToTempSummon() : nullptr;
                return summon && summon->GetSummonerGUID() == Member->GetGUID() && !creature->IsControlledByPlayer();
            }
        } check{ member };
        std::vector<Unit*> found;
        Trinity::UnitListSearcher searcher(member->GetPhaseShift(), found, check);
        Cell::VisitAllObjects(member->GetPositionX(), member->GetPositionY(), member->GetMap(), searcher, BOT_MEMBER_PRISON_SEARCH_YARDS);

        for (Unit* prison : found)
        {
            if (!IsAssistTargetInReach(prison) || CarriesNoDamageMark(prison))
                continue;
            float const distance = me->GetDistance(prison);
            if (!pick.Target || distance < bestDistance)
            {
                pick.Target = prison;
                pick.Aided = member;
                pick.Reason = Trinity::StringFormat("it holds party member '{}' (a hostile summon of the rooted member)", member->GetName());
                bestDistance = distance;
            }
        }
    }
    return pick;
}

Creature* BotAI::OwnPrison() const
{
    if (!BotPullApproachOrders::Imprisoned(me))
        return nullptr;
    auto const holdsMe = [this](Unit* unit)
    {
        Creature* const creature = unit ? unit->ToCreature() : nullptr;
        TempSummon const* const summon = creature && creature->IsAlive() ? creature->ToTempSummon() : nullptr;
        return summon && summon->GetSummonerGUID() == me->GetGUID() && !creature->IsControlledByPlayer();
    };
    std::vector<Unit*> found;
    Trinity::UnitListSearcher searcher(me->GetPhaseShift(), found, holdsMe);
    Cell::VisitAllObjects(me->GetPositionX(), me->GetPositionY(), me->GetMap(), searcher, BOT_MEMBER_PRISON_SEARCH_YARDS);
    return found.empty() ? nullptr : found.front()->ToCreature();
}

BotAssistRules::IdleView BotAI::IdleViewOf(Unit* unit) const
{
    BotAssistRules::IdleView view;
    Creature* const creature = unit ? unit->ToCreature() : nullptr;
    view.HasVictim = ThreatVictimOf(unit) != nullptr;
    view.PriorityAdd = BotEncounter::IsPriorityAddInCombat(unit);
    view.Ordered = unit && _targetOrder.Accepted && _targetOrder.Target == unit->GetGUID()
        && BotOrder::TargetRole(_targetOrder.Role) != BotOrder::TargetRole::Hold;
    if (!creature || !creature->IsAlive())
        return view;
    view.KillFirst = BotInstanceController::IsKillFirst(creature->GetMapId(), creature->GetEntry());
    view.InCombat = creature->IsInCombat();
    view.Harmless = !creature->CanMelee() && (creature->IsSessile() || view.KillFirst);
    if (TempSummon const* const summon = view.KillFirst ? creature->ToTempSummon() : nullptr)
        if (Player const* const summoner = ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID()))
            view.HoldsMember = summoner == me || (me->GetGroup() && summoner->GetGroup() == me->GetGroup());
    return view;
}

Unit* BotAI::ThreatVictimOf(Unit* mob)
{
    if (!mob)
        return nullptr;
    if (ThreatManager::CanHaveThreatList(mob))
        if (Unit* const victim = mob->GetThreatManager().GetCurrentVictim())
            return victim;
    return mob->GetVictim();
}

Player* BotAI::LooseVictim(Player* bot, Unit* mob)
{
    if (!bot || !mob || !mob->IsAlive())
        return nullptr;

    Unit* const victim = ThreatVictimOf(mob);
    Player* const member = victim ? victim->ToPlayer() : nullptr;
    if (!member || member == bot || !member->IsAlive() || member->GetMap() != bot->GetMap())
        return nullptr;

    Group* const group = bot->GetGroup();
    if (!group || member->GetGroup() != group)
        return nullptr;

    // Another party tank holding the mob is the party's tanking, not a loose mob.
    return BotPickUpRules::IsLoose(true, sBotLfgMgr->IsPartyTank(member), PrisonerIn(mob, group) != nullptr) ? member : nullptr;
}

Player* BotAI::PrisonerIn(Unit const* unit, Group const* group)
{
    TempSummon const* const summon = unit && unit->IsAlive() && !unit->IsControlledByPlayer() ? unit->ToTempSummon() : nullptr;
    Player* const summoner = summon ? ObjectAccessor::GetPlayer(*unit, summon->GetSummonerGUID()) : nullptr;
    return summoner && group && summoner->GetGroup() == group && summoner->IsAlive()
        && (summoner->HasAuraType(SPELL_AURA_MOD_ROOT) || summoner->HasAuraType(SPELL_AURA_MOD_ROOT_2)) ? summoner : nullptr;
}

std::vector<Unit*> BotAI::PartyFightEnemies(Player* bot)
{
    std::vector<Unit*> enemies;
    Group* const group = bot ? bot->GetGroup() : nullptr;
    if (!group)
        return enemies;

    // The same set `BotCombatMetrics` reads: every creature that has a party member on its threat
    // list. Collected first, so a later `GetCurrentVictim` cannot touch a list being walked.
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMap() != bot->GetMap())
            continue;

        for (auto const& entry : member->GetThreatManager().GetThreatenedByMeList())
        {
            Unit* const enemy = entry.second->GetOwner();
            if (!enemy || !enemy->IsAlive() || !enemy->IsInWorld() || enemy->GetMap() != bot->GetMap())
                continue;
            if (std::find(enemies.begin(), enemies.end(), enemy) == enemies.end())
                enemies.push_back(enemy);
        }
    }

    return enemies;
}

bool BotAI::PartyMemberUnderAttack(Player* bot, Unit const* except)
{
    Group* const group = bot ? bot->GetGroup() : nullptr;
    if (!group)
        return false;

    for (Unit* const mob : PartyFightEnemies(bot))
    {
        if (mob == except)
            continue;
        Unit* const victim = ThreatVictimOf(mob);
        Player* const member = victim ? victim->ToPlayer() : nullptr;
        if (member && member->IsAlive() && member->GetGroup() == group)
            return true;
    }
    return false;
}

BotAI::TankThreatEntry BotAI::ClassifyForTank(Unit* mob)
{
    TankThreatEntry entry;
    entry.Mob = mob;
    entry.Distance = me->GetDistance(mob);

    if (ThreatManager::CanHaveThreatList(mob))
    {
        ThreatManager& threat = mob->GetThreatManager();
        entry.MyThreat = threat.GetThreat(me);
        for (ThreatReference const* ref : threat.GetUnsortedThreatList())
        {
            float const amount = ref->GetThreat();
            Unit* const who = ref->GetVictim();
            if (amount > entry.TopThreat)
            {
                entry.TopThreat = amount;
                entry.TopHolder = who;
            }
            // Another party tank taking the mob is the party's tanking (the loose rule's own
            // exception), so its threat does not make the mob slip.
            Player const* const whoPlayer = who ? who->ToPlayer() : nullptr;
            if (who != me && amount > entry.OtherTop && IsPartyFighter(who)
                && !(whoPlayer && sBotLfgMgr->IsPartyTank(whoPlayer)))
                entry.OtherTop = amount;
        }
    }

    if (Player* const on = LooseVictim(me, mob))
    {
        entry.Hold = TankHold::Loose;
        entry.LooseOn = on;
        entry.OnHealer = sBotRotationMgr->IsPartyHealer(on);
    }
    else if ((entry.MyThreat <= 0.0f || entry.OtherTop >= 0.9f * entry.MyThreat) && ThreatVictimOf(mob) == me)
        entry.Hold = TankHold::Slipping;
    else
        entry.Hold = TankHold::Held;

    return entry;
}

std::vector<BotAI::TankThreatEntry> BotAI::BuildTankThreatView()
{
    std::vector<TankThreatEntry> view;
    for (Unit* mob : PartyFightEnemies(me))
    {
        if (!IsAssistTargetInReach(mob) || CarriesNoDamageMark(mob))
            continue;
        // A kill-first creature (a guide `kill_first` line) is the damage dealers' to kill where it stands; the tank keeps
        // the rest.
        if (mob->GetTypeId() == TYPEID_UNIT && BotInstanceController::IsKillFirst(me->GetMapId(), mob->GetEntry()))
            continue;
        view.push_back(ClassifyForTank(mob));
    }
    return view;
}

std::string BotAI::TankThreatRead(TankThreatEntry const& entry) const
{
    if (entry.TopThreat <= 0.0f)
        return Trinity::StringFormat("tank threat {:.0f}, no threat list read", entry.MyThreat);

    return Trinity::StringFormat("tank threat {:.0f} of top {:.0f} ('{}', {:.0f}%)", entry.MyThreat, entry.TopThreat,
        entry.TopHolder ? entry.TopHolder->GetName() : std::string("?"), 100.0f * entry.MyThreat / entry.TopThreat);
}

BotAI::AssistPick BotAI::ResolveTankThreatPick(Player* anchor, Unit* current)
{
    AssistPick pick;
    std::vector<TankThreatEntry> const view = BuildTankThreatView();

    TankThreatEntry currentEntry;
    TankThreatEntry const* cur = nullptr;
    if (current)
    {
        auto const it = std::find_if(view.begin(), view.end(), [&](TankThreatEntry const& e) { return e.Mob == current; });
        if (it != view.end())
            cur = &*it;
        else if (IsAssistTargetInReach(current))
        {
            currentEntry = ClassifyForTank(current);
            cur = &currentEntry;
        }
    }

    auto take = [&](TankThreatEntry const& entry, Player* aided, std::string const& reason)
    {
        pick.Target = entry.Mob;
        pick.Aided = aided ? aided : me;
        pick.Reason = reason + "; " + TankThreatRead(entry);
    };

    auto nearestLoose = [&](bool onHealer) -> TankThreatEntry const*
    {
        TankThreatEntry const* best = nullptr;
        for (TankThreatEntry const& entry : view)
            if (entry.Hold == TankHold::Loose && entry.OnHealer == onHealer && (!best || entry.Distance < best->Distance))
                best = &entry;
        return best;
    };

    TankThreatEntry const* const healerLoose = nearestLoose(true);

    // An encounter whose tanks the controller's tank lane runs (`BotTankOrders`): the tank keeps the bosses the lane holds
    // on it, the one on the tank first. Otherwise an unshielded encounter boss with a stand that is on this tank keeps
    // it: the tank's stand holds the boss there, and a loose add is the other tank's (a boss that follows its tank after
    // an add is dragged into the no-go disk).
    {
        Creature* nearestBoss = nullptr;
        BotEncounter::Policy const* const policy = BotEncounter::ActivePolicy(me, &nearestBoss);
        if (policy && policy->TankEachBoss)
        {
            std::vector<BotOrder::Order> holds;
            if (BotControllerRef const controller = BotControllerRef::OfObject(me))
                holds = BotTankOrders::HoldsOf(*controller, me->GetGUID());
            Creature* held = nullptr;
            for (BotOrder::Order const& order : holds)
            {
                Creature* const boss = ObjectAccessor::GetCreature(*me, order.Target);
                if (!boss || !boss->IsAlive() || !IsAssistTargetInReach(boss))
                    continue;
                if (!held || (ThreatVictimOf(boss) == me && ThreatVictimOf(held) != me))
                    held = boss;
            }
            if (held)
            {
                TankThreatEntry const entry = ClassifyForTank(held);
                take(entry, me, "the tank lane holds the encounter boss on the tank");
                return pick;
            }
        }
        else if (policy && policy->Stand.BossYd > 0.0f)
            for (Creature* boss : BotEncounter::EngagedBosses(me, *policy))
            {
                if (!boss->IsAlive() || (policy->BossShieldAura && boss->HasAura(policy->BossShieldAura)) || !IsAssistTargetInReach(boss))
                    continue;
                if (ThreatVictimOf(boss) == me)
                {
                    TankThreatEntry const entry = ClassifyForTank(boss);
                    take(entry, me, "the encounter boss is on the tank, whose stand holds it");
                    return pick;
                }
            }
    }

    // A current target on the tank (held or slipping) that the melee gate has no allowed melee spot for
    // (`MeleeGateHolds` stands the tank out, the target inside an un-engaged boss's aggro radius) is never hit while the
    // tank keeps it: a tank facing a Shadowy Attendant 10.5 yd from Baron Silverlaine would stand while two
    // more Attendants in its melee reach shoot the party down. A fight enemy in the tank's melee reach takes it (the one
    // on the healer first, then the nearest); the gated one is picked again once nothing else is in reach.
    if (cur && cur->Hold != TankHold::Loose && _meleeGateHeld && _meleeGateTarget == cur->Mob->GetGUID()
        && !me->IsWithinMeleeRange(cur->Mob))
    {
        TankThreatEntry const* reachable = nullptr;
        for (TankThreatEntry const& entry : view)
        {
            if (entry.Mob == cur->Mob || !me->IsWithinMeleeRange(entry.Mob))
                continue;
            bool const better = !reachable || (entry.Hold == TankHold::Loose && entry.OnHealer)
                > (reachable->Hold == TankHold::Loose && reachable->OnHealer)
                || ((entry.Hold == TankHold::Loose && entry.OnHealer) == (reachable->Hold == TankHold::Loose && reachable->OnHealer)
                    && entry.Distance < reachable->Distance);
            if (better)
                reachable = &entry;
        }
        if (reachable)
        {
            take(*reachable, reachable->Hold == TankHold::Loose ? reachable->LooseOn : me, Trinity::StringFormat(
                "it is in melee reach, over the current target '{}' the melee gate stands out for (no allowed melee spot)",
                cur->Mob->GetName()));
            return pick;
        }
    }

    // At a chained gather's stand (`PullGatherPhase` 2: the plan holds the tank where the pack closes on it; `PullStandMs`:
    // the chain fights on there), or with its pack brought to an immobile creature, a creature out of its melee reach is not its target while one in reach fights the party. A far target turns the tank's back on
    // the pack it brought (a player dodges, parries and blocks nothing from behind), and the creatures on the members at
    // the stand come into its reach as it holds there. The current target in reach keeps it unless one in reach is loose
    // on the healer; else the one loose on the healer, then one loose on another member, then the nearest.
    if (BotPullChainOrders::PullGatherPhase(me) == 2 || BotPullChainOrders::PullStandMs(me) || BotPullApproachOrders::StackHolds(me))
    {
        bool const curInReach = cur && me->IsWithinMeleeRange(cur->Mob);
        TankThreatEntry const* best = nullptr;
        auto const rank = [](TankThreatEntry const& entry)
        {
            return entry.Hold == TankHold::Loose ? (entry.OnHealer ? 2 : 1) : 0;
        };
        TankThreatEntry const* summoner = nullptr;
        TankThreatEntry const* jailer = nullptr;
        for (TankThreatEntry const& entry : view)
        {
            if (!me->IsWithinMeleeRange(entry.Mob))
                continue;
            if ((!jailer || entry.Mob->GetHealth() < jailer->Mob->GetHealth()) && entry.Mob->IsCreature()
                && BotPullApproachOrders::Jails(entry.Mob->ToCreature()))
                jailer = &entry;
            if (!best || rank(entry) > rank(*best) || (rank(entry) == rank(*best) && entry.Distance < best->Distance))
                best = &entry;
            if (!summoner && IsEarlySummoner(entry.Mob))
                summoner = &entry;
        }
        // A kill-first creature is the tank's until it is dead: the pack
        // loses only its single-target strikes. The threat view leaves such creatures out.
        // The one it strikes, else the nearest: the damage dealers are shared out round it (`BotTargetPlan::Plan`).
        // The prison of another member is the damage dealers': turned to it the tank has its pack at its back, where it avoids nothing.
        if (!best || rank(*best) < 2)
        {
            auto const holdsAnother = [this](Creature const* creature)
            {
                TempSummon const* const summon = creature->ToTempSummon();
                Player const* const held = summon ? ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID()) : nullptr;
                return held && held != me && me->IsInSameGroupWith(held);
            };
            bool const swarmed = std::ranges::count_if(view, [this](TankThreatEntry const& entry)
                { return entry.Hold != TankHold::Loose && me->IsWithinMeleeRange(entry.Mob); }) >= SWARMED_BY;
            // The jailer's next strike kills the member in this prison: the tank, which outlives it, breaks that one before its own.
            auto const dooms = [this, &holdsAnother](Creature const* creature)
            {
                if (!holdsAnother(creature) || !me->HasInArc(float(M_PI), creature))
                    return false;
                Player* const held = ObjectAccessor::GetPlayer(*me, creature->ToTempSummon()->GetSummonerGUID());
                Creature const* const jailer = BotPullApproachOrders::JailerOf(held);
                float strikeYd = 0.0f;
                int32 const strikesMs = jailer ? BotPullApproachOrders::JailerStrikesMs(jailer, &strikeYd) : -1;
                return strikesMs >= 0 && strikesMs <= BotPullJail::CLEAR_HOLD_MS && !BotPullApproachOrders::OutlivesStrike(jailer, held)
                    && BotPullApproachOrders::JailerStrikeYd(jailer, held) < strikeYd + held->GetCombatReach() && (BotPullApproachOrders::OutlivesStrike(jailer, me) || BotRootOrders::FreesItself(me));
            };
            Unit* first = nullptr;
            for (Unit* mob : PartyFightEnemies(me))
                if (mob->GetTypeId() == TYPEID_UNIT && me->IsWithinMeleeRange(mob) && mob->IsAlive() && dooms(mob->ToCreature())
                    && (!first || mob->GetHealth() < first->GetHealth()))
                    first = mob;
            if (first)
            {
                take(ClassifyForTank(first), me, "the next strike kills the member it holds, and not the tank");
                return pick;
            }
            for (Unit* mob : PartyFightEnemies(me))
                if (mob->GetTypeId() == TYPEID_UNIT && me->IsWithinMeleeRange(mob) && BotInstanceController::IsKillFirst(me->GetMapId(), mob->GetEntry())
                    && IsAssistTargetInReach(mob) && !CarriesNoDamageMark(mob) && (!swarmed || !holdsAnother(mob->ToCreature()))
                    && (!first || mob == me->GetVictim() || (first != me->GetVictim() && me->GetExactDist(mob) < me->GetExactDist(first))))
                    first = mob;
            if (first)
            {
                take(ClassifyForTank(first), me, "it is a kill-first creature in its reach, at the gather's stand");
                return pick;
            }
        }
        // The next pull waits for the death of a creature that imprisons members, and the damage dealers strike a summoner before it: it is the tank's
        // from the stand on.
        if (jailer && BotAssistRules::TankIsFree(rank(*best) > 0, curInReach && cur->Hold == TankHold::Slipping))
        {
            take(*jailer, me, "the next pull waits for its death, at the gather's stand");
            return pick;
        }
        // The summoner the damage dealers strike early (`BotPriorityEnemy::Summoners`) is the tank's too: its area abilities hold the rest.
        if (summoner && rank(*best) < 2)
        {
            take(*summoner, summoner->Hold == TankHold::Loose ? summoner->LooseOn : me, "it summons kill-first creatures, at the gather's stand");
            return pick;
        }
        // Beside the damage dealers' priority enemy the tank strikes the one with the most health left, which would be left at the end.
        if (best && BotAssistRules::TankIsFree(rank(*best) > 0, curInReach && cur->Hold == TankHold::Slipping) && PartyPriorityEnemy())
        {
            // The one whose death ends the hazard the party shelters from is struck by all of them.
            if (ObjectGuid const ender = BotShelterOrders::EnderOf(me->GetMap()); !ender.IsEmpty() && PartyPriorityEnemy()->GetGUID() == ender)
                for (TankThreatEntry const& entry : view)
                    if (entry.Mob->GetGUID() == ender && me->IsWithinMeleeRange(entry.Mob))
                    {
                        take(entry, me, "its death ends the hazard, at the gather's stand");
                        return pick;
                    }
            TankThreatEntry const* healthiest = nullptr;
            for (TankThreatEntry const& entry : view)
                if (me->IsWithinMeleeRange(entry.Mob) && (!healthiest || entry.Mob->GetHealth() > healthiest->Mob->GetHealth()))
                    healthiest = &entry;
            if (healthiest && BotAssistRules::LeavesForHealthiest(curInReach ? double(cur->Mob->GetHealth()) : 0.0, double(healthiest->Mob->GetHealth())))
            {
                take(*healthiest, me, "it has the most health left, at the gather's stand");
                return pick;
            }
        }
        if (curInReach && (!best || rank(*best) < 2 || rank(*cur) == 2))
        {
            take(*cur, cur->Hold == TankHold::Loose ? cur->LooseOn : me, "it is in melee reach at the gather's stand");
            return pick;
        }
        if (best)
        {
            take(*best, best->Hold == TankHold::Loose ? best->LooseOn : me, Trinity::StringFormat(
                "it is in melee reach at the gather's stand, over a target out of reach ('{}')", cur ? cur->Mob->GetName() : std::string("none")));
            return pick;
        }
    }

    // The stay rule: a current target that is not hitting the tank keeps it. The one exception is a
    // target loose on a damage dealer while another mob is loose on the healer.
    if (cur && cur->Hold == TankHold::Loose)
    {
        if (!cur->OnHealer && healerLoose && healerLoose->Mob != cur->Mob)
            take(*healerLoose, healerLoose->LooseOn, Trinity::StringFormat(
                "it is hitting the party healer '{}' (loose), over the current target loose on '{}'",
                healerLoose->LooseOn->GetName(), cur->LooseOn->GetName()));
        else
            take(*cur, cur->LooseOn, Trinity::StringFormat("it is still hitting '{}' (loose)", cur->LooseOn->GetName()));
        return pick;
    }

    // A slipping current target is not secured yet either: a taunt forces it onto the tank with no
    // threat lead, and leaving it then hands it straight back to the member it came from, which the
    // tank re-picks a second later (live: 'Vicious Thug' taunted, left for a 'Riverpaw Poacher',
    // re-picked 1 s later). It keeps the tank until it is held; only a mob loose on the healer
    // takes the tank off it.
    if (cur && cur->Hold == TankHold::Slipping)
    {
        auto share = [](TankThreatEntry const& entry)
        {
            return entry.MyThreat > 0.0f ? entry.OtherTop / entry.MyThreat : 99.99f;
        };
        if (healerLoose)
            take(*healerLoose, healerLoose->LooseOn, Trinity::StringFormat(
                "it is hitting the party healer '{}' (loose), over the current target slipping", healerLoose->LooseOn->GetName()));
        else
            take(*cur, me, Trinity::StringFormat("it is hitting the tank but still slipping (another member holds {:.0f}% of the tank's threat)",
                100.0f * share(*cur)));
        return pick;
    }

    // The current target hits the tank (held), or there is none: the next pick.
    if (healerLoose)
    {
        take(*healerLoose, healerLoose->LooseOn, Trinity::StringFormat("it is hitting the party healer '{}' (loose)",
            healerLoose->LooseOn->GetName()));
        return pick;
    }

    if (TankThreatEntry const* const otherLoose = nearestLoose(false))
    {
        take(*otherLoose, otherLoose->LooseOn, Trinity::StringFormat("it is hitting party member '{}' (loose)",
            otherLoose->LooseOn->GetName()));
        return pick;
    }

    // Slipping: the one with the smallest margin - another member's top threat as the largest share
    // of the tank's. A held current target is only left for a mob another member really threatens
    // to take (its threat read is above 0): two mobs on the tank with empty threat lists (evading
    // after a wipe, 'no threat list read') flicker between held and slipping every tick, and
    // following that flicker was a live Looter <-> Slayer A->B->A->B in 4 s.
    auto share = [](TankThreatEntry const& entry)
    {
        return entry.MyThreat > 0.0f ? entry.OtherTop / entry.MyThreat : 99.99f;
    };
    TankThreatEntry const* slipping = nullptr;
    for (TankThreatEntry const& entry : view)
        if (entry.Hold == TankHold::Slipping && (!cur || entry.OtherTop > 0.0f)
            && (!slipping || share(entry) > share(*slipping)))
            slipping = &entry;
    if (slipping)
    {
        take(*slipping, me, Trinity::StringFormat("it is hitting the tank but slipping (another member holds {:.0f}% of the tank's threat)",
            100.0f * share(*slipping)));
        return pick;
    }

    if (cur && cur->Hold == TankHold::Held)
    {
        take(*cur, me, "it is hitting the tank (held)");
        return pick;
    }

    if (uint8 markIcon = 0; Unit* const marked = PickMarkedTarget(&markIcon))
    {
        auto const it = std::find_if(view.begin(), view.end(), [&](TankThreatEntry const& e) { return e.Mob == marked; });
        TankThreatEntry const entry = it != view.end() ? *it : ClassifyForTank(marked);
        take(entry, anchor, AssistIconReasons[markIcon]);
        return pick;
    }

    // The nearest attacker: a mob hitting the tank first, then the nearest mob of the party's fight.
    TankThreatEntry const* nearest = nullptr;
    TankThreatEntry const* nearestOnMe = nullptr;
    for (TankThreatEntry const& entry : view)
    {
        if (!nearest || entry.Distance < nearest->Distance)
            nearest = &entry;
        if (ThreatVictimOf(entry.Mob) == me && (!nearestOnMe || entry.Distance < nearestOnMe->Distance))
            nearestOnMe = &entry;
    }
    if (nearestOnMe)
        take(*nearestOnMe, me, "it is attacking the tank itself (held)");
    else if (nearest)
        take(*nearest, me, "it is the nearest enemy of the party's fight");

    return pick;
}

Unit* BotAI::TankThreatPick(Player* bot)
{
    BotAI* const ai = bot ? dynamic_cast<BotAI*>(bot->GetAI()) : nullptr;
    if (!ai || !sBotLfgMgr->IsPartyTank(bot))
        return nullptr;
    return ai->ResolveTankThreatPick(nullptr, nullptr).Target;
}

Player* BotAI::ResolveThreatReference(Unit* target)
{
    if (!target || !ThreatManager::CanHaveThreatList(target))
        return nullptr;

    Group* const group = me->GetGroup();
    if (!group)
        return nullptr;

    ThreatManager& threat = target->GetThreatManager();

    // The reference is whoever the enemy's threat list actually holds: the party's **top threat** on
    // it (a healer never - see below), with the tank preferred on a tie. The engaged
    // tank is not the reference: "engaged" includes `GetVictim() == target`, and a **taunt**
    // satisfies that for its whole duration while the tank may hold almost no threat, which would
    // hold the damage dealers far under the tank's threat while the mob kills the healer. Threat is
    // what decides aggro once a taunt's force ends, so the top threat is the honest answer.
    //
    // The test is `IsPartyFighter`, not `IsPartyMate`. The tank itself has to be
    // visible *here*, or the one bot that may never be held is held against whoever out-threatens it:
    // `IsPartyMate` is "another member I can help" and skips `me`, so a prot warrior's own read would fall
    // through to the top-threat member and hold its swing under a rogue's threat. `IsPartyFighter` is the ceiling's own definition of "the party" (`IsPartyMate` plus
    // this bot).
    //
    // The follow anchor is *not* a ceiling reference of its own. The party rule - a follower
    // that walks behind a human may not out-threaten her - is enforced while she still *holds* the
    // enemy (she is the top threat then), and once a follower has taken the enemy from her, holding
    // that follower would only freeze the party. An anchor with no threat read on the enemy at all is
    // still the reference for the wait-for-attack grace (`AssistHoldsForThreat`), which is the one
    // thing it is needed for that no threat read can supply.
    //
    // A *healer* is never the reference: its threat is a product of its healing, not a line a damage
    // dealer should stay under, and riding it leaves the mob eating the healer alive (the healer would be both the
    // reference *and* told to stop swinging). mod-playerbots' own `ThreatValue` reads the highest *tank's* threat and answers "no
    // constraint" when no tank holds the mob; returning nullptr is that same answer - an enemy on the
    // healer is one to kill, not one to preserve.
    Player* best = nullptr;
    float bestThreat = 0.0f;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!IsPartyFighter(member))
            continue;
        if (sBotRotationMgr->IsPartyHealer(member))
            continue;

        float const memberThreat = threat.GetThreat(member);
        bool const tankWinsTie = memberThreat > 0.0f && memberThreat == bestThreat
            && sBotLfgMgr->IsPartyTank(member) && !(best && sBotLfgMgr->IsPartyTank(best));

        if (memberThreat > bestThreat || tankWinsTie)
        {
            best = member;
            bestThreat = memberThreat;
        }
    }

    return best;
}

Player* BotAI::ResolveInstanceTank(Unit* target) const
{
    // Only a non-tank in an instance has the party tank as its ceiling reference.
    if (!target || !me->GetMap()->IsDungeon() || sBotLfgMgr->IsPartyTank(me))
        return nullptr;

    Group* const group = me->GetGroup();
    if (!group)
        return nullptr;

    // A living party tank on this map; with two, the one with more threat on the enemy.
    Player* best = nullptr;
    float bestThreat = -1.0f;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!IsPartyMate(member) || !sBotLfgMgr->IsPartyTank(member))
            continue;

        float const memberThreat = ThreatManager::CanHaveThreatList(target)
            ? target->GetThreatManager().GetThreat(member) : 0.0f;
        if (memberThreat > bestThreat)
        {
            best = member;
            bestThreat = memberThreat;
        }
    }

    return best;
}

bool BotAI::AssistHoldsForThreat(Unit* target, Player* anchor)
{
    // The threat discipline is the *strategy's* now, cached
    // from `bot_rotation_strategies` at startup. Every column is optional, and an unset one
    // keeps meaning the `Bot.Assist.*` config key - so the conf still documents
    // the default the native strategy plays and a strategy overrules it only
    // where it decided to.
    BotStrategyPolicy const* const policy = sBotRotationMgr->ResolvePolicy(me);

    // The designated tank must build threat on *every* enemy in the pull. Its
    // own AoE may put it on an enemy before the healer has any threat there;
    // comparing that splash threat to a healer's threat on a different target
    // incorrectly parks the tank at exactly the moment it needs to gather mobs.
    // A strategy that wants the tank held too says so (`hold_tank_swing`).
    if (sBotLfgMgr->IsPartyTank(me) && !(policy && policy->HoldTankSwing))
    {
        _assistThreatHold = false;
        return false;
    }

    // The run's threat picture answers for every member but the tank.
    if (BotThreatPictures::Covers(me))
    {
        _assistThreatHold = BotThreatPictures::Holds(me, target, _assistThreatHold);
        return _assistThreatHold;
    }

    // What follows is for a party without a run: the open world and an instance whose tank is dead.
    // A melee healer (Holy Paladin, Mistweaver) is not held either. Its threat is mostly its heals',
    // which no hold stops; its melee rows are the filler between heals, and a mob that turns on it is the tank's
    // to taunt back (held under the tank's threat it would stand without a victim for the pull).
    if (IsMeleeHealer(me))
    {
        _assistThreatHold = false;
        return false;
    }

    // Nor on an add that holds its ground (a Spawn of Vexhul spitting from the venom): taking it from the tank turns no
    // blow on anyone out of its reach, and the raid kills it without minding its threat.
    if (Creature* const creature = target->ToCreature())
        if (HoldsItsGround(creature) && !creature->isWorldBoss() && !BotDungeonDetail::IsEncounterBoss(creature)
            && !creature->IsWithinMeleeRange(me))
        {
            _assistThreatHold = false;
            return false;
        }

    // Nor on a kill-first creature that never swings, whoever it has for a victim.
    if (BotAssistRules::NeedsNoThreat(IdleViewOf(target)))
    {
        _assistThreatHold = false;
        return false;
    }

    bool const wasHolding = _assistThreatHold;
    bool hold = false;

    // What to log with the decision: the read that produced it.
    float mine = 0.0f;      // this bot's threat on the enemy it is judging
    float hers = 0.0f;      // the reference's threat on that same enemy
    float share = 0.0f;     // mine / hers
    float ceiling = 0.0f;   // the ceiling that was applied
    uint32 enemies = 1;     // enemies of the party's fight this bot is engaged with
    bool waiting = false;   // holding on the wait-for-attack window, not on a share

    // The ceiling is measured against the member the party's
    // *fight* is held by - its tank - not against the member this bot walks
    // behind. Only a creature carries a threat list
    // (`ThreatManager::CanHaveThreatList`), so an enemy player (a battleground,
    // not an instance) cannot be read here at all. A read that cannot be made
    // must not invent a hold: the whole point of the ceiling is the read.
    bool const readable = ThreatManager::CanHaveThreatList(target);

    // Who the enemy must keep. A bot that *is* that member does not hold its own
    // swing: the enemy's own threat holder is never told to stop swinging -
    // the tank is the last one that may be left standing still.
    //
    // In an instance with a living party tank on the map, a non-tank's reference is that
    // tank, not the enemy's top threat (`ResolveThreatReference`'s rule, which stays the
    // reference everywhere else). A damage dealer on top of a mob the tank holds is held under the
    // tank's threat too - there is no `mineIsTheFight` bypass in this case: a damage dealer that keeps
    // swinging because it already out-threatens the tank takes the mob back the moment the tank's
    // taunt ends. The tank's wait-for-attack window and the "the mob is held by the tank" test
    // (`heldByReference`) below are unchanged, so a mob on the healer or on the damage dealer itself
    // is still not held against the tank's threat.
    Player* const instanceTank = readable ? ResolveInstanceTank(target) : nullptr;
    Player* reference = instanceTank ? instanceTank : (readable ? ResolveThreatReference(target) : nullptr);
    bool const mineIsTheFight = !instanceTank && reference == me;
    if (mineIsTheFight)
        reference = nullptr;

    Unit* readAgainst = nullptr;
    if (readable && !mineIsTheFight)
    {
        if (reference)
            readAgainst = reference;
        else if (anchor && IsRealPlayer(anchor))
            // Nobody in the party has produced any threat on it yet: this is the
            // reference's `wait for attack` - do not open on a target the human
            // has only just engaged. Only a real player's anchor carries it, as
            // before (`WaitForAttackStrategy::ShouldWait` -> `HasGameClientMaster`).
            readAgainst = anchor;
    }

    // An engaged encounter's boss and its priority adds (the Echoes of Jawae, the Restless Amani) are the raid's kill
    // targets, each held by its own tank or by nobody: the pack rules - the wait for the tank's first hit and the share
    // over several enemies at once - do not hold a damage dealer off them. The single-target ceiling still does.
    // So is a kill-first creature that attacks nobody: no threat of the party's turns it on anyone.
    bool encounterKill = readable && (BotEncounter::IsPriorityAddInCombat(target)
        || (!target->GetVictim() && BotAssistRules::KilledWhileIdle(IdleViewOf(target))));
    if (!encounterKill && readable)
        if (BotEncounter::Policy const* const encounter = BotEncounter::ActivePolicy(me))
            if (Creature const* const creature = target->ToCreature())
                encounterKill = std::find(encounter->BossEntries.begin(), encounter->BossEntries.end(), creature->GetEntry())
                    != encounter->BossEntries.end();

    if (readAgainst)
    {
        mine = target->GetThreatManager().GetThreat(me);
        hers = target->GetThreatManager().GetThreat(readAgainst);

        if (hers <= 0.0f)
        {
            // The reference has produced no threat on this enemy yet: she pulled
            // it and has not landed a hit, or the mob is on her while she
            // fights something else. This is the reference's `wait for
            // attack` - the follower does not open on a target the party has
            // only just engaged - and it is bounded by the configured window so
            // a human who never fights cannot leave the party idle.
            //
            // The window is *not* held while the enemy is
            // already attacking a member. The grace is for a pull, and an enemy
            // that is on somebody is not a pull - the live report is exactly
            // this case ("when i get attacked ... two of the other bots simply
            // stand around").
            uint32 const waitMs = policy && policy->WaitForAttackMs
                ? uint32(std::max(0, *policy->WaitForAttackMs))
                : uint32(sBotConfig->Assist.WaitForAttack);
            bool const enemyOnTheParty = IsPartyFighter(target->GetVictim());
            hold = waitMs > 0 && _assistTargetSinceMs
                && getMSTimeDiff(_assistTargetSinceMs, getMSTime()) < waitMs
                && !enemyOnTheParty && !encounterKill;
            waiting = hold;
            ceiling = 0.0f;
        }
        else
        {
            float const single = policy && policy->ThreatCeiling
                ? *policy->ThreatCeiling
                : sBotConfig->Assist.ThreatCeiling;
            float const aoe = policy && policy->ThreatCeilingAoe
                ? *policy->ThreatCeilingAoe
                : sBotConfig->Assist.ThreatCeilingAoe;

            // The worst share of the reference's threat this bot has reached,
            // over the enemies of the party's fight that it is engaged with
            // (its own threat list) - the reference's `"threat"` value with
            // the `"aoe"` qualifier, which takes the worst ratio over the
            // bot's attackers for the AoE case rather than looking at the
            // current target alone. An enemy the reference has no threat on is
            // not part of a share measured against it and is skipped, so a
            // pack the bot opened on its own can never hold its main fight.
            float worst = 0.0f;
            float worstMine = 0.0f;
            float worstHers = 0.0f;
            Unit* worstEnemy = nullptr;
            uint32 shared = 0;

            // **The ceiling protects an enemy the reference *holds*.** When the reference is the party's
            // tank and the enemy is on somebody else - the healer it is about to kill, a damage dealer -
            // the tank does not hold it yet, and holding the others under its (here near-zero) threat is
            // what let a mob eat the healer while both damage dealers stood at thousands of percent of the tank's threat.
            // mod-playerbots states the same rule numerically (`ThreatValue` is a percentage
            // of the *highest tank's* threat and answers "no constraint" when the tank has none) and
            // Voidspark keys its whole tank side on `untaunted_enemy()`; ours reads the mob's own answer
            // (`GetVictim()`), which is what "who holds aggro" means.
            Player* const referencePlayer = readAgainst->ToPlayer();
            bool const referenceIsTank = referencePlayer && sBotLfgMgr->IsPartyTank(referencePlayer);
            auto heldByReference = [&](Unit* enemy)
            {
                return !referenceIsTank || (enemy && enemy->GetVictim() == readAgainst);
            };

            // An enemy the bot cannot attack (an encounter add that chases the player it fixates, with no threat
            // to win) is not a fight the bot's damage can take from the tank: its threat share holds nothing. Nor does a
            // kill-first creature beside the target: the party kills it whoever it turns to.
            auto consider = [&](Unit* enemy)
            {
                if (!enemy || !enemy->IsAlive() || !ThreatManager::CanHaveThreatList(enemy))
                    return;
                if (enemy != target && (!BotTurnMemo::MayAttack(me, enemy)
                        || BotInstanceController::IsKillFirst(enemy->GetMapId(), enemy->GetEntry())))
                    return;
                if (!heldByReference(enemy))
                    return;

                float const enemyHers = enemy->GetThreatManager().GetThreat(readAgainst);
                if (enemyHers <= 0.0f)
                    return;

                float const enemyMine = enemy->GetThreatManager().GetThreat(me);
                ++shared;

                float const enemyShare = enemyMine / enemyHers;
                if (enemyShare > worst)
                {
                    worst = enemyShare;
                    worstMine = enemyMine;
                    worstHers = enemyHers;
                    worstEnemy = enemy;
                }
            };

            consider(target);
            for (auto const& entry : me->GetThreatManager().GetThreatenedByMeList())
                if (Creature* owner = entry.second->GetOwner(); owner != target)
                    consider(owner);

            enemies = shared;

            float const targetShare = mine / hers;
            bool const overSingle = single > 0.0f && targetShare >= single && heldByReference(target);

            // Several enemies of the party's fight at once: an enemy peeled off the pull with area damage is the same rip, so the
            // worst share holds the bot. An enemy turns on a melee member at 110% of its victim's threat; a line far below that
            // leaves the member idle for the length of a stand while its area damage runs ahead on one creature of the pack.
            bool const overAoe = !encounterKill && aoe > 0.0f && shared > 1 && worst >= aoe;

            hold = overSingle || overAoe;
            if (overAoe)
            {
                ceiling = aoe;
                mine = worstMine;
                hers = worstHers;
                share = worst;
                // Report the enemy the AoE hold came from, not the target.
                if (worstEnemy)
                    target = worstEnemy;
            }
            else
            {
                ceiling = single;
                share = targetShare;
            }
        }
    }

    _assistThreatHold = hold;

    // The transition is the evidence: the read, the ceiling, and who the enemy
    // is actually attacking (`GetCurrentVictim` is the mob's own answer to "who
    // holds aggro", not a guess from the numbers). A hold that lasts re-states
    // itself too: a bot that stops
    // swinging is what "the bot just stands there" looks like from the outside,
    // and the rotation has nothing to fall back on while it is held.
    bool const relog = hold && (!wasHolding
        || getMSTimeDiff(_assistHoldLogMs, getMSTime()) >= BOT_ASSIST_HOLD_RELOG_MS);
    if (relog)
        _assistHoldLogMs = getMSTime();

    if (hold != wasHolding || relog)
    {
        Unit* const holder = readable ? target->GetThreatManager().GetCurrentVictim() : nullptr;
        std::string const who = holder ? holder->GetName() : std::string("nobody");
        std::string const against = readAgainst ? readAgainst->GetName()
            : (anchor ? anchor->GetName() : std::string("nobody"));

        if (mineIsTheFight)
            BotEvent("Combat", "target", "threat_hold").Bot(me).Str("what", "resume_holding_enemy").Str("target", target->GetName())
                .UInt("entry", target->GetEntry()).Str("holder", who).Emit();
        else if (waiting)
            BotEvent("Combat", "target", "threat_hold").Bot(me).Str("what", "hold_no_threat").Str("target", target->GetName())
                .UInt("entry", target->GetEntry()).Str("against", against).Real("mine", mine)
                .Int("wait_ms", sBotConfig->Assist.WaitForAttack).Str("holder", who).Emit();
        else if (hold)
            BotEvent("Combat", "target", "threat_hold").Bot(me).Str("what", "hold_ceiling").Str("target", target->GetName())
                .UInt("entry", target->GetEntry()).Real("mine", mine).Real("share_pct", share * 100.0f).Str("against", against)
                .Real("hers", hers).Real("ceiling_pct", ceiling * 100.0f).UInt("enemies", enemies).Str("holder", who).Emit();
        else if (hers > 0.0f)
            BotEvent("Combat", "target", "threat_hold").Bot(me).Str("what", "resume_under_line").Str("target", target->GetName())
                .UInt("entry", target->GetEntry()).Real("mine", mine).Real("share_pct", share * 100.0f).Str("against", against)
                .Real("hers", hers).Real("ceiling_pct", ceiling * 100.0f).Str("holder", who).Emit();
        else
            BotEvent("Combat", "target", "threat_hold").Bot(me).Str("what", "resume_window_over").Str("target", target->GetName())
                .UInt("entry", target->GetEntry()).Str("against", against).Str("holder", who).Emit();
    }

    return hold;
}

bool BotAI::StrikeInstead(Unit* target)
{
    Unit* const other = BotThreatPictures::Covers(me) ? BotThreatPictures::Instead(me, target) : nullptr;
    if (!other || !BotWakeGate::OpenAllowed(me, other, "assist"))
    {
        StopAssistAttack();
        return false;
    }
    if (me->GetVictim() != other)
    {
        me->Attack(other, ResolveCombatPosture(me) == CombatPosture::Melee && !StealthHoldsMelee(me, other));
        BotEvent("Combat", "target", "threat_aside").Bot(me).Str("target", target->GetName()).UInt("entry", target->GetEntry()).Str("instead", other->GetName())
            .UInt("instead_entry", other->GetEntry()).Str("instead_guid", other->GetGUID().ToString()).Real("yd", me->GetDistance(other)).Emit();
    }
    if (!me->isMoving())
        FaceForAction(me, other);
    return true;
}

void BotAI::StopAssistAttack()
{
    // Only ever stop the attack the assist itself started: the quest controller
    // (and the rotation's own self-defence) may hold a victim of its own, and
    // that one must survive this.
    if (Unit* const assistTarget = _assistTarget.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*me, _assistTarget))
        if (me->GetVictim() == assistTarget)
            me->AttackStop();
}

void BotAI::StopPartyAssist(char const* why)
{
    if (_assistTarget.IsEmpty())
        return;

    // A drop ends the held pick in the event stream, so a read of the `attack` rows knows
    // which casts happened while a pick was held.
    Unit* const held = ObjectAccessor::GetUnit(*me, _assistTarget);
    BotEvent("Combat", "target", "assist").Bot(me).Str("what", "drop")
        .Str("target", held ? held->GetName() : std::string("(gone)"))
        .UInt("entry", held ? held->GetEntry() : _assistTarget.GetEntry())
        .Str("reason", why ? why : "no reason given").Emit();

    StopAssistAttack();
    _assistTarget.Clear();

    // The next enemy is a new fight: the wait-for-attack window runs again from
    // the tick it is picked, and the last ceiling decision says nothing about it.
    _assistTargetSinceMs = 0;
    _gatheredFailMs = 0;
    _assistThreatHold = false;
    _assistHoldLogMs = 0;
}

bool BotAI::UpdatePartyAssist(Player* anchor)
{
    if (!me->IsAlive())
    {
        StopPartyAssist("the bot is dead");
        return false;
    }

    // A rider goes on to its party: it takes a target when it is on foot.
    if (BotPaceOrders::Rides(me))
    {
        StopPartyAssist("the bot rides to its party");
        return false;
    }

    if (!sBotConfig->Assist.Enabled)
    {
        StopPartyAssist("Bot.Assist.Enabled is off");
        return false;
    }

    // What the assist needs is a *party*, not the member the
    // bot follows - the anchor is only what the follow walks behind. A bot with
    // no group, or whose whole group is elsewhere (or dead), has nothing to
    // help; a group with nobody but this bot in it is not a party either, and
    // its own defence stays the rotation's own (the negative control).
    Group* const group = me->GetGroup();
    if (!group || !HasPartyMate())
    {
        StopPartyAssist("the bot has no party mate on its map");
        return false;
    }

    // A non-tank keeps its chosen fight unless a higher-ranked marked enemy is a
    // candidate. The tank's switch rule is its threat view's
    // (`ResolveTankThreatPick`): it stays on its target until that target hits the
    // tank, so it cannot return to a mob before that mob is held.
    Unit* target = _assistTarget.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*me, _assistTarget);
    if (!target)
        StopPartyAssist("it is gone from the map");
    else if (!IsAssistTargetInReach(target) || !KeepsAssistTarget(target) || CarriesNoDamageMark(target))
    {
        StopPartyAssist(!target->IsAlive() ? "it died"
            : HealerDamageOutOfReach(target) ? "it stands beyond the healer's damage spell range while another enemy of the fight is within it"
            : PartsFromParty(target) ? "the walk to it leads out of the party's reach"
            : !IsAssistTargetInReach(target) ? "it left the assist's reach (leash, map or no longer attackable)"
            : !KeepsAssistTarget(target) ? "the party no longer fights it"
            : "it carries a no-damage mark");
        target = nullptr;
    }

    bool const isTank = sBotLfgMgr->IsPartyTank(me);

    // A non-tank lets go of a target that targets nobody while another creature of the
    // party's fight is hitting a member (`ResolvePartyAssistTarget` passes it over the same way). The
    // tank's own rule is its threat view's (an idle target is `TankHold::Idle` there).
    if (target && !isTank && BotAssistRules::LeavesIdle(IdleViewOf(target), true) && PartyMemberUnderAttack(me, target))
    {
        StopPartyAssist("it targets nobody while another creature is hitting a party member");
        target = nullptr;
    }

    // A damage dealer reads its target order first: an accepted order's target replaces whatever it fights, and a hold
    // order's unit is let go.
    Unit* const ordered = TakenOrderTarget();
    if (target && _targetOrder.Accepted && BotOrder::TargetRole(_targetOrder.Role) == BotOrder::TargetRole::Hold
        && target->GetGUID() == _targetOrder.Target)
    {
        StopPartyAssist("the controller holds damage on it");
        return false;
    }

    // In a chained pull a damage dealer takes the creature with the most health fighting the party when it needs a target or
    // its own has fallen far below it (`ChainHealthSwitch`), and the marks do not move it off it.
    bool const chainFocus = !isTank && BotPullChainOrders::PullFocus(me);
    auto const chainUsable = [&](Unit* unit)
    {
        Creature* const creature = unit ? unit->ToCreature() : nullptr;
        return creature && creature->IsAlive() && !creature->IsControlledByPlayer() && BotTurnMemo::MayAttack(me, creature)
            && !CarriesNoDamageMark(creature) && IsAssistTargetInReach(creature) && IsPartyFighting(creature)
            && BotWakeGate::OpenAllowed(me, creature, "assist");
    };
    if (chainFocus && target && !ordered)
        if (Unit* const stacked = ChainStackSwitch(target, chainUsable))
        {
            StopPartyAssist(Trinity::StringFormat("it stands outside the stack on the tank; '{}' (entry {}) is in it",
                stacked->GetName(), stacked->GetEntry()).c_str());
            target = nullptr;
        }
    // While a fight the puller left for the next pull still runs, a member is not moved off it for the pull's creatures.
    bool const leftover = BotPullChainOrders::LeftoverRuns(me);
    if (chainFocus && !leftover && !ordered && !sBotRotationMgr->IsPartyHealer(me))
        if (Unit* const largest = target ? ChainFocusPick(chainUsable) : nullptr; largest && ChainHealthSwitch(target, largest))
        {
            StopPartyAssist(Trinity::StringFormat("'{}' (entry {}) has far more health left", largest->GetName(), largest->GetEntry()).c_str());
            target = nullptr;
        }
    if (target && !ordered && !leftover && sBotRotationMgr->IsPartyHealer(me) && getMSTimeDiff(_assistTargetSinceMs, getMSTime()) >= ChainFocusHoldMs && PartyPriorityEnemy())
        if (Player const* const tank = ResolveInstanceTank(target))
        {
            Unit* healthiest = nullptr;
            for (Unit* const enemy : PartyFightEnemies(me))
                if ((!healthiest || enemy->GetHealth() > healthiest->GetHealth()) && enemy->GetExactDist2d(tank) - enemy->GetCombatReach() <= ChainStackYards
                    && chainUsable(enemy) && !IsSetAside(enemy->GetGUID()) && !HealerDamageOutOfReach(enemy) && me->IsWithinLOSInMap(enemy))
                    healthiest = enemy;
            if (healthiest && healthiest != target && BotAssistRules::LeavesForHealthiest(double(target->GetHealth()), double(healthiest->GetHealth())))
            {
                StopPartyAssist(Trinity::StringFormat("'{}' (entry {}) has more health left", healthiest->GetName(), healthiest->GetEntry()).c_str());
                target = healthiest;
                _assistTarget = target->GetGUID();
                _assistTargetSinceMs = getMSTime();
                BotEvent("Combat", "target", "assist").Bot(me).Str("what", "attack").Str("aided", tank->GetName())
                    .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Str("reason", "stand_most_health").Emit();
            }
        }
    if (chainFocus && !target && !ordered)
    {
        Unit* const largest = ChainFocusPick(chainUsable);
        if (largest)
        {
            target = largest;
            _assistTarget = target->GetGUID();
            _assistTargetSinceMs = getMSTime();
            BotEvent("Combat", "target", "assist").Bot(me).Str("what", "attack").Str("aided", "chain_pull")
                .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Str("reason", "chain_most_health").Emit();
        }
    }

    Player const* const packTank = chainFocus || leftover || ordered ? nullptr : PackFocusTank();
    if (Unit* const largest = packTank ? PackFocusPick(packTank, chainUsable) : nullptr; largest && largest != target
        && (!target || ChainHealthSwitch(target, largest)
            || target->GetExactDist2d(packTank) - target->GetCombatReach() > ChainStackLeaveYards))
    {
        if (target)
            StopPartyAssist(Trinity::StringFormat("'{}' (entry {}) stands on the tank with more health left", largest->GetName(), largest->GetEntry()).c_str());
        target = largest;
        _assistTarget = target->GetGUID();
        _assistTargetSinceMs = getMSTime();
        BotEvent("Combat", "target", "assist").Bot(me).Str("what", "attack").Str("aided", packTank->GetName())
            .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Str("reason", "pack_most_health").Emit();
    }

    // A non-tank also re-picks while it holds a target, to switch to a higher-ranked marked enemy.
    if (!target || isTank || (!chainFocus && !packTank && !AssistMarkList().empty()) || (ordered && ordered != target))
    {
        AssistPick const pick = ResolvePartyAssistTarget(anchor, target);
        if (!target && !pick.Target)
            return false;

        // A non-tank's marked pick whose icon ranks above the current target's (unmarked =
        // lowest). Equal ranks never switch. The tank's mark step is inside its threat view's order.
        bool const markBetter = !isTank && pick.Target && target && pick.Target != target
            && AssistMarkRank(pick.Target) < AssistMarkRank(target);
        // A damage dealer's share of the encounter's walking adds replaces whatever it fights.
        bool const spreadSwitch = !isTank && pick.Spread && target && pick.Target != target;
        // So does the target of its controller's order.
        bool const orderSwitch = pick.Ordered && target && pick.Target != target;

        if (pick.Target && (!target || (isTank && pick.Target != target) || markBetter || spreadSwitch || orderSwitch))
        {
            if (target)
                StopPartyAssist(Trinity::StringFormat("it switches to '{}' (entry {})", pick.Target->GetName(),
                    pick.Target->GetEntry()).c_str());
            target = pick.Target;
            _assistTarget = target->GetGUID();
            _assistTargetSinceMs = getMSTime();
            BotEvent("Combat", "target", "assist").Bot(me).Str("what", "attack").Str("aided", pick.Aided->GetName())
                .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Str("reason", pick.Reason).Emit();
        }
    }

    TankPlaceSkull(target);

    return AssistEngageTarget(target, anchor);
}

void BotAI::UpdateChainGatherAssist()
{
    Group* const group = me->GetGroup();
    if (!me->IsAlive() || !group || !sBotConfig->Assist.Enabled)
    {
        StopPartyAssist("the tank gathers a chained pull");
        return;
    }
    // The tagger brings the packs it tagged to the stand before it fights them.
    if (BotPullChainOrders::Tagging(me))
    {
        StopAssistAttack();
        return;
    }

    // The healer behind the draw keeps its feet for the way: a creature to strike would hold it where that one stands.
    if (BotPullChainOrders::HealerKeepsUpWithDraw(me))
    {
        StopAssistAttack();
        return;
    }

    CombatPosture const posture = ResolveCombatPosture(me);
    float const reach = PostureReach(me, posture);
    // While the puller draws the gather and brings it back (`PullGatherPhase` 1) a damage dealer other than the stand's
    // tagger strikes what attacks another member and, of what follows the puller, only the creatures the puller has struck: a
    // creature it drew by walking near it has no threat on the puller yet, and the first damage turns it on whoever deals it. The
    // tagger fights what it tagged. The healer leaves everything on the puller until the stand.
    bool const drawing = BotPullChainOrders::PullGatherPhase(me) == 1 && !BotPullChainOrders::IsTagger(me);
    bool const healer = sBotRotationMgr->IsPartyHealer(me);
    // At the stand (`PullGatherPhase` 2) and during the draw a melee member waits for the creatures still running to the puller: a
    // chase out to one spends its gap closers and area strikes away from the pack.
    bool const closing = posture == CombatPosture::Melee && (drawing || BotPullChainOrders::PullGatherPhase(me) == 2);
    bool const healerAttacked = healer && std::any_of(me->getAttackers().begin(), me->getAttackers().end(), [this](Unit const* unit)
    {
        Creature const* const creature = unit ? unit->ToCreature() : nullptr;
        return creature && creature->IsAlive() && !creature->IsControlledByPlayer() && !creature->IsSessile() && creature->GetVictim() == me;
    });
    // A prison on a member is struck until it breaks wherever the puller's walk has taken the wait point: a melee member goes to it.
    auto const frees = [&](Unit const* unit)
    {
        constexpr float PRISON_WALK_YD = 40.0f;
        Creature const* const creature = unit ? unit->ToCreature() : nullptr;
        return creature && !healer && me->GetExactDist2d(creature) <= PRISON_WALK_YD && BotPullChainOrders::HoldsMember(me, creature);
    };
    auto const gathered = [&](Unit* unit)
    {
        BotAssistRules::GatheredView view;
        Creature* const creature = unit ? unit->ToCreature() : nullptr;
        view.Attackable = creature && creature->IsAlive() && !creature->IsControlledByPlayer() && BotTurnMemo::MayAttack(me, creature)
            && !CarriesNoDamageMark(creature) && !IsSetAside(creature->GetGUID());
        if (!view.Attackable)
            return BotAssistRules::GatheredOf(view);
        Player* const attacked = creature->GetVictim() ? creature->GetVictim()->ToPlayer() : nullptr;
        bool const attacksTank = attacked && sBotLfgMgr->IsPartyTank(attacked);
        // A prison is nobody's to draw.
        view.Drawn = BotPullJail::StrikesInDraw(BotPullChainOrders::HoldsMember(me, creature), !drawing);
        if (!view.Drawn && attacked)
        {
            float const threat = attacksTank && creature->CanHaveThreatList() ? creature->GetThreatManager().GetThreat(attacked) : 0.0f;
            view.Drawn = BotStandOpener::StrikesWhileDrawn(healer, attacksTank, 100.0f * threat / float(std::max<uint64>(creature->GetMaxHealth(), 1)));
        }
        bool const inMelee = posture == CombatPosture::Melee && me->IsWithinMeleeRange(creature);
        view.Waited = closing && ((!inMelee && attacked && BotStandOpener::WaitsForCreature(attacksTank, creature->isMoving(),
            creature->GetExactDist2d(attacked) - creature->GetCombatReach(), ChainStackLeaveYards))
            || BotStandOpener::HealerLetsCome(healer, healerAttacked, inMelee));
        if (!view.Drawn || view.Waited)
            return BotAssistRules::GatheredOf(view);
        view.InReach = posture == CombatPosture::Melee ? inMelee || frees(creature) || BotPullChainOrders::FightReach(me, creature) : me->GetDistance(creature) <= reach;
        view.InSight = view.InReach && me->IsWithinLOSInMap(creature);
        view.MayOpen = view.InSight && BotWakeGate::OpenAllowed(me, creature, "chain_assist");
        return BotAssistRules::GatheredOf(view);
    };
    auto const usable = [&](Unit* unit) { return BotAssistRules::TakesGathered(gathered(unit)); };

    Unit* target = _assistTarget.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*me, _assistTarget);
    // The controller's order on a kill-first creature takes the member to it: such a creature neither walks nor strikes, so none of the
    // picks below, which are made among the creatures that attack a member, finds it.
    Creature* ordered = _targetOrder.Accepted ? ObjectAccessor::GetCreature(*me, _targetOrder.Target) : nullptr;
    if (ordered && (!ordered->IsAlive() || IsSetAside(ordered->GetGUID()) || CarriesNoDamageMark(ordered) || !BotTurnMemo::MayAttack(me, ordered)
        || (posture == CombatPosture::Melee ? !me->IsWithinMeleeRange(ordered) && !frees(ordered) && !BotPullChainOrders::FightReach(me, ordered)
                                            : me->GetDistance(ordered) > reach)
        || !me->IsWithinLOSInMap(ordered)
        || !BotStandOpener::TakesOrder(BotPullChainOrders::PullGatherPhase(me) == 2,
            BotOrder::TargetRole(_targetOrder.Role) == BotOrder::TargetRole::Focus, BotInstanceController::IsKillFirst(me->GetMapId(), ordered->GetEntry()),
            HoldsWard(ordered), IsEarlySummoner(ordered))))
        ordered = nullptr;
    if (ordered && target != ordered)
    {
        if (target)
            StopPartyAssist(Trinity::StringFormat("the controller's focus order {}", _targetOrder.Id).c_str());
        target = ordered;
        _assistTarget = target->GetGUID();
        _assistTargetSinceMs = getMSTime();
        BotEvent("Combat", "target", "assist").Bot(me).Str("what", "attack").Str("aided", "chain_gather")
            .Str("target", target->GetName()).UInt("entry", target->GetEntry())
            .Str("reason", Trinity::StringFormat("the controller's focus order {}", _targetOrder.Id)).Emit();
    }
    if (target && !ordered)
    {
        BotAssistRules::Gathered const state = gathered(target);
        uint32 const now = getMSTime();
        if (BotAssistRules::TakesGathered(state))
            _gatheredFailMs = 0;
        else if (!_gatheredFailMs)
            _gatheredFailMs = now ? now : 1;
        if (!BotAssistRules::KeepsGathered(state, _gatheredFailMs ? getMSTimeDiff(_gatheredFailMs, now) : 0))
        {
            StopPartyAssist(Trinity::StringFormat("it is out of the reach of the chained pull's wait point ({})", BotAssistRules::GatheredText(state)).c_str());
            target = nullptr;
        }
    }
    else
        _gatheredFailMs = 0;
    if (Unit* const stacked = ordered || IsEarlySummoner(target) ? nullptr : ChainStackSwitch(target, usable))
    {
        StopPartyAssist(Trinity::StringFormat("it stands outside the stack on the tank; '{}' (entry {}) is in it",
            stacked->GetName(), stacked->GetEntry()).c_str());
        target = nullptr;
    }
    // From the stand on the summoner is struck as soon as it is in reach, whatever the member strikes.
    if (Unit* const pick = target && !ordered && BotPullChainOrders::PullGatherPhase(me) == 2 ? ChainFocusPick(usable) : nullptr;
        pick && pick != target && IsEarlySummoner(pick)
        && StrikeRank(pick, group) > StrikeRank(target, group))
    {
        StopPartyAssist(Trinity::StringFormat("'{}' (entry {}) summons kill-first creatures and is in reach", pick->GetName(), pick->GetEntry()).c_str());
        target = nullptr;
    }

    if (!target)
    {
        // The candidates are what attacks a member: during the gather that is the tank's growing pack.
        Unit* const best = ChainFocusPick(usable);
        if (!best)
        {
            StopAssistAttack();
            return;
        }
        target = best;
        _assistTarget = target->GetGUID();
        _assistTargetSinceMs = getMSTime();
        BotEvent("Combat", "target", "assist").Bot(me).Str("what", "attack").Str("aided", "chain_gather")
            .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Str("reason", "chain_gather").Emit();
    }

    if (AssistHoldsForThreat(target, nullptr))
    {
        StrikeInstead(target);
        return;
    }

    if (me->GetVictim() != target)
    {
        if (me->IsMounted() || me->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(me);
        me->Attack(target, posture == CombatPosture::Melee && !StealthHoldsMelee(me, target));
        if (!me->IsInCombatWith(target))
            me->SetInCombatWith(target);
    }
    FaceForAction(me, target);
    // A melee member walks to the party's fight within the wait point's fight reach and takes its place there.
    if (posture == CombatPosture::Melee && (frees(target) || BotPullChainOrders::FightReach(me, target)))
        UpdateCombatPosture(target, ResolveInstanceTank(target));
    // A caster whose casts at the prison a cloud between the two refuses goes to where they land.
    else if (posture == CombatPosture::Ranged && frees(target) && !BotShelterOrders::HoldsMember(me))
        UpdateInterferenceClose(target);
}

namespace
{
    // The rank of an enemy the guide names (`BotInstanceController::FocusRank`), and of one the deaths of others enrage (`BotAI::IsRaging`).
    constexpr uint32 FOCUS_RANK = 4;
    constexpr uint32 RAGING_RANK = 3;

    /// Whether an enemy of \a rank is struck until it is dead.
    constexpr bool StruckToDeath(uint32 rank) { return rank == FOCUS_RANK || rank == RAGING_RANK; }

    /// Whether \a creature is struck before \a other of the same \a rank: the one with more health, so that alike enemies fall together; of two that are
    /// struck until they are dead the one with less.
    bool GoesBefore(uint32 rank, Unit const* creature, Unit const* other)
    {
        return StruckToDeath(rank) ? creature->GetHealth() < other->GetHealth() : creature->GetHealth() > other->GetHealth();
    }
}

uint32 BotAI::StrikeRank(Unit const* creature, Group const* group) const
{
    // The summoner the party strikes early goes first, as the controller's focus order has it (`BotPriorityEnemy::Summoners`).
    if (IsEarlySummoner(creature))
        return 5;
    if (BotInstanceController::FocusRank(creature->GetMapId(), creature->GetEntry()) >= 0)
        return FOCUS_RANK;
    if (IsRaging(creature))
        return RAGING_RANK;
    return BotGatherCapacity::TakesWholePool(creature, group) ? 2 : sBotRotationMgr->OverrunCaster(me, creature) ? 1 : 0;
}

Unit* BotAI::ChainFocusPick(std::function<bool(Unit*)> const& usable) const
{
    Group* const group = me->GetGroup();
    if (!group)
        return nullptr;
    // From the stand on the pack stacks on the tank: a creature in that stack (within a melee cleave's reach of the tank)
    // goes before one outside it, so the melee strike from the stack and their cleaves reach the pack.
    Position stack;
    bool const stacked = BotPullChainOrders::StackAnchor(me, stack);
    auto const outside = [&](Unit const* unit)
    {
        return stacked && unit->GetExactDist2d(stack) - unit->GetCombatReach() > ChainStackYards;
    };
    // A member without a target takes the creature its own marks are on before one of the same rank, and one whose damage is round its target the one
    // with the most others near it. For one that has a target `ChainHealthSwitch` weighs its marks.
    bool const fresh = _assistTarget.IsEmpty();
    std::vector<Unit const*> pack;
    if (fresh && BotTargetMarks::StrikesArea(uint32(me->GetPrimarySpecialization())))
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->GetMap() == me->GetMap())
                pack.insert(pack.end(), member->getAttackers().begin(), member->getAttackers().end());
    Unit* best = nullptr;
    bool bestOutside = false;
    uint32 bestRank = 0;
    std::pair<uint32, uint32> bestOwn;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member->GetMap() != me->GetMap())
            continue;
        for (Unit* const attacker : member->getAttackers())
        {
            if (!attacker)
                continue;
            bool const out = outside(attacker);
            uint32 const rank = StrikeRank(attacker, group);
            if (best && (out > bestOutside || (out == bestOutside && rank < bestRank)))
                continue;
            std::pair<uint32, uint32> const own = fresh ? std::pair(BotTargetMarks::On(me, attacker), BotTargetMarks::CleaveOf(attacker, pack)) : std::pair(0u, 0u);
            if (best && out == bestOutside && rank == bestRank && (own != bestOwn ? own < bestOwn : !GoesBefore(rank, attacker, best)))
                continue;
            if (!usable(attacker))
                continue;
            best = attacker;
            bestOutside = out;
            bestRank = rank;
            bestOwn = own;
        }
    }
    return best;
}

bool BotAI::ChainHealthSwitch(Unit const* target, Unit const* pick) const
{
    if (pick == target || getMSTimeDiff(_assistTargetSinceMs, getMSTime()) < ChainFocusHoldMs)
        return false;
    uint32 const targetRank = StrikeRank(target, me->GetGroup());
    if (uint32 const pickRank = StrikeRank(pick, me->GetGroup()); pickRank != targetRank)
        return pickRank > targetRank;
    // Its own marks on the target are worth more than the health the other one leads by.
    return !StruckToDeath(targetRank) && double(pick->GetHealth()) > double(target->GetHealth()) * ChainFocusHealthRatio
        && BotTargetMarks::On(me, target) <= BotTargetMarks::On(me, pick);
}

Player* BotAI::PackFocusTank() const
{
    Group const* const group = me->GetGroup();
    InstanceMap const* const instance = group && me->GetMap() ? me->GetMap()->ToInstanceMap() : nullptr;
    ChallengeModeRun const* const challenge = instance ? instance->GetChallengeModeRun() : nullptr;
    if (!challenge || challenge->GetState() != ChallengeModeRunState::Running || sBotLfgMgr->IsPartyTank(me)
        || sBotRotationMgr->IsPartyHealer(me))
        return nullptr;
    if (InstanceScript const* const script = me->GetInstanceScript(); script && script->IsEncounterInProgress())
        return nullptr;
    Player* tank = nullptr;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !sBotMgr->IsDrivenBot(member->GetGUID()))
            return nullptr;
        if (!tank && member->IsAlive() && member->GetMap() == me->GetMap() && sBotLfgMgr->IsPartyTank(member))
            tank = member;
    }
    return tank;
}

Unit* BotAI::PackFocusPick(Player const* tank, std::function<bool(Unit*)> const& usable) const
{
    Unit* best = nullptr;
    uint32 bestRank = 0;
    uint32 bestMarks = 0;
    bool const fresh = _assistTarget.IsEmpty();
    for (GroupReference const& reference : me->GetGroup()->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || member->GetMap() != me->GetMap())
            continue;
        for (Unit* const attacker : member->getAttackers())
        {
            if (!attacker || attacker->GetExactDist2d(tank) - attacker->GetCombatReach() > ChainStackYards)
                continue;
            uint32 const rank = StrikeRank(attacker, me->GetGroup());
            if (best && rank < bestRank)
                continue;
            uint32 const marks = fresh ? BotTargetMarks::On(me, attacker) : 0;
            if (best && rank == bestRank && (marks != bestMarks ? marks < bestMarks : !GoesBefore(rank, attacker, best)))
                continue;
            if (!usable(attacker))
                continue;
            best = attacker;
            bestRank = rank;
            bestMarks = marks;
        }
    }
    return best;
}

Unit* BotAI::ChainStackSwitch(Unit* target, std::function<bool(Unit*)> const& usable) const
{
    Position stack;
    if (!target || !BotPullChainOrders::StackAnchor(me, stack)
        || target->GetExactDist2d(stack) - target->GetCombatReach() <= ChainStackLeaveYards)
        return nullptr;
    Unit* const pick = ChainFocusPick(usable);
    if (!pick || pick == target || pick->GetExactDist2d(stack) - pick->GetCombatReach() > ChainStackYards)
        return nullptr;
    return pick;
}

void BotAI::RefreshCarriedTarget(Player* anchor)
{
    if (!me->IsAlive() || !sBotConfig->Assist.Enabled || !me->GetGroup() || !HasPartyMate())
        return;

    Unit* target = _assistTarget.IsEmpty() ? nullptr : ObjectAccessor::GetUnit(*me, _assistTarget);
    bool const stale = !target || !target->IsAlive() || !IsAssistTargetInReach(target) || !KeepsAssistTarget(target)
        || CarriesNoDamageMark(target);
    Unit* const ordered = TakenOrderTarget();
    if (!stale && (!ordered || ordered == target))
        return;

    AssistPick const pick = ResolvePartyAssistTarget(anchor, stale ? nullptr : target);
    if (!pick.Target || pick.Target == target || !BotWakeGate::OpenAllowed(me, pick.Target, "assist"))
        return;
    if (target)
        StopPartyAssist(stale ? (!target->IsAlive() ? "it died" : "it left the fight while the bot holds a carried area")
            : Trinity::StringFormat("it switches to '{}' (entry {})", pick.Target->GetName(), pick.Target->GetEntry()).c_str());
    else
        StopPartyAssist("it is gone from the map");
    _assistTarget = pick.Target->GetGUID();
    _assistTargetSinceMs = getMSTime();
    BotEvent("Combat", "target", "assist").Bot(me).Str("what", "attack").Str("aided", pick.Aided ? pick.Aided->GetName() : std::string())
        .Str("target", pick.Target->GetName()).UInt("entry", pick.Target->GetEntry()).Str("reason", pick.Reason)
        .Bool("carried_spot", true).Emit();
    if (me->GetVictim() != pick.Target)
    {
        me->Attack(pick.Target, !StealthHoldsMelee(me, pick.Target));
        if (!me->IsInCombatWith(pick.Target))
            me->SetInCombatWith(pick.Target);
    }
    FaceForAction(me, pick.Target);
}

bool BotAI::TakesOrdered(Unit* target)
{
    bool const fought = IsPartyFighting(target);
    return BotAssistRules::TakesOrdered(fought, !fought && BotWakeGate::OpenAllowed(me, target, "assist"));
}

Unit* BotAI::TakenOrderTarget()
{
    if (!_targetOrder.Accepted || IsSetAside(_targetOrder.Target) || BotOrder::TargetRole(_targetOrder.Role) == BotOrder::TargetRole::Hold)
        return nullptr;
    Unit* const ordered = ObjectAccessor::GetUnit(*me, _targetOrder.Target);
    return ordered && TakesOrdered(ordered) ? ordered : nullptr;
}

bool BotAI::KeepsAssistTarget(Unit* target)
{
    BotAssistRules::HeldView view;
    view.Fought = IsPartyFighting(target);
    if (!view.Fought)
    {
        view.Ordered = _targetOrder.Accepted && _targetOrder.Target == target->GetGUID()
            && BotOrder::TargetRole(_targetOrder.Role) != BotOrder::TargetRole::Hold;
        view.MayOpen = view.Ordered && BotWakeGate::OpenAllowed(me, target, "assist");
        view.Tank = sBotLfgMgr->IsPartyTank(me);
        if (view.Tank)
        {
            std::vector<Unit*> const enemies = PartyFightEnemies(me);
            view.Threatened = std::find(enemies.begin(), enemies.end(), target) != enemies.end();
        }
    }
    return BotAssistRules::KeepsTarget(view);
}

bool BotAI::IsSetAside(ObjectGuid target) const
{
    if (!_setAsideMs || target != _setAsideTarget)
        return false;
    uint32 const sinceMs = getMSTimeDiff(_setAsideMs, getMSTime());
    return sinceMs < BotAssistRules::SUMMONER_ASIDE_MS
        || (sinceMs < BotAssistRules::SET_ASIDE_MS && sinceMs < BotAssistRules::AsideMs(IsEarlySummoner(ObjectAccessor::GetCreature(*me, target))));
}

uint32 BotAI::OrderOutMs(bool out)
{
    uint32 const now = getMSTime();
    if (!out)
        _orderOutMs = 0;
    else if (!_orderOutMs || getMSTimeDiff(_orderOutSeenMs, now) > BotAssistRules::ORDER_KEEP_MS)
        _orderOutMs = now ? now : 1;
    _orderOutSeenMs = now;
    return out ? getMSTimeDiff(_orderOutMs, now) : 0;
}

bool BotAI::WaitsForOrdered(Unit const* target)
{
    bool const ordered = _targetOrder.Accepted && _targetOrder.Target == target->GetGUID()
        && BotOrder::TargetRole(_targetOrder.Role) == BotOrder::TargetRole::Focus;
    if (!ordered || sBotLfgMgr->IsPartyTank(me) || InBossEncounter(me, target))
        return false;
    return BotAssistRules::KeepsOrder(true, true, false, false, OrderOutMs(true));
}

bool BotAI::SetAsideTarget(Unit* target, char const* why)
{
    Group* const group = me->GetGroup();
    if (!target || !group)
        return false;
    CombatPosture const posture = ResolveCombatPosture(me);
    float const reach = PostureReach(me, posture);
    Unit* other = nullptr;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const member = reference.GetSource(); member && member->GetMap() == me->GetMap())
            for (Unit* const attacker : member->getAttackers())
                if (attacker != target && (!other || attacker->GetHealth() > other->GetHealth())
                    && (posture == CombatPosture::Melee ? me->IsWithinMeleeRange(attacker) : me->GetDistance(attacker) <= reach)
                    && IsAssistTargetInReach(attacker) && !CarriesNoDamageMark(attacker) && me->IsWithinLOSInMap(attacker)
                    && BotWakeGate::OpenAllowed(me, attacker, "assist"))
                    other = attacker;
    if (!BotAssistRules::SetsAside(sBotLfgMgr->IsPartyTank(me), InBossEncounter(me, target), other != nullptr))
        return false;
    uint32 const now = getMSTime();
    _setAsideTarget = target->GetGUID();
    _setAsideMs = now ? now : 1;
    BotEvent("Combat", "target", "set_aside").Bot(me).Str("why", why).Str("target", target->GetName()).UInt("entry", target->GetEntry())
        .Real("target_yd", me->GetExactDist2d(target)).Str("other", other->GetName()).UInt("other_entry", other->GetEntry()).Emit();
    StopPartyAssist(Trinity::StringFormat("it cannot be struck now ({}); '{}' (entry {}) is in reach", why, other->GetName(), other->GetEntry()).c_str());
    _assistTarget = other->GetGUID();
    _assistTargetSinceMs = now;
    BotEvent("Combat", "target", "assist").Bot(me).Str("what", "attack").Str("aided", "set_aside").Str("target", other->GetName())
        .UInt("entry", other->GetEntry()).Str("reason", why).Emit();
    return true;
}

void BotAI::NotePrisonPick(Creature const* prison, char const* pick)
{
    if (_prisonPick.first == prison->GetGUID() && _prisonPick.second == pick)
        return;
    _prisonPick = { prison->GetGUID(), pick };
    BotEvent("Combat", "target", "prison_pick").Bot(me).Str("pick", pick).UInt("prison_guid", prison->GetGUID().GetCounter())
        .UInt("entry", prison->GetEntry()).Real("yd", me->GetDistance(prison)).Bool("melee", me->IsWithinMeleeRange(prison))
        .Bool("los", me->IsWithinLOSInMap(prison)).UInt("health", prison->GetHealth()).Emit();
}

bool BotAI::StrikeFromHeldSpot(Player* anchor, bool reachOnly, Unit const* passOver)
{
    Group* const group = me->GetGroup();
    if (!me->IsAlive() || !me->IsInCombat() || !sBotConfig->Assist.Enabled || !group || !HasPartyMate())
        return false;
    // The tank keeps the enemy it holds; with none left it picks as on a carried spot.
    if (sBotLfgMgr->IsPartyTank(me))
    {
        if (!me->GetVictim() || !me->GetVictim()->IsAlive())
            RefreshCarriedTarget(anchor);
        return false;
    }

    CombatPosture const posture = ResolveCombatPosture(me);
    float const reach = PostureReach(me, posture);
    std::vector<Unit*> enemies;
    std::vector<BotAssistRules::HeldSpotView> views;
    // A member its prison keeps in a strike breaks it, or the other member's prison the controller sends it to: neither attacks anyone.
    Creature* const prison = _hazardAvoidActive ? OwnPrison() : nullptr;
    Creature const* const orderedUnit = prison && _targetOrder.Accepted ? ObjectAccessor::GetCreature(*me, _targetOrder.Target) : nullptr;
    bool const breaksOwn = prison && !(orderedUnit && orderedUnit->GetEntry() == prison->GetEntry() && orderedUnit->IsAlive()
        && (posture == CombatPosture::Melee ? me->IsWithinMeleeRange(orderedUnit) : me->GetDistance(orderedUnit) <= reach));
    // While the gather is drawn the same creatures are left to the puller here as from the wait point (`UpdateChainGatherAssist`).
    bool const drawing = BotPullChainOrders::PullGatherPhase(me) == 1 && !BotPullChainOrders::IsTagger(me);
    bool const healer = drawing && sBotRotationMgr->IsPartyHealer(me);
    auto const leftToPuller = [&](Unit* unit)
    {
        Player* const attacked = drawing && unit->GetVictim() ? unit->GetVictim()->ToPlayer() : nullptr;
        if (!attacked || !sBotLfgMgr->IsPartyTank(attacked))
            return false;
        float const threat = unit->CanHaveThreatList() ? unit->GetThreatManager().GetThreat(attacked) : 0.0f;
        return !BotStandOpener::StrikesWhileDrawn(healer, true, 100.0f * threat / float(std::max<uint64>(unit->GetMaxHealth(), 1)));
    };
    std::vector<uint32> ahead;
    if (BotControllerRef const controller = BotControllerRef::OfObject(me))
        ahead = controller->TargetLane().StrikesAhead(me->GetGUID());
    Creature const* const priority = PartyPriorityEnemy();
    auto const strikesBefore = [&](Unit const* unit) -> uint32
    {
        return IsRaging(unit) ? uint32(ahead.size()) + 1 : uint32(ahead.end() - std::find(ahead.begin(), ahead.end(), unit->GetEntry()));
    };
    auto const consider = [&](Unit* unit)
    {
        if (!unit || unit == passOver || BotAssistRules::EscapePassesOver(_hazardAvoidActive, unit->GetGUID() == _hazardSource, unit->GetGUID() == _assistTarget))
            return;
        if (std::find(enemies.begin(), enemies.end(), unit) != enemies.end())
            return;
        char const* const refused = !IsAssistTargetInReach(unit) ? "not_in_reach" : !IsPartyFighting(unit) ? "not_fighting"
            : CarriesNoDamageMark(unit) ? "mark" : _targetOrder.Accepted && BotOrder::TargetRole(_targetOrder.Role) == BotOrder::TargetRole::Hold
                && _targetOrder.Target == unit->GetGUID() ? "hold_order" : unit != prison && leftToPuller(unit) ? "drawn_unstruck" : nullptr;
        if (refused)
        {
            if (unit == prison)
                NotePrisonPick(prison, refused);
            return;
        }
        enemies.push_back(unit);
        views.push_back({ (posture == CombatPosture::Melee ? me->IsWithinMeleeRange(unit) : me->GetDistance(unit) <= reach) && me->IsWithinLOSInMap(unit),
            _targetOrder.Accepted && _targetOrder.Target == unit->GetGUID(),
            unit == priority || IsEarlySummoner(unit) || BotInstanceController::FocusRank(unit->GetMapId(), unit->GetEntry()) >= 0,
            _assistTarget == unit->GetGUID(), strikesBefore(unit), breaksOwn && unit == prison, unit->GetHealth(),
            IsRaging(unit) ? BotTargetMarks::BEFORE_ALL : BotTargetMarks::On(me, unit) });
    };
    consider(prison);
    if (_targetOrder.Accepted)
        consider(ObjectAccessor::GetUnit(*me, _targetOrder.Target));
    if (!_assistTarget.IsEmpty())
        consider(ObjectAccessor::GetUnit(*me, _assistTarget));
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const member = reference.GetSource(); member && member->GetMap() == me->GetMap())
            for (Unit* const attacker : member->getAttackers())
                consider(attacker);

    int32 const index = BotAssistRules::HeldSpotPick(views);
    // The controller's order decides the target; the held spot takes over only once the member stays out of that one's reach.
    if (index >= 0)
    {
        auto const kept = std::ranges::find_if(views, [](BotAssistRules::HeldSpotView const& view) { return view.Ordered && view.Held; });
        bool const out = kept != views.end() && !kept->InReach && BotOrder::TargetRole(_targetOrder.Role) == BotOrder::TargetRole::Focus;
        if (BotAssistRules::KeepsOrder(true, kept != views.end(), !out, views[index].InReach && views[index].Frees, OrderOutMs(out)))
            return false;
    }
    if (index < 0 || (reachOnly && !views[index].InReach))
    {
        if (prison && std::find(enemies.begin(), enemies.end(), prison) != enemies.end())
            NotePrisonPick(prison, "out_of_strike");
        return false;
    }
    Unit* const target = enemies[index];
    if (!BotWakeGate::OpenAllowed(me, target, "assist"))
    {
        if (prison)
            NotePrisonPick(prison, "not_open");
        return false;
    }
    if (AssistHoldsForThreat(target, anchor))
    {
        if (prison)
            NotePrisonPick(prison, "threat_hold");
        return StrikeInstead(target);
    }
    if (prison)
        NotePrisonPick(prison, target == prison ? "own" : "other");
    if (_assistTarget != target->GetGUID())
    {
        StopPartyAssist(Trinity::StringFormat("'{}' (entry {}) is in reach of the held spot", target->GetName(), target->GetEntry()).c_str());
        _assistTarget = target->GetGUID();
        _assistTargetSinceMs = getMSTime();
        BotEvent("Combat", "target", "assist").Bot(me).Str("what", "attack").Str("aided", "held_spot")
            .Str("target", target->GetName()).UInt("entry", target->GetEntry()).Str("reason", "held_spot")
            .Bool("in_reach", views[index].InReach).Bool("ordered", views[index].Ordered).UInt("marks", views[index].Marks).Emit();
    }
    if (me->GetVictim() != target)
    {
        me->Attack(target, posture == CombatPosture::Melee && !StealthHoldsMelee(me, target));
        if (!me->IsInCombatWith(target))
            me->SetInCombatWith(target);
    }
    if (!me->isMoving())
        FaceForAction(me, target);
    return true;
}

bool BotAI::AssistEngageTarget(Unit* target, Player* anchor)
{
    // The party tank holding a pack takes the attacker that lets it face the most of the pack (a player dodges, parries
    // and blocks nothing from behind).
    target = TankPackTarget(target);

    // The ceiling sits on top of the three-target rule -
    // the enemy stays picked (the assist must not re-decide it every tick), the
    // bot just does not swing at it while it is over the line. `false` here means
    // "the assist is not chasing anything right now": the caller re-issues the
    // follow, which is both the posture that cannot pull and the one that keeps
    // the follower with the party instead of parked in the mob's face.
    // Only the tank opens. A non-tank in a dungeon run with its tank alive does not attack a creature that
    // is not already fighting the party (the tank's pull target walked to, a Skull mark on an idle mob): it waits,
    // following, for the tank's opener.
    if (!BotWakeGate::OpenAllowed(me, target, "assist"))
    {
        // An ordered creature no member fights and none may open is not waited for while another one is in reach.
        if (!IsPartyFighting(target) && SetAsideTarget(target, "not_open"))
            return AssistEngageTarget(ObjectAccessor::GetUnit(*me, _assistTarget), anchor);
        StopAssistAttack();
        return false;
    }

    if (AssistHoldsForThreat(target, anchor))
        return StrikeInstead(target);

    if (me->GetVictim() != target)
    {
        // A mounted player cannot start an attack at all: `Unit::Attack` refuses
        // while `IsMounted()` ("player cannot attack in mount state") and the
        // travel layer keeps a bot mounted out of combat - the same gate the cast
        // and quest-attack paths put before their own call. The
        // mount executor only mounts out of combat, so the bot re-mounts for
        // travelling on its own.
        if (me->IsMounted() || me->HasAuraType(SPELL_AURA_MOUNTED))
        {
            BotTravelMgr::Dismount(me);
            BotEvent("Combat", "target", "assist").Bot(me).Str("what", "dismounted").Str("target", target->GetName())
                .UInt("entry", target->GetEntry()).Emit();
        }

        me->Attack(target, !StealthHoldsMelee(me, target));

        // A player's `Attack` alone does not put it in combat with its victim -
        // only the victim's own retaliation or the first damage does - and the
        // rotation's steps are gated on combat. A follower that merely
        // auto-attacks would close in silently, cast nothing on the way, and (if
        // the chase ever stops outside melee) never fight at all; live, the four
        // assisting bots held `victim Deviate Ravager` with `inCombat 0`, dealt
        // no damage and cast nothing. Joining the party's fight is exactly what
        // the assist means, so the bot enters combat with the enemy it was told
        // to help kill.
        if (!me->IsInCombatWith(target))
            me->SetInCombatWith(target);
    }

    // Auto-attack only swings inside a 120-degree frontal arc, and MoveChase
    // only turns the bot while it is moving, so keep facing the target.
    FaceForAction(me, target);

    // Where it stands is the role's business. Until this, every
    // assisting member - the tank, a mage, the healer - was closed to the same
    // melee range of the victim, so the tank had no posture of its own to keep and
    // a ranged member stood in the front arc.
    UpdateCombatPosture(target, anchor);

    return true;
}

bool BotAI::UpdatePartyAssistOpenWorld()
{
    if (!me->IsAlive())
    {
        StopPartyAssist("the bot is dead");
        return false;
    }

    Group* const group = me->GetGroup();
    if (!group || !HasPartyMate())
    {
        StopPartyAssist("the bot has no party mate on its map");
        return false;
    }

    // The one target: the victim of the real player this bot follows (per-bot
    // anchor). An all-bot outdoor group is inert: `IsRealPlayer` refuses every
    // bot session, so a bot never assists another bot out here.
    Player* const anchor = ResolveFollowTarget();
    if (!anchor || !IsRealPlayer(anchor))
    {
        StopPartyAssist("it follows no real player");
        return false;
    }

    Unit* const wanted = anchor->GetVictim();
    if (!IsAssistTargetInReach(wanted))
    {
        StopPartyAssist("the followed player has no victim in reach");
        return false;
    }

    if (_assistTarget != wanted->GetGUID())
    {
        StopPartyAssist("the followed player changed victim");
        _assistTarget = wanted->GetGUID();
        _assistTargetSinceMs = getMSTime();
        BotEvent("Combat", "target", "assist").Bot(me).Str("what", "attack").Str("aided", anchor->GetName())
            .Str("target", wanted->GetName()).UInt("entry", wanted->GetEntry()).Str("reason", "the followed player's victim").Emit();
    }

    return AssistEngageTarget(wanted, anchor);
}

void BotAI::UpdateQuestingAssist(bool enabled)
{
    static constexpr uint32 BOT_QUEST_ASSIST_CAP_MS = 60000;
    uint32 const now = getMSTime();

    if (_questAssistStartMs)
    {
        bool release = !enabled || !me->IsAlive() || sBotQuestMgr->RouteInTransit(me);
        char const* reason = release ? "disabled, dead or the route is in transit" : "";
        bool capped = false;
        if (!release && now - _questAssistStartMs >= BOT_QUEST_ASSIST_CAP_MS)
        {
            release = true;
            capped = true;
            reason = "60 s cap";
        }
        if (!release)
        {
            Player* const anchor = ResolveFollowTarget();
            // `false` also means "holding the swing" (wait-for-attack / threat ceiling): the enemy is
            // still picked then, and the hold stays; only a dropped pick ends it.
            release = !anchor || (!UpdatePartyAssistOpenWorld() && _assistTarget.IsEmpty());
            if (release)
                reason = "the followed player's fight ended (no victim, victim dead or out of reach)";
        }

        if (!release)
            return;

        if (capped)
        {
            _questAssistCapped = _questAssistVictim;
            BotEvent("Combat", "target", "assist").Bot(me).Str("what", "quest_cap_expired").UInt("cap_s", BOT_QUEST_ASSIST_CAP_MS / 1000).Emit();
        }
        BotEvent("Combat", "target", "assist").Bot(me).Str("what", "quest_ends").UInt("ms", now - _questAssistStartMs).Str("reason", reason).Emit();
        StopPartyAssist("the questing assist ended");
        sBotQuestMgr->ReleaseRoute(me, now);
        _questAssistStartMs = 0;
        _questAssistVictim.Clear();
        return;
    }

    if (!enabled || !me->IsAlive())
        return;

    Group* const group = me->GetGroup();
    if (!group || !HasPartyMate())
        return;

    Player* const anchor = ResolveFollowTarget();
    if (!anchor || !IsRealPlayer(anchor) || anchor->GetMap() != me->GetMap())
        return;

    Unit* const wanted = anchor->GetVictim();
    if (!wanted)
    {
        // The fight is over: the next victim is a new fight, so the cap memory ends with it.
        _questAssistCapped.Clear();
        return;
    }
    if (!IsAssistTargetInReach(wanted) || wanted->GetGUID() == _questAssistCapped)
        return;

    // The carve-out: the route's own target (or a retreat / hold-off), a trip in transit, a
    // cast in flight, or any fight of its own other than the one being helped is never overridden.
    if (sBotQuestMgr->HoldsRouteTarget(me) || sBotQuestMgr->RouteInTransit(me)
        || me->HasUnitState(UNIT_STATE_CASTING) || (me->GetVictim() && me->GetVictim() != wanted))
        return;

    sBotQuestMgr->HoldRoute(me, now);
    if (!sBotQuestMgr->IsRouteHeld(me))
        return;     // no route state yet: nothing to yield

    _questAssistStartMs = now ? now : 1;
    _questAssistVictim = wanted->GetGUID();
    if (!UpdatePartyAssistOpenWorld() && _assistTarget.IsEmpty())
    {
        StopPartyAssist("the questing assist could not engage");
        sBotQuestMgr->ReleaseRoute(me, now);
        _questAssistStartMs = 0;
        _questAssistVictim.Clear();
    }
}
