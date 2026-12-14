Item 1716 Devourer rotation round (slice i1716dr, base bots 97425aba60). Raid finder Nek'zali (3470), reference
Qd8PDF6ZC7MtLWXG#22, Zalam 288.7 k/s (192.0 s kill). Stage: zalam.stage = the reference .stage (runes, flask line) with
`defaults goal raiding`; Bot.Stage.SkipFinderItemLevel = 1 in the slice's bots.conf. Two concurrent copies per build
(--suffix). Encounter ids: 1 ba, 2 bb (before, 97425aba60); 5 aa, 6 ab (after1, 23a0764b27); 7 ad, 8 ac (after2, ee8de10636);
3 and 4 are the before rosters re-entering their old instances after a restart (interrupted, not used).

Zalam's windows (zalam-timeline.txt; wcl-ref events, counter 1225789 stacks):
- window 1 15.7-59.2 s (43.5 s): counter at 26 (25 from Entropy at the pull), entry Voidblade 14.1 > Vengeful Retreat 14.5 > The Hunt 15.4 > form 15.7.
- window 2 87.5-129.8 s (42.3 s): counter 50 at 86.4, entry Voidblade 87.0 > form 87.5 (The Hunt on cooldown).
- window 3 161.2-192 s: counter 50 at 158.5, entry Voidblade 159.5 > Vengeful Retreat 159.8 > The Hunt 160.8 > form 161.2.
- in the form, a ~10-12 s cycle: Collapsing Star > Pierce the Veil > Reaper's Toll > Vengeful Retreat > Predator's Wake > Cull >
  Reaper's Toll > Vengeful Retreat > Void Ray > Devour x1-6; every Pierce the Veil / Predator's Wake grants one Reaper's Toll,
  every Hungering Slash a Voidstep the next Vengeful Retreat spends (explosion 1239526 at the leap).
- Voidsurge: 4 per window (Reaper's Toll, Pierce the Veil + Volatile Instinct repeat, Predator's Wake 1 s after the cast = on landing).

Ours before (ba, 204.0 s): windows ~15-60, ~109-141, ~181-204 (the add phase gap 49 s against 28 s); bb (186.6 s) ~14-58,
~87-~130, ~156-186 (Zalam-like timing). Window count and uptime match (57% against 60.8%); the gap is inside the windows:
Hungering Slash 8 hits from 11 Reaper's Toll casts (Zalam 19 from 18), Voidsurge 4 hits from 12 surges (Zalam 12), The Hunt
out of the form 0 (Zalam 2), Vengeful Retreat 0 (Zalam 20), Collapsing Star 6 (8), Devour 33 (23).

Changes: (1) entry rules Voidblade > Vengeful Retreat > The Hunt > form while Can Metamorphosis 1213809 is up; (2) Vengeful
Retreat in the form on Voidstep; (3) Reaper's Toll waits for victim_distance <= 5; (4) charge Voidsurges fire on landing
(spell_dh_voidsurge_arrival on 1245414/1246169); (5) after1 showed Voidstep never consumed (its spell_proc row needs a
damage-type Vengeful Retreat): the in-form rule leapt the bot back every 0.8 s (34 casts, 110.8/133.1 k/s) -
spell_dh_voidstep_vengeful_retreat spends it.

Result (compare.py, k/s of the listed abilities; telemetry --players ratio): before 161.2 (0.56) / 189.2 (0.66, out of band);
after1 110.8 (0.38) / 133.1 (0.46); after2 161.4 (0.56) / 146.0 (0.51). Voidsurge hits 4 > 6-7; Hungering Slash still 2-6 hits
from 7-11 Reaper's Toll casts; The Hunt out of the form 0-1 (Predator's Wake after each Collapsing Star keeps the shared
cooldown running into the next entry); per hit in the form 0.6-0.9 of Zalam's on every ability (Collapsing Star 0.79-0.87,
Eradicate (Cull) 0.73, Hungering Slash 0.48-1.05, The Hunt 0.47-0.65, Consume 0.70-0.86 out of the form).
