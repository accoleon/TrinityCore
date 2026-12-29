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

#include "GameObject.h"
#include "GameTime.h"
#include "GameObjectAI.h"
#include "Log.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "Player.h"
#include "CellImpl.h"
#include "CreatureAI.h"
#include "CreatureTextMgr.h"
#include "Map.h"
#include "Random.h"
#include "GridNotifiersImpl.h"
#include "ScriptMgr.h"
#include "SpellAuraEffects.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "Vehicle.h"
#include <array>
#include <mutex>
#include <unordered_map>

enum ArcanePruning
{
    SPELL_SEARCHING_THROUGH_BAG         = 371692,
};

// 377942 - Searching Through Bag (DNT)
// The channel's periodic dummy only scatters visuals; a channel that runs its full duration casts the spell that
// takes the bag and creates the scepter, which DB2 does not link to the channel.
class spell_azure_span_searching_through_bag : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SEARCHING_THROUGH_BAG });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        GetTarget()->CastSpell(GetTarget(), SPELL_SEARCHING_THROUGH_BAG, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringAura(GetEffect(EFFECT_0)));
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_azure_span_searching_through_bag::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 371689 - Ley Scepter
// A channel into an Arcane Distortation that runs its full duration repairs that field and credits the caster with
// the distortion's own entry, the creature its quest objective names; DB2 has no kill credit effect on these spells.
class spell_azure_span_ley_scepter : public AuraScript
{
    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Player* player = Object::ToPlayer(GetCaster());
        Creature* distortion = GetTarget()->ToCreature();
        if (!player || !distortion)
            return;

        player->KilledMonsterCredit(distortion->GetEntry(), distortion->GetGUID());
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_azure_span_ley_scepter::HandleRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 381695 - Stabilized Arcane Energy
// The spell click on an Unstable Arcane Energy casts this dummy at it: the energy is dispelled, the clicker is credited
// with its entry (the creature quest 65751's objective names) and it despawns until its respawn.
class spell_azure_span_stabilized_arcane_energy : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Player* player = Object::ToPlayer(GetCaster());
        Creature* energy = GetHitCreature();
        if (!player || !energy || !energy->IsAlive())
            return;

        player->KilledMonsterCredit(energy->GetEntry(), energy->GetGUID());
        energy->DespawnOrUnsummon(500ms, 30s);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_azure_span_stabilized_arcane_energy::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

enum ArcaneAnnoyances
{
    NPC_FEASTING_WYRM                   = 192739,
    POINT_ARCANE_HOOK_PULL              = 1
};

// 378061 - Arcane Hook
// The hook drags the Feasting Wyrm it lands on out of the air down to the caster's floor, beside the caster, and the
// wyrm fights the caster there. DB2 gives the spell only a dummy aura.
class spell_azure_span_arcane_hook : public AuraScript
{
    static constexpr float PullSpeed = 20.0f;
    static constexpr float LandingDistance = 3.0f;

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* caster = GetCaster();
        Creature* wyrm = GetTarget()->ToCreature();
        if (!caster || !wyrm || wyrm->GetEntry() != NPC_FEASTING_WYRM || !wyrm->IsAlive())
            return;

        float x = 0.0f, y = 0.0f, z = 0.0f;
        caster->GetNearPoint(wyrm, x, y, z, LandingDistance, caster->GetAbsoluteAngle(wyrm));
        Position const landing(x, y, z, wyrm->GetAbsoluteAngle(caster));
        wyrm->SetHomePosition(landing);
        wyrm->GetMotionMaster()->MoveJump(POINT_ARCANE_HOOK_PULL, landing, PullSpeed);
        if (wyrm->IsAIEnabled())
            wyrm->AI()->AttackStart(caster);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_azure_span_arcane_hook::HandleApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

enum StraightToTheTop
{
    QUEST_STRAIGHT_TO_THE_TOP           = 65852,
    QUEST_OBJECTIVE_STEPPING_STONE      = 427066,
    QUEST_OBJECTIVE_APEX_REACHED        = 427067,
    POINT_ARCHIVES_APEX                 = 1
};

// Landing on the apex floor beside Kalecgos, inside the apex areatrigger.
Position const ArchivesApexLanding = { -5369.5f, 1133.35f, 942.4f };

// 376719 - Arcane Field
// The arcane focus point carries a player who has the Arcane Stepping Stone and whose apex objective is open up through
// the arcane energy to the top of the Azure Archives; the landing enters the apex areatrigger, which gives the credit.
// The stone is a quest-bound item: its objective, not the bags, holds it.
struct go_azure_span_arcane_field : public GameObjectAI
{
    go_azure_span_arcane_field(GameObject* go) : GameObjectAI(go), _checkTimer(1s) { }

    static constexpr float LiftRange = 8.0f;

    void UpdateAI(uint32 diff) override
    {
        _checkTimer -= Milliseconds(diff);
        if (_checkTimer > 0s)
            return;
        _checkTimer = 1s;

        std::vector<Player*> players;
        me->GetPlayerListInGrid(players, LiftRange);
        for (Player* player : players)
        {
            if (player->GetQuestStatus(QUEST_STRAIGHT_TO_THE_TOP) != QUEST_STATUS_INCOMPLETE
                || !player->IsQuestObjectiveComplete(QUEST_STRAIGHT_TO_THE_TOP, QUEST_OBJECTIVE_STEPPING_STONE)
                || player->IsQuestObjectiveComplete(QUEST_STRAIGHT_TO_THE_TOP, QUEST_OBJECTIVE_APEX_REACHED)
                || !player->IsQuestObjectiveCompletable(QUEST_STRAIGHT_TO_THE_TOP, QUEST_OBJECTIVE_APEX_REACHED)
                || player->GetVehicle()
                || player->GetMotionMaster()->GetCurrentMovementGeneratorType() == EFFECT_MOTION_TYPE)
                continue;

            Position const start = player->GetPosition();
            player->GetMotionMaster()->LaunchMoveSpline([start](Movement::MoveSplineInit& init)
            {
                Movement::PointsArray path;
                path.emplace_back(start.GetPositionX(), start.GetPositionY(), start.GetPositionZ());
                path.emplace_back(start.GetPositionX(), start.GetPositionY(), ArchivesApexLanding.GetPositionZ() + 15.0f);
                path.emplace_back(ArchivesApexLanding.GetPositionX(), ArchivesApexLanding.GetPositionY(), ArchivesApexLanding.GetPositionZ() + 5.0f);
                path.emplace_back(ArchivesApexLanding.GetPositionX(), ArchivesApexLanding.GetPositionY(), ArchivesApexLanding.GetPositionZ());
                init.MovebyPath(path);
                init.SetFly();
                init.SetVelocity(25.0f);
            }, POINT_ARCHIVES_APEX, MOTION_PRIORITY_HIGHEST, EFFECT_MOTION_TYPE);
        }
    }

private:
    Milliseconds _checkTimer;
};

enum ManyImagesOfKalecgos
{
    SPELL_TELEPORT_TO_AZURE_ARCHIVES    = 398517,
};

// scene 2898 (package 3439 10Azure_Ch1_TransportToArchive_STM, played by 371237 from the Crystal Pylon 376570):
// the transport ride ends with the player on the Azure Archives ledge (398517, spell_target_position).
class scene_azure_span_transport_to_archive : public SceneScript
{
public:
    scene_azure_span_transport_to_archive() : SceneScript("scene_azure_span_transport_to_archive") { }

    static void Finish(Player* player)
    {
        TC_LOG_INFO("scripts.azure_span", "Transport to Archive scene 2898 ended for {}: teleport to the Azure Archives (398517)",
            player->GetGUID().ToString());
        player->CastSpell(player, SPELL_TELEPORT_TO_AZURE_ARCHIVES, true);
    }

    void OnSceneComplete(Player* player, uint32 /*sceneInstanceID*/, SceneTemplate const* /*sceneTemplate*/) override { Finish(player); }
    void OnSceneCancel(Player* player, uint32 /*sceneInstanceID*/, SceneTemplate const* /*sceneTemplate*/) override { Finish(player); }
};

enum TomeWardBound
{
    QUEST_TOME_WARD_BOUND               = 65848,
    SPELL_TOME_ARCANE_BLAST             = 376389,
    SPELL_TOME_CHARGE                   = 376439
};

// The cave mouth of Brackenhide Hollow, where the ride ends.
Position const TomeWardBoundCave = { -3770.9f, 3843.2f, 126.3f, 3.6f };

namespace TomeOfSpellflinging
{
    constexpr uint32 SpellDamage = 85000;
    constexpr float ArcaneBlastRadius = 6.0f;
    constexpr float ChargeRadius = 8.0f;

    // Any creature not friendly to the rider: the gnolls and the neutral Twisted Ancient. The blast lands far from the
    // tome, beyond what the tome itself sees, so the attack check is the faction and the target's own flags.
    struct EnemyCheck
    {
        Unit const* Caster; Position Center; float Range;
        bool operator()(Unit const* unit) const
        {
            return unit->IsCreature() && unit->IsAlive() && unit != Caster && !unit->IsOnVehicle(Caster)
                && unit->GetExactDist(Center) <= Range + unit->GetCombatReach()
                && !Caster->IsFriendlyTo(unit) && !unit->IsFriendlyTo(Caster)
                && !unit->HasUnitState(UNIT_STATE_UNATTACKABLE) && !unit->IsImmuneToPC() && !unit->IsUninteractible()
                && !unit->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_ATTACKABLE_1 | UNIT_FLAG_NON_ATTACKABLE_2);
        }
    };

    std::vector<Unit*> EnemiesAround(Unit* caster, Position const& center, float range)
    {
        EnemyCheck check{ caster, center, range };
        std::vector<Unit*> enemies;
        Trinity::UnitListSearcher searcher(caster, enemies, check);
        Cell::VisitAllObjects(center.GetPositionX(), center.GetPositionY(), caster->GetMap(), searcher, range + 10.0f);
        return enemies;
    }

    void Strike(Spell* spell, Unit* caster, Unit* victim)
    {
        SpellInfo const* spellInfo = spell->GetSpellInfo();
        SpellNonMeleeDamage damageInfo(caster, victim, spellInfo, spell->m_SpellVisual, spellInfo->SchoolMask, spell->m_castId);
        damageInfo.damage = SpellDamage;
        Unit::DealDamageMods(damageInfo.attacker, damageInfo.target, damageInfo.damage, &damageInfo.absorb);
        caster->SendSpellNonMeleeDamageLog(&damageInfo);
        caster->DealSpellDamage(&damageInfo, false);
    }

    // The quest is done once the Twisted Ancient and the Putrifiers are dead: the tome carries its rider into the cave
    // and sets it down there.
    void EndRideIfDone(Unit* tome)
    {
        Vehicle* kit = tome->GetVehicleKit();
        if (!kit)
            return;
        Player* rider = nullptr;
        for (auto const& [seatId, seat] : kit->Seats)
            if (Player* passenger = ObjectAccessor::GetPlayer(*tome, seat.Passenger.Guid))
                rider = passenger;
        if (!rider || rider->GetQuestStatus(QUEST_TOME_WARD_BOUND) != QUEST_STATUS_COMPLETE)
            return;

        TC_LOG_INFO("scripts.azure_span", "Tome-ward Bound complete for {}: the tome sets its rider down at the cave",
            rider->GetGUID().ToString());
        rider->ExitVehicle();
        rider->NearTeleportTo(TomeWardBoundCave);
    }
}

// 376389 - Arcane Blast (the Tome of Spellflinging's bar)
// The blast lands on its target point and strikes every enemy around it; DB2 gives it only a dummy effect.
class spell_azure_span_tome_arcane_blast : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        WorldLocation const* dest = GetHitDest();
        if (!caster || !dest)
            return;

        std::vector<Unit*> const enemies = TomeOfSpellflinging::EnemiesAround(caster, *dest, TomeOfSpellflinging::ArcaneBlastRadius);
        for (Unit* enemy : enemies)
            TomeOfSpellflinging::Strike(GetSpell(), caster, enemy);
        TomeOfSpellflinging::EndRideIfDone(caster);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_azure_span_tome_arcane_blast::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 376439 - Tome Charge (the Tome of Spellflinging's bar)
// The tome bowls through the gnolls around it: each is struck and thrown into the air; DB2 gives it only a dummy effect.
class spell_azure_span_tome_charge : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        for (Unit* enemy : TomeOfSpellflinging::EnemiesAround(caster, caster->GetPosition(), TomeOfSpellflinging::ChargeRadius))
        {
            TomeOfSpellflinging::Strike(GetSpell(), caster, enemy);
            if (enemy->IsAlive())
                enemy->KnockbackFrom(caster->GetPosition(), 12.0f, 10.0f);
        }
        TomeOfSpellflinging::EndRideIfDone(caster);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_azure_span_tome_charge::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 191638 - Tome of Spellflinging (the ridden tome)
// A kill credited some other way (the rider's own spells, a group member) also ends the ride once the quest is done.
struct npc_azure_span_tome_of_spellflinging : public ScriptedAI
{
    npc_azure_span_tome_of_spellflinging(Creature* creature) : ScriptedAI(creature), _checkTimer(1s) { }

    void KilledUnit(Unit* /*victim*/) override
    {
        TomeOfSpellflinging::EndRideIfDone(me);
    }

    void UpdateAI(uint32 diff) override
    {
        _checkTimer -= Milliseconds(diff);
        if (_checkTimer > 0s)
            return;
        _checkTimer = 1s;
        TomeOfSpellflinging::EndRideIfDone(me);
    }

private:
    Milliseconds _checkTimer;
};

enum MakingAMountainOutOfAGnollHill
{
    QUEST_MAKING_A_MOUNTAIN                 = 65594,
    SPELL_SUMMON_AND_MAINTAIN_RIDING_SLIME  = 368330,
    SPELL_SLIME_LUNGE                       = 373617,
    NPC_DECAY_TOTEM                         = 186137
};

namespace RidingSlime
{
    constexpr float LungeRadius = 8.0f;
    constexpr uint32 LungeDamage = 85000;
    constexpr Milliseconds LandingPoll = 200ms;
    constexpr uint32 LandingPolls = 25;

    // The summoner's aura keeps the slime: removing it sets the rider down and dismisses the slime.
    void EndRide(Player* summoner, char const* why)
    {
        if (!summoner->HasAura(SPELL_SUMMON_AND_MAINTAIN_RIDING_SLIME))
            return;
        TC_LOG_INFO("scripts.azure_span", "Purified Slime of {} dismissed: {}", summoner->GetGUID().ToString(), why);
        if (summoner->GetVehicleBase())
            summoner->ExitVehicle();
        summoner->RemoveAurasDueToSpell(SPELL_SUMMON_AND_MAINTAIN_RIDING_SLIME);
    }

    // The landing strikes every enemy around the slime: the Decay Totems are destroyed, the gnolls beside them struck.
    void Land(Unit* slime)
    {
        Player* rider = nullptr;
        if (Vehicle* kit = slime->GetVehicleKit())
            for (auto const& [seatId, seat] : kit->Seats)
                if (Player* passenger = ObjectAccessor::GetPlayer(*slime, seat.Passenger.Guid))
                    rider = passenger;

        SpellInfo const* lunge = sSpellMgr->AssertSpellInfo(SPELL_SLIME_LUNGE, slime->GetMap()->GetDifficultyID());
        std::vector<Unit*> const enemies = TomeOfSpellflinging::EnemiesAround(slime, slime->GetPosition(), LungeRadius);
        uint32 totems = 0;
        for (Unit* enemy : enemies)
        {
            Creature* creature = enemy->ToCreature();
            if (creature->GetEntry() == NPC_DECAY_TOTEM || creature->GetCreatureTemplate()->KillCredit[0] == NPC_DECAY_TOTEM)
                ++totems;
            SpellNonMeleeDamage damageInfo(slime, enemy, lunge, SpellCastVisual(), lunge->SchoolMask);
            damageInfo.damage = LungeDamage;
            Unit::DealDamageMods(damageInfo.attacker, damageInfo.target, damageInfo.damage, &damageInfo.absorb);
            slime->SendSpellNonMeleeDamageLog(&damageInfo);
            slime->DealSpellDamage(&damageInfo, false);
        }
        TC_LOG_INFO("scripts.azure_span", "Lunge of the Purified Slime ridden by {} landed at ({:.1f}, {:.1f}): {} struck, {} of them Decay Totems",
            rider ? rider->GetGUID().ToString() : "nobody", slime->GetPositionX(), slime->GetPositionY(), enemies.size(), totems);
    }

    // Waits for the leap to end (the jump's spline finalized), then lands.
    class LandingEvent : public BasicEvent
    {
    public:
        LandingEvent(Unit* slime, uint32 pollsLeft) : _slime(slime), _pollsLeft(pollsLeft) { }

        bool Execute(uint64 /*time*/, uint32 /*diff*/) override
        {
            if (!_slime->IsAlive())
                return true;
            if (!_slime->movespline->Finalized() && _pollsLeft > 0)
            {
                _slime->m_Events.AddEventAtOffset(new LandingEvent(_slime, _pollsLeft - 1), LandingPoll);
                return true;
            }
            Land(_slime);
            return true;
        }

    private:
        Unit* _slime;
        uint32 _pollsLeft;
    };
}

// 373617 - Lunge! (the ridden Purified Slime's bar)
// The slime leaps at its target; the landing is struck once the leap ends. DB2 gives the spell only the jump.
class spell_azure_span_slime_lunge : public SpellScript
{
    void HandleLeap(SpellEffIndex /*effIndex*/)
    {
        if (Unit* slime = GetCaster())
            slime->m_Events.AddEventAtOffset(new RidingSlime::LandingEvent(slime, RidingSlime::LandingPolls), RidingSlime::LandingPoll);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_azure_span_slime_lunge::HandleLeap, EFFECT_0, SPELL_EFFECT_JUMP_DEST);
    }
};

enum OneBadApple
{
    GO_ROTTING_ROOT                     = 376952,
    SPELL_PULLING_ROOT_SNAP             = 373365, // client data: knockback from a nearby entry, KILL_CREDIT2 190052, removes 373402
    SPELL_PULLING_ROOT_TETHER           = 373402, // client data: force-cast by the pull's effect 3, a dummy aura and the tether
};

// The distance from the point the pull started at which the vine comes out of the root. The client data names no distance
// (its periodic dummy ticks every 200 ms with no radius); Zygor's tip is "run away from it after clicking it".
constexpr float RootPullDistance = 8.0f;

// 373356 - Pulling Root (Rotting Root 376952, a player-cast goober spell)
// The user holds the vine (a 50% slow, a periodic dummy every 200 ms, no duration) and pulls it by walking away: the first
// tick at RootPullDistance or more from where the pull started snaps the vine out. The snap is 373365's effects: the user
// is knocked back from the root, credited with Vine pulled (190052) and loses the tether. 373365 itself cannot be cast:
// its knockback's destination is a nearby entry searched within its self-only range, which finds nothing and fails the
// whole spell. A user carried beyond the spell's own 30 yd radius (a teleport, a fall) drops the vine without a credit.
class spell_azure_span_pulling_root : public AuraScript
{
    static constexpr float DropDistance = 30.0f;
    static constexpr float RootSearchRange = 40.0f;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_PULLING_ROOT_SNAP, SPELL_PULLING_ROOT_TETHER })
            && ValidateSpellEffect({ { SPELL_PULLING_ROOT_SNAP, EFFECT_1 } });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        _pullStart = GetTarget()->GetPosition();
    }

    void Snap(Player* player) const
    {
        SpellInfo const* snap = sSpellMgr->AssertSpellInfo(SPELL_PULLING_ROOT_SNAP, DIFFICULTY_NONE);
        SpellEffectInfo const& knockback = snap->GetEffect(EFFECT_0);
        Position origin = _pullStart;
        if (GameObject const* root = player->FindNearestGameObject(GO_ROTTING_ROOT, RootSearchRange))
            origin = root->GetPosition();
        player->KnockbackFrom(origin, float(knockback.MiscValue) * 0.1f, float(knockback.CalcValue(player)) * 0.1f, M_PI, nullptr, snap->Id);

        player->KilledMonsterCredit(uint32(snap->GetEffect(EFFECT_1).MiscValue));
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* target = GetTarget();
        float const dist = target->GetExactDist2d(_pullStart);
        if (dist < RootPullDistance)
            return;

        Player* player = target->ToPlayer();
        if (player && dist <= DropDistance && std::abs(target->GetPositionZ() - _pullStart.GetPositionZ()) <= DropDistance)
        {
            Snap(player);
            TC_LOG_INFO("scripts.azure_span", "Rotting Root: {} pulled the vine out {:.1f} yd from the pull start", target->GetName(), dist);
        }
        else
            TC_LOG_INFO("scripts.azure_span", "Rotting Root: {} dropped the vine {:.1f} yd from the pull start", target->GetName(), dist);

        Remove();
        target->RemoveAurasDueToSpell(SPELL_PULLING_ROOT_TETHER);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_azure_span_pulling_root::HandleApply, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_azure_span_pulling_root::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }

    Position _pullStart;
};

// 65594 - Making a Mountain Out of a Gnoll Hill
// The slime carries its rider while the quest is open: complete at the hilltop, or dropped, the ride ends.
class quest_azure_span_making_a_mountain : public QuestScript
{
public:
    quest_azure_span_making_a_mountain() : QuestScript("quest_azure_span_making_a_mountain") { }

    void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus newStatus) override
    {
        if (newStatus != QUEST_STATUS_INCOMPLETE)
            RidingSlime::EndRide(player, "its quest is no longer open");
    }
};

// 185762 - Purified Slime (the ridden slime)
// Its own AI runs only while no rider steers it: a slime left without a rider (its rider got off, or the summoner's saved
// aura summoned it again at login) is dismissed, and the summoner clicks the slime by the camp for a new one.
struct npc_azure_span_riding_slime : public ScriptedAI
{
    npc_azure_span_riding_slime(Creature* creature) : ScriptedAI(creature), _riderlessTimer(3s) { }

    void UpdateAI(uint32 diff) override
    {
        _riderlessTimer -= Milliseconds(diff);
        if (_riderlessTimer > 0s)
            return;
        _riderlessTimer = 3s;

        if (me->GetVehicleKit() && me->GetVehicleKit()->IsVehicleInUse())
            return;
        TempSummon* summon = me->ToTempSummon();
        Player* summoner = summon ? ObjectAccessor::GetPlayer(*me, summon->GetSummonerGUID()) : nullptr;
        if (summoner && summoner->HasAura(SPELL_SUMMON_AND_MAINTAIN_RIDING_SLIME))
            RidingSlime::EndRide(summoner, "no rider on it");
        else
            me->DespawnOrUnsummon();
    }

private:
    Milliseconds _riderlessTimer;
};

enum PrimalPower
{
    NPC_PRIMAL_LAVA_ELEMENTAL           = 186438,
    NPC_PRIMALIST_WORSHIPPER            = 186759,
    NPC_ELEMENTAL_PUNISHER              = 186746,

    SPELL_ELEMENTAL_ABSORB_ELEMENTAL    = 373166,
    SPELL_ELEMENTAL_ABSORB_PUNISHER     = 373168,
    SPELL_ELEMENTAL_ABSORB_WORSHIPPER   = 373170,
};

// The corpses Absorb Elements has drained. A corpse gives its energy once: the corpse stays after the drain, so a
// second use beside it would credit again. A respawn is a new creature with a new guid; entries older than any corpse
// can last are dropped.
class AbsorbedCorpses
{
public:
    static bool IsAbsorbed(ObjectGuid const& guid)
    {
        std::lock_guard<std::mutex> lock(_lock);
        return _absorbed.contains(guid);
    }

    static void MarkAbsorbed(ObjectGuid const& guid)
    {
        std::lock_guard<std::mutex> lock(_lock);
        TimePoint const now = GameTime::Now();
        std::erase_if(_absorbed, [&](auto const& entry) { return now - entry.second > 30min; });
        _absorbed[guid] = now;
    }

private:
    static inline std::mutex _lock;
    static inline std::unordered_map<ObjectGuid, TimePoint> _absorbed;
};

// 373160 - Absorb Elements (Elemental Focus 192479)
// The item's dummy aura lands on the units around the caster; on a fresh corpse of the elementals and worshippers
// around the ritual it drains the corpse and casts the Elemental Absorb credit that corpse is worth on the caster.
class spell_azure_span_absorb_elements : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ELEMENTAL_ABSORB_ELEMENTAL, SPELL_ELEMENTAL_ABSORB_PUNISHER, SPELL_ELEMENTAL_ABSORB_WORSHIPPER });
    }

    static uint32 CreditSpellFor(uint32 entry)
    {
        switch (entry)
        {
            case NPC_PRIMAL_LAVA_ELEMENTAL: return SPELL_ELEMENTAL_ABSORB_ELEMENTAL;
            case NPC_ELEMENTAL_PUNISHER:    return SPELL_ELEMENTAL_ABSORB_PUNISHER;
            case NPC_PRIMALIST_WORSHIPPER:  return SPELL_ELEMENTAL_ABSORB_WORSHIPPER;
            default:                        return 0;
        }
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target)
        {
            Creature const* creature = target->ToCreature();
            return !creature || creature->IsAlive() || !CreditSpellFor(creature->GetEntry())
                || AbsorbedCorpses::IsAbsorbed(creature->GetGUID());
        });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Player* player = Object::ToPlayer(GetCaster());
        Creature* corpse = GetHitCreature();
        if (!player || !corpse || corpse->IsAlive() || AbsorbedCorpses::IsAbsorbed(corpse->GetGUID()))
            return;

        uint32 const creditSpell = CreditSpellFor(corpse->GetEntry());
        if (!creditSpell)
            return;

        AbsorbedCorpses::MarkAbsorbed(corpse->GetGUID());
        player->CastSpell(player, creditSpell, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_azure_span_absorb_elements::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_azure_span_absorb_elements::HandleHit, EFFECT_0, SPELL_EFFECT_APPLY_AURA);
    }
};

// 373166, 373168, 373170 - Elemental Absorb
// The KILL_CREDIT's base points are the share of the progress bar the drained corpse is worth: that many credits.
class spell_azure_span_elemental_absorb : public SpellScript
{
    void HandleCredit(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        Player* player = Object::ToPlayer(GetHitUnit());
        int32 const entry = GetEffectInfo().MiscValue;
        if (!player || entry <= 0)
            return;

        for (int32 i = 0; i < std::max<int32>(1, int32(GetEffectValue())); ++i)
            player->KilledMonsterCredit(uint32(entry));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_azure_span_elemental_absorb::HandleCredit, EFFECT_0, SPELL_EFFECT_KILL_CREDIT);
    }
};

enum StormEatersFury
{
    QUEST_STORM_EATERS_FURY             = 70041,
    OBJECTIVE_ARMY_REPELLED             = 429715,
    OBJECTIVE_FUNNELS_DISPELLED         = 432251,
    OBJECTIVE_ARMY_ELIMINATED           = 432252,

    NPC_PRIMALIST_FIRE_ELEMENTAL        = 198688,
    NPC_PRIMALIST_AIR_ELEMENTAL         = 199380,
    NPC_STORM_FUNNEL                    = 187367,
    NPC_RASZAGETH                       = 189938,
    NPC_ARCHMAGE_KHADGAR                = 193837,
    NPC_ARCANE_DISC_RIDDEN              = 193845,

    SPELL_RIDE_ARCANE_DISC              = 173426,
    SPELL_DISC_ARCANE_BLAST             = 394720,
    SPELL_DISC_KALECGOS_AID             = 394760,
    SPELL_DISC_LEAVE_VEHICLE            = 394722,
    SPELL_DISC_AZURE_DISPEL             = 396373,
    SPELL_DISC_KALECGOS_AID_FINAL       = 396403,
    SPELL_CREDIT_ARMY_REPELLED          = 394755,
    SPELL_CREDIT_FUNNEL_DISPELLED       = 396389,
    SPELL_CREDIT_ARMY_ELIMINATED        = 396398,
    SPELL_RASZAGETH_CONVO               = 394740,

    POINT_DISC_HOVER                    = 1,
    POINT_DISC_HOME                     = 2,

    SAY_RASZAGETH_BOARDING              = 0,
    SAY_RASZAGETH_ARMY                  = 1,
    SAY_RASZAGETH_LAST_WAVE             = 2,
    SAY_RASZAGETH_RETREAT               = 3,
    SAY_KHADGAR_NOT_ALONE               = 0
};

namespace StormEatersFuryEvent
{
    // The disc rises over the battlefield west of Archmage Khadgar and holds there while the army walks below it.
    Position const BoardingSpot = { -3281.69f, -3001.77f, 1246.3f, 3.6f };
    Position const HoverSpot = { -3306.0f, -3010.0f, 1268.0f, 3.5f };
    Position const BattleCenter = { -3347.0f, -3020.0f, 1240.0f };
    std::array<Position, 3> const FunnelSpots = { { { -3344.75f, -3026.5f, 1240.0f }, { -3362.0f, -3002.0f, 1240.0f }, { -3330.0f, -3046.0f, 1240.0f } } };

    constexpr float StrikeRadius = 15.0f;          // SpellRadius 18 of Arcane Blast and Azure Dispel
    constexpr float KalecgosAidRadius = 60.0f;
    constexpr uint32 KalecgosAidStrikes = 8;
    constexpr size_t ArmyAlive = 14;
    constexpr uint32 ArmySpawnsPerTick = 3;

    // The bars of OverrideSpellData 2331, 2330, 2342 and 2341 (slot 6 is Leave Vehicle).
    std::array<uint32, MAX_CREATURE_SPELLS> const BarLeaveOnly = { 0, 0, 0, 0, 0, SPELL_DISC_LEAVE_VEHICLE, 0, 0 };
    std::array<uint32, MAX_CREATURE_SPELLS> const BarRepel = { SPELL_DISC_ARCANE_BLAST, SPELL_DISC_KALECGOS_AID, 0, 0, 0, SPELL_DISC_LEAVE_VEHICLE, 0, 0 };
    std::array<uint32, MAX_CREATURE_SPELLS> const BarFunnels = { SPELL_DISC_ARCANE_BLAST, 0, SPELL_DISC_AZURE_DISPEL, 0, 0, SPELL_DISC_LEAVE_VEHICLE, 0, 0 };
    std::array<uint32, MAX_CREATURE_SPELLS> const BarEliminate = { SPELL_DISC_ARCANE_BLAST, SPELL_DISC_KALECGOS_AID_FINAL, SPELL_DISC_AZURE_DISPEL, 0, 0, SPELL_DISC_LEAVE_VEHICLE, 0, 0 };

    Player* RiderOf(Unit* disc)
    {
        if (Vehicle* kit = disc->GetVehicleKit())
            if (Unit* passenger = kit->GetPassenger(0))
                return passenger->ToPlayer();
        return nullptr;
    }

    bool IsArmy(uint32 entry) { return entry == NPC_PRIMALIST_FIRE_ELEMENTAL || entry == NPC_PRIMALIST_AIR_ELEMENTAL; }

    // The living creatures of \a entries this disc summoned, around \a center: the event's creatures are the rider's
    // private summons, so a disc never touches another rider's army.
    std::vector<Creature*> OwnSummonsAround(Unit* disc, Position const& center, float range, bool (*accept)(uint32))
    {
        std::vector<Creature*> found;
        auto check = [&](Creature* creature)
        {
            TempSummon const* summon = creature->ToTempSummon();
            return creature->IsAlive() && accept(creature->GetEntry()) && summon && summon->GetSummonerGUID() == disc->GetGUID()
                && creature->GetExactDist2d(center) <= range + creature->GetCombatReach();
        };
        Trinity::CreatureListSearcher searcher(disc, found, check);
        Cell::VisitAllObjects(center.GetPositionX(), center.GetPositionY(), disc->GetMap(), searcher, range + 10.0f);
        return found;
    }

    // One Primalist struck down: the kill credit of the objective the rider is on (the army is not counted twice
    // through its KillCredit columns: the creature dies by its own hand).
    void StrikeArmy(Player* rider, Creature* elemental)
    {
        uint32 creditSpell = 0;
        if (!rider->IsQuestObjectiveComplete(QUEST_STORM_EATERS_FURY, OBJECTIVE_ARMY_REPELLED))
            creditSpell = SPELL_CREDIT_ARMY_REPELLED;
        else if (rider->IsQuestObjectiveComplete(QUEST_STORM_EATERS_FURY, OBJECTIVE_FUNNELS_DISPELLED)
            && !rider->IsQuestObjectiveComplete(QUEST_STORM_EATERS_FURY, OBJECTIVE_ARMY_ELIMINATED))
            creditSpell = SPELL_CREDIT_ARMY_ELIMINATED;
        elemental->KillSelf(false);
        if (creditSpell)
            rider->CastSpell(rider, creditSpell, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void Say(Unit* disc, uint32 entry, uint8 group, Player* rider)
    {
        if (Creature* speaker = disc->FindNearestCreature(entry, 250.0f))
            sCreatureTextMgr->SendChat(speaker, group, rider);
    }
}

// 193845 - Arcane Disc (the ridden disc of Vehicle Defense 382534)
// The summon's effect value is the ride spell: the summoner is seated on the disc's first update. Once seated the
// rider charms the disc and its own AI is set aside (Unit::UpdateCharmAI), so the event is run by the rider's
// Vehicle Defense aura (spell_azure_span_vehicle_defense).
struct npc_azure_span_storm_eaters_fury_disc : public ScriptedAI
{
    npc_azure_span_storm_eaters_fury_disc(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (Player* player = summoner->ToPlayer())
            _riderGuid = player->GetGUID();
        me->SetDisableGravity(true);
        me->SetReactState(REACT_PASSIVE);
    }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        Player* rider = passenger->ToPlayer();
        if (!rider || !apply)
            return;

        TC_LOG_INFO("scripts.azure_span", "Storm-Eater's Fury: {} boarded the Arcane Disc", rider->GetGUID().ToString());
        rider->CastSpell(rider, SPELL_RASZAGETH_CONVO, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        StormEatersFuryEvent::Say(me, NPC_RASZAGETH, SAY_RASZAGETH_BOARDING, rider);
        StormEatersFuryEvent::Say(me, NPC_ARCHMAGE_KHADGAR, SAY_KHADGAR_NOT_ALONE, rider);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_boarded)
            return;
        _tick -= Milliseconds(diff);
        if (_tick > 0s)
            return;
        _tick = 1s;
        Player* summoner = ObjectAccessor::GetPlayer(*me, _riderGuid);
        if (summoner && summoner->GetVehicleBase() == me)
        {
            _boarded = true;
            return;
        }
        if (summoner && !summoner->GetVehicle())
            summoner->CastSpell(me, SPELL_RIDE_ARCANE_DISC, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        if (++_boardTries > 5)
            me->DespawnOrUnsummon();
    }

private:
    ObjectGuid _riderGuid;
    Milliseconds _tick = 200ms;
    uint32 _boardTries = 0;
    bool _boarded = false;
};

// 382534 - Vehicle Defense (DNT)
// The rider's aura runs the event once a second (its dummy effect made periodic): the disc rises over the battlefield,
// the army walks below until 150 are repelled, three Storm Funnels wait for Azure Dispel, the army returns until 200 are
// eliminated, Raszageth retreats and the disc sets its rider down where it was boarded. Each stage has its own bar
// (OverrideSpellData 2330, 2342, 2341). Leaving the disc removes the aura (AuraInterruptFlags2 AbandonVehicle) and
// with it the disc, the orb and the event's creatures.
class spell_azure_span_vehicle_defense : public AuraScript
{
    enum class Stage { Boarding, Rising, Repel, Funnels, Eliminate, Ending, Landing };

    void CalcPeriodic(AuraEffect const* /*aurEff*/, bool& isPeriodic, int32& amplitude)
    {
        isPeriodic = true;
        amplitude = 1 * IN_MILLISECONDS;
    }

    void HandleTick(AuraEffect const* /*aurEff*/)
    {
        Player* rider = GetTarget()->ToPlayer();
        Creature* disc = rider ? Object::ToCreature(rider->GetVehicleBase()) : nullptr;
        if (!rider)
            return;
        if (!disc || disc->GetEntry() != NPC_ARCANE_DISC_RIDDEN)
        {
            if (_stage != Stage::Boarding || ++_waitTicks > 10)
                Remove();
            return;
        }

        switch (_stage)
        {
            case Stage::Boarding:
            {
                _stage = Stage::Rising;
                SetBar(rider, disc, StormEatersFuryEvent::BarRepel);
                Position const hover = StormEatersFuryEvent::HoverSpot;
                disc->GetMotionMaster()->LaunchMoveSpline([hover](Movement::MoveSplineInit& init)
                {
                    init.MoveTo(hover.GetPositionX(), hover.GetPositionY(), hover.GetPositionZ(), false);
                    init.SetFly();
                    init.SetVelocity(8.0f);
                }, POINT_DISC_HOVER, MOTION_PRIORITY_NORMAL, EFFECT_MOTION_TYPE);
                TC_LOG_INFO("scripts.azure_span", "Storm-Eater's Fury: the Arcane Disc of {} rises", rider->GetGUID().ToString());
                break;
            }
            case Stage::Rising:
                if (disc->movespline->Finalized() || ++_waitTicks > 20)
                {
                    disc->SetFacingTo(StormEatersFuryEvent::HoverSpot.GetOrientation());
                    EnterStage(rider, disc);
                }
                break;
            case Stage::Repel:
            case Stage::Funnels:
            case Stage::Eliminate:
                if (NextStage(rider) != _stage)
                    EnterStage(rider, disc);
                else if (_stage == Stage::Funnels)
                    KeepFunnels(rider, disc);
                else
                    KeepArmy(rider, disc);
                break;
            case Stage::Ending:
                if (++_waitTicks >= 6)
                {
                    _stage = Stage::Landing;
                    _waitTicks = 0;
                    Position const home = StormEatersFuryEvent::BoardingSpot;
                    disc->GetMotionMaster()->LaunchMoveSpline([home](Movement::MoveSplineInit& init)
                    {
                        init.MoveTo(home.GetPositionX(), home.GetPositionY(), home.GetPositionZ() + 1.0f, false);
                        init.SetFly();
                        init.SetVelocity(10.0f);
                    }, POINT_DISC_HOME, MOTION_PRIORITY_NORMAL, EFFECT_MOTION_TYPE);
                }
                break;
            case Stage::Landing:
                if (disc->movespline->Finalized() || ++_waitTicks > 15)
                {
                    TC_LOG_INFO("scripts.azure_span", "Storm-Eater's Fury: the Arcane Disc sets {} down", rider->GetGUID().ToString());
                    rider->ExitVehicle(&StormEatersFuryEvent::BoardingSpot);
                }
                break;
            default:
                break;
        }
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        TC_LOG_INFO("scripts.azure_span", "Storm-Eater's Fury: Vehicle Defense ends for {} at stage {}", GetTarget()->GetGUID().ToString(), uint32(_stage));
        DespawnEvent(GetTarget());
    }

    Stage NextStage(Player* rider) const
    {
        if (rider->GetQuestStatus(QUEST_STORM_EATERS_FURY) != QUEST_STATUS_INCOMPLETE)
            return Stage::Ending;
        if (!rider->IsQuestObjectiveComplete(QUEST_STORM_EATERS_FURY, OBJECTIVE_ARMY_REPELLED))
            return Stage::Repel;
        if (!rider->IsQuestObjectiveComplete(QUEST_STORM_EATERS_FURY, OBJECTIVE_FUNNELS_DISPELLED))
            return Stage::Funnels;
        if (!rider->IsQuestObjectiveComplete(QUEST_STORM_EATERS_FURY, OBJECTIVE_ARMY_ELIMINATED))
            return Stage::Eliminate;
        return Stage::Ending;
    }

    void EnterStage(Player* rider, Creature* disc)
    {
        _stage = NextStage(rider);
        _waitTicks = 0;
        TC_LOG_INFO("scripts.azure_span", "Storm-Eater's Fury: {} enters stage {} (disc at {:.1f} {:.1f} {:.1f}, rider at {:.1f} {:.1f} {:.1f})",
            rider->GetGUID().ToString(), uint32(_stage), disc->GetPositionX(), disc->GetPositionY(), disc->GetPositionZ(),
            rider->GetPositionX(), rider->GetPositionY(), rider->GetPositionZ());
        DespawnEvent(rider);
        switch (_stage)
        {
            case Stage::Repel:
                SetBar(rider, disc, StormEatersFuryEvent::BarRepel);
                StormEatersFuryEvent::Say(disc, NPC_RASZAGETH, SAY_RASZAGETH_ARMY, rider);
                KeepArmy(rider, disc);
                break;
            case Stage::Funnels:
                SetBar(rider, disc, StormEatersFuryEvent::BarFunnels);
                KeepFunnels(rider, disc);
                break;
            case Stage::Eliminate:
                SetBar(rider, disc, StormEatersFuryEvent::BarEliminate);
                StormEatersFuryEvent::Say(disc, NPC_RASZAGETH, SAY_RASZAGETH_LAST_WAVE, rider);
                KeepArmy(rider, disc);
                break;
            case Stage::Ending:
                SetBar(rider, disc, StormEatersFuryEvent::BarLeaveOnly);
                StormEatersFuryEvent::Say(disc, NPC_RASZAGETH, SAY_RASZAGETH_RETREAT, rider);
                break;
            default:
                break;
        }
    }

    static void SetBar(Player* rider, Creature* disc, std::array<uint32, MAX_CREATURE_SPELLS> const& bar)
    {
        std::copy(bar.begin(), bar.end(), std::begin(disc->m_spells));
        rider->VehicleSpellInitialize();
    }

    static Position GroundPoint(Creature* disc, Position const& center, float minRadius, float maxRadius)
    {
        float const angle = frand(0.0f, 2.0f * float(M_PI));
        float const radius = frand(minRadius, maxRadius);
        float const x = center.GetPositionX() + radius * std::cos(angle);
        float const y = center.GetPositionY() + radius * std::sin(angle);
        float const z = disc->GetMap()->GetHeight(disc->GetPhaseShift(), x, y, center.GetPositionZ() + 25.0f, true, 80.0f);
        return { x, y, z, angle + float(M_PI) };
    }

    void KeepArmy(Player* rider, Creature* disc)
    {
        std::erase_if(_army, [&](ObjectGuid const& guid)
        {
            Creature* elemental = ObjectAccessor::GetCreature(*rider, guid);
            return !elemental || !elemental->IsAlive();
        });
        for (uint32 i = 0; i < StormEatersFuryEvent::ArmySpawnsPerTick && _army.size() < StormEatersFuryEvent::ArmyAlive; ++i)
        {
            Position const pos = GroundPoint(disc, StormEatersFuryEvent::BattleCenter, 4.0f, 28.0f);
            if (pos.GetPositionZ() <= INVALID_HEIGHT)
                continue;
            uint32 const entry = (_stage == Stage::Eliminate && urand(0, 1)) ? NPC_PRIMALIST_AIR_ELEMENTAL : NPC_PRIMALIST_FIRE_ELEMENTAL;
            if (TempSummon* elemental = disc->SummonCreature(entry, pos, TEMPSUMMON_TIMED_DESPAWN, 5min, 0, 0, rider->GetGUID()))
            {
                elemental->SetReactState(REACT_PASSIVE);
                elemental->GetMotionMaster()->MoveRandom(6.0f);
                _army.push_back(elemental->GetGUID());
            }
        }
    }

    void KeepFunnels(Player* rider, Creature* disc)
    {
        std::erase_if(_funnels, [&](ObjectGuid const& guid)
        {
            Creature* funnel = ObjectAccessor::GetCreature(*rider, guid);
            return !funnel || !funnel->IsAlive();
        });
        if (!_funnels.empty())
            return;
        // A fresh set while funnels are still owed (the first set, or one lost to its despawn timer).
        for (Position const& spot : StormEatersFuryEvent::FunnelSpots)
        {
            Position pos = GroundPoint(disc, spot, 0.0f, 0.0f);
            if (pos.GetPositionZ() <= INVALID_HEIGHT)
                pos = spot;
            if (TempSummon* funnel = disc->SummonCreature(NPC_STORM_FUNNEL, pos, TEMPSUMMON_TIMED_DESPAWN, 5min, 0, 0, rider->GetGUID()))
            {
                funnel->SetReactState(REACT_PASSIVE);
                _funnels.push_back(funnel->GetGUID());
            }
        }
    }

    void DespawnEvent(Unit* rider)
    {
        for (ObjectGuid const& guid : _army)
            if (Creature* elemental = ObjectAccessor::GetCreature(*rider, guid))
                elemental->DespawnOrUnsummon();
        for (ObjectGuid const& guid : _funnels)
            if (Creature* funnel = ObjectAccessor::GetCreature(*rider, guid))
                funnel->DespawnOrUnsummon();
        _army.clear();
        _funnels.clear();
    }

    void Register() override
    {
        DoEffectCalcPeriodic += AuraEffectCalcPeriodicFn(spell_azure_span_vehicle_defense::CalcPeriodic, EFFECT_1, SPELL_AURA_DUMMY);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_azure_span_vehicle_defense::HandleTick, EFFECT_1, SPELL_AURA_DUMMY);
        AfterEffectRemove += AuraEffectRemoveFn(spell_azure_span_vehicle_defense::HandleRemove, EFFECT_1, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }

    Stage _stage = Stage::Boarding;
    uint32 _waitTicks = 0;
    std::vector<ObjectGuid> _army;
    std::vector<ObjectGuid> _funnels;
};

// 394720 - Arcane Blast (the Arcane Disc's bar)
// DB2 gives the blast a dummy at its target point: it strikes down up to its MaxTargets of the disc's Primalists there.
class spell_azure_span_disc_arcane_blast : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* disc = GetCaster();
        WorldLocation const* dest = GetHitDest();
        Player* rider = disc ? StormEatersFuryEvent::RiderOf(disc) : nullptr;
        if (!rider || !dest)
            return;

        std::vector<Creature*> targets = StormEatersFuryEvent::OwnSummonsAround(disc, *dest, StormEatersFuryEvent::StrikeRadius, StormEatersFuryEvent::IsArmy);
        std::sort(targets.begin(), targets.end(), [&](Creature const* a, Creature const* b) { return a->GetExactDist2dSq(*dest) < b->GetExactDist2dSq(*dest); });
        uint32 const maxTargets = GetSpellInfo()->MaxAffectedTargets ? GetSpellInfo()->MaxAffectedTargets : uint32(targets.size());
        for (size_t i = 0; i < targets.size() && i < maxTargets; ++i)
            StormEatersFuryEvent::StrikeArmy(rider, targets[i]);
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_azure_span_disc_arcane_blast::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 396373 - Azure Dispel (the Arcane Disc's bar)
// DB2 gives the dispel a dummy at its target point: every Storm Funnel of the disc there is dispelled and credited.
class spell_azure_span_disc_azure_dispel : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* disc = GetCaster();
        WorldLocation const* dest = GetHitDest();
        Player* rider = disc ? StormEatersFuryEvent::RiderOf(disc) : nullptr;
        if (!rider || !dest)
            return;

        for (Creature* funnel : StormEatersFuryEvent::OwnSummonsAround(disc, *dest, StormEatersFuryEvent::StrikeRadius,
            [](uint32 entry) { return entry == NPC_STORM_FUNNEL; }))
        {
            funnel->KillSelf(false);
            funnel->DespawnOrUnsummon(2s);
            rider->CastSpell(rider, SPELL_CREDIT_FUNNEL_DISPELLED, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_azure_span_disc_azure_dispel::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 394760, 396403 - Kalecgos's Aid (the Arcane Disc's bar)
// Kalecgos sweeps the field below the disc: several of the disc's Primalists are struck down.
class spell_azure_span_disc_kalecgos_aid : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* disc = GetCaster();
        Player* rider = disc ? StormEatersFuryEvent::RiderOf(disc) : nullptr;
        if (!rider)
            return;

        std::vector<Creature*> targets = StormEatersFuryEvent::OwnSummonsAround(disc, StormEatersFuryEvent::BattleCenter,
            StormEatersFuryEvent::KalecgosAidRadius, StormEatersFuryEvent::IsArmy);
        for (size_t i = 0; i < targets.size() && i < StormEatersFuryEvent::KalecgosAidStrikes; ++i)
            StormEatersFuryEvent::StrikeArmy(rider, targets[i]);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_azure_span_disc_kalecgos_aid::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 394722 - Leave Vehicle (the Arcane Disc's bar)
class spell_azure_span_disc_leave_vehicle : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        if (Unit* disc = GetCaster())
            if (Player* rider = StormEatersFuryEvent::RiderOf(disc))
                rider->ExitVehicle(&StormEatersFuryEvent::BoardingSpot);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_azure_span_disc_leave_vehicle::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

enum FriendshipForGranted
{
    NPC_RANNAN_KORREN                   = 189791,
    NPC_LATHOS_SUNBAND                  = 189792,
    NPC_MAIN_DRAGON_CONSOLE             = 189911,

    SPELL_DESTROY_RADDERER              = 373367,

    TEXT_RANNAN_EXPLODED                = 218467,
    TEXT_LATHOS_NOT_ENOUGH_TIME         = 218469,
    TEXT_RANNAN_OUT_OF_YOUR_MIND        = 218474,
    TEXT_LATHOS_FAILED_MY_PEOPLE        = 218476,
    TEXT_RANNAN_DISOWNED                = 218479,
    TEXT_LATHOS_FUTURE_OF_EXPEDITION    = 218480,
    TEXT_LATHOS_GOODBYE                 = 218678,
};

// 373061 - R.A.D.D.E.R.E.R (item 192475)
// The channel's FORCE_CAST of Destroy RADDERER removes the item as the channel starts, and a channel whose cast item is
// gone is cancelled before its aura on the Main Dragon Console ticks. The destroy waits for the tick instead.
class spell_azure_span_radderer : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DESTROY_RADDERER });
    }

    void PreventDestroy(SpellEffIndex effIndex)
    {
        if (GetEffectInfo(effIndex).TriggerSpell == SPELL_DESTROY_RADDERER)
            PreventHitDefaultEffect(effIndex);
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_azure_span_radderer::PreventDestroy, EFFECT_1, SPELL_EFFECT_FORCE_CAST);
    }
};

// 373061 - R.A.D.D.E.R.E.R (item 192475)
// The aura's tick on the Main Dragon Console sends event 80688, which nothing on this server handles. The tick credits
// the user with the console and destroys the item; then Rannan and Lathos speak the conversation lines that follow the
// device exploding, Lathos dispels the barrier himself and the user is credited with him.
class spell_azure_span_radderer_aura : public AuraScript
{
    struct Line
    {
        uint32 Speaker;
        uint32 TextId;
        Milliseconds Delay;
    };

    static constexpr std::array<Line, 7> Dialogue =
    { {
        { NPC_RANNAN_KORREN, TEXT_RANNAN_EXPLODED,              0ms    },
        { NPC_LATHOS_SUNBAND, TEXT_LATHOS_NOT_ENOUGH_TIME,      4s     },
        { NPC_RANNAN_KORREN, TEXT_RANNAN_OUT_OF_YOUR_MIND,      7s     },
        { NPC_LATHOS_SUNBAND, TEXT_LATHOS_FAILED_MY_PEOPLE,     11s    },
        { NPC_RANNAN_KORREN, TEXT_RANNAN_DISOWNED,              16s    },
        { NPC_LATHOS_SUNBAND, TEXT_LATHOS_FUTURE_OF_EXPEDITION, 21s    },
        { NPC_LATHOS_SUNBAND, TEXT_LATHOS_GOODBYE,              26s    },
    } };

    static constexpr Milliseconds BarrierDispelled = 30s;
    static constexpr float SpeakerSearchRange = 40.0f;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DESTROY_RADDERER });
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        Player* player = Object::ToPlayer(GetCaster());
        Creature* console = GetTarget()->ToCreature();
        if (!player || !console || console->GetEntry() != NPC_MAIN_DRAGON_CONSOLE)
            return;

        player->KilledMonsterCredit(NPC_MAIN_DRAGON_CONSOLE, console->GetGUID());
        player->CastSpell(player, SPELL_DESTROY_RADDERER, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        TC_LOG_INFO("scripts.azure_span", "R.A.D.D.E.R.E.R: {} credited with {} (console reached)", player->GetName(), uint32(NPC_MAIN_DRAGON_CONSOLE));

        Creature* rannan = console->FindNearestCreature(NPC_RANNAN_KORREN, SpeakerSearchRange);
        Creature* lathos = console->FindNearestCreature(NPC_LATHOS_SUNBAND, SpeakerSearchRange);
        ObjectGuid const playerGuid = player->GetGUID();
        ObjectGuid const rannanGuid = rannan ? rannan->GetGUID() : ObjectGuid::Empty;
        ObjectGuid const lathosGuid = lathos ? lathos->GetGUID() : ObjectGuid::Empty;

        for (Line const& line : Dialogue)
        {
            console->m_Events.AddEventAtOffset([console, line, playerGuid, rannanGuid, lathosGuid]()
            {
                ObjectGuid const speakerGuid = line.Speaker == NPC_RANNAN_KORREN ? rannanGuid : lathosGuid;
                if (Creature* speaker = ObjectAccessor::GetCreature(*console, speakerGuid))
                {
                    speaker->Say(line.TextId, ObjectAccessor::GetPlayer(*console, playerGuid));
                    TC_LOG_INFO("scripts.azure_span", "R.A.D.D.E.R.E.R: {} says broadcast text {} for {}", speaker->GetEntry(), line.TextId, playerGuid.ToString());
                }
            }, line.Delay);
        }

        console->m_Events.AddEventAtOffset([console, playerGuid, lathosGuid]()
        {
            if (Player* user = ObjectAccessor::GetPlayer(*console, playerGuid))
            {
                user->KilledMonsterCredit(NPC_LATHOS_SUNBAND, lathosGuid);
                TC_LOG_INFO("scripts.azure_span", "R.A.D.D.E.R.E.R: {} credited with {} (barrier dispelled)", user->GetName(), uint32(NPC_LATHOS_SUNBAND));
            }
        }, BarrierDispelled);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_azure_span_radderer_aura::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

enum WelcomeToTheAssembly
{
    OBJECTIVE_XAVIN_SPOKEN_TO           = 431467,
};

// 70550 - Welcome to the Assembly
// The server has no Cobalt Assembly traits, so the criteria tree of the first trait is credited with the talk that opens them.
class quest_azure_span_welcome_to_the_assembly : public QuestScript
{
public:
    quest_azure_span_welcome_to_the_assembly() : QuestScript("quest_azure_span_welcome_to_the_assembly") { }

    void OnQuestObjectiveChange(Player* player, Quest const* quest, QuestObjective const& objective, int32 /*oldAmount*/, int32 newAmount) override
    {
        if (objective.ID != OBJECTIVE_XAVIN_SPOKEN_TO || newAmount < objective.Amount)
            return;

        for (QuestObjective const& other : quest->GetObjectives())
            if (other.Type == QUEST_OBJECTIVE_CRITERIA_TREE)
                player->KillCreditCriteriaTreeObjective(other);
    }
};

void AddSC_zone_the_azure_span()
{
    RegisterCreatureAI(npc_azure_span_storm_eaters_fury_disc);
    RegisterSpellScript(spell_azure_span_vehicle_defense);
    RegisterSpellScript(spell_azure_span_disc_arcane_blast);
    RegisterSpellScript(spell_azure_span_disc_azure_dispel);
    RegisterSpellScript(spell_azure_span_disc_kalecgos_aid);
    RegisterSpellScript(spell_azure_span_disc_leave_vehicle);
    new scene_azure_span_transport_to_archive();
    RegisterSpellScript(spell_azure_span_searching_through_bag);
    RegisterSpellScript(spell_azure_span_ley_scepter);
    RegisterSpellScript(spell_azure_span_stabilized_arcane_energy);
    RegisterSpellScript(spell_azure_span_arcane_hook);
    RegisterGameObjectAI(go_azure_span_arcane_field);
    RegisterSpellScript(spell_azure_span_tome_arcane_blast);
    RegisterSpellScript(spell_azure_span_tome_charge);
    RegisterCreatureAI(npc_azure_span_tome_of_spellflinging);
    RegisterSpellScript(spell_azure_span_slime_lunge);
    RegisterSpellScript(spell_azure_span_pulling_root);
    new quest_azure_span_making_a_mountain();
    new quest_azure_span_welcome_to_the_assembly();
    RegisterCreatureAI(npc_azure_span_riding_slime);
    RegisterSpellScript(spell_azure_span_absorb_elements);
    RegisterSpellScript(spell_azure_span_elemental_absorb);
    RegisterSpellAndAuraScriptPair(spell_azure_span_radderer, spell_azure_span_radderer_aura);
}
