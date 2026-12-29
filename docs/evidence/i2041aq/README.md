# Tiragarde Sound: "Stone Soup" (48778) and "Lucky Charm" (48898)

`tiragarde.stage` stages two bots at Lucktail's first place and two at the Recipe Rock, on the RestedXP and the Zygor route.
Read `accepted`, `objective` and `turned_in` in the slice's event database.

| case | before (live bot) | with the SQL |
|---|---|---|
| 48778 | `no_starter`: nothing in the world starts it | accepted at the rock by both bots; the Zygor-route bot turned it in 2 min 35 s later |
| 48898 | `objective_no_credit` after 240 s | both hiding places credited for both bots; the paladin turned it in |
