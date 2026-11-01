# Raw windows - item 809
Archive: stacks/evidence-archive-2026-11-01/docs/evidence/item-809/
- slice-809-bots-window.log (md5 15e396f13e603c6a6f19741f9cabf737): first run - Bots.log lines for Sneakyone (baseline L1-8, outlaw L12) and Shadowy (subtlety L10).
- slice-809-bots-final-bfe4e071b9.log (md5 286549800375c1acc4148320c2c768ed): the whole Bots.log of the boot of bfe4e071b9 (branch tip binary); `excerpt-final.txt` cites its line numbers. Steps 4-7.
- slice-809-stdout-timestamped-bfe4e071b9.log (md5 bb22422f7a8b8cd88221b9ddc29b894c): container stdout (docker --timestamps) engage/hold/melee/turn-in lines of the same boot; times the 2.5 s lapse.
- slice-809-bots-ca46d11406-prefix.log (md5 52615b671b7db0b21fdc1ce5f51b8acb): counterfactual, binary ca46d11406: mounted rogues dismount and Attack in one tick (no Stealth), Outlaw Pistol Shot 185763 at 10-19 yd.
- slice-809-bots-360780ee4f-early-release.log (md5 80c3f2e4ade5128e0703d2aa0985b1f9): counterfactual, 360780ee4f: hold released on Stealth's own cooldown ('1784 did NOT land ... no aura' after each hold).
- slice-809-bots-780a4cb993-cooldown.log (md5 6c62f07440644cf59380dfa6e6c804f6): counterfactual, 780a4cb993: a short mounted hop dismounts with Stealth's start-on-event cooldown running, no hold.
Target choice: `target-query-prowler.sql` (world DB, spawns within 200 yd of the Elwynn quest-52 kill point (-9363,-1272)): Prowler 118 - 8 spawns, avg nearest neighbour 34.1 yd, min 17.8 yd, unit_class 1, ContentTuning 73 (1-30, delta 0).
