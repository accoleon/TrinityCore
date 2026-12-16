# The Soulcoilers: Blood Sacrifice Altar, Pit of Fangs door, Waystone (raid finder 3316, map 3004)

- Geometry from the navmesh (`dev-tools/nav-links`, the i1763k-doors `navmesh-width.py`): the passage to the Pit of
  Fangs stair runs x 457..471, walkable y -6..6, floor z 510.7; the room before it x 436..456, y -24..24; the landing
  past it x 472, y -20..20, the stair down from x 474. Our map had no door there. The door (private entry 99138507,
  display 127159 as the Soulcoilers doors) stands at the passage's west face, x 458. Altar 266208 at (448, -10),
  guard Venomfang Juggernaut at (452, 6), Waystone 247012 at (474, 18), checkpoint world_safe_locs 918230 at
  (473, 8): APPROXIMATE (frames 0606, 0645, 0649; no Wowhead or sniff position used).
- Runs (stage docs/reference/wcl/3470-raid-finder-nekzali.stage, 25 bots, 7 healers): fresh finder instance each boot.
  Run 3 and run 4 (after the held-walk fix) fill 0 -> 100 in 56.3 s / 56.2 s with 17-18 channelling; the two Seers
  at 25 cost about 19 s (20 -> 30). Retail fills in about 30 s with about 20 channelling; the fill rate per tick
  (0.15) is retail's +3/s at 20, the gap is the Seers fight and the first click wave.
- `run3-*`: before the discovery fix (Waystone line FAIL, door line FAIL only on a `\d` regex); `run4-*`: 8/8 PASS.
- Not done: the "Discovery: Waystone" banner (cast of 1228297 only; its client source is not pinned), no client still.
