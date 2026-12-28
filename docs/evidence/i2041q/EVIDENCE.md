# Voidstorm campaign quests 91854, 86549, 86558, 86565 (and 91967 in part)

Staged bots (`voidstorm.stage`, `voidstorm-foci.stage`; a wave's suffix is the last letter of the bot names) accepted each quest
at its giver and played the guide's rows. `turnins-and-problems-by-quest.txt` pools every wave, the ones before a fix included.

- 91854: turned in by all 8 bots.
- 86549: the portal objective 458798 was a controller `mechanic_skip` for the 14 bots of the waves before the portal's script; the two bots of the
  last wave (Vfearat, Vfearbt) have none: `final-build-86549.txt`.
- 86558: turned in by 12 bots, no controller credit.
- 86565: turned in by 9 bots. The `use` rows of kind `spawnless_objective` name no `objective_entry`: the object's script gave the
  credit during the use. The controller's own credit writes that field and is not given for a scripted object.
- 91967: not turned in. RestedXP completes objectives 2, 3 and 4 in one step; the compiled guide has a row for 2 only.
- 86536, 86528, 86530, 86531, 86557, 86559 were turned in on the way, with no change of theirs here.
- 86537: turned in by 2 of the 3 bots that reached a verdict, after losses; Tempest Keeper (235388) killed bots and kept 89% of its
  health in one of them.
