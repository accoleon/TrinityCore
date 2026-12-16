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
- `platform-clear.check` / `.check.out`: the acceptance lines; line 6 (no ground pack or Hatchling alive at a Vexhul
  pull) fails (25 lines over raids e, f, g).
- `guide/the-venomous-abyss.guide`: the guide (root `dungeon_guides/the-venomous-abyss.guide` plus the platform
  waypoints), compiled into `sql/updates/characters/master/2026_12_16_04_characters_venomous_abyss_wing1_platform_clear_edges.sql`.
