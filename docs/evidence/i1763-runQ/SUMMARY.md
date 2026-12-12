# Possession Barrage edge walk: before and after

Before (run P, `docs/evidence/i1763-runP/barrage-landings-encounter-{4,5}.txt`), target flight / nearest other bot:
- encounter 4, Vorgufen: 38.3, 34.1, 29.8, 25.6 yd (67%, 71%, 75%, 79%); nearest 26.1, 22.3, 18.3, 14.3 yd
- encounter 5, Hornarbris: 41.0, 40.2, 38.8 yd (64-66%); nearest 27.8, 26.4, 23.7 yd
- encounter 3, second cast, Hornarbris: 37.9, 34.3, 31.8, 30.2 yd; nearest 13.4, 13.1, 5.5, 5.5 yd (Vorgufen)

After (this slice; `barrage-landings-encounter-N.txt`; the script takes the instance tag, the Server.log holds several instances):
- encounter 1 (build before the fight-end hold; Server.log lost to the restart that followed, figures from the run's console):
  cast 1 Hornarbris 41.5 yd x4 (63%), nearest 24.3 yd; cast 2 Vorgufen 39.1, 32.4, 28.2 yd, nearest 21.0, 18.7, 17.3 yd - the boss died
  during the cast, combat ended, and the edge walk released at once (fixed after this pull: the walk now holds while echoes are in flight
  even when the fight has ended)
- encounter 2 (final build): cast 1 Vorgufen 42.3 yd x3 (63%), nearest 21.6 yd; cast 2 Vorgufen 42.3 yd x3, nearest 15.3, 14.3, 15.8 yd
- encounter 4 (final build, fresh instance): cast 1 Hornarbris 42.2 yd x3 (63%), nearest 28.4 yd; the second cast (Vorgufen) did not
  reach its aura, the boss died first (walk_out_end not_fighting, landed false)
- Hold length (walk_out_landed -> walk_out_end, `walk-out-events.tsv`): 4.4-4.5 s; the aura ends 2 s after landing, the last echo lands up to 2.3 s later.
- Every burst of the final build: flight 42.2-42.3 yd (63%), nearest other bot 14.3 yd or more. No `edge_repick` was needed (no member came within 12 yd of a spot).
- Stage Two Barrage: not reached (the kills end at 176-178 s).
- Kills: encounter 1 190.2 s, encounter 2 177.8 s, encounter 4 176.1 s; 0 deaths, 0 wipes in each. Reference 192.0 s, band 192.0-240.0 s: the
  kill time flags faster than the band in each (the barrage's low damage ratio 0.32-0.38 of the reference is unchanged: positioning at the edge).
