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
#include "BotArchaeologyMgr.h"
#include "BotConfig.h"
#include "BotWalkInOrders.h"
#include "BotEncounter.h"
#include "BotGearMgr.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotLootMgr.h"
#include "BotOmniumFolio.h"
#include "BotPerf.h"
#include "BotPreyMgr.h"
#include "BotQuestMgr.h"
#include "BotRotationMgr.h"
#include "BotSpecMgr.h"
#include "BotTalentMgr.h"
#include "BotTurnMemo.h"
#include "BotWakeGate.h"

namespace
{
    // The longest a bot out of combat waits on a talent change before it goes on without it.
    constexpr uint32 TALENT_HOLD_MAX_MS = 15000;
    // The pet catch-up (`UpdateAI`'s pet block): the owner distance it starts at, how long a pet that has not moved
    // BOT_PET_STALL_MOVE_YD waits, in an instance.
    constexpr float BOT_PET_CATCHUP_YD = 40.0f;
    constexpr float BOT_PET_STALL_MOVE_YD = 2.0f;
    constexpr uint32 BOT_PET_STALL_MS = 3000;
    constexpr int32 BOT_SLOW_LAYER_INTERVAL_MAX_MS = 1000;
}


uint32 BotAI::SlowLayerIntervalMs()
{
    return uint32(std::clamp<int32>(sBotConfig->AI.SlowLayerIntervalMs, 0, BOT_SLOW_LAYER_INTERVAL_MAX_MS));
}

bool BotAI::AdvanceSlowLayers(uint32 diff)
{
    uint32 const interval = SlowLayerIntervalMs();
    if (!interval)
        return true;
    if (!_slowLayerPhased)
    {
        // The first tick runs every layer; the bot's phase inside the interval comes from its guid.
        _slowLayerPhased = true;
        _slowLayerElapsedMs = uint32((me->GetGUID().GetCounter() * UI64LIT(2654435761)) % interval);
        return true;
    }
    _slowLayerElapsedMs += diff;
    if (_slowLayerElapsedMs < interval)
        return false;
    // A long map update is one due tick, and the phase is kept.
    _slowLayerElapsedMs %= interval;
    return true;
}

bool BotAI::EngagedThisTick(uint32 now) const
{
    return me->IsInCombat() || (_moveOwner != MoveOwner::None && int32(_moveOwnerUntilMs - now) > 0)
        || !_assistTarget.IsEmpty() || _questAssistStartMs;
}

BotAI::BotAI(Player* player) : PlayerAI(player), _rotationState(std::make_unique<BotRotationState>()),
    _travelState(std::make_unique<BotTravelState>()), _gearState(std::make_unique<BotGearState>()),
    _specState(std::make_unique<BotSpecState>())
{
}

BotAI::~BotAI()
{
    // An AI replaced while a facing hold is up must not leave the player's facing frozen.
    if ((_faceHold.Active || _combatFacing.Focusing) && me)
        me->ClearUnitState(UNIT_STATE_FOCUSING);
}

namespace
{
    // One counter for many instances: a shared one only wakes a bot that could have waited.
    // Each has a cache line of its own: every bot reads its map's counter in every update while other maps write theirs.
    struct alignas(64) WakeCount { std::atomic<uint32> Count{ 0 }; };
    std::array<WakeCount, 1024> g_wakes{};

    std::atomic<uint32>& WakesOf(Map const* map)
    {
        return g_wakes[map->GetInstanceId() % g_wakes.size()].Count;
    }
}

void BotAI::WakeBots(Map const* map)
{
    if (map->IsDungeon())
        WakesOf(map).fetch_add(1, std::memory_order_relaxed);
}

bool BotAI::WaitsForTurn(uint32 diff)
{
    int32 const interval = sBotConfig->AI.IntervalMs;
    if (interval <= 0 || !me->IsInWorld() || !me->GetMap()->IsDungeon())
        return false;
    Map const* const map = me->GetMap();
    SpellInfo const* const last = _turnGcdSpell ? sSpellMgr->GetSpellInfo(_turnGcdSpell, DIFFICULTY_NONE) : nullptr;
    BotTurn turn;
    // The bots of a map take their turns in the same update, so they share what a tick finds once; the maps take turns.
    turn.Slot = (GameTime::GetGameTimeMS() + map->GetInstanceId() * 7) / uint32(interval);
    turn.Wakes = WakesOf(map).load(std::memory_order_relaxed);
    turn.Ms = getMSTime();
    turn.NextActionMs = BotRotationMgr::NextActionMs(me);
    turn.Casting = me->IsNonMeleeSpellCast(false, false, true);
    turn.OnGcd = last && me->GetSpellHistory()->HasGlobalCooldown(last);
    turn.Alive = me->IsAlive();
    if (!BotTurn::Due(_turn, turn))
    {
        _turnSkippedMs += diff;
        _turn.OnGcd = turn.OnGcd;
        return true;
    }
    _turn = turn;
    return false;
}

void BotAI::UpdateAI(uint32 diff)
{
    // Declared first so the whole tick, the facing tail and an update left out included, is inside it.
    BotPerf::Scope const perfTick(BotPerf::Id::AIUpdate);
    BotTurnMemo::Scope const turn;
    if (WaitsForTurn(diff))
    {
        // The swing after this update reads the facing.
        UpdateFaceHold();
        UpdateCombatFacing();
        return;
    }
    diff += std::exchange(_turnSkippedMs, 0);
    BotPerf::CountActed(BotPerf::Id::AIUpdate);
    // One look at the registry for all the turn asks of its run, the facing at its end included.
    Map const* const turnMap = me->FindMap();
    BotRunRef::TickScope const turnRun(turnMap && turnMap->IsDungeon() ? me->GetGUID() : ObjectGuid::Empty);
    // The combat facing controller runs last, on every return path below, so the facing
    // it sets is the one `Player::Update`'s `DoMeleeAttackIfReady` reads right after this tick.
    struct CombatFacingTail
    {
        BotAI* Ai;
        ~CombatFacingTail()
        {
            BotPerf::Scope const perfFacing(BotPerf::Id::AICombatFacing);
            Ai->UpdateCombatFacing();
        }
    } const combatFacingTail{ this };
    BotPerf::Scope perfPrelude(BotPerf::Id::AIPrelude);
    // The facing hold of a cast in progress, first: it re-faces the target before any
    // layer reads the bot's facing and releases a hold whose cast is gone (the bot left the world).
    UpdateFaceHold();
    if (_knockback.Active && me->IsInWorld()
        && getMSTime() >= (_knockback.Landed ? _knockback.DueMs : _knockback.LandMs))
    {
        char const* const phase = _knockback.Landed ? "after_2s" : "landing";
        if (_knockback.Landed)
            _knockback.Active = false;
        _knockback.Landed = true;
        float const floorZ = me->GetMap()->GetHeight(me->GetPhaseShift(), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ() + 2.0f);
        uint32 const motion = uint32(me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE));
        double const distDest = std::hypot(me->GetPositionX() - _knockback.X, me->GetPositionY() - _knockback.Y);
        BotEvent("Combat", "knockback", "landed").Bot(me).Str("phase", phase)
            .Real("x", me->GetPositionX()).Real("y", me->GetPositionY()).Real("z", me->GetPositionZ()).Real("floor_z", floorZ)
            .Real("dest_dist", distDest).Bool("in_combat", me->IsInCombat()).UInt("motion", motion).Bool("spline", me->IsSplineEnabled()).Emit();
        TC_LOG_INFO("bots", "Bot '{}' knockback_landed {} at ({:.2f}, {:.2f}, {:.2f}) floor {:.2f} dest_dist {:.2f} in_combat {} motion {} spline {}",
            me->GetName(), phase, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), floorZ, distDest, me->IsInCombat(), motion, me->IsSplineEnabled());
    }
    if (!me->IsInWorld())
    {
        StopFollow();
        return;
    }
    // The combat layers run every tick; the non-combat ones (spec and talents, upkeep, gear, goal reads, the quest
    // controller, the run exit outside an instance, archaeology, the Leveling follow, the pet upkeep out of a fight)
    // when the bot's slow interval is due, or every tick while a conditional one is engaged (`EngagedThisTick`).
    bool const slowDue = AdvanceSlowLayers(diff);
    _specLayerClock.Add(diff);
    _gearLayerClock.Add(diff);
    _questLayerClock.Add(diff);
    _dungeonExitLayerClock.Add(diff);
    _archaeologyLayerClock.Add(diff);
    // The Combat events' combat edges and the death edge, before any layer acts.
    TrackCombat(getMSTime());
    // An in-instance damage dealer's line of sight to the party healer, tank and victim.
    TrackPartySight(getMSTime());
    // A creature the bot opened on that never engaged and that it can neither see nor reach is let go.
    DropUnreachableUnengaged(getMSTime());
    // A victim behind a wall the bot stands at is left for an enemy it sees.
    DropSightBlockedVictim(getMSTime());
    // The fight walk under way: its start, its distance and its end row.
    UpdateFightWalk(getMSTime());
    // A damage dealer's spot belongs to one fight; the next one starts with a new pick.
    if (_dpsSpot.Has && !me->IsInCombat())
        _dpsSpot = DpsSpot();
    // So does the stand's walk and miss.
    if ((_stand.Move || _stand.MissSinceMs) && !me->IsInCombat())
        _stand = StandSpot();
    // The per-update accounting, once per bot update before any layer acts (a dead bot returns below).
    sBotQuestMgr->UpdateActivity(me);
    // A finished landing air leg clears FLYING (BotSteer), before any layer steers.
    BotSteer::NoteAirLanding(me);
    // The position on the surface it walks on, before any layer (or the next heartbeat / cast) reads it.
    BotSteer::KeepOnSurface(me);
    // Diagnostic only: a z jump of more than 1.5 yd between two updates (Movement.z.jump).
    NoteSplineLift();
    // The trail and the last ledge drop the climb back reads (kept whatever the event log's state).
    NoteLedgeDrop(getMSTime());
    // A `.bots moveto` staging run owns the bot's update until it ends, whatever its goal.
    if (sBotQuestMgr->UpdateMoveTo(me))
        return;
    perfPrelude.Stop();

    if (slowDue)
    {
        BotPerf::Scope perfSpecTalent(BotPerf::Id::AISpecTalent);
        // Give a bot that never chose one a real damage specialization (the class's
        // `Initial` placeholder ships no rotation and no talent build). Before the
        // talent pass below, so the spec is already real when the compiled build for
        // it is applied, and before the goal layers, so the rotation, autogearing and
        // the combat posture all see the new spec on their next decision.
        sBotSpecMgr->UpdateBot(me, _specLayerClock.Take());

        // The level-dependent skill spells are learned at a level-up and at login only. A spell whose learn
        // condition names a zone (an evoker's Fire Breath is learned automatically outside the Forbidden Reach)
        // stays unlearned for a bot levelled inside that zone until it next logs in, so a zone change learns them.
        if (uint32 const zone = me->GetZoneId(); zone && zone != _skillSpellsZone)
        {
            if (_skillSpellsZone)
                me->UpdateSkillsForLevel();
            _skillSpellsZone = zone;
        }

        // Re-evaluate only when level, real specialization or active config changes.
        // The manager owns the bot-only guard and never queries the DB per tick.
        sBotTalentMgr->UpdateBot(me);
        perfSpecTalent.Stop();
    }

    // A player changes talents in a safe place before heading into a fight. A living bot out of combat with a talent
    // change still to apply (a commit whose action bars are loading) applies it where it stands before any goal
    // layer pulls, travels or follows on. A fight already under way is finished first: the hold is out of combat
    // only. A change that never lands releases the hold after `TALENT_HOLD_MAX_MS`.
    if (me->IsAlive() && !me->IsInCombat() && sBotTalentMgr->HasPendingChange(me))
    {
        uint32 const holdNow = getMSTime();
        if (!_talentHoldSinceMs)
        {
            _talentHoldSinceMs = holdNow;
            _talentHoldReleased = false;
            BotEvent("Combat", "spec", "talent_hold").Bot(me).Str("phase", "start").UInt("spec", uint32(me->GetPrimarySpecialization()))
                .UInt("level", me->GetLevel()).Emit();
        }
        if (!_talentHoldReleased)
        {
            if (getMSTimeDiff(_talentHoldSinceMs, holdNow) < TALENT_HOLD_MAX_MS)
                return;
            _talentHoldReleased = true;
            BotEvent("Combat", "spec", "talent_hold").Bot(me).Str("phase", "released")
                .UInt("held_ms", getMSTimeDiff(_talentHoldSinceMs, holdNow)).UInt("spec", uint32(me->GetPrimarySpecialization()))
                .UInt("level", me->GetLevel()).Emit();
        }
    }
    else if (_talentHoldSinceMs)
    {
        BotEvent("Combat", "spec", "talent_hold").Bot(me).Str("phase", _talentHoldReleased ? "released_end" : "applied")
            .UInt("held_ms", getMSTimeDiff(_talentHoldSinceMs, getMSTime())).Bool("in_combat", me->IsInCombat())
            .UInt("spec", uint32(me->GetPrimarySpecialization())).UInt("level", me->GetLevel()).Emit();
        _talentHoldSinceMs = 0;
        _talentHoldReleased = false;
    }

    // A bot that is *down* still gives the dungeon run its tick (`UpdateAI` returns at the corpse-recovery gate below):
    // its death is booked (`SyncRun`) and a party that died mid-ending is still taken out. The wipe latch, its bound
    // and the corpse's call are the controller's (`BotRecoveryOrders`). Movement is overridden because a corpse's
    // movement belongs to its recovery, never to the run.
    if (!me->IsAlive())
    {
        BotCastSiteScope const castSite(BotCastSite::Dungeon);
        BotInstanceController::UpdateBot(me, diff, true, _dungeonMayHoldRunPlace);
    }

    // Corpse recovery is goal-independent: a dead/ghost bot must come back
    // before any other behaviour can run. Without this a bot that dies while
    // idling (e.g. under the leveling goal with no leader) would stay a ghost
    // forever.
    BotPerf::Scope perfCorpse(BotPerf::Id::AICorpse);
    if (HandleCorpseRecovery(diff))
    {
        StopFollow();
        return;
    }
    perfCorpse.Stop();

    // Keep the bot's equipment repaired. A questing bot repairs at a vendor
    // (BotVendorMgr); this call is the free repair for the other two cases: the
    // global simulated one (Bot.AutoRepair.Enabled) and the per-bot instance one
    // (Bot.AutoRepair.Instance, out of combat on a dungeon or raid map, where the
    // vendor and mount trips are refused). A broken weapon silently stops weapon
    // abilities (Slam returns SPELL_FAILED_EQUIPPED_ITEM_CLASS).
    uint32 const now = getMSTime();
    {
        BotPerf::Scope const perfUpkeep(BotPerf::Id::AIUpkeep);
        if (slowDue && now >= _nextRepairCheckMs)
        {
            _nextRepairCheckMs = now + 15000;
            sBotLootMgr->RepairEquipment(me);
        }
    }

    // The pet layer is a fight layer while the bot fights (the pet's victim, its taunt, its catch-up) and upkeep
    // otherwise (the stance, the starter pet).
    if (slowDue || EngagedThisTick(now))
    {
        BotPerf::Scope perfPet(BotPerf::Id::AIPet);

        // A bot's pet fights beside it. The core summons every player pet passive
        // (`CharmInfo`'s constructor, `Minion::InitStats`) and leaves the stance to the
        // client's pet bar, which a bot never sends, so a passive pet is set defensive:
        // it then joins the owner's attacks and harmful casts (`PetAI::OwnerAttacked`)
        // and answers its own attackers. A mounted or flying owner is skipped - the core
        // holds the pet passive for the ride and restores the stance it saved on dismount.
        if (Pet* const pet = me->GetPet())
        {
            if (pet->HasReactState(REACT_PASSIVE) && !me->IsMounted() && !me->IsInFlight())
            {
                pet->SetReactState(REACT_DEFENSIVE);
                BotEvent("Combat", "rotation", "pet_stance").Bot(me).Str("pet", pet->GetName()).UInt("pet_entry", pet->GetEntry()).Emit();
            }

            // Only the tank opens - a non-tank's pet does not fight a creature that is not already fighting the
            // party while the run's tank is alive (`PetAI` takes the owner's victim and its own picks); it comes back.
            if (now >= _petGateNextMs)
            {
                _petGateNextMs = now + BOT_FOLLOW_GATE_TEST_MS;

                // In a party with a tank the pet's taunt is not cast on its own: its autocast took a boss off the tank
                // and held it (Nek'zali's Hollowing Strikes stacked on two hunter pets instead of the raid's tanks).
                if (pet->IsAlive() && !sBotLfgMgr->IsPartyTank(me) && PartyHasTank())
                    for (uint8 pos = 0; pos < pet->GetPetAutoSpellSize();)
                    {
                        SpellInfo const* const info = sSpellMgr->GetSpellInfo(pet->GetPetAutoSpellOnPos(pos), DIFFICULTY_NONE);
                        if (!info || !info->HasEffect(SPELL_EFFECT_ATTACK_ME))
                        {
                            ++pos;
                            continue;
                        }
                        uint8 const before = pet->GetPetAutoSpellSize();
                        pet->ToggleAutocast(info, false);
                        if (CharmInfo* const charm = pet->GetCharmInfo())
                            charm->SetSpellAutocast(info, false);
                        BotEvent("Combat", "rotation", "pet_taunt_autocast").Bot(me).Str("pet", pet->GetName())
                            .UInt("spell", info->Id).Str("state", "off").Emit();
                        // ToggleAutocast leaves the list as it is for a spell the pet does not know as autocastable.
                        if (pet->GetPetAutoSpellSize() >= before)
                            ++pos;
                    }
                // A pet left behind in an instance - its owner jumped or dropped down a ledge the pet's navmesh path does
                // not take, so its chase and its follow stand still - is put beside the owner: farther than
                // BOT_PET_CATCHUP_YD from it and not moved for BOT_PET_STALL_MS, unless it stands at melee reach of its
                // victim (a pet fighting does not move).
                if (pet->IsAlive() && me->IsAlive() && me->GetMap()->IsDungeon() && !me->IsMounted() && !me->IsInFlight()
                    && pet->IsInMap(me))
                {
                    float const ownerYd = pet->GetExactDist(me);
                    if (ownerYd <= BOT_PET_CATCHUP_YD)
                        _petStallSinceMs = 0;
                    else
                    {
                        if (!_petStallSinceMs || pet->GetExactDist(_petStallPos) > BOT_PET_STALL_MOVE_YD)
                        {
                            _petStallPos = pet->GetPosition();
                            _petStallSinceMs = now ? now : 1;
                        }
                        uint32 const stalledMs = getMSTimeDiff(_petStallSinceMs, now);
                        Unit* const petVictim = pet->GetVictim();
                        if (stalledMs >= BOT_PET_STALL_MS && !(petVictim && pet->IsWithinMeleeRange(petVictim)))
                        {
                            PathGenerator path(pet);
                            bool const built = path.CalculatePath(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), false);
                            BotEvent("Combat", "pet", "catch_up").Bot(me).Str("pet", pet->GetName()).UInt("pet_entry", pet->GetEntry())
                                .Real("owner_yd", ownerYd).Real("pet_x", pet->GetPositionX()).Real("pet_y", pet->GetPositionY())
                                .Real("pet_z", pet->GetPositionZ()).UInt("path_type", built ? uint32(path.GetPathType()) : 0u)
                                .UInt("stalled_ms", stalledMs).Str("victim", petVictim ? petVictim->GetName() : std::string("none")).Emit();
                            pet->NearTeleportTo(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetOrientation());
                            _petStallSinceMs = 0;
                        }
                    }
                }
                // In an encounter the pet fights its owner's victim. A defensive pet keeps a living victim when its owner
                // attacks another (`PetAI::OwnerAttacked`), so after a kill it stays on whatever it picked next (an Echo of
                // Jawae across the room while its owner shoots the marked one): the owner commands the attack, as the pet
                // bar's Attack does.
                if (Unit* const ownerVictim = me->GetVictim(); ownerVictim && pet->IsAlive() && me->IsInCombat()
                    && !sBotLfgMgr->IsPartyTank(me) && pet->GetVictim() != ownerVictim && ownerVictim->IsAlive()
                    && pet->IsInMap(ownerVictim) && me->IsValidAttackTarget(ownerVictim) && pet->IsAIEnabled()
                    && BotEncounter::ActivePolicy(me))
                    if (PetAI* const petAI = dynamic_cast<PetAI*>(pet->AI()))
                    {
                        Unit* const was = pet->GetVictim();
                        BotEvent("Combat", "pet", "assist").Bot(me).Str("pet", pet->GetName()).UInt("pet_entry", pet->GetEntry())
                            .Str("from", was ? was->GetName() : std::string("none")).Str("from_guid", was ? was->GetGUID().ToString() : std::string())
                            .Str("to", ownerVictim->GetName()).Str("to_guid", ownerVictim->GetGUID().ToString())
                            .Real("pet_to_yd", pet->GetExactDist(ownerVictim)).Emit();
                        if (was)
                            pet->AttackStop();
                        if (CharmInfo* const charm = pet->GetCharmInfo())
                        {
                            charm->SetIsCommandAttack(true);
                            charm->SetIsAtStay(false);
                            charm->SetIsFollowing(false);
                            charm->SetIsCommandFollow(false);
                            charm->SetIsReturning(false);
                        }
                        petAI->_AttackStart(ownerVictim);
                    }
                // The owner's fighting guardians (a hunter's Animal Companion) attack a new target only when they have none,
                // so they take the owner's victim the same way.
                if (Unit* const ownerVictim = me->GetVictim(); ownerVictim && me->IsInCombat() && !sBotLfgMgr->IsPartyTank(me)
                    && ownerVictim->IsAlive() && me->IsValidAttackTarget(ownerVictim) && BotEncounter::ActivePolicy(me))
                {
                    std::vector<Creature*> guardians;
                    for (Unit* const controlled : me->m_Controlled)
                        if (controlled && controlled != pet && controlled->IsGuardian() && controlled->IsAlive()
                            && controlled->IsInMap(ownerVictim) && controlled->GetVictim() && controlled->GetVictim() != ownerVictim)
                            if (Creature* const guardian = controlled->ToCreature(); guardian && guardian->IsAIEnabled())
                                guardians.push_back(guardian);
                    for (Creature* const guardian : guardians)
                    {
                        Unit* const was = guardian->GetVictim();
                        BotEvent("Combat", "pet", "assist").Bot(me).Str("pet", guardian->GetName()).UInt("pet_entry", guardian->GetEntry())
                            .Str("from", was->GetName()).Str("from_guid", was->GetGUID().ToString())
                            .Str("to", ownerVictim->GetName()).Str("to_guid", ownerVictim->GetGUID().ToString())
                            .Real("pet_to_yd", guardian->GetExactDist(ownerVictim)).Emit();
                        guardian->AttackStop();
                        if (PetAI* const guardianAI = dynamic_cast<PetAI*>(guardian->AI()))
                            guardianAI->_AttackStart(ownerVictim);
                        else
                            guardian->AI()->AttackStart(ownerVictim);
                    }
                }
                UpdatePetCleaveSpot(pet);
                if (Unit* const petVictim = pet->GetVictim(); petVictim && pet->IsAlive()
                    && !BotWakeGate::OpenAllowed(me, petVictim, "pet"))
                {
                    pet->AttackStop();
                    pet->GetMotionMaster()->Clear();
                    pet->GetMotionMaster()->MoveFollow(me, PET_FOLLOW_DIST, pet->GetFollowAngle());
                    if (CharmInfo* const charm = pet->GetCharmInfo())
                    {
                        charm->SetIsCommandAttack(false);
                        charm->SetIsFollowing(true);
                    }
                }
            }
        }

        // A core-race hunter bot never has a pet. Since 9.0.1 the client tames the first one and
        // `playercreateinfo_cast_spell` carries a Summon Pet row (SPELL_EFFECT_CREATE_TAMED_PET) only for the allied races, and a
        // bot never tames. With no pet at all (a dead one is the rotation's Revive Pet 982), out of combat, the bot casts its
        // race's starter Summon Pet on itself; `Spell::EffectCreateTamedPet` creates, saves and initialises the pet. Pet
        // utilities are learned at level 5, so the gate is Call Pet 883.
        if (now >= _petGrantNextMs)
        {
            _petGrantNextMs = now + 10000;
            TryGrantStarterPet();
        }
        perfPet.Stop();
    }

    // Autogearing is a general layer too: whatever the goal, wear looted
    // upgrades (the throttled scan is the catch-all after login, level-up and
    // a loot).
    if (slowDue)
        sBotGearMgr->UpdateBot(me, _gearLayerClock.Take());

    BotPerf::Scope perfUpkeep(BotPerf::Id::AIUpkeep);
    // Fight recording (a bool read when idle).
    sBotFightMgr->Tick(me, _fight);

    if (slowDue)
    {
        // Selling what the advisor does not wear. Without this the
        // bags silt up with duplicate and never-worn gear until a quest item no longer
        // fits - which blocks the whole ITEM-objective path (`CanStoreNewItem` has no
        // quest-item exception). The loot path sells under bag pressure; this is the
        // steady drip in between, and it runs *after* the gear pass so anything the
        // advisor wants is already worn.
        uint32 const sweepSeconds = uint32(sBotConfig->AutoSell.Interval);
        if (sweepSeconds && now >= _nextSurplusSweepMs)
        {
            _nextSurplusSweepMs = now + sweepSeconds * 1000;
            sBotLootMgr->SellSurplus(me, "sweep");
        }

        // And so is riding: a level-10 character's client teaches Apprentice Riding
        // and every account owns a ground mount, but a bot has neither a trainer nor
        // a mount journal. Idempotent and cheap, and
        // this catch-all also covers login and a level-up.
        sBotTravelMgr->EnsureMountAbility(me);

        // The Omnium Folio runes: the spec's default build, unless a stage file set the bot's runes.
        BotOmniumFolio::Ensure(me);
    }
    perfUpkeep.Stop();

    // The Dungeon Finder layer is not ticked here: it writes core finder and
    // bot-manager state that a map worker must not touch, so BotMgr::Update drives it on the
    // world thread (BotLfgMgr::WorldTick).

    BotPerf::Scope perfHazard(BotPerf::Id::AIHazardSpacing);
    // A bot standing in harmful magma/slime (Lava 372339) walks out of it before any layer acts, whatever its
    // goal, in or out of combat, retreating or resting: the step-out consumes the tick, so no rotation cast or chase
    // holds it in the liquid.
    if (UpdateLiquidHazard(now))
    {
        ClaimMove(MoveOwner::Liquid, "UpdateLiquidHazard", now + MOVE_CLAIM_HOLD_MS);
        return;
    }
    ReleaseMove(MoveOwner::Liquid);
    NoteDryPlace();

    // A bot whose breath runs low under water swims up for air before any layer acts, whatever its goal, in or out of
    // combat: the surfacing consumes the tick, so no hold, wait or rotation cast keeps it under.
    if (UpdateBreath(now))
    {
        ClaimMove(MoveOwner::Breath, "UpdateBreath", now + MOVE_CLAIM_HOLD_MS);
        return;
    }
    ReleaseMove(MoveOwner::Breath);

    // The de-stack / caster-kite sweep, before the goal dispatch so it
    // also reaches a bot standing idle at a camp (the `Questing`/`Leveling` paths below return).
    // It only ever moves a *parked* bot or re-issues the chase a fighting one already holds.
    UpdateSpacing(now);
    perfHazard.Stop();

    // The bot's overarching goal dictates what it does:
    //   * Questing  -> BotQuestMgr walks a quest route;
    //   * Leveling  -> follow the party's real player (below);
    //   * None / no controller yet (raiding/dungeoning/pvping) -> idle.
    //
    // One state overrides the goal: the bot stands inside an instance that its
    // own guide route does not belong to (the Dungeon Finder put it there).
    // The quest controller freezes the route and *says so* -
    // this is the same predicate it guards its own step execution with, so a
    // bot is never held by one side and questing by the other - and the bot
    // behaves as a party member instead, whatever its goal is.
    BotPerf::Scope perfGoal(BotPerf::Id::AIGoal);
    // Read on a slow tick, and at once on a map or instance change (the in-instance dispatch below hangs on it).
    if (slowDue || !_goalReads.Valid || _goalReads.MapId != me->GetMapId() || _goalReads.InstanceId != me->GetInstanceId())
    {
        GoalReads reads;
        reads.Valid = true;
        reads.MapId = me->GetMapId();
        reads.InstanceId = me->GetInstanceId();
        BotGoal const readGoal = sBotMgr->GetBotGoal(me);
        sBotQuestMgr->ConsumeGoalChange(me);
        reads.Goal = uint8(readGoal);
        reads.InInstance = sBotQuestMgr->HoldsRouteInInstance(me);
        // The open-world party assist. Leveling bots only - the Questing half is
        // separate (the route owns its own target and its own walk, and pausing it is a
        // `BotQuestMgr` hold). Read quietly: the key's comment block lives in
        // `configs/bots.d/bots.conf`, a root-repo file a slice must not write (same reason as
        // `Bot.Spacing.Unstack`).
        reads.OpenWorldAssist = !reads.InInstance && readGoal == BotGoal::Leveling
            && sBotConfig->Assist.OpenWorld.Enabled;
        // The Questing half is its own key; the route yields (a `BotQuestMgr` hold)
        // for the length of the player's fight, so it never shares the Leveling path below.
        reads.QuestingAssist = !reads.InInstance && readGoal == BotGoal::Questing
            && sBotConfig->Assist.OpenWorld.Questing;
        _goalReads = reads;
    }
    BotGoal const goal = BotGoal(_goalReads.Goal);
    bool const inInstance = _goalReads.InInstance;
    bool const openWorldAssist = _goalReads.OpenWorldAssist;
    bool const questingAssist = _goalReads.QuestingAssist;
    perfGoal.Stop();
    // In an instance the tank first claims an endangered party member's
    // attacker and taunts it. Rotation runs afterwards, so an ordinary damage
    // step cannot consume the global cooldown immediately before the taunt.
    // Everywhere else the class rotation still precedes goal execution.
    if (!inInstance)
    {
        BotCastSiteScope const castSite(BotCastSite::Rotation);
        sBotRotationMgr->UpdateBot(me, diff);
    }
    if (!inInstance)
    {
        _instancePartyState = -1;
        // The assist is the in-instance party's behaviour: leaving the instance
        // (or losing the route hold) ends it, and it lets go of the enemy it was
        // attacking rather than following it onto the world map. While the open-world assist is armed it owns the assist state,
        // so this teardown must not clear the pick it just made - it would
        // re-log one pick per tick and never hold a fight.
        if (!openWorldAssist && !_questAssistStartMs)
            StopPartyAssist("it is outside an instance with no open-world assist");

        // Outside an instance this call is only the bot's own
        // exit from a run it was part of (the finder's teardown, a teleport out,
        // or the state turning to `finished-dungeon`) - the run's summary line is
        // written when its last member has left. Inside the instance the run
        // controller is called below, after the party layer.
        // On any instanced map, in a fight or under a movement claim it runs every tick; on the open world out of
        // a fight it is the run exit's bookkeeping and runs on the slow interval.
        if (slowDue || EngagedThisTick(now) || me->GetMap()->Instanceable())
        {
            BotCastSiteScope const castSite(BotCastSite::Dungeon);
            BotInstanceController::UpdateBot(me, _dungeonExitLayerClock.Take(), _hazardAvoidActive, _dungeonMayHoldRunPlace);
        }
    }

    // A member of a party sent to a dungeon by its entrance travels there and walks in, whatever its goal (on the
    // instance map the call only notes the arrival and returns false).
    if (BotWalkInOrders::UpdateWalkIn(me))
    {
        StopFollow();
        return;
    }

    // The Archaeology goal owns its own travel, survey, dig and solve.
    if (goal == BotGoal::Archaeology && !inInstance)
    {
        if (slowDue || EngagedThisTick(now))
            sBotArchaeologyMgr->UpdateBot(me, _archaeologyLayerClock.Take());
        StopFollow();
        return;
    }

    // The Prey goal owns its own hunts, from the Hunt Table to the turn-in; its clock is the quest controller's.
    // A guide step that wants the kill credit of a Prey target is played by the same controller. Before the Hunt Table is
    // unlocked the quests that unlock it are the quest controller's.
    if (goal != BotGoal::Questing || inInstance)
        _preyQuestCredit = 0;
    else if (slowDue)
        _preyQuestCredit = sBotQuestMgr->PreyCreditWanted(me);
    bool const preyUnlock = goal == BotGoal::Prey && !inInstance && BotQuestMgr::PreyUnlockWanted(me);
    if ((goal == BotGoal::Prey || _preyQuestCredit) && !inInstance && !preyUnlock)
    {
        // In a fight the way out of a harmful area comes first; the goal's own moves wait for its end.
        if ((me->IsInCombat() || _hazardAvoidActive) && UpdateCombatHazardAvoidance())
        {
            ClaimMove(MoveOwner::Hazard, "UpdateCombatHazardAvoidance", now + MOVE_CLAIM_HOLD_MS);
            StopFollow();
            return;
        }
        ReleaseMove(MoveOwner::Hazard);
        GuardChaseAtGround();
        if (slowDue || EngagedThisTick(now) || (_preyNextActionMs && int32(now - _preyNextActionMs) >= 0))
        {
            BotCastSiteScope const castSite(BotCastSite::Quest);
            _preyNextActionMs = 0;
            if (!sBotPreyMgr->UpdateBot(me, &_preyNextActionMs, _preyQuestCredit))
            {
                sBotQuestMgr->PostponePreyCredit(me);
                _preyQuestCredit = 0;
            }
        }
        StopFollow();
        return;
    }

    if (goal == BotGoal::Questing || preyUnlock || inInstance)
    {
        // The quest controller runs every tick in a fight (its target layer) or under a movement claim, on the slow
        // interval otherwise, and also when its own action throttle comes due, so its steps keep their cadence.
        if ((goal == BotGoal::Questing || preyUnlock) && (slowDue || EngagedThisTick(now)
            || (_questNextActionMs && int32(now - _questNextActionMs) >= 0)))
        {
            {
                BotPerf::Scope const perfAssist(BotPerf::Id::AIQuestingAssist);
                UpdateQuestingAssist(questingAssist);
            }
            // A no-op while the route is held (the manager returns before it can
            // move the bot, skip a step or write the cursor).
            BotCastSiteScope const castSite(BotCastSite::Quest);
            _questNextActionMs = 0;
            GuardChaseAtGround();
            sBotQuestMgr->UpdateBot(me, _questLayerClock.Take(), &_questNextActionMs);
        }

        if (inInstance)
        {
            BotPerf::CountCall(BotPerf::Id::AIInstanceTick, false);
            // One registry lookup of the bot's run for the party layer, the run controller and the rotation: their
            // per-check lookups of this bot's run answer from it.
            BotRunRef::TickScope const runView(me->GetGUID());
            {
                BotPerf::Scope const perfParty(BotPerf::Id::AIInstanceParty);
                UpdateInstanceParty();
            }
            // The party *runs* the instance. The run controller
            // owns the run's book (the pack, the pulls, the kills, the deaths)
            // and moves the puller - it comes after the party layer on purpose,
            // so a hazard escape that consumed this tick is not stomped by the
            // puller's own chase.
            {
                // The target of an encounter's walk-out cast is not walked back into its victim's reach by the run's chase.
                BotCastSiteScope const castSite(BotCastSite::Dungeon);
                BotInstanceController::UpdateBot(me, diff, _hazardAvoidActive || StrikeHolds() || _encounterWalkOut || _wayHolds, _dungeonMayHoldRunPlace);
            }

            // The *strategy* owns the out-of-melee rule now.
            // A tank whose strategy compiles no out-of-melee rotation skips its
            // whole rotation while it is out of reach (today's behaviour, and the
            // finding the item is built on); a strategy that carries the ranged
            // engage and the gap closers - Voidspark's - keeps running and closes
            // the distance itself. The manager applies it, so the rule is one
            // place with the rotation that answers it.
            BotCastSiteScope const castSite(BotCastSite::Rotation);
            sBotRotationMgr->UpdateBot(me, diff);
        }
        else
            StopFollow();

        return;
    }

    if (!me->IsAlive())
    {
        StopFollow();
        return;
    }

    if (goal != BotGoal::Leveling)
    {
        StopFollow();
        return;
    }

    // Outside an instance the Leveling follower's strategy is
    // the open-world assist - join the fight of the real player it follows, and
    // only that. With the key off (or no real player grouped) the call returns
    // false at once and this tick is exactly the follow it always was.
    // The follow and its open-world assist: every tick in a fight, on the slow interval otherwise.
    if (!slowDue && !EngagedThisTick(now))
        return;
    BotPerf::Scope const perfFollow(BotPerf::Id::AIFollow);
    if (openWorldAssist && UpdatePartyAssistOpenWorld())
        return;

    FollowPartyAnchor();
}

// The starter pet of a hunter bot that has none (see the caller in the per-update pet block).
void BotAI::TryGrantStarterPet()
{
    if (me->GetClass() != CLASS_HUNTER || !me->IsAlive() || me->IsInCombat() || me->IsMounted() || me->IsInFlight()
        || me->HasAuraType(SPELL_AURA_MOUNTED) || me->GetPet() || !me->HasSpell(883))
        return;

    PetStable const* stable = me->GetPetStable();
    if (stable)
        for (auto const& active : stable->ActivePets)
            if (active)
                return;

    uint8 const race = me->GetRace();
    uint32 spellId = 0;
    int32 entry = 0;
    auto tamedEntry = [](uint32 id) -> int32
    {
        SpellInfo const* info = sSpellMgr->GetSpellInfo(id, DIFFICULTY_NONE);
        if (!info)
            return 0;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_CREATE_TAMED_PET))
                return effect.MiscValue;
        return 0;
    };

    // (a) the allied races' own row
    if (PlayerInfo const* info = sObjectMgr->GetPlayerInfo(race, CLASS_HUNTER))
        for (uint32 id : info->castSpells[size_t(PlayerCreateMode::Normal)])
            if (int32 e = tamedEntry(id))
            {
                spellId = id;
                entry = e;
                break;
            }

    // (b) the core races' starter pets (the client's choice of the first tame), (c) Gnome and anything else: the Human one
    if (!spellId)
    {
        switch (race)
        {
            case RACE_HUMAN: spellId = 79597; break;
            case RACE_DWARF: spellId = 79593; break;
            case RACE_NIGHTELF: spellId = 79602; break;
            case RACE_DRAENEI: spellId = 79601; break;
            case RACE_WORGEN: spellId = 79596; break;
            case RACE_ORC: spellId = 79598; break;
            case RACE_UNDEAD_PLAYER: spellId = 79600; break;
            case RACE_TAUREN: spellId = 79603; break;
            case RACE_TROLL: spellId = 79599; break;
            case RACE_BLOODELF: spellId = 79594; break;
            case RACE_GOBLIN: spellId = 79595; break;
            case RACE_PANDAREN_NEUTRAL:
            case RACE_PANDAREN_ALLIANCE:
            case RACE_PANDAREN_HORDE: spellId = 107924; break;
            default: spellId = 79597; break;
        }
        entry = tamedEntry(spellId);
    }

    BotEvent ev("Combat", "rotation", "pet_grant");
    ev.Bot(me).UInt("spell", spellId).Int("entry", entry).UInt("race", race);
    if (!spellId || !entry)
    {
        ev.Str("result", "no_spell").Emit();
        return;
    }

    SpellCastResult const result = me->CastSpell(me, spellId, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    ev.Str("result", result == SPELL_CAST_OK ? std::string_view("granted") : std::string_view(EnumUtils::ToConstant(result)));
    if (Pet* const pet = me->GetPet())
        ev.Str("pet", pet->GetName()).UInt("pet_entry", pet->GetEntry());
    ev.Emit();
}
