Item 1716 Devourer round 2 (slice i1716dv). Raid finder Nek'zali (3470), reference Qd8PDF6ZC7MtLWXG#22, bot against Zalam.

Pulls (Server.log BotEncounterReport closed-kill lines):
- before, copy x (dv-x.stage), encounter 1, base fa344a48d4: 197.5 s, 0 deaths. Zalamcx 151.8 / 288.7 k/s = 0.53.
- encounter 2 (copy y, diagnostic logging build): interrupted by the fix deploy; used only for the Void Ray end lines.
- after, copy p (dv-p.stage), encounter 4, f4dd27f47f: 187.5 s (faster than the 192.0 s band edge), 0 deaths. Zalamcp 156.7 k/s = 0.54.
- after, copy q (dv-q.stage, concurrent with p), encounter 5, f4dd27f47f: 228.1 s in band, 2 deaths (Lelkraelcq, Horbroumcq). Zalamcq 110.6 k/s = 0.38.

Void Ray: every channel runs 20 ticks and ends by expiry (diagnostic line "Void Ray ends: remove mode 5, 0 of N ms left, 20 ticks"),
so the missing tick damage is ticks hitting nothing in the rectangle ahead of the bot (TARGET_UNIT_RECT_CASTER_ENEMY), not cut channels.
Tick-hit rate (hits / 20 ticks per channel; vr.py, hitrate.py over bots-events.sqlite): before x 0.83 in the form (1214595) / 0.76 out (1213649);
after p 0.88 / 0.90, q 0.82 / 0.89.

dv-q.stage renames Nouvialelthx (a 12-character name the copy suffix could not change) to Nouvialelthq; dv-p.stage seats Nouvialelthx.
