# The Twin Fangs pulled with the Pit of Fangs trash alive (raid finder wing 1)

Stage: `docs/reference/wcl/3470-raid-finder-nekzali.stage` (25 bots, raid finder wing 3316), one fresh copy per raid
(`--suffix`), each walking the guide from Nek'zali through the Blood Sacrifice Altar door to The Twin Fangs.

- `pit-of-fangs-spawns.tsv`: the world DB spawns of map 3004 between the door (x 440) and the platform (x 720, |y| <= 80).
- `baseline-pit-pulls.tsv`, `baseline-twin-fangs-ref.txt` (raid a, the bots tip plus the boss-pull trash log only):
  the walk clear (30 yd) took the causeway Hatchlings, the middle Infusers, the west Juggernaut/Seer pack and two
  middle-pool Hatchlings. The east Juggernaut/Seer pack, the four outer Infusers and four Hatchlings were never walked
  near. The twins were engaged from 65.8 yd (Ithraz by the Shadow priest's Halo damage 390964, 1.3 s after a Halo cast
  at the end of the middle-pool Hatchling fight; Vexhul linked) while the tank stood at (622, 17). During the boss the
  raid fought 2 Juggernauts, 2 Seers, 2 Infusers, 4 Hatchlings and 3 Serpent Wards: kill 273.8 s, raid 2312 k/s.
- `run2-b-pit-pulls.tsv`, `run2-b-boss-pull.txt` (raid b, first fix): the east side was cleared, then the boss room
  measured from the twins' edge picked a Hatchling 43 yd from Vexhul from the east waypoint, before the west waypoints;
  the tank chased it over the venom to 29 yd of Vexhul and pulled the boss with the west pack alive. Fixed: the room is
  asked only on the step's last leg, measured from each twin's centre.
- `run3-*` (raids e, f, g, commit 3d40d647c6): `run3-efg-boss-pull.txt` (the trash list at each Vexhul pull),
  `run3-efg-server-lines.txt`, `run3-twin-fangs-1{0,1,2}-ref.{txt,json}` (telemetry `encounter N --ref`).
  - e (encounter 12): every Juggernaut, Seer and Infuser dead; 4 Hatchlings of Vexhul alive (2 over the venom beyond
    the side edges, 2 at 54 yd from Vexhul); the tank pulled Ithraz at 33 yd by a walk-clear pick of the boss. 201.8 s,
    2771.5 k/s.
  - f (encounter 11): the waypoints (578,-42), (600,-40), (612,-44) were skipped as `passed`: the tank stood within 6 yd
    (`BOT_DUNGEON_GUIDE_PATH_ARRIVE_RADIUS`) of the later waypoint (580, 0) after the middle Infuser fight. East pack, one
    Infuser and 4 Hatchlings alive; the walk clear headed Ithraz from (662, 9). 198.3 s, 2829.1 k/s.
  - g (encounter 10): the same skip; a Shadow priest's Halo engaged Ithraz from 66.6 yd while the raid fought the
    Hatchling at (619.6, 3.4) from (637, 19). 12 alive. 305.8 s, 2018.5 k/s.
- Built after run 3, not run: the walk clear heads no encounter boss (`walk_clear_boss`), and the guide drops the
  (580, 0) waypoint (migration `2026_12_16_05_...platform_clear_order.sql`).
- Run 4 (raids h, i, j, commit a70367475f: ranged pull, area openers count Halo's ring, waypoints toward the
  near-twin Hatchlings) and run 5 (raids k, l, m, commit 3fb6995c1b: the same plus the trash list's sight flag and the
  ranged pull's refusal lines): `run4-hij-*`, `run5-klm-*`, `run4-twin-fangs-1{6,7,8}-ref.*`, `run5-twin-fangs-2{2,3,4}-ref.*`.
  - Alive at the Vexhul pull: h 1 Hatchling; i 1 Infuser + 2 Hatchlings; j 2 Hatchlings; k 1 Hatchling; l 3 Hatchlings;
    m 1 Infuser + 3 Hatchlings. No Juggernaut or Seer alive in any. Every Hatchling left is out of the tank's sight
    (z 464.3-464.7 in the venom, below the platform edge at 468.4): the walk clear's sight filter never offers it, so
    no ranged pull ran (no `ranged pull` line in six raids).
  - The twins were engaged by the tank (h, i, j, l, m: Ithraz at 29-34 yd) or by an Arms warrior (k: Saeleitouk, 31.1 yd,
    meleeing the Hatchling 99401766 from its far side at (663, 24)); no Halo engage. The area-open gate refused Halo
    120644 at radius 61 (46 yd ring + 15 yd walk) 3 times on Vexhul, 127 on Hatchlings.
  - Kills: h 196.9 s (in band), i 214.3, j 212.5, k 206.1, l 208.6, m 213.3 s; raid 2581-2786 k/s.
  - `pit-stalls.txt` (`pit_stalls.py`: tank rows past x 455 to the twins' engage, stretches >= 10 s
    moving < 3 yd with no damage or pull): 45-47 s holds at the causeway's south end (544-552, +-9) in h, j, k, l, m:
    `lead regroup holding walk ... 'Mellezelh' is 0 yd back, out of line of sight` (eyes_meet false at 0 yd on the
    causeway gameobject floor) until its 45 s give-up; none in e, f, g. `platform-clear.check`: the acceptance lines;
  line 6 (no ground pack or Hatchling alive at a Vexhul pull) fails (25 lines over raids e, f, g).
- `guide/the-venomous-abyss.guide`: the guide (root `dungeon_guides/the-venomous-abyss.guide` plus the platform
  waypoints), compiled into `sql/updates/characters/master/2026_12_16_06_characters_venomous_abyss_wing1_platform_ranged_pulls.sql`.
- Round 3 (`pit_stalls.py` now measures from Nek'zali the Soulcoiler's `pull kill` row in the tank's instance):
  - Run 6 (raids n, o, p, commit 4f8f6f0f9d: EyeZ passes over a gameobject floor, `path_kept`, the ranged pull's sight
    point, the chase-path gate): `run6-nop-partial-lines.txt`. Raid n pulled the twins with 9 alive: the chase gate
    read Vexhul's aggro radius as `GetAttackDistance` = 5 yd (combat reach 17.5 x scale 1.6 clamps it), so a
    Retribution paladin's chase to Hatchling 99401765 went to (664, -23), 28 yd from Vexhul. Stopped by the rebuild.
  - Run 7 (raids q, r, s, commit 26ebb61ae8: the aggro radius counts the combat reaches): `run7-*`.
    - Engages (`run7-qrs-server-lines.txt`): q and r Ithraz by a Risen Ghoul (26125) at 33.5 yd; s Vexhul by a Searing
      Totem (2523) at 56.8 yd. No member engage; the chase-path gate stood the melee out (`melee_gate` chase_path / walk_path rows).
    - Alive at the Vexhul pull (`run7-qrs-boss-pull.txt`): q, r 1 Hatchling (99401766 at (659.8, 43.9), 34 yd from the
      tank, out of its sight, 34.8 yd from the last waypoint (646, 12): never in walk-clear range, not logged as given
      up); s 1 Infuser (99401776, the twins came 3 min before the north side was walked) + 3 Hatchlings.
    - Hatchlings ranged-pulled from sight points: 99401770, 99401764, 99401765, 99401767; given up (no_sight_point):
      99401762, 99401763 (the causeway pair), 99401769.
    - Kills: q 209.4 s, r 206.4 s, s 248.6 s: in band against YrXcwT3CxzbGtPQg#6 (200.0-250.0 s), too slow against the
      default vNkXcCVTYx2p8BZD#1 (160.2-200.3 s); raid 2641.8 / 2658.3 / 2560.9 k/s.
    - Stalls (`run7-pit-stalls.txt`): q none; r 10.1 s at (367, -31) (walk hold, members flapping strung_out/gathered at
      the Blood Sacrifice Altar); s 49.5 s on the causeway at (549.3, -8.4): `lead sight` tank_z 467.296, tank_eye_z
      467.702: the tank stands 0.50 yd under the causeway's top face (467.80), just past EYE_FLOOR_YD 0.5, so its eye
      still collapsed; the member beside it at z 467.334 got eye 468.861.
    - `run7-platform-clear.check.out`: lines 1-5 PASS, line 6 FAIL (6 lines).
- Round 4:
  - Run 8 (raids t, u, v, commit 661f10ed62: EyeZ from the floor under a step-up probe, PetMoveAllowed in PetAI and the
    Risen Ghoul, PetAreaAllowed on totem casts and the Lively Totems volley, the taunt's own sight test, the (640, 32)
    waypoint): `run8-*`. t: Ithraz engaged by a Risen Ghoul at 32.1 yd (meleeing Hatchling 99401766, 40.7 yd from
    Ithraz), 1 Hatchling (99401768) left, logged no_sight_point; 45.4 s causeway hold (tank z 467.88, eye 467.98: the
    height query returned the collision top 467.8 under the planks' face). u: 0 trash, Ithraz engaged by the tank at
    32.2 yd, no stall, 198.1 s (0.9 s under the YrXcwT3CxzbGtPQg#6 band). v: held at the Blood Sacrifice Altar by a
    straggler 245-289 yd back (Buteiv), stopped by the rebuild.
  - Run 9 (raids w, x, y, commit 07ae1941b6: EyeZ passes over any surface within SURFACE_STEP_UP_YD of the feet; the pet
    test counts the melee ring round the target; the Risen Ghoul re-tests its victim): `run9-*`.
    - x, y: 0 trash alive (`boss pull: 'Vexhul' (order 3) in progress with 0 trash alive`), Ithraz engaged by the tank
      (32.2 / 30.3 yd); no `lead sight` row with eyes_meet false on the causeway in w, x, y.
    - Kills: y (encounter 44) 208.9 s in band; x (encounter 45) 199.3 s, 0.7 s under the band. Raid 2625.7 / 2752.3 k/s.
    - Stalls: y none; x 11.5 s at (611, -47): the tank stands on its hold spot while the taunted Hatchling 99401764
      climbs out of the venom (pull rows before it, damage after); w 30.0 s at (427, -10) holding for stragglers
      (Brebroularxw 183 yd, Vlishougelsw 191 yd back) and had not reached the twins when the run ended.
