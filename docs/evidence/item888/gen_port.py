import re, sys
S='/home/accoleon/wowmidnight/third-party-cores/stefalwow/src/server/scripts/Custom/World/BrokenIsles/Mardum/'
def body(fn):
    s=open(S+fn).read()
    a=s.index('namespace Scripts::Custom::Mardum\n{')
    a=s.index('{',a)+1
    # end: the closing of the first namespace = line "}\n" at col 0 after a
    b=s.index('\n}\n',a)
    return s[a:b]+'\n'
def blocks(text):
    """split a namespace body into top-level (4-space) blocks keyed by struct/class name"""
    out=[]; lines=text.split('\n'); cur=[]; name=None
    for ln in lines:
        cur.append(ln)
        m=re.match(r'    (?:struct|class) (\w+)',ln)
        if m and name is None: name=m.group(1)
        if ln=='    };' or (ln.startswith('    }') and ln.strip()=='}' and name and name.startswith('Create')):
            out.append((name,'\n'.join(cur))); cur=[]; name=None
        m2=re.match(r'    CreatureAI\* (Create\w+)',ln)
        if m2: name=m2.group(1)
    out.append((None,'\n'.join(cur)))
    return out
def rep(s,old,new,cnt=1):
    n=s.count(old)
    if n!=cnt: sys.exit(f"patch mismatch ({n}x): {old[:90]!r}")
    return s.replace(old,new)

defines=body('Custom_Mardum_Defines.h').replace('static constexpr ','inline constexpr ')
npcs=body('Custom_Mardum_NPCs.cpp')
objs=body('Custom_Mardum_Objects.cpp')
player=body('Custom_Mardum_Player.cpp')
spells=body('Custom_Mardum_Spells.cpp')
ats=body('Custom_Mardum_AreaTriggers.cpp')

# ---- drop the duplicates kept from our zone_mardum.cpp (Beliash tap-list credit, Cyana Fel Hammer, Fel Secrets)
def drop_struct(text,name):
    i=text.index(f'    struct {name} ' if f'    struct {name} ' in text else f'    class {name} ')
    # back up to the preceding comment lines
    j=text.rfind('\n\n',0,i)+1
    k=text.index('\n    };\n',i)+len('\n    };\n')
    return text[:j]+text[k:]
npcs=drop_struct(npcs,'npc_doom_commander_beliash')
npcs=drop_struct(npcs,'npc_cyana_nightglaive_fel_hammer')
player=drop_struct(player,'playerchoice_fel_secrets')

# ---- defect 11: Fel Spreader - no shared despawn; per-player debounce only
npcs=rep(npcs,"""            me->PlayOneShotAnimKitId(3035);
            me->DespawnOrUnsummon(2s, 5min);
        }""","""            me->PlayOneShotAnimKitId(3035);

            // Port fix: the spreader stays for everyone (stefalwow despawned it for 5 min map-wide);
            // the clicker set only debounces the SpellHit + fallback pair of one click.
            me->m_Events.AddEventAtOffset([this, playerGuid = player->GetGUID()]() { _processedClickers.erase(playerGuid); }, 10s);
        }""")

# ---- defect 5: Jace - resolve the player by GUID in the delayed line
npcs=rep(npcs,"""                _scheduler.Schedule(5s, [this, player](TaskContext const& /*context*/)
                    {
                        if (me && player)
                            Talk(CreatureText::JaceBeforeWereOverunAccept2, player);
                    });""","""                _scheduler.Schedule(5s, [this, playerGuid = player->GetGUID()](TaskContext const& /*context*/)
                    {
                        if (Player* player = ObjectAccessor::GetPlayer(*me, playerGuid))
                            Talk(CreatureText::JaceBeforeWereOverunAccept2, player);
                    });""")

# ---- defect 2: banner trigger - the sabotage runs on a personal clone of the trigger for the banner's user
npcs=rep(npcs,"""        void SetData(uint32 id, uint32 value) override
        {
            if (_activated || id != Misc::BannerTriggered || value != 1)
                return;

            Creature* devastator = me->FindNearestCreature(_devastatorEntry, Misc::SearchRange);
            if (!devastator)
                return;

            _activated = true;
            _devastatorGuid = devastator->GetGUID();
""","""        void SetData(uint32 id, uint32 value) override
        {
            // Port fix: only a personal clone (summoned per banner user by go_mardum_illidari_banner) runs the
            // sabotage, once; the shared trigger spawn never changes state.
            if (_activated || id != Misc::BannerTriggered || value != 1 || !me->IsPrivateObject())
                return;

            Creature* devastator = me->FindNearestCreatureWithOptions(Misc::SearchRange, { .CreatureId = _devastatorEntry, .IgnorePhases = true });
            if (!devastator)
                return;

            _activated = true;
            _devastatorGuid = devastator->GetGUID();
            TC_LOG_DEBUG("scripts.ai.mardum", "npc_illidari_banner_trigger: personal {} for {} sabotages devastator {}",
                me->GetEntry(), me->GetPrivateObjectOwner().ToString(), _devastatorEntry);
""")
npcs=rep(npcs,"""            devastator->CastSpell(devastator, Spells::StopBombardmentDevastator, true);
            devastator->CastSpell(devastator, Spells::StopBombardmentKnockback, true);

            _scheduler.Schedule(3s, [this](TaskContext const& /*context*/)
            {
                Creature* devastator = ObjectAccessor::GetCreature(*me, _devastatorGuid);
                if (!devastator)
                    return;

                std::vector<Player*> players;
                devastator->GetPlayerListInGrid(players, Misc::SearchRange);
                for (Player* player : players)
                    player->KilledMonsterCredit(_devastatorEntry);

                // TO-DO The devastator should play a special anim when dies/dead
                // devastator->KillSelf();
                devastator->DisappearAndDie();
            });

            me->GetMotionMaster()->MoveTargetedHome();
        }""","""            // Port fix: the shared devastator only plays the sabotage visual (no knockback of other players, no
            // DisappearAndDie for everyone); the credit goes to the banner's user.
            devastator->CastSpell(devastator, Spells::StopBombardmentDevastator, true);

            _scheduler.Schedule(3s, [this](TaskContext const& /*context*/)
            {
                if (Player* player = ObjectAccessor::GetPlayer(*me, me->GetPrivateObjectOwner()))
                {
                    player->KilledMonsterCredit(_devastatorEntry);
                    TC_LOG_DEBUG("scripts.ai.mardum", "npc_illidari_banner_trigger: {} credited devastator {}", player->GetName(), _devastatorEntry);
                }
                me->DespawnOrUnsummon(2s);
            });
        }""")

# ---- defect 11: Prolifica - no shared tome toggle, no forced always-visible corpse (phase 5344 is the resolved phase)
npcs=rep(npcs,"""            me->SetSessile(true);

            // the tome can spawn after us in the same grid load - retry once deferred
            if (!SetTomeVisibility(true))
                _scheduler.Schedule(1s, [this](TaskContext const& /*context*/)
                {
                    SetTomeVisibility(true);
                });
        }""","""            me->SetSessile(true);
        }""")
npcs=rep(npcs,"""        void EnterEvadeMode(EvadeReason why) override
        {
            SetTomeVisibility(true);
            ScriptedAI::EnterEvadeMode(why);
        }

""","")
npcs=rep(npcs,"""            SetTomeVisibility(false);

            _events.ScheduleEvent(Events::ProlificaFelGeyser""","""            _events.ScheduleEvent(Events::ProlificaFelGeyser""")
npcs=rep(npcs,"""            // since we do not know the phase id for this npc we force it always visible before death for loot
            // it is now part of the quest giver phase 5344
            // current phase ends when quest is complete so we need to extend to be visible also when dead
            // a second respawn will no longer be visible for the same player
            PhasingHandler::SetAlwaysVisible(me, true, true);

""","""            // Port fix: no SetAlwaysVisible here. Her spawn is in phase 5344 (40222 not complete), which keeps her
            // corpse visible to the player until the tome item completes the quest.
""")
i=npcs.index('    private:\n        bool SetTomeVisibility(bool visible)')
k=npcs.index('        EventMap _events;\n        TaskScheduler _scheduler;\n        ObjectGuid _engagerGuid;',i)
npcs=npcs[:i]+'    private:\n'+npcs[k:]

# ---- defect 9: Tyranna - no shared Kayn walk-off/despawn, no hidden shared spiders; engage the Fel Hammer Illidari on her aggro (item 883)
npcs=rep(npcs,"""        npc_brood_queen_tyranna(Creature* creature) : ScriptedAI(creature)
        {
            GatherSpiderSpawns();

            // the spiders can spawn after us in the same grid load - retry once deferred
            if (!_spidersGathered)
                _scheduler.Schedule(1s, [this](TaskContext const& /*context*/)
                {
                    GatherSpiderSpawns();
                });
        }""","""        npc_brood_queen_tyranna(Creature* creature) : ScriptedAI(creature) { }""")
npcs=rep(npcs,"""        void JustEngagedWith(Unit* /*who*/) override
        {
            _events.ScheduleEvent(Events::TyrannaQueensBite, 15s, 20s);
            _events.ScheduleEvent(Events::TyrannaBroodSwarm, 30s);
        }""","""        void JustEngagedWith(Unit* who) override
        {
            _events.ScheduleEvent(Events::TyrannaQueensBite, 15s, 20s);
            _events.ScheduleEvent(Events::TyrannaBroodSwarm, 30s);

            // Item 883: the Fel Hammer Illidari join when she is engaged, not when 38728 is accepted, so a player
            // who reaches her later still fights her with them (she used to die to them before the player arrived).
            EngageFelHammerIllidari(who);
        }""")
npcs=rep(npcs,"""            Talk(CreatureText::TyrannaDeath);
            ReleaseGrabbedPlayer();
            DespawnBrood();

            FindCreatureOptions options;
            options.IgnorePhases = true;
            options.CreatureId = Creatures::KaynFelHammer;

            if (Creature* kayn = me->FindNearestCreatureWithOptions(Misc::FelHammerSearchRange, options))
            {
                kayn->m_Events.AddEventAtOffset([kayn]()
                {
                    kayn->AI()->Talk(0);

                    FindCreatureOptions options;
                    options.CreatureId = Creatures::KaynKeystone;
                    options.IgnorePhases = true;
                    if (Creature* keystoneKayn = kayn->FindNearestCreatureWithOptions(Misc::FelHammerSearchRange, options))
                        kayn->GetMotionMaster()->MovePoint(0, keystoneKayn->GetPosition());
                }, 3s);

                kayn->DespawnOrUnsummon(30s);
            }
        }""","""            Talk(CreatureText::TyrannaDeath);
            ReleaseGrabbedPlayer();
            DespawnBrood();
            // Port fix: the shared Fel Hammer Kayn (97244) stays; the next player still finds him here.
        }""")
npcs=rep(npcs,"""    private:
        static constexpr uint32 SpiderEntries[] =
        {
            Creatures::SkitteringBroodling,
            Creatures::TyrannasSpawn
        };

        void GatherSpiderSpawns()
        {
            if (_spidersGathered)
                return;

            _spidersGathered = true;

            for (uint32 entry : SpiderEntries)
            {
                std::list<Creature*> spiders;
                me->GetCreatureListWithEntryInGrid(spiders, entry, Misc::FelHammerSearchRange);
                if (spiders.empty())
                {
                    _spidersGathered = false;
                    continue;
                }

                for (Creature* spider : spiders)
                {
                    _spiderSpawns[entry].push_back(spider->GetPosition());
                    spider->SetVisible(false);
                    spider->SetReactState(REACT_PASSIVE);
                    spider->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                }
            }
        }

        void SummonBrood()
        {
            for (auto const& [entry, positions] : _spiderSpawns)
                for (Position const& pos : positions)
                    if (Creature* spider = me->SummonCreature(entry, pos))""","""    private:
        void EngageFelHammerIllidari(Unit* who)
        {
            for (uint32 entry : { Creatures::KorvasFelHammer, Creatures::JaceFelHammer, Creatures::KaynFelHammer, Creatures::AllariFelHammer })
            {
                Creature* illidari = me->FindNearestCreatureWithOptions(Misc::FelHammerSearchRange, { .CreatureId = entry, .IgnorePhases = true });
                if (!illidari || !illidari->IsAlive() || illidari->IsInCombatWith(me))
                    continue;
                illidari->EngageWithTarget(me);
                TC_LOG_DEBUG("scripts.ai.mardum", "npc_brood_queen_tyranna: aggro on {} - {} ({}) engages {} ({}), in combat {}",
                    who ? who->GetName() : std::string("?"), illidari->GetName(), entry, me->GetName(), me->GetEntry(), illidari->IsInCombatWith(me));
            }
        }

        // Port fix: the brood positions are the sniffed spawn points of 100333/100334 on the deck (stefalwow
        // spawned them and hid the shared spawns map-wide); the spawns are not ported, the swarm summons here.
        static constexpr std::array<std::pair<uint32, Position>, 6> BroodSpawns =
        { {
            { Creatures::SkitteringBroodling, { 1526.0f, 1383.0f, 243.0f, 0.0f } },
            { Creatures::SkitteringBroodling, { 1522.0f, 1435.0f, 243.0f, 0.0f } },
            { Creatures::SkitteringBroodling, { 1602.0f, 1443.0f, 243.0f, 0.0f } },
            { Creatures::SkitteringBroodling, { 1600.0f, 1381.0f, 243.0f, 0.0f } },
            { Creatures::TyrannasSpawn,       { 1562.0f, 1378.0f, 265.0f, 0.0f } },
            { Creatures::TyrannasSpawn,       { 1561.0f, 1448.0f, 265.0f, 0.0f } }
        } };

        void SummonBrood()
        {
            for (auto const& [entry, pos] : BroodSpawns)
                    if (Creature* spider = me->SummonCreature(entry, pos, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10s))""")
npcs=rep(npcs,"""        std::unordered_map<uint32, std::vector<Position>> _spiderSpawns;
        std::vector<ObjectGuid> _broodGuids;
        bool _spidersGathered = false;
    };""","""        std::vector<ObjectGuid> _broodGuids;
    };""")

# ---- defect 4: downstairs credit - no remembered set; credit while the objective is open
npcs=rep(npcs,"""                    && player->IsQuestObjectiveComplete(Quests::TheKeystone, Objectives::KeystoneMakeYourWayDownstairs)
                    && _creditedPlayers.insert(player->GetGUID()).second)
                {""","""                    && player->IsQuestObjectiveComplete(Quests::TheKeystone, Objectives::KeystoneMakeYourWayDownstairs)
                    && !player->IsQuestObjectiveComplete(Quests::TheKeystone, Objectives::KeystoneFindTheWayDownstairs))
                {
                    TC_LOG_DEBUG("scripts.ai.mardum", "npc_keystone_downstairs_kill_credit: {} credited {}", player->GetName(), Creatures::KeystoneKillCredit);""")
npcs=rep(npcs,"""            ScriptedAI::MoveInLineOfSight(who);
        }

    private:
        GuidUnorderedSet _creditedPlayers;
    };""","""            ScriptedAI::MoveInLineOfSight(who);
        }
    };""")
# ---- defect 6: reward spell 193387 comes from quest_template.RewardSpell; no script cast
npcs=rep(npcs,"""        void OnQuestReward(Player* player, Quest const* quest, LootItemType /*type*/, uint32 /*opt*/) override
        {
            if (quest->GetQuestId() == Quests::TheKeystone)
                player->CastSpell(player, Spells::TheKeystoneQuestCompletion, true);
        }

""","")

# ---- objects: banner per-player, communicator per-player, spire respawn, fel portal no double cast
objs=rep(objs,"""        bool OnReportUse(Player* player) override
        {
            if (_used)
                return true;

            _used = true;

            // Read the objective before awarding the credit that completes it.
            if (!player->IsQuestObjectiveComplete(Quests::AssaultOnMardum, _questObjective))
                Conversation::CreateConversation(_conversationId, player, *player, player->GetGUID());

            player->KilledMonsterCredit(_killCreditEntry);
            me->SetFlag(GO_FLAG_NOT_SELECTABLE);
            return false;
        }

    private:
        bool _used = false;
        uint32 _questObjective""","""        bool OnReportUse(Player* player) override
        {
            // Port fix: per-player state - the objective is the latch, the communicator stays usable for others.
            if (player->IsQuestObjectiveComplete(Quests::AssaultOnMardum, _questObjective))
                return true;

            Conversation::CreateConversation(_conversationId, player, *player, player->GetGUID());
            player->KilledMonsterCredit(_killCreditEntry);
            return false;
        }

    private:
        uint32 _questObjective""")
objs=rep(objs,"""        bool OnReportUse(Player* player) override
        {
            if (_used)
                return true;

            _used = true;
            me->SetFlag(GO_FLAG_NOT_SELECTABLE);

            player->KilledMonsterCredit(_killCreditEntry);

            std::list<Creature*> triggers;
            player->GetCreatureListWithEntryInGrid(triggers, _triggerEntry, Misc::SearchRange);
            for (Creature* trigger : triggers)
                trigger->AI()->SetData(Misc::BannerTriggered, 1);

            return false;
        }

    private:
        bool _used = false;
        uint32 _triggerEntry""","""        bool OnReportUse(Player* player) override
        {
            // Port fix: per-player state. Every user whose banner credit is still open is credited, and the
            // devastator event runs on a personal clone of the trigger npc; the banner is never made unselectable.
            if (player->GetQuestStatus(Quests::StopTheBombardment) != QUEST_STATUS_INCOMPLETE)
                return true;

            player->KilledMonsterCredit(_killCreditEntry);
            TC_LOG_DEBUG("scripts.ai.mardum", "go_mardum_illidari_banner: {} report-use on {}, credit {}", player->GetName(), me->GetEntry(), _killCreditEntry);

            if (Creature* trigger = me->FindNearestCreatureWithOptions(Misc::SearchRange, { .CreatureId = _triggerEntry, .IgnorePhases = true }))
                if (TempSummon* clone = trigger->SummonPersonalClone(trigger->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 60s, 0, 0, player))
                    if (clone->AI())
                        clone->AI()->SetData(Misc::BannerTriggered, 1);

            return false;
        }

    private:
        uint32 _triggerEntry""")
objs=rep(objs,"me->DespawnOrUnsummon(7200s, 1s);","me->DespawnOrUnsummon(0s, 30s); // port fix: (delay, respawn) - stefalwow had the arguments swapped (7200s, 1s)")
objs=rep(objs,"""            if (quest->GetQuestId() != Quests::ReturnToTheBlackTemple)
                return;

            player->CastSpell(player, Spells::BackToBlackTemple, true);
""","""            if (quest->GetQuestId() != Quests::ReturnToTheBlackTemple)
                return;

            // Port fix: 192140 is quest_template.RewardSpell of 38729 and is cast by the reward itself; only the
            // fallback for a client that never completes the movie stays here.
""")

# ---- player: the 40077-complete phase refresh is item 877's; the 39279 grant on 40077 reward stays
player=rep(player,"""            QuestStatus status = player->GetQuestStatus(questId);

            if (status == QUEST_STATUS_COMPLETE)
                PhasingHandler::OnConditionChange(player, true);

            if (status == QUEST_STATUS_REWARDED)""","""            QuestStatus status = player->GetQuestStatus(questId);

            if (status == QUEST_STATUS_REWARDED)""")

# ---- defect 1: per-player On Felbat Wings escort
felbat = """
    // 39663 - On Felbat Wings (quest_template_addon.ScriptName)
    // Port fix: stefalwow moved and force-despawned the shared Foothold Kayn, Kor'vas, Cyana and Allari for every
    // player. The escort here runs on personal clones of the four; the shared hub NPCs never move or despawn.
    class quest_on_felbat_wings : public QuestScript
    {
    public:
        quest_on_felbat_wings() : QuestScript("quest_on_felbat_wings") { }

        void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus newStatus) override
        {
            if (newStatus != QUEST_STATUS_INCOMPLETE)
                return;

            Creature* kayn = player->FindNearestCreatureWithOptions(Misc::SearchRange, { .CreatureId = Creatures::KaynFoothold, .IgnorePhases = true });
            if (!kayn)
                return;

            TempSummon* kaynClone = kayn->SummonPersonalClone(kayn->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 40s, 0, 0, player);
            if (!kaynClone)
                return;

            std::vector<ObjectGuid> escort{ kaynClone->GetGUID() };
            for (uint32 entry : { Creatures::KorvasFoothold, Creatures::CyanaFoothold, Creatures::AllariFoothold })
                if (Creature* follower = player->FindNearestCreatureWithOptions(Misc::SearchRange, { .CreatureId = entry, .IgnorePhases = true }))
                    if (TempSummon* clone = follower->SummonPersonalClone(follower->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 40s, 0, 0, player))
                    {
                        clone->GetMotionMaster()->MoveFollow(kaynClone, Misc::FelbatWingsFollowDist);
                        escort.push_back(clone->GetGUID());
                    }

            TC_LOG_DEBUG("scripts.ai.mardum", "quest_on_felbat_wings: {} accepted - {} personal escort clones", player->GetName(), escort.size());

            kaynClone->m_Events.AddEventAtOffset([kaynClone, escort]()
            {
                for (ObjectGuid guid : escort)
                    if (Creature* npc = ObjectAccessor::GetCreature(*kaynClone, guid))
                        npc->Mount(Misc::FelSaberMountDisplay);
            }, 3s);

            kaynClone->m_Events.AddEventAtOffset([kaynClone]()
            {
                kaynClone->GetMotionMaster()->MovePath(
                    WaypointPath(Misc::FelbatWingsPathId, {
                        WaypointNode(0, 1418.64f, 1753.663f, 55.6051f),
                        WaypointNode(1, 1452.15f, 1688.47f, 47.3072f)
                    }, WaypointMoveType::Run, WaypointPathFlags::None), false);
            }, 5s);
        }
    };
"""

downstairs_obj = "        inline constexpr uint32 KeystoneMakeYourWayDownstairs = 278675; // quest 38728\n"
defines=rep(defines,downstairs_obj, downstairs_obj.replace("// quest 38728","// quest 38728 - the Tyranna (93802) kill objective; gates the downstairs credit") + "        inline constexpr uint32 KeystoneFindTheWayDownstairs  = 281206; // quest 38728 - 101760 'Find the way downstairs'\n")

regs_npcs=[l.strip() for l in open(S+'Custom_Mardum_NPCs.cpp').read().split('void AddSC_custom_mardum_npcs()')[1].splitlines() if 'Register' in l and 'beliash' not in l and 'fel_hammer' not in l]
regs_objs=[l.strip() for l in open(S+'Custom_Mardum_Objects.cpp').read().split('void AddSC_custom_mardum_objects()')[1].splitlines() if 'Register' in l]
out=[]
out.append("""
// ============================================================================================================
// Mardum (map 1481) assault, Foul Creche, Fel Hammer and keystone scripts - targeted port of stefalwow 561180f3bb
// (src/server/scripts/Custom/World/BrokenIsles/Mardum). Kept from ours instead: npc_doom_commander_beliash
// (tap-list credit), npc_cyana_nightglaive_fel_hammer, playerchoice_fel_secrets. Every "Port fix:" comment marks
// a change from the stefalwow source.
// ============================================================================================================
namespace Scripts::BrokenIsles::Mardum
{
""")
out.append(defines)
out.append(npcs)
out.append(objs)
out.append(player)
out.append(felbat)
out.append(spells)
out.append(ats)
out.append("}\n")
code='\n'.join(out)
open('/tmp/888work/port_body.cpp','w').write(code)
regs=["    // stefalwow Mardum port", "    {", "        using namespace Scripts::BrokenIsles::Mardum;"]
regs+=["        "+r for r in regs_npcs+regs_objs]
regs+=["        new player_mardum_assault_bonus_objective();","        new player_mardum_illidari_foothold();","        new player_mardum_back_to_black_temple();","        new quest_on_felbat_wings();","        RegisterSpellScript(spell_illidari_reinforcements);","        RegisterAreaTriggerAI(at_nefarious_carrion_storm);","        RegisterAreaTriggerAI(at_fel_beam);","    }"]
open('/tmp/888work/port_regs.cpp','w').write('\n'.join(regs)+'\n')
print(len(code.splitlines()), "lines;", len(regs), "reg lines")
