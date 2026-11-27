# i1188 raw windows

Archived under `stacks/evidence-archive-2026-11-27/docs/evidence/i1188/`:

| file | md5 |
|---|---|
| boots/Server.log.boot-4b1778857d-seeded | 01bf71aefddcfd61f9e158b1b5473d77 |
| boots/Server.log.boot-6517fc5f84-final | 884164d724790025e251e294e799dcc8 |
| run1/aura-samples.txt | 39d3b9e94de1b065b6bb2a80731f5349 |
| run1/bots-events.sqlite | 22eb488cc566c3c39a35af2df976752f |
| run1/Bots.log | c1dafd3b5307ac484cfaa11048855858 |
| run1/Server.log | 89714ff9df57554b542830a31a2f1f6d |
| run2/aura-samples.txt | fa8f00fc5f096e92b0797959a8927827 |
| run2/bots-events.sqlite | 53a3542b2ba70cf3ee14efde10a882e1 |
| run2/Bots.log | a308bd1c65b99f4788e4602d5ac93719 |
| run2/Server.log | fb8d07e1ab18c8643bf00f598e5e34c1 |
| run2/staging.txt | 8ea75189f35773cd7a0ecf78f40a54e0 |
| run3/aura-samples.txt | b2ae57138e94f1cc066dbcee00610bc4 |
| run3/bots-events.sqlite | 7cbba86698e12ce8d92c426e0f7b811d |
| run3/Bots.log | 6c1b8219d2dfd644bee71a3f6520a897 |
| run3/Server.log | bb1d1491bbae12e41bc786868a980eef |
| run3/staging.txt | eead99f20443120499f4cc953d3d7e5b |

Dungeon: LFGDungeons 2552 Scarlet Halls (normal, map 1001, ContentTuning 2743: MinLevel 10, MaxLevel 70, both level types 0; no
ConditionalContentTuning row has it as parent, so `DB2Manager::GetContentTuningData` returns 10-70 for any conditional flags), guided by
`bot_dungeon_guide` map 1001. The first pick, LFGDungeons 2541 Temple of the Jade Serpent (ContentTuning 2833, 10-70), has no `creature`
row on map 960 in this world DB (the five parties stood at guide step 7 with no pull candidate), so it was left before any window.

Staging (all windows): 25 bots made with `.bots create` (tanks Mmtbma 93 Brewmaster 268, Mmtwar 94 Protection 73, Mmtpal 95 Protection 66,
Mmtdru 96 Guardian 104, Mmtdek 97 Blood 250; healers Mmheaa..Mmheae 98-102 Mistweaver 270; damage Arcane Mage 62 Mqmag{a-l,n,o,p}
103-117), `.bots goal <bot> none`, `.character level <bot> 69` (once), `.bots spec`; `./stack.sh party slice-i1188 <25 names>`; slice
bots.conf Bot.AutoLogin.Min = 0, Max = 25, Bot.Dungeon.DungeonId = 2552, PartiesPerDungeon = 5. Every healer read `.bots knows` = 1 for
325197 343655 197915 388847 173841 1280297 1266811 1277302 388491 1268807 414131 438439 202577 388615 388779 388023 116680 and 388212
(Gift of the Celestials). Each window: the bots out of the dungeon (`.bots teleport <bot> Stormwind`) with QueueWithoutPlayer = 0,
`saveall`, then QueueWithoutPlayer = 1 + `reload config` (a reload rolls Server.log and Bots.log); five finder parties entered fresh
map 1001 instances.

- `boots/`: the slice's first boot on the seeded binary 4b1778857d30 and the final window's boot on 6517fc5f84b3; the same 65
  `did not pass Validate()` lines (sets diffed: no new line; 117952 `spell_monk_crackling_jade_lightning` predates the item).
- run 1 (`run_id = 3`, build of cc77c55335, from t = 1795766385000): organic only. `analysis-run1-organic.txt` = `python3 -I analyze.py
  run1/Server.log run1/bots-events.sqlite 3 1795766385000 run1/aura-samples.txt`. Fights at level 69 lasted about 2 s and no member went
  below 80%: Invoke Chi-Ji, Thunder Focus Tea, Enveloping Mist and Vivify were never cast. The 414143 shield read 1.1% (fixed in
  6517fc5f84's parent d0d70c39ab).
- run 2 (`run_id = 4`, build of d0d70c39ab, from t = 1795766871000, stopped after about 6 min): `staging.txt` = `.bots set <tank> hp 45` for
  the five tanks and `.bots set <mage> hp 55` for Mqmag{a,d,g,j,n} every cycle (about 45 s). `analysis-run2.txt`. The Chi-Ji gust log
  read 0 (AfterHit), the Thunder Focus Tea always went to Enveloping Mist / Renewing Mist (the empowered Rising Sun Kick never ran),
  343818 lasted 25 s instead of the 12 s of Gift of the Celestials (all fixed in 6517fc5f84).
- run 3 (`run_id = 6`, build of 6517fc5f84, from t = 1795767235000, 600 s): `staging.txt` = `.bots set <tank> hp 45` for the five tanks and
  `.bots set <mage> hp 55` for all fifteen mages every cycle (about 50 s). `analysis-run3-final.txt` = `python3 -I analyze.py
  run3/Server.log run3/bots-events.sqlite 6 1795767235000 run3/aura-samples.txt`; `acceptance.out` = `tools/observe/observe slice-i1188
  check docs/evidence/i1188/acceptance.check` over run 3's Server.log. In every window the five parties stopped at guide step 11
  (Flameweaver Koegler) behind door 212160 (spawn 239545): `Travel.steer.blocked` / `door.cut` rows.
- `aura-samples.txt`: `.bots aura <healer> <id>` for 202090 / 414143 / 115867 (and 438443 / 343818 in runs 1-2) for each healer per cycle.
