-- Den of Nalorakk (map 2825): each Barrel of Apples offering is a gameobject (goober, lock 4281) standing around the Barrel
-- of Apples creature 245716. The client's right-click on it casts Gather Apples 1239300 (CMSG_CAST_SPELL, 3 s cast,
-- open lock on the gameobject); it never sends a spellclick for the creature, which is untargetable by the client.
-- go_den_of_nalorakk_barrel_of_apples counts the creature's offering when the cast hits the gameobject.

UPDATE `gameobject_template` SET `ScriptName`='go_den_of_nalorakk_barrel_of_apples' WHERE `entry` IN (613253, 613254, 613256, 613262);
