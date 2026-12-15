# Item 1712 slice i1712aj: Stone Breaker soak and tank swap (The Twin Fangs 3421, raid finder)

The parked Stone Breaker work (hold/i1712ae: roar, three slam points, shatter when a slam strikes nobody) rebased onto
bots, without the twins' Deadly Venom (environmental: the venom liquid 1294's aura, item 1843), plus the tank side.

Retail (wcl-tank-summary.txt, wcl-stone-breaker-rates.txt, wcl-soak-venom.txt: 8 ranked raid finder kills, events
1288538/1310371/1289153/1289092 and the tanks' taunts; wcl-tank.json the raw events):
- the slams of a set strike Ithraz's tank (a damage dealer at times); the first slam of a set strikes one player in 13 of 16 soaked first slams;
  a set's slams strike 1.42 players per soaked slam (median of kills, 1.0-2.0); 0 of 84 soaks had the soaker in the
  venom (no Deadly Venom tick within 2 s): the slams land on the platform;
- the tanks: in 4 of 8 kills one tank soaks every set (stacks of 1289092 carry over, 90 s); a taunt swap of Ithraz
  follows a set 5-11 s after its last slam in 3 kills (vA1k 41.5/73.5 s, c8N6 47.0 s, T39w 118.7 s); a tank taunts
  Vexhul off the other at the pull (0.2-7.5 s) so each twin has its own tank.

Waves (concurrent copies of docs/reference/wcl/3421-raid-finder-twin-fangs.stage, mkwave.py; pulls.py reads the
Server.log slam lines and the bot event log): summary.txt is the per-pull table.
- before (base 978e6fb418): before-enc{1,2,3}; the stacks swap at 3 stacks of 1289092 moves both twins to one tank
  (the swap counted every boss the stacked tank held)
- after1 (7108b064e5): after1-enc{4..9}
- after2 (486bad2e3e, rebased over ef6caa4140): after2-enc{12..17}, Nek'zali after2-enc{18,19}
- after3 (91c8aef4a6): after3-enc{20..25}
Raw windows: RAW-WINDOWS.md.
