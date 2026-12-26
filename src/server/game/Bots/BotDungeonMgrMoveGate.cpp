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

#include "BotAssistRules.h"
#include "BotCrossOrders.h"
#include "BotPatrolOrders.h"
#include "BotPullApproachOrders.h"
#include "BotPullChainOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotWayRules.h"
#include "BotAreaReach.h"
#include "BotStrikeAreas.h"
#include "BotWayOrders.h"
#include "BotStandOpener.h"
#include "DatabaseEnv.h"
#include "InstanceScript.h"
#include "ThreatManager.h"

namespace
{
    constexpr uint32 BOT_DUNGEON_MOVE_REFUSED_RELOG_MS = 3000;
    // How far from a chained pull's stop point a creature fighting the party may be for a waiting member to damage it
    // (a 40 yd spell from a member up to 6 yd off), and for its pet to run to it.
    constexpr float BOT_DUNGEON_CHAIN_ASSIST_YD = 34.0f;
    constexpr float BOT_DUNGEON_CHAIN_PET_YD = 10.0f;
    // How close the puller stands to a boon's spawn before a member uses it.
    constexpr float BOT_DUNGEON_BOON_ARRIVE_YARDS = 8.0f;

// A spell that is never prepared: it loads the spell's scripts and runs their area target filter on a candidate list.
class BotAreaSelectProbe : public Spell
{
public:
    BotAreaSelectProbe(Unit* caster, SpellInfo const* info, Unit* explicitTarget) : Spell(caster, info, TRIGGERED_FULL_MASK)
    {
        SpellCastTargets targets;
        if (explicitTarget)
            targets.SetUnitTarget(explicitTarget);
        InitExplicitTargets(targets);
        LoadScripts();
    }

    bool Keeps(Unit* candidate, SpellEffIndex effIndex, SpellImplicitTargetInfo const& target)
    {
        std::list<WorldObject*> list{ candidate };
        CallScriptObjectAreaTargetSelectHandlers(list, effIndex, target);
        return !list.empty();
    }
};
}


bool BotDungeonMgr::TankMoveAllowed(Player* tank, float x, float y, float z, char const* what)
{
    if (!tank)
        return true;

    BotRunRef const entry = BotRunRef::OfBot(tank->GetGUID());
    if (!entry.Member())
        return true;
    if (!entry || entry->Tank != tank->GetGUID() || entry->MapId != tank->GetMapId())
        return true;

    return MemberMoveAllowed(tank, x, y, z, what);
}

bool BotDungeonMgr::InRunOnMap(Player const* bot) const
{
    if (!bot || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    return entry && entry->MapId == bot->GetMapId();
}

Creature* BotDungeonMgr::FollowNextTarget(Player* member) const
{
    if (!member || !member->GetMap() || !member->GetMap()->IsDungeon())
        return nullptr;
    BotRunRef const entry = BotRunRef::OfBot(member->GetGUID());
    if (!entry.Member())
        return nullptr;
    if (!entry || entry->MapId != member->GetMapId() || entry->Pack.empty())
        return nullptr;
    Creature* const head = ObjectAccessor::GetCreature(*member, entry->Pack.front());
    return head && head->IsAlive() && !head->IsInCombat() ? head : nullptr;
}

bool BotDungeonMgr::MemberMoveAllowed(Player* bot, float x, float y, float z, char const* kind, float extraYd, bool log)
{
    if (!bot || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return true;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry.Member())
        return true;
    if (!entry || entry->MapId != bot->GetMapId())
        return true;

    Run& run = *entry;
    Creature* nearest = nullptr;
    float margin = 0.0f;
    if (ClearOfUnengaged(bot, run, x, y, z, nearest, margin, extraYd))
        return true;
    if (!log)
        return false;

    uint32 const now = getMSTime();
    std::pair<uint32, uint32>& throttle = run.Gates.MoveRefusedBy[bot->GetGUID()];
    ++throttle.second;
    // The tank's own rows keep the run-wide clock they always had; every other member has its own.
    bool const isTank = run.Tank == bot->GetGUID();
    uint32& lastMs = isTank ? run.Gates.MoveRefusedLogMs : throttle.first;
    if (lastMs && getMSTimeDiff(lastMs, now) < BOT_DUNGEON_MOVE_REFUSED_RELOG_MS)
        return false;
    lastMs = now ? now : 1;

    BotEvent row = RunRow("pull", "move_refused", bot, run.Group, run.InstanceId);
    row.Str("what", kind).Str("kind", kind).Str("role", MemberRole(bot)).UInt("refused", throttle.second)
        .UInt("pull_n", run.Pulls).Real("dest_x", x).Real("dest_y", y).Real("dest_z", z).Real("extra_yd", extraYd)
        .Real("from_yd", bot->GetExactDist(x, y, z));
    throttle.second = 0;
    if (nearest)
        row.UInt("nearest_entry", nearest->GetEntry()).Str("nearest_name", nearest->GetName())
            .UInt("nearest_spawn", uint32(nearest->GetSpawnId())).Real("nearest_yd", nearest->GetExactDist2d(x, y))
            .Real("nearest_aggro_yd", nearest->GetAttackDistance(bot)).Real("margin_yd", margin);
    row.Emit();
    return false;
}

bool BotDungeonMgr::MemberSpotClear(Player* bot, float x, float y, float z, Creature*& outNearest, float& outMargin)
{
    outNearest = nullptr;
    outMargin = std::numeric_limits<float>::max();
    if (!bot || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return true;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry.Member())
        return true;
    if (!entry || entry->MapId != bot->GetMapId())
        return true;
    return ClearOfUnengaged(bot, *entry, x, y, z, outNearest, outMargin);
}

bool BotDungeonMgr::MeleeSpotOpen(Player* bot, Unit const* target)
{
    constexpr uint32 Places = 12;
    float const reach = std::max(0.5f, target->GetCombatReach() + bot->GetCombatReach() * 0.5f);
    for (uint32 i = 0; i < Places; ++i)
    {
        float const angle = target->GetOrientation() + 2.0f * float(M_PI) * float(i) / float(Places);
        Creature* nearest = nullptr;
        float margin = 0.0f;
        if (MemberSpotClear(bot, target->GetPositionX() + std::cos(angle) * reach, target->GetPositionY() + std::sin(angle) * reach,
            target->GetPositionZ(), nearest, margin))
            return true;
    }
    return false;
}

Creature* BotDungeonMgr::PathEntersUnengagedBoss(Player* bot, std::vector<G3D::Vector3> const& points, float& outX, float& outY,
    float& outZ, float& outMargin, Unit const* target)
{
    if (!bot || !InRunOnMap(bot))
    {
        outMargin = std::numeric_limits<float>::max();
        return nullptr;
    }
    return WalkEntersUnengagedBoss(bot, points, outX, outY, outZ, outMargin, target);
}

Creature* BotDungeonMgr::WalkEntersUnengagedBoss(Unit* mover, std::vector<G3D::Vector3> const& points, float& outX, float& outY,
    float& outZ, float& outMargin, Unit const* target) const
{
    outMargin = std::numeric_limits<float>::max();
    if (!mover || !mover->GetMap() || !mover->GetMap()->IsDungeon())
        return nullptr;
    Player* const owner = mover->GetCharmerOrOwnerPlayerOrPlayerItself();
    if (!owner)
        return nullptr;

    struct BossCheck
    {
        Player* Bot;
        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            return creature && creature->IsAlive() && !creature->IsInCombat() && IsEncounterBoss(creature)
                && Bot->IsValidAttackTarget(creature);
        }
    } check{ owner };
    std::vector<Unit*> bosses;
    Trinity::UnitListSearcher searcher(mover->GetPhaseShift(), bosses, check);
    Cell::VisitAllObjects(mover->GetPositionX(), mover->GetPositionY(), mover->GetMap(), searcher, BOT_DUNGEON_BOSS_PULL_TRASH_RANGE);
    if (bosses.empty())
        return nullptr;

    // The walk is sampled every 2 yd from the mover's own position to the walk's end.
    G3D::Vector3 a(mover->GetPositionX(), mover->GetPositionY(), mover->GetPositionZ());
    auto const marginAt = [&](Creature* boss, G3D::Vector3 const& p)
    {
        return std::fabs(boss->GetPositionZ() - p.z) > BOT_DUNGEON_BOSS_PULL_TRASH_HEIGHT ? std::numeric_limits<float>::max()
            : boss->GetExactDist2d(p.x, p.y) - (AggroRadius(boss, mover) + BOT_DUNGEON_CLEAR_SPOT_MARGIN);
    };
    std::vector<G3D::Vector3> walk{ a };
    walk.insert(walk.end(), points.begin(), points.end());
    for (size_t i = 0; i < walk.size(); ++i)
    {
        G3D::Vector3 const from = i ? walk[i - 1] : walk[0];
        G3D::Vector3 const& to = walk[i];
        uint32 const steps = i ? std::max<uint32>(1u, uint32((to - from).length() / 2.0f)) : 1u;
        for (uint32 k = 1; k <= steps; ++k)
        {
            G3D::Vector3 const p = from + (to - from) * (float(k) / float(steps));
            for (Unit* unit : bosses)
            {
                Creature* const boss = unit->ToCreature();
                if (boss == target)
                    continue;
                float const margin = marginAt(boss, p);
                if (BotWayRules::EntersNotice(marginAt(boss, a), margin, BOT_DUNGEON_CLEAR_SPOT_MARGIN))
                {
                    outX = p.x;
                    outY = p.y;
                    outZ = p.z;
                    outMargin = margin;
                    return boss;
                }
            }
        }
    }
    return nullptr;
}

bool BotDungeonMgr::PetMoveAllowed(Unit* pet, Unit* target)
{
    if (!pet || !target || !pet->IsInWorld() || !pet->GetMap() || !pet->GetMap()->IsDungeon())
        return true;
    Player* const owner = pet->GetCharmerOrOwnerPlayerOrPlayerItself();
    if (!owner || owner == pet || !owner->GetSession() || !owner->GetSession()->IsBotSession() || !InRunOnMap(owner))
        return true;
    BotRunRef const entry = BotRunRef::OfBot(owner->GetGUID());
    if (!entry.Member() || !entry)
        return true;
    Run& run = *entry;
    if (BotPullApproachOrders::PetStays(run, owner))
        return false;

    char const* why = nullptr;
    Creature* boss = nullptr;
    float x = target->GetPositionX(), y = target->GetPositionY(), z = target->GetPositionZ(), margin = 0.0f;
    Creature* const creature = target->ToCreature();
    // An encounter boss not fighting the party is the tank's to open: a pet or guardian does not attack it.
    if (creature && creature->IsAlive() && !creature->IsInCombat() && IsEncounterBoss(creature))
    {
        why = "boss_target";
        boss = creature;
    }
    else
    {
        // The pet's walk to its target (its spline, else the straight line) does not enter an un-engaged boss's aggro radius.
        std::vector<G3D::Vector3> points;
        if (pet->movespline->Initialized() && !pet->movespline->Finalized())
            points.assign(pet->movespline->GetPathPoints().begin(), pet->movespline->GetPathPoints().end());
        points.emplace_back(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        if ((boss = WalkEntersUnengagedBoss(pet, points, x, y, z, margin, target)))
            why = "boss_radius";
        else
        {
            // The pet fights from melee reach round the target, on any side: the target's point counts with that ring.
            float const ring = target->GetCombatReach() + pet->GetCombatReach();
            struct BossCheck
            {
                Player* Bot;
                bool operator()(Unit* unit) const
                {
                    Creature* const c = unit ? unit->ToCreature() : nullptr;
                    return c && c->IsAlive() && !c->IsInCombat() && IsEncounterBoss(c) && Bot->IsValidAttackTarget(c);
                }
            } check{ owner };
            std::vector<Unit*> bosses;
            Trinity::UnitListSearcher searcher(pet->GetPhaseShift(), bosses, check);
            Cell::VisitAllObjects(target->GetPositionX(), target->GetPositionY(), pet->GetMap(), searcher, BOT_DUNGEON_BOSS_PULL_TRASH_RANGE);
            for (Unit* unit : bosses)
            {
                Creature* const b = unit->ToCreature();
                if (b == target || std::fabs(b->GetPositionZ() - target->GetPositionZ()) > BOT_DUNGEON_BOSS_PULL_TRASH_HEIGHT)
                    continue;
                float const m = b->GetExactDist2d(target) - (AggroRadius(b, pet) + BOT_DUNGEON_CLEAR_SPOT_MARGIN + ring);
                if (m < 0.0f)
                {
                    boss = b;
                    margin = m;
                    why = "boss_radius_melee";
                    break;
                }
            }
        }
    }
    // Nor does it walk to a fight past a creature nobody has pulled.
    if (!why && target->IsInCombat() && BotWayOrders::SummonWakes(pet, target))
        return false;
    if (!why)
        return true;

    uint32 const now = getMSTime();
    std::pair<uint32, uint32>& throttle = run.Gates.PetRefusedBy[pet->GetGUID()];
    ++throttle.second;
    if (!throttle.first || getMSTimeDiff(throttle.first, now) >= BOT_DUNGEON_MOVE_REFUSED_RELOG_MS)
    {
        throttle.first = now ? now : 1;
        RunRow("pull", "pet_refused", owner, run.Group, run.InstanceId).Str("why", why).Str("pet", pet->GetName())
            .UInt("pet_entry", pet->GetEntry()).Str("target", target->GetName()).UInt("entry", target->GetEntry())
            .Str("boss", boss->GetName()).UInt("boss_entry", boss->GetEntry()).Real("margin_yd", margin)
            .Real("x", x).Real("y", y).Real("z", z).Real("boss_yd", boss->GetExactDist2d(pet)).UInt("refused", throttle.second).Emit();
        throttle.second = 0;
    }
    return false;
}

bool BotDungeonMgr::AnswersFight(Creature const* creature)
{
    return BotAssistRules::AnswersFight(creature->CanHaveThreatList(), creature->IsEngaged());
}

bool BotDungeonMgr::FightsParty(Unit const* target, Group const* group)
{
    if (!target || !group)
        return false;

    auto const partyUnit = [group](Unit const* unit)
    {
        Player const* const player = unit ? unit->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
        return player && player->GetGroup() == group;
    };

    // The direct tests, shared by the target and (one level) its summoner.
    auto const direct = [&](Unit const* unit)
    {
        if (partyUnit(unit->GetVictim()))
            return true;

        if (ThreatManager::CanHaveThreatList(unit))
            for (ThreatReference const* ref : unit->GetThreatManager().GetUnsortedThreatList())
                if (ref->GetThreat() > 0.0f && partyUnit(ref->GetVictim()))
                    return true;

        for (GroupReference const& reference : group->GetMembers())
        {
            Player const* const member = reference.GetSource();
            if (!member || !member->IsInWorld() || member->GetMap() != unit->GetMap())
                continue;
            if (member->getAttackers().count(const_cast<Unit*>(unit)))
                return true;
            if (unit->GetCombatManager().IsInCombatWith(member))
                return true;
            if (Pet const* const pet = member->GetPet())
            {
                if (pet->getAttackers().count(const_cast<Unit*>(unit)))
                    return true;
                if (unit->GetCombatManager().IsInCombatWith(pet))
                    return true;
            }
        }
        return false;
    };

    if (direct(target))
        return true;

    // A summon of a creature that fights the party (a passive add with a combat reference but no victim or threat), and
    // a hostile summon whose summoner is a party member (a prison such as an ice tomb around the member, which the
    // fight already includes).
    if (target->IsSummon())
        if (TempSummon const* const summon = target->ToTempSummon())
            if (Unit const* const summoner = summon->GetSummonerUnit())
                if (summoner != target && (partyUnit(summoner) || (summoner->GetTypeId() == TYPEID_UNIT && direct(summoner))))
                    return true;
    return false;
}

namespace
{
    /// By the spell that is cast: written once at boot, read by every map thread.
    BotStrikeAreas::Rows g_strikeAreas;
    /// The rows of worn procs: the aura and its strike.
    std::vector<std::pair<uint32, uint32>> g_procStrikes;

    /// The strike \a spell's script casts round \a caster, null when it has none.
    SpellInfo const* ScriptStrikeOf(SpellInfo const* spell, WorldObject const* caster)
    {
        Unit const* const unit = caster ? caster->ToUnit() : nullptr;
        uint32 const strike = BotStrikeAreas::StrikeOf(g_strikeAreas, spell->Id, [unit](uint32 aura) { return unit && unit->HasAura(aura); });
        return strike ? sSpellMgr->GetSpellInfo(strike, spell->Difficulty) : nullptr;
    }
}

void BotDungeonMgr::LoadStrikeAreas()
{
    g_strikeAreas.clear();
    g_procStrikes.clear();
    if (QueryResult result = CharacterDatabase.Query("SELECT spell_id, strike_spell_id, needs_aura FROM bot_spell_strike_area"))
        do
        {
            Field* const fields = result->Fetch();
            uint32 const spell = fields[0].GetUInt32();
            BotStrikeAreas::StrikeArea const area{ fields[1].GetUInt32(), fields[2].GetUInt32() };
            if (!sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) || !sSpellMgr->GetSpellInfo(area.Strike, DIFFICULTY_NONE))
            {
                TC_LOG_ERROR("bots", "bot_spell_strike_area: spell {} or strike {} does not exist, row skipped", spell, area.Strike);
                continue;
            }
            if (BotStrikeAreas::IsProc(spell, area))
                g_procStrikes.emplace_back(spell, area.Strike);
            else
                g_strikeAreas.emplace(spell, area);
        } while (result->NextRow());
    TC_LOG_INFO("server.loading", ">> Loaded {} bot spell strike areas, {} of worn procs", g_strikeAreas.size() + g_procStrikes.size(), g_procStrikes.size());
}

float BotDungeonMgr::EnemyAreaRadius(SpellInfo const* spell, WorldObject* caster, bool& casterCentered)
{
    casterCentered = false;
    if (!spell)
        return 0.0f;
    float radius = 0.0f;
    bool waves = false;     // a script's strike may be a line from the caster, which reaches what stands in it
    // A self aura that triggers an area spell on every tick (the Felguard's Felstorm 89751 -> 89753, a
    // periodic trigger on the caster) reaches what its triggered spell reaches: one level of trigger is followed.
    auto const scan = [&](SpellInfo const* info, auto const& self, bool followTriggers) -> void
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsEffect())
                continue;
            if (followTriggers && effect.TriggerSpell && effect.TriggerSpell != info->Id
                && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL)
                    || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE)))
                if (SpellInfo const* const triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, info->Difficulty))
                    self(triggered, self, false);
            // An areatrigger the spell puts round the caster (Halo 120644: a ring created where the priest stands, or
            // attached to the priest with Divine Halo) reaches what its shape reaches, the largest the shape grows to.
            bool const atCaster = ((effect.IsEffect(SPELL_EFFECT_CREATE_AREATRIGGER) || effect.IsEffect(SPELL_EFFECT_CREATE_AREATRIGGER_2))
                    && effect.TargetA.GetTarget() == TARGET_DEST_CASTER)
                || (effect.IsAura(SPELL_AURA_AREA_TRIGGER) && effect.TargetA.GetTarget() == TARGET_UNIT_CASTER);
            if (atCaster && effect.MiscValue > 0)
                if (AreaTriggerCreateProperties const* const at = sAreaTriggerDataStore->GetAreaTriggerCreateProperties({ uint32(effect.MiscValue), false }))
                    if (float const r = at->Shape.GetMaxSearchRadius(); r > radius)
                    {
                        radius = r;
                        casterCentered = true;
                    }
            for (SpellTargetIndex index : { SpellTargetIndex::TargetA, SpellTargetIndex::TargetB })
            {
                SpellImplicitTargetInfo const& target = index == SpellTargetIndex::TargetA ? effect.TargetA : effect.TargetB;
                // A cone (Rushing Wind Kick 468179, a 25 yd cone from the caster) reaches what stands in front of the
                // caster within its radius; it is counted as the full circle round the caster.
                bool const cone = target.GetSelectionCategory() == TARGET_SELECT_CATEGORY_CONE;
                bool const wave = waves && target.GetSelectionCategory() == TARGET_SELECT_CATEGORY_RECT;
                if ((target.GetSelectionCategory() != TARGET_SELECT_CATEGORY_AREA && !cone && !wave) || target.GetCheckType() != TARGET_CHECK_ENEMY)
                    continue;
                float const r = effect.CalcRadius(caster, index).Max;
                if (r > radius)
                {
                    radius = r;
                    casterCentered = cone || wave || effect.TargetA.GetReferenceType() == TARGET_REFERENCE_TYPE_CASTER
                        || effect.TargetA.GetTarget() == TARGET_DEST_CASTER;
                }
            }
        }
    };
    scan(spell, scan, true);
    waves = true;
    if (SpellInfo const* const strike = ScriptStrikeOf(spell, caster))
        scan(strike, scan, false);
    return radius;
}

bool BotDungeonMgr::AreaStrikesAtOnce(SpellInfo const* spell)
{
    if (!spell || spell->CalcCastTime() > 0 || spell->IsChanneled() || spell->Speed > 0.0f || spell->LaunchDelay > 0.0f)
        return false;
    bool area = false;
    bool waves = false;
    bool atOnce = true;
    auto const scan = [&](SpellInfo const* info, auto const& self, bool followTriggers) -> void
    {
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (!effect.IsEffect())
                continue;
            if (effect.IsEffect(SPELL_EFFECT_CREATE_AREATRIGGER) || effect.IsEffect(SPELL_EFFECT_CREATE_AREATRIGGER_2)
                || effect.IsEffect(SPELL_EFFECT_PERSISTENT_AREA_AURA) || effect.IsAura(SPELL_AURA_AREA_TRIGGER)
                || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL) || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE))
                atOnce = false;
            if (followTriggers && effect.TriggerSpell && effect.TriggerSpell != info->Id && effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL))
                if (SpellInfo const* const triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, info->Difficulty))
                    self(triggered, self, false);
            for (SpellImplicitTargetInfo const& target : { effect.TargetA, effect.TargetB })
            {
                bool const wave = waves && target.GetSelectionCategory() == TARGET_SELECT_CATEGORY_RECT;
                if ((target.GetSelectionCategory() != TARGET_SELECT_CATEGORY_AREA && target.GetSelectionCategory() != TARGET_SELECT_CATEGORY_CONE && !wave)
                    || target.GetCheckType() != TARGET_CHECK_ENEMY)
                    continue;
                area = true;
                // A dummy or script effect hands its targets to a script, which may strike round them or later (Frantic Frenzy 1243807).
                if (effect.IsEffect(SPELL_EFFECT_DUMMY) || effect.IsEffect(SPELL_EFFECT_SCRIPT_EFFECT))
                    atOnce = false;
            }
        }
    };
    scan(spell, scan, true);
    waves = true;
    for (auto [it, end] = g_strikeAreas.equal_range(spell->Id); it != end; ++it)
        if (SpellInfo const* const strike = sSpellMgr->GetSpellInfo(it->second.Strike, spell->Difficulty))
            scan(strike, scan, false);
    return area && atOnce;
}

namespace
{
    /// The angle of \a spell's cone in degrees when every enemy area effect of it is a cone in front of the caster, else 0.
    float OnlyConeDeg(SpellInfo const* spell)
    {
        bool cone = false;
        for (SpellEffectInfo const& effect : spell->GetEffects())
        {
            if (!effect.IsEffect())
                continue;
            if (effect.TriggerSpell && effect.TriggerSpell != spell->Id)
                return 0.0f;
            for (SpellImplicitTargetInfo const& target : { effect.TargetA, effect.TargetB })
            {
                if (target.GetCheckType() != TARGET_CHECK_ENEMY)
                    continue;
                if (target.GetSelectionCategory() == TARGET_SELECT_CATEGORY_AREA)
                    return 0.0f;
                if (target.GetSelectionCategory() == TARGET_SELECT_CATEGORY_CONE)
                {
                    if (target.GetDirectionType() != TARGET_DIR_FRONT)
                        return 0.0f;
                    cone = true;
                }
            }
        }
        return cone ? spell->ConeAngle : 0.0f;
    }

    /// Whether \a spell's cone, aimed so that it holds \a target, may reach \a creature.
    bool ConeMayReach(Unit const* caster, SpellInfo const* spell, Unit const* target, Creature const* creature, float marginYd)
    {
        float const coneDeg = OnlyConeDeg(spell);
        if (coneDeg <= 0.0f || target == caster)
            return true;
        float const off = std::abs(std::remainder(caster->GetAbsoluteAngle(creature) - caster->GetAbsoluteAngle(target), 2.0f * float(M_PI)));
        return BotAreaReach::ConeReaches(coneDeg, off * 180.0f / float(M_PI), caster->GetExactDist2d(creature), creature->GetCombatReach(), marginYd);
    }

    /// Half the width of the wave \a spell's script sends from \a caster through its target (Dreadnaught with Overpower), 0 when it sends none.
    float WaveHalfWidth(SpellInfo const* spell, Unit const* caster)
    {
        SpellInfo const* const strike = spell && caster ? ScriptStrikeOf(spell, caster) : nullptr;
        if (!strike || std::none_of(strike->GetEffects().begin(), strike->GetEffects().end(), [](SpellEffectInfo const& effect)
            {
                return effect.IsEffect() && effect.TargetB.GetSelectionCategory() == TARGET_SELECT_CATEGORY_RECT;
            }))
            return 0.0f;
        return strike->Width > 0.0f ? strike->Width / 2.0f : caster->GetCombatReach();
    }

    bool WaveMayReach(Unit const* caster, float halfWidthYd, Unit const* target, Creature const* creature, float marginYd)
    {
        float const off = std::abs(std::remainder(caster->GetAbsoluteAngle(creature) - caster->GetAbsoluteAngle(target), 2.0f * float(M_PI)));
        return BotAreaReach::LineReaches(halfWidthYd, off * 180.0f / float(M_PI), caster->GetExactDist2d(creature), creature->GetCombatReach(), marginYd);
    }
}

bool BotDungeonMgr::AreaSelects(Unit* caster, SpellInfo const* spell, Unit* explicitTarget, Unit* candidate)
{
    if (!caster || !spell || !candidate || !caster->IsInWorld())
        return true;
    bool anyArea = false;
    bool selected = false;
    auto const scan = [&](SpellInfo const* info, auto const& self, bool followTriggers) -> void
    {
        std::unique_ptr<BotAreaSelectProbe> probe;
        bool const scripted = [&] { SpellScriptsBounds const b = sObjectMgr->GetSpellScriptsBounds(info->Id); return b.first != b.second; }();
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (selected || !effect.IsEffect())
                continue;
            if (followTriggers && effect.TriggerSpell && effect.TriggerSpell != info->Id
                && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL)
                    || effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL_WITH_VALUE)))
                if (SpellInfo const* const triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, info->Difficulty))
                    self(triggered, self, false);
            for (SpellTargetIndex index : { SpellTargetIndex::TargetA, SpellTargetIndex::TargetB })
            {
                SpellImplicitTargetInfo const& target = index == SpellTargetIndex::TargetA ? effect.TargetA : effect.TargetB;
                if (selected || target.GetSelectionCategory() != TARGET_SELECT_CATEGORY_AREA || target.GetCheckType() != TARGET_CHECK_ENEMY)
                    continue;
                anyArea = true;
                if (!scripted)
                {
                    selected = true;
                    continue;
                }
                if (!probe)
                    probe = std::make_unique<BotAreaSelectProbe>(caster, info, explicitTarget);
                selected = probe->Keeps(candidate, effect.EffectIndex, target);
            }
        }
    };
    scan(spell, scan, true);
    return selected || !anyArea;
}

bool BotDungeonMgr::PetAreaAllowed(Unit* pet, SpellInfo const* spell, Unit const* target)
{
    if (!pet || !spell || !pet->IsInWorld() || !pet->GetMap() || !pet->GetMap()->IsDungeon())
        return true;
    Player* const owner = pet->GetCharmerOrOwnerPlayerOrPlayerItself();
    if (!owner || owner == pet || !owner->GetSession() || !owner->GetSession()->IsBotSession())
        return true;
    bool centred = false;
    float const radius = EnemyAreaRadius(spell, pet, centred);
    if (radius <= 0.0f)
        return true;
    Unit const* const centre = centred || !target ? pet : target;
    return AreaOpenAllowed(owner, centre->GetPositionX(), centre->GetPositionY(), centre->GetPositionZ(), radius, "pet_area", spell->Id, true,
        pet, const_cast<Unit*>(target), BotAreaReach::MarginYd(AreaStrikesAtOnce(spell)));
}

void BotDungeonMgr::NoteOpenHit(WorldObject* caster, Unit* victim, SpellInfo const* spell, uint32 missCondition)
{
    if (!caster || !victim || !spell || victim->GetTypeId() != TYPEID_UNIT || !victim->GetMap() || !victim->GetMap()->IsDungeon())
        return;
    Unit* const casterUnit = caster->ToUnit();
    Player* const owner = casterUnit ? casterUnit->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
    if (!owner || !owner->GetSession() || !owner->GetSession()->IsBotSession() || owner->GetMap() != victim->GetMap())
        return;
    Creature* const creature = victim->ToCreature();
    // A dead creature is no opener: a projectile or a splash that lands after the killing blow puts nothing in combat.
    if (!creature->IsAlive() || creature->IsCritter() || creature->IsPet() || creature->IsControlledByPlayer())
        return;
    Group* const group = owner->GetGroup();
    if (!group)
        return;

    BotRunRef const entry = BotRunRef::OfBot(owner->GetGUID());
    if (!entry.Member())
        return;
    if (!entry || entry->MapId != owner->GetMapId())
        return;
    Run& run = *entry;
    if (std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end() || FightsParty(creature, group))
        return;
    // One row per creature per run: the hit that opens it (it fights the party from this hit on).
    if (!run.Gates.OpenHitSeen.insert(creature->GetGUID()).second)
        return;

    bool centred = false;
    float const radius = EnemyAreaRadius(spell, casterUnit, centred);
    Player* const tank = run.Tank.IsEmpty() ? nullptr : ObjectAccessor::GetPlayer(*owner, run.Tank);
    RunRow("pull", "area_hit", owner, run.Group, run.InstanceId).Str("role", MemberRole(owner))
        .UInt("spell", spell->Id).Bool("area", radius > 0.0f).Real("radius", radius)
        .Str("caster", casterUnit->GetName()).UInt("caster_entry", casterUnit->GetEntry()).Bool("pet", casterUnit != owner)
        .Str("target", creature->GetName()).UInt("entry", creature->GetEntry()).UInt("spawn_id", uint32(creature->GetSpawnId()))
        .Str("target_guid", creature->GetGUID().ToString()).Bool("in_combat", creature->IsInCombat()).UInt("miss", missCondition)
        .Real("caster_yd", casterUnit->GetExactDist(creature)).Real("tank_yd", tank ? tank->GetExactDist(creature) : -1.0f)
        .UInt("pull_n", run.Pulls).UInt("pack", uint32(run.Pack.size())).Emit();
}

namespace
{
    /// The tank's threat on \a creature, percent of the creature's maximum health.
    float TankThreatPct(Creature* creature, Player const* tank)
    {
        return 100.0f * creature->GetThreatManager().GetThreat(tank) / float(std::max<uint64>(creature->GetMaxHealth(), 1));
    }

    /// The share of \a bot's health a blow of \a creature takes while the tank has not struck it and a strike of \a bot would turn it on \a bot
    /// (`BotStandOpener::TurnsOnStriker`); 0 for any other. A boss and a creature of an encounter in progress are left out: their own rules hold the
    /// damage dealers.
    float UnstruckBlowShare(Player* bot, Creature* creature, Player const* tank)
    {
        Player const* const victim = creature->GetVictim() ? creature->GetVictim()->ToPlayer() : nullptr;
        if (!BotStandOpener::TurnsOnStriker(victim == tank, victim && victim != tank && victim != bot && bot->IsInSameGroupWith(victim),
                victim && creature->IsWithinMeleeRange(victim)) || !creature->CanHaveThreatList() || BotDungeonDetail::IsEncounterBoss(creature)
            || BotStandOpener::Struck(TankThreatPct(creature, tank)))
            return 0.0f;
        if (InstanceScript const* const script = creature->GetInstanceScript(); script && script->IsEncounterInProgress())
            return 0.0f;
        float reachYd = 0.0f;
        return BotRotationMgr::BlowOf(creature, bot, reachYd) / float(std::max<uint64>(bot->GetHealth(), 1));
    }

    /// Since when a member leaves \a creature to the tank's first strike; \a fresh: from now on.
    uint32 LeftSince(BotInstanceController::Run& run, Creature const* creature, uint32 now, bool& fresh)
    {
        // A creature that went home and is fought again is left to the tank anew.
        constexpr uint32 FOUGHT_AGAIN_MS = 60000;
        auto const [since, added] = run.Gates.LeftToTankMs.try_emplace(creature->GetGUID(), now);
        fresh = added || getMSTimeDiff(since->second, now) > FOUGHT_AGAIN_MS;
        if (fresh)
            since->second = now;
        return since->second;
    }

    /// `BotStandOpener::LeavesToTank` for \a bot and a creature of the fight.
    bool LeavesToTank(BotInstanceController::Run& run, Player* bot, Creature* creature, Player const* tank)
    {
        float const share = creature->GetVictim() == tank ? UnstruckBlowShare(bot, creature, tank) : 0.0f;
        if (share < BotStandOpener::HEAVY_BLOW_SHARE)
            return false;
        uint32 const now = getMSTime();
        bool fresh = false;
        uint32 const since = LeftSince(run, creature, now, fresh);
        float const threatPct = TankThreatPct(creature, tank);
        bool const leaves = BotStandOpener::LeavesToTank(true, threatPct, share, getMSTimeDiff(since, now));
        if (fresh && leaves)
            BotEvent("Combat", "target", "left_to_tank").Bot(bot).Str("target", creature->GetName()).UInt("entry", creature->GetEntry())
                .Str("target_guid", creature->GetGUID().ToString()).Real("blow_share", share).Real("tank_yd", tank->GetDistance(creature))
                .Real("tank_threat_pct", threatPct).Emit();
        return leaves;
    }

    /// `BotStandOpener::HealerLeaves` for one creature on the tank: the healer opens on none of a keystone's pack before the tank does.
    bool HealerLeaves(BotInstanceController::Run& run, Player* bot, Creature* creature, Player const* tank)
    {
        if (!run.PullRoute.KeyLevel || !sBotRotationMgr->IsPartyHealer(bot) || creature->GetVictim() != tank)
            return false;
        float const share = UnstruckBlowShare(bot, creature, tank);
        bool fresh = false;
        return share >= BotStandOpener::HEALER_BLOW_SHARE
            && BotStandOpener::HealerLeaves(share, getMSTimeDiff(LeftSince(run, creature, getMSTime(), fresh), getMSTime()));
    }
}

bool BotDungeonMgr::HealWaitsForTank(Player* healer, Player* on)
{
    if (!on || !healer->GetMap()->IsDungeon())
        return false;
    BotRunRef const entry = BotRunRef::OfBot(healer->GetGUID());
    if (!entry.Member() || !entry || entry->MapId != healer->GetMapId() || !entry->PullRoute.KeyLevel || entry->Tank.IsEmpty() || entry->Tank == healer->GetGUID())
        return false;
    Run& run = *entry;
    Player* const tank = ObjectAccessor::GetPlayer(*healer, run.Tank);
    if (!tank || !tank->IsAlive() || (on != tank && !BotRotationMgr::BeaconOn(healer, tank)))
        return false;
    float shares = 0.0f;
    uint32 creatures = 0;
    for (Unit* const attacker : tank->getAttackers())
        if (Creature* const creature = attacker && attacker->IsAlive() ? attacker->ToCreature() : nullptr; creature && creature->GetVictim() == tank)
            if (float const share = UnstruckBlowShare(healer, creature, tank); share > 0.0f)
            {
                shares += share;
                ++creatures;
            }
    if (shares < BotStandOpener::HEAVY_BLOW_SHARE)
        return false;
    // A hold not asked for in this time is over: the next creatures are waited for anew.
    constexpr uint32 ASKED_AGAIN_MS = 3000;
    uint32 const now = getMSTime();
    auto& [since, asked] = run.Gates.HealHeldMs[healer->GetGUID()];
    bool const fresh = !asked || getMSTimeDiff(asked, now) > ASKED_AGAIN_MS;
    if (fresh)
        since = now;
    asked = now ? now : 1;
    bool const waits = BotStandOpener::HealWaits(shares, std::min(tank->GetHealthPct(), on->GetHealthPct()),
        BotRotationMgr::DiesUnhealed(tank) || (on != tank && BotRotationMgr::DiesUnhealed(on)), getMSTimeDiff(since, now));
    if (fresh && waits)
        BotEvent("Combat", "target", "heal_waits").Bot(healer).Str("target", on->GetName()).Real("hp_pct", on->GetHealthPct()).Real("tank_hp_pct", tank->GetHealthPct())
            .UInt("unstruck", creatures).Real("blow_shares", shares).Real("tank_yd", healer->GetExactDist2d(tank)).Emit();
    return waits;
}

namespace
{
    /// Whether \a spell lays an area on the ground that stays there for a time.
    bool LaysGround(SpellInfo const* spell)
    {
        return spell && spell->GetDuration() > 0 && std::any_of(spell->GetEffects().begin(), spell->GetEffects().end(), [](SpellEffectInfo const& effect)
        {
            return effect.IsEffect(SPELL_EFFECT_CREATE_AREATRIGGER) || effect.IsEffect(SPELL_EFFECT_PERSISTENT_AREA_AURA);
        });
    }
}

bool BotDungeonMgr::AreaOpenAllowed(Player* bot, float x, float y, float z, float radius, char const* kind, uint32 spellId, bool log,
    Unit* caster, Unit* explicitTarget, float margin, float walkYd)
{
    if (!bot || radius <= 0.0f || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return true;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry.Member())
        return true;
    if (!entry || entry->MapId != bot->GetMapId())
        return true;
    Run& run = *entry;
    // The tank's own area spell is tested too, on the same terms: the pull's committed pack (`run.Pack`,
    // set in `Pull` before the tank engages) and whatever already fights the party are allowed - its opening Thunder
    // Clap on the pack goes - and a creature beside them that neither is refuses.
    if (run.Tank.IsEmpty())
        return true;
    Player* const tank = ObjectAccessor::GetPlayer(*bot, run.Tank);
    Group* const group = bot->GetGroup();
    if (!tank || !tank->IsAlive() || !tank->IsInWorld() || tank->GetMap() != bot->GetMap() || !group)
        return true;

    struct Check
    {
        Player* Bot;
        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            return creature && IsFightableHostile(Bot, creature) && !creature->IsCritter();
        }
    } check{ bot };
    std::vector<Unit*> found;
    Trinity::UnitListSearcher searcher(bot->GetPhaseShift(), found, check);
    // The search covers the largest combat reach a creature is checked with below (Nek'zali's is 11 yd).
    Cell::VisitAllObjects(x, y, bot->GetMap(), searcher, radius + walkYd + margin + 30.0f);

    bool const drawHold = run.Chain.ChainGathering && run.Pull.WalkGather && !run.Pull.WalkCollapseMs && bot != tank
        && bot->GetGUID() != run.Chain.Tagger && !sBotRotationMgr->IsPartyHealer(bot);
    // Where a melee member of a party walks while its area follows it: its victim and the tank.
    bool const staysWithPack = walkYd > 0.0f && !group->isRaidGroup() && BotAI::ResolveCombatPosture(bot) == BotAI::CombatPosture::Melee;
    // A worn proc's answer holds every attack of the member, so it leaves nothing to the tank.
    bool const leaves = bot != tank && std::strcmp(kind, "proc_area") != 0;
    Unit const* const victim = bot->GetVictim();
    float const waveYd = caster && explicitTarget && explicitTarget != caster
        ? WaveHalfWidth(sSpellMgr->GetSpellInfo(spellId, bot->GetMap()->GetDifficultyID()), caster) : 0.0f;
    Creature* hit = nullptr;
    // The creatures of the fight the area would turn on the member together (`BotStandOpener::AreaWaits`).
    std::vector<Creature*> unheld;
    float unheldShare = 0.0f;
    for (Unit* unit : found)
    {
        Creature* const creature = unit->ToCreature();
        float const reachedYd = radius + creature->GetCombatReach() + margin;
        float const creatureYd = creature->GetExactDist(x, y, z);
        if (!BotAreaReach::CircleReaches(creatureYd, radius + walkYd, creature->GetCombatReach(), margin))
            continue;
        // The target of the strike that sends the wave is struck by that strike.
        if (waveYd > 0.0f && creature != explicitTarget && !WaveMayReach(caster, waveYd, explicitTarget, creature, margin))
            continue;
        // Any damage ends the crowd control a member was ordered to hold the creature with.
        if (!BotHoldOrders::Spares(*entry.Controller(), creature, x, y, z, radius + walkYd, margin))
        {
            hit = creature;
            break;
        }
        // During a chained pull's gather a member's area spell takes only what fights the party: the chain's creatures
        // the tank has not reached are in the pack but would come for the member.
        bool const packCounts = !run.Chain.ChainGathering || bot->GetGUID() == run.Tank;
        // While the puller draws the gather and brings it back, a damage dealer other than the tagger hits nothing with an
        // area spell that attacks the puller and that the puller has not struck: the hit would turn it on the member.
        // What is left of the pack before is killed on the way.
        if (drawHold && FightsParty(creature, group) && creature->GetVictim() == tank && !run.Pull.Leftover.count(creature->GetGUID())
            && !BotStandOpener::StrikesWhileDrawn(false, true, creature->CanHaveThreatList()
                ? 100.0f * creature->GetThreatManager().GetThreat(tank) / float(std::max<uint64>(creature->GetMaxHealth(), 1)) : 0.0f))
        {
            hit = creature;
            break;
        }
        bool const fought = (packCounts && std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end()) || FightsParty(creature, group);
        if (fought && (!leaves || !LeavesToTank(run, bot, creature, tank)))
        {
            if (float const share = leaves && run.PullRoute.KeyLevel ? UnstruckBlowShare(bot, creature, tank) : 0.0f; share > 0.0f)
            {
                unheld.push_back(creature);
                unheldShare += share;
            }
            continue;
        }
        // A keystone affix's caster is summoned into the party's fight, not a pack to pull.
        if (!fought && BotRotationMgr::IsAffixCaster(creature->GetEntry()))
            continue;
        if (!fought && BotPrepOrders::OpenerWindow(*entry.Controller(), run, creature->GetGUID(), getMSTime()))
            continue;
        SpellInfo const* const spell = caster ? sSpellMgr->GetSpellInfo(spellId, bot->GetMap()->GetDifficultyID()) : nullptr;
        if (spell && !AreaSelects(caster, spell, explicitTarget, creature))
            continue;
        if (spell && explicitTarget && !ConeMayReach(caster, spell, explicitTarget, creature, margin))
            continue;
        if (creatureYd > reachedYd && staysWithPack && tank->GetExactDist(creature) > reachedYd
            && (!victim || victim->GetExactDist(creature) > reachedYd))
            continue;
        hit = creature;
        break;
    }
    bool const healerLeaves = leaves && sBotRotationMgr->IsPartyHealer(bot);
    if (!hit && unheldShare >= (healerLeaves ? BotStandOpener::HEALER_BLOW_SHARE : BotStandOpener::HEAVY_BLOW_SHARE))
    {
        uint32 const now = getMSTime();
        uint32 waitedMs = std::numeric_limits<uint32>::max();
        for (Creature* const creature : unheld)
        {
            bool fresh = false;
            waitedMs = std::min(waitedMs, getMSTimeDiff(LeftSince(run, creature, now, fresh), now));
        }
        if (BotStandOpener::AreaWaits(unheldShare, waitedMs) || (healerLeaves && BotStandOpener::HealerLeaves(unheldShare, waitedMs)))
            hit = unheld.front();
    }
    // Ground that lasts lies there still as a patrol comes by: none within reach of the whole walk of one the party does not fight.
    if (!hit && LaysGround(sSpellMgr->GetSpellInfo(spellId, bot->GetMap()->GetDifficultyID())))
        hit = BotPatrolOrders::OverWalk(*entry.Controller(), bot, run, x, y, z, radius + BotAreaReach::INSTANT_MARGIN_YD);
    if (!hit)
        return true;
    if (!log)
        return false;

    uint32 const now = getMSTime();
    std::pair<uint32, uint32>& throttle = run.Gates.OpenRefusedBy[bot->GetGUID()];
    ++throttle.second;
    if (throttle.first && getMSTimeDiff(throttle.first, now) < BOT_DUNGEON_MOVE_REFUSED_RELOG_MS)
        return false;
    throttle.first = now ? now : 1;
    RunRow("pull", "open_refused", bot, run.Group, run.InstanceId).Str("kind", kind).Str("role", MemberRole(bot))
        .UInt("refused", throttle.second).UInt("pull_n", run.Pulls).UInt("spell", spellId).Real("radius", radius + walkYd)
        .Str("target", hit->GetName()).UInt("entry", hit->GetEntry()).UInt("spawn_id", uint32(hit->GetSpawnId()))
        .Str("target_guid", hit->GetGUID().ToString()).Real("target_yd", hit->GetExactDist(x, y, z))
        .Real("tank_yd", tank->GetExactDist(hit)).Bool("in_pack", false).Bool("in_combat", hit->IsInCombat()).Emit();
    throttle.second = 0;
    return false;
}

namespace
{
    /// `BotStandOpener::WaitsForTank` on a spawned creature, a boss whose encounter has not begun included: its first hit is the
    /// tank's too. A summon (a passive add has no threat list to read) and a creature of an encounter in progress are not waited for.
    bool WaitsForTank(BotInstanceController::Run& run, Player* bot, Creature* creature, Player const* tank)
    {
        if (!creature->GetSpawnId() || !creature->CanHaveThreatList() || !BotStandOpener::TankOpens(creature->HasReactState(REACT_AGGRESSIVE),
            creature->HasReactState(REACT_DEFENSIVE), BotDungeonDetail::IsEncounterBoss(creature)))
            return false;
        float const threat = creature->GetThreatManager().GetThreat(tank);
        if (InstanceScript const* const script = creature->GetInstanceScript(); script && script->IsEncounterInProgress())
        {
            if (BotStandOpener::BossStruck(threat, tank->GetMaxHealth()) || !creature->IsEngaged() || !BotDungeonDetail::IsEncounterBoss(creature))
                return false;
            Player const* const victim = creature->GetVictim() ? creature->GetVictim()->ToPlayer() : nullptr;
            uint32 const now = getMSTime();
            bool fresh = false;
            uint32 const since = LeftSince(run, creature, now, fresh);
            bool const waits = BotStandOpener::WaitsForBossStrike(false, victim && victim != tank && sBotLfgMgr->IsPartyTank(victim), getMSTimeDiff(since, now));
            if (fresh && waits)
                BotEvent("Combat", "target", "left_to_tank").Bot(bot).Str("target", creature->GetName()).UInt("entry", creature->GetEntry())
                    .Str("target_guid", creature->GetGUID().ToString()).Str("why", "boss_opening").Real("tank_yd", tank->GetDistance(creature))
                    .Str("victim", victim ? victim->GetName() : "").Emit();
            return waits;
        }
        return BotStandOpener::WaitsForTank(creature->IsEngaged(), creature->GetVictim() == tank, creature->isMoving(),
            tank->GetExactDist2d(creature) - creature->GetCombatReach(),
            100.0f * threat / float(std::max<uint64>(creature->GetMaxHealth(), 1)));
    }
}

float BotDungeonMgr::WornProcYd(Player const* member)
{
    float radius = 0.0f;
    Group const* const group = member->GetGroup();
    if (!group)
        return radius;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const wearer = reference.GetSource(); wearer && wearer->IsInWorld() && wearer->GetMap() == member->GetMap())
            for (auto const& [aura, spell] : g_procStrikes)
                if (wearer->HasAura(aura))
                {
                    bool casterCentered = false;
                    if (float const yd = EnemyAreaRadius(sSpellMgr->GetSpellInfo(spell, member->GetMap()->GetDifficultyID()), wearer, casterCentered); !casterCentered)
                        radius = std::max(radius, yd);
                }
    return radius;
}

namespace
{
    /// The widest strike round its target that the worn procs of \a bot set off, and its \a radius; 0: none.
    uint32 WornStrike(Player* bot, float& radius)
    {
        uint32 strike = 0;
        for (auto const& [aura, spell] : g_procStrikes)
            if (bot->HasAura(aura))
            {
                bool casterCentered = false;
                float const r = BotDungeonMgr::EnemyAreaRadius(sSpellMgr->GetSpellInfo(spell, bot->GetMap()->GetDifficultyID()), bot, casterCentered);
                if (r > radius && !casterCentered)
                {
                    radius = r;
                    strike = spell;
                }
            }
        return strike;
    }
}

float BotDungeonMgr::HealingAreaStrikeYd(Player const* healer)
{
    constexpr uint32 TALENT_ACID_RAIN = 378443, SPELL_ACID_RAIN = 378597;
    SpellInfo const* const strike = healer->HasAura(TALENT_ACID_RAIN) ? sSpellMgr->GetSpellInfo(SPELL_ACID_RAIN, healer->GetMap()->GetDifficultyID()) : nullptr;
    bool casterCentered = false;
    return strike ? EnemyAreaRadius(strike, const_cast<Player*>(healer), casterCentered) : 0.0f;
}

bool BotDungeonMgr::ProcSpares(Player* bot, Unit const* target)
{
    float radius = 0.0f;
    uint32 const strike = WornStrike(bot, radius);
    return !strike || AreaOpenAllowed(bot, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), radius, "proc_area", strike, false,
        nullptr, nullptr, BotAreaReach::INSTANT_MARGIN_YD);
}

bool BotDungeonMgr::ProcOpenAllowed(Player* bot, Unit* target, bool strikes)
{
    /// The rotation asks for every rule of an update, and a patrol walks less than a yard meanwhile.
    constexpr uint32 PROC_TEST_MS = 250;
    if (!bot || !target || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return true;
    if (sBotLfgMgr->IsPartyTank(bot)
        && !BotAreaReach::HoldsTank(strikes, bot->IsWithinMeleeRange(target), BotAI::LooseVictim(bot, target) != nullptr))
        return true;
    float radius = 0.0f;
    uint32 const strike = WornStrike(bot, radius);
    if (!strike)
        return true;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry.Member() || !entry || entry->MapId != bot->GetMapId())
        return true;
    uint32 const now = getMSTime();
    Run::GateState::ProcHold& hold = entry->Gates.ProcHolds[bot->GetGUID()];
    if (hold.TestMs && hold.Target == target->GetGUID() && getMSTimeDiff(hold.TestMs, now) < PROC_TEST_MS)
        return hold.Allowed;
    hold.Target = target->GetGUID();
    hold.TestMs = now ? now : 1;
    bool const walksBy = PatrolComesBy(bot, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), radius + BotAreaReach::INSTANT_MARGIN_YD,
        BotAreaReach::PROC_LOOK_SEC);
    bool const reached = !AreaOpenAllowed(bot, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), radius, "proc_area", strike,
        true, nullptr, nullptr, BotAreaReach::INSTANT_MARGIN_YD);
    hold.Allowed = BotAreaReach::ProcAttacks(hold.Hold, reached || walksBy, now, sBotLfgMgr->IsPartyTank(bot), walksBy);
    return hold.Allowed;
}

bool BotDungeonMgr::PatrolComesBy(Player* bot, float x, float y, float z, float radius, float sec)
{
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    return entry.Member() && entry && entry->MapId == bot->GetMapId() && BotPatrolOrders::ComesBy(bot, *entry, x, y, z, radius, sec);
}

bool BotDungeonMgr::AreaProcsSpare(Player* bot, Unit const* centre, float radius, float lookSec)
{
    if (!bot->GetMap()->IsDungeon() || sBotLfgMgr->IsPartyTank(bot))
        return true;
    float procYd = 0.0f;
    if (!WornStrike(bot, procYd))
        return true;
    float const reachYd = procYd + BotAreaReach::INSTANT_MARGIN_YD;
    if (!PatrolComesBy(bot, centre->GetPositionX(), centre->GetPositionY(), centre->GetPositionZ(), radius + reachYd, lookSec))
        return true;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry.Member() || !entry)
        return true;
    // What the party fights counts whether or not the pull planned it: a Starvation Effigy called in the fight is struck too.
    for (Unit const* const struck : BotAI::PartyFightEnemies(bot))
        if (struck && struck->IsAlive() && struck->IsInCombat()
            && struck->GetExactDist2d(centre) <= radius + struck->GetCombatReach()
            && PatrolComesBy(bot, struck->GetPositionX(), struck->GetPositionY(), struck->GetPositionZ(), reachYd, lookSec))
            return false;
    return true;
}

bool BotDungeonMgr::OpenAllowed(Player* bot, Unit* target, char const* kind)
{
    if (!bot || !target || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return true;
    Creature* const creature = target->ToCreature();
    if (!creature || creature->IsPet() || creature->IsControlledByPlayer() || !creature->IsAlive() || !bot->IsValidAttackTarget(creature))
        return true;
    if (sBotLfgMgr->IsPartyTank(bot))
        return true;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry.Member())
        return true;
    if (!entry || entry->MapId != bot->GetMapId())
        return true;

    Run& run = *entry;
    if (run.Tank.IsEmpty() || run.Tank == bot->GetGUID())
        return true;
    Player* const tank = ObjectAccessor::GetPlayer(*bot, run.Tank);
    if (!tank || !tank->IsAlive() || !tank->IsInWorld() || tank->GetMap() != bot->GetMap())
        return true;

    // The escort of a caster that stands off strikes it wherever it is, once the tank has struck it or it is on a member.
    if (BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI()); ai && ai->EscortsCaster(creature->GetGUID()))
        return FightsParty(creature, bot->GetGroup()) && (creature->GetVictim() != tank || !creature->CanHaveThreatList()
            || BotStandOpener::Struck(100.0f * creature->GetThreatManager().GetThreat(tank) / float(std::max<uint64>(creature->GetMaxHealth(), 1))));

    // A kill-first creature that weakens or burns the party neither walks nor strikes: the member ordered on it strikes it wherever it stands.
    if (BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI()); ai && ai->OrderedWeakener() == creature && std::strcmp(kind, "pet") != 0)
        return FightsParty(creature, bot->GetGroup());

    // A prison draws nothing and holds its member where the present fight stands, however far the next gather's wait point lies.
    if (BotPullJail::StrikesInDraw(BotPullChainOrders::HoldsMember(bot, creature), false))
        return true;

    // A member that picks among the gather's creatures takes one the tank has struck before a heavy hitter it has not.
    bool const picks = std::strcmp(kind, "chain_assist") == 0 && std::ranges::any_of(tank->getAttackers(), [&](Unit const* other)
    {
        return other != creature && other->IsAlive() && other->CanHaveThreatList()
            && BotStandOpener::Struck(100.0f * other->GetThreatManager().GetThreat(tank) / float(std::max<uint64>(other->GetMaxHealth(), 1)));
    });

    // While the tank gathers a chained pull the members wait at its stop point and fight only what already fights the
    // party near it: a member's damage on a creature farther off draws nothing new, but its pet would run there.
    if (run.Chain.ChainGathering && !run.Pack.empty())
    {
        Group* const party = bot->GetGroup();
        float const reach = std::strcmp(kind, "pet") == 0 ? BOT_DUNGEON_CHAIN_PET_YD : BOT_DUNGEON_CHAIN_ASSIST_YD;
        return party && FightsParty(creature, party) && creature->GetExactDist2d(run.Chain.ChainWait) <= reach
            && !WaitsForTank(run, bot, creature, tank) && !(picks && LeavesToTank(run, bot, creature, tank)) && !HealerLeaves(run, bot, creature, tank);
    }

    Group* const group = bot->GetGroup();
    if (!group)
        return true;
    if (FightsParty(creature, group))
        return !WaitsForTank(run, bot, creature, tank) && !(picks && LeavesToTank(run, bot, creature, tank)) && !HealerLeaves(run, bot, creature, tank);
    // A keystone affix's caster (an Orb of Ascendance) is summoned into the party's fight, not a pack to pull.
    if (BotRotationMgr::IsAffixCaster(creature->GetEntry()))
        return true;

    uint32 const now = getMSTime();
    // The pre-pull phase's openers are cast at its boss before the puller's pull lands.
    if (BotPrepOrders::OpenerWindow(*entry.Controller(), run, creature->GetGUID(), now))
        return true;

    std::pair<uint32, uint32>& throttle = run.Gates.OpenRefusedBy[bot->GetGUID()];
    ++throttle.second;
    if (throttle.first && getMSTimeDiff(throttle.first, now) < BOT_DUNGEON_MOVE_REFUSED_RELOG_MS)
        return false;
    throttle.first = now ? now : 1;

    RunRow("pull", "open_refused", bot, run.Group, run.InstanceId).Str("kind", kind).Str("role", MemberRole(bot))
        .UInt("refused", throttle.second).UInt("pull_n", run.Pulls).Str("target", creature->GetName())
        .UInt("entry", creature->GetEntry()).UInt("spawn_id", uint32(creature->GetSpawnId()))
        .Str("target_guid", creature->GetGUID().ToString()).Real("target_yd", bot->GetExactDist(creature))
        .Real("tank_yd", tank->GetExactDist(creature)).Bool("in_pack", std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end())
        .Bool("in_combat", creature->IsInCombat()).Emit();
    throttle.second = 0;
    return false;
}

void BotDungeonMgr::OpenOn(Player* bot, Unit* target, bool movementOverridden)
{
    if (!target || !target->IsAlive())
        return;

    // A mounted player cannot start an attack at all (`Unit::Attack` refuses:
    // "player cannot attack in mount state"), and the travel layer keeps a bot
    // mounted out of combat - the same dismount the assist makes.
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);

    if (bot->GetVictim() != target && !bot->Attack(target, !BotAI::StealthHoldsMelee(bot, target)))
        return;

    // As in the assist: `Attack` alone does not put the attacker *in combat*
    // with its victim, and the rotation's steps are gated on combat - a
    // puller that only auto-attacked would close in silently and cast
    // nothing on the way. Only within the pull range: a pack re-opened from
    // the entrance after a wipe would otherwise be pulled from across the
    // instance, and a boss puts the whole party in its fight at once. Beside the last creatures of a fight the puller is in
    // combat already: a reference to a creature it has not reached would count as that creature's fight, and the puller stay where it is.
    float const pullRange = std::max(0.0f, sBotConfig->Dungeon.PullRange);
    if (!(bot->IsInCombat() && BotPullChainOrders::LeftoverRuns(bot)) && !bot->IsInCombatWith(target)
        && bot->IsWithinDistInMap(target, pullRange))
        bot->SetInCombatWith(target);

    BotAI::FaceForAction(bot, target);

    if (movementOverridden || bot->IsWithinMeleeRange(target))
        return;

    // Walk it in. `UpdateCombatPosture` takes this over the tick the assist
    // holds the target (which is the moment the pack starts hitting back or a
    // member joins); this is the approach before that, so the puller is never
    // left standing at range with a victim.
    MotionMaster* const motion = bot->GetMotionMaster();
    bool const chasing = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE;
    AbstractFollower* const chase = chasing
        ? dynamic_cast<AbstractFollower*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE))
        : nullptr;

    // Once the pack is fighting, the tank holds the fight at its hold spot instead of chasing into the
    // room.
    if (TankHoldsSpot(bot, target))
        return;

    // The approach spends a ready gap closer or leap (Wild Charge, Charge, Infernal Strike) on the way in.
    if (BotAI::MayMoveBot(bot, MoveOwner::Run, "OpenOn") && BotAI::UsePullWalkAbility(bot, target))
        return;

    if (chase && chase->GetTarget() == target)
        return;

    // The stand lane's step runs to its end.
    if (BotPullApproachOrders::StandStepping(bot))
        return;

    if (BotAI::MayMoveBot(bot, MoveOwner::Run, "OpenOn") && !BotSteer::SteerBeyondHorizon(bot, target, "dungeon_chase"))
        motion->MoveChase(target);
}

bool BotDungeonMgr::BoonOf(Player* bot, Run& run, BotGuideStep const& step, uint32 now, BoonTarget& out)
{
    if (!run.Gates.BoonActive || run.Gates.BoonAtStand || run.Gates.BoonFetch || run.Gates.BoonStepOrder != step.Order
        || BotPrepOrders::FightsForErrand(run, bot))
        return false;
    run.Walk.GuideProgressMs = now;
    run.Walk.GuideStepMs = now;
    out.Boon = run.Gates.BoonPick;
    out.Spawn = run.Gates.BoonSpawn;
    out.Arrived = std::hypot(out.Spawn.X - bot->GetPositionX(), out.Spawn.Y - bot->GetPositionY()) <= BOT_DUNGEON_BOON_ARRIVE_YARDS;
    return true;
}

bool BotDungeonMgr::BoonWalk(Player* bot, Run& run, BoonTarget const& boon, uint32 now, bool movementOverridden)
{
    run.Gates.BoonActMs = now ? now : 1;
    if (BotCrossOrders::IsCrossing(bot))
        return true;
    Run::GateState::GateSpawn const& sp = boon.Spawn;
    if (boon.Arrived)
    {
        HoldAnchor(bot, movementOverridden);
        return true;
    }
    if (movementOverridden)
        return true;
    if (BotCrossOrders::TryCross(bot, sp.X, sp.Y, sp.Z, "boon"))
        return true;
    if (BotCrossOrders::TryApproach(bot, sp.X, sp.Y, sp.Z, "boon"))
        return true;
    if (DungeonMoveNeedsIssue(bot) || !run.Gates.BoonMoveMs || getMSTimeDiff(run.Gates.BoonMoveMs, now) >= 2000)
    {
        run.Gates.BoonMoveMs = now ? now : 1;
        if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_boon"))
            BotSteer::MoveTo(bot, sp.X, sp.Y, sp.Z, "dungeon_boon");
    }
    return true;
}
