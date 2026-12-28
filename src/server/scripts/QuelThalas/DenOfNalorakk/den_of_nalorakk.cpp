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

#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "BotHazardMgr.h"
#include "BotHealPredict.h"
#include "Containers.h"
#include "DB2Stores.h"
#include "Creature.h"
#include "GameObject.h"
#include "GameTime.h"
#include "GameObjectAI.h"
#include "GridDefines.h"
#include "InstanceScenario.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Log.h"
#include "Map.h"
#include "MapReference.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SmartAI.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "StringFormat.h"
#include "TemporarySummon.h"
#include "ThreatManager.h"
#include "Vehicle.h"
#include "cryo_surge_target.h"
#include "den_of_nalorakk.h"
#include "earthquake_targets.h"
#include "enemy_recast.h"
#include "rotten_supplies_target.h"
#include "searing_magma_target.h"
#include "volatile_totem_spots.h"
#include <algorithm>
#include <any>
#include <array>
#include <deque>
#include <limits>
#include <optional>
#include <span>
#include <unordered_map>

namespace DenOfNalorakkTraversalScripts
{
constexpr uint32 SPELL_LOOTABLE_OFFERING_VISUAL = 1279403; // [DNT] Lootable Offering Visual (template aura)

// The snow pyre and Nanea's spirit (spawn group on Sentinel of Winter DONE) stand at Zygor's exit link start
// (4583.8, -5181.0).
Position const SnowPyre = { 4583.8f, -5181.0f, 52.18f };
}

using namespace DenOfNalorakkTraversalScripts;

// 616377, 616428 - Ethereal Pyre (gossip 40087 / 40088 "<Meditate on the sound of the flames.>")
// The hub pyre sends the player into the dream; the snow pyre (summoned after the Sentinel of Winter) back to the hub.
// The wing pyre 613266 is not used again in the videos (the doc's section 3): its option does nothing.
struct go_den_of_nalorakk_ethereal_pyre : public GameObjectAI
{
    go_den_of_nalorakk_ethereal_pyre(GameObject* go) : GameObjectAI(go) { }

    bool OnGossipSelect(Player* player, uint32 menuId, uint32 gossipListId) override
    {
        CloseGossipMenuFor(player);
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} selects option {} of menu {} at Ethereal Pyre {} (spawn {})",
            player->GetName(), gossipListId, menuId, me->GetEntry(), me->GetSpawnId());

        if (me->GetEntry() == GO_HUB_PYRE || me->GetEntry() == GO_SNOW_PYRE)
            DenOfNalorakkMeditate(player, me->GetEntry());
        return true;
    }
};

bool IsBarrelOfApplesGameObject(uint32 entry)
{
    return entry == GO_BARREL_OF_APPLES_1 || entry == GO_BARREL_OF_APPLES_2 || entry == GO_BARREL_OF_APPLES_3 || entry == GO_BARREL_OF_APPLES_4;
}

// 244941, 245750 Berry Bush; 245716 Barrel of Apples; 245638, 245698 Salmon Pool - the dream's offerings (spellclick).
// Each spawn counts once toward 'Offerings Acquired: x/6', when its use ends: Gather Berries and Gather Apples are casts of 3 s
// (spell_den_of_nalorakk_gather_berries, go_den_of_nalorakk_barrel_of_apples), a Salmon Pool is fished in, out of combat, with a channel of 22 s
// that gives the fish when it bites. A use that is broken off gives nothing, and the spawn stays. The Keen-Eyed Striker above the first Berry Bush comes for its
// berries by itself (npc_den_of_nalorakk_berry_striker): the use calls nothing.
// A Barrel of Apples creature stands inside a Barrel of Apples gameobject, which is what the client interacts with
// (the creature is untargetable by the client): the gameobject's open (go_den_of_nalorakk_barrel_of_apples) gathers
// the creature's offering, so the offering is counted by the creature's spawn whichever of the two was used.
struct npc_den_of_nalorakk_offering : public ScriptedAI
{
    npc_den_of_nalorakk_offering(Creature* creature) : ScriptedAI(creature) { }

    static constexpr uint32 SPELL_GATHER_BERRIES = 1239001;     // 3 s cast
    static constexpr uint32 SPELL_GATHER_APPLES = 1239300;      // 3 s cast
    static constexpr float BARREL_SEARCH = 3.0f;
    // The bite: the spell's data says only that the channel lasts 22 s; logged members stand 8 to 18 s at a pool, the pull of the line included.
    static constexpr uint32 FISH_BITES_FROM = 7000;
    static constexpr uint32 FISH_BITES_TO = 18000;

    void OnSpellClick(Unit* clicker, bool spellClickHandled) override
    {
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} spellclicks {} {} (spawn {}), spellclick handled {}",
            clicker->GetName(), me->GetName(), me->GetEntry(), me->GetSpawnId(), spellClickHandled ? 1 : 0);
        Player* player = clicker->ToPlayer();
        if (!player || !me->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
            return;

        // Gather Apples needs the gameobject for its target: the click on the creature casts it there.
        if (me->GetEntry() == NPC_BARREL_OF_APPLES)
        {
            for (GameObject* barrel : Barrels())
                if (!barrel->HasFlag(GO_FLAG_NOT_SELECTABLE))
                {
                    player->CastSpell(barrel, SPELL_GATHER_APPLES);
                    break;
                }
            return;
        }

        if (!spellClickHandled)
            return;
        if (me->GetEntry() == NPC_BERRY_BUSH_A || me->GetEntry() == NPC_BERRY_BUSH_B)
            _users[player->GetGUID()] = 0;
        else if (Spell const* channel = player->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
        {
            _users[player->GetGUID()] = urand(FISH_BITES_FROM, FISH_BITES_TO);
            _fishing = channel->GetSpellInfo()->Id;
        }
    }

    /// The ms until the last of the players that fish here has the fish; the shortest a fish takes while nobody does.
    uint32 GetData(uint32 id) const override
    {
        if (id != DATA_FISH_BITES_IN)
            return 0;
        uint32 leftMs = 0;
        for (auto const& [user, biteMs] : _users)
            leftMs = std::max(leftMs, biteMs);
        return _users.empty() ? FISH_BITES_FROM : leftMs;
    }

    /// Whether \a player's last use was of this spawn; it is over with the question.
    bool EndUse(Player const* player) { return _users.erase(player->GetGUID()) != 0; }

    std::list<GameObject*> Barrels() const
    {
        std::list<GameObject*> barrels;
        FindGameObjectOptions options;
        options.GameObjectType = GAMEOBJECT_TYPE_GOOBER;
        me->GetGameObjectListWithOptionsInGrid(barrels, BARREL_SEARCH, options);
        barrels.remove_if([](GameObject const* barrel) { return !IsBarrelOfApplesGameObject(barrel->GetEntry()); });
        return barrels;
    }

    void Gather(Player* player, GameObject* source)
    {
        if (!me->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
            return;

        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} gathers {} {} (spawn {}) through {}", player->GetName(), me->GetName(),
            me->GetEntry(), me->GetSpawnId(), source ? Trinity::StringFormat("gameobject {} (spawn {})", source->GetEntry(), source->GetSpawnId()) : std::string("its use"));

        me->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        me->RemoveAurasDueToSpell(SPELL_LOOTABLE_OFFERING_VISUAL);

        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SetData(DATA_OFFERING, uint32(me->GetSpawnId()));
    }

    /// The offering is gone and nobody gets it (the Striker's Scavenge). False when it was taken before.
    bool Steal(Creature const* thief)
    {
        if (!me->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
            return false;

        me->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        me->RemoveAurasDueToSpell(SPELL_LOOTABLE_OFFERING_VISUAL);
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} steals the offering of {} {} (spawn {})", thief->GetName(), me->GetName(),
            me->GetEntry(), me->GetSpawnId());
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_fishing)
            return;
        for (auto it = _users.begin(); it != _users.end();)
        {
            Player* player = ObjectAccessor::GetPlayer(*me, it->first);
            Spell const* channel = player ? player->GetCurrentSpell(CURRENT_CHANNELED_SPELL) : nullptr;
            if (!channel || channel->GetSpellInfo()->Id != _fishing)
            {
                TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: the fishing of {} at {} (spawn {}) is broken off, {} ms before the bite",
                    player ? player->GetName() : std::string("a player that left"), me->GetEntry(), me->GetSpawnId(), it->second);
                it = _users.erase(it);
                continue;
            }
            if (it->second > diff)
            {
                it->second -= diff;
                ++it;
                continue;
            }
            it = _users.erase(it);
            player->FinishSpell(CURRENT_CHANNELED_SPELL);
            player->RemoveAurasDueToSpell(_fishing);
            Gather(player, nullptr);
        }
    }

private:
    std::map<ObjectGuid, uint32> _users;    // who uses the spawn; at a Salmon Pool the ms to the bite
    uint32 _fishing = 0;                    // the channel of a Salmon Pool, once somebody fished in it
};

// 1239001 - Gather Berries: the cast's end gathers the Berry Bush the caster clicked.
class spell_den_of_nalorakk_gather_berries : public SpellScript
{
    static constexpr float BUSH_SEARCH = 15.0f;

    void HandleAfterCast()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return;
        for (uint32 entry : { NPC_BERRY_BUSH_A, NPC_BERRY_BUSH_B })
        {
            std::list<Creature*> bushes;
            player->GetCreatureListWithEntryInGrid(bushes, entry, BUSH_SEARCH);
            for (Creature* bush : bushes)
                if (npc_den_of_nalorakk_offering* ai = dynamic_cast<npc_den_of_nalorakk_offering*>(bush->AI()))
                    if (ai->EndUse(player))
                        ai->Gather(player, nullptr);
        }
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_den_of_nalorakk_gather_berries::HandleAfterCast);
    }
};

// 245752 - Keen-Eyed Striker on its perch above the Berry Bush. As soon as a player is near the bush (the pyre the party wakes
// at is) it glides down to it, casts Scavenge once and, when nothing stops the cast, steals the offering. Until that cast has
// ended it answers no attack and starts none; a crowd control only delays it. Then it is a creature like the others, with its
// SmartAI rows (Razor Dive), at the bush.
struct npc_den_of_nalorakk_berry_striker : public SmartAI
{
    npc_den_of_nalorakk_berry_striker(Creature* creature) : SmartAI(creature) { }

    static constexpr uint32 SPELL_SCAVENGE = 1239394;       // 3 s, interruptible
    static constexpr uint32 POINT_BUSH = 1;
    static constexpr float PLAYER_NEAR_BUSH = 60.0f;        // the wing pyre is 58 yd from the bush
    static constexpr float BUSH_SEARCH = 60.0f;
    static constexpr float LANDS_BESIDE_BUSH = 3.0f;
    static constexpr float GLIDE_SECONDS = 8.0f;
    static constexpr uint32 WATCH_INTERVAL = 500;
    static constexpr uint32 SETTLE = 800;                   // from the landing to the cast

    enum class Phase : uint8 { Perched, Gliding, Landed, Scavenging, Free };

    void JustAppeared() override
    {
        SmartAI::JustAppeared();
        _phase = Phase::Perched;
        _timer = 0;
        me->SetDisableGravity(true);
        me->SetReactState(REACT_PASSIVE);
    }

    void AttackStart(Unit* who) override
    {
        if (_phase == Phase::Free)
            SmartAI::AttackStart(who);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (_phase == Phase::Free)
        {
            SmartAI::EnterEvadeMode(why);
            return;
        }
        // Its attackers are gone: it keeps to the berries.
        me->CombatStop(true);
        EngagementOver();
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        SmartAI::MovementInform(type, id);
        if (type != POINT_MOTION_TYPE || id != POINT_BUSH || _phase != Phase::Gliding)
            return;
        me->SetDisableGravity(false);
        _phase = Phase::Landed;
        _timer = SETTLE;
    }

    void OnSpellCast(SpellInfo const* spellInfo) override
    {
        SmartAI::OnSpellCast(spellInfo);
        if (spellInfo->Id != SPELL_SCAVENGE || _phase != Phase::Scavenging)
            return;
        if (Creature* bush = Bush())
            if (npc_den_of_nalorakk_offering* offering = dynamic_cast<npc_den_of_nalorakk_offering*>(bush->AI()))
                offering->Steal(me);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_phase == Phase::Free)
        {
            SmartAI::UpdateAI(diff);
            return;
        }
        if (!me->IsAlive())
            return;

        _timer = _timer > diff ? _timer - diff : 0;
        if (_timer || me->HasUnitState(UNIT_STATE_LOST_CONTROL))
            return;

        switch (_phase)
        {
            case Phase::Perched:
                _timer = WATCH_INTERVAL;
                if (Creature* bush = Bush())
                    if (me->IsEngaged() || PlayerNear(bush))
                        Glide(bush);
                break;
            case Phase::Landed:
                if (me->HasUnitState(UNIT_STATE_CASTING))
                    break;
                if (DoCastSelf(SPELL_SCAVENGE) == SPELL_CAST_OK)
                    _phase = Phase::Scavenging;
                else
                    _timer = WATCH_INTERVAL;    // silenced or pushed: it tries again
                break;
            case Phase::Scavenging:
                if (!me->HasUnitState(UNIT_STATE_CASTING))
                    Free();
                break;
            default:
                break;
        }
    }

private:
    Creature* Bush() const
    {
        Creature* bush = me->FindNearestCreature(NPC_BERRY_BUSH_A, BUSH_SEARCH);
        return bush ? bush : me->FindNearestCreature(NPC_BERRY_BUSH_B, BUSH_SEARCH);
    }

    static bool PlayerNear(Creature const* bush)
    {
        for (MapReference const& ref : bush->GetMap()->GetPlayers())
            if (Player const* player = ref.GetSource())
                if (player->IsAlive() && !player->IsGameMaster() && player->GetExactDist2d(bush) <= PLAYER_NEAR_BUSH)
                    return true;
        return false;
    }

    void Glide(Creature* bush)
    {
        _phase = Phase::Gliding;
        me->TextEmote("|T1929247:20|t An eagle descends down to |cFFFF0000|Hspell:1239394|h[Scavenge]|h|r nearby berries!", nullptr, true);
        float const angle = bush->GetAbsoluteAngle(me);
        Position spot = bush->GetPosition();
        spot.m_positionX += LANDS_BESIDE_BUSH * std::cos(angle);
        spot.m_positionY += LANDS_BESIDE_BUSH * std::sin(angle);
        spot.m_positionZ = bush->GetMapHeight(spot.m_positionX, spot.m_positionY, spot.m_positionZ + 2.0f);
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: Keen-Eyed Striker {} leaves its perch for Berry Bush {} ({:.1f} yd)",
            me->GetSpawnId(), bush->GetSpawnId(), me->GetExactDist(&spot));
        me->SetHomePosition(spot.m_positionX, spot.m_positionY, spot.m_positionZ, me->GetOrientation());
        me->GetMotionMaster()->MovePoint(POINT_BUSH, spot, false, {}, me->GetExactDist(&spot) / GLIDE_SECONDS);
    }

    void Free()
    {
        _phase = Phase::Free;
        me->SetReactState(REACT_AGGRESSIVE);
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: Keen-Eyed Striker {} is done with the berries, engaged {}", me->GetSpawnId(), me->IsEngaged() ? 1 : 0);
        if (me->IsEngaged())
            if (Unit* attacker = me->GetThreatManager().GetAnyTarget())
                SmartAI::AttackStart(attacker);
    }

    Phase _phase = Phase::Perched;
    uint32 _timer = 0;
};

// 613253, 613254, 613256, 613262 - Barrel of Apples (goober, lock 4281). The client's right-click casts Gather Apples
// 1239300 on it (CMSG_CAST_SPELL, 3 s cast; its open-lock effect hits the gameobject): that gathers the Barrel of
// Apples creature 245716 standing in it.
struct go_den_of_nalorakk_barrel_of_apples : public GameObjectAI
{
    go_den_of_nalorakk_barrel_of_apples(GameObject* go) : GameObjectAI(go) { }

    void SpellHit(WorldObject* caster, SpellInfo const* spellInfo) override
    {
        Player* player = caster->ToPlayer();
        if (!player || me->HasFlag(GO_FLAG_NOT_SELECTABLE))
            return;

        Creature* offering = me->FindNearestCreature(NPC_BARREL_OF_APPLES, 3.0f);
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} opens Barrel of Apples {} (spawn {}) with spell {}, offering creature {}",
            player->GetName(), me->GetEntry(), me->GetSpawnId(), spellInfo->Id, offering ? offering->GetSpawnId() : 0);

        me->SetFlag(GO_FLAG_NOT_SELECTABLE);
        if (offering && offering->IsAIEnabled())
            if (npc_den_of_nalorakk_offering* ai = dynamic_cast<npc_den_of_nalorakk_offering*>(offering->AI()))
                ai->Gather(player, me);
    }
};

namespace DenOfNalorakkNanea
{
enum
{
    SPELL_NANEA_LIGHTNING_BOLT      = 1290205, // 2.5 s, interruptible, a random player
    SPELL_NANEA_EARTHQUAKE          = 1296722, // 4 s, dummy on the enemies in 100 yd (spell_den_of_nalorakk_earthquake)
    SPELL_EARTHQUAKE_PATCH          = 1247366, // areatrigger 38933 (30 s) at the destination + Nature damage in 10 yd
    SPELL_EARTHQUAKE_AURA           = 1247367, // periodic Nature + screen effect while inside areatrigger 38933
    SPELL_NANEA_VOLATILE_TOTEM      = 1309925, // 3 s, dummy on self (spell_den_of_nalorakk_volatile_totem)
    SPELL_VOLATILE_TOTEM_SUMMON     = 1309924, // summon Volatile Totem 272074 at the destination, SummonProperties 5066
    SPELL_VOLATILE_FLAMES           = 1309931, // Fire damage to every enemy in range
    SPELL_GRAVELY_WOUNDED           = 1251027, // the trial lost: dummy aura
    SPELL_NANEA_HEAL                = 1264753, // heals 100% of her health

    EVENT_NANEA_RECOVER             = 1
};

constexpr uint32 EARTHQUAKE_TARGETS = 2;
constexpr float EARTHQUAKE_RANGE = 100.0f;      // 1296722 effect 0
constexpr uint8 SUMMON_GROUP_VOLATILE_TOTEMS = 0;
}

using namespace DenOfNalorakkNanea;

// 244889 - Loa Speaker Nanea. In the dream she only speaks (the instance plays her lines); beside the snow pyre (her
// spirit, spawn group on Sentinel of Winter DONE) she calls the party back; in Nalorakk's arena she is the trial.
// The trial (Mythic+ logs): Lightning Bolt from the pull and between her other casts (enemy_recast.h), Earthquake at 6 s then every
// 15.8 s (at two players, never the tank, in turns), Volatile Totem at 12 s then every 31 s; one that waits for a cast moves
// none of the later ones. The first Earthquake runs on past 10 s and a Lightning Bolt follows it, so the totems are cast at 12 to 14 s, six or seven
// steps after the Earthquake's begin, and the next Earthquake lands 7 s or more after their first Volatile Flames. At 1 health she is beaten, not killed: Gravely Wounded and a full
// Heal, and she stands down.
struct npc_den_of_nalorakk_loa_speaker_nanea : public ScriptedAI
{
    npc_den_of_nalorakk_loa_speaker_nanea(Creature* creature) : ScriptedAI(creature), summons(creature) { }

    bool IsArena() const { return me->GetPositionZ() < 0.0f; }

    void JustAppeared() override
    {
        if (me->GetExactDist2d(SnowPyre.GetPositionX(), SnowPyre.GetPositionY()) < 20.0f)
            StartDenOfNalorakkConversation(CONVERSATION_NANEA_SENTINEL, me, me->GetPosition(), { me });
    }

    void Reset() override
    {
        if (!IsArena())
            return;

        InstanceScript* instance = me->GetInstanceScript();
        bool fighting = instance && instance->GetData(DATA_NALORAKK_TRIAL) == TRIAL_NANEA_FIGHT;
        me->SetImmuneToPC(!fighting);
        if (fighting)
            me->SetFaction(FACTION_MONSTER);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_NANEA_START_TRIAL || !IsArena())
            return;

        me->SetFaction(FACTION_MONSTER);
        me->SetImmuneToPC(false);
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: Loa Speaker Nanea {} turns hostile (faction {}, immune to players {})",
            me->GetGUID().ToString(), me->GetFaction(), me->IsImmuneToPC() ? 1 : 0);
        if (Player* player = me->SelectNearestPlayer(60.0f))
            AttackStart(player);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        if (!IsArena() || _beaten)
            return;

        _events.Reset();
        _engagedAt = GameTime::GetGameTimeMS();
        _lastBeginMs = _engagedAt;
        _nextTryMs = _engagedAt;
        _earthquakeDueMs = _engagedAt + 6000;
        _totemDueMs = _engagedAt + 12000;
        _healths.clear();
        _falls = false;
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: Loa Speaker Nanea {} engaged, trial abilities scheduled", me->GetGUID().ToString());
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        _events.Reset();
        _earthquakeTargets.clear();
        summons.DespawnAll();
        ScriptedAI::EnterEvadeMode(why);
    }

    /// Whether the Earthquake cast that runs lands on \a guid.
    bool IsEarthquakeTarget(ObjectGuid guid) const { return std::ranges::find(_earthquakeTargets, guid) != _earthquakeTargets.end(); }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
        if (me->IsEngaged())
            DoZoneInCombat(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override { summons.Despawn(summon); }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (!IsArena() || damage < me->GetHealth())
            return;

        damage = me->GetHealth() > 1 ? me->GetHealth() - 1 : 0;
        if (_beaten)
            return;

        _beaten = true;
        _events.Reset();
        me->InterruptNonMeleeSpells(true);
        DoCastSelf(SPELL_GRAVELY_WOUNDED, true);
        DoCastSelf(SPELL_NANEA_HEAL, true);
        me->SetImmuneToPC(true);
        // Friendly before the combat ends: the blow that beats her still runs its course and would start it again.
        me->SetFaction(FACTION_FRIENDLY);
        me->CombatStop(true);
        me->GetThreatManager().ClearAllThreat();
        summons.DespawnAll();
        // She is beaten, not killed, and counts as Enemy Forces (criteria 117123).
        if (InstanceMap* map = me->GetMap()->ToInstanceMap())
            if (InstanceScenario* scenario = map->GetInstanceScenario())
                scenario->UpdateCriteria(CriteriaType::KillCreature, me->GetEntry(), 1, 0, me, me->SelectNearestPlayer(100.0f));
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: Loa Speaker Nanea {} beaten: Gravely Wounded {} Heal {}, health {}%",
            me->GetGUID().ToString(), me->HasAura(SPELL_GRAVELY_WOUNDED) ? 1 : 0, uint32(SPELL_NANEA_HEAL), uint32(me->GetHealthPct()));
        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SetData(DATA_NALORAKK_TRIAL, TRIAL_PASSED);
        _events.ScheduleEvent(EVENT_NANEA_RECOVER, 10500ms);
    }

    uint32 GetData(uint32 id) const override
    {
        if (!_engagedAt || _beaten || !me->IsEngaged())
            return 0;
        if (id == DATA_NANEA_BEATEN_IN_MS)
            return _falls ? std::clamp<uint32>(BeatenInMs(), 1, FALLS_MS) : 0;
        if (id != DATA_NANEA_TOTEMS_IN_MS)
            return 0;
        if (Spell const* const spell = me->GetCurrentSpell(CURRENT_GENERIC_SPELL); spell && spell->GetSpellInfo()->Id == SPELL_NANEA_VOLATILE_TOTEM)
            return uint32(std::max(spell->GetTimer(), 1));
        SpellInfo const* const totem = sSpellMgr->GetSpellInfo(SPELL_NANEA_VOLATILE_TOTEM, me->GetMap()->GetDifficultyID());
        return uint32(std::max<int32>(int32(_totemDueMs - GameTime::GetGameTimeMS()), 1)) + (totem ? totem->CalcCastTime() : 0);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        if (_beaten)
        {
            if (_events.ExecuteEvent() == EVENT_NANEA_RECOVER)
                me->RemoveAurasDueToSpell(SPELL_GRAVELY_WOUNDED);
            return;
        }

        if (!UpdateVictim())
            return;

        uint32 const now = GameTime::GetGameTimeMS();
        if (_healths.empty() || now - _healths.back().first >= HEALTH_SAMPLE_MS)
        {
            _healths.emplace_back(now, me->GetHealth());
            while (now - _healths.front().first > HEALTH_WINDOW_MS)
                _healths.pop_front();
            _falls = _falls || BeatenInMs() <= FALLS_MS;
        }
        bool const looks = now >= _nextTryMs;
        if (looks)
            _nextTryMs = DenOfNalorakkRecast::NextTry(_lastBeginMs, now);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (looks && BeginNextCast(now))
        {
            _lastBeginMs = now;
            _nextTryMs = DenOfNalorakkRecast::NextTry(now, now);
            return;
        }

        DoMeleeAttackIfReady();
    }

    // Whether a cast begins: the Earthquake or the totem that is due, else a Lightning Bolt, which a school lockout refuses.
    bool BeginNextCast(uint32 now)
    {
        if (now >= _earthquakeDueMs)
        {
            if (CastEarthquake() != SPELL_CAST_OK)
                return false;
            _earthquakeDueMs += 15800;
            return true;
        }
        if (now >= _totemDueMs)
        {
            SpellCastResult const result = DoCastSelf(SPELL_NANEA_VOLATILE_TOTEM);
            LogCast(SPELL_NANEA_VOLATILE_TOTEM, result);
            if (result != SPELL_CAST_OK)
                return false;
            _totemDueMs += 31000;
            return true;
        }
        Unit* const target = SelectTarget(SelectTargetMethod::Random, 0, 45.0f, true);
        if (!target)
            return false;
        SpellCastResult const result = DoCast(target, SPELL_NANEA_LIGHTNING_BOLT);
        LogCast(SPELL_NANEA_LIGHTNING_BOLT, result);
        return result == SPELL_CAST_OK;
    }

    // The two players it lands on are marked while she casts: they carry it away from the others.
    SpellCastResult CastEarthquake()
    {
        SpellCastResult const result = DoCastSelf(SPELL_NANEA_EARTHQUAKE);
        LogCast(SPELL_NANEA_EARTHQUAKE, result);
        if (result != SPELL_CAST_OK)
            return result;

        std::vector<DenOfNalorakkEarthquake::Candidate> candidates;
        for (MapReference const& reference : me->GetMap()->GetPlayers())
        {
            Player* const player = reference.GetSource();
            if (!player || !player->IsAlive() || player->IsGameMaster() || !me->IsWithinDist(player, EARTHQUAKE_RANGE))
                continue;
            ChrSpecializationEntry const* const spec = player->GetPrimarySpecializationEntry();
            candidates.push_back({ .Guid = player->GetGUID(), .Tank = spec && spec->GetRole() == ChrSpecializationRole::Tank,
                .Last = IsEarthquakeTarget(player->GetGUID()) });
        }
        Trinity::Containers::RandomShuffle(candidates);
        _earthquakeTargets = DenOfNalorakkEarthquake::Choose(std::move(candidates), EARTHQUAKE_TARGETS);
        if (Spell const* const spell = me->GetCurrentSpell(CURRENT_GENERIC_SPELL))
            BotHazard::NoteCastMembers(me, SPELL_NANEA_EARTHQUAKE, _earthquakeTargets, uint32(std::max(spell->GetTimer(), 0)));
        return result;
    }

    void LogCast(uint32 spellId, SpellCastResult result) const
    {
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: Loa Speaker Nanea {} begins {} at {} ms into the trial, result {}", me->GetGUID().ToString(),
            spellId, (GameTime::GetGameTimeMS() - _engagedAt), uint32(result));
    }

private:
    // Her health is read this often and over this long. Her defeat is near once she has this long at the damage she takes; it stays near when that
    // falls off.
    static constexpr uint32 HEALTH_SAMPLE_MS = 500;
    static constexpr uint32 HEALTH_WINDOW_MS = 5000;
    static constexpr uint32 FALLS_MS = 5000;

    /// The milliseconds to her defeat at the damage of the last HEALTH_WINDOW_MS; the most there are while that is not known.
    uint32 BeatenInMs() const
    {
        uint32 const overMs = _healths.empty() ? 0 : _healths.back().first - _healths.front().first;
        if (overMs + 2 * HEALTH_SAMPLE_MS < HEALTH_WINDOW_MS || _healths.back().second >= _healths.front().second)
            return std::numeric_limits<uint32>::max();
        return uint32(std::min(double(me->GetHealth()) * overMs / double(_healths.front().second - _healths.back().second), 1.0e9));
    }

    EventMap _events;
    SummonList summons;
    std::deque<std::pair<uint32, uint64>> _healths;     // game time ms, her health then
    bool _falls = false;
    GuidVector _earthquakeTargets;      // of the last Earthquake begun
    uint32 _engagedAt = 0;
    uint32 _lastBeginMs = 0;
    uint32 _nextTryMs = 0;
    uint32 _earthquakeDueMs = 0;
    uint32 _totemDueMs = 0;
    bool _beaten = false;
};

// 1296722 - Earthquake (Loa Speaker Nanea): the two players she picked as the cast began each get an Earthquake patch (1247366)
// under them, where they stand when it ends.
class spell_den_of_nalorakk_earthquake : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EARTHQUAKE_PATCH });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Creature* const nanea = GetCaster()->ToCreature();
        npc_den_of_nalorakk_loa_speaker_nanea const* const ai = nanea ? dynamic_cast<npc_den_of_nalorakk_loa_speaker_nanea const*>(nanea->AI()) : nullptr;
        targets.remove_if([ai](WorldObject const* target) { return !ai || !ai->IsEarthquakeTarget(target->GetGUID()); });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        caster->CastSpell(target->GetPosition(), SPELL_EARTHQUAKE_PATCH, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCastId(GetSpell()->m_castId));
        TC_LOG_DEBUG("scripts", "Den of Nalorakk: Earthquake patch under {} at {:.1f} {:.1f} {:.1f}", target->GetName(), target->GetPositionX(),
            target->GetPositionY(), target->GetPositionZ());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_den_of_nalorakk_earthquake::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_den_of_nalorakk_earthquake::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// areatrigger 38933 (Earthquake 1247366, 30 s): the players inside have Earthquake 1247367 from Nanea, from 1.5 s after the landing on:
// a player it lands on takes its first tick 2.5 s after the landing.
struct at_den_of_nalorakk_earthquake : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        BotHazard::NoteGroundTicks(at, SPELL_EARTHQUAKE_AURA, _armsInMs);
    }

    void OnUpdate(uint32 diff) override
    {
        if (!_armsInMs)
            return;

        _armsInMs -= std::min(diff, _armsInMs);
        if (_armsInMs)
            return;

        GuidUnorderedSet const inside = at->GetInsideUnits();
        for (ObjectGuid const& guid : inside)
            if (Unit* unit = ObjectAccessor::GetUnit(*at, guid))
                Shake(unit);
    }

    void OnUnitEnter(Unit* unit) override
    {
        if (!_armsInMs)
            Shake(unit);
    }

    void OnUnitExit(Unit* unit, AreaTriggerExitReason /*reason*/) override
    {
        unit->RemoveOwnedAura(SPELL_EARTHQUAKE_AURA, at->GetCasterGuid());
    }

private:
    void Shake(Unit* unit)
    {
        if (Unit* caster = at->GetCaster(); caster && unit->IsPlayer())
            caster->CastSpell(unit, SPELL_EARTHQUAKE_AURA, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    uint32 _armsInMs = 1500;
};

// 1309925 - Volatile Totem (Loa Speaker Nanea): three Volatile Totems 272074 (1309924) on places of her summon group (volatile_totem_spots.h).
class spell_den_of_nalorakk_volatile_totem : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_VOLATILE_TOTEM_SUMMON });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        std::vector<DenOfNalorakkVolatileTotem::Spot> spots;
        if (std::vector<TempSummonData> const* group = sObjectMgr->GetSummonGroup(caster->GetEntry(), SUMMONER_TYPE_CREATURE, SUMMON_GROUP_VOLATILE_TOTEMS))
            for (TempSummonData const& totem : *group)
                spots.push_back({ totem.pos.GetPositionX(), totem.pos.GetPositionY(), totem.pos.GetPositionZ() });
        if (spots.empty())
            TC_LOG_ERROR("scripts.nalorakk", "Den of Nalorakk: creature {} has no summon group {}: no Volatile Totem is summoned", caster->GetEntry(), SUMMON_GROUP_VOLATILE_TOTEMS);
        // The height is the place's own: she may cast from the floor below the arena.
        for (DenOfNalorakkVolatileTotem::Spot const& spot : DenOfNalorakkVolatileTotem::Choose(spots, { caster->GetPositionX(), caster->GetPositionY() },
            VOLATILE_TOTEMS_PER_CAST, [] { return rand_norm(); }))
            caster->CastSpell(Position(spot.X, spot.Y, spot.Z), SPELL_VOLATILE_TOTEM_SUMMON,
                CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCastId(GetSpell()->m_castId));
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_den_of_nalorakk_volatile_totem::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1309932 - Volatile Flames (the totem's periodic aura): each tick sends Volatile Flames 1309931 at every enemy.
class spell_den_of_nalorakk_volatile_flames : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_VOLATILE_FLAMES });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        GetTarget()->CastSpell(nullptr, SPELL_VOLATILE_FLAMES, CastSpellExtraArgs(aurEff));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_den_of_nalorakk_volatile_flames::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 272074 - Volatile Totem: rooted, it burns the party with Volatile Flames until it is destroyed.
struct npc_den_of_nalorakk_volatile_totem : public ScriptedAI
{
    npc_den_of_nalorakk_volatile_totem(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        me->SetControlled(true, UNIT_STATE_ROOT);
        SpellCastResult const result = DoCastSelf(SPELL_VOLATILE_FLAMES_PERIODIC, true);
        if (Creature* nanea = Object::ToCreature(summoner); nanea && nanea->IsEngaged())
            DoZoneInCombat();
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: Volatile Totem {} summoned at {:.1f} {:.1f} {:.1f} (faction {}, Volatile Flames {} result {}, health {})",
            me->GetGUID().ToString(), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetFaction(),
            me->HasAura(SPELL_VOLATILE_FLAMES_PERIODIC) ? 1 : 0, uint32(result), me->GetMaxHealth());
    }

    void JustDied(Unit* killer) override
    {
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: Volatile Totem {} destroyed by {}", me->GetGUID().ToString(),
            killer ? killer->GetName() : std::string("unknown"));
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 245821 - Food Offering: the six urns before The Hoardmonger (a manual spawn group the instance spawns with the first
// offering). The urn waits with the Food Offering aura (the yellow look); the spellclick casts Placing Offering 1239490 (2 s) and
// the cast's completion (spell_den_of_nalorakk_placing_offering) fills it: the waiting look and the spellclick go, and the
// instance sends an Avatar of Starvation to eat from it.
struct npc_den_of_nalorakk_food_offering : public ScriptedAI
{
    npc_den_of_nalorakk_food_offering(Creature* creature) : ScriptedAI(creature) { }

    void OnSpellClick(Unit* clicker, bool spellClickHandled) override
    {
        // The cast's explicit unit target is dropped (its targets are destinations), so the urn remembers who clicked it:
        // the cast's end finds the urn through the caster (spell_den_of_nalorakk_placing_offering).
        _clickers.insert(clicker->GetGUID());
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} spellclicks urn {} (spawn {}), cast handled {}", clicker->GetName(),
            me->GetGUID().ToString(), me->GetSpawnId(), spellClickHandled ? 1 : 0);
    }

    bool HasClicker(ObjectGuid guid) const { return _clickers.contains(guid); }

    void Place(Player* player)
    {
        InstanceScript* instance = me->GetInstanceScript();
        if (!me->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) || (instance && !instance->GetData(DATA_OFFERINGS_HELD)))
            return;

        me->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        me->RemoveAurasDueToSpell(SPELL_FOOD_OFFERING_WAITING);
        _clickers.clear();
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} places an offering in urn {} (spawn {})", player->GetName(), me->GetGUID().ToString(), me->GetSpawnId());
        if (instance)
            instance->SetGuidData(DATA_URN_PLACED, me->GetGUID());
    }

    void UpdateAI(uint32 /*diff*/) override { }

private:
    GuidSet _clickers;
};

// 1239490 - Placing Offering: the cast ends on the urn the player clicked. It is refused while the party holds no offering.
class spell_den_of_nalorakk_placing_offering : public SpellScript
{
    SpellCastResult CheckOffering()
    {
        InstanceScript const* const instance = GetCaster()->GetInstanceScript();
        return !instance || instance->GetData(DATA_OFFERINGS_HELD) ? SPELL_CAST_OK : SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW;
    }

    void HandleBeforeCast()
    {
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} starts Placing Offering ({} ms)", GetCaster()->GetName(), GetSpell()->GetCastTime());
    }

    void HandleAfterCast()
    {
        Player* player = GetCaster()->ToPlayer();
        if (!player)
            return;

        // The nearest urn this player clicked.
        std::list<Creature*> urns;
        player->GetCreatureListWithEntryInGrid(urns, NPC_FOOD_OFFERING, 12.0f);
        urns.sort([player](Creature const* a, Creature const* b) { return player->GetExactDist(a) < player->GetExactDist(b); });
        for (Creature* urn : urns)
            if (urn->IsAIEnabled())
                if (npc_den_of_nalorakk_food_offering* ai = dynamic_cast<npc_den_of_nalorakk_food_offering*>(urn->AI()))
                    if (ai->HasClicker(player->GetGUID()) && urn->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
                    {
                        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} finished Placing Offering on {}", player->GetName(), urn->GetGUID().ToString());
                        ai->Place(player);
                        return;
                    }

        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} finished Placing Offering with no clicked urn near", player->GetName());
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_den_of_nalorakk_placing_offering::CheckOffering);
        BeforeCast += SpellCastFn(spell_den_of_nalorakk_placing_offering::HandleBeforeCast);
        AfterCast += SpellCastFn(spell_den_of_nalorakk_placing_offering::HandleAfterCast);
    }
};

// 1246860 - Bestial Wrath: both dummy effects (the caster, then the Loyal Saberfang in 30 yd) apply Bestial Wrath 1246865
// with the Bonded Beasttamer as caster.
class spell_den_of_nalorakk_bestial_wrath : public SpellScript
{
    static constexpr uint32 SPELL_BESTIAL_WRATH_AURA = 1246865;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BESTIAL_WRATH_AURA });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target)
            return;

        caster->CastSpell(target, SPELL_BESTIAL_WRATH_AURA, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCastId(GetSpell()->m_castId));
        TC_LOG_DEBUG("scripts", "Den of Nalorakk: Bestial Wrath hit entry {} {}, aura {} from {} present: {}", target->GetEntry(),
            target->GetGUID().ToString(), SPELL_BESTIAL_WRATH_AURA, caster->GetGUID().ToString(), target->HasAura(SPELL_BESTIAL_WRATH_AURA, caster->GetGUID()));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_den_of_nalorakk_bestial_wrath::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnEffectHitTarget += SpellEffectFn(spell_den_of_nalorakk_bestial_wrath::HandleHit, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// Den of Nalorakk dream stretch trash (Avatar of Determination 241869, Glacial Revenant 241876, The Winter Squall 250478,
// Grizzled Warbringer 245146): the parts of their SmartAI spells that the spell data leaves to a script.
namespace DenOfNalorakkStretchTrash
{
enum
{
    SPELL_GLACIAL_TOMB_AURA         = 1241464, // periodic Frost, linked summon 1241468 (Glacial Tomb 246591), root
    SPELL_GLACIAL_TOMB_SUMMON       = 1241468, // summon Glacial Tomb 246591, SummonProperties 64
    SPELL_PULVERIZE                 = 1240280, // 12 yd around the Avatar, 4 s cast, spell category 1152 with Glacial Tomb 1241463
    NPC_GLACIAL_TOMB                = 246591,
    SPELL_CRYO_SURGE_DAMAGE         = 1239871, // UNIT_DEST_AREA_ENEMY, 4 yd
    SPELL_SNOWDRIFT_SLOW            = 1266193, // 40% slow, immune to forced movement
    SPELL_HARSH_WINTER_CLOUD        = 1309951, // interfere enemy/all targeting: no targeting into or out of the cloud
    SPELL_POISON_SPEAR_MISSILE      = 1247028, // TRIGGER_MISSILE (0.5 s delay, SPELL_ATTR9_MISSILE_SPEED_IS_DELAY_IN_SEC) -> 1247030
    SPELL_POISON_SPEAR_DAMAGE       = 1247030, // UNIT_DEST_AREA_ENEMY, 4 yd
    NPC_GRIZZLED_WARBRINGER_RIDER   = 245148,
    NPC_GLACIAL_REVENANT            = 241876,
    STORED_CRYO_SURGE_VICTIM        = 1239860, // the Revenant's SmartScript stored-target list (its previous victim) and counter (that cast's game time, ms)
};
}

using namespace DenOfNalorakkStretchTrash;

// 1241463 - Glacial Tomb (Avatar of Determination): the dummy hit on each player in 60 yd encases them in Glacial Tomb
// 1241464, cast by the Avatar.
// The Avatar begins Pulverize 3.66 to 4.07 s after Glacial Tomb has landed in every logged pair; the category recovery the two
// spells share is 3 s and would let it begin earlier, before the players are broken out.
class spell_den_of_nalorakk_glacial_tomb : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_GLACIAL_TOMB_AURA, SPELL_PULVERIZE });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!target || !target->IsPlayer())
            return;

        caster->CastSpell(target, SPELL_GLACIAL_TOMB_AURA, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCastId(GetSpell()->m_castId));
        TC_LOG_DEBUG("scripts", "Den of Nalorakk: Glacial Tomb {} hit {}, aura {} present: {}", caster->GetGUID().ToString(), target->GetName(),
            uint32(SPELL_GLACIAL_TOMB_AURA), target->HasAura(SPELL_GLACIAL_TOMB_AURA, caster->GetGUID()));
    }

    void DelayPulverize() const
    {
        GetCaster()->GetSpellHistory()->AddCooldown(SPELL_PULVERIZE, 0, randtime(3660ms, 4070ms));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_den_of_nalorakk_glacial_tomb::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_den_of_nalorakk_glacial_tomb::DelayPulverize);
    }
};

// 1240280 - Pulverize (Avatar of Determination): it strikes a player whose centre lies in its 12 yd. The area search adds the player's
// combat reach to the radius; in the logs players stand 12.8 to 13.5 yd from the Avatar as it lands and take nothing.
class spell_den_of_nalorakk_pulverize : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets) const
    {
        WorldLocation const* dest = GetExplTargetDest();
        Position const& centre = dest ? static_cast<Position const&>(*dest) : *GetCaster();
        float const radius = GetEffectInfo(EFFECT_0).CalcRadius(GetCaster(), SpellTargetIndex::TargetB).Max;
        std::erase_if(targets, [&](WorldObject const* target) { return target->IsPlayer() && target->GetExactDist2d(&centre) > radius; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_den_of_nalorakk_pulverize::FilterTargets, EFFECT_ALL, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 1241464 - Glacial Tomb (aura on the player): the linked summon (effect 1) casts 1241468 from the player, which summons
// the player's Glacial Tomb 246591; the tomb's death ends the aura. The default linked summon casts with TRIGGERED_FULL_MASK,
// which still checks the caster's aura state: a player under SPELL_AURA_DISABLE_CASTING_EXCEPT_ABILITIES (a Protection
// Warrior channelling Demolish 436358) has the summon refused with SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW (Spell::CheckCast)
// and stays rooted with no tomb to break. The tomb is the encounter's, not the player's cast, so the script casts it
// ignoring the caster's aura state too. The aura also ends on a periodic tick when the player has no living tomb of its
// own, since nothing else would free the player.
class spell_den_of_nalorakk_glacial_tomb_aura : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_GLACIAL_TOMB_SUMMON });
    }

    static Creature* FindTomb(Unit* target)
    {
        std::list<Creature*> tombs;
        target->GetCreatureListWithEntryInGrid(tombs, NPC_GLACIAL_TOMB, 30.0f);
        for (Creature* tomb : tombs)
            if (tomb->IsAlive())
                if (TempSummon const* summon = tomb->ToTempSummon(); summon && summon->GetSummonerGUID() == target->GetGUID())
                    return tomb;
        return nullptr;
    }

    void HandleLinkedSummon(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
    {
        PreventDefaultAction();
        Unit* target = GetTarget();
        // The application comes back after an immunity (Anti-Magic Shell) that took it off the player: the tomb still stands.
        if (FindTomb(target))
            return;
        SpellCastResult const result = target->CastSpell(target, SPELL_GLACIAL_TOMB_SUMMON,
            CastSpellExtraArgs(aurEff).SetTriggerFlags(TriggerCastFlags(TRIGGERED_FULL_MASK | TRIGGERED_IGNORE_CASTER_AURASTATE))
                .SetCastDifficulty(GetAura()->GetCastDifficulty()));
        Creature const* tomb = FindTomb(target);
        TC_LOG_DEBUG("scripts", "Den of Nalorakk: Glacial Tomb summon {} from {} at {:.1f} {:.1f} {:.1f}: cast result {}, tomb {} (casting {}, rooted {}, stunned {}, form {}, casting disabled {})",
            uint32(SPELL_GLACIAL_TOMB_SUMMON), target->GetName(), target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(),
            uint32(result), tomb ? tomb->GetGUID().ToString() : std::string("none"), target->HasUnitState(UNIT_STATE_CASTING),
            target->HasUnitState(UNIT_STATE_ROOT), target->HasUnitState(UNIT_STATE_STUNNED), uint32(target->GetShapeshiftForm()),
            target->HasAuraType(SPELL_AURA_DISABLE_CASTING_EXCEPT_ABILITIES));
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* target = GetTarget();
        if (FindTomb(target))
            return;

        PreventDefaultAction();
        TC_LOG_DEBUG("scripts", "Den of Nalorakk: Glacial Tomb {} on {} has no living tomb at tick {}, aura removed",
            uint32(SPELL_GLACIAL_TOMB_AURA), target->GetName(), aurEff->GetTickNumber());
        Remove();
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_den_of_nalorakk_glacial_tomb_aura::HandleLinkedSummon, EFFECT_1, SPELL_AURA_LINKED_SUMMON, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_den_of_nalorakk_glacial_tomb_aura::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE);
    }
};

// 246591 - Glacial Tomb: summoned on the encased player by the linked summon of 1241464 (SummonProperties 64, no
// faction, so its template faction applies). It stands still and does not fight; destroying it frees its player.
struct npc_den_of_nalorakk_glacial_tomb : public ScriptedAI
{
    npc_den_of_nalorakk_glacial_tomb(Creature* creature) : ScriptedAI(creature) { }

    void InitializeAI() override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetControlled(true, UNIT_STATE_ROOT);
    }

    // The trapped player summons the tomb (the aura's linked summon), so TempSummon::InitStats scales it with the
    // player's content tuning (none): the tomb takes the dungeon's tuning from the map difficulty instead.
    // Creature::UpdateLevelDependantStats keeps Challenger's Might on the new base health.
    void IsSummonedBy(WorldObject* summoner) override
    {
        uint64 const maxHealthBefore = me->GetMaxHealth();
        if (summoner && summoner->IsPlayer())
            me->SelectLevel();
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: Glacial Tomb {} summoned on {} (faction {}): content tuning {} level {}, max health {} -> {}",
            me->GetGUID().ToString(), summoner ? summoner->GetName() : std::string("nobody"), me->GetFaction(),
            int32(me->m_unitData->ContentTuningID), me->GetLevel(), maxHealthBefore, me->GetMaxHealth());
    }

    void JustDied(Unit* killer) override
    {
        TempSummon* summon = me->ToTempSummon();
        Unit* player = summon ? summon->GetSummonerUnit() : nullptr;
        if (!player)
            return;

        // An immunity (Anti-Magic Shell) takes the aura's application off the player and leaves the aura on it: it applies again when the immunity
        // ends, so the aura itself goes with the tomb.
        player->RemoveOwnedAura(SPELL_GLACIAL_TOMB_AURA);
        TC_LOG_DEBUG("scripts", "Den of Nalorakk: Glacial Tomb {} destroyed by {}, {} freed: aura {} present {}, rooted {}", me->GetGUID().ToString(),
            killer ? killer->GetName() : std::string("unknown"), player->GetName(), uint32(SPELL_GLACIAL_TOMB_AURA),
            player->HasAura(SPELL_GLACIAL_TOMB_AURA), player->HasAuraType(SPELL_AURA_MOD_ROOT));
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 1239860 - Cryo Surge (Glacial Revenant): each tick of the periodic dummy on the player sends Cryo Surge 1239871 from
// the Revenant, centred on that player. 1239871 is UNIT_DEST_AREA_ENEMY: Spell::SelectImplicitAreaTargets centres it on
// the cast's destination and picks enemies of the caster, so the Revenant casts it at the player's position.
class spell_den_of_nalorakk_cryo_surge : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CRYO_SURGE_DAMAGE });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        Unit* caster = GetCaster();
        if (!caster || !caster->IsAlive())
            return;

        Unit* target = GetTarget();
        caster->CastSpell(target->GetPosition(), SPELL_CRYO_SURGE_DAMAGE, CastSpellExtraArgs(aurEff));
        TC_LOG_DEBUG("scripts", "Den of Nalorakk: Cryo Surge tick {} on {} from {}", aurEff->GetTickNumber(), target->GetName(), caster->GetGUID().ToString());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_den_of_nalorakk_cryo_surge::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 1239860 - Cryo Surge (the cast): a random player other than the Revenant's victim, alive, in range and sight, by the weights
// of cryo_surge_target.h. With no such player the SmartAI pick stands. The pick is logged at DEBUG on scripts.nalorakk.
class spell_den_of_nalorakk_cryo_surge_pick : public SpellScript
{
    void OnPrecast() override
    {
        Creature* const revenant = GetCaster()->ToCreature();
        SmartAI* const smart = revenant ? dynamic_cast<SmartAI*>(revenant->AI()) : nullptr;
        if (!smart)
            return;

        uint32 const now = GameTime::GetGameTimeMS();
        ObjectGuid previous;
        std::unordered_map<ObjectGuid, uint32> sinceOtherMs;
        std::list<Creature*> revenants;
        revenant->GetCreatureListWithEntryInGrid(revenants, NPC_GLACIAL_REVENANT, 150.0f);
        for (Creature* const one : revenants)
        {
            SmartAI* const ai = dynamic_cast<SmartAI*>(one->AI());
            ObjectVector const* const stored = ai ? ai->GetScript()->GetStoredTargetVector(STORED_CRYO_SURGE_VICTIM, *one) : nullptr;
            if (!stored || stored->empty())
                continue;
            ObjectGuid const victim = stored->front()->GetGUID();
            if (one == revenant)
            {
                previous = victim;
                continue;
            }
            uint32 const sinceMs = now - ai->GetScript()->GetCounterValue(STORED_CRYO_SURGE_VICTIM);
            auto const [known, added] = sinceOtherMs.try_emplace(victim, sinceMs);
            if (!added)
                known->second = std::min(known->second, sinceMs);
        }

        std::vector<Player*> candidates;
        std::vector<double> weights;
        for (MapReference const& ref : revenant->GetMap()->GetPlayers())
        {
            Player* const player = ref.GetSource();
            if (!player || player == revenant->GetVictim() || !player->IsAlive() || !revenant->IsValidAttackTarget(player)
                || !revenant->IsWithinCombatRange(player, GetSpellInfo()->GetMaxRange(false)) || !revenant->IsWithinLOSInMap(player))
                continue;
            auto const other = sinceOtherMs.find(player->GetGUID());
            candidates.push_back(player);
            weights.push_back(CryoSurgeTarget::Weight(player->GetGUID() == previous, other != sinceOtherMs.end() ? std::optional<uint32>(other->second) : std::nullopt));
        }

        Spell* const spell = GetSpell();
        if (!candidates.empty())
            spell->m_targets.SetUnitTarget(*Trinity::Containers::SelectRandomWeightedContainerElement(candidates, weights));
        Unit* const picked = spell->m_targets.GetUnitTarget();
        if (!picked)
            return;
        smart->GetScript()->StoreTargetList({ picked }, STORED_CRYO_SURGE_VICTIM);
        smart->GetScript()->StoreCounter(STORED_CRYO_SURGE_VICTIM, now, 1);
        TC_LOG_DEBUG("scripts.nalorakk", "[{}] i{} Glacial Revenant {}: Cryo Surge at {} ({} candidates, {} picked lately)", now, revenant->GetInstanceId(),
            revenant->GetGUID().ToString(), picked->GetName(), candidates.size(), sinceOtherMs.size());
    }

    void Register() override { }
};

// 1239871 - Cryo Surge (the burst round the bearer)
class spell_den_of_nalorakk_cryo_surge_burst : public SpellScript
{
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // The area search adds each member's combat reach to the radius.
        if (WorldLocation const* const dest = GetExplTargetDest())
            targets.remove_if([dest](WorldObject const* target) { return !CryoSurgeTarget::Strikes(target->GetExactDist2d(*dest)); });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_den_of_nalorakk_cryo_surge_burst::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 1266178 - Snowdrift (Glacial Revenant's death): TARGET_DEST_DEST_GROUND takes the ground height under the caster,
// searched down from 0.5 yd above it. A Revenant standing a little under the grid height (its spawn point is 0.7 yd under
// it) finds no ground, the destination gets INVALID_HEIGHT and AreaTrigger::Create refuses it ("Invalid coordinates").
// Search again from above the caster, else keep the caster's height.
class spell_den_of_nalorakk_snowdrift : public SpellScript
{
    void FixGround(SpellDestination& dest)
    {
        if (Trinity::IsValidMapCoord(dest._position.GetPositionZ()))
            return;

        Unit* caster = GetCaster();
        float z = caster->GetMapHeight(dest._position.GetPositionX(), dest._position.GetPositionY(), caster->GetPositionZ() + 5.0f);
        if (!Trinity::IsValidMapCoord(z))
            z = caster->GetPositionZ();
        dest._position.m_positionZ = z;
        TC_LOG_DEBUG("scripts", "Den of Nalorakk: Snowdrift from {} at z {:.2f}: no ground under the caster, destination z {:.2f}", caster->GetGUID().ToString(),
            caster->GetPositionZ(), z);
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_den_of_nalorakk_snowdrift::FixGround, EFFECT_0, TARGET_DEST_DEST_GROUND);
    }
};

// areatrigger 40505 (created by Snowdrift 1266178, the Glacial Revenant's death): slows the players inside (1266193).
struct at_den_of_nalorakk_snowdrift : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        TC_LOG_DEBUG("scripts", "Den of Nalorakk: Snowdrift (areatrigger 40505) created at {:.1f} {:.1f} {:.1f}, duration {} ms", at->GetPositionX(),
            at->GetPositionY(), at->GetPositionZ(), at->GetDuration());
    }

    void OnUnitEnter(Unit* unit) override
    {
        if (!unit->IsPlayer())
            return;

        unit->CastSpell(unit, SPELL_SNOWDRIFT_SLOW, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        TC_LOG_DEBUG("scripts", "Den of Nalorakk: Snowdrift 40505: {} entered, aura {} present {}", unit->GetName(), uint32(SPELL_SNOWDRIFT_SLOW),
            unit->HasAura(SPELL_SNOWDRIFT_SLOW));
    }

    void OnUnitExit(Unit* unit, AreaTriggerExitReason /*reason*/) override
    {
        if (!unit->IsPlayer())
            return;

        unit->RemoveOwnedAura(SPELL_SNOWDRIFT_SLOW);
        TC_LOG_DEBUG("scripts", "Den of Nalorakk: Snowdrift 40505: {} left, aura {} present {}", unit->GetName(), uint32(SPELL_SNOWDRIFT_SLOW),
            unit->HasAura(SPELL_SNOWDRIFT_SLOW));
    }
};

// areatrigger 44242 (Harsh Winter 1309947, SPELL_AURA_AREA_TRIGGER on The Winter Squall, attached to it, 10 yd): every unit
// inside, the Squall included, gets Harsh Winter 1309951 from the Squall (INTERFERE_ENEMY_TARGETING / INTERFERE_ALL_TARGETING:
// Spell::CheckCast refuses a non-melee spell between a unit with that aura and one without it, SPELL_FAILED_VISION_OBSCURED),
// and the players inside take Harsh Winter 1309964. The Squall is its own areatrigger's target: AreaTrigger::SearchUnits
// takes every unit in range and UpdateTargetList drops the caster only under NotTriggeredbyCaster. The Squall's death removes
// the areatrigger, and leaving it removes both auras from their owner: under an immunity (Anti-Magic Shell) an aura is owned
// but not applied, RemoveAurasDueToSpell finds only applied ones, and the damage would return when the immunity ends.
struct at_den_of_nalorakk_harsh_winter : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        TC_LOG_DEBUG("scripts", "Den of Nalorakk: Harsh Winter (areatrigger 44242) created on {}", at->GetCasterGuid().ToString());
    }

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (!caster)
            return;

        caster->CastSpell(unit, SPELL_HARSH_WINTER_CLOUD, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        TC_LOG_DEBUG("scripts", "Den of Nalorakk: Harsh Winter 44242: {} (entry {}) entered, aura {} present {}", unit->GetName(), unit->GetEntry(),
            uint32(SPELL_HARSH_WINTER_CLOUD), unit->HasAura(SPELL_HARSH_WINTER_CLOUD, caster->GetGUID()));

        if (!unit->IsPlayer())
            return;

        caster->CastSpell(unit, SPELL_HARSH_WINTER_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        TC_LOG_DEBUG("scripts", "Den of Nalorakk: Harsh Winter 44242: {} entered, aura {} present {}", unit->GetName(), uint32(SPELL_HARSH_WINTER_DAMAGE),
            unit->HasAura(SPELL_HARSH_WINTER_DAMAGE, caster->GetGUID()));
    }

    void OnUnitExit(Unit* unit, AreaTriggerExitReason /*reason*/) override
    {
        unit->RemoveOwnedAura(SPELL_HARSH_WINTER_CLOUD, at->GetCasterGuid());
        TC_LOG_DEBUG("scripts", "Den of Nalorakk: Harsh Winter 44242: {} (entry {}) left, aura {} present {}", unit->GetName(), unit->GetEntry(),
            uint32(SPELL_HARSH_WINTER_CLOUD), unit->HasAura(SPELL_HARSH_WINTER_CLOUD, at->GetCasterGuid()));

        if (!unit->IsPlayer())
            return;

        unit->RemoveOwnedAura(SPELL_HARSH_WINTER_DAMAGE, at->GetCasterGuid());
        TC_LOG_DEBUG("scripts", "Den of Nalorakk: Harsh Winter 44242: {} left, aura {} present {}", unit->GetName(), uint32(SPELL_HARSH_WINTER_DAMAGE),
            unit->HasAura(SPELL_HARSH_WINTER_DAMAGE));
    }
};

// 1246986 - Poison Spear Volley (Grizzled Warbringer vehicle 245146, 2 s cast): the rider 245148 throws one spear
// (missile 1247028 -> 1247030, 4 yd) at where each player on the vehicle's threat list stood when the cast began. They strike
// one second after the cast ends, so players who move meanwhile avoid them.
class spell_den_of_nalorakk_poison_spear_volley : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_POISON_SPEAR_MISSILE, SPELL_POISON_SPEAR_DAMAGE });
    }

    void OnPrecast() override
    {
        Unit* caster = GetCaster();
        for (ThreatReference const* ref : caster->GetThreatManager().GetUnsortedThreatList())
            if (Unit* victim = ref->GetVictim())
                if (victim->IsPlayer() && caster->IsWithinDist(victim, 100.0f))
                    _spots.push_back(victim->GetPosition());
        if (Creature const* creature = caster->ToCreature())
            BotHazard::NoteCastSpots(creature, GetSpell(), _spots);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        Unit* thrower = caster;
        if (Vehicle* kit = caster->GetVehicleKit())
            if (Unit* rider = kit->GetPassenger(0))
                if (rider->GetEntry() == NPC_GRIZZLED_WARBRINGER_RIDER && rider->IsAlive())
                    thrower = rider;

        // The spears leave half a second after the cast ends and fly for as long; a thrower killed before that throws none.
        thrower->m_Events.AddEventAtOffset([thrower, spots = _spots, castId = GetSpell()->m_castId]
        {
            if (!thrower->IsAlive())
                return;
            for (Position const& spot : spots)
                thrower->CastSpell(spot, SPELL_POISON_SPEAR_MISSILE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCastId(castId));
        }, 500ms);

        TC_LOG_DEBUG("scripts", "Den of Nalorakk: Poison Spear Volley from {} (entry {}): {} spears thrown by entry {}", caster->GetGUID().ToString(),
            caster->GetEntry(), _spots.size(), thrower->GetEntry());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_den_of_nalorakk_poison_spear_volley::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

    std::vector<Position> _spots;
};

// 1247030 - Poison Spear Volley's spear: strikes the players whose own centre lies within its radius.
class spell_den_of_nalorakk_poison_spear : public SpellScript
{
    static constexpr float RadiusYd = 4.0f;

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // The area search adds each member's combat reach to the radius, and more when the thrower moves.
        if (WorldLocation const* const dest = GetExplTargetDest())
            targets.remove_if([dest](WorldObject const* target) { return target->GetExactDist2d(*dest) > RadiusYd; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_den_of_nalorakk_poison_spear::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

// 241805 - Avatar of Starvation: sent to a filled urn, it walks there, eats and vanishes with the urn.
struct npc_den_of_nalorakk_avatar_of_starvation : public ScriptedAI
{
    npc_den_of_nalorakk_avatar_of_starvation(Creature* creature) : ScriptedAI(creature) { }

    enum { POINT_URN = 1, EVENT_TIMEOUT = 1, EVENT_EAT_AGAIN, EVENT_FINISHED };

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override
    {
        Creature* urn = ObjectAccessor::GetCreature(*me, guid);
        if (!urn)
            return;

        _urn = guid;
        Position dest = urn->GetNearPosition(1.8f, urn->GetAbsoluteAngle(me));
        me->SetWalk(false);
        me->GetMotionMaster()->MovePoint(POINT_URN, dest);
        events.ScheduleEvent(EVENT_TIMEOUT, 20s);
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: avatar {} (spawn {}) sent to urn {} ({:.1f} yd away)", me->GetGUID().ToString(), me->GetSpawnId(),
            guid.ToString(), me->GetExactDist2d(urn));
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE || id != POINT_URN || _eating)
            return;

        StartEating();
    }

    void StartEating()
    {
        _eating = true;
        events.CancelEvent(EVENT_TIMEOUT);
        if (Creature* urn = ObjectAccessor::GetCreature(*me, _urn))
            me->SetFacingToObject(urn);
        me->HandleEmoteCommand(EMOTE_ONESHOT_EAT);
        events.ScheduleEvent(EVENT_EAT_AGAIN, 1500ms);
        events.ScheduleEvent(EVENT_FINISHED, UrnMealTime);
        if (InstanceScript* instance = me->GetInstanceScript())
            instance->SetGuidData(DATA_URN_MEAL, _urn);
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: avatar {} (spawn {}) eats at urn {}", me->GetGUID().ToString(), me->GetSpawnId(), _urn.ToString());
    }

    void UpdateAI(uint32 diff) override
    {
        events.Update(diff);
        switch (events.ExecuteEvent())
        {
            case EVENT_TIMEOUT:
                // The walk never arrived (no path): it eats where it stands.
                TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: avatar {} did not reach urn {} in 20 s", me->GetGUID().ToString(), _urn.ToString());
                StartEating();
                break;
            case EVENT_EAT_AGAIN:
                me->HandleEmoteCommand(EMOTE_ONESHOT_EAT);
                break;
            case EVENT_FINISHED:
                TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: avatar {} (spawn {}) ate and vanishes", me->GetGUID().ToString(), me->GetSpawnId());
                if (InstanceScript* instance = me->GetInstanceScript())
                    instance->SetGuidData(DATA_URN_EATEN, _urn);
                me->DespawnOrUnsummon(0ms, Seconds(7 * DAY));
                break;
            default:
                break;
        }
    }

private:
    EventMap events;
    ObjectGuid _urn;
    bool _eating = false;
};

// 1296518 - Rumbling Ward (Terra Rumbler): the absorb effect has no points of its own. The shield holds a fifth of the
// Rumbler's maximum health; the Nature pulse (effect 1) belongs to the same aura, so it stops when the shield breaks.
class spell_den_of_nalorakk_rumbling_ward : public AuraScript
{
    static constexpr float SHIELD_PCT_OF_MAX_HEALTH = 20.0f;

    void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& /*canBeRecalculated*/) const
    {
        if (Unit* caster = GetCaster())
            amount = SpellEffectValue(caster->CountPctFromMaxHealth(SHIELD_PCT_OF_MAX_HEALTH));
    }

    void AfterApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Terra Rumbler {}: Rumbling Ward shield {} (max health {})", GameTime::GetGameTimeMS(),
            GetTarget()->GetInstanceId(), GetTarget()->GetGUID().ToString(), aurEff->GetAmount(), GetTarget()->GetMaxHealth());
    }

    void AfterRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/) const
    {
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Terra Rumbler {}: Rumbling Ward removed (mode {}, shield left {}, pulses {})", GameTime::GetGameTimeMS(),
            GetTarget()->GetInstanceId(), GetTarget()->GetGUID().ToString(), uint32(GetTargetApplication()->GetRemoveMode()), aurEff->GetAmount(),
            GetAura()->GetEffect(EFFECT_1) ? GetAura()->GetEffect(EFFECT_1)->GetTickNumber() : 0);
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_den_of_nalorakk_rumbling_ward::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        AfterEffectApply += AuraEffectApplyFn(spell_den_of_nalorakk_rumbling_ward::AfterApply, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_den_of_nalorakk_rumbling_ward::AfterRemove, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB, AURA_EFFECT_HANDLE_REAL);
    }
};

// 245855 - Spirit of Hunger, a SmartAI creature: its Starvation Effigies 245567 go when it dies, and when its fight ends without its
// death. An effigy left behind would keep casting Insatiable Hunger for the rest of its three minutes.
struct npc_den_of_nalorakk_spirit_of_hunger : public SmartAI
{
    npc_den_of_nalorakk_spirit_of_hunger(Creature* creature) : SmartAI(creature), _summons(creature) { }

    void JustSummoned(Creature* summon) override
    {
        SmartAI::JustSummoned(summon);
        _summons.Summon(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        SmartAI::SummonedCreatureDespawn(summon);
        _summons.Despawn(summon);
    }

    void JustDied(Unit* killer) override
    {
        SmartAI::JustDied(killer);
        DespawnEffigies("died");
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        SmartAI::EnterEvadeMode(why);
        DespawnEffigies("evaded");
    }

private:
    void DespawnEffigies(char const* why)
    {
        if (_summons.empty())
            return;
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Spirit of Hunger {} {}: {} Starvation Effigies go with it", GameTime::GetGameTimeMS(),
            me->GetInstanceId(), me->GetGUID().ToString(), why, _summons.size());
        _summons.DespawnAll();
    }

    SummonList _summons;
};

// 1238687 - Feast of Misery (Spirit of Hunger): the cast puts the periodic aura on every player within 60 yd; each tick
// the Spirit casts 1238725 (health leech) at that player. The aura's trigger (named by SpellMgr's correction) would be
// cast by the player, so the aura script casts it from the Spirit. The cast's target count is logged at INFO on scripts.nalorakk, a refused leech too.
class spell_den_of_nalorakk_feast_of_misery : public SpellScript
{
    void LogTargets(std::list<WorldObject*>& targets) const
    {
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Spirit of Hunger {}: Feast of Misery {} selected {} targets", GameTime::GetGameTimeMS(),
            GetCaster()->GetInstanceId(), GetCaster()->GetGUID().ToString(), GetSpellInfo()->Id, targets.size());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_den_of_nalorakk_feast_of_misery::LogTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

class spell_den_of_nalorakk_feast_of_misery_aura : public AuraScript
{
    static constexpr uint32 SPELL_FEAST_OF_MISERY_LEECH = 1238725;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FEAST_OF_MISERY_LEECH });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        Unit* caster = GetCaster();
        SpellCastResult result = SPELL_FAILED_CASTER_DEAD;
        if (caster && caster->IsAlive())
            result = caster->CastSpell(GetTarget(), SPELL_FEAST_OF_MISERY_LEECH, CastSpellExtraArgs(aurEff));
        if (result != SPELL_CAST_OK)
            TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Feast of Misery tick {} on {}: caster {} leech {} result {}", GameTime::GetGameTimeMS(), GetTarget()->GetInstanceId(),
                aurEff->GetTickNumber(), GetTarget()->GetName(), caster ? caster->GetGUID().ToString() : std::string("none"), SPELL_FEAST_OF_MISERY_LEECH, uint32(result));
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_den_of_nalorakk_feast_of_misery_aura::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

namespace DenOfNalorakkIncense
{
enum
{
    SPELL_WARDING_INCENSE = 1271545     // +5% Versatility on every player of the instance for 10 min, kept through death
};
}

// 1271538 - Burn Incense: the spellclick of Warding Incense 257419 (PlayerCondition 149611: a Druid in Bear Form or 25
// Midnight Alchemy), a 4 s cast whose dummy hits the incense. The burner gives the instance's players Warding Incense
// 1271545 (its own area ally target) and the incense is spent: it loses its spellclick flag.
class spell_den_of_nalorakk_burn_incense : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ DenOfNalorakkIncense::SPELL_WARDING_INCENSE });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* const caster = GetCaster();
        Creature* const incense = GetHitCreature();
        if (!caster || !incense || !incense->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK))
            return;

        incense->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
        SpellCastResult const result = caster->CastSpell(caster, DenOfNalorakkIncense::SPELL_WARDING_INCENSE,
            CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCastId(GetSpell()->m_castId));
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: {} burns Warding Incense {} (spawn {}): Warding Incense {} result {}",
            caster->GetName(), incense->GetEntry(), incense->GetSpawnId(), uint32(DenOfNalorakkIncense::SPELL_WARDING_INCENSE), uint32(result));
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_den_of_nalorakk_burn_incense::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

namespace DenOfNalorakkRazorDive
{
enum
{
    SPELL_RAZOR_DIVE_BLEED = 1238439,
    NPC_KEEN_EYED_STRIKER   = 241816,
    NPC_KEEN_EYED_STRIKER_2 = 245752,
    STORED_VICTIM_ID       = 1238440     // the Striker's SmartScript stored-target list (its previous dive victim) and counter (that dive's game time, ms)
};

constexpr float DiveRange = 50.0f;
constexpr int32 KeepVictimPct = 35;
constexpr uint32 InFlightMs = 2000;
constexpr uint32 ApartMs = 3600;

/// The other Strikers within 100 yd of \a striker, each with the milliseconds since its last dive.
std::vector<std::pair<Creature*, uint32>> OtherDives(Creature* striker)
{
    std::vector<std::pair<Creature*, uint32>> dives;
    uint32 const now = GameTime::GetGameTimeMS();
    for (uint32 entry : { NPC_KEEN_EYED_STRIKER, NPC_KEEN_EYED_STRIKER_2 })
    {
        std::list<Creature*> others;
        striker->GetCreatureListWithEntryInGrid(others, entry, 100.0f);
        for (Creature* other : others)
            if (other != striker)
                if (SmartAI* const smart = dynamic_cast<SmartAI*>(other->AI()))
                    if (uint32 const dove = smart->GetScript()->GetCounterValue(STORED_VICTIM_ID))
                        dives.emplace_back(other, now - dove);
    }
    return dives;
}
}

// 1238440 - Razor Dive (Keen-Eyed Striker 241816/245752)
// The dive goes to a random player other than the Striker's victim, alive, within 50 yd and sight, and not bleeding from
// any Striker's Razor Dive 1238439 (10 s): the Strikers of one pack spread over the party. While every such player bleeds the
// cast is refused, and its SmartAI row tries again until one does not. When its previous victim is among the candidates the Striker dives it again at
// KeepVictimPct, else the pick is uniform. The previous victim is kept in the Striker's own SmartScript stored-target
// list, so it dies with the creature. With no player in reach the SmartAI pick stands. The pick is logged at DEBUG on
// scripts.nalorakk.
// No Striker dives within ApartMs of the dive of another one of its entry: the cast is refused, and its SmartAI row tries again until the gap has passed.
class spell_den_of_nalorakk_razor_dive : public SpellScript
{
    /// The players in reach of the Striker's dive: those that do not bleed, and in \a bleeding those that do.
    static std::vector<Player*> Candidates(Creature* striker, std::vector<Player*>& bleeding)
    {
        // Every player of the instance in reach, not only the Striker's threat list: while the tank gathers, the
        // Strikers' threat lists hold the tank and one or two taggers, and the retail first dives reach the healer 40 yd off.
        Unit* const top = striker->GetVictim();
        // A player another Striker dove at within InFlightMs counts as bleeding: its bleed has not landed yet (or the dive
        // was dodged), and retail Strikers of one pack land on one player twice within 5 s 2% of the time.
        GuidUnorderedSet inFlight;
        for (auto const& [other, sinceMs] : DenOfNalorakkRazorDive::OtherDives(striker))
            if (sinceMs < DenOfNalorakkRazorDive::InFlightMs)
                if (ObjectVector const* stored = ENSURE_AI(SmartAI, other->AI())->GetScript()->GetStoredTargetVector(DenOfNalorakkRazorDive::STORED_VICTIM_ID, *other))
                    for (WorldObject* victim : *stored)
                        inFlight.insert(victim->GetGUID());
        std::vector<Player*> clean;
        for (MapReference const& ref : striker->GetMap()->GetPlayers())
        {
            Player* const player = ref.GetSource();
            if (!player || player == top || !player->IsAlive() || !striker->IsValidAttackTarget(player)
                || !striker->IsWithinDistInMap(player, DenOfNalorakkRazorDive::DiveRange) || !striker->IsWithinLOSInMap(player))
                continue;
            (player->HasAura(DenOfNalorakkRazorDive::SPELL_RAZOR_DIVE_BLEED) || inFlight.contains(player->GetGUID()) ? bleeding : clean).push_back(player);
        }
        return clean;
    }

    SpellCastResult CheckApart()
    {
        Creature* const striker = GetCaster()->ToCreature();
        if (!striker)
            return SPELL_CAST_OK;
        for (auto const& [other, sinceMs] : DenOfNalorakkRazorDive::OtherDives(striker))
            if (other->GetEntry() == striker->GetEntry() && sinceMs < DenOfNalorakkRazorDive::ApartMs)
                return SPELL_FAILED_NOT_READY;
        std::vector<Player*> bleeding;
        return Candidates(striker, bleeding).empty() && !bleeding.empty() ? SPELL_FAILED_NOT_READY : SPELL_CAST_OK;
    }

    void OnPrecast() override
    {
        Creature* const striker = GetCaster()->ToCreature();
        if (!striker)
            return;
        Spell* const spell = GetSpell();
        Unit* picked = spell->m_targets.GetUnitTarget();
        SmartAI* const smart = dynamic_cast<SmartAI*>(striker->AI());

        Player* previous = nullptr;
        if (smart)
            if (ObjectVector const* stored = smart->GetScript()->GetStoredTargetVector(DenOfNalorakkRazorDive::STORED_VICTIM_ID, *striker))
                if (!stored->empty())
                    previous = Object::ToPlayer(stored->front());

        std::vector<Player*> bleeding;
        std::vector<Player*> const candidates = Candidates(striker, bleeding);

        char const* how = "smart pick (no player in reach)";
        if (!candidates.empty())
        {
            bool const previousValid = previous && std::find(candidates.begin(), candidates.end(), previous) != candidates.end();
            if (previousValid && roll_chance(DenOfNalorakkRazorDive::KeepVictimPct))
            {
                picked = previous;
                how = "kept";
            }
            else
            {
                picked = Trinity::Containers::SelectRandomContainerElement(candidates);
                how = !previous ? "first" : !previousValid ? "random (previous not a candidate)" : picked == previous ? "random (same)" : "random (changed)";
            }
            spell->m_targets.SetUnitTarget(picked);
        }

        if (!picked)
            return;
        if (smart)
        {
            smart->GetScript()->StoreTargetList({ picked }, DenOfNalorakkRazorDive::STORED_VICTIM_ID);
            smart->GetScript()->StoreCounter(DenOfNalorakkRazorDive::STORED_VICTIM_ID, GameTime::GetGameTimeMS(), 1);
        }
        TC_LOG_DEBUG("scripts.nalorakk", "[{}] i{} Keen-Eyed Striker {}: Razor Dive at {} ({}, {} clean, {} bleeding)", GameTime::GetGameTimeMS(),
            striker->GetInstanceId(), striker->GetGUID().ToString(), picked->GetName(), how, candidates.size(), bleeding.size());
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_den_of_nalorakk_razor_dive::CheckApart);
    }
};

namespace DenOfNalorakkRottenSupplies
{
enum
{
    SPELL_ROTTEN_GROUND    = 1297700,    // the pool, areatrigger 43133
    SPELL_ROTTEN_GROUND_DOT = 1297701,   // on the players inside, every second
    NPC_THORNCLAW_GATHERER = 241813,
    STORED_VICTIM_ID       = 1297699     // the Gatherer's SmartScript stored-target list (its previous victim) and counter (that throw's game time, ms)
};

constexpr float ThrowRange = 60.0f;
constexpr Milliseconds GroundDelay = 1s;
constexpr float GroundRadius = 2.5f;     // the area trigger's own; it reaches a player its combat reach farther, which the escape adds
}

// 1297699 - Rotten Supplies (Thornclaw Gatherer 241813)
// The throw goes to a player other than the Gatherer's victim, alive, within 60 yd and sight, on its threat list or not,
// drawn with the weights of RottenSuppliesTarget: a player another Gatherer threw at in the last 15 s is seldom picked, the
// Gatherer's own previous victim twice as often. The throws are kept in the Gatherers' SmartScripts, so they die with the
// creatures. With no such player the SmartAI pick (the victim) stands. The pick is logged at DEBUG on scripts.nalorakk.
// The hit leaves Rotten Ground where the player stood, 1 s later: the player can be out of it before it opens.
class spell_den_of_nalorakk_rotten_supplies : public SpellScript
{
    bool Validate(SpellInfo const* spellInfo) override
    {
        sBotHealPredict->NoteDrawsOther(spellInfo->Id, DenOfNalorakkRottenSupplies::ThrowRange);
        return true;
    }

    void OnPrecast() override
    {
        using namespace DenOfNalorakkRottenSupplies;

        Creature* const gatherer = GetCaster()->ToCreature();
        SmartAI* const smart = gatherer ? dynamic_cast<SmartAI*>(gatherer->AI()) : nullptr;
        if (!smart)
            return;

        uint32 const now = GameTime::GetGameTimeMS();
        ObjectGuid previous;
        std::unordered_map<ObjectGuid, uint32> sinceOther;
        std::list<Creature*> gatherers;
        gatherer->GetCreatureListWithEntryInGrid(gatherers, NPC_THORNCLAW_GATHERER, 100.0f);
        for (Creature* other : gatherers)
        {
            SmartAI* const otherSmart = dynamic_cast<SmartAI*>(other->AI());
            ObjectVector const* const stored = otherSmart ? otherSmart->GetScript()->GetStoredTargetVector(STORED_VICTIM_ID, *other) : nullptr;
            if (!stored || stored->empty())
                continue;

            ObjectGuid const victim = stored->front()->GetGUID();
            if (other == gatherer)
            {
                previous = victim;
                continue;
            }

            uint32 const since = now - otherSmart->GetScript()->GetCounterValue(STORED_VICTIM_ID);
            auto const [itr, isNew] = sinceOther.try_emplace(victim, since);
            if (!isNew)
                itr->second = std::min(itr->second, since);
        }

        Unit* const top = gatherer->GetVictim();
        std::vector<Player*> candidates;
        std::vector<double> weights;
        for (MapReference const& ref : gatherer->GetMap()->GetPlayers())
        {
            Player* const player = ref.GetSource();
            if (!player || player == top || !player->IsAlive() || !gatherer->IsValidAttackTarget(player)
                || !gatherer->IsWithinDistInMap(player, ThrowRange) || !gatherer->IsWithinLOSInMap(player))
                continue;

            auto const itr = sinceOther.find(player->GetGUID());
            candidates.push_back(player);
            weights.push_back(RottenSuppliesTarget::Weight(player->GetGUID() == previous, itr != sinceOther.end() ? std::optional(itr->second) : std::nullopt));
        }

        Unit* picked = GetSpell()->m_targets.GetUnitTarget();
        if (!candidates.empty())
        {
            picked = *Trinity::Containers::SelectRandomWeightedContainerElement(candidates, weights);
            GetSpell()->m_targets.SetUnitTarget(picked);
        }

        if (!picked)
            return;

        smart->GetScript()->StoreTargetList({ picked }, STORED_VICTIM_ID);
        smart->GetScript()->StoreCounter(STORED_VICTIM_ID, now, 1);
        TC_LOG_DEBUG("scripts.nalorakk", "[{}] i{} Thornclaw Gatherer {}: Rotten Supplies at {} ({} candidates, {} of them the victims of others)", now,
            gatherer->GetInstanceId(), gatherer->GetGUID().ToString(), picked->GetName(), candidates.size(), std::ranges::count_if(candidates,
                [&](Player const* player) { return sinceOther.contains(player->GetGUID()); }));
    }

    void HandleAfterHit()
    {
        Creature* const gatherer = GetCaster()->ToCreature();
        Unit const* const victim = GetHitUnit();
        if (!gatherer || !victim)
            return;

        // Bots leave the spot at the hit, as a player who sees the throw land does.
        BotHazard::NotePendingImpact(gatherer, victim->GetPositionX(), victim->GetPositionY(), DenOfNalorakkRottenSupplies::GroundRadius,
            DenOfNalorakkRottenSupplies::SPELL_ROTTEN_GROUND_DOT, uint32(DenOfNalorakkRottenSupplies::GroundDelay.count()));
        gatherer->m_Events.AddEventAtOffset([gatherer, where = victim->GetPosition()]
        {
            if (gatherer->IsAlive())
                gatherer->CastSpell(gatherer, DenOfNalorakkRottenSupplies::SPELL_ROTTEN_GROUND, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetCustomArg(where));
        }, DenOfNalorakkRottenSupplies::GroundDelay);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_den_of_nalorakk_rotten_supplies::HandleAfterHit);
    }
};

// 1297700 - Rotten Ground: the pool opens at the position the Rotten Supplies script hands over
class spell_den_of_nalorakk_rotten_ground : public SpellScript
{
    void SetDest(SpellDestination& dest)
    {
        if (Position const* where = std::any_cast<Position>(&GetSpell()->m_customArg))
            dest.Relocate(*where);
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_den_of_nalorakk_rotten_ground::SetDest, EFFECT_0, TARGET_DEST_TARGET_ANY);
    }
};

namespace DenOfNalorakkSearingMagma
{
    enum Spells : uint32
    {
        SPELL_SEARING_MAGMA             = 1246821, // on the Magma Totem, casts the strike every 250 ms
        SPELL_SEARING_MAGMA_STRIKE      = 1246825  // one player within 60 yd
    };
}

// 1246821 - Searing Magma (Magma Totem): keeps the last players the totem struck
class spell_den_of_nalorakk_searing_magma_aura : public AuraScript
{
    void Register() override { }

public:
    std::array<ObjectGuid, SearingMagmaTarget::SPARED> Last;    // the most recent first
};

// 1246825 - Searing Magma: a random player, not one of the last the totem struck
class spell_den_of_nalorakk_searing_magma_strike : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ DenOfNalorakkSearingMagma::SPELL_SEARING_MAGMA });
    }

    void PickTarget(std::list<WorldObject*>& targets) const
    {
        Aura const* const aura = GetCaster()->GetAura(DenOfNalorakkSearingMagma::SPELL_SEARING_MAGMA);
        auto* const magma = aura ? aura->GetScript<spell_den_of_nalorakk_searing_magma_aura>() : nullptr;
        if (!magma || targets.empty())
            return;

        SearingMagmaTarget::Spare(targets, std::span<ObjectGuid const>(magma->Last), [](WorldObject const* target) { return target->GetGUID(); });
        Trinity::Containers::RandomResize(targets, 1);
        ObjectGuid const struck = targets.front()->GetGUID();
        if (struck != magma->Last.front())
        {
            std::shift_right(magma->Last.begin(), magma->Last.end(), 1);
            magma->Last.front() = struck;
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_den_of_nalorakk_searing_magma_strike::PickTarget, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

void AddSC_den_of_nalorakk()
{
    RegisterSpellScript(spell_den_of_nalorakk_searing_magma_aura);
    RegisterSpellScript(spell_den_of_nalorakk_searing_magma_strike);
    RegisterSpellScript(spell_den_of_nalorakk_rotten_supplies);
    RegisterSpellScript(spell_den_of_nalorakk_rotten_ground);
    RegisterSpellScript(spell_den_of_nalorakk_burn_incense);
    RegisterSpellScript(spell_den_of_nalorakk_placing_offering);
    RegisterSpellScript(spell_den_of_nalorakk_gather_berries);
    RegisterSpellScript(spell_den_of_nalorakk_bestial_wrath);
    RegisterSpellScript(spell_den_of_nalorakk_glacial_tomb);
    RegisterSpellScript(spell_den_of_nalorakk_pulverize);
    RegisterSpellScript(spell_den_of_nalorakk_glacial_tomb_aura);
    RegisterSpellAndAuraScriptPair(spell_den_of_nalorakk_cryo_surge_pick, spell_den_of_nalorakk_cryo_surge);
    RegisterSpellScript(spell_den_of_nalorakk_cryo_surge_burst);
    RegisterSpellScript(spell_den_of_nalorakk_snowdrift);
    RegisterSpellScript(spell_den_of_nalorakk_poison_spear_volley);
    RegisterSpellScript(spell_den_of_nalorakk_poison_spear);
    RegisterDenOfNalorakkCreatureAI(npc_den_of_nalorakk_glacial_tomb);
    RegisterAreaTriggerAI(at_den_of_nalorakk_snowdrift);
    RegisterAreaTriggerAI(at_den_of_nalorakk_harsh_winter);
    RegisterDenOfNalorakkCreatureAI(npc_den_of_nalorakk_food_offering);
    RegisterDenOfNalorakkCreatureAI(npc_den_of_nalorakk_avatar_of_starvation);
    RegisterGameObjectAI(go_den_of_nalorakk_ethereal_pyre);
    RegisterGameObjectAI(go_den_of_nalorakk_barrel_of_apples);
    RegisterDenOfNalorakkCreatureAI(npc_den_of_nalorakk_offering);
    RegisterDenOfNalorakkCreatureAI(npc_den_of_nalorakk_berry_striker);
    RegisterDenOfNalorakkCreatureAI(npc_den_of_nalorakk_spirit_of_hunger);
    RegisterDenOfNalorakkCreatureAI(npc_den_of_nalorakk_loa_speaker_nanea);
    RegisterSpellScript(spell_den_of_nalorakk_earthquake);
    RegisterAreaTriggerAI(at_den_of_nalorakk_earthquake);
    RegisterSpellScript(spell_den_of_nalorakk_volatile_totem);
    RegisterSpellScript(spell_den_of_nalorakk_volatile_flames);
    RegisterDenOfNalorakkCreatureAI(npc_den_of_nalorakk_volatile_totem);
    RegisterSpellScript(spell_den_of_nalorakk_rumbling_ward);
    RegisterSpellAndAuraScriptPair(spell_den_of_nalorakk_feast_of_misery, spell_den_of_nalorakk_feast_of_misery_aura);
    RegisterSpellScript(spell_den_of_nalorakk_razor_dive);
}
