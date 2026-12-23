# Quest 70741 sixth object (item 1928)

Migration `2026_12_22_91_world_thaldraszus_quest_gameobject_spawn.sql` spawns gameobject 381968
(guid 99829001) on map 2444 at (1103.95, -1033.51, 498.62).

Run: `luggage.stage` (one level 63 fury warrior, Pillowa), then `.bots quest Pillowa remove 70741`,
`.bots quest Pillowa add 70741`, `.bots guide stage Pillowa 38 <Thaldraszus key>` once the bot is on the
Thaldraszus guide. The stage file's own `guide stage` line is refused when the bot has not ticked, and the
route it then selects itself abandons the added quest, so the three lines are sent again from the console.

Result (`events-70741.txt`): six credits from step_order 38 to 42; at step_order 42 the use of 381968 is
`credited`, objective 430990 goes 5 to 6, the step is done, and the quest is turned in. No
`objective_no_credit`. DBErrors.log names neither guid 99829001 nor entry 381968.

Heights at each use (bot z, object z, object above bot): 381961 516.563/516.563/0.0; 381953
516.169/517.604/1.4; 381956 508.057/508.672/0.6; 381962 508.366/510.053/1.7; 381968 498.618/499.43/0.8.
The server ground height at the new spawn is 498.618 (the flight's `ground_z`); the walk path ends at 500.02.

The migration was then lowered to z 498.62, the server ground height the run measured; the run above used 499.43.
