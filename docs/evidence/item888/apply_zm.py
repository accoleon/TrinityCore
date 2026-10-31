import sys
p='/home/accoleon/wowmidnight-runtime/stacks/active/slice-888/tree/src/server/scripts/BrokenIsles/zone_mardum.cpp'
s=open(p).read()
def rep(s,old,new,cnt=1):
    n=s.count(old)
    if n!=cnt: sys.exit(f"patch mismatch ({n}x): {old[:100]!r}")
    return s.replace(old,new)
s=rep(s,'#include "CreatureAIImpl.h"\n','#include "CreatureAIImpl.h"\n#include "Creature.h"\n')
s=rep(s,'#include "EventProcessor.h"\n','#include "EventMap.h"\n#include "EventProcessor.h"\n#include "GameObject.h"\n#include "GameObjectAI.h"\n')
s=rep(s,'#include "MotionMaster.h"\n','#include "Map.h"\n#include "MotionMaster.h"\n')
s=rep(s,'#include "ObjectAccessor.h"\n','#include "ObjectAccessor.h"\n#include "ObjectMgr.h"\n')
s=rep(s,'#include "PlayerChoice.h"\n','#include "PlayerChoice.h"\n#include "QuestDef.h"\n#include "Random.h"\n')
s=rep(s,'#include "SpellAuras.h"\n','#include "Spell.h"\n#include "SpellAuraEffects.h"\n#include "SpellAuras.h"\n#include "SpellInfo.h"\n')
s=rep(s,'#include "TemporarySummon.h"\n','#include "TaskScheduler.h"\n#include "TemporarySummon.h"\n#include "WaypointDefines.h"\n#include <array>\n')
# forward decls of the ported greeting AIs (defined in the port block at the end of this file)
s=rep(s,'enum MardumSpellData\n','''// Greeting AIs for the shared (non-private) spawns, defined in the stefalwow port block below.
namespace Scripts::BrokenIsles::Mardum
{
    CreatureAI* CreateSevisBrightflameAshtongueGatewayAI(Creature* creature);
    CreatureAI* CreateSevisBrightflameCoilskarGatewayAI(Creature* creature);
    CreatureAI* CreateCyanaNightglaiveCaptiveAI(Creature* creature);
    CreatureAI* CreateIzalWhitemoonCaptiveAI(Creature* creature);
    CreatureAI* CreateBelathDawnbladeCaptiveAI(Creature* creature);
    CreatureAI* CreateMannethrelDarkstarCaptiveAI(Creature* creature);
}

enum MardumSpellData
''')
for priv, fac in [('npc_sevis_brightflame_ashtongue_gateway_private','CreateSevisBrightflameAshtongueGatewayAI'),
                  ('npc_sevis_brightflame_coilskar_gateway_private','CreateSevisBrightflameCoilskarGatewayAI'),
                  ('npc_cyana_nightglaive_freed_private','CreateCyanaNightglaiveCaptiveAI'),
                  ('npc_izal_whitemoon_freed_private','CreateIzalWhitemoonCaptiveAI'),
                  ('npc_belath_dawnblade_freed_private','CreateBelathDawnbladeCaptiveAI'),
                  ('npc_mannethrel_darkstar_freed_private','CreateMannethrelDarkstarCaptiveAI')]:
    s=rep(s,f"        return new {priv}(creature);\n    return new NullCreatureAI(creature);\n",
          f"        return new {priv}(creature);\n    return Scripts::BrokenIsles::Mardum::{fac}(creature);\n")
# Sevis (Shivarra) greeting + the sacrifice-player kill (kept: retail behaviour)
s=rep(s,"""    npc_sevis_brightflame_shivarra_gateway(Creature* creature) : ScriptedAI(creature), _soulMissileCounter(0) { }
""","""    npc_sevis_brightflame_shivarra_gateway(Creature* creature) : ScriptedAI(creature), _soulMissileCounter(0) { }

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        if (!player)
            return;

        if (!me->IsWithinDist(player, 10.f))
            return;

        if (player->GetQuestStatus(38765) != QUEST_STATUS_INCOMPLETE)
            return;

        // greet each player once per spawn
        if (_greetedPlayers.insert(player->GetGUID()).second)
            Talk(0, player);
    }
""")
s=rep(s,"""            task.Schedule(2s, [this](TaskContext& task)
            {
                me->SendPlaySpellVisualKit(SPELL_VISUAL_SACRIFICE_PLAYER, 4, 1000);
                me->SetAIAnimKitId(ANIM_KIT_SWING_WEAPON);
                DoCast(SPELL_SEVIS_CHAOS_STRIKE);
""","""            task.Schedule(2s, [this, summonerGuid = summoner->GetGUID()](TaskContext& task)
            {
                me->SendPlaySpellVisualKit(SPELL_VISUAL_SACRIFICE_PLAYER, 4, 1000);
                me->SetAIAnimKitId(ANIM_KIT_SWING_WEAPON);
                DoCast(SPELL_SEVIS_CHAOS_STRIKE);

                // stefalwow: the sacrifice-the-player path kills the player (retail behaviour)
                if (Unit* summoner = ObjectAccessor::GetUnit(*me, summonerGuid))
                {
                    TC_LOG_DEBUG("scripts.ai.mardum", "npc_sevis_brightflame_shivarra_gateway: sacrifice-the-player kills {}", summoner->GetName());
                    summoner->KillSelf(false);
                }
""")
s=rep(s,"""    TaskScheduler _scheduler;
    uint8 _soulMissileCounter;
};""","""    TaskScheduler _scheduler;
    uint8 _soulMissileCounter;
    GuidUnorderedSet _greetedPlayers;
};""")
s=rep(s,"            Talk(SAY_JAYCE_USE_SPECTRAL_SIGHT);\n","            Talk(SAY_JAYCE_USE_SPECTRAL_SIGHT, player);\n")
s=rep(s,"""        return new npc_basic_hidden_no_more_private(creature);
    return new NullCreatureAI(creature);""","""        return new npc_basic_hidden_no_more_private(creature);
    return nullptr; // defer to normal AI selection""")
s=rep(s,"""        return new npc_demon_hunter_hidden_no_more_private(creature);
    return new NullCreatureAI(creature);""","""        return new npc_demon_hunter_hidden_no_more_private(creature);
    return nullptr; // defer to normal AI selection""")
s=rep(s,"""    void JustEngagedWith(Unit* /*who*/) override
    {
        Talk(SAY_FEL_LORD_CAZA_AGGRO);
        _events.ScheduleEvent(EVENT_CAZA_SWEEPING_SLASH, 6s);
        _events.ScheduleEvent(EVENT_CAZA_FEL_INFUSION, 11s);
        _events.ScheduleEvent(EVENT_CAZA_THROW_AXE_JUMP, 23s);
""","""    void JustEngagedWith(Unit* who) override
    {
        Talk(SAY_FEL_LORD_CAZA_AGGRO);
        _events.ScheduleEvent(EVENT_CAZA_SWEEPING_SLASH, 6s);
        _events.ScheduleEvent(EVENT_CAZA_FEL_INFUSION, 11s);
        _events.ScheduleEvent(EVENT_CAZA_THROW_AXE_JUMP, 23s);

        if (Player* player = who->ToPlayer())
            if (player->IsActiveQuest(39495)) // Hidden No More
                player->CastSpell(player, 191668); // Summon Coilskar guardian
""")
# Cyana Fel Hammer: the Illidari engage moves to Tyranna's aggro (item 883)
s=rep(s,"""        });

        EngageIllidariOnTyranna();
    }""","""        });
        // Item 883: the Fel Hammer Illidari engage Tyranna on her aggro (npc_brood_queen_tyranna), not here.
    }""")
i=s.index("private:\n    void EngageIllidariOnTyranna()")
j=s.index("    TaskScheduler _scheduler;\n};",i)
s=s[:i]+"private:\n"+s[j:]
s=rep(s,'static constexpr float FEL_HAMMER_SEARCH_RANGE = 150.0f; // Cyana -> Tyranna is ~103 yd on the Fel Hammer deck\n\n','')
body=open('/tmp/888work/port_body.cpp').read()
regs=open('/tmp/888work/port_regs.cpp').read()
s=rep(s,"void AddSC_zone_mardum()\n{",body+"\nvoid AddSC_zone_mardum()\n{")
assert s.endswith("}\n")
s=s[:-2]+"\n"+regs+"}\n"
open(p,'w').write(s)
print("ok", len(s.splitlines()))
