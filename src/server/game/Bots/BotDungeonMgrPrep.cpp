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

#include "BotDungeonMgrInternal.h"
#include "BotDungeonPrepRules.h"
#include "ChallengeModeRun.h"
#include "DB2Stores.h"
#include "Item.h"
#include "MythicPlusMgr.h"
#include "MythicPlusPackets.h"
#include "PartyPackets.h"
#include "WorldSession.h"
#include <array>

namespace
{
    /// The conjure search radius (Refreshment Table / Soulwell place detection and take). It
    /// is an object search, not the party's spacing: a member within the gather radius of the anchor on one side
    /// stands up to twice that from a table a placer put down on the other, so it keeps the 30 yd it always had.
    constexpr float BOT_DUNGEON_CONJURE_RADIUS = 30.0f;
    /// The walk and the interaction of one member are dropped after this long.
    constexpr uint32 BOT_DUNGEON_ENTRY_QUEST_WALK_MS = 25000;
    /// The party's first-pull hold for the members that still owe an entry quest.
    constexpr uint32 BOT_DUNGEON_ENTRY_QUEST_HOLD_MS = 30000;

    /// How long the puller waits between pulls for its healers' `ready` (a Conjured Mana Bun takes a healer
    /// from a quarter of its mana to full in about 20 s).
    constexpr uint32 BOT_DUNGEON_HEALER_HOLD_MS = 45000;

    /// The pre-pull countdown before a boss pull: the group countdown the members see and time their openers to.
    constexpr uint32 BOT_DUNGEON_PREPULL_COUNTDOWN_S = 5;
    /// The keystone start: the Font of Power is searched this far from the member that picks the holder (the party stands
    /// at the entrance, where the Font stands); the holder stands this close to it, the puller this close; the party is
    /// gathered when every living member stands this close; the leader's countdown before the insert; the bound of each
    /// phase before the run goes on without the keystone.
    constexpr float BOT_DUNGEON_KEYSTONE_FONT_SEARCH_YD = 150.0f;
    constexpr float BOT_DUNGEON_KEYSTONE_HOLDER_YD = 1.5f;
    constexpr float BOT_DUNGEON_KEYSTONE_PULLER_YD = 4.0f;
    constexpr float BOT_DUNGEON_KEYSTONE_GATHER_YD = 12.0f;
    constexpr uint32 BOT_DUNGEON_KEYSTONE_COUNTDOWN_S = 5;
    constexpr uint32 BOT_DUNGEON_KEYSTONE_PHASE_MS = 90000;
    constexpr uint32 BOT_DUNGEON_KEYSTONE_LOG_MS = 5000;
    /// The longest the gathered party waits at the Font for its healers to drink before the ready check.
    constexpr uint32 BOT_DUNGEON_KEYSTONE_DRINK_MS = 40000;

    enum KeystonePhase : uint8
    {
        KEYSTONE_NONE      = 0,     // not decided yet
        KEYSTONE_GATHER    = 1,     // the puller and the holder walk to the Font of Power, the party follows
        KEYSTONE_READY     = 2,     // the leader's ready check runs
        KEYSTONE_COUNTDOWN = 3,     // the leader's countdown runs; the holder inserts at its end
        KEYSTONE_INSERTED  = 4,     // the challenge mode's own countdown runs
        KEYSTONE_DONE      = 5,     // the challenge mode's timer runs
        KEYSTONE_SKIPPED   = 6      // no keystone start in this run
    };
    /// The longest the gathered party prepares at the Font (party buffs, consumables, health and mana) before the
    /// ready check goes on without what is still missing.
    constexpr uint32 BOT_DUNGEON_KEYSTONE_PREP_MS = 75000;
    /// A ready check that ends with a member not ready sends the party back to prepare this many times at most.
    constexpr uint8 BOT_DUNGEON_KEYSTONE_REGATHERS = 2;

    /// The raid buffs (Power Word: Fortitude, Arcane Intellect, Battle Shout, Mark of the Wild, Skyfury; Blessing of
    /// the Bronze lands a different aura on each class, so it is not read here): the spell a member casts and the aura
    /// it leaves.
    struct RaidBuff { uint32 Cast; uint32 Aura; char const* Name; };
    constexpr RaidBuff RAID_BUFFS[] = { { 21562, 21562, "Power Word: Fortitude" }, { 1459, 1459, "Arcane Intellect" },
        { 6673, 6673, "Battle Shout" }, { 1126, 1126, "Mark of the Wild" }, { 462854, 462854, "Skyfury" } };

    /// The raid buffs a bot member of \a group alive on \a map can cast.
    std::array<bool, std::size(RAID_BUFFS)> CastableRaidBuffs(Group const* group, Map const* map)
    {
        std::array<bool, std::size(RAID_BUFFS)> castable = { };
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || !member->IsInWorld() || member->GetMap() != map || !member->IsAlive() || IsRealPlayer(member))
                continue;
            for (std::size_t i = 0; i < std::size(RAID_BUFFS); ++i)
                if (member->HasSpell(RAID_BUFFS[i].Cast))
                    castable[i] = true;
        }
        return castable;
    }

    /// The castable raid buffs \a member lacks, their names appended to \a names.
    uint32 MissingRaidBuffs(std::array<bool, std::size(RAID_BUFFS)> const& castable, Player const* member, std::string& names)
    {
        uint32 missing = 0;
        for (std::size_t i = 0; i < std::size(RAID_BUFFS); ++i)
            if (castable[i] && !member->HasAura(RAID_BUFFS[i].Aura))
            {
                ++missing;
                names += Trinity::StringFormat("{}{}", names.empty() ? "" : "/", RAID_BUFFS[i].Name);
            }
        return missing;
    }

    /// \a member's keystone preparation stage (`BotDungeonPrepRules::KeystonePrepStage`), what it lacks in \a detail.
    BotDungeonPrepRules::KeystonePrep MemberKeystonePrep(std::array<bool, std::size(RAID_BUFFS)> const& castable, Player* member,
        std::string& detail)
    {
        std::string buffs;
        uint32 const buffsMissing = MissingRaidBuffs(castable, member, buffs);
        std::string consumables;
        uint32 const consumablesMissing = IsRealPlayer(member) ? 0 : BotConsumables::PrePullBuffsMissing(member, consumables);
        bool const eating = BotConsumables::EatingBeforeTick(member);
        float const mana = member->GetMaxPower(POWER_MANA) > 0 ? member->GetPowerPct(POWER_MANA) : 100.0f;
        BotDungeonPrepRules::KeystonePrep const stage = BotDungeonPrepRules::KeystonePrepStage(buffsMissing, consumablesMissing,
            eating, member->GetHealthPct(), mana);
        switch (stage)
        {
            case BotDungeonPrepRules::KeystonePrep::Buffs:
                detail = member->GetName() + " lacks " + buffs;
                break;
            case BotDungeonPrepRules::KeystonePrep::Consumables:
                detail = member->GetName() + (eating ? std::string(" eating") : std::string()) + (consumables.empty() ? std::string() : " lacks " + consumables);
                break;
            case BotDungeonPrepRules::KeystonePrep::Resources:
                detail = Trinity::StringFormat("{} {:.0f}% health {:.0f}% mana", member->GetName(), member->GetHealthPct(), mana);
                break;
            default:
                break;
        }
        return stage;
    }
    /// A countdown that never reaches its end (the puller is stuck between holds) is dropped after this long.
    constexpr uint32 BOT_DUNGEON_PREPULL_STALE_MS = 30000;
    /// The pre-pull spots of a boss the guide walks into: ranged and healers this far behind the melee edge, members of a
    /// band this far apart, the height a spot may differ from the puller's hold, the arrival test, and how long past the
    /// countdown the spot holds a member not yet in combat.
    constexpr float BOT_DUNGEON_PREPULL_MELEE_BACK_YD = 2.5f;
    constexpr float BOT_DUNGEON_PREPULL_RANGED_BACK_YD = 6.0f;
    constexpr float BOT_DUNGEON_PREPULL_HEALER_BACK_YD = 9.0f;
    constexpr float BOT_DUNGEON_PREPULL_SPOT_SPACING_YD = 2.0f;
    constexpr float BOT_DUNGEON_PREPULL_SPOT_DZ = 3.0f;
    constexpr float BOT_DUNGEON_PREPULL_SPOT_ARRIVED_YD = 1.0f;
    constexpr uint32 BOT_DUNGEON_PREPULL_SPOT_GRACE_MS = 1500;
    /// The longest the puller waits, before a countdown, for the members' combat from the last pack to end.
    constexpr uint32 BOT_DUNGEON_PREPULL_SETTLE_MS = 12000;
    /// The openers' casts end this long after the countdown, so the puller's opening comes first.
    constexpr uint32 BOT_DUNGEON_PREPULL_LAND_SLACK_MS = 800;
    /// The party objects a run's placers put down, and the item
    /// each one gives - the mage's Refreshment Table (190336 in a group -> 167145
    /// -> GO 233282, Data0 167143 = Conjured Mana Bun 113509) and the warlock's
    /// Soulwell (29893 -> GO 303148, Data0 34130 -> Healthstone 5512).
    struct ConjureObject
    {
        uint32 GoEntry;
        uint32 Item;
        uint32 PlaceSpell;
        char const* Name;
    };

    constexpr ConjureObject CONJURE_OBJECTS[] =
    {
        { 233282, 113509, BotIds::CONJURE_REFRESHMENT_SPELL, "Refreshment Table" },
        { 303148, BotIds::HEALTHSTONE_ITEM, BotIds::CREATE_SOULWELL_SPELL, "Soulwell" },
    };

    constexpr uint32 CONJURE_TAKE_WALK_MS = 20000;  // a walk that never arrives is dropped
    constexpr uint32 CONJURE_TAKE_WAIT_MS = 4000;   // after the use, how long the item may take
    constexpr uint32 CONJURE_TAKE_RETRY_MS = 10000; // a use that gave nothing is tried again after this

    ConjureObject const* FindConjureObject(uint32 goEntry)
    {
        for (ConjureObject const& object : CONJURE_OBJECTS)
            if (object.GoEntry == goEntry)
                return &object;
        return nullptr;
    }
}


bool BotDungeonMgr::UpdateConjure(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    ObjectGuid const guid = bot->GetGUID();

    // Only the run's first gather: once the first pull is open (and through a
    // wipe regroup or the ending) nothing is placed, recorded or taken any more.
    if (run.Pulls || run.Wipe || run.Ending)
    {
        run.Prep.ConjureWalks.erase(guid);
        return false;
    }

    Group* const group = bot->GetGroup();
    if (!group || !bot->IsAlive())
    {
        run.Prep.ConjureWalks.erase(guid);
        return false;
    }

    float const radius = BOT_DUNGEON_CONJURE_RADIUS;

    // --- place detection: an object of ours whose creator is a member --------
    for (ConjureObject const& object : CONJURE_OBJECTS)
    {
        std::list<GameObject*> found;
        bot->GetGameObjectListWithEntryInGrid(found, object.GoEntry, radius);
        for (GameObject* const go : found)
        {
            ObjectGuid const owner = go->GetOwnerGUID();
            if (owner.IsEmpty() || run.Prep.ConjurePlaced.count(owner))
                continue;

            Player* placer = nullptr;
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (member && member->GetGUID() == owner && member->IsInWorld() && member->GetMapId() == run.MapId)
                    placer = member;
            }
            if (!placer)
                continue;

            Run::PrepState::ConjurePlacement& placed = run.Prep.ConjurePlaced[owner];
            placed.Object = go->GetGUID();
            placed.Entry = object.GoEntry;
            placed.Item = object.Item;
            placed.PlacerName = placer->GetName();

            RunRow("run", "conjure", placer, run.Group, run.InstanceId).Str("result", "placed").Str("object", object.Name)
                .UInt("go", object.GoEntry).UInt("item", object.Item).Emit();
            Announce(run, "Table", placed.PlacerName + " placed " + object.Name, 4);
        }
    }

    // --- the take ------------------------------------------------------------
    // Once the tank has left the gather, no take walk runs or starts: the follower follows.
    if (bot->IsInCombat() || TankLeftGather(bot, run))
    {
        run.Prep.ConjureWalks.erase(guid);
        return false;
    }

    std::map<ObjectGuid, Run::PrepState::ConjureWalk>::iterator walk = run.Prep.ConjureWalks.find(guid);
    if (walk == run.Prep.ConjureWalks.end())
    {
        for (std::pair<ObjectGuid const, Run::PrepState::ConjurePlacement> const& entry : run.Prep.ConjurePlaced)
        {
            Run::PrepState::ConjurePlacement const& placed = entry.second;
            std::pair<ObjectGuid, ObjectGuid> const key(guid, placed.Object);
            if (run.Prep.ConjureTaken.count(key))
                continue;

            std::map<std::pair<ObjectGuid, ObjectGuid>, uint32>::const_iterator const retry = run.Prep.ConjureRetryMs.find(key);
            if (retry != run.Prep.ConjureRetryMs.end() && getMSTimeDiff(retry->second, now) < CONJURE_TAKE_RETRY_MS)
                continue;

            GameObject* const go = bot->GetMap()->GetGameObject(placed.Object);
            if (!go || !go->isSpawned() || bot->GetDistance(go) > radius)
                continue;

            // A member that already carries the object's item has nothing to take.
            if (bot->GetItemCount(placed.Item) > 0)
                continue;

            Run::PrepState::ConjureWalk& started = run.Prep.ConjureWalks[guid];
            started.Object = placed.Object;
            started.Entry = placed.Entry;
            started.Item = placed.Item;
            started.Baseline = bot->GetItemCount(placed.Item);
            started.SinceMs = now;
            started.UsedMs = 0;
            started.PlacerName = placed.PlacerName;
            walk = run.Prep.ConjureWalks.find(guid);
            break;
        }

        if (walk == run.Prep.ConjureWalks.end())
            return false;
    }

    Run::PrepState::ConjureWalk& take = walk->second;
    std::pair<ObjectGuid, ObjectGuid> const key(guid, take.Object);
    GameObject* const go = bot->GetMap()->GetGameObject(take.Object);
    if (!go || !go->isSpawned())
    {
        run.Prep.ConjureWalks.erase(walk);
        return false;
    }

    if (!take.UsedMs)
    {
        if (getMSTimeDiff(take.SinceMs, now) >= CONJURE_TAKE_WALK_MS)
        {
            run.Prep.ConjureRetryMs[key] = now;
            run.Prep.ConjureWalks.erase(walk);
            return false;
        }

        if (!bot->IsWithinDistInMap(go, INTERACTION_DISTANCE - 1.0f))
        {
            if (movementOverridden)
                return false;

            if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE)
            {
                // The leg MovePoint would run (the same PathGenerator query) is walked by the client's
                // ground rules first; a refused leg is not launched - the take waits out CONJURE_TAKE_WALK_MS.
                PathGenerator walkPath(bot);
                walkPath.CalculatePath(go->GetPositionX(), go->GetPositionY(), go->GetPositionZ(), false);
                BotWalkValidator::Mode const walkMode = BotWalkValidator::CurrentMode();
                if (walkMode != BotWalkValidator::Mode::Off && BotWalkValidator::AppliesTo(bot)
                    && !(walkPath.GetPathType() & PATHFIND_NOPATH))
                {
                    BotWalkValidator::Result const verdict = BotWalkValidator::Validate(bot, walkPath.GetPath());
                    if (!verdict.Ok())
                    {
                        BotEvent("Group", "run", "conjure").Bot(bot).Str("result", "walk_checked")
                            .Str("verdict", walkMode == BotWalkValidator::Mode::Enforce ? "refused" : "would_refuse").UInt("go", go->GetEntry())
                            .Real("go_x", go->GetPositionX()).Real("go_y", go->GetPositionY()).Real("go_z", go->GetPositionZ())
                            .Str("why", BotWalkValidator::ReasonName(verdict.Why)).UInt("segment", verdict.Segment)
                            .Real("at_x", verdict.X).Real("at_y", verdict.Y).Real("ground_z", verdict.GroundZ).Real("line_z", verdict.LineZ).Emit();
                        if (walkMode == BotWalkValidator::Mode::Enforce)
                            return true;
                    }
                }
                if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_conjure"))
                    bot->GetMotionMaster()->MovePoint(0, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
            }
            return true;
        }

        if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
        {
            bot->GetMotionMaster()->MoveIdle();
            bot->StopMoving();
        }

        if (bot->IsNonMeleeSpellCast(false))
            return true;

        take.UsedMs = now ? now : 1;
        go->Use(bot);
        return true;
    }

    uint32 const count = bot->GetItemCount(take.Item);
    if (count > take.Baseline)
    {
        RunRow("run", "conjure", bot, run.Group, run.InstanceId).Str("result", "took").UInt("item", take.Item)
            .UInt("count", count - take.Baseline).UInt("go", take.Entry).Str("owner", take.PlacerName).Emit();
        run.Prep.ConjureTaken.insert(key);
        run.Prep.ConjureRetryMs.erase(key);
        run.Prep.ConjureWalks.erase(walk);
        return false;
    }

    if (getMSTimeDiff(take.UsedMs, now) >= CONJURE_TAKE_WAIT_MS)
    {
        // The use gave nothing (yet): stand down and try again later, so the
        // bounded hold - not this member - decides when the run moves on.
        RunRow("run", "conjure", bot, run.Group, run.InstanceId).Str("result", "no_item").UInt("item", take.Item)
            .UInt("go", take.Entry).Str("owner", take.PlacerName).UInt("spell", go->GetGOInfo()->spellCaster.spell)
            .UInt("retry_s", CONJURE_TAKE_RETRY_MS / 1000).Emit();
        // A use that gave nothing is not tried again at this gather (the 10 s retry walked the Den's healers
        // back to the Refreshment Table while the tank used the hub's Ethereal Pyre: 16-17 no_item rows each).
        // Nor is another placed object that gives the same item: its use fails the same way (a Guardian druid in Bear
        // Form gets no Conjured Mana Bun from any of a raid's Refreshment Tables), and the conjure hold would wait
        // its bound out on the walks to each one.
        run.Prep.ConjureTaken.insert(key);
        for (std::pair<ObjectGuid const, Run::PrepState::ConjurePlacement> const& entry : run.Prep.ConjurePlaced)
            if (entry.second.Item == take.Item)
                run.Prep.ConjureTaken.insert(std::make_pair(guid, entry.second.Object));
        run.Prep.ConjureWalks.erase(walk);
        return false;
    }

    return true;
}

bool BotDungeonMgr::TankLeftGather(Player const* bot, Run const& run) const
{
    if (!bot || run.Tank.IsEmpty() || run.Tank == bot->GetGUID())
        return false;
    Player const* const tank = ObjectAccessor::FindConnectedPlayer(run.Tank);
    if (!tank || !tank->IsInWorld())
        return false;
    if (tank->GetMap() != bot->GetMap())
        return true;
    float const radius = std::max(0.0f, sBotConfig->Dungeon.PartyGatherRadius);
    if (bot->GetExactDist2d(tank) > radius)
        return true;
    std::lock_guard<std::recursive_mutex> navLock(_navMutex);
    if (_navHops.count(tank->GetGUID()) || _navApproach.count(tank->GetGUID()))
        return true;
    std::map<uint32, std::vector<NavLink>>::const_iterator const links = _navLinks.find(bot->GetMapId());
    if (links != _navLinks.end())
        for (NavLink const& link : links->second)
            if (link.UseType && tank->GetExactDist(link.Ax, link.Ay, link.Az) <= link.Radius)
                return true;
    return false;
}

std::vector<std::string> BotDungeonMgr::ConjurePending(Player* bot, Run const& run) const
{
    std::vector<std::string> pending;
    Group* const group = bot->GetGroup();
    if (!group)
        return pending;

    float const radius = BOT_DUNGEON_CONJURE_RADIUS;

    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive())
            continue;

        // A placer that has not placed: alive, on the map, knows a place spell.
        if (!run.Prep.ConjurePlaced.count(member->GetGUID()))
            for (ConjureObject const& object : CONJURE_OBJECTS)
                if (member->HasSpell(object.PlaceSpell))
                {
                    pending.push_back(Trinity::StringFormat("'{}' has not placed its {}", member->GetName(), object.Name));
                    break;
                }

        // A gathered member that has not taken from a placed object.
        for (std::pair<ObjectGuid const, Run::PrepState::ConjurePlacement> const& entry : run.Prep.ConjurePlaced)
        {
            Run::PrepState::ConjurePlacement const& placed = entry.second;
            if (run.Prep.ConjureTaken.count(std::make_pair(member->GetGUID(), placed.Object)))
                continue;

            GameObject* const go = member->GetMap()->GetGameObject(placed.Object);
            if (!go || !go->isSpawned() || member->GetDistance(go) > radius)
                continue;

            if (member->GetItemCount(placed.Item) > 0)
                continue;

            ConjureObject const* const object = FindConjureObject(placed.Entry);
            pending.push_back(Trinity::StringFormat("'{}' has not taken item {} from '{}''s {}", member->GetName(),
                placed.Item, placed.PlacerName, object ? object->Name : "object"));
        }
    }

    return pending;
}

// A between-fights hold (conjure, entry quest, healer ready) keeps the party standing by choice: the guide step it
// holds is not a walk that got nowhere nor a target that stayed absent, so both of the step's give-up clocks
// (`Bot.Dungeon.GuideWalkTimeoutSeconds`) restart while it holds, as `UpdateWipe` and the leash hold do.
void BotDungeonMgr::KeepGuideClocks(Run& run, uint32 now)
{
    if (!run.Guided)
        return;
    run.Walk.GuideStepMs = now;
    run.Walk.GuideProgressMs = now;
}

bool BotDungeonMgr::ConjureHolds(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    if (run.Pulls || run.Wipe || run.Entry || run.Prep.ConjureTimedOut)
        return false;

    std::vector<std::string> const pending = ConjurePending(bot, run);
    if (pending.empty())
        return false;

    uint32 const boundMs = uint32(std::max(0, sBotConfig->Dungeon.ConjureHoldSeconds)) * 1000u;
    if (!boundMs)
        return false;

    if (!run.Prep.ConjureHoldSinceMs)
        run.Prep.ConjureHoldSinceMs = now ? now : 1;

    if (getMSTimeDiff(run.Prep.ConjureHoldSinceMs, now) < boundMs)
    {
        KeepGuideClocks(run, now);
        HoldAnchor(bot, movementOverridden);
        return true;
    }

    run.Prep.ConjureTimedOut = true;
    std::string who;
    for (std::string const& line : pending)
        who += (who.empty() ? "" : "; ") + line;
    RunRow("run", "conjure", bot, run.Group, run.InstanceId).Str("result", "waited").UInt("seconds", boundMs / 1000)
        .Str("pending", who).Emit();
    return false;
}

float BotDungeonMgr::HealerManaFloor(Player* bot, Run const& run, std::string& outName) const
{
    float floor = 100.0f;
    outName.clear();
    Group* const group = bot->GetGroup();
    if (!group)
        return floor;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive()
            || !sBotRotationMgr->IsPartyHealer(member) || member->GetMaxPower(POWER_MANA) <= 0)
            continue;
        float const pct = member->GetPowerPct(POWER_MANA);
        if (pct < floor)
        {
            floor = pct;
            outName = member->GetName();
        }
    }
    return floor;
}

bool BotDungeonMgr::HealerRegainsNoMana(Player const* healer)
{
    if (!healer || healer->GetMaxPower(POWER_MANA) <= 0)
        return false;
    return BotDungeonPrepRules::HealerRegainsNoMana(healer->GetPowerPct(POWER_MANA), healer->GetHealthPct(),
        sBotQuestMgr->IsDrinking(healer), BotConsumables::Count(healer, BotConsumables::Category::Drink));
}

bool BotDungeonMgr::HealerReadyHolds(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    if (run.Wipe || run.Entry || run.Ending || run.Prep.HealerHoldSpentPull == run.Pulls)
        return false;

    Group* const group = bot->GetGroup();
    if (!group)
        return false;

    // Only between fights: any member in combat (a pack still on the party, a patrol) ends the question.
    std::vector<Player*> waiting;
    std::vector<Player*> dry;
    std::size_t healers = 0;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive())
            continue;
        if (member->IsInCombat())
        {
            run.Prep.HealerHoldSinceMs = 0;
            return false;
        }
        if (IsRealPlayer(member) || !sBotRotationMgr->IsPartyHealer(member))
            continue;
        ++healers;
        if (!sBotRotationMgr->IsReadyForCombat(member))
        {
            // A healer short on mana that carries no drink and is not drinking does not regain it in a hold: the
            // party pulls, as players do with a healer who has nothing to drink.
            if (HealerRegainsNoMana(member))
            {
                dry.push_back(member);
                continue;
            }
            waiting.push_back(member);
        }
    }
    if (!dry.empty() && run.Prep.HealerDryLoggedPull != run.Pulls)
    {
        run.Prep.HealerDryLoggedPull = run.Pulls;
        std::string who;
        for (Player* const member : dry)
            who += Trinity::StringFormat("{}{} {:.0f}% mana", who.empty() ? "" : ", ", member->GetName(), member->GetPowerPct(POWER_MANA));
        RunRow("pull", "healer_hold", bot, run.Group, run.InstanceId).Str("result", "not_held").Str("why", "no_drink")
            .UInt("pull_n", run.Pulls).Str("healers", who).Emit();
    }

    // A raid's healers cover one another: the raid waits only while most of them are not ready, a party for each.
    if (group->isRaidGroup() && waiting.size() * 2 <= healers)
        waiting.clear();
    std::size_t const lowMana = waiting.size();

    // A member lacking a raid buff (RAID_BUFFS) that a bot in the group can cast holds the pull until it is recast, as
    // after a wipe.
    std::array<bool, std::size(RAID_BUFFS)> const castable = CastableRaidBuffs(group, bot->GetMap());
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive())
            continue;
        std::string names;
        if (MissingRaidBuffs(castable, member, names) && std::find(waiting.begin(), waiting.end(), member) == waiting.end())
            waiting.push_back(member);
    }

    auto const describe = [&waiting]()
    {
        std::string who;
        for (Player* const member : waiting)
            who += Trinity::StringFormat("{}{} {:.0f}% mana {:.0f}% health", who.empty() ? "" : ", ", member->GetName(),
                member->GetPowerPct(POWER_MANA), member->GetHealthPct());
        return who;
    };

    if (waiting.empty())
    {
        if (run.Prep.HealerHoldSinceMs)
        {
            RunRow("pull", "healer_hold", bot, run.Group, run.InstanceId).Str("result", "ready").UInt("pull_n", run.Pulls)
                .Real("seconds", getMSTimeDiff(run.Prep.HealerHoldSinceMs, now) / 1000.0).Emit();
            if (run.Prep.HealerAnnouncedPull == run.Pulls && !run.Prep.HealerAnnounceEnded)
            {
                Announce(run, "Waiting", "ready", 3, true);
                run.Prep.HealerAnnounceEnded = true;
            }
            run.Prep.HealerHoldSinceMs = 0;
        }
        return false;
    }

    if (!run.Prep.HealerHoldSinceMs)
    {
        std::string drinking;
        for (std::size_t i = 0; i < waiting.size() && i < 3; ++i)
        {
            // A healer past its `ready` row is waited on for whichever of mana and health is lower.
            Player* const member = waiting[i];
            float const mana = member->GetPowerPct(POWER_MANA);
            float const health = member->GetHealthPct();
            if (i >= lowMana)
                drinking += Trinity::StringFormat("{}{} needs a buff", i ? ", " : "", member->GetName());
            else if (mana <= health)
                drinking += Trinity::StringFormat("{}{} low on mana ({:.0f}%)", i ? ", " : "", member->GetName(), mana);
            else
                drinking += Trinity::StringFormat("{}{} low on health ({:.0f}%)", i ? ", " : "", member->GetName(), health);
        }
        if (waiting.size() > 3)
            drinking += Trinity::StringFormat(" (+{} more)", waiting.size() - 3);
        if (run.Prep.HealerAnnouncedPull != run.Pulls)
        {
            Announce(run, "Waiting", std::move(drinking), 3, true);
            run.Prep.HealerAnnouncedPull = run.Pulls;
            run.Prep.HealerAnnounceEnded = false;
        }
        run.Prep.HealerHoldSinceMs = now ? now : 1;
        RunRow("pull", "healer_hold", bot, run.Group, run.InstanceId).Str("result", "held").UInt("pull_n", run.Pulls)
            .UInt("healers", waiting.size()).Str("waiting", describe()).Emit();
    }

    if (getMSTimeDiff(run.Prep.HealerHoldSinceMs, now) < BOT_DUNGEON_HEALER_HOLD_MS)
    {
        KeepGuideClocks(run, now);
        HoldAnchor(bot, movementOverridden);
        return true;
    }

    RunRow("pull", "healer_hold", bot, run.Group, run.InstanceId).Str("result", "gave_up").UInt("pull_n", run.Pulls)
        .UInt("seconds", BOT_DUNGEON_HEALER_HOLD_MS / 1000).Str("waiting", describe()).Emit();
    if (run.Prep.HealerAnnouncedPull == run.Pulls && !run.Prep.HealerAnnounceEnded)
    {
        Announce(run, "Waiting", "pulling anyway", 3, true);
        run.Prep.HealerAnnounceEnded = true;
    }
    run.Prep.HealerHoldSinceMs = 0;
    run.Prep.HealerHoldSpentPull = run.Pulls;
    return false;
}

bool BotDungeonMgr::PrePullHolds(Player* bot, Run& run, Creature* boss, uint32 now, bool movementOverridden)
{
    if (run.Wipe || run.Ending || run.Prep.PrePullDone == boss->GetGUID())
        return false;

    Group* const group = bot->GetGroup();
    if (!group)
        return false;

    auto const clear = [&run]()
    {
        run.Prep.PrePullBoss = ObjectGuid::Empty;
        run.Prep.PrePullStartMs = 0;
        run.Prep.PrePullEndMs = 0;
        run.Prep.PrePullLandMs = 0;
    };

    // A fight on the party ends the phase: the pull goes ahead as the fight stands.
    uint32 members = 0;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        if (!member || !member->IsInWorld() || member->GetMapId() != run.MapId || !member->IsAlive())
            continue;
        ++members;
        if (member->IsInCombat())
        {
            // Before the countdown, a member still in combat from the last pack (its combat outlasts the pack by a few
            // seconds) is waited for at the hold, bounded: the walk on would carry the puller into the boss's radius.
            bool const counting = run.Prep.PrePullBoss == boss->GetGUID() && run.Prep.PrePullEndMs;
            if (!counting && !boss->IsInCombat())
            {
                if (run.Prep.PrePullSettleBoss != boss->GetGUID())
                {
                    run.Prep.PrePullSettleBoss = boss->GetGUID();
                    run.Prep.PrePullSettleMs = now ? now : 1;
                    RunRow("pull", "prepull", bot, run.Group, run.InstanceId).Str("result", "settling")
                        .UInt("entry", boss->GetEntry()).Str("name", boss->GetName()).Str("member", member->GetName()).Emit();
                }
                if (getMSTimeDiff(run.Prep.PrePullSettleMs, now) < BOT_DUNGEON_PREPULL_SETTLE_MS)
                {
                    KeepGuideClocks(run, now);
                    HoldAnchor(bot, movementOverridden);
                    return true;
                }
            }
            if (counting || run.Prep.PrePullSettleBoss == boss->GetGUID())
                RunRow("pull", "prepull", bot, run.Group, run.InstanceId).Str("result", "aborted").Str("why", "in_combat")
                    .UInt("entry", boss->GetEntry()).Str("name", boss->GetName()).Str("member", member->GetName())
                    .Real("seconds", getMSTimeDiff(run.Prep.PrePullStartMs, now) / 1000.0).Emit();
            run.Prep.PrePullDone = boss->GetGUID();
            clear();
            return false;
        }
    }

    if (run.Prep.PrePullBoss != boss->GetGUID() || !run.Prep.PrePullEndMs
        || getMSTimeDiff(run.Prep.PrePullStartMs, now) >= BOT_DUNGEON_PREPULL_STALE_MS)
    {
        run.Prep.PrePullBoss = boss->GetGUID();
        run.Prep.PrePullStartMs = now ? now : 1;
        run.Prep.PrePullSpots.clear();
        run.Prep.PrePullEndMs = run.Prep.PrePullStartMs + BOT_DUNGEON_PREPULL_COUNTDOWN_S * IN_MILLISECONDS;
        // The puller's opening at the countdown's end puts the boss, and with the encounter the raid, in combat: the openers
        // land just after it.
        float const walkYd = std::max(0.0f, bot->GetExactDist2d(boss) - bot->GetMeleeRange(boss));
        run.Prep.PrePullLandMs = BotPrePull::LandMs(run.Prep.PrePullStartMs, BOT_DUNGEON_PREPULL_COUNTDOWN_S * IN_MILLISECONDS,
            BOT_DUNGEON_PREPULL_LAND_SLACK_MS);

        // The group countdown a player sees (`/countdown`): the same timer a member's own countdown starts.
        group->StartCountdown(CountdownTimerType::PlayerCountdown, Seconds(BOT_DUNGEON_PREPULL_COUNTDOWN_S));
        WorldPackets::Misc::StartTimer timer;
        timer.Type = CountdownTimerType::PlayerCountdown;
        timer.TotalTime = Seconds(BOT_DUNGEON_PREPULL_COUNTDOWN_S);
        timer.TimeLeft = Seconds(BOT_DUNGEON_PREPULL_COUNTDOWN_S);
        timer.PlayerGuid = bot->GetGUID();
        group->BroadcastPacket(timer.Write(), false);

        RunRow("pull", "prepull", bot, run.Group, run.InstanceId).Str("result", "started").UInt("entry", boss->GetEntry())
            .Str("name", boss->GetName()).Str("guid", boss->GetGUID().ToString()).UInt("countdown_s", BOT_DUNGEON_PREPULL_COUNTDOWN_S)
            .UInt("land_ms", run.Prep.PrePullLandMs - run.Prep.PrePullStartMs).Real("walk_yd", walkYd).UInt("members", members).Emit();
        Announce(run, "Pull", Trinity::StringFormat("{} pulls {} in {}", bot->GetName(), boss->GetName(), BOT_DUNGEON_PREPULL_COUNTDOWN_S), 2);
        TC_LOG_INFO("bots", "Bot '{}' pre-pull: countdown {} s on {} '{}' ({} members), openers land {} ms after it starts",
            bot->GetName(), BOT_DUNGEON_PREPULL_COUNTDOWN_S, boss->GetEntry(), boss->GetName(), members,
            run.Prep.PrePullLandMs - run.Prep.PrePullStartMs);
    }

    if (int32(now - run.Prep.PrePullEndMs) < 0)
    {
        KeepGuideClocks(run, now);
        // A boss the guide walks into: the puller takes its own spot on the edge with the members.
        if (!run.Prep.PrePullWalkIn || movementOverridden || !PrePullOwnsMovement(bot))
            HoldAnchor(bot, movementOverridden);
        return true;
    }

    // The countdown is over: the puller opens on the boss; `PrePullLandMs` stays for the openers until the fight is on.
    RunRow("pull", "prepull", bot, run.Group, run.InstanceId).Str("result", "pull").UInt("entry", boss->GetEntry())
        .Str("name", boss->GetName()).Real("seconds", getMSTimeDiff(run.Prep.PrePullStartMs, now) / 1000.0)
        .Real("boss_yd", bot->GetExactDist2d(boss)).Emit();
    TC_LOG_INFO("bots", "Bot '{}' pre-pull: countdown over, pulling {} '{}'", bot->GetName(), boss->GetEntry(), boss->GetName());
    run.Prep.PrePullDone = boss->GetGUID();
    run.Prep.PrePullEndMs = 0;
    return false;
}

bool BotDungeonMgr::PrePullOwnsMovement(Player* bot)
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive() || bot->IsInCombat() || !bot->GetMap() || !bot->GetMap()->IsDungeon())
        return false;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || !entry.Member() || entry->MapId != bot->GetMapId())
        return false;
    Run& run = *entry;
    uint32 const now = getMSTime();
    if (!run.Prep.PrePullWalkIn || run.Prep.PrePullBoss.IsEmpty() || !run.Prep.PrePullEndMs || run.Wipe || run.Ending
        || int32(now - run.Prep.PrePullEndMs) > int32(BOT_DUNGEON_PREPULL_SPOT_GRACE_MS))
        return false;
    Creature* const boss = ObjectAccessor::GetCreature(*bot, run.Prep.PrePullBoss);
    if (!boss || !boss->IsAlive() || boss->IsInCombat())
        return false;

    auto spot = run.Prep.PrePullSpots.find(bot->GetGUID());
    if (spot == run.Prep.PrePullSpots.end())
    {
        // The member's band: the tanks on the edge (the puller in the middle), so the bosses' first threat is theirs, then
        // melee, ranged and healers a few yards further back; its place in the band is its slot among the members of its
        // band, alternating either side of the puller's bearing.
        bool const puller = run.Tank == bot->GetGUID();
        char const* const role = puller ? "tank" : MemberRole(bot);
        float const backYd = !strcmp(role, "tank") ? 0.0f : !strcmp(role, "melee") ? BOT_DUNGEON_PREPULL_MELEE_BACK_YD
            : !strcmp(role, "healer") ? BOT_DUNGEON_PREPULL_HEALER_BACK_YD : BOT_DUNGEON_PREPULL_RANGED_BACK_YD;
        uint32 slot = 0;
        if (Group* const group = bot->GetGroup(); group && !puller)
        {
            if (!strcmp(role, "tank"))
                slot = 1;
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (member == bot)
                    break;
                if (!member || member->GetGUID() == run.Tank)
                    continue;
                if (!strcmp(MemberRole(member), role))
                    ++slot;
            }
        }

        float const cx = run.Prep.PrePullCentreX;
        float const cy = run.Prep.PrePullCentreY;
        float const holdR = std::hypot(run.Prep.PrePullHoldX - cx, run.Prep.PrePullHoldY - cy);
        float const bearing = std::atan2(run.Prep.PrePullHoldY - cy, run.Prep.PrePullHoldX - cx);
        int32 const side = (slot % 2) ? -1 : 1;
        float const offsetYd = float((slot + 1) / 2) * BOT_DUNGEON_PREPULL_SPOT_SPACING_YD * float(side);
        float const angle = bearing + (holdR > 1.0f ? offsetYd / holdR : 0.0f);
        Map* const map = bot->GetMap();

        // Inward from the hold's radius along the member's bearing while the spot stays clear of every un-engaged
        // creature's aggro radius and its margin (`ClearOfUnengaged`), then back by the band's yards.
        std::array<float, 3> best = { run.Prep.PrePullHoldX, run.Prep.PrePullHoldY, run.Prep.PrePullHoldZ };
        bool found = false;
        float edgeR = holdR;
        for (float r = holdR; r >= 2.0f; r -= 1.0f)
        {
            float const x = cx + std::cos(angle) * r;
            float const y = cy + std::sin(angle) * r;
            float const z = map->GetHeight(bot->GetPhaseShift(), x, y, run.Prep.PrePullHoldZ + 4.0f, true, 10.0f);
            if (!std::isfinite(z) || z <= INVALID_HEIGHT || std::fabs(z - run.Prep.PrePullHoldZ) > BOT_DUNGEON_PREPULL_SPOT_DZ)
                break;
            Creature* nearest = nullptr;
            float margin = 0.0f;
            if (!ClearOfUnengaged(bot, run, x, y, z, nearest, margin))
                break;
            edgeR = r;
            found = true;
        }
        if (found)
        {
            float const r = std::min(holdR, edgeR + backYd);
            float const x = cx + std::cos(angle) * r;
            float const y = cy + std::sin(angle) * r;
            float const z = map->GetHeight(bot->GetPhaseShift(), x, y, run.Prep.PrePullHoldZ + 4.0f, true, 10.0f);
            if (std::isfinite(z) && z > INVALID_HEIGHT)
                best = { x, y, z };
        }
        spot = run.Prep.PrePullSpots.emplace(bot->GetGUID(), best).first;
        RunRow("pull", "prepull_spot", bot, run.Group, run.InstanceId).Str("role", role).UInt("slot", slot)
            .Bool("found", found).Real("centre_yd", std::hypot(best[0] - cx, best[1] - cy)).Real("hold_centre_yd", holdR)
            .Real("boss_yd", boss->GetExactDist2d(best[0], best[1])).Real("walk_yd", bot->GetExactDist2d(best[0], best[1]))
            .Real("x", best[0]).Real("y", best[1]).Real("z", best[2]).Emit();
    }

    std::array<float, 3> const& at = spot->second;
    MotionMaster* const motion = bot->GetMotionMaster();
    if (bot->GetExactDist2d(at[0], at[1]) > BOT_DUNGEON_PREPULL_SPOT_ARRIVED_YD)
    {
        if ((motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE || !bot->isMoving())
            && BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_prepull_spot"))
            motion->MovePoint(0, at[0], at[1], at[2], true);
    }
    else
    {
        MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        if (active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE || active == CHASE_MOTION_TYPE)
        {
            motion->MoveIdle();
            bot->StopMoving();
        }
        BotAI::FaceForAction(bot, boss);
    }
    return true;
}

bool BotDungeonMgr::PrePullOf(Player* bot, ObjectGuid& boss, uint32& landMs) const
{
    BotRunRef const run = BotRunRef::OfBot(bot->GetGUID());
    if (!run || run->Prep.PrePullBoss.IsEmpty() || !run->Prep.PrePullLandMs)
        return false;
    if (int32(getMSTime() - run->Prep.PrePullLandMs) > 2000)
        return false;
    boss = run->Prep.PrePullBoss;
    landMs = run->Prep.PrePullLandMs;
    return true;
}

bool BotDungeonMgr::NextBossOf(Player* bot, float& distanceYd, uint32& bossEntry) const
{
    BotRunRef const run = BotRunRef::OfBot(bot->GetGUID());
    if (!run || !run->Guided || !run->Pull.NextBossKnown)
        return false;
    bossEntry = run->Pull.NextBossEntry;
    distanceYd = run->Pull.NextBossHasPoint && bot->GetMapId() == run->MapId
        ? bot->GetExactDist2d(run->Pull.NextBossX, run->Pull.NextBossY) : 0.0f;
    return true;
}

Creature* BotDungeonMgr::PendingEntryQuest(Player* member, Run const& run, uint32& outQuest) const
{
    outQuest = 0;
    if (!member || !member->IsInWorld() || !member->IsAlive() || member->GetMapId() != run.MapId)
        return nullptr;

    std::map<uint32, std::vector<EntryQuest>>::const_iterator const rows = _entryQuests.find(run.MapId);
    if (rows == _entryQuests.end())
        return nullptr;

    for (EntryQuest const& row : rows->second)
    {
        if (member->GetQuestStatus(row.QuestId) == QUEST_STATUS_REWARDED || member->IsQuestRewarded(row.QuestId))
            continue;
        if (!sObjectMgr->GetQuestTemplate(row.QuestId))
            continue;
        Creature* const giver = member->FindNearestCreature(row.GiverEntry, BOT_DUNGEON_ENTRY_QUEST_RADIUS, true);
        if (!giver)
            continue;
        outQuest = row.QuestId;
        return giver;
    }
    return nullptr;
}

bool BotDungeonMgr::UpdateEntryQuests(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    ObjectGuid const guid = bot->GetGUID();

    if (run.Pulls || run.Wipe || run.Ending || run.Entry || _entryQuests.empty() || bot->IsInCombat()
        || run.Prep.EntryQuestDone.count(guid))
    {
        run.Prep.EntryQuestWalks.erase(guid);
        return false;
    }

    uint32 questId = 0;
    Creature* const giver = PendingEntryQuest(bot, run, questId);
    if (!giver)
    {
        std::map<ObjectGuid, uint32>::iterator const walk = run.Prep.EntryQuestWalks.find(guid);
        run.Prep.EntryQuestDone.insert(guid);
        if (walk != run.Prep.EntryQuestWalks.end())
        {
            RunRow("run", "entry_quest", bot, run.Group, run.InstanceId).Str("result", "done")
                .Real("seconds", getMSTimeDiff(walk->second, now) / 1000.0).Emit();
            run.Prep.EntryQuestWalks.erase(walk);
        }
        return false;
    }

    std::map<ObjectGuid, uint32>::iterator walk = run.Prep.EntryQuestWalks.find(guid);
    if (walk == run.Prep.EntryQuestWalks.end())
    {
        walk = run.Prep.EntryQuestWalks.emplace(guid, now ? now : 1).first;
        RunRow("run", "entry_quest", bot, run.Group, run.InstanceId).Str("result", "walk").UInt("quest", questId)
            .UInt("giver", giver->GetEntry()).Real("distance", bot->GetDistance(giver)).Emit();
    }

    if (getMSTimeDiff(walk->second, now) >= BOT_DUNGEON_ENTRY_QUEST_WALK_MS)
    {
        RunRow("run", "entry_quest", bot, run.Group, run.InstanceId).Str("result", "timeout").UInt("quest", questId)
            .UInt("giver", giver->GetEntry()).Real("distance", bot->GetDistance(giver)).Emit();
        run.Prep.EntryQuestDone.insert(guid);
        run.Prep.EntryQuestWalks.erase(walk);
        return false;
    }

    if (!bot->IsWithinDistInMap(giver, INTERACTION_DISTANCE - 1.0f))
    {
        if (movementOverridden)
            return false;
        if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE)
            if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_entry_quest"))
                bot->GetMotionMaster()->MovePoint(0, giver->GetPositionX(), giver->GetPositionY(), giver->GetPositionZ());
        return true;
    }

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
    {
        bot->GetMotionMaster()->MoveIdle();
        bot->StopMoving();
    }

    QuestStatus const before = bot->GetQuestStatus(questId);
    QuestStatus const after = BotQuestMgr::TakeQuestFromGiver(bot, giver, questId);
    if (before == QUEST_STATUS_NONE && after != QUEST_STATUS_NONE)
        RunRow("run", "entry_quest", bot, run.Group, run.InstanceId).Str("result", "accepted").UInt("quest", questId)
            .UInt("giver", giver->GetEntry()).Real("seconds", getMSTimeDiff(walk->second, now) / 1000.0).Emit();
    if (after == QUEST_STATUS_REWARDED)
        RunRow("run", "entry_quest", bot, run.Group, run.InstanceId).Str("result", "turned_in").UInt("quest", questId)
            .UInt("giver", giver->GetEntry()).Real("seconds", getMSTimeDiff(walk->second, now) / 1000.0).Emit();
    return true;
}

bool BotDungeonMgr::EntryQuestHolds(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    if (run.Pulls || run.Wipe || run.Entry || run.Prep.EntryQuestTimedOut || _entryQuests.empty())
        return false;

    Group* const group = bot->GetGroup();
    if (!group)
        return false;

    std::string pending;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const member = reference.GetSource();
        uint32 questId = 0;
        if (!member || run.Prep.EntryQuestDone.count(member->GetGUID()) || !PendingEntryQuest(member, run, questId))
            continue;
        pending += (pending.empty() ? "" : "; ") + member->GetName();
    }

    if (pending.empty())
        return false;

    if (!run.Prep.EntryQuestHoldSinceMs)
        run.Prep.EntryQuestHoldSinceMs = now ? now : 1;

    if (getMSTimeDiff(run.Prep.EntryQuestHoldSinceMs, now) < BOT_DUNGEON_ENTRY_QUEST_HOLD_MS)
    {
        KeepGuideClocks(run, now);
        HoldAnchor(bot, movementOverridden);
        return true;
    }

    run.Prep.EntryQuestTimedOut = true;
    RunRow("run", "entry_quest", bot, run.Group, run.InstanceId).Str("result", "waited")
        .UInt("seconds", BOT_DUNGEON_ENTRY_QUEST_HOLD_MS / 1000).Str("pending", pending).Emit();
    return false;
}

bool BotDungeonMgr::KeystonePrepHoldsConsumables(Run const& run, Map const* map)
{
    if (!map || map->GetId() != run.MapId || map->GetDifficultyID() != DIFFICULTY_MYTHIC || run.Pulls || run.Wipe || run.Ending)
        return false;
    if (run.Keystone.KeyPhase == KEYSTONE_NONE)
        return true;
    return run.Keystone.KeyPhase == KEYSTONE_GATHER && !run.Keystone.KeyPrepGaveUp
        && !BotDungeonPrepRules::KeystoneConsumablesOpen(BotDungeonPrepRules::KeystonePrep(run.Keystone.KeyPrepStage));
}

bool BotDungeonMgr::UpdateKeystone(Player* bot, Run& run, uint32 now, bool movementOverridden)
{
    if (run.Keystone.KeyPhase == KEYSTONE_DONE || run.Keystone.KeyPhase == KEYSTONE_SKIPPED || run.Entry || run.Ending)
        return false;

    InstanceMap* const map = bot->IsInWorld() && bot->GetMap() ? bot->GetMap()->ToInstanceMap() : nullptr;
    Group* const group = bot->GetGroup();
    if (!map || !group || map->GetId() != run.MapId)
        return false;

    auto const skip = [&](char const* why, std::string const& detail)
    {
        run.Keystone.KeyPhase = KEYSTONE_SKIPPED;
        RunRow("run", "keystone", bot, run.Group, run.InstanceId).Str("result", "skipped").Str("why", why).Str("detail", detail).Emit();
        TC_LOG_INFO("bots", "Bot '{}' keystone: no keystone start in this run ({}): {}", bot->GetName(), why, detail);
        return false;
    };

    // The keystone is in: the challenge mode's own countdown holds the party at the start, and the run goes on once
    // its timer runs.
    if (ChallengeModeRun const* const challenge = map->GetChallengeModeRun())
    {
        if (challenge->GetState() == ChallengeModeRunState::Countdown)
        {
            if (run.Keystone.KeyPhase != KEYSTONE_INSERTED)
            {
                run.Keystone.KeyPhase = KEYSTONE_INSERTED;
                run.Keystone.KeyPhaseMs = now ? now : 1;
            }
            KeepGuideClocks(run, now);
            HoldAnchor(bot, movementOverridden);
            return true;
        }

        run.Keystone.KeyPhase = KEYSTONE_DONE;
        KeystoneAffixes const& affixes = challenge->GetAffixes();
        std::string const affixText = Trinity::StringFormat("{} {} {} {}", affixes[0], affixes[1], affixes[2], affixes[3]);
        Player const* const holder = ObjectAccessor::GetPlayer(*bot, challenge->GetKeystoneOwner());
        RunRow("run", "keystone", bot, run.Group, run.InstanceId).Str("result", "running")
            .UInt("challenge_mode", challenge->GetChallengeMode()->ID).UInt("level", challenge->GetLevel()).Str("affixes", affixText)
            .UInt("elapsed_ms", challenge->GetElapsedMs()).UInt("limit_s", challenge->GetTimeLimitMs() / IN_MILLISECONDS)
            .UInt("difficulty", uint32(map->GetDifficultyID())).Str("holder", holder ? holder->GetName() : challenge->GetKeystoneOwner().ToString())
            .Real("seconds", run.Keystone.KeyPhaseMs ? getMSTimeDiff(run.Keystone.KeyPhaseMs, now) / 1000.0 : 0.0).Emit();
        TC_LOG_INFO("bots", "Bot '{}' keystone: challenge mode {} +{} running (affixes {}), elapsed {} ms of {} s, difficulty {}; the run goes on to its first pull",
            bot->GetName(), challenge->GetChallengeMode()->ID, challenge->GetLevel(), affixText, challenge->GetElapsedMs(),
            challenge->GetTimeLimitMs() / IN_MILLISECONDS, uint32(map->GetDifficultyID()));
        return false;
    }

    if (run.Keystone.KeyPhase == KEYSTONE_INSERTED)
        return skip("challenge_gone", "the instance holds no keystone run after the insert");

    if (map->GetDifficultyID() != DIFFICULTY_MYTHIC)
    {
        run.Keystone.KeyPhase = KEYSTONE_SKIPPED;
        return false;
    }

    if (run.Pulls || run.Wipe)
        return skip("pulled", Trinity::StringFormat("pulls {}, wipe {}", run.Pulls, run.Wipe ? 1 : 0));

    if (run.Keystone.KeyPhase == KEYSTONE_NONE)
    {
        // The holder: the member whose keystone is for this dungeon, the highest level when several are.
        Player* holder = nullptr;
        uint32 holderLevel = 0;
        uint32 holderChallengeMode = 0;
        std::string keys;
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (!member || !member->IsInWorld() || member->GetMap() != map)
                continue;
            Item const* const keystone = member->GetItemByEntry(MYTHIC_KEYSTONE_ITEM_ID);
            if (!keystone)
                continue;
            uint32 const challengeModeId = keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_MAP_CHALLENGE_MODE_ID);
            uint32 const level = keystone->GetModifier(ITEM_MODIFIER_CHALLENGE_KEYSTONE_LEVEL);
            keys += Trinity::StringFormat("{}{} {} +{}", keys.empty() ? "" : "; ", member->GetName(), challengeModeId, level);
            MapChallengeModeEntry const* const challengeMode = sMapChallengeModeStore.LookupEntry(challengeModeId);
            if (!challengeMode || uint32(challengeMode->MapID) != map->GetId() || level < 2 || level <= holderLevel)
                continue;
            holder = member;
            holderLevel = level;
            holderChallengeMode = challengeModeId;
        }
        if (!holder)
            return skip("no_keystone", keys.empty() ? std::string("no member holds a Mythic Keystone") : "keystones: " + keys);

        GameObject* const font = bot->FindNearestGameObjectOfType(GAMEOBJECT_TYPE_KEYSTONE_RECEPTACLE, BOT_DUNGEON_KEYSTONE_FONT_SEARCH_YD);
        if (!font)
            return skip("no_font", Trinity::StringFormat("no Font of Power (gameobject type {}) within {:.0f} yd of {:.1f} {:.1f} {:.1f}",
                uint32(GAMEOBJECT_TYPE_KEYSTONE_RECEPTACLE), BOT_DUNGEON_KEYSTONE_FONT_SEARCH_YD, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()));

        run.Keystone.KeyPhase = KEYSTONE_GATHER;
        run.Keystone.KeyHolder = holder->GetGUID();
        run.Keystone.KeyFont = font->GetGUID();
        run.Keystone.KeyChallengeMode = holderChallengeMode;
        run.Keystone.KeyLevel = holderLevel;
        run.Keystone.KeyPhaseMs = now ? now : 1;
        run.Keystone.KeyReady.clear();
        run.Keystone.KeyAnswered.clear();
        run.Keystone.KeyDrinkSinceMs = 0;
        run.Keystone.KeyPrepStage = uint8(BotDungeonPrepRules::KeystonePrep::Buffs);
        run.Keystone.KeyPrepSinceMs = 0;
        run.Keystone.KeyPrepStageMs = 0;
        run.Keystone.KeyPrepGaveUp = false;
        RunRow("run", "keystone", bot, run.Group, run.InstanceId).Str("result", "holder").Str("holder", holder->GetName())
            .UInt("challenge_mode", holderChallengeMode).UInt("level", holderLevel).UInt("font", font->GetEntry())
            .Str("font_guid", font->GetGUID().ToString()).Real("font_yd", bot->GetExactDist2d(font)).Str("keys", keys).Emit();
        TC_LOG_INFO("bots", "Bot '{}' keystone: holder '{}' with keystone {} +{} (keys: {}); Font of Power {} at {:.1f} {:.1f} {:.1f}, {:.1f} yd away",
            bot->GetName(), holder->GetName(), holderChallengeMode, holderLevel, keys, font->GetEntry(), font->GetPositionX(),
            font->GetPositionY(), font->GetPositionZ(), bot->GetExactDist2d(font));
        if (MapChallengeModeEntry const* const challengeMode = sMapChallengeModeStore.LookupEntry(holderChallengeMode))
            Announce(run, "Key", Trinity::StringFormat("{} has the key: {} +{}", holder->GetName(), challengeMode->Name[DEFAULT_LOCALE], holderLevel), 2);
    }

    static char const* const PhaseNames[] = { "none", "gather", "ready_check", "countdown", "inserted", "done", "skipped" };
    // The gathered party's preparation has its own bound on top of the phase's.
    uint32 const phaseBoundMs = BOT_DUNGEON_KEYSTONE_PHASE_MS
        + (run.Keystone.KeyPhase == KEYSTONE_GATHER && run.Keystone.KeyPrepSinceMs ? BOT_DUNGEON_KEYSTONE_PREP_MS : 0);
    if (getMSTimeDiff(run.Keystone.KeyPhaseMs, now) >= phaseBoundMs)
        return skip("timeout", Trinity::StringFormat("phase {} took {} s", PhaseNames[run.Keystone.KeyPhase], phaseBoundMs / IN_MILLISECONDS));

    Player* const holder = ObjectAccessor::GetPlayer(*bot, run.Keystone.KeyHolder);
    GameObject* const font = map->GetGameObject(run.Keystone.KeyFont);
    if (!holder || holder->GetMap() != map || !font)
        return skip("holder_gone", !font ? std::string("the Font of Power is gone") : std::string("the holder left the instance"));

    ObjectGuid const guid = bot->GetGUID();

    // Each member answers the leader's ready check from its own session: ready when it has every party buff the group
    // can give, its carried consumables' buffs and full health and mana (or the preparation's bound ran out).
    if (run.Keystone.KeyPhase == KEYSTONE_READY && group->IsReadyCheckStarted() && !run.Keystone.KeyReady.count(guid)
        && !run.Keystone.KeyAnswered.count(guid) && bot->IsAlive() && !bot->IsInCombat())
    {
        std::string lacking;
        bool const ready = MemberKeystonePrep(CastableRaidBuffs(group, map), bot, lacking) == BotDungeonPrepRules::KeystonePrep::Ready
            || run.Keystone.KeyPrepGaveUp;
        WorldPackets::Party::ReadyCheckResponseClient response((WorldPacket(CMSG_READY_CHECK_RESPONSE)));
        response.IsReady = ready;
        bot->GetSession()->HandleReadyCheckResponseOpcode(response);
        run.Keystone.KeyAnswered.insert(guid);
        if (ready)
            run.Keystone.KeyReady.insert(guid);
        RunRow("run", "keystone", bot, run.Group, run.InstanceId).Str("result", ready ? "ready" : "not_ready").Str("lacking", lacking)
            .Real("font_yd", bot->GetExactDist2d(font)).Emit();
    }

    // A gathered member short of health or mana tops it up from its bags once the party is buffed and fed.
    if (run.Keystone.KeyPhase == KEYSTONE_GATHER && run.Keystone.KeyPrepSinceMs && !run.Keystone.KeyPrepGaveUp
        && run.Keystone.KeyPrepStage >= uint8(BotDungeonPrepRules::KeystonePrep::Resources) && !IsRealPlayer(bot)
        && bot->IsAlive() && !bot->IsInCombat() && bot->IsStandState() && !bot->IsNonMeleeSpellCast(false))
    {
        uint32 itemEntry = 0;
        uint32 spellId = 0;
        if (bot->GetMaxPower(POWER_MANA) > 0 && bot->GetPowerPct(POWER_MANA) < BotDungeonPrepRules::KEYSTONE_FULL_PCT
            && !sBotQuestMgr->IsDrinking(bot) && BotConsumables::Count(bot, BotConsumables::Category::Drink))
            BotConsumables::Use(bot, BotConsumables::Category::Drink, false, itemEntry, spellId);
        else if (bot->GetHealthPct() < BotDungeonPrepRules::KEYSTONE_FULL_PCT && !sBotQuestMgr->IsEating(bot)
            && BotConsumables::Count(bot, BotConsumables::Category::Food))
            BotConsumables::Use(bot, BotConsumables::Category::Food, false, itemEntry, spellId);
    }

    // The group leader drives the phase (the puller when the leader is not on the map).
    Player* const leader = ObjectAccessor::GetPlayer(*bot, group->GetLeaderGUID());
    bool const driver = leader && leader->GetMap() == map ? bot == leader : guid == run.Tank;
    if (driver)
    {
        if (run.Keystone.KeyPhase == KEYSTONE_GATHER)
        {
            std::string waiting;
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (!member || !member->IsInWorld() || member->GetMap() != map || !member->IsAlive())
                    continue;
                if (member->IsInCombat())
                    waiting = member->GetName() + " in combat";
                else if (member->GetExactDist2d(font) > BOT_DUNGEON_KEYSTONE_GATHER_YD)
                    waiting = Trinity::StringFormat("{} {:.1f} yd from the Font", member->GetName(), member->GetExactDist2d(font));
                if (!waiting.empty())
                    break;
            }
            if (waiting.empty() && !holder->GetGameObjectIfCanInteractWith(font->GetGUID(), GAMEOBJECT_TYPE_KEYSTONE_RECEPTACLE))
                waiting = Trinity::StringFormat("{} cannot use the Font yet ({:.1f} yd)", holder->GetName(), holder->GetExactDist2d(font));

            // A player party is ready before the keystone goes in: the party buffs first, then each member's carried
            // consumables (a dish eaten to its Well Fed tick; `KeystonePrepHoldsConsumables` holds them until the buffs
            // are out), then full health and mana. The party's stage is its lowest member's; each change is a row.
            if (waiting.empty() && !run.Keystone.KeyPrepGaveUp)
            {
                using BotDungeonPrepRules::KeystonePrep;
                if (!run.Keystone.KeyPrepSinceMs)
                {
                    run.Keystone.KeyPrepSinceMs = now ? now : 1;
                    run.Keystone.KeyPrepStageMs = run.Keystone.KeyPrepSinceMs;
                    run.Keystone.KeyPrepStage = uint8(KeystonePrep::Buffs);
                    RunRow("run", "keystone", bot, run.Group, run.InstanceId).Str("result", "prep").Str("stage", "buffs")
                        .Real("seconds", getMSTimeDiff(run.Keystone.KeyPhaseMs, now) / 1000.0).Emit();
                }
                std::array<bool, std::size(RAID_BUFFS)> const castable = CastableRaidBuffs(group, map);
                KeystonePrep party = KeystonePrep::Ready;
                std::string lacking;
                for (GroupReference const& reference : group->GetMembers())
                {
                    Player* const member = reference.GetSource();
                    if (!member || !member->IsInWorld() || member->GetMap() != map || !member->IsAlive())
                        continue;
                    std::string detail;
                    KeystonePrep const stage = MemberKeystonePrep(castable, member, detail);
                    if (stage == KeystonePrep::Ready)
                        continue;
                    if (stage < party)
                    {
                        party = stage;
                        lacking.clear();
                    }
                    if (stage == party)
                        lacking += (lacking.empty() ? "" : "; ") + detail;
                }
                if (uint8(party) != run.Keystone.KeyPrepStage)
                {
                    RunRow("run", "keystone", bot, run.Group, run.InstanceId).Str("result", "prep")
                        .Str("stage", BotDungeonPrepRules::KeystonePrepName(party))
                        .Str("from", BotDungeonPrepRules::KeystonePrepName(KeystonePrep(run.Keystone.KeyPrepStage)))
                        .Real("stage_seconds", getMSTimeDiff(run.Keystone.KeyPrepStageMs, now) / 1000.0)
                        .Real("seconds", getMSTimeDiff(run.Keystone.KeyPrepSinceMs, now) / 1000.0).Str("lacking", lacking).Emit();
                    TC_LOG_INFO("bots", "Bot '{}' keystone: party preparation {} -> {} after {:.1f} s{}", bot->GetName(),
                        BotDungeonPrepRules::KeystonePrepName(KeystonePrep(run.Keystone.KeyPrepStage)), BotDungeonPrepRules::KeystonePrepName(party),
                        getMSTimeDiff(run.Keystone.KeyPrepSinceMs, now) / 1000.0, lacking.empty() ? std::string() : " (" + lacking + ")");
                    run.Keystone.KeyPrepStage = uint8(party);
                    run.Keystone.KeyPrepStageMs = now ? now : 1;
                }
                if (party != KeystonePrep::Ready)
                {
                    if (getMSTimeDiff(run.Keystone.KeyPrepSinceMs, now) >= BOT_DUNGEON_KEYSTONE_PREP_MS)
                    {
                        run.Keystone.KeyPrepGaveUp = true;
                        RunRow("run", "keystone", bot, run.Group, run.InstanceId).Str("result", "prep_gave_up")
                            .Str("stage", BotDungeonPrepRules::KeystonePrepName(party)).Str("lacking", lacking)
                            .UInt("seconds", BOT_DUNGEON_KEYSTONE_PREP_MS / IN_MILLISECONDS).Emit();
                    }
                    else
                        waiting = Trinity::StringFormat("{}: {}", BotDungeonPrepRules::KeystonePrepName(party), lacking);
                }
            }

            // A player party fills its healer's mana before the timer starts: a healer that is drinking, or that is
            // below its ready line with a drink to drink, is waited for (bounded) once the party stands at the Font.
            if (waiting.empty())
            {
                std::string drinking;
                for (GroupReference const& reference : group->GetMembers())
                {
                    Player* const member = reference.GetSource();
                    if (!member || !member->IsInWorld() || member->GetMap() != map || !member->IsAlive() || IsRealPlayer(member)
                        || !sBotRotationMgr->IsPartyHealer(member) || member->GetMaxPower(POWER_MANA) <= 0)
                        continue;
                    bool const drinkingNow = sBotQuestMgr->IsDrinking(member);
                    bool const sipping = drinkingNow && member->GetPowerPct(POWER_MANA) < 100.0f;
                    if (BotDungeonPrepRules::KeystoneWaitsForDrink(drinkingNow, member->GetPowerPct(POWER_MANA), member->GetHealthPct(),
                        sBotRotationMgr->IsReadyForCombat(member), BotConsumables::Count(member, BotConsumables::Category::Drink)))
                        drinking += Trinity::StringFormat("{}{} {} ({:.0f}% mana)", drinking.empty() ? "" : ", ", member->GetName(),
                            sipping ? "drinking" : "to drink", member->GetPowerPct(POWER_MANA));
                }
                if (drinking.empty())
                {
                    // 1 marks a wait already given up: it is not started again.
                    if (run.Keystone.KeyDrinkSinceMs > 1u)
                    {
                        RunRow("run", "keystone", bot, run.Group, run.InstanceId).Str("result", "drunk")
                            .Real("seconds", getMSTimeDiff(run.Keystone.KeyDrinkSinceMs, now) / 1000.0).Emit();
                        run.Keystone.KeyDrinkSinceMs = 1u;
                    }
                }
                else
                {
                    if (!run.Keystone.KeyDrinkSinceMs)
                    {
                        run.Keystone.KeyDrinkSinceMs = now > 1u ? now : 2u;
                        RunRow("run", "keystone", bot, run.Group, run.InstanceId).Str("result", "drink").Str("healers", drinking).Emit();
                        Announce(run, "Key", "Drinking before the key", 2);
                    }
                    if (run.Keystone.KeyDrinkSinceMs > 1u && getMSTimeDiff(run.Keystone.KeyDrinkSinceMs, now) < BOT_DUNGEON_KEYSTONE_DRINK_MS)
                        waiting = "drinking: " + drinking;
                    else if (run.Keystone.KeyDrinkSinceMs > 1u)
                    {
                        RunRow("run", "keystone", bot, run.Group, run.InstanceId).Str("result", "drink_gave_up")
                            .UInt("seconds", BOT_DUNGEON_KEYSTONE_DRINK_MS / IN_MILLISECONDS).Str("healers", drinking).Emit();
                        run.Keystone.KeyDrinkSinceMs = 1u;
                    }
                }
            }

            if (!waiting.empty())
            {
                if (!run.Keystone.KeyLogMs || getMSTimeDiff(run.Keystone.KeyLogMs, now) >= BOT_DUNGEON_KEYSTONE_LOG_MS)
                {
                    run.Keystone.KeyLogMs = now ? now : 1;
                    RunRow("run", "keystone", bot, run.Group, run.InstanceId).Str("result", "gathering").Str("waiting", waiting)
                        .Real("seconds", getMSTimeDiff(run.Keystone.KeyPhaseMs, now) / 1000.0).Emit();
                }
            }
            else if (!group->IsReadyCheckStarted() && group->IsLeader(guid))
            {
                WorldPackets::Party::DoReadyCheck readyCheck((WorldPacket(CMSG_DO_READY_CHECK)));
                bot->GetSession()->HandleDoReadyCheckOpcode(readyCheck);
                if (group->IsReadyCheckStarted())
                {
                    run.Keystone.KeyReady.insert(guid);  // the starter is checked ready by the ready check itself
                    run.Keystone.KeyPhase = KEYSTONE_READY;
                    run.Keystone.KeyPhaseMs = now ? now : 1;
                    RunRow("run", "keystone", bot, run.Group, run.InstanceId).Str("result", "ready_check").Str("leader", bot->GetName()).Emit();
                    TC_LOG_INFO("bots", "Bot '{}' keystone: the party is gathered at the Font of Power, ready check started", bot->GetName());
                }
            }
            else if (!group->IsLeader(guid))
            {
                // A leader that is not on the map cannot start the ready check: the puller goes on to the countdown.
                run.Keystone.KeyPhase = KEYSTONE_READY;
                run.Keystone.KeyPhaseMs = now ? now : 1;
            }
        }
        else if (run.Keystone.KeyPhase == KEYSTONE_READY && !group->IsReadyCheckStarted())
        {
            std::string notReady;
            for (GroupReference const& reference : group->GetMembers())
            {
                Player* const member = reference.GetSource();
                if (member && member->IsInWorld() && member->GetMap() == map && member->IsAlive() && !run.Keystone.KeyReady.count(member->GetGUID()))
                    notReady += (notReady.empty() ? "" : ", ") + member->GetName();
            }
            if (!notReady.empty())
            {
                if (run.Keystone.KeyRegathers >= BOT_DUNGEON_KEYSTONE_REGATHERS)
                    return skip("not_ready", "the ready check ended without: " + notReady);
                // A member answered not ready: the party prepares again, as players do after a failed ready check.
                ++run.Keystone.KeyRegathers;
                run.Keystone.KeyPhase = KEYSTONE_GATHER;
                run.Keystone.KeyPhaseMs = now ? now : 1;
                run.Keystone.KeyReady.clear();
                run.Keystone.KeyAnswered.clear();
                run.Keystone.KeyPrepSinceMs = 0;
                RunRow("run", "keystone", bot, run.Group, run.InstanceId).Str("result", "regather").Str("not_ready", notReady)
                    .UInt("regathers", run.Keystone.KeyRegathers).Emit();
                return false;
            }

            run.Keystone.KeyPhase = KEYSTONE_COUNTDOWN;
            run.Keystone.KeyPhaseMs = now ? now : 1;
            run.Keystone.KeyCountdownEndMs = run.Keystone.KeyPhaseMs + BOT_DUNGEON_KEYSTONE_COUNTDOWN_S * IN_MILLISECONDS;

            // The group countdown a player starts (`/countdown`), as the pre-pull's.
            group->StartCountdown(CountdownTimerType::PlayerCountdown, Seconds(BOT_DUNGEON_KEYSTONE_COUNTDOWN_S));
            WorldPackets::Misc::StartTimer timer;
            timer.Type = CountdownTimerType::PlayerCountdown;
            timer.TotalTime = Seconds(BOT_DUNGEON_KEYSTONE_COUNTDOWN_S);
            timer.TimeLeft = Seconds(BOT_DUNGEON_KEYSTONE_COUNTDOWN_S);
            timer.PlayerGuid = guid;
            group->BroadcastPacket(timer.Write(), false);

            RunRow("run", "keystone", bot, run.Group, run.InstanceId).Str("result", "countdown").Str("leader", bot->GetName())
                .UInt("countdown_s", BOT_DUNGEON_KEYSTONE_COUNTDOWN_S).UInt("ready", uint32(run.Keystone.KeyReady.size())).Emit();
            TC_LOG_INFO("bots", "Bot '{}' keystone: all {} members ready, countdown {} s before '{}' inserts the keystone",
                bot->GetName(), run.Keystone.KeyReady.size(), BOT_DUNGEON_KEYSTONE_COUNTDOWN_S, holder->GetName());
            Announce(run, "Key", Trinity::StringFormat("Key in {}", BOT_DUNGEON_KEYSTONE_COUNTDOWN_S), 2);
        }
    }

    // The holder inserts the keystone at the countdown's end, through the handler a player's client calls.
    if (run.Keystone.KeyPhase == KEYSTONE_COUNTDOWN && bot == holder && int32(now - run.Keystone.KeyCountdownEndMs) >= 0)
    {
        Item const* const keystone = bot->GetItemByEntry(MYTHIC_KEYSTONE_ITEM_ID);
        if (!keystone)
            return skip("no_keystone", bot->GetName() + " no longer holds a Mythic Keystone");

        WorldPackets::MythicPlus::StartChallengeMode insert((WorldPacket(CMSG_START_CHALLENGE_MODE)));
        insert.Bag = keystone->GetBagSlot();
        insert.Slot = keystone->GetSlot();
        insert.GameObjectGUID = font->GetGUID();
        RunRow("run", "keystone", bot, run.Group, run.InstanceId).Str("result", "insert").UInt("bag", insert.Bag).Int("slot", insert.Slot)
            .Str("keystone", keystone->GetGUID().ToString()).Str("font_guid", font->GetGUID().ToString()).Real("font_yd", bot->GetExactDist2d(font)).Emit();
        TC_LOG_INFO("bots", "Bot '{}' keystone: inserts keystone {} (bag {} slot {}) into Font of Power {}", bot->GetName(),
            keystone->GetGUID().ToString(), uint32(insert.Bag), insert.Slot, font->GetGUID().ToString());
        // Each member's auras as the keystone goes in, with its health and mana: what the party starts the timer with.
        for (GroupReference const& reference : group->GetMembers())
        {
            Player const* const member = reference.GetSource();
            if (!member || !member->IsInWorld() || member->GetMap() != map)
                continue;
            std::string auras;
            for (auto const& [auraId, application] : member->GetAppliedAuras())
            {
                SpellInfo const* const info = application->GetBase()->GetSpellInfo();
                if (info->IsPassive())
                    continue;
                auras += Trinity::StringFormat("{}{} {}", auras.empty() ? "" : "; ", auraId, info->SpellName->Str[DEFAULT_LOCALE]);
            }
            RunRow("run", "keystone", bot, run.Group, run.InstanceId).Str("result", "member_at_insert").Str("member", member->GetName())
                .Real("health_pct", member->GetHealthPct()).Real("mana_pct", member->GetMaxPower(POWER_MANA) > 0 ? member->GetPowerPct(POWER_MANA) : 100.0f)
                .Str("auras", auras).Emit();
            TC_LOG_INFO("bots", "Bot '{}' keystone: at the insert {:.0f}% health, auras: {}", member->GetName(), member->GetHealthPct(), auras);
        }
        bot->GetSession()->HandleStartChallengeMode(insert);
        if (!map->GetChallengeModeRun())
            return skip("refused", "the Font of Power refused the keystone (the server.mythicplus line gives the reason)");
        run.Keystone.KeyPhase = KEYSTONE_INSERTED;
        run.Keystone.KeyPhaseMs = now ? now : 1;
        return true;
    }

    // The puller and the holder walk to the Font; the rest of the party follows the puller.
    bool const walker = bot == holder || guid == run.Tank;
    if (!walker)
        return false;
    if (run.Keystone.KeyPhase == KEYSTONE_GATHER && bot->IsAlive())
    {
        float const want = bot == holder ? BOT_DUNGEON_KEYSTONE_HOLDER_YD : BOT_DUNGEON_KEYSTONE_PULLER_YD;
        if (bot->GetExactDist2d(font) > want + 1.0f)
        {
            if (movementOverridden)
                return false;
            if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE)
                if (BotAI::MayMoveBot(bot, MoveOwner::Run, "dungeon_keystone"))
                {
                    float const angle = font->GetAbsoluteAngle(bot);
                    bot->GetMotionMaster()->MovePoint(0, font->GetPositionX() + want * std::cos(angle),
                        font->GetPositionY() + want * std::sin(angle), font->GetPositionZ());
                }
            KeepGuideClocks(run, now);
            return true;
        }
    }
    KeepGuideClocks(run, now);
    HoldAnchor(bot, movementOverridden);
    return true;
}
