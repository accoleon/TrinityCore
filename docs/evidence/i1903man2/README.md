# Restoration Shaman mana, Den of Nalorakk +22

Offline analysis of set i1903zaz-set22 (ten Shaman keys) beside logs 26218741, 27700909 and 27915621. No server ran.

- `windows.txt`: each window of each key and log: mana spent (% a minute), casts a minute (paid Chain Heal, Healing Wave, Riptide, Healing
  Stream and Stormstream Totem, Surging Totem, damage), healing and effective healing (thousands a second), overhealing (%).
- `mana-<log>.txt`: `mplus-compare mana` of the route's keys.
- `party-damage.txt`: damage with absorbs on the members other than the tank, % of maximum health a member: (a minute, whole window).
- `replay.txt`: the casts the changed rules leave out, by cause; how often the member's recorded health would fall under 20 % or to 0
  within 8 s without that heal and with no other heal in its place; the mana each key would hold. It bounds the change, it does not measure
  it: the rows that still answer a falling member are not simulated. The first list takes the mana as kept, the second as half spent again.
  `at Sentinel` includes the wait at the boss; `lowest mana in the ridge window` is before it.
