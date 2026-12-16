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
    causeway gameobject floor) until its 45 s give-up; none in e, f, g. the acceptance lines; line 6 (no ground pack or Hatchling alive at a Vexhul
  pull) fails (25 lines over raids e, f, g).
- `guide/the-venomous-abyss.guide`: the guide (root `dungeon_guides/the-venomous-abyss.guide` plus the platform
  waypoints), compiled into `sql/updates/characters/master/2026_12_16_05_characters_venomous_abyss_wing1_platform_clear_order.sql`.
