# Den of Nalorakk +22, route log-26218741: where the parties lose time

Offline analysis of keys ab, af, aj and an against their log; no server ran, so nothing here measures the changes. Times are key seconds.

## 1. Route pull 12 (11000594, 11000601, 11000603)

- The log's tank leaves the stand at 131.6 s, throws one Keg Smash at the Earthwhisper Tender 11000601 from about 23 yd and taunts a Thornclaw
  Gatherer at 134.7 s. Kick (133.6 s), Wind Shear (135.8 s) and Skull Bash (140.7 s) walk the Tenders into the pack. All are dead by 204 s.
- Our join is refused (`Group.pull.leftover`): `summoner` at 154-172 s in aj, 193 s in ab, 478 s in an, 153 s in af. The rule reckoned the way to the
  creature and back (49 yd: 14 s) between two summons of the Spirit of Hunger, though the taunt draws from up to 28 yd. Corrected in
  `BotPrepOrders.cpp` (`BotCarryRules::DrawnFromYd`). Part of the delay before that has other reasons (`12:fought` 134-154 s in aj) and stays.
- Our tank then stands 28.5 yd off and draws one creature per Provoke (aj 177, 185, 193 s). It walks no nearer because the guide leaves
  11000600 alone, which stands about 5 yd from 11000601. The Tender casts about 40 yd from the stand (reached at 217 s in aj). Not corrected: guide.

## 2. Offerings

- The log's members leave only when the fight ends (about 204 s): the Feral to pool 11000458, the Outlaw to pool 11000498, the Arms and the Shaman to
  the barrels. The boss is pulled at 256 s, 52 s later; ours 92 s later in aj.
- In aj (247 s) and an (570 s) pool 11000498 goes to no damage dealer though Feral and Outlaw are free: they are sent to place offerings. The
  straight way there passes the southern stand of the patrol 11000565, and a crossed patrol refused the spawn. The way lane lets a patrol pass, so
  a gathering member may now go by the floor's way round what stands (`BotGateRules::GathersOverFloor`). That this check refused it is
  inferred from the positions and from ab, where the Outlaw got the pool; no row names the reason.
- Suspected, not corrected: aj's Arms loses its errand to 11000458 at 256 and 259 s (`window_closed`) after the patrol pushed it beside Tender
  11000535; the tank's `pull` hold for a healer 68 yd back (287-302 s); the tank begins its walk to the boss after the sixth offering.

## 3. The two walks

Valley to snow field, last kill to first blow: log 12 s; ab 27 s (679-706), aj 33 s (680-713).

- The last two creatures of route pull 20 live 11 s (ab) and 17 s (aj) longer than the valley's gather.
- The way to the passage's start is ridden in ab (10.5 s) and run in aj (17 s). Why aj does not mount is not established.
- The concealed walk takes 13 s at a run. The log's Druid casts Stampeding Roar 0.9 s after Shroud of Concealment (586.95, 587.82 s); ours
  cast it on a concealed way only against the storm. Corrected in `BotPassageOrders.cpp`: cast before the concealment.

Snow field to ridge, kill to first blow: log 21 s, ab 13 s, aj 58 s.

- aj: 852-859 s for patrol 12195070, by then too little calm was left, and the storm held the party until 896 s.
- ab: drawn with 16 s of calm left for a way of 160 yd. Stampeding Roar was spent on the passage and ended, `Dungeon.shelter.through` turned from
  `goes_on` (14.9 s) to `waits` (28.7 s) half a second later; three Frostfangs were fought alone and the other eight drawn from 936 s.
  The guide's `calm 17` holds only with Stampeding Roar on that way (the log casts it at 738 s, at the draw).

## 4. Damage in combat (keys ab, aj)

- Feral 604.8k against 545.1k a second. The log's own rates by number of creatures struck, weighted with our seconds, give 542k: the gap
  is the time spent on fewer creatures (9 or more: 377 s in the log, 272 s here), which 1 and 3 cause, not the rotation.
  At equal numbers Dreadful Wound is the largest shortfall (5-8 creatures: 49.7k against 60.8k, fewer hits); its cause is not established.
- Outlaw 511.3k against 466.4k. The same weighting gives 485k: about 27k from the number of creatures, about 18k its own, most of it Blade Flurry.
  Keep It Rolling 381989 is a dummy effect without a script and did nothing: in aj the set rolled at 31:14.252 with 46.148 s ended at
  32:00.400 although Keep It Rolling followed it by 0.2 s. Triple Threat and Jackpot stand 44 % of the time against 72 % in the log
  (`outlaw-roll-the-bones.txt`). Corrected with `spell_rog_keep_it_rolling`.

`damage-by-creatures.txt` holds the rates the weighting uses.
