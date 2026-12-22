# A damage potion drunk in a Mythic Keystone's countdown, 2 to 3 s before the timer starts, by the specs whose rotation
# includes this file: the +24 reference Brewmaster, Restoration and Arms (Rq8vjW6TXLaMwYPA#1) drink Liquid Luster 1295132
# then (its buff lasts 30 s) and another potion from 33 s on, the timer's start having ended the potion cooldown. The rule
# names Liquid Luster: a bot that also carries a second kind keeps it for this rule and drinks the second (the Brewmaster's
# Light's Potential) in the fight. A bot with one kind drinks that. The keystone lane reads only the `use_item
# damage_potion` rules during the countdown; this one holds nowhere else.
when keystone_start_ms > 0 and keystone_start_ms <= 2500 and carries(damage_potion) > 0 -> use_item damage_potion 1295132
